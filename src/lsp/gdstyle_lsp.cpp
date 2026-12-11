#include "gdstyle_lsp.h"
#include "gdparser/gdstyle_parser.h"
#include "godot_cpp/classes/global_constants.hpp"
#include "godot_cpp/classes/jsonrpc.hpp"
void GdstyleLSP::_bind_methods() {
	ClassDB::bind_method(D_METHOD("initialize", "params"), &GdstyleLSP::initialize);
	ClassDB::bind_method(D_METHOD("initialized", "params"), &GdstyleLSP::initialized);
	ClassDB::bind_method(D_METHOD("shutdown", "params"), &GdstyleLSP::shutdown);
	ClassDB::bind_method(D_METHOD("exit", "params"), &GdstyleLSP::exit);
	ClassDB::bind_method(D_METHOD("didOpen", "params"), &GdstyleLSP::didOpen);
	ClassDB::bind_method(D_METHOD("didChange", "params"), &GdstyleLSP::didChange);
	ClassDB::bind_method(D_METHOD("didClose", "params"), &GdstyleLSP::didClose);
	ClassDB::bind_method(D_METHOD("definition", "params"), &GdstyleLSP::definition);
	ClassDB::bind_method(D_METHOD("hover", "params"), &GdstyleLSP::hover);
	ClassDB::bind_method(D_METHOD("documentSymbol", "params"), &GdstyleLSP::documentSymbol);
}

GdstyleLSP::GdstyleLSP() {
	parser = ts_parser_new();
	ts_parser_set_language(parser, tree_sitter_gdstyle());
	rpc = memnew(JSONRPC);

	rpc->set_method("initialize", Callable(this, "initialize"));
	rpc->set_method("initialized", Callable(this, "initialized"));
	rpc->set_method("shutdown", Callable(this, "shutdown"));
	rpc->set_method("exit", Callable(this, "exit"));
	rpc->set_method("textDocument/didOpen", Callable(this, "did_open"));
	rpc->set_method("textDocument/didChange", Callable(this, "did_change"));
	rpc->set_method("textDocument/didClose", Callable(this, "did_close"));
	rpc->set_method("textDocument/definition", Callable(this, "definition"));
	rpc->set_method("textDocument/hover", Callable(this, "hover"));
	rpc->set_method("textDocument/documentSymbol", Callable(this, "document_symbol"));
}
GdstyleLSP::~GdstyleLSP() {
	memdelete(rpc);
	thread = nullptr;
}

Error GdstyleLSP::start(int p_port) {
	server.instantiate();
	auto err = server->listen(p_port, "127.0.0.1");
	print_error("ERR", err);
	if (err == godot::OK) {
		thread.instantiate();
		thread->start(callable_mp(this, &GdstyleLSP::thread_func));
	}
	return err;
}
void GdstyleLSP::thread_func() {
	while (!shutting_down) {
		poll();
		OS::get_singleton()->delay_msec(5);
	}
}

void GdstyleLSP::poll() {
	if (server->is_connection_available()) {
		peer = server->take_connection();
		inbuf.clear();
	}
	if (peer.is_null())
		return;
	peer->poll();
	if (peer->get_status() != StreamPeerTCP::STATUS_CONNECTED)
		return;

	int avail = peer->get_available_bytes();
	if (avail > 0) {
		Array r = peer->get_partial_data(avail); // [Error, PackedByteArray]
		if ((int)r[0] == OK)
			inbuf.append_array(r[1]);
	}

	for (;;) {
		// find "\r\n\r\n"
		int hdr_end = -1;
		for (int i = 0; i + 3 < inbuf.size(); i++) {
			if (inbuf[i] == '\r' && inbuf[i + 1] == '\n' && inbuf[i + 2] == '\r' && inbuf[i + 3] == '\n') {
				hdr_end = i;
				break;
			}
		}
		if (hdr_end < 0)
			return;

		String header = inbuf.slice(0, hdr_end).get_string_from_utf8();
		int len = -1;
		for (const String &line : header.split("\r\n")) {
			if (line.to_lower().begins_with("content-length:")) {
				len = line.get_slice(":", 1).strip_edges().to_int();
			}
		}
		ERR_FAIL_COND(len < 0);

		int total = hdr_end + 4 + len;
		if (inbuf.size() < total)
			return; // body incomplete

		String body = inbuf.slice(hdr_end + 4, total).get_string_from_utf8();
		inbuf = inbuf.slice(total);
		_handle_message(body);
	}
}

void GdstyleLSP::_handle_message(const String &p_body) {
	Variant parsed = JSON::parse_string(p_body);
	if (parsed.get_type() != Variant::DICTIONARY)
		return;
	Variant resp = rpc->process_action(parsed, false);
	if (resp.get_type() == Variant::DICTIONARY)
		_send(resp);
}
void GdstyleLSP::_publish_diagnostics(const String &p_uri) {

};

void GdstyleLSP::_send(const Variant &p_msg) {
	PackedByteArray body = JSON::stringify(p_msg).to_utf8_buffer();
	PackedByteArray out = String("Content-Length: " + itos(body.size()) + "\r\n\r\n").to_utf8_buffer();
	out.append_array(body);
	peer->put_data(out);
}
Dictionary GdstyleLSP::initialize(const Dictionary &) {
	Dictionary sync;
	sync["openClose"] = true;
	sync["change"] = 1; // 1 = full document on each change

	Dictionary caps;
	caps["textDocumentSync"] = sync;
	caps["definitionProvider"] = true;
	caps["hoverProvider"] = true;
	caps["documentSymbolProvider"] = true;

	Dictionary info;
	info["name"] = "gdstyle-ls";

	Dictionary res;
	res["capabilities"] = caps;
	res["serverInfo"] = info;
	return res;
}

Variant GdstyleLSP::shutdown(const Variant &) {
	shutting_down = true;
	return Variant(); // null result
}

void GdstyleLSP::didOpen(const Dictionary &p) {
	Dictionary td = p["textDocument"];
	String uri = td["uri"];
	Document &d = docs[uri];
	d.uri = uri;
	d.version = td["version"];
	_reparse(d, td["text"]);
	print_line("OPEN:", p);
	_publish_diagnostics(uri);
}

void GdstyleLSP::didChange(const Dictionary &p) {
	String uri = Dictionary(p["textDocument"])["uri"];
	Array changes = p["contentChanges"];
	if (!docs.has(uri) || changes.is_empty())
		return;
	Document &d = docs[uri];
	d.version = Dictionary(p["textDocument"])["version"];
	_reparse(d, Dictionary(changes[changes.size() - 1])["text"]);
	_publish_diagnostics(uri);
}

void GdstyleLSP::didClose(const Dictionary &p) {
	String uri = Dictionary(p["textDocument"])["uri"];
	if (docs.has(uri)) {
		if (docs[uri].tree)
			ts_tree_delete(docs[uri].tree);
		docs.erase(uri);
	}
	Dictionary params;
	params["uri"] = uri;
	params["diagnostics"] = Array(); // clear
	_send(rpc->make_notification("textDocument/publishDiagnostics", params));
}
godot::Variant GdstyleLSP::definition(const Dictionary &p_params) { return Variant(); }
godot::Variant GdstyleLSP::hover(const Dictionary &p_params) { return Variant(); }
godot::Variant GdstyleLSP::documentSymbol(const Dictionary &p_params) { return Variant(); }
godot::Dictionary GdstyleLSP::node_range(const Document &d, TSNode n) {
	return lsp_range(d, ts_node_start_point(n), ts_node_end_point(n));
}
void GdstyleLSP::collect_syntax_errors(const Document &d, TSNode n, Array &out, int max_count) {
	if (out.size() >= max_count)
		return;

	if (ts_node_is_missing(n)) {
		out.push_back(make_diag(d, ts_node_start_point(n), ts_node_end_point(n),
				vformat("Missing \"%s\"", ts_node_type(n))));
		return;
	}

	if (ts_node_is_error(n)) {
		TSPoint s = ts_node_start_point(n), e = ts_node_end_point(n);
		// Error nodes can span many lines; clip to the first line.
		if (e.row > s.row) {
			e.row = s.row;
			e.column = line_end_byte(d, s.row) - d.line_starts[s.row];
		}
		String snippet = node_text(d, n).get_slice("\n", 0).strip_edges();
		if (snippet.length() > 30)
			snippet = snippet.substr(0, 30) + "...";
		out.push_back(make_diag(d, s, e,
				snippet.is_empty() ? String("Syntax error") : vformat("Unexpected \"%s\"", snippet)));
		return; // children of an error node are noise
	}

	if (!ts_node_has_error(n))
		return; // prune clean subtrees

	uint32_t count = ts_node_child_count(n);
	for (uint32_t i = 0; i < count; i++) {
		collect_syntax_errors(d, ts_node_child(n, i), out, max_count);
	}
}

uint32_t GdstyleLSP::utf16_col_to_byte(const Document &d, uint32_t row, int utf16_col) {
	const uint8_t *p = (const uint8_t *)d.text.get_data() + d.line_starts[row];
	uint32_t i = 0;
	for (int units = 0; units < utf16_col;) {
		uint8_t b = p[i];
		if (b == '\n' || b == 0)
			break; // clamp at the end of the line
		if (b < 0x80) {
			i += 1;
			units += 1;
		} else if (b < 0xE0) {
			i += 2;
			units += 1;
		} else if (b < 0xF0) {
			i += 3;
			units += 1;
		} else {
			i += 4;
			units += 2;
		}
	}
	return i;
}

void GdstyleLSP::exit(const Variant &) { /* close peer, stop the loop */ }
void GdstyleLSP::_reparse(Document &d, const String &text) {
	d.text = text.utf8();
	d.line_starts.clear();
	d.line_starts.push_back(0);
	for (int i = 0; i < d.text.length(); i++) {
		if (d.text[i] == '\n')
			d.line_starts.push_back(i + 1);
	}
	TSTree *t = ts_parser_parse_string(parser, nullptr, d.text.get_data(), (uint32_t)d.text.length());
	if (d.tree)
		ts_tree_delete(d.tree);
	d.tree = t;
}
void GdstyleLSP::_publish_diagnostics(Document &d) {
	Array diags;
	if (d.tree) {
		collect_syntax_errors(d, ts_tree_root_node(d.tree), diags, 50);
	}

	Dictionary params;
	params["uri"] = d.uri;
	params["version"] = d.version;
	params["diagnostics"] = diags;
	_send(rpc->make_notification("textDocument/publishDiagnostics", params));
}
void GdstyleLSP::_clear_diagnostics(const String &p_uri) {
	Dictionary params;
	params["uri"] = p_uri;
	params["diagnostics"] = Array();
	_send(rpc->make_notification("textDocument/publishDiagnostics", params));
}
