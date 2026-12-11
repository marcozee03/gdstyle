#pragma once
#include "gdparser/parser_state.h"
#include "godot_cpp/classes/ref.hpp"
#include "godot_cpp/classes/theme.hpp"
#include <tree_sitter/api.h>
#include <cstring>
using namespace godot;
extern "C" const TSLanguage *tree_sitter_gdstyle(void);
static bool node_is(TSNode node, const char *token) {
	return strcmp(ts_node_type(node), token) == 0;
}

#define ENSURE_NODE_IS_V(node, node_type, ret)                                      \
	ERR_FAIL_COND_V_MSG(ts_node_is_null(node), ret, "Could not parse null TSNode"); \
	ERR_FAIL_COND_V_MSG(!node_is(node, node_type), ret, "Node is not " node_type);

TSNode field(TSNode n, const CharString &name);
Variant parse_contructor(TSNode n, const ParserState &p_state);

Ref<Theme> parse_gdstyle(const String &p_string);
