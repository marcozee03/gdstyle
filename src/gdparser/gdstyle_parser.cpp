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
TreeParser::Tree TreeParser::parse(const String &p_string) {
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
			if (p_flags & ResourceLoader::CACHE_MODE_REPLACE) {
				res->take_over_path(path);
			} else {
				res->set_path(path);
			}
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
TreeParser::Tree::Tree(TSTree *p_tree, const String &p_string) : src(p_string), tree(p_tree) {
	char_src = src.utf8();
}
TreeParser::Tree::Tree(TSParser *parser, const String &p_string) : src(p_string) {
	char_src = src.utf8();
	tree = ts_parser_parse_string(parser, nullptr, char_src.ptr(), char_src.length());
}
TreeParser::Tree::Tree() : src(""), tree(nullptr) {
	char_src = src.utf8();
}
TreeParser::Tree &TreeParser::Tree::operator=(const Tree &p_other) {
	if (p_other.tree != nullptr) {
		tree = ts_tree_copy(p_other.tree);
	}
	char_src = p_other.char_src;
	src = p_other.src;
	return *this;
}
TreeParser::Tree::Tree(const Tree &p_other) {
	if (p_other.tree != nullptr) {
		tree = ts_tree_copy(p_other.tree);
	}
	char_src = p_other.char_src;
	src = p_other.src;
}
TreeParser::Tree::~Tree() {
	if (tree != nullptr) {
		ts_tree_delete(tree);
	}
}
TreeParser::Tree::operator TSTree *() {
	return tree;
}
} //namespace GDStyle::Parser
