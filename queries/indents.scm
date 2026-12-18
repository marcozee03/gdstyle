; Indent rules for nvim-treesitter's indent module.
; Neovim core does not read this file; see ftplugin/gdstyle.lua for the fallback.

; Everything inside a theme or a section is one level deeper than its header line.
; Nested themes -> section -> entries therefore stack to two levels.
[
  (theme_declaration)
  (section)
  (object_initializer)
] @indent.begin

; The closing brace of an initializer lines up with the line that opened it.
"}" @indent.branch @indent.end
