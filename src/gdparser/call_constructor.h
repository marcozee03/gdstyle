#include "gdparser/named_argument.h"
#include "godot_cpp/variant/string.hpp"
#include <tree_sitter/api.h>
using namespace godot;
struct CallExpression {
	String type;
	Vector<NamedArgument> arguments;
	static CallExpression parse(TSNode node, const ParserState &p_state);
	Variant to_value();
};
