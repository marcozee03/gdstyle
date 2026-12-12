#include "gdstyle_language_server.h"

#include "godot_cpp/classes/editor_interface.hpp"
#include "godot_cpp/classes/editor_settings.hpp"
#include "godot_cpp/classes/os.hpp"
#include "godot_cpp/classes/thread.hpp"
#include "godot_cpp/core/property_info.hpp"
#include "godot_cpp/variant/dictionary.hpp"
#include "godot_cpp/variant/utility_functions.hpp"
#include "lsp/gdstyle_language_protocol.h"
using namespace godot;

int GDStyleLanguageServer::port_override = -1;

GDStyleLanguageServer::GDStyleLanguageServer() {
	set_process_internal(true);
        thread.instantiate();
}

void GDStyleLanguageServer::_bind_methods() {}
void GDStyleLanguageServer::_editor_settings_changed() {
	if (!get_editor_settings()->check_changed_settings_in_group("network/language_server")) {
		return;
	}

	String remote_host = String(get_editor_settings()->get_setting("network/language_server/remote_host"));
	int remote_port = (GDStyleLanguageServer::port_override > -1) ? GDStyleLanguageServer::port_override : (int)get_editor_settings()->get_setting("network/language_server/gdstyle/remote_port");
	bool remote_use_thread = (bool)get_editor_settings()->get_setting("network/language_server/use_thread");
	int remote_poll_limit = (int)get_editor_settings()->get_setting("network/language_server/poll_limit_usec");
	if (remote_host != host || remote_port != port || remote_use_thread != use_thread || remote_poll_limit != poll_limit_usec) {
		stop();
		start();
	}
}
void GDStyleLanguageServer::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (!get_editor_settings()->has_setting("network/language_server/gdstyle/remote_port")) {
				get_editor_settings()->set_setting("network/language_server/gdstyle/remote_port", 6008);
				get_editor_settings()->add_property_info(
						PropertyInfo(Variant::INT, "network/language_server/gdstyle/remote_port", PROPERTY_HINT_RANGE, "1,65535,1"));
				get_editor_settings()->connect("settings_changed", callable_mp(this, &GDStyleLanguageServer::_editor_settings_changed));
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			stop();
		} break;

		case NOTIFICATION_INTERNAL_PROCESS: {
			if (!start_attempted) {
				start_attempted = true;
				start();
			}

			if (started && !use_thread) {
				GDStyleLanguageProtocol::get_singleton()->poll(poll_limit_usec);
			}
		} break;
	}
}

void GDStyleLanguageServer::thread_main() {
	thread->set_thread_safety_checks_enabled(false);
	while (thread_running) {
		// Poll 20 times per second
		GDStyleLanguageProtocol::get_singleton()->poll(poll_limit_usec);
		OS::get_singleton()->delay_usec(50000);
	}
}
Ref<EditorSettings> GDStyleLanguageServer::get_editor_settings() { return EditorInterface::get_singleton()->get_editor_settings(); }

void GDStyleLanguageServer::start() {
	host = String(get_editor_settings()->get_setting("network/language_server/remote_host"));
	port = (GDStyleLanguageServer::port_override > -1) ? GDStyleLanguageServer::port_override : (int)get_editor_settings()->get_setting("network/language_server/gdstyle/remote_port");
	use_thread = (bool)get_editor_settings()->get_setting("network/language_server/use_thread");
	poll_limit_usec = (int)get_editor_settings()->get_setting("network/language_server/poll_limit_usec");
	const Error status = GDStyleLanguageProtocol::get_singleton()->start(port, host);
	if (status != OK) {
		print_line("--- Failed to start GDStyle language server on port " + itos(port) + ": " + UtilityFunctions::error_string(status) + " ---");
		return;
	}
	print_line("--- GDStyle language server started on port " + itos(port) + " ---");
	if (use_thread) {
		thread_running = true;
		thread->start(callable_mp(this, &GDStyleLanguageServer::thread_main));
	}
	set_process_internal(!use_thread);
	started = true;
}

void GDStyleLanguageServer::stop() {
	if (use_thread) {
		ERR_FAIL_COND(!thread->is_started());
		thread_running = false;
		thread->wait_to_finish();
	}
	GDStyleLanguageProtocol::get_singleton()->stop();
	started = false;
	print_line("--- GDStyle language server stopped ---");
}

void register_lsp_types() {
	GDREGISTER_CLASS(GDStyleLanguageProtocol);
	GDREGISTER_CLASS(GDStyleTextDocument);
}
