#pragma once
#include "godot_cpp/classes/file_access.hpp"
#include "godot_cpp/classes/resource_format_saver.hpp"
#include "godot_cpp/classes/theme.hpp"
using namespace godot;
class GDStyleFormatSaver : public ResourceFormatSaver {
	GDCLASS(GDStyleFormatSaver, ResourceFormatSaver)
private:
	void _indent(Ref<FileAccess> p_file, int depth, const String &p_indent = "    ");

	void _store_resource(Ref<FileAccess> p_file, const String &name, Ref<Resource> p_res, int indent_level, const String &p_indent = "    ");

protected:
	static void _bind_methods();

public:
	virtual Error _save(const Ref<Resource> &p_resource, const String &p_path, uint32_t p_flags) override;
	virtual bool _recognize(const Ref<Resource> &p_resource) const override;
	virtual PackedStringArray _get_recognized_extensions(const Ref<Resource> &p_resource) const override;
};
