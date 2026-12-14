#pragma once
#include "assignment.h"
#include "theme_target.h"
namespace GDStyle::Parser::Nodes {
typedef Vector<Assignment> Section;
struct ThemeDeclaration {
	Targets targets;
	Section sections[Theme::DATA_TYPE_MAX];
	ThemeDeclaration() = default;
	ThemeDeclaration(TSNode node, const Tree &p_source);
	static Section parse_section(TSNode n, const Tree &p_source);
	void apply_to_theme(const Tree &p_state, Ref<Theme> p_theme);
};
} //namespace GDStyle::Parser::Nodes
