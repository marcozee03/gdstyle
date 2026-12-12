#include "assignment.h"
#include "godot_cpp/variant/string.hpp"
#include <tree_sitter/api.h>
using namespace godot;
namespace GDStyle::Parser::Nodes {
struct ObjectInitializer {
	String type;
	Vector<Assignment> arguments;
	static ObjectInitializer parse(TSNode node, const State &p_state);
	Variant to_value();
};
} //namespace GDStyle::Parser::Nodes
