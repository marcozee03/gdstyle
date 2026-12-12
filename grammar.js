/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

// Call arguments: comma is optional and only allowed *between* items
const arg_list = (rule) =>
  optional(seq(rule, repeat(seq(optional(","), rule))));
const list = (rule) => repeat(seq(rule, optional(",")));
const strict_list = (rule) => optional(seq(rule, repeat(seq(",", rule))));

const gen_assignment = (value) =>
  seq(
    field("name", value.name),
    optional(seq(":", field("type", value.type))),
    "=",
    field("value", value.rule),
    optional(";"),
  );

export default grammar({
  name: "gdstyle",

  extras: ($) => [/\s/, $.comment],
  word: ($) => $.identifier,

  // Order must match `enum TokenType` in scanner.c
  externals: ($) => [$._indent, $._dedent, $._error_sentinel],

  rules: {
    source_file: ($) =>
      repeat(choice($.const_declaration, $.theme_declaration)),
    // const value : Color = "#ff6688AA"
    const_declaration: ($) => seq("const", $.assignment),

    assignment: ($) =>
      gen_assignment({
        name: $.identifier,
        type: $.identifier,
        rule: $._value,
      }),
    _pass: ($) => "pass",

    theme_declaration: ($) =>
      seq(
        strict_list(field("target", $.theme_target)),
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
        choice(seq(repeat1($.assignment), optional($._pass)), $._pass),
        $._dedent,
      ),

    object_initializer: ($) =>
      seq(field("type", $.identifier), "{", arg_list($.named_argument), "}"),

    variant_initializer: ($) =>
      seq(field("type", $.identifier), "(", strict_list($._value), ")"),

    named_argument: ($) =>
      seq(field("name", $.identifier), "=", field("value", $._value)),

    reference: ($) => $.identifier,

    _value: ($) =>
      choice(
        $.color,
        $.float,
        $.integer,
        $.string,
        $.boolean,
        $.null,
        $.object_initializer,
        $._chainable,
      ),
    _chainable: ($) =>
      choice(
        $.variant_initializer,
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
          "(",
          arg_list($._value),
          ")",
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

    // Tokens
    identifier: ($) => /[A-Za-z_][A-Za-z0-9_]*/,
    float: ($) =>
      token(
        seq(
          optional("-"),
          choice(/\d+\.\d+([eE][+-]?\d+)?/, /\d+[eE][+-]?\d+/, "nan", "inf"),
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
