#include "godot_cpp/classes/resource.hpp"
#include "godot_cpp/variant/color.hpp"
#include "godot_cpp/variant/packed_byte_array.hpp"
#include "godot_cpp/variant/string.hpp"
#include "godot_cpp/variant/variant.hpp"
namespace GDStyle::Parser {

using namespace godot;
String serialize_variant_or_resource(const Variant &p_var);
String format_resource(const String p_serialized_resource, int indent_level = 0, const String &p_indent = "    ");
String serialize_variant_or_resource(const Variant &p_var);
String serialize_resource(Ref<Resource> p_res, bool embed_using_scene_unique_id = true, const String &p_indent = "    ");
} //namespace GDStyle::Parser
