#include "gdstyle_import_plugin.h"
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
bool GDStyleImportPlugin::_can_import_threaded() const {
	return true;
};
