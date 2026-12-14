#pragma once
#include "gdparser/tree.h"
#include "godot_cpp/classes/ref.hpp"
#include "godot_cpp/classes/theme.hpp"
#include "godot_cpp/classes/theme_db.hpp"
#include "lsp/godot_lsp.h"
#include <tree_sitter/api.h>
using namespace godot;

extern "C" const TSLanguage *tree_sitter_gdstyle(void);
namespace GDStyle::Parser {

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
	static Vector<LSP::CompletionItem> list_globals();
	static Vector<LSP::CompletionItem> get_theme_items(Theme::DataType dataType, const String &type, const String &base);
	static Vector<LSP::CompletionItem> get_sections() ;
	static Vector<LSP::CompletionItem> complete_object_initializer_properties(const String &p_class_name);
};
} //namespace GDStyle::Parser
