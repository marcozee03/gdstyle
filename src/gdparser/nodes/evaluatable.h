#pragma once
#include "gdparser/tree.h"
#include "godot_cpp/variant/string.hpp"
#include "lsp/godot_lsp.h"
#include "tree_sitter/api.h"
namespace GDStyle::Parser::Nodes {
using namespace godot;
class Evaluatable {
private:
	LSP::Range _range;

public:
	Evaluatable() = default;
	Evaluatable(TSNode node);
	virtual ParseError evaluate(const Tree &p_source, Variant &r_ret) = 0;
	ParseError OK();
	ParseError FAIL(const String &message = "");
	static ParseError OK(TSNode node);
	static ParseError FAIL(TSNode node, const String &message = "FAILED");
};
} //namespace GDStyle::Parser::Nodes
