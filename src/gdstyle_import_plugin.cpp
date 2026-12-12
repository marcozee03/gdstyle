#include "gdstyle_import_plugin.h"
namespace GDStyle {
void GDStyleImportPlugin::_bind_methods() {}
godot::String GDStyleImportPlugin::_get_importer_name() const {
	return "mz.gdstyle.plugin";
}
godot::String GDStyleImportPlugin::_get_visible_name() const {
	return "GD Style";
}
int32_t GDStyleImportPlugin::_get_preset_count() const {
	return 1;
}
godot::String GDStyleImportPlugin::_get_preset_name(int32_t p_preset_index) const {
	return "Default";
}
godot::PackedStringArray GDStyleImportPlugin::_get_recognized_extensions() const {
	return { "egdstyle" };
}
godot::TypedArray<godot::Dictionary> GDStyleImportPlugin::_get_import_options(const String &p_path, int32_t p_preset_index) const {
	return {};
}
godot::String GDStyleImportPlugin::_get_save_extension() const {
	return ".res";
}
godot::String GDStyleImportPlugin::_get_resource_type() const {
	return "Theme";
}
float GDStyleImportPlugin::_get_priority() const {
	return 1.0;
}
int32_t GDStyleImportPlugin::_get_format_version() const {
	return 1;
}
godot::Error GDStyleImportPlugin::_import(const String &p_source_file, const String &p_save_path, const Dictionary &p_options, const TypedArray<String> &p_platform_variants, const TypedArray<String> &p_gen_files) const {
	String source = FileAccess::get_file_as_string(p_source_file);
	Error open_error = FileAccess::get_open_error();
	if (open_error != OK) {
		return open_error;
	}
	TreeParser parser;
	Ref<Theme> theme = parser.parse_gdstyle(p_source_file, 0);
	ResourceSaver::get_singleton()->save(theme, vformat("%s.%s", p_save_path, _get_save_extension()));
	return OK;
}

bool GDStyleImportPlugin::_can_import_threaded() const {
	return true;
};
} //namespace GDStyle
