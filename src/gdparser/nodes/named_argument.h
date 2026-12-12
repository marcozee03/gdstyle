#pragma once
#include "../state.h"
#include "godot_cpp/variant/string.hpp"
#include "godot_cpp/variant/variant.hpp"
namespace GDStyle::Parser::Nodes {
struct NamedArgument {
	String name;
	Variant value;
	static NamedArgument parse(TSNode n, const State &p_state);
};
} //namespace GDStyle::Parser::Nodes
