#pragma once
#include "godot_cpp/classes/resource_format_loader.hpp"
#include "godot_cpp/classes/theme.hpp"
using namespace godot;
namespace GDStyle {
class GDStyleFormatLoader : public ResourceFormatLoader {
	GDCLASS(GDStyleFormatLoader, ResourceFormatLoader)
protected:
	static void _bind_methods();

public:
	virtual PackedStringArray _get_recognized_extensions() const override;
	virtual bool _handles_type(const StringName &p_type) const override;
	virtual String _get_resource_type(const String &p_path) const override;
	virtual Variant _load(const String &p_path, const String &p_original_path, bool p_use_sub_threads, int32_t p_cache_mode) const override;

	// virtual int64_t _get_resource_uid(const String &p_path) const;
	virtual PackedStringArray _get_dependencies(const String &p_path, bool p_add_types) const override;
	// virtual PackedStringArray _get_classes_used(const String &p_path) const;

};
} //namespace GDStyle
