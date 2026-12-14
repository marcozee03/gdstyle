#pragma once
#include "../char_string_view.h"
#include "godot_cpp/classes/theme.hpp"
#include "godot_cpp/variant/packed_string_array.hpp"
#include "lsp/godot_lsp.h"
#include <tree_sitter/api.h>
namespace GDStyle::Parser::Nodes {

using namespace godot;
bool node_is(TSNode node, const char *token);
TSNode find_closest(TSNode node, const char *p_node_type);
TSNode find_ancestor(TSNode node, const char *p_node_type);
bool has_ancestor(TSNode node, const char *p_node_type);

bool inherits_directly(TSNode p_node, PackedStringArray p_parents);
bool inherits_indirectly(TSNode p_node, PackedStringArray p_parents);

TSNode field(TSNode n, const CharString &name);
TSNode field(TSNode n, CharStringView p_name);
TSNode field(TSNode n, const char *p_name);
Theme::DataType get_data_type_from_section(const String &p_string);
#define ENSURE_NODE_IS(node, node_type)                                      \
	ERR_FAIL_COND_MSG(ts_node_is_null(node), "Could not parse null TSNode"); \
	ERR_FAIL_COND_MSG(!node_is(node, node_type), vformat("Node is not " node_type " is %s", ts_node_type(node)));

#define ENSURE_NODE_IS_V(node, node_type, ret)                                      \
	ERR_FAIL_COND_V_MSG(ts_node_is_null(node), ret, "Could not parse null TSNode"); \
	ERR_FAIL_COND_V_MSG(!node_is(node, node_type), ret, vformat("Node is not " node_type " is %s", ts_node_type(node)));
constexpr const char *get_section_name_from_data_type(Theme::DataType p_data_type) {
	switch (p_data_type) {
		case Theme::DATA_TYPE_COLOR:
			return "Colors";
		case Theme::DATA_TYPE_CONSTANT:
			return "Constants";
		case Theme::DATA_TYPE_FONT:
			return "Fonts";
		case Theme::DATA_TYPE_FONT_SIZE:
			return "FontSizes";
		case Theme::DATA_TYPE_ICON:
			return "Icons";
		case Theme::DATA_TYPE_STYLEBOX:
			return "Styles";
		case Theme::DATA_TYPE_SOUND:
			return "Sounds";
		default:
			return "Unknowns";
	}
}
LSP::Range range(TSNode node);

} //namespace GDStyle::Parser::Nodes
