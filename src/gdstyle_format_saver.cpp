#include "gdstyle_format_saver.h"
#include "godot_cpp/classes/audio_stream.hpp"
#include "godot_cpp/classes/font.hpp"
#include "godot_cpp/classes/resource_uid.hpp"
#include "godot_cpp/classes/style_box.hpp"
#include "godot_cpp/classes/texture2d.hpp"
#include "godot_cpp/core/class_db.hpp"
void GDStyleFormatSaver::_indent(Ref<FileAccess> p_file, int depth, const String &p_indent) {
	for (int i = 0; i < depth; i++) {
		p_file->store_string(p_indent);
	}
}
void GDStyleFormatSaver::_store_resource(Ref<FileAccess> p_file, const String &name, Ref<Resource> p_res, int indent_level, const String &p_indent) {
	_indent(p_file, indent_level, p_indent);
	String uid = ResourceUID::get_singleton()->path_to_uid(p_res->get_path());
	print_line("UID: ", uid, " Path: ", p_res->get_path());
	if (uid != p_res->get_path()) {
		p_file->store_string(vformat("%s = \"%s\"", name, uid));
	} else if ((p_res->get_path().is_empty()) || p_res->get_path().contains("::")) {
		//Embedded Resource;
		print_line("Embedded: ", name, ":", p_res->get_class());
		p_file->store_line(vformat("%s = %s(", name, p_res->get_class()));
		indent_level++;
		bool first = true;
		for (auto obj : p_res->get_property_list()) {
			Dictionary prop = obj;
			if (!((BitField<PropertyUsageFlags>)(int)prop["usage"]).has_flag(godot::PROPERTY_USAGE_STORAGE)) {
				continue;
			}
			print_line("Revert: ", prop["name"], ":", p_res->property_can_revert(prop["name"]), "Value:", p_res->get(prop["name"]), " Default: ", p_res->property_get_revert(prop["name"]));

			Variant default_value = ClassDB::class_get_property_default_value(p_res->get_class(), prop["name"]);
			if (default_value == p_res->get(prop["name"])) {
				continue;
			}

			if (!first) {
				p_file->store_line(",");
			}
			_indent(p_file, indent_level, p_indent);
			switch ((Variant::Type)(int)prop["type"]) {
				case Variant::NIL:
				case Variant::BOOL:
				case Variant::INT:
				case Variant::FLOAT:
					p_file->store_string(vformat("%s = %s", prop["name"], p_res->get(prop["name"])));
					break;
				case Variant::NODE_PATH:
				case Variant::STRING:
				case Variant::STRING_NAME:
					p_file->store_string(vformat("%s = \"%s\"", prop["name"], p_res->get(prop["name"])));
					break;
				case Variant::VECTOR2:
				case Variant::VECTOR2I:
				case Variant::RECT2:
				case Variant::RECT2I:
				case Variant::VECTOR3:
				case Variant::VECTOR3I:
				case Variant::TRANSFORM2D:
				case Variant::VECTOR4:
				case Variant::VECTOR4I:
				case Variant::PLANE:
				case Variant::QUATERNION:
				case Variant::AABB:
				case Variant::BASIS:
				case Variant::TRANSFORM3D:
				case Variant::PROJECTION:
				case Variant::COLOR:
				case Variant::DICTIONARY:
				case Variant::ARRAY:
				case Variant::PACKED_BYTE_ARRAY:
				case Variant::PACKED_INT32_ARRAY:
				case Variant::PACKED_INT64_ARRAY:
				case Variant::PACKED_FLOAT32_ARRAY:
				case Variant::PACKED_FLOAT64_ARRAY:
				case Variant::PACKED_STRING_ARRAY:
				case Variant::PACKED_VECTOR2_ARRAY:
				case Variant::PACKED_VECTOR3_ARRAY:
				case Variant::PACKED_COLOR_ARRAY:
				case Variant::PACKED_VECTOR4_ARRAY: {
					String type_name = prop["name"].get_type_name((Variant::Type)(int)prop["type"]);
					p_file->store_string(vformat("%s = %s()", prop["name"], type_name));
				} break;
				case Variant::OBJECT:
					_store_resource(p_file, prop["name"], p_res->get(prop["name"]), indent_level, p_indent);
					break;
				case godot::Variant::RID:
				case godot::Variant::CALLABLE:
				case godot::Variant::SIGNAL:
				case godot::Variant::VARIANT_MAX:
					break;
			}
			first = false;
		}
		p_file->store_string("\n");
		_indent(p_file, indent_level, p_indent);
		p_file->store_string(")");
		indent_level--;
	} else {
		p_file->store_string(vformat("%s = \"%s\"", name, p_res->get_path()));
	}
}
void GDStyleFormatSaver::_bind_methods() {}
godot::Error GDStyleFormatSaver::_save(const Ref<Resource> &p_resource, const String &p_path, uint32_t p_flags) {
	Ref<Theme> theme = p_resource;
	if (!theme.is_valid())
		return FAILED;
	Ref<FileAccess> file = FileAccess::open(p_path, FileAccess::WRITE);
	int indent_level = 0;
	for (const String &type : theme->get_type_list()) {
		StringName base = theme->get_type_variation_base(type);
		if (base.is_empty()) {
			file->store_line(vformat("%s:", type));
		} else {
			file->store_line(vformat("%s extends %s:", type, base));
		}
		indent_level++;
		for (int i = 0; i < Theme::DATA_TYPE_MAX; i++) {
			switch ((Theme::DataType)i) {
				case Theme::DATA_TYPE_COLOR: {
					_indent(file, indent_level);
					file->store_line("Colors:");
					indent_level++;
					bool first = true;
					for (const String &color : theme->get_theme_item_list((Theme::DataType)i, type)) {
						if (!first) {
							file->store_line(",");
						}
						_indent(file, indent_level);
						file->store_string(vformat("%s = \"#%s\"", color, theme->get_color(color, type).to_html()));
						first = false;
					}
					file->store_line("");
					indent_level--;
				} break;
				case Theme::DATA_TYPE_CONSTANT: {
					_indent(file, indent_level);
					file->store_line("Constants:");
					indent_level++;
					bool first = true;
					for (const String &constant : theme->get_theme_item_list((Theme::DataType)i, type)) {
						if (!first) {
							file->store_line(",");
						}
						_indent(file, indent_level);
						file->store_string(vformat("%s = %s", constant, theme->get_constant(constant, type)));
						first = false;
					}
					file->store_line("");
					indent_level--;
				} break;
				case Theme::DATA_TYPE_FONT: {
					_indent(file, indent_level);
					file->store_line("Fonts:");
					indent_level++;
					bool first = true;
					for (const String &font_name : theme->get_theme_item_list((Theme::DataType)i, type)) {
						if (!first) {
							file->store_line(",");
						}
						_store_resource(file, font_name, theme->get_font(font_name, type), indent_level);
						first = false;
					}
					file->store_line("");
					indent_level--;
				} break;
				case Theme::DATA_TYPE_FONT_SIZE: {
					_indent(file, indent_level);
					file->store_line("FontSizes:");
					indent_level++;
					bool first = true;
					for (const String &font_size : theme->get_theme_item_list((Theme::DataType)i, type)) {
						if (!first) {
							file->store_line(",");
						}
						_indent(file, indent_level);
						file->store_string(vformat("%s = %s", font_size, theme->get_font_size(font_size, type)));
						first = false;
					}
					file->store_line("");
					indent_level--;
				} break;
				case Theme::DATA_TYPE_ICON: {
					_indent(file, indent_level);
					file->store_line("Icons:");
					indent_level++;
					bool first = true;
					for (const String &stylebox_name : theme->get_theme_item_list((Theme::DataType)i, type)) {
						if (!first) {
							file->store_line(",");
						}
						_store_resource(file, stylebox_name, theme->get_icon(stylebox_name, type), indent_level);
						first = false;
					}
					file->store_line("");
					indent_level--;
				} break;

				case Theme::DATA_TYPE_STYLEBOX: {
					_indent(file, indent_level);
					file->store_line("Styles:");
					indent_level++;
					bool first = true;
					for (const String &stylebox_name : theme->get_theme_item_list((Theme::DataType)i, type)) {
						if (!first) {
							file->store_line(",");
						}
						_store_resource(file, stylebox_name, theme->get_stylebox(stylebox_name, type), indent_level);
						first = false;
					}
					file->store_line("");
					indent_level--;
				} break;
				case Theme::DATA_TYPE_SOUND: {
					_indent(file, indent_level);
					file->store_line("Sounds:");
					indent_level++;
					bool first = true;
					for (const String &stylebox_name : theme->get_theme_item_list((Theme::DataType)i, type)) {
						if (!first) {
							file->store_line(",");
						}
						_store_resource(file, stylebox_name, theme->get_sound(stylebox_name, type), indent_level);
						first = false;
					}
					file->store_line("");
					indent_level--;
				} break;
				default:
					break;
			}
		}
		indent_level--;
	}
	file->close();
	return OK;
}
bool GDStyleFormatSaver::_recognize(const Ref<Resource> &p_resource) const {
	return p_resource.is_valid() && p_resource->is_class("Theme");
}
godot::PackedStringArray GDStyleFormatSaver::_get_recognized_extensions(const Ref<Resource> &p_resource) const {
	return { "gdstyle" };
};
