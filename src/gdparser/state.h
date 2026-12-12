#pragma once
#include "godot_cpp/classes/theme.hpp"
#include "godot_cpp/variant/string.hpp"
#include <tree_sitter/api.h>
using namespace godot;
namespace GDStyle::Parser {
struct State {
public:
	State(String p_src);
	State(TSNode p_root, String p_src);
	~State();
	CharString src;
	Ref<Theme> theme;
	HashMap<String, Variant> constants;
	String text(TSNode n) const;
	Variant parse_value(TSNode n) const;
	void get_constants(TSNode p_root);
};
} //namespace GDStyle::Parser
