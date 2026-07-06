" Project-specific Neovim settings for CLOS kernel
" Force 4-space indentation for all C/assembly files

" C files
autocmd FileType c,cpp setlocal expandtab shiftwidth=4 softtabstop=4 tabstop=4
autocmd FileType c,cpp setlocal cindent

" Assembly files
autocmd FileType asm,nasm setlocal expandtab shiftwidth=4 softtabstop=4 tabstop=4

" Disable auto-formatting on save
let g:autoformat = 0
autocmd BufWritePre *.c,*.h,*.s,*.asm let b:autoformat = 0
