#include "gdstyle_format_loader.h"

#include "gdparser/gdstyle_parser.h"
#include "godot_cpp/classes/file_access.hpp"
void GDStyleFormatLoader::_bind_methods() {}
godot::PackedStringArray GDStyleFormatLoader::_get_recognized_extensions() const {
	return { "gdstyle" };
}
bool GDStyleFormatLoader::_handles_type(const StringName &p_type) const {
	return "Theme" == p_type;
}
godot::String GDStyleFormatLoader::_get_resource_type(const String &p_path) const {
	if (p_path.get_extension() == "gdstyle") {
		return "Theme";
	}
	return "";
}
godot::Variant GDStyleFormatLoader::_load(const String &p_path, const String &p_original_path, bool p_use_sub_threads, int32_t p_cache_mode) const {
	Ref<Theme> theme = parse_gdstyle(FileAccess::get_file_as_string(p_path));
	return theme;
}
