#include "variant_initializer.h"
#include "gdparser/nodes/utils.h"
#include "godot_cpp/classes/expression.hpp"
#include "godot_cpp/variant/utility_functions.hpp"
#include "godot_cpp/variant/variant.hpp"

namespace GDStyle::Parser::Nodes {
VariantInitializer::VariantInitializer(TSNode node, const Tree &p_source) : Evaluatable(node) {
	ENSURE_NODE_IS(node, "variant_initializer");
	type = p_source.text(field(node, "type")).stringify();
	expression = p_source.text(node).stringify();
}
ParseError VariantInitializer::evaluate(const Tree &p_source, Variant &r_ret) {
	Ref<Expression> exp;
	exp.instantiate();
	exp->parse(expression);
	r_ret = exp->execute();
	if (exp->has_execute_failed()) {
		UtilityFunctions::str_to_var(expression);
		return FAIL(vformat("%s failed to execute: %s", expression, exp->get_error_text()));
	}
	return OK();
}

} //namespace GDStyle::Parser::Nodes
