#pragma once
#include "godot_cpp/variant/string.hpp"
#include "godot_cpp/variant/variant.hpp"
#include "parser_state.h"
struct NamedArgument {
	String name;
	Variant value;
	static NamedArgument parse(TSNode n, const ParserState &p_state);
};
