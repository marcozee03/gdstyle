#pragma once
#include "godot_cpp/variant/string.hpp"
#include "godot_cpp/variant/variant.hpp"
#include "parser_state.h"
#include <tree_sitter/api.h>
using namespace godot;
struct Assignment {
	String name = "";
	String type = "";
	Variant value;
	static Assignment parse(TSNode n, const ParserState &p_state);
	static Assignment parse_const_declaration(TSNode n, const ParserState &p_state);
};
