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
		return ret;
	}
};
} //namespace GDStyle::Parser::Nodes
