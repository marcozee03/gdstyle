#include "tree.h"
#include "gdparser/gdstyle_parser.h"
#include "gdparser/nodes/assignment.h"
#include "gdparser/nodes/evaluatable.h"
#include "godot_cpp/classes/resource_loader.hpp"
#include "godot_cpp/core/print_string.hpp"
#include "lsp/godot_lsp.h"
#include "nodes/evaluatable.h"
#include "nodes/member_access.h"
#include "nodes/method_call.h"
#include "nodes/object_initializer.h"
#include "nodes/utils.h"
#include "nodes/variant_initializer.h"
#include "tree_sitter/api.h"

#ifdef TOOLS_ENABLED
#include "godot_cpp/classes/theme_db.hpp"
#include "nodes/theme_declaration.h"
#endif

namespace GDStyle::Parser {
using namespace Nodes;
Tree::Tree(TSTree *p_tree, const String &p_string) : source(p_string.utf8()), tree(p_tree) {
	walk(ts_tree_root_node(tree));
	_get_constants();
	semantic_errors();
}
Tree::Tree(TSParser *parser, const String &p_string) : source(p_string.utf8()) {
	tree = ts_parser_parse_string(parser, nullptr, source.ptr(), source.length());
	walk(ts_tree_root_node(tree));
	_get_constants();
	semantic_errors();
}
bool Tree::is_continuation_byte(char p_byte) {
	return (static_cast<unsigned char>(p_byte) & 0xC0) == 0x80;
}
uint32_t Tree::utf8_sequence_length(char p_lead) {
	unsigned char c = static_cast<unsigned char>(p_lead);
	if (c < 0x80)
		return 1;
	if (c < 0xE0)
		return 2;
	if (c < 0xF0)
		return 3;
	return 4;
}
void Tree::widen_if_empty(TSNode p_node, TSPoint &r_start, TSPoint &r_end) {
	uint32_t start_byte = ts_node_start_byte(p_node);
	if (start_byte != ts_node_end_byte(p_node)) {
		return;
	}

	bool at_line_end = start_byte >= source.length() || source[start_byte] == '\n' || source[start_byte] == '\r';
	if (at_line_end && r_start.column > 0) {
		uint32_t b = start_byte;
		do {
			b--;
			r_start.column--;
		} while (b > 0 && r_start.column > 0 && is_continuation_byte(source[b]));
	} else {
		r_end.column += (start_byte < source.length()) ? utf8_sequence_length(source[start_byte]) : 1;
	}
}
godot::String Tree::snippet(TSNode p_node) {
	uint32_t start = ts_node_start_byte(p_node);
	uint32_t end = ts_node_end_byte(p_node);
	if (start >= source.length()) {
		return String();
	}
	if (end > source.length()) {
		end = source.length();
	}

	uint32_t n = 0;
	while (start + n < end && source[start + n] != '\n' && source[start + n] != '\r' && n < MAX_SNIPPET_BYTES) {
		n++;
	}
	// Don't cut a multi-byte character in half.
	while (n > 0 && start + n < end && is_continuation_byte(source[start + n])) {
		n--;
	}
	return String::utf8(source.ptr() + start, n);
}
LSP::Diagnostic Tree::report_missing(TSNode p_node) {
	TSPoint start = ts_node_start_point(p_node);
	TSPoint end = ts_node_end_point(p_node);
	widen_if_empty(p_node, start, end);

	String type = ts_node_type(p_node);
	// Anonymous tokens are their own text ("=", ":"); named nodes get a plain label.
	String what = ts_node_is_named(p_node) ? type : vformat("\"%s\"", type);

	LSP::Diagnostic diag;
	diag.message = vformat("Missing %s", what);
	diag.range.start = LSP::Position(start.row, start.column);
	diag.range.end = LSP::Position(end.row, end.column);
	diag.source = "gdstyle";
	diag.severity = LSP::DiagnosticSeverity::Error;
	return diag;
}
LSP::Diagnostic Tree::report_error(TSNode p_node) {
	// An ERROR node swallows everything the parser couldn't fit, which can be several
	// lines (e.g. a whole theme header). For multi-line errors, anchor on the last
	// non-empty child: that is where parsing actually gave up.
	TSNode target = p_node;
	if (ts_node_start_point(p_node).row != ts_node_end_point(p_node).row) {
		for (uint32_t i = ts_node_child_count(p_node); i > 0; i--) {
			TSNode child = ts_node_child(p_node, i - 1);
			if (ts_node_end_byte(child) > ts_node_start_byte(child)) {
				target = child;
				break;
			}
		}
	}

	LSP::Diagnostic diag;
	TSPoint start = ts_node_start_point(target);
	TSPoint end = ts_node_end_point(target);
	widen_if_empty(target, start, end);

	String text = snippet(target);
	diag.message = text.is_empty() ? String("Syntax error") : vformat("Unexpected \"%s\"", text);
	diag.range.start = LSP::Position(start.row, start.column);
	diag.range.end = LSP::Position(end.row, end.column);
	diag.source = "gdstyle";
	diag.severity = LSP::DiagnosticSeverity::Error;
	return diag;
}
void Tree::walk(TSNode p_node) {
	// Check MISSING/ERROR before has_error: both also report has_error() == true.
	if (ts_node_is_missing(p_node)) {
		diagnostics.push_back(report_missing(p_node));
		return;
	}
	if (ts_node_is_error(p_node)) {
		// Don't descend: an ERROR node's children are the pieces the parser kept,
		// and reporting them separately would only duplicate this diagnostic.
		diagnostics.push_back(report_error(p_node));
		return;
	}
	if (!ts_node_has_error(p_node)) {
		return; // whole subtree is clean
	}
	for (uint32_t i = 0; i < ts_node_child_count(p_node); i++) {
		walk(ts_node_child(p_node, i));
	}
}
void Tree::_get_constants() {
	TSNode root = ts_tree_root_node(tree);
	uint32_t count = ts_node_named_child_count(root);
	for (uint32_t i = 0; i < count; i++) {
		TSNode node = ts_node_named_child(root, i);
		if (Nodes::node_is(node, "const_declaration")) {
			Nodes::Assignment declaration = Nodes::Assignment(node, *this);
			if (!constants.has(declaration.name)) {
				constants[declaration.name] = declaration.value;
			} else {
				ERR_PRINT(vformat("constant %s cannot be reassigned", declaration.name));
			}
		}
	}
}

Tree::Tree() : tree(nullptr), source("") {
}
Tree &Tree::operator=(const Tree &p_other) {
	if (p_other.tree != nullptr) {
		tree = ts_tree_copy(p_other.tree);
	}
	source = p_other.source;
	diagnostics = p_other.diagnostics;
	constants = p_other.constants;
	return *this;
}

Tree::Tree(const Tree &p_other) {
	if (p_other.tree != nullptr) {
		tree = ts_tree_copy(p_other.tree);
	}
	source = p_other.source;
	diagnostics = p_other.diagnostics;
	constants = p_other.constants;
}
Tree::~Tree() {
	if (tree != nullptr) {
		ts_tree_delete(tree);
	}
}
Tree::operator TSTree *() {
	return tree;
}
godot::Vector<LSP::Diagnostic> Tree::get_diagnostics() {
	return diagnostics;
}
CharStringView Tree::text(TSNode n) const {
	ERR_FAIL_COND_V(ts_node_is_null(n), CharStringView());
	uint32_t s = ts_node_start_byte(n);
	uint32_t e = ts_node_end_byte(n);
	return CharStringView(source.get_data() + s, e - s);
}

godot::Variant Tree::parse_value(TSNode n) const {
	ERR_FAIL_COND_V(ts_node_is_null(n), Variant());
	if (node_is(n, "null")) {
		return Ref<Resource>();
	}
	if (node_is(n, "string")) {
		auto str = text(n).shrink_ends_by(1).stringify();
		// Remove quotes
		if (str.begins_with("uid://") || str.begins_with("res://")) {
			return ResourceLoader::get_singleton()->load(str);
		}
		return str;
	}
	if (node_is(n, "boolean")) {
		String str = text(n).stringify();
		return str == "true";
	}
	if (node_is(n, "float")) {
		return text(n).stringify().to_float();
	}

	if (node_is(n, "integer")) {
		String str = text(n).stringify().remove_char('_');
		if (str.is_valid_hex_number(true)) {
			return str.hex_to_int();
		} else if (str.is_valid_int()) {
			return str.to_int();
		}
		return str.bin_to_int();
	}

	if (node_is(n, "reference")) {
		String name = text(n).stringify();
		if (constants.has(name)) {
			return constants[name];
		} else {
			ERR_PRINT(vformat("Undefined constant '%s'", name));
			return Variant();
		}
	}
	if (node_is(n, "color")) {
		return Color::html(text(n).shrink_ends_by(1).stringify());
	}
	if (node_is(n, "object_initializer")) {
		ObjectInitializer initializer = ObjectInitializer(n, *this);
		Variant value;
		initializer.evaluate(*this, value);
		return value;
	}
	if (node_is(n, "variant_initializer")) {
		VariantInitializer initializer = VariantInitializer(n, *this);
		Variant value;
		initializer.evaluate(*this, value);
		return value;
	}
	if (node_is(n, "method_call")) {
		MethodCall call(n, *this);
		Variant value;
		call.evaluate(*this, value);
		return value;
	}
	if (node_is(n, "member_access")) {
		MemberAccess member(n, *this);
		Variant value;
		member.evaluate(*this, value);
		return member.evaluate();
	}
	return Variant();
}
Nodes::ParseError Tree::parse_value_errors(TSNode n) const {
	ERR_FAIL_COND_V(ts_node_is_null(n), Evaluatable::FAIL(n, "Null node likely a bug"));

	if (node_is(n, "reference")) {
		String name = text(n).stringify();
		if (!constants.has(name)) {
			return Evaluatable::FAIL(n, vformat("Undefined constant '%s'", name));
		} else {
			return Evaluatable::OK(n);
		}
	}
	if (node_is(n, "object_initializer")) {
		//TODO:
		ObjectInitializer initializer = ObjectInitializer(n, *this);
		Variant value;
		return initializer.evaluate(*this, value);
	}
	if (node_is(n, "variant_initializer")) {
		VariantInitializer initializer = VariantInitializer(n, *this);
		Variant value;
		return initializer.evaluate(*this, value);
	}
	if (node_is(n, "method_call")) {
		MethodCall call(n, *this);
		Variant value;
		return call.evaluate(*this, value);
	}
	if (node_is(n, "member_access")) {
		MemberAccess member(n, *this);
		Variant value;
		return member.evaluate(*this, value);
	}
	return Evaluatable::OK(n);
}
#ifdef TOOLS_ENABLEd

godot::Vector<LSP::CompletionItem> Tree::complete_references(const String &p_base_type) {
	Vector<LSP::CompletionItem> ret;
	for (auto kv : constants) {
		TypeInfo type_info(kv.value);
		if (!type_info.inherits_from(p_base_type) && !p_base_type.is_empty()) {
			continue;
		}
		LSP::CompletionItem item;
		item.label = kv.key;
		item.kind = LSP::CompletionItemKind::Constant;
		item.detail = type_info.type_hint;
		if (kv.value.get_type() != Variant::OBJECT) {
			item.documentation = kv.value.stringify();
		}
		ret.push_back(item);
	}
	return ret;
}
godot::Vector<LSP::CompletionItem> Tree::complete_references(Variant::Type p_base_type) {
	Vector<LSP::CompletionItem> ret;
	for (auto kv : constants) {
		TypeInfo type_info(kv.value);
		if (type_info.type != p_base_type) {
			continue;
		}
		LSP::CompletionItem item;
		item.label = kv.key;
		item.kind = LSP::CompletionItemKind::Constant;
		item.detail = type_info.type_hint;
		if (kv.value.get_type() != Variant::OBJECT) {
			item.documentation = kv.value.stringify();
		}
		ret.push_back(item);
	}
	return ret;
}
godot::Vector<LSP::CompletionItem> Tree::complete_references(TypeInfo p_base_type) {
	Vector<LSP::CompletionItem> ret;
	for (auto kv : constants) {
		TypeInfo type_info(kv.value);
		if (!type_info.inherits_from(p_base_type)) {
			continue;
		}
		LSP::CompletionItem item;
		item.label = kv.key;
		item.kind = LSP::CompletionItemKind::Constant;
		item.detail = type_info.type_hint;
		if (kv.value.get_type() != Variant::OBJECT) {
			item.documentation = kv.value.stringify();
		}
		ret.push_back(item);
	}
	return ret;
}

Vector<LSP::CompletionItem> Tree::get_theme_item_completion(TSNode node) {
	if (Nodes::has_ancestor(node, "theme_declaration")) {
		Nodes::ThemeDeclaration theme_declaration(Nodes::find_ancestor(node, "theme_declaration"), *this);
		Vector<LSP::CompletionItem> ret;
		Ref<Theme> theme = ThemeDB::get_singleton()->get_default_theme();
		TSNode section = find_closest(node, "section");
		for (auto target : theme_declaration.targets) {
			Theme::DataType data_type;
			data_type = get_data_type_from_section(text(field(section, "name")).stringify());
			ret.append_array(TreeParser::get_theme_items(data_type, target.name, target.base));
		}
		return ret;
	}
	ERR_FAIL_V_MSG({}, "was not called on theme_declaration");
}
Vector<LSP::TextEdit> Tree::rename(const String &p_constant, const String &p_new_name) {
	if (!constants.has(p_constant)) {
		return {};
	}
	const char *src = R"raw(
            (reference) @reference
            (const_declaration (assignment name: (identifier) @declaration))
        )raw";
	uint32_t err_off;
	TSQueryError err_type;
	TSQuery *q = ts_query_new(tree_sitter_gdstyle(), src, strlen(src), &err_off, &err_type);
	if (!q) { /* err_off is a byte offset into the query string */
		print_error("in rename %d at byte %u\n", (int)err_type, err_off);
		return {};
	}

	TSQueryCursor *cur = ts_query_cursor_new();
	ts_query_cursor_exec(cur, q, ts_tree_root_node(tree));

	TSQueryMatch m;
	Vector<LSP::TextEdit> ret;
	while (ts_query_cursor_next_match(cur, &m)) {
		TSNode node = m.captures[0].node;
		if (text(node) != p_constant) {
			continue;
		}
		LSP::TextEdit edit;
		edit.range = range(node);
		edit.newText = p_new_name;
		ret.push_back(edit);
	}
	constants.replace_key(p_constant, p_new_name);
	ts_query_cursor_delete(cur); // reuse the cursor for later runs
	return ret;
}
godot::Vector<LSP::Location> Tree::find_references(const String &p_constant) {
	if (!constants.has(p_constant)) {
		return {};
	}
	const char *src = R"raw(
            (reference) @reference
        )raw";
	uint32_t err_off;
	TSQueryError err_type;
	TSQuery *q = ts_query_new(tree_sitter_gdstyle(), src, strlen(src), &err_off, &err_type);
	if (!q) { /* err_off is a byte offset into the query string */
		print_error("in find references %d at byte %u\n", (int)err_type, err_off);
		return {};
	}

	TSQueryCursor *cur = ts_query_cursor_new();
	ts_query_cursor_exec(cur, q, ts_tree_root_node(tree));

	TSQueryMatch m;
	Vector<LSP::Location> ret;
	while (ts_query_cursor_next_match(cur, &m)) {
		TSNode node = m.captures[0].node;
		if (text(node) != p_constant) {
			continue;
		}
		LSP::Location location;
		location.range = range(node);
		ret.push_back(location);
	}
	ts_query_cursor_delete(cur); // reuse the cursor for later runs
	return ret;
}
Vector<LSP::Location> Tree::goto_definition(const String &p_constant) {
	if (!constants.has(p_constant)) {
		return {};
	}
	const char *src = R"raw(
            (const_declaration (assignment name: (identifier) @declaration))
        )raw";
	uint32_t err_off;
	TSQueryError err_type;
	TSQuery *q = ts_query_new(tree_sitter_gdstyle(), src, strlen(src), &err_off, &err_type);
	if (!q) { /* err_off is a byte offset into the query string */
		print_error("in find go to definition %d at byte %u\n", (int)err_type, err_off);
		return {};
	}

	TSQueryCursor *cur = ts_query_cursor_new();
	ts_query_cursor_exec(cur, q, ts_tree_root_node(tree));

	TSQueryMatch m;
	Vector<LSP::Location> ret;
	while (ts_query_cursor_next_match(cur, &m)) {
		TSNode node = m.captures[0].node;
		if (text(node) != p_constant) {
			continue;
		}
		LSP::Location location;
		location.range = range(node);
		ret.push_back(location);
	}
	ts_query_cursor_delete(cur); // reuse the cursor for later runs
	return ret;
}
#endif
void Tree::print_ancestors(TSNode node) {
	TSNode _parent = node;
	print_line(ts_node_type(node), ":");
	while (!ts_node_is_null(_parent)) {
		_parent = ts_node_parent(_parent);
		if (ts_node_is_null(_parent)) {
			break;
		}
		print_line("\t", ts_node_type(_parent));
	}
}
void Tree::semantic_errors() {
	const char *src = "(assignment) @assign";
	uint32_t err_off;
	TSQueryError err_type;
	TSQuery *q = ts_query_new(tree_sitter_gdstyle(), src, strlen(src), &err_off, &err_type);
	if (!q) { /* err_off is a byte offset into the query string */
		print_error("query error %d at byte %u\n", (int)err_type, err_off);
		return;
	}

	TSQueryCursor *cur = ts_query_cursor_new();
	ts_query_cursor_exec(cur, q, ts_tree_root_node(tree));

	TSQueryMatch m;
	while (ts_query_cursor_next_match(cur, &m)) {
		TSNode node = m.captures[0].node;
		ParseError err = parse_value_errors(field(node, "value"));
		if (!err) {
			LSP::Diagnostic diag;
			diag.range = err.get_range();
			diag.message = err.get_message();
			diag.source = "gdstyle";
			diag.severity = LSP::DiagnosticSeverity::Error;
			diagnostics.push_back(diag);
		} else {
			Assignment assignment(node, *this);
			if (assignment.type.is_empty()) {
				//TODO: could try to get infered type from section;
				continue;
			}
			if (!TypeInfo(assignment.value).inherits_from(assignment.type)) {
				LSP::Diagnostic diag;
				diag.range = range(node);
				diag.message = vformat("Type Mismatch: tried assigning %s to %s", TypeInfo(assignment.value).type_hint, assignment.type);
				diag.source = "gdstyle";
				diag.severity = LSP::DiagnosticSeverity::Error;
				diagnostics.push_back(diag);
			}
		}
	}
	ts_query_cursor_delete(cur); // reuse the cursor for later runs
}

} //namespace GDStyle::Parser
