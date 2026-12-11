// gdstyle_lsp.h
#pragma once
#include "godot_cpp/classes/os.hpp"
#include "godot_cpp/classes/thread.hpp"
#include <tree_sitter/api.h>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/classes/jsonrpc.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/stream_peer_tcp.hpp>
#include <godot_cpp/classes/tcp_server.hpp>
#include <godot_cpp/templates/hash_map.hpp>

using namespace godot;

struct Document {
	String uri;
	int version = 0;
	CharString text; // the buffer tree-sitter parsed
	TSTree *tree = nullptr;
	Vector<uint32_t> line_starts; // byte offset of each line start
};

class GdstyleLSP : public RefCounted {
	GDCLASS(GdstyleLSP, RefCounted)

	JSONRPC *rpc;
	Ref<TCPServer> server;
	Ref<StreamPeerTCP> peer;
	PackedByteArray inbuf;
	TSParser *parser = nullptr;
	HashMap<String, Document> docs;
	bool shutting_down = false;

	void _send(const Variant &p_msg);
	void _handle_message(const String &p_body);
	void _publish_diagnostics(const String &p_uri);

	Ref<Thread> thread;

private:
	void _reparse(Document &d, const String &text);
	void _publish_diagnostics(Document &d);
	void _clear_diagnostics(const String &p_uri);

protected:
	static void _bind_methods();

public:
	GdstyleLSP();
	~GdstyleLSP();

	Error start(int p_port);
	void thread_func();
	void poll(); // call regularly (thread loop or _process)
	// LSP handlers (all bound)
	Dictionary initialize(const Dictionary &p_params);
	void initialized(const Dictionary &p_params) {}
	Variant shutdown(const Variant &p_params);
	void exit(const Variant &p_params);
	void didOpen(const Dictionary &p_params);
	void didChange(const Dictionary &p_params);
	void didClose(const Dictionary &p_params);
	Variant definition(const Dictionary &p_params);
	Variant hover(const Dictionary &p_params);
	Variant documentSymbol(const Dictionary &p_params);
	static int byte_col_to_utf16(const Document &d, uint32_t row, uint32_t byte_col) {
		const uint8_t *p = (const uint8_t *)d.text.get_data() + d.line_starts[row];
		int units = 0;
		for (uint32_t i = 0; i < byte_col;) {
			uint8_t b = p[i];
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
		return units;
	}

	static uint32_t line_end_byte(const Document &d, uint32_t row) {
		if (row + 1 < (uint32_t)d.line_starts.size()) {
			uint32_t e = d.line_starts[row + 1] - 1; // exclude '\n'
			if (e > d.line_starts[row] && d.text[e - 1] == '\r')
				e--;
			return e;
		}
		return (uint32_t)d.text.length();
	}

	static String node_text(const Document &d, TSNode n) {
		if (ts_node_is_null(n)) {
			return String();
		}
		uint32_t s = ts_node_start_byte(n);
		uint32_t e = ts_node_end_byte(n);
		return String::utf8(d.text.get_data() + s, e - s);
	}
	static Dictionary make_diag(const Document &d, TSPoint s, TSPoint e, const String &msg) {
		// Zero-width ranges are invisible in many clients: widen to one character.
		Dictionary start = lsp_pos(d, s), end = lsp_pos(d, e);
		if (s.row == e.row && (int)start["character"] == (int)end["character"]) {
			int line_len = byte_col_to_utf16(d, s.row, line_end_byte(d, s.row) - d.line_starts[s.row]);
			int c = start["character"];
			if (c < line_len) {
				end["character"] = c + 1;
			} else if (c > 0) {
				start["character"] = c - 1; // at end of line: highlight the previous char
			}
		}
		Dictionary range;
		range["start"] = start;
		range["end"] = end;

		Dictionary diag;
		diag["range"] = range;
		diag["severity"] = 1; // Error
		diag["source"] = "gdstyle";
		diag["message"] = msg;
		return diag;
	}

	static Dictionary lsp_pos(const Document &d, TSPoint p) {
		Dictionary o;
		o["line"] = (int)p.row;
		o["character"] = byte_col_to_utf16(d, p.row, p.column);
		return o;
	}

	static Dictionary lsp_range(const Document &d, TSPoint s, TSPoint e) {
		Dictionary r;
		r["start"] = lsp_pos(d, s);
		r["end"] = lsp_pos(d, e);
		return r;
	}

	static Dictionary node_range(const Document &d, TSNode n);
	static void collect_syntax_errors(const Document &d, TSNode n, Array &out, int max_count);
	static uint32_t utf16_col_to_byte(const Document &d, uint32_t row, int utf16_col);
};
