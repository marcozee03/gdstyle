# IDE configuration

## Neovim

### Syntax highlighting with tree-sitter

To add syntax highlighting you can add this snippet to your neovim config.

```
      vim.filetype.add { extension = { gdstyle = 'gdstyle', egdstyle = 'gdstyle' } }

      vim.api.nvim_create_autocmd('User', {
        pattern = 'TSUpdate',
        callback = function()
          require('nvim-treesitter.parsers').gdstyle = {
            install_info = {
              url = 'https://github.com/marcozee03/gdstyle',
              queries = 'queries', -- see point 3
            },
          }
        end,
      })
```

### LSP configuration

To take advantage of the Language server add this snippit to your neovim config.

```
vim.lsp.config('gdstyle', {
  cmd = vim.lsp.rpc.connect('127.0.0.1', 6008),
  filetypes = { 'gdstyle' },
  root_markers = { 'project.godot', '.git' },
})

vim.lsp.enable 'gdstyle'
```

> Replace 6008 with the port you configured in editor settings
