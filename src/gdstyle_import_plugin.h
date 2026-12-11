#pragma once
#include "gdparser/gdstyle_parser.h"
#include "godot_cpp/classes/editor_import_plugin.hpp"
#include "godot_cpp/classes/file_access.hpp"
#include "godot_cpp/classes/global_constants.hpp"
#include "godot_cpp/classes/resource_saver.hpp"
using namespace godot;
class GDStyleImportPlugin : public EditorImportPlugin {
	GDCLASS(GDStyleImportPlugin, EditorImportPlugin)

protected:
	static void _bind_methods();

public:
	GDStyleImportPlugin() = default;
	~GDStyleImportPlugin() = default;
	virtual String _get_importer_name() const override;
	virtual String _get_visible_name() const override;
	virtual int32_t _get_preset_count() const override;
	virtual String _get_preset_name(int32_t p_preset_index) const override;
	virtual PackedStringArray _get_recognized_extensions() const override;
	virtual TypedArray<Dictionary> _get_import_options(const String &p_path, int32_t p_preset_index) const override;
	virtual String _get_save_extension() const override;
	virtual String _get_resource_type() const override;
	virtual float _get_priority() const override;
	virtual int32_t _get_format_version() const override;
	virtual Error _import(const String &p_source_file, const String &p_save_path, const Dictionary &p_options, const TypedArray<String> &p_platform_variants, const TypedArray<String> &p_gen_files) const override {
		String source = FileAccess::get_file_as_string(p_source_file);
		Error open_error = FileAccess::get_open_error();
		if (open_error != OK) {
			return open_error;
		}
		Ref<Theme> theme = parse_gdstyle(FileAccess::get_file_as_string(p_source_file));
		ResourceSaver::get_singleton()->save(theme, vformat("%s.%s", p_save_path, _get_save_extension()));
		return OK;
	}
	virtual bool _can_import_threaded() const override;
};
