#include "gdstyle_parser.h"
#include "gdparser/nodes/import_statement.h"
#include "godot_cpp/classes/file_access.hpp"
#include "godot_cpp/classes/font.hpp"
#include "godot_cpp/classes/project_settings.hpp"
#include "godot_cpp/classes/resource_loader.hpp"
#include "lsp/godot_lsp.h"
#include "nodes/theme_declaration.h"
namespace GDStyle::Parser {
using namespace Nodes;
TreeParser::TreeParser() {
	parser = ts_parser_new();
	ts_parser_set_language(parser, tree_sitter_gdstyle());
}
TreeParser::~TreeParser() {
	ts_parser_delete(parser);
}
Tree TreeParser::parse(const String &p_string) {
	return Tree(parser, p_string);
}

Ref<Theme> TreeParser::parse_gdstyle(const String &p_path, int p_flags) {
	String file_content = FileAccess::get_file_as_string(p_path);

	Tree tree = parse(file_content);
	TSNode root = ts_tree_root_node(tree);

	for (auto constants : tree.constants) {
		Ref<Resource> res = constants.value;
		if (res.is_valid() && !res->get_scene_unique_id().is_empty()) {
			res->set_scene_unique_id(constants.key);
			String path = vformat("%s::%s", p_path, constants.key);
			//HACK: this isn't ideal but it's good enough for handling resource reloading;
			res->take_over_path(path);
		}
	}
	if (ts_node_has_error(root)) {
		print_error("syntax errors present");
		return Variant();
	}

	Ref<Theme> theme;
	theme.instantiate();
	uint32_t count = ts_node_named_child_count(root);
	if (tree.constants.has("default_base_scale")) {
		theme->set_default_base_scale(static_cast<float>(tree.constants["default_base_scale"]));
	}
	if (tree.constants.has("default_font")) {
		theme->set_default_font(static_cast<Ref<Font>>(tree.constants["default_font"]));
	}
	if (tree.constants.has("default_font_size")) {
		theme->set_default_font_size(static_cast<int32_t>(tree.constants["default_font_size"]));
	}
	for (uint32_t i = 0; i < count; i++) {
		TSNode node = ts_node_named_child(root, i);
		if (node_is(node, "theme_declaration")) {
			ThemeDeclaration declaration(node, tree);
			declaration.apply_to_theme(tree, theme);
		} else if (node_is(node, "import")) {
			ImportStatement import(node, tree);
			if (import.import.is_valid()) {
				theme->merge_with(import.import);
			}
		}
	}
	return theme;
}
godot::Vector<LSP::CompletionItem> TreeParser::list_builtins(const String &p_parent_class) {
	Vector<LSP::CompletionItem> controls;
	for (auto child : ClassDB::get_inheriters_from_class(p_parent_class)) {
		LSP::CompletionItem comp;
		comp.label = child;
		comp.kind = LSP::CompletionItemKind::Class;
		controls.push_back(comp);
	}
	return controls;
}
godot::Vector<LSP::CompletionItem> TreeParser::list_globals() {
	Vector<LSP::CompletionItem> controls;
	for (auto var : ProjectSettings::get_singleton()->get_global_class_list()) {
		Dictionary dict = var;
		LSP::CompletionItem comp;
		comp.label = dict["class"];
		comp.detail = "extends " + dict["base"].stringify();
		comp.kind = LSP::CompletionItemKind::Class;
		comp.documentation = vformat("**%s** extends **%s**\n\n---\n\n%s\n%s", dict["name"], dict["base"], dict["language"], dict["path"]);
		controls.push_back(comp);
	}
	return controls;
}
godot::Vector<LSP::CompletionItem> TreeParser::get_theme_items(Theme::DataType dataType, const String &type, const String &base) {
	Ref<Theme> theme = ThemeDB::get_singleton()->get_default_theme();
	Vector<LSP::CompletionItem> ret;
	for (auto theme_item : theme->get_theme_item_list(dataType, type)) {
		LSP::CompletionItem item;
		item.label = theme_item;
		item.kind = LSP::CompletionItemKind::Property;
		item.detail = type;
		ret.push_back(item);
	}
	for (auto theme_item : theme->get_theme_item_list(dataType, base)) {
		LSP::CompletionItem item;
		item.label = theme_item;
		item.kind = LSP::CompletionItemKind::Property;
		item.detail = base;
		ret.push_back(item);
	}
	return ret;
}
godot::Vector<LSP::CompletionItem> TreeParser::get_sections() {
	Vector<LSP::CompletionItem> ret;
	for (int i = 0; i < Theme::DataType::DATA_TYPE_MAX; i++) {
		LSP::CompletionItem item;
		item.label = Nodes::get_section_name_from_data_type(Theme::DataType(i));
		item.insertText = item.label = ":";
		item.kind = LSP::CompletionItemKind::Keyword;
		ret.push_back(item);
	}
	return ret;
}

godot::Vector<LSP::CompletionItem> TreeParser::complete_object_initializer_properties(const String &p_class_name) {
	Vector<LSP::CompletionItem> ret;
	for (auto &dict : ClassDB::class_get_property_list(p_class_name, false)) {
		PropertyInfo propInfo = PropertyInfo::from_dict(dict);
		if (!(propInfo.usage & PROPERTY_USAGE_STORAGE)) {
			continue;
		}
		LSP::CompletionItem item;
		item.label = propInfo.name;
		item.detail = propInfo.class_name;
		if (propInfo.class_name.is_empty()) {
			item.detail = Variant::get_type_name(propInfo.type);
		}
		item.kind = LSP::CompletionItemKind::Property;
		ret.push_back(item);
	}
	return ret;
}

} //namespace GDStyle::Parser
