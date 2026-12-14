#include "evaluatable.h"
#include "gdparser/tree.h"
#include "godot_cpp/variant/string.hpp"
#include <tree_sitter/api.h>
using namespace godot;

namespace GDStyle::Parser::Nodes {
struct VariantInitializer : public Evaluatable {
	String type;
	String expression;
	VariantInitializer(TSNode node, const Tree &p_source);
	virtual ParseError evaluate(const Tree &p_source, Variant &r_ret) override;
};
} //namespace GDStyle::Parser::Nodes
