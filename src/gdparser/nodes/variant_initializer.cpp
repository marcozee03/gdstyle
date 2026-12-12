#include "variant_initializer.h"
#include "../gdstyle_parser.h"
#include "godot_cpp/classes/expression.hpp"
#include "godot_cpp/variant/utility_functions.hpp"
#include "godot_cpp/variant/variant.hpp"

namespace GDStyle::Parser::Nodes {
VariantInitializer VariantInitializer::parse(TSNode node, const State &p_state) {
	ENSURE_NODE_IS_V(node, "variant_initializer", VariantInitializer());
	VariantInitializer call;
	call.type = p_state.text(field(node, "type"));
	call.expression = p_state.text(node);
	return call;
}
godot::Variant VariantInitializer::to_value() {
	Ref<Expression> exp;
	exp.instantiate();
	exp->parse(expression);
	Variant var = exp->execute();
	if (exp->has_execute_failed()) {
		UtilityFunctions::str_to_var(expression);
		print_error("Failure from " + expression);
	}
	return var;
}
} //namespace GDStyle::Parser::Nodes
