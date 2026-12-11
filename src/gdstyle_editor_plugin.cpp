#include "gdstyle_editor_plugin.h"
void GDStyleEditorPlugin::_bind_methods() {}
void GDStyleEditorPlugin::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE:
			plugin.instantiate();
			// lsp.instantiate();
			// lsp->start(6008);
			add_import_plugin(plugin);
			break;
		case NOTIFICATION_EXIT_TREE:
			remove_import_plugin(plugin);
			// lsp->shutdown({});
			// lsp = nullptr;
			plugin = nullptr;
			break;
	}
}
