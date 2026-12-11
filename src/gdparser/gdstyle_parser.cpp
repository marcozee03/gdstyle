#include "gdstyle_parser.h"
#include "godot_cpp/classes/font.hpp"
#include "theme_declaration.h"
TSNode field(TSNode n, const CharString &name) {
	return ts_node_child_by_field_name(n, name.get_data(), name.length());
}
Ref<Theme> parse_gdstyle(const String &p_string) {
	TSParser *parser = ts_parser_new();
	ParserState state(p_string);
	ts_parser_set_language(parser, tree_sitter_gdstyle());

	TSTree *tree = ts_parser_parse_string(parser, nullptr, state.src.get_data(), state.src.length());
	TSNode root = ts_tree_root_node(tree);

	state.get_constants(root);
	if (ts_node_has_error(root))
		print_error("syntax errors present");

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

	// walk(root, p_string, 0);

	ts_tree_delete(tree);
	ts_parser_delete(parser);
	return state.theme;
}
