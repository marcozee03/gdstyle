#include "serializer.h"
#include "godot_cpp/classes/resource.hpp"
#include "godot_cpp/classes/resource_uid.hpp"
namespace GDStyle::Parser {

using namespace godot;
bool should_serialize(const PropertyInfo &p_propinfo, const Ref<Resource> &p_res) {
	if (!(p_propinfo.usage & PROPERTY_USAGE_STORAGE)) {
		return false;
	}
	Variant default_value = ClassDB::class_get_property_default_value(p_res->get_class(), p_propinfo.name);
	Variant value = p_res->get(p_propinfo.name);
	return value != default_value;
}
String serialize_resource(Ref<Resource> p_res, bool embed_using_scene_unique_id, const String &p_indent) {
	if (p_res.is_null()) {
		return "null";
	}
	String uid = ResourceUID::get_singleton()->path_to_uid(p_res->get_path());
	if (uid != p_res->get_path()) {
		return '"' + uid + '"';
	} else if (p_res->is_built_in()) {
		if (embed_using_scene_unique_id && !p_res->get_scene_unique_id().is_empty()) {
			print_line("Ser Scene Unique ID", p_res->get_scene_unique_id());
			return p_res->get_scene_unique_id();
		}
		//Embedded Resource;
		String buffer;
		buffer += p_res->get_class();
		buffer += "{\n";
		bool first = true;
		print_line("Scene Unique ID:", p_res->get_scene_unique_id());
		for (auto obj : p_res->get_property_list()) {
			PropertyInfo prop = PropertyInfo::from_dict(obj);
			if (!should_serialize(prop, p_res)) {
				continue;
			}
			if (!first) {
				buffer += ",\n";
			}
			buffer += vformat("%s%s = %s", p_indent, prop.name, format_resource(serialize_variant_or_resource(p_res->get(prop.name))));
			first = false;
		}
		buffer += '\n';
		buffer += '}';
		return buffer;
	} else {
		return '"' + p_res->get_path() + '"';
	}
	return "null";
}
String serialize_variant_or_resource(const Variant &p_var) {
	switch (p_var.get_type()) {
		case Variant::OBJECT: {
			Ref<Resource> res = p_var;
			if (res.is_valid()) {
				return serialize_resource(res);
			}
		} break;
		case Variant::COLOR: {
			Color color = p_var;
			return vformat("\"#%s\"", color.to_html());
		} break;
		default:
			return UtilityFunctions::var_to_str(p_var);
			break;
	}
	return "null # Tried to serialize unsupported type";
}

godot::String format_resource(const String p_serialized_resource, int indent_level, const String &p_indent) {
	int newline_index = p_serialized_resource.find("\n");
	if (newline_index == -1) {
		return p_serialized_resource;
	}
	String to_format = p_serialized_resource.substr(newline_index);
	for (int i = 0; i < indent_level; i++) {
		to_format = to_format.indent(p_indent);
	}
	return p_serialized_resource.get_slice("\n", 0) + to_format;
}

} //namespace GDStyle::Parser
