#include "object_initializer.h"
#include "../gdstyle_parser.h"
#include "godot_cpp/classes/expression.hpp"
#include "godot_cpp/classes/project_settings.hpp"
#include "godot_cpp/classes/resource_loader.hpp"
#include "godot_cpp/classes/script.hpp"
#include "godot_cpp/core/class_db.hpp"
#include "godot_cpp/variant/variant.hpp"

namespace GDStyle::Parser::Nodes {
ObjectInitializer ObjectInitializer::parse(TSNode node, const State &p_state) {
	ENSURE_NODE_IS_V(node, "object_initializer", ObjectInitializer());
	ObjectInitializer call;
	call.type = p_state.text(field(node, "type"));

	uint32_t count = ts_node_named_child_count(node);
	for (uint32_t i = 0; i < count; i++) {
		auto child = ts_node_named_child(node, i);
		if (node_is(child, "assignment")) {
			call.arguments.push_back(Assignment::parse(child, p_state));
		}
	}
	return call;
}
godot::Variant ObjectInitializer::to_value() {
	if (ClassDB::get_class_list().has(type)) {
		Variant obj = ClassDB::instantiate(type);
		for (auto arg : arguments) {
			obj.set(arg.name, arg.value);
		}
		Ref<Resource> res = obj;
		if (res.is_valid()) {
			if (res->get_scene_unique_id().is_empty()) {
				res->set_scene_unique_id(res->generate_scene_unique_id());
			}
		}
		return obj;
	}
	TypedArray<Dictionary> class_list = ProjectSettings::get_singleton()->get_global_class_list();
	for (auto obj : class_list) {
		Dictionary dict = obj;
		if (dict["class"] == type) {
			Ref<Script> script = ResourceLoader::get_singleton()->load(dict["path"]);
			script->initialize_class();
			Variant obj = script->call("new");
			for (auto arg : arguments) {
				obj.set(arg.name, arg.value);
			}
			return obj;
		}
	}
	Ref<Expression> exp;
	exp.instantiate();
	exp->parse(type + "()");
	Variant var = exp->execute();
	if (exp->has_execute_failed()) {
		print_error("Failure trying to initialize " + type);
		return Variant();
	}
	for (auto arg : arguments) {
		bool valid;
		var.set_named(arg.name, arg.value, valid);
	}
	return var;
}
} //namespace GDStyle::Parser::Nodes
