/**************************************************************************/
/*  gdscript_language_protocol.h                                          */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

#include "gdparser/gdstyle_parser.h"
#include "gdparser/state.h"
#include "gdstyle_text_document.h"
#include "godot_cpp/classes/jsonrpc.hpp"
#include "godot_cpp/classes/ref_counted.hpp"
#include "godot_cpp/classes/stream_peer_tcp.hpp"
#include "godot_cpp/classes/tcp_server.hpp"
#include "godot_cpp/classes/wrapped.hpp"
#include "godot_cpp/templates/hash_map.hpp"
#include "godot_cpp/variant/array.hpp"
#include "godot_cpp/variant/packed_string_array.hpp"
#include <tree_sitter/api.h>

#define LSP_MAX_BUFFER_SIZE 4194304
#define LSP_MAX_CLIENTS 8

#define LSP_NO_CLIENT -1

using namespace GDStyle::Parser;
class GDStyleLanguageProtocol : public JSONRPC {
	GDCLASS(GDStyleLanguageProtocol, JSONRPC)

	friend class TestGDScriptLanguageProtocolInitializer;

public:
	struct ClientBehavior {
		/** If `true` use snippet insert mode to position the cursor between braces of completion options. If `false` strip braces from completion options since we can't provide good UX for them. */
		bool use_snippets_for_brace_completion = false;
		/** HTML tags, e.g. `span`, which the client is capable of rendering inside Markdown content. Assumes full support for attributes e.g. `style`. */
		HashSet<String> markdown_allowed_html_tags;
	};

private:
	TreeParser parser;
	struct LSPeer : RefCounted {
		Ref<StreamPeerTCP> connection;

		uint8_t req_buf[LSP_MAX_BUFFER_SIZE];
		int req_pos = 0;
		bool has_header = false;
		bool has_content = false;
		int content_length = 0;
		PackedStringArray res_queue;
		int res_sent = 0;

		Error handle_data();
		Error send_data();

		/**
		 * Represents how the server should behave towards this client in certain situations.
		 * This gets derived from client capabilities so the configured behavior is guaranteed to be supported by the client.
		 */
		ClientBehavior behavior;

		/**
		 * Tracks all files that the client claimed, however for files deemed not relevant
		 * to the server the `text` might not be persisted.
		 */
		HashMap<String, LSP::TextDocumentItem> managed_files;
		HashMap<String, Tree> parse_results;

		void remove_cached_parser(const String &p_path) {
			HashMap<String, Tree>::Iterator cached = parse_results.find(p_path);
			if (cached) {
				parse_results.remove(cached);
			}
		}

		Tree parse_script(const String &p_path) {
			Tree tree = GDStyleLanguageProtocol::get_singleton()->parser.parse(
					managed_files[p_path].text);
			parse_results[p_path] = tree;
			return tree;
		}

		~LSPeer();
	};

	enum LSPErrorCode {
		RequestCancelled = -32800,
		ContentModified = -32801,
	};

	static GDStyleLanguageProtocol *singleton;

	HashMap<int, Ref<LSPeer>> clients;
	Ref<TCPServer> server;
	int latest_client_id = LSP_NO_CLIENT;
	int next_client_id = 0;

	int next_server_id = 0;

	Ref<GDStyleTextDocument> text_document;

	Error on_client_connected();
	void on_client_disconnected(const int &p_client_id);

	String process_message(const String &p_text);
	String format_output(const String &p_text);

	bool _initialized = false;

protected:
	static void _bind_methods();

	Variant initialize(const Dictionary &p_params);
	void initialized(const Variant &p_params);

public:
	_FORCE_INLINE_ static GDStyleLanguageProtocol *get_singleton() { return singleton; }
	_FORCE_INLINE_ Ref<GDStyleTextDocument> get_text_document() { return text_document; }

	_FORCE_INLINE_ bool is_initialized() const { return _initialized; }

	void poll(int p_limit_usec);
	Error start(int p_port, const String &p_bind_ip);
	void stop();

	void notify_client(const String &p_method, const Variant &p_params = Variant(), int p_client_id = -1);
	void request_client(const String &p_method, const Variant &p_params = Variant(), int p_client_id = -1);

	// Text Document Synchronization
	void lsp_did_open(const Dictionary &p_params);
	void lsp_did_change(const Dictionary &p_params);
	void lsp_did_close(const Dictionary &p_params);
	static String uri_to_path(const String &p_uri);

	// Completion
	Array lsp_completion(const Dictionary &p_params);
	void publish_diagnostics(const String &p_uri);
	Array document_symbol(const Dictionary &p_params);
	Variant hover(const Dictionary &p_params);
	/**
	 * Returns parse results for the given path, using the cache if available.
	 * If no such file exists, or the file is not a GDScript file a `nullptr` is returned.
	 */
	Tree get_parse_result(const String &p_path);
	/**
	 * Returns the HTML tags the client can render inside Markdown content, e.g. `span`.
	 * Defaults to an empty set if no client is connected.
	 *
	 * TODO: Remove after moving endpoints into unified class. Access non-null client directly.
	 */
	const HashSet<String> &get_client_markdown_allowed_html_tags() const;

	GDStyleLanguageProtocol();
	~GDStyleLanguageProtocol() {
		clients.clear();
	}

private:
	TSNode find_ancestor(TSNode node, const char *p_node_type);
	bool has_ancestor(TSNode node, const char *p_node_type);
	//does not include the type of node itself. ie can check if parent of identifier is [assignment, const_declaration]
	bool check_inheritance(TSNode node, PackedStringArray p_parents);
	bool check_inheritance_loose(TSNode node, PackedStringArray p_parents);
	Array get_theme_item_completion(TSNode node, const State &state);
	godot::Array compelete_references(TSNode node, const State &p_state);
	godot::Array complete_object_initializer_properties(TSNode node, const State &p_state);
	godot::Array list_control_nodes();
};
