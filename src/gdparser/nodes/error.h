#include "godot_cpp/variant/string.hpp"
#include "lsp/godot_lsp.h"

namespace GDStyle::Parser::Nodes {

class ParseError {
	friend class Evaluatable;
	bool success = true;

	LSP::Range range;
	String msg;

private:
	ParseError();
	ParseError(LSP::Range range, const String &p_message);

public:
	operator bool() {
		return success;
	}
	LSP::Range get_range();
	String get_message();
};

} //namespace GDStyle::Parser::Nodes
