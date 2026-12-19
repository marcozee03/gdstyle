#include "gdstyle_format_saver.h"
#include "gdparser/nodes/utils.h"
#include "gdparser/serializer.h"
#include "godot_cpp/classes/file_access.hpp"
#include "godot_cpp/classes/global_constants.hpp"
#include "godot_cpp/classes/resource_loader.hpp"
#include "godot_cpp/classes/texture2d.hpp"
namespace GDStyle {
using namespace Parser;
void GDStyleFormatSaver::_indent(Ref<FileAccess> p_file, int depth, const String &p_indent) {
	for (int i = 0; i < depth; i++) {
		p_file->store_string(p_indent);
	}
}

void GDStyleFormatSaver::_bind_methods() {}
godot::Error GDStyleFormatSaver::_save(const Ref<Resource> &p_resource, const String &p_path, uint32_t p_flags) {
	Ref<Theme> theme = p_resource;
	constexpr const char *indent = "    ";
	if (!theme.is_valid())
		return FAILED;
	Ref<FileAccess> file = FileAccess::open(p_path, FileAccess::WRITE);
	Error open_error = FileAccess::get_open_error();
	if (open_error != godot::OK) {
		return open_error;
	}
	int indent_level = 0;
	HashSet<Ref<Resource>> sub_resources;
	file->store_line(vformat("const default_base_scale = %s", serialize_variant_or_resource(theme->get_default_base_scale())));
	file->store_line(vformat("const default_font = %s", serialize_variant_or_resource(theme->get_default_font())));
	file->store_line(vformat("const default_font_size = %s", serialize_variant_or_resource(theme->get_default_font_size())));
	for (const String &type : theme->get_type_list()) {
		StringName base = theme->get_type_variation_base(type);
		if (base.is_empty()) {
			file->store_line(vformat("%s:", type));
		} else {
			file->store_line(vformat("%s extends %s:", type, base));
		}
		indent_level++;
		for (int i = 0; i < Theme::DATA_TYPE_MAX; i++) {
			Theme::DataType data_type = Theme::DataType(i);
			const PackedStringArray list = theme->get_theme_item_list(data_type, type);
			if (list.size() == 0) {
				continue;
			}
			_indent(file, indent_level, indent);
			file->store_string(Nodes::get_section_name_from_data_type(data_type));
			file->store_line(":");
			indent_level++;
			for (const String &theme_item : list) {
				_indent(file, indent_level);
				if (theme->has_theme_item(data_type, theme_item, type)) {
					Variant var = theme->get_theme_item(data_type, theme_item, type);
					Ref<Resource> res = var;
					if (res.is_valid() && !res->get_scene_unique_id().is_empty()) {
						sub_resources.insert(res);
					}
					file->store_line(vformat("%s = %s", theme_item, format_resource(serialize_variant_or_resource(var), indent_level, indent)));
				} else {
					file->store_line(vformat("%s = null", theme_item));
				}
			}
			_indent(file, indent_level, indent);
			file->store_line("pass");
			indent_level--;
		}
		_indent(file, indent_level, indent);
		file->store_line("pass");
		indent_level--;
	}
	for (auto res : sub_resources) {
		file->store_line(vformat("const %s : %s = %s", res->get_scene_unique_id(), res->get_class(), serialize_resource(res, false, indent)));
		String path = vformat("%s::%s", p_path, res);
		if (p_flags & ResourceLoader::CACHE_MODE_REPLACE) {
			res->take_over_path(path);
		} else {
			res->set_path(path);
		}
	}
	file->close();
	return OK;
}
bool GDStyleFormatSaver::_recognize(const Ref<Resource> &p_resource) const {
	return p_resource.is_valid() && p_resource->is_class("Theme");
}
godot::PackedStringArray GDStyleFormatSaver::_get_recognized_extensions(const Ref<Resource> &p_resource) const {
	return { "gdstyle", "egdstyle" };
};
} //namespace GDStyle
