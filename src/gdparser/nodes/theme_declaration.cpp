#include "theme_declaration.h"

namespace GDStyle::Parser::Nodes {
ThemeDeclaration ThemeDeclaration::parse(TSNode node, const State &p_state) {
	ENSURE_NODE_IS_V(node, "theme_declaration", ThemeDeclaration());
	ThemeDeclaration declaration;
	declaration.targets = ThemeTarget::parse_targets(node, p_state);
	uint32_t count = ts_node_named_child_count(node);
	for (uint32_t i = 0; i < count; i++) {
		TSNode section = ts_node_named_child(node, i);
		if (node_is(section, "comment")) {
			continue;
		}
		if (node_is(section, "section")) {
			auto name = p_state.text(field(section, "name"));
			Theme::DataType data_type = get_data_type_from_section(name);
			declaration.sections[data_type].append_array(parse_section(section, p_state));
		}
	}
	return declaration;
}
Section ThemeDeclaration::parse_section(TSNode n, const State &p_state) {
	ENSURE_NODE_IS_V(n, "section", Section());
	Section section;
	uint32_t count = ts_node_named_child_count(n);
	for (uint32_t i = 1; i < count; i++) {
		TSNode entry = ts_node_named_child(n, i);
		if (node_is(entry, "comment")) {
			continue;
		}
		section.push_back(Assignment::parse(entry, p_state));
	}
	return section;
}
void ThemeDeclaration::apply_to_theme(State &p_state) {
	for (auto target : targets) {
		p_state.theme->add_type(target.name);
		// print_line("Target:", target.name, target.base);
		if (!target.base.is_empty()) {
			p_state.theme->set_type_variation(target.name, target.base);
		}
		for (int i = 0; i < (int)Theme::DATA_TYPE_MAX; i++) {
			for (auto entry : sections[i]) {
				p_state.theme->set_theme_item((Theme::DataType)i, entry.name, target.name, entry.value);
			}
		}
	}
}
} //namespace GDStyle::Parser::Nodes
