
#pragma once
#ifdef TOOLS_ENABLED
#include "../lsp/godot_lsp.h"
#endif
#include "char_string_view.h"
#include "godot_cpp/templates/a_hash_map.hpp"
#include "godot_cpp/variant/string.hpp"
#include "nodes/error.h"
#include "type_info.h"
#include <tree_sitter/api.h>
namespace GDStyle::Parser {
using namespace godot;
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

	void _get_constants();

public:
	AHashMap<String, Variant> constants;
	Tree();

	CharString source;
	Tree &operator=(const Tree &p_other);

	Tree(const Tree &p_other);
	~Tree();
	operator TSTree *();
	Vector<LSP::Diagnostic> get_diagnostics();

	CharStringView text(TSNode n) const;
	godot::Variant parse_value(TSNode n) const;
	Nodes::ParseError parse_value_errors(TSNode n) const;
#ifdef TOOLS_ENABLED
	Vector<LSP::CompletionItem> complete_references(const String &p_base_type);
	godot::Vector<LSP::CompletionItem> complete_references(Variant::Type p_base_type);
	godot::Vector<LSP::CompletionItem> complete_references(TypeInfo p_base_type);
	Vector<LSP::CompletionItem> get_theme_item_completion(TSNode node);
	Vector<LSP::TextEdit> rename(const String &p_constant, const String &p_new_name);
	Vector<LSP::Location> find_references(const String &p_constant);
	Vector<LSP::Location> goto_definition(const String &p_constant);
#endif
	void print_ancestors(TSNode node);
	void semantic_errors();
};

} //namespace GDStyle::Parser
