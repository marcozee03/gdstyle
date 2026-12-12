#pragma once
#include "../state.h"
#include "godot_cpp/variant/string.hpp"
#include "godot_cpp/variant/variant.hpp"
#include <tree_sitter/api.h>
using namespace godot;
namespace GDStyle::Parser::Nodes {
struct Assignment {
	String name = "";
	String type = "";
	Variant value;
	static Assignment parse(TSNode n, const State &p_state);
	static Assignment parse_const_declaration(TSNode n, const State &p_state);
};
} //namespace GDStyle::Parser::Nodes
