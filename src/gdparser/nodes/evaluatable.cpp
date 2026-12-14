#include "evaluatable.h"
#include "utils.h"
namespace GDStyle::Parser::Nodes {

Evaluatable::Evaluatable(TSNode node) {
	TSPoint s = ts_node_start_point(node);
	TSPoint e = ts_node_end_point(node);
        _range = range(node);
}
ParseError Evaluatable::OK() {
	return ParseError();
}
ParseError Evaluatable::FAIL(const String &message) {
	return ParseError(_range, message);
}
ParseError Evaluatable::FAIL(TSNode node, const String &message) {
	TSPoint s = ts_node_start_point(node);
	TSPoint e = ts_node_end_point(node);
	return ParseError(range(node), message);
}

ParseError Evaluatable::OK(TSNode node) {
	return ParseError();
}

} //namespace GDStyle::Parser::Nodes
