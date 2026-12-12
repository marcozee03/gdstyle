#include "../state.h"
#include "gdparser/gdstyle_parser.h"
#include "godot_cpp/variant/variant.hpp"
#include <tree_sitter/api.h>
using namespace godot;

namespace GDStyle::Parser::Nodes {
struct MethodCall {
	Variant object;
	String method;
	Vector<Variant> args;
	static MethodCall parse(TSNode n, const State &p_state) {
		ENSURE_NODE_IS_V(n, "method_call", MethodCall());
		MethodCall m;
		m.object = p_state.parse_value(field(n, "object"));
		m.method = p_state.text(field(n, "method"));
		uint32_t child_count = ts_node_named_child_count(n);
		for (uint32_t i = 2; i < child_count; i++) {
			TSNode child = ts_node_named_child(n, i);
			m.args.push_back(p_state.parse_value(child));
		}
		// print_line("Method:", m.object, ".", m.method, "(", m.args, ")");
		return m;
	}
	Variant evaluate() {
		LocalVector<const Variant *> pargs;
		pargs.reserve(args.size());
		for (int i = 0; i < args.size(); i++) {
			pargs.push_back(args.ptr() + i);
		}

		Variant ret;
		GDExtensionCallError error;
		object.callp(method, pargs.ptr(), args.size(), ret, error);
		switch (error.error) {
			case GDEXTENSION_CALL_OK:
				return ret;
			case GDEXTENSION_CALL_ERROR_INVALID_METHOD:
				print_error("Invalid Method");
			case GDEXTENSION_CALL_ERROR_INVALID_ARGUMENT:
				print_error("Invalid Argument");
			case GDEXTENSION_CALL_ERROR_TOO_MANY_ARGUMENTS:
				print_error("Too many arguments");
			case GDEXTENSION_CALL_ERROR_TOO_FEW_ARGUMENTS:
				print_error("Too few arguments");
			case GDEXTENSION_CALL_ERROR_INSTANCE_IS_NULL:
				print_error("Null Instance");
			case GDEXTENSION_CALL_ERROR_METHOD_NOT_CONST:
				print_error("Method not const");
				break;
		}
		return ret;
	}
};
} //namespace GDStyle::Parser::Nodes
