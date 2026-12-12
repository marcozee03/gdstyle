#include "named_argument.h"
#include "../gdstyle_parser.h"

namespace GDStyle::Parser::Nodes {
NamedArgument NamedArgument::parse(TSNode n, const State &p_state) {
	ENSURE_NODE_IS_V(n, "named_argument", NamedArgument());
	NamedArgument na;
	na.name = p_state.text(field(n, "name"));
	na.value = p_state.parse_value(field(n, "value"));
	return na;
}
} //namespace GDStyle::Parser::Nodes
