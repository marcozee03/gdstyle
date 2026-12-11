#include "theme_declaration.h"
#include "godot_cpp/classes/audio_stream.hpp"
#include "godot_cpp/classes/font.hpp"
#include "godot_cpp/classes/style_box.hpp"
#include "godot_cpp/classes/texture2d.hpp"

ThemeDeclaration ThemeDeclaration::parse(TSNode node, const ParserState &p_state) {
	ENSURE_NODE_IS_V(node, "theme_declaration", ThemeDeclaration());
	ThemeDeclaration declaration;
	declaration.targets = ThemeTarget::parse_targets(node, p_state);
	uint32_t count = ts_node_named_child_count(node);
	for (uint32_t i = 0; i < count; i++) {
		TSNode section = ts_node_named_child(node, i);
		if (node_is(section, "comment")) {
			continue;
		}
		if (node_is(section, "colors_section")) {
			declaration.colors.append_array(parse_section(section, p_state));
		}
		if (node_is(section, "constants_section")) {
			declaration.constants.append_array(parse_section(section, p_state));
		}
		if (node_is(section, "fonts_section")) {
			declaration.fonts.append_array(parse_section(section, p_state));
		}
		if (node_is(section, "font_sizes_section")) {
			declaration.font_sizes.append_array(parse_section(section, p_state));
		}
		if (node_is(section, "sounds_section")) {
			declaration.sounds.append_array(parse_section(section, p_state));
		}
		if (node_is(section, "icons_section")) {
			declaration.icons.append_array(parse_section(section, p_state));
		}
		if (node_is(section, "styles_section")) {
			declaration.styles.append_array(parse_section(section, p_state));
		}
	}
	return declaration;
}
Section ThemeDeclaration::parse_section(TSNode n, const ParserState &p_state) {
	ERR_FAIL_COND_V_MSG(!String(ts_node_type(n)).ends_with("section"), Section(), "Node is not entry");
	Section section;
	uint32_t count = ts_node_named_child_count(n);
	for (uint32_t i = 0; i < count; i++) {
		TSNode entry = ts_node_named_child(n, i);
		if (node_is(entry, "comment")) {
			continue;
		}
		section.push_back(Assignment::parse(entry, p_state));
	}
	return section;
}
void ThemeDeclaration::apply_to_theme(ParserState &p_state) {
	for (auto target : targets) {
		p_state.theme->add_type(target.name);
		// print_line("Target:", target.name, target.base);
		if (!target.base.is_empty()) {
			p_state.theme->set_type_variation(target.name, target.base);
		}
		for (auto entry : colors) {
			// print_line("Entry:", entry.name, entry.value);
			p_state.theme->set_color(entry.name, target.name, static_cast<Color>(entry.value));
		}
		for (auto entry : constants) {
			// print_line("Entry:", entry.name, entry.value);
			p_state.theme->set_constant(entry.name, target.name, static_cast<int32_t>(entry.value));
		}
		for (auto entry : fonts) {
			// print_line("Entry:", entry.name, entry.value);
			p_state.theme->set_font(entry.name, target.name, static_cast<Ref<Font>>(entry.value));
		}
		for (auto entry : font_sizes) {
			// print_line("Entry:", entry.name, entry.value);
			p_state.theme->set_font_size(entry.name, target.name, static_cast<int32_t>(entry.value));
		}
		for (auto entry : sounds) {
			// print_line("Entry:", entry.name, entry.value);
			p_state.theme->set_sound(entry.name, target.name, static_cast<Ref<AudioStream>>(entry.value));
		}
		for (auto entry : icons) {
			// print_line("Entry:", entry.name, entry.value);
			p_state.theme->set_icon(entry.name, target.name, static_cast<Ref<Texture2D>>(entry.value));
		}
		for (auto entry : styles) {
			// print_line("Entry:", entry.name, entry.value);
			p_state.theme->set_stylebox(entry.name, target.name, static_cast<Ref<StyleBox>>(entry.value));
		}
	}
}
