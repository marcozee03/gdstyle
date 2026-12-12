#include "gdparser/nodes/named_argument.h"
#include "godot_cpp/variant/string.hpp"
#include <tree_sitter/api.h>
using namespace godot;
namespace GDStyle::Parser::Nodes {
struct CallExpression {
	String type;
	Vector<NamedArgument> arguments;
	static CallExpression parse(TSNode node, const State &p_state);
	Variant to_value();
};
} //namespace GDStyle::Parser::Nodes
