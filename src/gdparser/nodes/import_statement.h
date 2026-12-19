#pragma once
#include "gdparser/tree.h"
#include "utils.h"
#include <tree_sitter/api.h>

namespace GDStyle::Parser::Nodes {

struct ImportStatement {
	Ref<Theme> import;
	ImportStatement() = default;
	ImportStatement(TSNode n, const GDStyle::Parser::Tree &p_source) {
		import = p_source.parse_value(field(n, "theme"));
	}
};
} //namespace GDStyle::Parser::Nodes
