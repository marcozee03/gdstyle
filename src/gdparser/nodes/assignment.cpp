#include "assignment.h"
#include "../gdstyle_parser.h"
#include <tree_sitter/api.h>

namespace GDStyle::Parser::Nodes {
Assignment Assignment::parse(TSNode n, const State &p_state) {
	ENSURE_NODE_IS_V(n, "assignment", Assignment());
	Assignment d;
	d.name = p_state.text(field(n, "name"));
	if (!ts_node_is_null(field(n, "type"))) {
		d.type = p_state.text(field(n, "type"));
	}
	d.value = p_state.parse_value(field(n, "value"));
	return d;
}
Assignment Assignment::parse_const_declaration(TSNode n, const State &p_state) {
	ENSURE_NODE_IS_V(n, "const_declaration", Assignment());
	uint32_t child_count = ts_node_named_child_count(n);
	for (uint32_t i = 0; i < child_count; i++) {
		TSNode child = ts_node_named_child(n, i);
		if (node_is(child, "assignment")) {
			return Assignment::parse(child, p_state);
		};
	}
	return Assignment();
}
} //namespace GDStyle::Parser::Nodes
