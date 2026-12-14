#pragma once
#include "../tree.h"
#include "godot_cpp/variant/string.hpp"
#include "godot_cpp/variant/variant.hpp"
#include <tree_sitter/api.h>
using namespace godot;
namespace GDStyle::Parser::Nodes {
struct Assignment {
	String name = "";
	String type = "";
	Variant value;
	Assignment() = default;
	Assignment(TSNode n, const Tree &p_source);
};
} //namespace GDStyle::Parser::Nodes
