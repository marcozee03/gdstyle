#include "evaluatable.h"
#include "gdparser/nodes/utils.h"
#include "gdparser/tree.h"
#include "godot_cpp/variant/variant.hpp"
#include <tree_sitter/api.h>
using namespace godot;

namespace GDStyle::Parser::Nodes {
struct MethodCall : public Evaluatable {
	Variant object;
	String method;
	Vector<Variant> args;
	MethodCall() = default;
	MethodCall(TSNode n, const Tree &p_source) : Evaluatable(n) {
		ENSURE_NODE_IS(n, "method_call");
		object = p_source.parse_value(field(n, "object"));
		method = p_source.text(field(n, "method")).stringify();
		uint32_t child_count = ts_node_named_child_count(n);
		for (uint32_t i = 2; i < child_count; i++) {
			TSNode child = ts_node_named_child(n, i);
			args.push_back(p_source.parse_value(child));
		}
	}

	virtual ParseError evaluate(const Tree &p_source, Variant &r_ret) override {
		LocalVector<const Variant *> pargs;
		pargs.reserve(args.size());
		for (int i = 0; i < args.size(); i++) {
			pargs.push_back(args.ptr() + i);
		}
		Variant ret;
		GDExtensionCallError error;
		object.callp(method, pargs.ptr(), args.size(), r_ret, error);
		switch (error.error) {
			case GDEXTENSION_CALL_OK:
				return OK();
			case GDEXTENSION_CALL_ERROR_INVALID_METHOD:
				return FAIL(vformat("Method: %s is invalid for object of type %s", method, TypeInfo(object).type_hint));
			case GDEXTENSION_CALL_ERROR_INVALID_ARGUMENT:
				return FAIL(vformat("Argument #%s is invalid", error.argument));
				break;
			case GDEXTENSION_CALL_ERROR_TOO_MANY_ARGUMENTS:
			case GDEXTENSION_CALL_ERROR_TOO_FEW_ARGUMENTS:
				return FAIL(vformat("Called %s with %s arguments. Expected %s", method, args.size(), error.expected));
			case GDEXTENSION_CALL_ERROR_INSTANCE_IS_NULL:
				return FAIL(vformat("Called %s on a null instance", method));
				break;
			case GDEXTENSION_CALL_ERROR_METHOD_NOT_CONST:
				return FAIL("Method not const");
				break;
		}
		return FAIL("Bug");
	}
};
} //namespace GDStyle::Parser::Nodes
