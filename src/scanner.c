#include "tree_sitter/parser.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Must match the order of `externals` in grammar.js
enum TokenType { INDENT, DEDENT, ERROR_SENTINEL };

#define MAX_DEPTH 64

typedef struct {
  uint8_t len;                 // entries in stack
  uint16_t stack[MAX_DEPTH];   // indentation columns; stack[0] == 0
} Scanner;

void *tree_sitter_gdstyle_external_scanner_create(void) {
  Scanner *s = calloc(1, sizeof(Scanner));
  s->len = 1;
  return s;
}

void tree_sitter_gdstyle_external_scanner_destroy(void *p) { free(p); }

unsigned tree_sitter_gdstyle_external_scanner_serialize(void *p, char *buf) {
  Scanner *s = p;
  buf[0] = (char)s->len;
  memcpy(buf + 1, s->stack, s->len * sizeof(uint16_t));
  return 1 + s->len * sizeof(uint16_t);
}

void tree_sitter_gdstyle_external_scanner_deserialize(void *p, const char *buf, unsigned n) {
  Scanner *s = p;
  s->len = 1;
  s->stack[0] = 0;
  if (n == 0) return;
  s->len = (uint8_t)buf[0];
  memcpy(s->stack, buf + 1, s->len * sizeof(uint16_t));
}

bool tree_sitter_gdstyle_external_scanner_scan(void *p, TSLexer *lexer, const bool *valid) {
  Scanner *s = p;

  // The sentinel is only "valid" during error recovery. Don't invent tokens then.
  if (valid[ERROR_SENTINEL]) return false;

  lexer->mark_end(lexer);          // tokens are zero-width, at the current position

  bool saw_newline = false;
  uint32_t col = 0;

  for (;;) {
    if (lexer->eof(lexer)) { saw_newline = true; col = 0; break; }
    int32_t c = lexer->lookahead;
    if (c == ' ')        col += 1;
    else if (c == '\t')  col += 8 - (col % 8);
    else if (c == '\r')  { /* ignore */ }
    else if (c == '\n')  { saw_newline = true; col = 0; }   // blank lines reset the count
    else break;
    lexer->advance(lexer, true);
  }

  if (!saw_newline) return false;                // indentation only matters at line start
  if (lexer->lookahead == '#') return false;     // comment-only line: ignore for layout

  uint16_t top = s->stack[s->len - 1];

  if (col > top && valid[INDENT]) {
    if (s->len < MAX_DEPTH) s->stack[s->len++] = (uint16_t)col;
    lexer->result_symbol = INDENT;
    return true;
  }
  if (col < top && valid[DEDENT]) {
    s->len--;                                    // one per call; we are called again at the same spot
    lexer->result_symbol = DEDENT;
    return true;
  }
  return false;
}
