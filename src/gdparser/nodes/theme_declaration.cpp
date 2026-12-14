#include "theme_declaration.h"
#include "utils.h"

namespace GDStyle::Parser::Nodes {
ThemeDeclaration::ThemeDeclaration(TSNode node, const Tree &p_source) {
	ENSURE_NODE_IS(node, "theme_declaration");
	targets = ThemeTarget::parse_targets(node, p_source);
	uint32_t count = ts_node_named_child_count(node);
	for (uint32_t i = 0; i < count; i++) {
		TSNode section = ts_node_named_child(node, i);
		if (node_is(section, "comment")) {
			continue;
		}
		if (node_is(section, "section")) {
			auto name = p_source.text(field(section, "name"));
			Theme::DataType data_type = get_data_type_from_section(name.stringify());
			sections[data_type].append_array(parse_section(section, p_source));
		}
	}
}
Section ThemeDeclaration::parse_section(TSNode n, const Tree &p_source) {
	ENSURE_NODE_IS_V(n, "section", Section());
	Section section;
	uint32_t count = ts_node_named_child_count(n);
	for (uint32_t i = 1; i < count; i++) {
		TSNode entry = ts_node_named_child(n, i);
		if (node_is(entry, "comment") || node_is(entry, "ERROR")) {
			continue;
		}
		section.push_back(Assignment(entry, p_source));
	}
	return section;
}
void ThemeDeclaration::apply_to_theme(const Tree &p_state, Ref<Theme> p_theme) {
	for (auto target : targets) {
		p_theme->add_type(target.name);
		if (!target.base.is_empty()) {
			p_theme->set_type_variation(target.name, target.base);
		}
		for (int i = 0; i < (int)Theme::DATA_TYPE_MAX; i++) {
			for (auto entry : sections[i]) {
				p_theme->set_theme_item((Theme::DataType)i, entry.name, target.name, entry.value);
			}
		}
	}
}
} //namespace GDStyle::Parser::Nodes
