#include "evaluatable.h"
#include "gdparser/nodes/utils.h"
#include "gdparser/tree.h"
#include "godot_cpp/variant/variant.hpp"
#include <tree_sitter/api.h>
using namespace godot;

namespace GDStyle::Parser::Nodes {
struct MemberAccess : public Evaluatable {
	Variant object;
	String property;
	MemberAccess(TSNode n, const Tree &p_source) : Evaluatable(n) {
		ENSURE_NODE_IS(n, "member_access");
		object = p_source.parse_value(field(n, "object"));
		property = p_source.text(field(n, "property")).stringify();
	}
	Variant evaluate() {
		bool valid;
		Variant v = object.get_named(property, valid);
		return v;
	}
	virtual ParseError evaluate(const Tree &p_source, Variant &r_ret) override {
		bool valid;
		r_ret = object.get_named(property, valid);
		if (valid) {
			return OK();
		}
		return FAIL(vformat("Member %s does not exist on object of type %s", property, TypeInfo(object).type_hint));
	}
};
} //namespace GDStyle::Parser::Nodes
