#include "type_info.h"
#include "godot_cpp/classes/object.hpp"
namespace GDStyle::Parser {
TypeInfo::TypeInfo(const Variant &variant) {
	type = variant.get_type();
	if (variant.get_type() == Variant::OBJECT) {
		Object *obj = variant.get_validated_object();
		if (obj != nullptr) {
			type_hint = obj->get_class();
		} else {
			type_hint = "null";
		}
	} else {
		type_hint = Variant::get_type_name(type);
	}
}
TypeInfo::TypeInfo(const PropertyInfo &p_prop_info) {
	type = p_prop_info.type;
	if (p_prop_info.type == Variant::OBJECT) {
		type_hint = p_prop_info.class_name;
	} else {
		type_hint = Variant::get_type_name(type);
	}
}
bool TypeInfo::operator==(const TypeInfo &p_other) {
	return type == p_other.type && type_hint == p_other.type_hint;
}

bool TypeInfo::operator!=(const TypeInfo &p_other) {
	return type != p_other.type || type_hint != p_other.type_hint;
}
bool TypeInfo::inherits_from(const TypeInfo &p_other) {
	if (type != p_other.type) {
		return false;
	}
	if (type == Variant::OBJECT) {
		if (p_other.type_hint == "null") {
			return true;
		}
		return type_hint == p_other.type_hint || ClassDB::is_parent_class(type_hint, p_other.type_hint);
	}
	return true;
}
bool TypeInfo::inherits_from(const String &class_name) {
	Variant::Type vtype = Variant::get_type_by_name(class_name);
	if (vtype == Variant::VARIANT_MAX) {
		return type_hint == class_name || class_name == "null" || ClassDB::is_parent_class(type_hint, class_name);
	}
	return vtype == type;
}

} //namespace GDStyle::Parser
