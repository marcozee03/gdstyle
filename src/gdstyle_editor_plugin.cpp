#include "gdstyle_editor_plugin.h"
namespace GDStyle {
void GDStyleEditorPlugin::_bind_methods() {}
void GDStyleEditorPlugin::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE:
			plugin.instantiate();
			add_import_plugin(plugin);
			break;
		case NOTIFICATION_EXIT_TREE:
			remove_import_plugin(plugin);
			plugin = nullptr;
			break;
	}
}
} //namespace GDStyle
