#include "error.h"
namespace GDStyle::Parser::Nodes {
ParseError::ParseError() : success(true) {}

ParseError::ParseError(LSP::Range p_range, const String &p_message) : success(false) {
	range = p_range;
	msg = p_message;
}
LSP::Range ParseError::get_range() {
	return range;
}
godot::String ParseError::get_message() {
	return msg;
}

} //namespace GDStyle::Parser::Nodes
