#include "utils.h"
#include "godot_cpp/core/error_macros.hpp"
namespace GDStyle::Parser::Nodes {
bool node_is(TSNode node, const char *token) {
	return strcmp(ts_node_type(node), token) == 0;
}
TSNode find_closest(TSNode node, const char *p_node_type) {
	using namespace godot;
	ERR_FAIL_COND_V_MSG(ts_node_is_null(node), TSNode(), "Could not parse null TSNode");
	TSNode parent = node;
	while (!ts_node_is_null(parent)) {
		if (ts_node_is_null(parent)) {
			break;
		}
		if (node_is(parent, p_node_type)) {
			return parent;
		}
		parent = ts_node_parent(parent);
	}
	return parent;
}
TSNode find_ancestor(TSNode node, const char *p_node_type) {
	using namespace godot;
	ERR_FAIL_COND_V_MSG(ts_node_is_null(node), TSNode(), "Could not parse null TSNode");
	TSNode parent = node;
	while (!ts_node_is_null(parent)) {
		parent = ts_node_parent(parent);
		if (ts_node_is_null(parent)) {
			break;
		}
		if (node_is(parent, p_node_type)) {
			return parent;
		}
	}
	return parent;
}
bool has_ancestor(TSNode node, const char *p_node_type) {
	ERR_FAIL_COND_V_MSG(ts_node_is_null(node), false, "Could not parse null TSNode");
	TSNode parent = node;
	while (!ts_node_is_null(parent)) {
		parent = ts_node_parent(parent);
		if (ts_node_is_null(parent)) {
			break;
		}
		if (node_is(parent, p_node_type)) {
			return true;
		}
	}
	return false;
}
bool inherits_directly(TSNode p_node, PackedStringArray p_parents) {
	TSNode parent_node = p_node;
	for (auto parent : p_parents) {
		parent_node = ts_node_parent(parent_node);
		if (ts_node_is_null(parent_node)) {
			return false;
		}
		if (!node_is(parent_node, parent.utf8().ptr())) {
			return false;
		}
	}
	return true;
}
bool inherits_indirectly(TSNode p_node, PackedStringArray p_parents) {
	TSNode parent_node = p_node;
	int inherit_count = 0;
	while (!ts_node_is_null(parent_node)) {
		parent_node = ts_node_parent(parent_node);
		if (ts_node_is_null(parent_node)) {
			break;
		}
		if (node_is(parent_node, p_parents[inherit_count].utf8().ptr())) {
			inherit_count++;
		}
		if (inherit_count >= p_parents.size()) {
			return true;
		}
	}
	return inherit_count == p_parents.size();
}
TSNode field(TSNode n, CharStringView p_name) {
	return ts_node_child_by_field_name(n, p_name.span.ptr(), p_name.span.size());
}
TSNode field(TSNode n, const char *p_name) {
	return ts_node_child_by_field_name(n, p_name, strlen(p_name));
}

godot::Theme::DataType get_data_type_from_section(const String &p_string) {
	if (p_string == "Colors") {
		return Theme::DATA_TYPE_COLOR;
	}
	if (p_string == "Constants") {
		return Theme::DATA_TYPE_CONSTANT;
	}
	if (p_string == "Fonts") {
		return Theme::DATA_TYPE_FONT;
	}
	if (p_string == "FontSizes") {
		return Theme::DATA_TYPE_FONT_SIZE;
	}
	if (p_string == "Sounds") {
		return Theme::DATA_TYPE_SOUND;
	}
	if (p_string == "Icons") {
		return Theme::DATA_TYPE_ICON;
	}
	if (p_string == "Styles") {
		return Theme::DATA_TYPE_STYLEBOX;
	}
	return Theme::DATA_TYPE_MAX;
}
LSP::Range range(TSNode node) {
	TSPoint start = ts_node_start_point(node);
	TSPoint end = ts_node_end_point(node);
	return LSP::Range(start.row, start.column, end.row, end.column);
}

TSNode field(TSNode n, const CharString &name) {
	return ts_node_child_by_field_name(n, name.get_data(), name.length());
}

} //namespace GDStyle::Parser::Nodes
