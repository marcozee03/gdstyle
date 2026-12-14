#include "assignment.h"
#include "gdparser/nodes/utils.h"
#include <tree_sitter/api.h>

namespace GDStyle::Parser::Nodes {
Assignment::Assignment(TSNode n, const Tree &p_state) {
	if (node_is(n, "const_declaration")) {
		n = ts_node_named_child(n, 0);
	}
	ENSURE_NODE_IS(n, "assignment");
	name = p_state.text(field(n, "name")).stringify();
	if (!ts_node_is_null(field(n, "type"))) {
		type = p_state.text(field(n, "type")).stringify();
	}
	value = p_state.parse_value(field(n, "value"));
}

} //namespace GDStyle::Parser::Nodes
