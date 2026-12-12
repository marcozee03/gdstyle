#include "gdstyle_parser.h"
#include "godot_cpp/classes/file_access.hpp"
#include "godot_cpp/classes/font.hpp"
#include "godot_cpp/classes/resource_loader.hpp"
#include "nodes/theme_declaration.h"
namespace GDStyle::Parser {
using namespace Nodes;
TSNode field(TSNode n, const CharString &name) {
	return ts_node_child_by_field_name(n, name.get_data(), name.length());
}
TreeParser::TreeParser() {
	parser = ts_parser_new();
	ts_parser_set_language(parser, tree_sitter_gdstyle());
}
TreeParser::~TreeParser() {
	ts_parser_delete(parser);
}
Tree TreeParser::parse(const String &p_string) {
	return Tree(parser, p_string);
}

Ref<Theme> TreeParser::parse_gdstyle(const String &p_path, int p_flags) {
	String file_content = FileAccess::get_file_as_string(p_path);
	State state(file_content);

	Tree tree = parse(file_content);
	TSNode root = ts_tree_root_node(tree);

	state.get_constants(root);
	for (auto constants : state.constants) {
		Ref<Resource> res = constants.value;
		if (res.is_valid() && !res->get_scene_unique_id().is_empty()) {
			res->set_scene_unique_id(constants.key);
			String path = vformat("%s::%s", p_path, constants.key);
                        //HACK: this isn't ideal but it's good enough for handling resource reloading;
			res->take_over_path(path);
		}
	}
	if (ts_node_has_error(root)) {
		print_error("syntax errors present");
		return Variant();
	}

	uint32_t count = ts_node_named_child_count(root);
	if (state.constants.has("default_base_scale")) {
		state.theme->set_default_base_scale(static_cast<float>(state.constants["default_base_scale"]));
	}
	if (state.constants.has("default_font")) {
		state.theme->set_default_font(static_cast<Ref<Font>>(state.constants["default_font"]));
	}
	if (state.constants.has("default_font_size")) {
		state.theme->set_default_font_size(static_cast<int32_t>(state.constants["default_font_size"]));
	}
	for (uint32_t i = 0; i < count; i++) {
		TSNode node = ts_node_named_child(root, i);
		if (node_is(node, "theme_declaration")) {
			auto declaration = ThemeDeclaration::parse(node, state);
			declaration.apply_to_theme(state);
		}
	}

	return state.theme;
}
godot::Vector<LSP::CompletionItem> TreeParser::list_builtins(const String &p_parent_class) {
	Vector<LSP::CompletionItem> controls;
	for (auto child : ClassDB::get_inheriters_from_class(p_parent_class)) {
		LSP::CompletionItem comp;
		comp.label = child;
		comp.kind = LSP::CompletionItemKind::Class;
		controls.push_back(comp);
	}
	return controls;
}
godot::Vector<LSP::CompletionItem> TreeParser::list_globals() {
	Vector<LSP::CompletionItem> controls;
	for (auto var : ProjectSettings::get_singleton()->get_global_class_list()) {
		Dictionary dict = var;
		LSP::CompletionItem comp;
		comp.label = dict["class"];
		comp.detail = "extends " + dict["base"].stringify();
		comp.kind = LSP::CompletionItemKind::Class;
		comp.documentation = vformat("**%s** extends **%s**\n\n---\n\n%s\n%s", dict["name"], dict["base"], dict["language"], dict["path"]);
		controls.push_back(comp);
	}
	return controls;
}

Tree::Tree(TSTree *p_tree, const String &p_string) : src(p_string), char_src(p_string.utf8()), tree(p_tree) {
	walk(ts_tree_root_node(tree));
}
Tree::Tree(TSParser *parser, const String &p_string) : src(p_string), char_src(src.utf8()) {
	tree = ts_parser_parse_string(parser, nullptr, char_src.ptr(), char_src.length());
	walk(ts_tree_root_node(tree));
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

	bool at_line_end = start_byte >= char_src.length() || char_src[start_byte] == '\n' || char_src[start_byte] == '\r';
	if (at_line_end && r_start.column > 0) {
		uint32_t b = start_byte;
		do {
			b--;
			r_start.column--;
		} while (b > 0 && r_start.column > 0 && is_continuation_byte(char_src[b]));
	} else {
		r_end.column += (start_byte < char_src.length()) ? utf8_sequence_length(char_src[start_byte]) : 1;
	}
}
godot::String Tree::snippet(TSNode p_node) {
	uint32_t start = ts_node_start_byte(p_node);
	uint32_t end = ts_node_end_byte(p_node);
	if (start >= char_src.length()) {
		return String();
	}
	if (end > char_src.length()) {
		end = char_src.length();
	}

	uint32_t n = 0;
	while (start + n < end && char_src[start + n] != '\n' && char_src[start + n] != '\r' && n < MAX_SNIPPET_BYTES) {
		n++;
	}
	// Don't cut a multi-byte character in half.
	while (n > 0 && start + n < end && is_continuation_byte(char_src[start + n])) {
		n--;
	}
	return String::utf8(char_src.ptr() + start, n);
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

Tree::Tree() : src(""), tree(nullptr), char_src("") {
}
Tree &Tree::operator=(const Tree &p_other) {
	if (p_other.tree != nullptr) {
		tree = ts_tree_copy(p_other.tree);
	}
	char_src = p_other.char_src;
	src = p_other.src;
	diagnostics = p_other.diagnostics;
	return *this;
}

Tree::Tree(const Tree &p_other) {
	if (p_other.tree != nullptr) {
		tree = ts_tree_copy(p_other.tree);
	}
	char_src = p_other.char_src;
	src = p_other.src;
	diagnostics = p_other.diagnostics;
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

} //namespace GDStyle::Parser
