; Fold a theme, a section, or a multi-line object initializer down to its header line.
; Consumed by Neovim core via vim.treesitter.foldexpr().
[
  (theme_declaration)
  (section)
  (object_initializer)
] @fold
