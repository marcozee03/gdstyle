#pragma once
#include "gdstyle_import_plugin.h"
#include "godot_cpp/classes/editor_plugin.hpp"
// #include "lsp/gdstyle_lsp.h"
using namespace godot;
class GDStyleEditorPlugin : public EditorPlugin {
	GDCLASS(GDStyleEditorPlugin, EditorPlugin);
	Ref<GDStyleImportPlugin> plugin;
	// Ref<GdstyleLSP> lsp;

protected:
	static void _bind_methods();

	void _notification(int p_what);
};
