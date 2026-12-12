#include "state.h"
#include "gdstyle_parser.h"
#include "godot_cpp/classes/resource_loader.hpp"
#include "nodes/assignment.h"
#include "nodes/member_access.h"
#include "nodes/method_call.h"
#include "nodes/object_initializer.h"
#include "nodes/variant_initializer.h"
namespace GDStyle::Parser {
using namespace Nodes;
void State::get_constants(TSNode p_root) {
	uint32_t count = ts_node_named_child_count(p_root);
	for (uint32_t i = 0; i < count; i++) {
		TSNode node = ts_node_named_child(p_root, i);
		if (node_is(node, "const_declaration")) {
			Assignment declaration = Assignment::parse_const_declaration(node, *this);
			if (!constants.has(declaration.name)) {
				constants[declaration.name] = declaration.value;
			} else {
				ERR_PRINT(vformat("constant %s cannot be reassigned", declaration.name));
			}
		}
	}
}
State::State(String p_src) {
	theme.instantiate();
	src = p_src.utf8();
}
State::State(TSNode p_root, String p_src) : State(p_src) {
	get_constants(p_root);
}
State::~State() {}
godot::String State::text(TSNode n) const {
	ERR_FAIL_COND_V(ts_node_is_null(n), String());
	uint32_t s = ts_node_start_byte(n);
	uint32_t e = ts_node_end_byte(n);
	return String::utf8(src.get_data() + s, e - s);
}
godot::Variant State::parse_value(TSNode n) const {
	ERR_FAIL_COND_V(ts_node_is_null(n), Variant());
	if (node_is(n, "null")) {
		return Ref<Resource>();
	}
	if (node_is(n, "string")) {
		auto str = text(n);
		// Remove quotes
		str = str.substr(1, str.length() - 2);
		if (str.begins_with("uid://") || str.begins_with("res://")) {
			return ResourceLoader::get_singleton()->load(str);
		}
		return str;
	}
	if (node_is(n, "boolean")) {
		String str = text(n);
		return str == "true";
	}
	if (node_is(n, "float")) {
		String str = text(n);
		return str.to_float();
	}

	if (node_is(n, "integer")) {
		String str = text(n).remove_char('_');
		if (str.begins_with("0x") || str.begins_with("-0x")) {
			return str.hex_to_int();
		} else if (str.begins_with("0b") || str.begins_with("-0b")) {
			return str.bin_to_int();
		}
		return str.to_int();
	}

	if (node_is(n, "reference")) {
		String name = text(n);
		if (constants.has(name)) {
			return constants[name];
		} else {
			ERR_PRINT(vformat("Undefined constant '%s'", name));
			return Variant();
		}
	}
	if (node_is(n, "color")) {
		String t = text(n);
		return Color::html(t.substr(1, t.length() - 2)); // strip the quotes
	}
	if (node_is(n, "object_initializer")) {
		ObjectInitializer initializer = ObjectInitializer::parse(n, *this);
		return initializer.to_value();
	}
	if (node_is(n, "variant_initializer")) {
		VariantInitializer initializer = VariantInitializer::parse(n, *this);
		return initializer.to_value();
	}
	if (node_is(n, "method_call")) {
		MethodCall call = MethodCall::parse(n, *this);
		return call.evaluate();
	}
	if (node_is(n, "member_access")) {
		MemberAccess member = MemberAccess::parse(n, *this);
		return member.evaluate();
	}
	return Variant();
}
} //namespace GDStyle::Parser
