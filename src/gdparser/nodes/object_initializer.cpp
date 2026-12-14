#include "object_initializer.h"
#include "gdparser/nodes/utils.h"
#include "godot_cpp/classes/expression.hpp"
#include "godot_cpp/classes/project_settings.hpp"
#include "godot_cpp/classes/resource_loader.hpp"
#include "godot_cpp/classes/script.hpp"
#include "godot_cpp/core/class_db.hpp"
#include "godot_cpp/variant/variant.hpp"

namespace GDStyle::Parser::Nodes {
ObjectInitializer::ObjectInitializer(TSNode node, const Tree &p_state) {
	ENSURE_NODE_IS(node, "object_initializer");
	type = p_state.text(field(node, "type")).stringify();

	uint32_t count = ts_node_named_child_count(node);
	for (uint32_t i = 0; i < count; i++) {
		auto child = ts_node_named_child(node, i);
		if (node_is(child, "assignment")) {
			arguments.push_back(Assignment(child, p_state));
		}
	}
}
ParseError ObjectInitializer::evaluate(const Tree &p_source, Variant &r_ret) {
	if (ClassDB::get_class_list().has(type)) {
		r_ret = ClassDB::instantiate(type);
		for (auto arg : arguments) {
			r_ret.set(arg.name, arg.value);
		}
		Ref<Resource> res = r_ret;
		if (res.is_valid()) {
			if (res->get_scene_unique_id().is_empty()) {
				res->set_scene_unique_id(res->generate_scene_unique_id());
			}
		}
		return OK();
	}
	TypedArray<Dictionary> class_list = ProjectSettings::get_singleton()->get_global_class_list();
	for (auto obj : class_list) {
		Dictionary dict = obj;
		if (dict["class"] == type) {
			Ref<Script> script = ResourceLoader::get_singleton()->load(dict["path"]);
			script->initialize_class();
			r_ret = script->call("new");
			for (auto arg : arguments) {
				obj.set(arg.name, arg.value);
			}
			return OK();
		}
	}
	Ref<Expression> exp;
	exp.instantiate();
	exp->parse(type + "()");
	r_ret = exp->execute();
	if (exp->has_execute_failed()) {
		r_ret = Ref<Resource>();
		return FAIL(vformat("%s failed to create object of type %s", type));
	}
	for (auto arg : arguments) {
		bool valid;
		r_ret.set_named(arg.name, arg.value, valid);
	}
	return OK();
};
} //namespace GDStyle::Parser::Nodes
