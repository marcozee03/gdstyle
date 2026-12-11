/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

// Call arguments: comma is optional and only allowed *between* items
const list = (rule) => optional(seq(rule, repeat(seq(optional(","), rule))));

const gen_assignment = (value) =>
  seq(
    field("name", value.name),
    optional(seq(":", field("type", value.type))),
    "=",
    field("value", value.rule),
  );
const body = ($, value) => list(value);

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

    theme_declaration: ($) =>
      seq(
        field("target", $.theme_target),
        repeat(seq(",", field("target", $.theme_target))),
        ":",
        $._indent,
        repeat1($._section),
        $._dedent,
      ),

    theme_target: ($) =>
      seq(
        field("name", $.identifier),
        optional(seq("extends", field("base", $.identifier))),
      ),

    _section: ($) =>
      choice(
        $.colors_section,
        $.constants_section,
        $.fonts_section,
        $.font_sizes_section,
        $.sounds_section,
        $.icons_section,
        $.styles_section,
      ),

    // An empty section has no body; otherwise entries are indented under the header
    colors_section: ($) => seq("Colors", ":", optional($._body)),
    constants_section: ($) => seq("Constants", ":", optional($._body)),
    fonts_section: ($) => seq("Fonts", ":", optional($._body)),
    font_sizes_section: ($) => seq("FontSizes", ":", optional($._body)),
    sounds_section: ($) => seq("Sounds", ":", optional($._body)),
    icons_section: ($) => seq("Icons", ":", optional($._body)),
    styles_section: ($) => seq("Styles", ":", optional($._body)),

    _body: ($) => seq($._indent, body($, $.assignment), $._dedent),
    // _colors_body: ($) => seq($._indent, body($, $.assignment), $._dedent),
    // _constants_body: ($) => seq($._indent, body($, $.assignment), $._dedent),
    // _fonts_body: ($) => seq($._indent, body($, $.assignment), $._dedent),
    // _font_sizes_body: ($) => seq($._indent, body($, $.assignment), $._dedent),
    // _sounds_body: ($) => seq($._indent, body($, $.assignment), $._dedent),
    // _icons_body: ($) => seq($._indent, body($, $.assignment), $._dedent),
    // _styles_body: ($) => seq($._indent, body($, $.assignment), $._dedent),

    object_initializer: ($) =>
      seq(field("type", $.identifier), "{", list($.named_argument), "}"),

    variant_initializer: ($) =>
      seq(field("type", $.identifier), "(", list($._value), ")"),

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
          list($._value),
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
    float: ($) => /-?\d+\.\d+/,
    integer: ($) =>
      token(
        seq(
          optional("-"),
          choice(/0x[0-9a-fA-F][0-9a-fA-F_]*/, /0b[01][01_]*/, /\d[\d_]*/),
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
    comment: ($) => token(seq("#", /.*/)),
  },
});
