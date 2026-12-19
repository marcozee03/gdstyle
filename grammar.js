/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

// Call arguments: comma is optional and only allowed *between* items
const arg_list = (rule, term) =>
  optional(seq(rule, repeat(seq(choice(",", optional(term)), rule))));
const list = (rule) => repeat(seq(rule, optional(",")));
// wrap with optional if you want it to be of 0 size;
const strict_list = (rule, newline) =>
  seq(rule, repeat(seq(",", optional(newline), rule)));

const gen_assignment = (value) =>
  seq(
    field("name", value.name),
    optional(seq(":", field("type", value.type))),
    "=",
    field("value", value.rule),
    value.term,
  );

export default grammar({
  name: "gdstyle",

  extras: ($) => [/\s/, $.comment],
  word: ($) => $.identifier,

  // Order must match `enum TokenType` in scanner.c
  externals: ($) => [$._indent, $._dedent, $._error_sentinel, $._newline],

  rules: {
    source_file: ($) =>
      repeat(choice($.import, $.const_declaration, $.theme_declaration)),
    // const value : Color = "#ff6688AA"
    const_declaration: ($) => seq("const", $.assignment),
    import: ($) => seq("import", field("theme", $.string)),

    assignment: ($) =>
      seq(choice($._typed_assignment, $._untyped_assignment), $._terminator),
    _typed_assignment: ($) =>
      seq(
        field("name", $.identifier),
        seq(":", field("type", $.identifier)),
        "=",
        field("value", $._value),
      ),
    _untyped_assignment: ($) =>
      seq(field("name", $.identifier), "=", field("value", $._value)),

    _terminator: ($) => choice(";", $._newline),
    _pass: ($) => seq("pass", $._terminator),

    theme_declaration: ($) =>
      seq(
        strict_list(field("target", $.theme_target), $._newline),
        ":",
        seq(
          $._indent,
          choice(seq(repeat($.section), optional($._pass)), $._pass),
          $._dedent,
        ),
      ),

    theme_target: ($) =>
      seq(
        field("name", $.identifier),
        optional(seq("extends", field("base", $.identifier))),
      ),

    section: ($) => seq(field("name", $.identifier), ":", $._body),

    _body: ($) =>
      seq(
        $._indent,
        choice(
          seq(
            repeat1(
              seq(alias($._untyped_assignment, $.assignment), $._terminator),
            ),
            optional($._pass),
          ),
          $._pass,
        ),
        $._dedent,
      ),

    _initializer_list: ($) =>
      seq(
        "{",
        optional(
          seq(
            alias($._untyped_assignment, $.assignment),
            repeat(
              seq(
                choice(",", $._newline),
                alias($._untyped_assignment, $.assignment),
              ),
            ),
            optional($._newline),
          ),
        ),
        "}",
      ),

    _call_list: ($) =>
      seq(
        "(",
        optional(
          seq($._value, repeat(seq(",", optional($._newline), $._value))),
        ),
        ")",
      ),

    object_initializer: ($) =>
      seq(field("type", $.identifier), $._initializer_list),

    variant_initializer: ($) => seq(field("type", $.identifier), $._call_list),

    reference: ($) => $.identifier,

    _value: ($) =>
      choice(
        $.float,
        $.integer,
        $.boolean,
        $.null,
        $.object_initializer,
        $._chainable,
      ),
    _chainable: ($) =>
      choice(
        $.variant_initializer,
        $.color,
        $.string,
        $.reference,
        $.method_call,
        $.member_access,
      ),

    method_call: ($) =>
      prec.left(
        1,
        seq(
          field("object", $._chainable),
          ".",
          field("method", $.identifier),
          $._call_list,
        ),
      ),
    member_access: ($) =>
      prec.left(
        1,
        seq(
          field("object", $._chainable),
          ".",
          field("property", $.identifier),
        ),
      ),

    // ------------ Tokens -----------------
    identifier: ($) => /[A-Za-z_][A-Za-z0-9_]*/,
    float: ($) => choice($._float_literal, "nan", "inf"),
    _float_literal: ($) =>
      token(
        seq(
          optional("-"),
          choice(/\d+\.\d+([eE][+-]?\d+)?/, /\d+[eE][+-]?\d+/),
        ),
      ),
    integer: ($) =>
      token(
        seq(
          optional("-"),
          choice(
            /0[xX][0-9a-fA-F][0-9a-fA-F_]*/,
            /0[bB][01][01_]*/,
            /\d[\d_]*/,
          ),
        ),
      ),
    color: ($) =>
      token(
        prec(
          2,
          /"#([0-9a-fA-F]{8}|[0-9a-fA-F]{6}|[0-9a-fA-F]{4}|[0-9a-fA-F]{3})"/,
        ),
      ),
    string: ($) => token(prec(1, /"([^"\\\n]|\\.)*"/)),
    boolean: ($) => choice("true", "false"),
    null: ($) => "null",
    comment: ($) => token(seq("#", /.*/)),
  },
});
