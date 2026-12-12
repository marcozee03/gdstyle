#include "register_types.h"

#include <gdextension_interface.h>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

#include "gdstyle_format_loader.h"
#include "gdstyle_format_saver.h"
#include "godot_cpp/classes/resource_loader.hpp"
#include "godot_cpp/classes/resource_saver.hpp"
#include "lsp/gdstyle_language_protocol.h"
#include "lsp/gdstyle_language_server.h"
#include "lsp/gdstyle_text_document.h"

#if defined(TOOLS_ENABLED) || defined(DEBUG_ENABLED)
#include "gdstyle_editor_plugin.h"
#include "godot_cpp/classes/editor_plugin_registration.hpp"
#endif

using namespace godot;
using namespace GDStyle;
Ref<GDStyleFormatLoader> loader;
Ref<GDStyleFormatSaver> saver;
GDStyleLanguageProtocol *protocol;
void initialize_gdextension_types(ModuleInitializationLevel p_level) {
	switch (p_level) {
#if defined(TOOLS_ENABLED) || defined(DEBUG_ENABLED)
		case MODULE_INITIALIZATION_LEVEL_EDITOR:
			GDREGISTER_INTERNAL_CLASS(GDStyleImportPlugin);
			GDREGISTER_INTERNAL_CLASS(GDStyleEditorPlugin);
			GDREGISTER_INTERNAL_CLASS(GDStyleLanguageProtocol);
			GDREGISTER_INTERNAL_CLASS(GDStyleLanguageServer);
			GDREGISTER_INTERNAL_CLASS(GDStyleTextDocument);

			protocol = memnew(GDStyleLanguageProtocol);
			EditorPlugins::add_by_type<GDStyleEditorPlugin>();
			EditorPlugins::add_by_type<GDStyleLanguageServer>();
			break;
#endif
		case MODULE_INITIALIZATION_LEVEL_SCENE:
			GDREGISTER_INTERNAL_CLASS(GDStyleFormatSaver);
			GDREGISTER_INTERNAL_CLASS(GDStyleFormatLoader);
			loader.instantiate();
			saver.instantiate();
			ResourceLoader::get_singleton()
					->add_resource_format_loader(loader);
			ResourceSaver::get_singleton()
					->add_resource_format_saver(saver);
		default:
			break;
	}
}

void uninitialize_gdextension_types(ModuleInitializationLevel p_level) {
	switch (p_level) {
#if defined(TOOLS_ENABLED) || defined(DEBUG_ENABLED)
		case MODULE_INITIALIZATION_LEVEL_EDITOR:
			EditorPlugins::remove_by_type<GDStyleEditorPlugin>();
			protocol = nullptr;
			break;
#endif
		case MODULE_INITIALIZATION_LEVEL_SCENE:
			ResourceLoader::get_singleton()->remove_resource_format_loader(loader);
			loader.unref();
			saver.unref();
		default:
			break;
	}
}

extern "C" {
// Initialization
GDExtensionBool GDE_EXPORT gdstyle_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address, GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
	GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);
	init_obj.register_initializer(initialize_gdextension_types);
	init_obj.register_terminator(uninitialize_gdextension_types);
	init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

	return init_obj.init();
}
}
