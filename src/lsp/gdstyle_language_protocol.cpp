#include "gdstyle_language_protocol.h"
#include "gdparser/gdstyle_parser.h"
#include "gdparser/nodes/assignment.h"
#include "gdparser/nodes/utils.h"
#include "gdparser/serializer.h"
#include "godot_cpp/classes/editor_settings.hpp"
#include "godot_cpp/classes/gd_script_language_protocol.hpp"
#include "godot_cpp/classes/gd_script_workspace.hpp"
#include "godot_cpp/classes/json.hpp"
#include "godot_cpp/classes/project_settings.hpp"
#include "godot_cpp/classes/theme.hpp"
#include "godot_cpp/classes/theme_db.hpp"
#include "godot_cpp/classes/time.hpp"
#include "godot_cpp/core/class_db.hpp"
#include "godot_cpp/core/print_string.hpp"
#include "godot_cpp/variant/callable_method_pointer.hpp"
#include "godot_cpp/variant/packed_byte_array.hpp"
#include "godot_lsp.h"
#include <tree_sitter/api.h>

#define LSP_CLIENT_V(m_ret_val)                                    \
	ERR_FAIL_COND_V(latest_client_id == LSP_NO_CLIENT, m_ret_val); \
	ERR_FAIL_COND_V(!clients.has(latest_client_id), m_ret_val);    \
	Ref<LSPeer> client = clients.get(latest_client_id);            \
	ERR_FAIL_COND_V(!client.is_valid(), m_ret_val);

#define LSP_CLIENT                                      \
	ERR_FAIL_COND(latest_client_id == LSP_NO_CLIENT);   \
	ERR_FAIL_COND(!clients.has(latest_client_id));      \
	Ref<LSPeer> client = clients.get(latest_client_id); \
	ERR_FAIL_COND(!client.is_valid());

GDStyleLanguageProtocol *GDStyleLanguageProtocol::singleton = nullptr;

using namespace GDStyle::Parser;
using namespace GDStyle::Parser::Nodes;
template <typename T>
Array to_json(Vector<T> p_vec) {
	Array arr;
	arr.resize(p_vec.size());
	for (int i = 0; i < p_vec.size(); i++) {
		arr[i] = p_vec[i].to_json();
	}
	return arr;
}
template <>
Array to_json(Vector<LSP::CompletionItem> p_vec) {
	Array arr;
	arr.resize(p_vec.size());
	for (int i = 0; i < p_vec.size(); i++) {
		arr[i] = p_vec[i].to_json(true);
	}
	return arr;
}

Error GDStyleLanguageProtocol::LSPeer::handle_data() {
	int read = 0;
	// Read headers
	if (!has_header) {
		while (true) {
			if (req_pos >= LSP_MAX_BUFFER_SIZE) {
				req_pos = 0;
				ERR_FAIL_V_MSG(ERR_OUT_OF_MEMORY, "Response header too big");
			}
			if (connection->get_available_bytes() <= 0) {
				return ERR_BUSY;
			}
			req_buf[req_pos] = connection->get_u8();
			char *r = (char *)req_buf;
			int l = req_pos;

			// End of headers
			if (l > 3 && r[l] == '\n' && r[l - 1] == '\r' && r[l - 2] == '\n' && r[l - 3] == '\r') {
				r[l - 3] = '\0'; // Null terminate to read string
				String header = String::utf8(r);
				content_length = header.substr(16).to_int();
				has_header = true;
				req_pos = 0;
				break;
			}
			req_pos++;
		}
	}
	if (has_header) {
		while (req_pos < content_length) {
			if (req_pos >= LSP_MAX_BUFFER_SIZE) {
				req_pos = 0;
				has_header = false;
				ERR_FAIL_COND_V_MSG(req_pos >= LSP_MAX_BUFFER_SIZE, ERR_OUT_OF_MEMORY, "Response content too big");
			}
			if (connection->get_available_bytes() <= 0) {
				return ERR_BUSY;
			}
			req_buf[req_pos] = connection->get_u8();
			req_pos++;
		}

		// Parse data
		String msg = String::utf8((const char *)req_buf, req_pos);

		// Reset to read again
		req_pos = 0;
		has_header = false;

		// Response
		String output = GDStyleLanguageProtocol::get_singleton()->process_message(msg);
		if (!output.is_empty()) {
			res_queue.push_back(output);
		}
	}
	return OK;
}

#define RETURN_IF_ERROR(m_exp)                                                                                                        \
	if (Error _err_propagate_error = (m_exp); unlikely(_err_propagate_error != OK)) {                                                 \
		static_assert(std::is_same_v<std::decay_t<decltype(m_exp)>, Error>, "RETURN_IF_ERROR expects an Error-returning expression"); \
		return _err_propagate_error;                                                                                                  \
	} else                                                                                                                            \
		((void)0)
Error GDStyleLanguageProtocol::LSPeer::send_data() {
	int sent = 0;
	while (!res_queue.is_empty()) {
		Error err = connection->put_data(res_queue[0].to_utf8_buffer());
		if (err != OK) {
			return err;
		}
		res_queue.remove_at(0);
		// Response sent
	}
	return OK;
}

Error GDStyleLanguageProtocol::on_client_connected() {
	Ref<StreamPeerTCP> tcp_peer = server->take_connection();
	ERR_FAIL_COND_V_MSG(clients.size() >= LSP_MAX_CLIENTS, FAILED, "Max client limits reached");
	Ref<LSPeer> peer = memnew(LSPeer);
	peer->connection = tcp_peer;
	clients.insert(next_client_id, peer);
	next_client_id++;
	print_line("[LSP] Connection Taken");
	return OK;
}

void GDStyleLanguageProtocol::on_client_disconnected(const int &p_client_id) {
	clients.erase(p_client_id);
	if (clients.is_empty()) {
		//NOTE: Can do some cache cleanup here
	}
	print_line("[LSP] Disconnected");
}

String GDStyleLanguageProtocol::process_message(const String &p_text) {
	String ret = process_string(p_text);
	if (ret.is_empty()) {
		return ret;
	} else {
		return format_output(ret);
	}
}

String GDStyleLanguageProtocol::format_output(const String &p_text) {
	String header = "Content-Length: ";
	CharString charstr = p_text.utf8();
	size_t len = charstr.length();
	header += itos(len);
	header += "\r\n\r\n";

	return header + p_text;
}

void GDStyleLanguageProtocol::_bind_methods() {
	ClassDB::bind_method(D_METHOD("is_initialized"), &GDStyleLanguageProtocol::is_initialized);

#ifndef DISABLE_DEPRECATED
	ClassDB::bind_method(D_METHOD("initialize", "params"), &GDStyleLanguageProtocol::initialize);
	ClassDB::bind_method(D_METHOD("initialized", "params"), &GDStyleLanguageProtocol::initialized);
	ClassDB::bind_method(D_METHOD("on_client_connected"), &GDStyleLanguageProtocol::on_client_connected);
	ClassDB::bind_method(D_METHOD("on_client_disconnected", "client_id"), &GDStyleLanguageProtocol::on_client_disconnected);
	ClassDB::bind_method(D_METHOD("notify_client", "method", "params", "client_id"), &GDStyleLanguageProtocol::notify_client, DEFVAL(Variant()), DEFVAL(-1));
#endif // !DISABLE_DEPRECATED
}

template <typename T>
Variant get_deep(Variant p_dict, Variant p_default, T p_key) {
	if (p_dict.get_type() != Variant::DICTIONARY) {
		return p_default;
	}
	return p_dict.operator Dictionary().get(p_key, p_default);
}

template <typename T1, typename... T2>
Variant get_deep(Variant p_dict, Variant p_default, T1 p_key1, T2... p_key2) {
	if (p_dict.get_type() != Variant::DICTIONARY || !p_dict.operator Dictionary().has(p_key1)) {
		return p_default;
	}

	return get_deep(p_dict.operator Dictionary()[p_key1], p_default, p_key2...);
}
bool is_string(const Variant &p_var) {
	return p_var.get_type() == Variant::STRING || p_var.get_type() == Variant::STRING_NAME;
}
Variant GDStyleLanguageProtocol::initialize(const Dictionary &p_params) {
	LSP_CLIENT_V(Variant());

	LSP::InitializeResult ret;

	{
		// Warn if the workspace root does not match with the project that is currently open in Godot,
		// since it might lead to unexpected behavior, like wrong warnings about duplicate class names.

		String root;
		Variant root_uri_var = p_params["rootUri"];
		Variant root_var = p_params.get("rootPath", Variant());
		if (is_string(root_var)) {
			root = root_var;
		}

		if (ProjectSettings::get_singleton()->localize_path(root) != "res://") {
			// Show a general warning, which works for all clients.
			LSP::ShowMessageParams params{
				LSP::MessageType::Warning,
				"The GDScript Language Server might not work correctly with other projects than the one opened in Godot."
			};
			notify_client("window/showMessage", params.to_json());

			// Send gdscript_client/changeWorkspace to prompt client side handling, where supported. (Currently known users: VSCode extension, Rider extension).
			Dictionary dict;
			dict["path"] = ProjectSettings::get_singleton()->globalize_path("res://");
			notify_client("gdscript_client/changeWorkspace", dict);
		}
	}

	// Handle client capabilities.
	Dictionary capabilities = p_params["capabilities"];
	client->behavior.use_snippets_for_brace_completion = get_deep(capabilities, false,
			"textDocument", "completion", "completionItem", "snippetSupport");

	Array allowed_tags = get_deep(capabilities, Array(), "general", "markdown", "allowedTags");
	for (const Variant &tag : allowed_tags) {
		if (is_string(tag)) {
			client->behavior.markdown_allowed_html_tags.insert(tag);
		}
	}

	return ret.to_json();
}

void GDStyleLanguageProtocol::initialized(const Variant &p_params) {
	// LSP::GodotCapabilities capabilities;
	//
	// DocTools *doc = EditorHelp::get_doc_data();
	// for (const KeyValue<String, DocData::ClassDoc> &E : doc->class_list) {
	// 	LSP::GodotNativeClassInfo gdclass;
	// 	gdclass.name = E.value.name;
	// 	gdclass.class_doc = &(E.value);
	// 	if (ClassDB::ClassInfo *ptr = ClassDB::classes.getptr(StringName(E.value.name))) {
	// 		gdclass.class_info = ptr;
	// 	}
	// 	capabilities.native_classes.push_back(gdclass);
	// }
	//
	//TODO: Announce capabilites maybe
}

void GDStyleLanguageProtocol::poll(int p_limit_usec) {
	uint64_t target_ticks = Time::get_singleton()->get_ticks_usec() + p_limit_usec;

	if (server->is_connection_available()) {
		on_client_connected();
	}

	// NOTE: potentially some cache updating here
	// scene_cache.poll();

	HashMap<int, Ref<LSPeer>>::Iterator E = clients.begin();
	while (E != clients.end()) {
		Ref<LSPeer> peer = E->value;
		peer->connection->poll();
		StreamPeerTCP::Status status = peer->connection->get_status();
		if (status == StreamPeerTCP::STATUS_NONE || status == StreamPeerTCP::STATUS_ERROR) {
			on_client_disconnected(E->key);
			E = clients.begin();
			continue;
		} else {
			Error err = OK;
			while (peer->connection->get_available_bytes() > 0) {
				latest_client_id = E->key;
				err = peer->handle_data();
				if (err != OK || Time::get_singleton()->get_ticks_usec() >= target_ticks) {
					break;
				}
			}

			if (err != OK && err != ERR_BUSY) {
				on_client_disconnected(E->key);
				E = clients.begin();
				continue;
			}

			err = peer->send_data();
			if (err != OK && err != ERR_BUSY) {
				on_client_disconnected(E->key);
				E = clients.begin();
				continue;
			}
		}
		++E;
	}
}

Error GDStyleLanguageProtocol::start(int p_port, const String &p_bind_ip) {
	return server->listen(p_port, p_bind_ip);
}

void GDStyleLanguageProtocol::stop() {
	for (const KeyValue<int, Ref<LSPeer>> &E : clients) {
		Ref<LSPeer> peer = clients.get(E.key);
		peer->connection->disconnect_from_host();
	}

	//NOTE: can also do cache cleanup here
	server->stop();
}

void GDStyleLanguageProtocol::notify_client(const String &p_method, const Variant &p_params, int p_client_id) {
#ifdef TESTS_ENABLED
	if (clients.is_empty()) {
		return;
	}
#endif
	if (p_client_id == -1) {
		ERR_FAIL_COND_MSG(latest_client_id == LSP_NO_CLIENT, "GDScript LSP: Can't notify client as none was connected.");
		p_client_id = latest_client_id;
	}
	ERR_FAIL_COND(!clients.has(p_client_id));
	Ref<LSPeer> peer = clients.get(p_client_id);
	ERR_FAIL_COND(peer.is_null());

	Dictionary message = make_notification(p_method, p_params);
	String msg = JSON::stringify(Variant(message));
	msg = format_output(msg);
	peer->res_queue.push_back(msg);
}

void GDStyleLanguageProtocol::request_client(const String &p_method, const Variant &p_params, int p_client_id) {
#ifdef TESTS_ENABLED
	if (clients.is_empty()) {
		return;
	}
#endif
	if (p_client_id == -1) {
		ERR_FAIL_COND_MSG(latest_client_id == LSP_NO_CLIENT, "GDScript LSP: Can't notify client as none was connected.");
		p_client_id = latest_client_id;
	}
	ERR_FAIL_COND(!clients.has(p_client_id));
	Ref<LSPeer> peer = clients.get(p_client_id);
	ERR_FAIL_COND(peer.is_null());

	Dictionary message = make_request(p_method, p_params, next_server_id);
	next_server_id++;
	String msg = JSON::stringify(Variant(message));
	msg = format_output(msg);
	peer->res_queue.push_back(msg);
}

const HashSet<String> &GDStyleLanguageProtocol::get_client_markdown_allowed_html_tags() const {
	static const HashSet<String> default_tags = {};
	LSP_CLIENT_V(default_tags);
	return client->behavior.markdown_allowed_html_tags;
}

void GDStyleLanguageProtocol::lsp_did_open(const Dictionary &p_params) {
	LSP_CLIENT;

	LSP::TextDocumentItem document;
	document.load(p_params["textDocument"]);

	// We keep track of non GDScript files that the client owns, but we are not interested in the content.
	if (document.languageId != LSP::LanguageId::GDStyle) {
		document.text = "";
		return;
	}

	String uri = document.uri;
	/// An open notification must not be sent more than once without a corresponding close notification send before.
	ERR_FAIL_COND_MSG(client->managed_files.has(uri), "LSP: Client is opening already opened file.");

	client->managed_files[uri] = document;
	client->parse_script(uri);
	publish_diagnostics(uri);
}

void GDStyleLanguageProtocol::lsp_did_change(const Dictionary &p_params) {
	LSP_CLIENT;

	LSP::TextDocumentIdentifier identifier;
	identifier.load(p_params["textDocument"]);

	String uri = identifier.uri;
	LSP::TextDocumentItem *document = client->managed_files.getptr(uri);

	/// Before a client can change a text document it must claim ownership of its content using the textDocument/didOpen notification.
	ERR_FAIL_COND_MSG(document == nullptr, "LSP: Client is changing file without opening it.");

	if (document->languageId != LSP::LanguageId::GDStyle) {
		return;
	}

	Array contentChanges = p_params["contentChanges"];

	if (contentChanges.is_empty()) {
		return;
	}

	// We only support TextDocumentSyncKind::Full. So only the last full text is relevant.
	LSP::TextDocumentContentChangeEvent event;
	event.load(contentChanges.back());
	document->text = event.text;

	client->parse_script(uri);
	publish_diagnostics(uri);
}

void GDStyleLanguageProtocol::lsp_did_close(const Dictionary &p_params) {
	LSP_CLIENT;

	LSP::TextDocumentIdentifier identifier;
	identifier.load(p_params["textDocument"]);

	String uri = identifier.uri;
	bool was_opened = client->managed_files.erase(uri);
	client->remove_cached_parser(uri);

	/// A close notification requires a previous open notification to be sent.
	ERR_FAIL_COND_MSG(!was_opened, "LSP: Client is closing file without opening it.");
}
Variant GDStyleLanguageProtocol::lsp_prepare_rename(const Dictionary &p_params) {
	LSP::TextDocumentPositionParams params;
	params.load(p_params);
	Tree tree = get_parse_result(params.textDocument.uri);
	TSNode node = ts_tree_root_node(tree);

	TSPoint pt;
	pt.row = static_cast<uint32_t>(params.position.line);
	pt.column = static_cast<uint32_t>(params.position.character);
	TSNode descendant = ts_node_named_descendant_for_point_range(node, pt, pt);
	String name = tree.text(descendant).stringify();
	if (!tree.constants.has(name)) {
		return nullptr;
	};
	if (inherits_indirectly(descendant, { "reference" })) {
		goto Renameable;
	}
	if (inherits_directly(descendant, { "assignment", "const_declaration" })) {
		TSNode assignment = ts_node_parent(descendant);
		if (ts_node_eq(descendant, field(assignment, "name"))) {
			goto Renameable;
		}
	}
	return nullptr;
Renameable:
	Dictionary r;
	r["range"] = range(descendant).to_json();
	r["placeholder"] = name;
	return r;
}

Array GDStyleLanguageProtocol::lsp_completion(const Dictionary &p_params) {
	Array arr;
	LSP_CLIENT_V(arr);

	LSP::CompletionParams params;
	params.load(p_params);
	Dictionary request_data = params.to_json();

	Tree tree = get_parse_result(params.textDocument.uri);
	TSNode node = ts_tree_root_node(tree);

	TSPoint pt;
	pt.row = static_cast<uint32_t>(params.position.line);
	pt.column = static_cast<uint32_t>(params.position.character);
	TSNode descendant = ts_node_named_descendant_for_point_range(node, (pt.column == 0) ? pt : TSPoint{ pt.row, pt.column - 1 }, pt);
	if (inherits_directly(descendant, { "ERROR", "source_file" })) {
		LSP::CompletionItem item;
		item.label = "const";
		item.kind = LSP::CompletionItemKind::Keyword;
		if (ts_node_is_null(ts_node_prev_sibling(descendant))) {
			for (auto compitem : parser.list_builtins("Control")) {
				arr.append(compitem.to_json());
			}
		} else if (tree.text(ts_node_prev_sibling(descendant)).stringify() != "const") {
			item.label = "extends";
		}
		arr.append(item.to_json(true));
	}
	if (inherits_directly(descendant, { "theme_target" })) {
		if (tree.text(ts_node_prev_sibling(descendant)) == "extends") {
			for (auto compitem : parser.list_builtins("Control")) {
				arr.append(compitem.to_json(true));
			}
		} else {
			LSP::CompletionItem item;
			item.label = "extends";
			item.kind = LSP::CompletionItemKind::Keyword;
			arr.append(item.to_json(true));
		}
	}
	if (node_is(descendant, "member_access")) {
		TSNode assignment = find_ancestor(descendant, "assignment");
		//TODO: find a way to do member access completion??? variants member aren't stored in class db;
	} else if (inherits_directly(descendant, { "reference" })) {
		if (has_ancestor(descendant, "object_initializer")) {
			TSNode assignment = find_ancestor(descendant, "assignment");
			TSNode initializer = find_ancestor(descendant, "object_initializer");
			String class_name = tree.text(field(initializer, "type")).stringify();
			String property = tree.text(field(assignment, "name")).stringify();
			TypeInfo property_type;
			if (ClassDB::class_exists(class_name)) {
				for (auto dict : ClassDB::class_get_property_list(class_name, false)) {
					property_type = TypeInfo(PropertyInfo::from_dict(dict));
					break;
				}
			}
			arr.append_array(to_json(tree.complete_references(property_type)));
		} else if (has_ancestor(descendant, "section") && !has_ancestor(descendant, "object_initializer")) {
			TSNode section = find_ancestor(descendant, "section");
			String sec = tree.text(field(section, "name")).stringify();
			if (sec == "Styles") {
				arr.append_array(to_json(tree.complete_references("StyleBox")));
				arr.append_array(to_json(parser.list_builtins("StyleBox")));
			} else if (sec == "Fonts") {
				arr.append_array(to_json(tree.complete_references("Font")));
				arr.append_array(to_json(parser.list_builtins("Font")));
			} else if (sec == "Icons") {
				arr.append_array(to_json(tree.complete_references("Texture2D")));
				arr.append_array(to_json(parser.list_builtins("Texture2D")));
			} else if (sec == "Sounds") {
				arr.append_array(to_json(tree.complete_references("AudioStream")));
				arr.append_array(to_json(parser.list_builtins("AudioStream")));
			} else if (sec == "FontSizes" || sec == "Constants") {
				arr.append_array(to_json(tree.complete_references(Variant::INT)));
			} else if (sec == "Colors") {
				arr.append_array(to_json(tree.complete_references(Variant::COLOR)));
			}
		} else {
			arr.append_array(to_json(tree.complete_references("")));
			for (auto child : parser.list_builtins("Resource")) {
				child.insertText = child.label + "{}";
				arr.append(child.to_json(true));
			}
		}
	} else if (inherits_directly(descendant, { "ERROR", "theme_declaration" })) {
		arr.append_array(to_json(parser.get_sections()));
	} else if (inherits_directly(descendant, { "ERROR", "section" }) || inherits_directly(descendant, { "assignment", "section" })) {
		arr.append_array(to_json(tree.get_theme_item_completion(descendant)));
	} else if (inherits_indirectly(descendant, { "assignment", "object_initializer" }) || inherits_directly(descendant, { "ERROR", "object_initializer" })) {
		String type = tree.text(field(find_ancestor(descendant, "object_initializer"), "type")).stringify();
		arr.append_array(to_json(parser.complete_object_initializer_properties(type)));
	}
	// for (auto item : ThemeDB::get_singleton()->get_default_theme()->get_stylebox_list("Button")) {
	// 	LSP::CompletionItem compitem;
	// 	compitem.label = item;
	// 	arr.push_back(compitem.to_json());
	// }
	return arr;
}
void GDStyleLanguageProtocol::publish_diagnostics(const String &p_uri) {
	Array errors;
	const Vector<LSP::Diagnostic> &list = get_parse_result(p_uri).get_diagnostics();
	errors.resize(list.size());
	for (int i = 0; i < list.size(); ++i) {
		errors[i] = list[i].to_json();
	}

	Dictionary dict;
	dict["diagnostics"] = errors;
	dict["uri"] = p_uri;
	notify_client("textDocument/publishDiagnostics", dict);
}
godot::Array GDStyleLanguageProtocol::document_symbol(const Dictionary &p_params) {
	Dictionary params = p_params["textDocument"];
	String uri = params["uri"];
	String path = ""; //TODO:
	Array arr;
	return arr;
}
godot::Dictionary GDStyleLanguageProtocol::lsp_rename(const Dictionary &p_params) {
	LSP::TextDocumentPositionParams params;
	params.load(p_params);
	Tree tree = get_parse_result(params.textDocument.uri);
	TSNode node = ts_tree_root_node(tree);
	TSPoint pt;
	pt.row = static_cast<uint32_t>(params.position.line);
	pt.column = static_cast<uint32_t>(params.position.character);
	TSNode descendant = ts_node_named_descendant_for_point_range(node, pt, pt);
	LSP::WorkspaceEdit edit;
	for (auto change : tree.rename(tree.text(descendant).stringify(), p_params["newName"])) {
		edit.add_change(params.textDocument.uri, change.range.start.line, change.range.start.character, change.range.end.character, change.newText);
	}
	return edit.to_json();
}
godot::Array GDStyleLanguageProtocol::references(const Dictionary &p_params) {
	LSP::TextDocumentPositionParams params;
	params.load(p_params);

	Tree tree = get_parse_result(params.textDocument.uri);
	TSNode node = ts_tree_root_node(tree);

	TSPoint pt;
	pt.row = static_cast<uint32_t>(params.position.line);
	pt.column = static_cast<uint32_t>(params.position.character);
	TSNode descendant = ts_node_named_descendant_for_point_range(node, pt, pt);
	Array arr;
	for (auto ref : tree.find_references(tree.text(descendant).stringify())) {
		ref.uri = params.textDocument.uri;
		arr.push_back(ref.to_json());
	}
	return arr;
}
godot::Array GDStyleLanguageProtocol::definition(const Dictionary &p_params) {
	LSP::TextDocumentPositionParams params;
	params.load(p_params);

	Tree tree = get_parse_result(params.textDocument.uri);
	TSNode node = ts_tree_root_node(tree);

	TSPoint pt;
	pt.row = static_cast<uint32_t>(params.position.line);
	pt.column = static_cast<uint32_t>(params.position.character);
	TSNode descendant = ts_node_named_descendant_for_point_range(node, pt, pt);
	Array arr;
	for (auto ref : tree.goto_definition(tree.text(descendant).stringify())) {
		ref.uri = params.textDocument.uri;
		arr.push_back(ref.to_json());
	}
	return arr;
}

godot::Variant GDStyleLanguageProtocol::hover(const Dictionary &p_params) {
	LSP::TextDocumentPositionParams params;
	params.load(p_params);

	Tree tree = get_parse_result(params.textDocument.uri);
	TSNode node = ts_tree_root_node(tree);

	TSPoint pt;
	pt.row = static_cast<uint32_t>(params.position.line);
	pt.column = static_cast<uint32_t>(params.position.character);
	TSNode descendant = ts_node_named_descendant_for_point_range(node, pt, pt);
	TSNode parent = descendant;
	if (node_is(descendant, "const_declaration")) {
		LSP::Hover hover;
		Assignment declaration(descendant, tree);
		hover.contents = vformat("**%s**\n\n---\n\n%s = %s", declaration.value.get_type_name(declaration.value.get_type()), declaration.name, serialize_variant_or_resource(declaration.value));
		return hover.to_json();
	} else if (inherits_indirectly(descendant, { "const_declaration" })) {
		LSP::Hover hover;
		Assignment declaration(find_closest(descendant, "assignment"), tree);
		hover.contents = vformat("**%s**\n\n---\n\n%s = %s", declaration.value.get_type_name(declaration.value.get_type()), declaration.name, serialize_variant_or_resource(declaration.value));
		return hover.to_json();
	}
	return Variant();
}

Tree GDStyleLanguageProtocol::get_parse_result(const String &p_path) {
	LSP_CLIENT_V(Tree());

	Tree *cached_parser = client->parse_results.getptr(p_path);
	if (cached_parser == nullptr) {
		return client->parse_script(p_path);
	}
	return *cached_parser;
}

GDStyleLanguageProtocol::LSPeer::~LSPeer() {
}

// clang-format off
#define SET_DOCUMENT_METHOD(m_method) set_method(_STR(textDocument/m_method), callable_mp(this, &GDStyleLanguageProtocol::m_method))
#define SET_COMPLETION_METHOD(m_method) set_method(_STR(completionItem/m_method), callable_mp(this, &GDStyleLanguageProtocol::m_method))
// clang-format on

GDStyleLanguageProtocol::GDStyleLanguageProtocol() {
	server.instantiate();
	singleton = this;

	set_method("textDocument/didOpen", callable_mp(this, &GDStyleLanguageProtocol::lsp_did_open));
	set_method("textDocument/didCLose", callable_mp(this, &GDStyleLanguageProtocol::lsp_did_close));
	set_method("textDocument/didChange", callable_mp(this, &GDStyleLanguageProtocol::lsp_did_change));
	// set_method("textDocument/didSave", callable_mp(text_document.ptr(), &GDStyleTextDocument::didSave));
	set_method("textDocument/completion", callable_mp(this, &GDStyleLanguageProtocol::lsp_completion));
	set_method("textDocument/documentSymbol", callable_mp(this, &GDStyleLanguageProtocol::document_symbol));

	// SET_DOCUMENT_METHOD(documentHighlight);
	set_method("textDocument/rename", callable_mp(this, &GDStyleLanguageProtocol::lsp_rename));
	set_method("textDocument/prepareRename", callable_mp(this, &GDStyleLanguageProtocol::lsp_prepare_rename));
	SET_DOCUMENT_METHOD(references);
	// SET_DOCUMENT_METHOD(documentLink);
	set_method("textDocument/hover", callable_mp(this, &GDStyleLanguageProtocol::hover));
	SET_DOCUMENT_METHOD(definition);
	set_method("textDocument/declaration", callable_mp(this, &GDStyleLanguageProtocol::definition));
	// SET_DOCUMENT_METHOD(signatureHelp);

	// SET_COMPLETION_METHOD(resolve);

	set_method("initialize", callable_mp(this, &GDStyleLanguageProtocol::initialize));
	set_method("initialized", callable_mp(this, &GDStyleLanguageProtocol::initialized));
}

void get_completion_for_theme_type(Array &r_ret, Ref<Theme> theme, Theme::DataType dataType, const String &type, const String &base) {
	for (auto theme_item : theme->get_theme_item_list(dataType, type)) {
		LSP::CompletionItem item;
		item.label = theme_item;
		r_ret.push_back(item.to_json());
	}
	for (auto theme_item : theme->get_theme_item_list(dataType, base)) {
		LSP::CompletionItem item;
		item.label = theme_item;
		r_ret.push_back(item.to_json());
	}
}

#undef SET_DOCUMENT_METHOD
#undef SET_COMPLETION_METHOD

#undef LSP_CLIENT
#undef LSP_CLIENT_V
