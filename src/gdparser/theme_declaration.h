#pragma once
#include "assignment.h"
#include "theme_target.h"
typedef Vector<Assignment> Section;

struct ThemeDeclaration {
	Targets targets;
	Section colors;
	Section constants;
	Section fonts;
	Section font_sizes;
	Section sounds;
	Section icons;
	Section styles;
	static ThemeDeclaration parse(TSNode node, const ParserState &p_state);
	static Section parse_section(TSNode n, const ParserState &p_state);
	void apply_to_theme(ParserState &p_state);
};
