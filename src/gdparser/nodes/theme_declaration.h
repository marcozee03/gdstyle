#pragma once
#include "assignment.h"
#include "theme_target.h"
namespace GDStyle::Parser::Nodes {
typedef Vector<Assignment> Section;
struct ThemeDeclaration {
	Targets targets;
	Section sections[Theme::DATA_TYPE_MAX];
	static ThemeDeclaration parse(TSNode node, const State &p_state);
	static Section parse_section(TSNode n, const State &p_state);
	void apply_to_theme(State &p_state);
};
} //namespace GDStyle::Parser::Nodes
