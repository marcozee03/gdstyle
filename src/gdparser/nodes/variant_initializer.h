#include "gdparser/state.h"
#include "godot_cpp/variant/string.hpp"
#include <tree_sitter/api.h>
using namespace godot;

namespace GDStyle::Parser::Nodes {
struct VariantInitializer {
	String type;
	String expression;
	static VariantInitializer parse(TSNode node, const State &p_state);
	Variant to_value();
};
} //namespace GDStyle::Parser::Nodes
