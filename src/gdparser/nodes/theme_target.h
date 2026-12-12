#pragma once
#include "../gdstyle_parser.h"
#include "../state.h"
#include "godot_cpp/variant/string.hpp"
#include <tree_sitter/api.h>
using namespace godot;

namespace GDStyle::Parser::Nodes {
struct ThemeTarget;
typedef Vector<ThemeTarget> Targets;
struct ThemeTarget {
	String name = "";
	String base = "";
	static ThemeTarget parse(TSNode n, const State &p_state) {
		ENSURE_NODE_IS_V(n, "theme_target", ThemeTarget());
		ThemeTarget t;
		t.name = p_state.text(field(n, "name"));
		TSNode base_node = field(n, "base");
		if (!ts_node_is_null(base_node)) {
			t.base = p_state.text(base_node);
		}
		return t;
	}
	static Targets parse_targets(TSNode node, const State &p_state) {
		ENSURE_NODE_IS_V(node, "theme_declaration", Targets());

		uint32_t count = ts_node_named_child_count(node);

		Targets targets;
		// Pass 1: register targets (they precede the sections in the grammar)
		for (uint32_t i = 0; i < count; i++) {
			TSNode child = ts_node_named_child(node, i);
			if (!node_is(child, "theme_target")) {
				continue;
			}
			targets.push_back(ThemeTarget::parse(child, p_state));
		}
		return targets;
	}
};
} //namespace GDStyle::Parser::Nodes
