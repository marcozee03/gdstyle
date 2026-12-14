#include "godot_cpp/core/class_db.hpp"
#include "godot_cpp/core/property_info.hpp"
#include "godot_cpp/variant/variant.hpp"
using namespace godot;
namespace GDStyle::Parser {
struct TypeInfo {
	Variant::Type type;
	String type_hint;
	TypeInfo() = default;
	TypeInfo(const Variant &variant);
	TypeInfo(const PropertyInfo &p_prop_info);
	bool operator==(const TypeInfo &p_other);
	bool operator!=(const TypeInfo &p_other);
	bool inherits_from(const TypeInfo &p_other);
	bool inherits_from(const String &class_name);
};
} //namespace GDStyle::Parser
