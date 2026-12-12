#include "../gdstyle_parser.h"
#include "../state.h"
#include "godot_cpp/variant/variant.hpp"
#include <tree_sitter/api.h>
using namespace godot;

namespace GDStyle::Parser::Nodes {
struct MemberAccess {
	Variant object;
	String property;
	static MemberAccess parse(TSNode n, const State &p_state) {
		ENSURE_NODE_IS_V(n, "member_access", MemberAccess());
		MemberAccess m;
		m.object = p_state.parse_value(field(n, "object"));
		m.property = p_state.text(field(n, "property"));
		return m;
	}
	Variant evaluate() {
		bool valid;
		Variant v = object.get_named(property, valid);
		print_line("OBJ: ", object, " Prop: ", property, " Value: ", v);
		return v;
	}
};
} //namespace GDStyle::Parser::Nodes
