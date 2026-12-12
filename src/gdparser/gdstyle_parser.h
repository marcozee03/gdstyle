#pragma once
#include "godot_cpp/classes/class_db_singleton.hpp"
#include "godot_cpp/classes/object.hpp"
#include "godot_cpp/classes/project_settings.hpp"
#include "godot_cpp/classes/ref.hpp"
#include "godot_cpp/classes/theme.hpp"
#include "godot_cpp/core/class_db.hpp"
#include "lsp/godot_lsp.h"
#include <tree_sitter/api.h>
#include <cstring>
using namespace godot;

extern "C" const TSLanguage *tree_sitter_gdstyle(void);
namespace GDStyle::Parser {
static bool node_is(TSNode node, const char *token) {
	return strcmp(ts_node_type(node), token) == 0;
}

#define ENSURE_NODE_IS_V(node, node_type, ret)                                      \
	ERR_FAIL_COND_V_MSG(ts_node_is_null(node), ret, "Could not parse null TSNode"); \
	ERR_FAIL_COND_V_MSG(!node_is(node, node_type), ret, vformat("Node is not " node_type " is %s", ts_node_type(node)));

TSNode field(TSNode n, const CharString &name);

inline Theme::DataType get_data_type_from_section(const String &p_string) {
	if (p_string == "Colors") {
		return Theme::DATA_TYPE_COLOR;
	}
	if (p_string == "Constants") {
		return Theme::DATA_TYPE_CONSTANT;
	}
	if (p_string == "Fonts") {
		return Theme::DATA_TYPE_FONT;
	}
	if (p_string == "FontSizes") {
		return Theme::DATA_TYPE_FONT_SIZE;
	}
	if (p_string == "Sounds") {
		return Theme::DATA_TYPE_SOUND;
	}
	if (p_string == "Icons") {
		return Theme::DATA_TYPE_ICON;
	}
	if (p_string == "Styles") {
		return Theme::DATA_TYPE_STYLEBOX;
	}
	return Theme::DATA_TYPE_MAX;
}
constexpr const char *get_section_name_from_data_type(Theme::DataType p_data_type) {
	switch (p_data_type) {
		case Theme::DATA_TYPE_COLOR:
			return "Colors";
		case Theme::DATA_TYPE_CONSTANT:
			return "Constants";
		case Theme::DATA_TYPE_FONT:
			return "Fonts";
		case Theme::DATA_TYPE_FONT_SIZE:
			return "FontSizes";
		case Theme::DATA_TYPE_ICON:
			return "Icons";
		case Theme::DATA_TYPE_STYLEBOX:
			return "Styles";
		case Theme::DATA_TYPE_SOUND:
			return "Sounds";
		default:
			return "Unknowns";
	}
}

class Tree {
private:
	friend class TreeParser;
	TSTree *tree = nullptr;
	Tree(TSTree *p_tree, const String &p_string);
	Tree(TSParser *parser, const String &p_string);
	Vector<LSP::Diagnostic> diagnostics;

	bool is_continuation_byte(char p_byte);

	uint32_t utf8_sequence_length(char p_lead);

	// Editors draw nothing for an empty range, which is what MISSING nodes have.
	// Widen it by one character, backwards if we're at the end of the line.
	void widen_if_empty(TSNode p_node, TSPoint &r_start, TSPoint &r_end);
	static constexpr uint32_t MAX_SNIPPET_BYTES = 40;
	// First line of the node's text, capped, for use in messages.
	String snippet(TSNode p_node);

	LSP::Diagnostic report_missing(TSNode p_node);

	LSP::Diagnostic report_error(TSNode p_node);

	void walk(TSNode p_node);

public:
	Tree();

	String src;
	CharString char_src;
	Tree &operator=(const Tree &p_other);

	Tree(const Tree &p_other);
	~Tree();
	operator TSTree *();
	Vector<LSP::Diagnostic> get_diagnostics();
};

class TreeParser {
private:
	TSParser *parser = nullptr;

public:
public:
	TreeParser();
	~TreeParser();
	Tree parse(const String &p_string);

	Ref<Theme> parse_gdstyle(const String &p_path, int p_flags);

	static Vector<LSP::CompletionItem> list_builtins(const String &p_parent_class);
	Vector<LSP::CompletionItem> list_globals();
};
} //namespace GDStyle::Parser
