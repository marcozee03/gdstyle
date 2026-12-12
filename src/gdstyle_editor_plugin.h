#pragma once
#include "gdstyle_import_plugin.h"
#include "godot_cpp/classes/editor_plugin.hpp"
namespace GDStyle {
using namespace godot;
class GDStyleEditorPlugin : public EditorPlugin {
	GDCLASS(GDStyleEditorPlugin, EditorPlugin);
	Ref<GDStyleImportPlugin> plugin;

protected:
	static void _bind_methods();

	void _notification(int p_what);
};
} //namespace GDStyle
