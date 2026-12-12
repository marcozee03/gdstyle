// External scanner for gdstyle: indentation (_indent/_dedent) and statement ends (_newline).
//
// The scanner is consulted before every token. It only produces tokens at a line break
// (or at end of file) and only when the parser says the token is valid there:
//
//   _indent   next line is indented deeper than the current block, and a block may start
//   _dedent   next line is indented less than the current block, and a block may end
//   _newline  the logical line ends here, and the grammar allows a statement to end
//
// All three are zero-width. Because they don't consume the whitespace, a following call
// rescans the same line break; that is how several _dedent tokens are produced in a row,
// one per call, until the indent stack matches the next line.

#include "tree_sitter/parser.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

// Order must match `externals` in grammar.js.
enum TokenType {
	INDENT,
	DEDENT,
	ERROR_SENTINEL,
	NEWLINE,
};

#define MAX_DEPTH 100
#define TAB_WIDTH 4

typedef struct {
	uint16_t indents[MAX_DEPTH]; // indents[0] is always 0
	uint8_t size;
} Scanner;

void *tree_sitter_gdstyle_external_scanner_create(void) {
	Scanner *s = (Scanner *)calloc(1, sizeof(Scanner));
	s->indents[0] = 0;
	s->size = 1;
	return s;
}

void tree_sitter_gdstyle_external_scanner_destroy(void *payload) {
	free(payload);
}

unsigned tree_sitter_gdstyle_external_scanner_serialize(void *payload, char *buffer) {
	Scanner *s = (Scanner *)payload;
	unsigned n = 0;
	for (uint8_t i = 0; i < s->size; i++) {
		buffer[n++] = (char)(s->indents[i] & 0xFF);
		buffer[n++] = (char)(s->indents[i] >> 8);
	}
	return n;
}

void tree_sitter_gdstyle_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
	Scanner *s = (Scanner *)payload;
	s->size = 0;
	for (unsigned i = 0; i + 1 < length && s->size < MAX_DEPTH; i += 2) {
		s->indents[s->size++] =
				(uint16_t)((unsigned char)buffer[i] | ((unsigned char)buffer[i + 1] << 8));
	}
	if (s->size == 0) {
		s->indents[0] = 0;
		s->size = 1;
	}
}

static inline void skip(TSLexer *lexer) { lexer->advance(lexer, true); }

bool tree_sitter_gdstyle_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
	Scanner *s = (Scanner *)payload;

	// The parser marks every external token valid while it recovers from an error, so the
	// sentinel (which no grammar rule uses) is only ever "valid" in that mode.
	bool error_mode = valid_symbols[ERROR_SENTINEL];

	if (!valid_symbols[INDENT] && !valid_symbols[DEDENT] && !valid_symbols[NEWLINE]) {
		return false;
	}

	// Tokens are zero-width: they end where the scan started.
	lexer->mark_end(lexer);

	bool found_eol = false;
	uint32_t indent = 0;

	for (;;) {
		if (lexer->eof(lexer)) {
			// End of file closes every open block and ends the last line.
			indent = 0;
			found_eol = true;
			break;
		}
		int32_t c = lexer->lookahead;
		if (c == '\n') {
			found_eol = true;
			indent = 0;
			skip(lexer);
		} else if (c == ' ') {
			indent++;
			skip(lexer);
		} else if (c == '\t') {
			indent += TAB_WIDTH;
			skip(lexer);
		} else if (c == '\r' || c == '\f') {
			skip(lexer);
		} else if (c == '#') {
			// A comment after code on the same line is an ordinary extra: don't produce
			// anything, the lexer will consume it and we are called again at the line break.
			if (!found_eol) {
				return false;
			}
			// A comment-only line must not influence indentation: skip it entirely.
			while (!lexer->eof(lexer) && lexer->lookahead != '\n') {
				skip(lexer);
			}
		} else {
			break;
		}
	}

	if (!found_eol) {
		return false;
	}

	uint16_t top = s->indents[s->size - 1];
	if (indent > 0xFFFF) {
		indent = 0xFFFF;
	}

	if (valid_symbols[INDENT] && indent > top && s->size < MAX_DEPTH) {
		s->indents[s->size++] = (uint16_t)indent;
		lexer->result_symbol = INDENT;
		return true;
	}

	if (valid_symbols[DEDENT] && indent < top && s->size > 1) {
		s->size--;
		lexer->result_symbol = DEDENT;
		return true;
	}

	if (valid_symbols[NEWLINE] && !error_mode) {
		lexer->result_symbol = NEWLINE;
		return true;
	}

	return false;
}
