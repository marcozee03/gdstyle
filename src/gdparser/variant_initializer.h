#include "gdparser/parser_state.h"
#include "godot_cpp/variant/string.hpp"
#include <tree_sitter/api.h>
using namespace godot;
struct VariantInitializer {
	String type;
	String expression;
	static VariantInitializer parse(TSNode node, const ParserState &p_state);
	Variant to_value();
};
