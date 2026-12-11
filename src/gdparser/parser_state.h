#pragma once
#include "godot_cpp/classes/theme.hpp"
#include "godot_cpp/variant/string.hpp"
#include <tree_sitter/api.h>
using namespace godot;
struct ParserState {
private:
	String _src;

public:
	ParserState(String p_src);
	ParserState(TSNode p_root, String p_src);
	~ParserState();
	CharString src;
	Ref<Theme> theme;
	HashMap<String, Variant> constants;
	String text(TSNode n) const;
	Variant parse_value(TSNode n) const;
	void get_constants(TSNode p_root);
};
