#include "assignment.h"
#include "gdparser/nodes/evaluatable.h"
#include "godot_cpp/variant/string.hpp"
#include <tree_sitter/api.h>
using namespace godot;
namespace GDStyle::Parser::Nodes {
struct ObjectInitializer : public Evaluatable {
	String type;
	Vector<Assignment> arguments;
	ObjectInitializer() = default;
	ObjectInitializer(TSNode node, const Tree &p_source);
	Variant to_value();

	virtual ParseError evaluate(const Tree &p_source, Variant &r_ret) override;
};
} //namespace GDStyle::Parser::Nodes
