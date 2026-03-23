# fish completion for asm-txa
# Install: copy to ~/.config/fish/completions/asm-txa.fish
#          or to /usr/share/fish/vendor_completions.d/asm-txa.fish

# Disable default file completion so we can control it ourselves
complete -c asm-txa -f

# Flags that exit immediately (no file argument needed after them)
complete -c asm-txa -s h -l help    -d 'Show help and exit'
complete -c asm-txa      -l version -d 'Show version and exit'
complete -c asm-txa      -l about   -d 'Show author and license information and exit'

# -o: output file (re-enable file completion for the argument)
complete -c asm-txa -s o -d 'Output file' -r -F

# -f: output format
complete -c asm-txa -s f -d 'Output format' -r -a '
    bin\t"Raw binary"
    hex\t"Intel HEX records"
    srec\t"Motorola S-record"
'

# --isa: target ISA
complete -c asm-txa -l isa -d 'Target ISA' -r -a '
    txa16-1\t"16-bit TXA architecture, revision 1"
'

# Positional: .asm source files
complete -c asm-txa -d 'Assembly source file' -a '(
    __fish_complete_suffix .asm
)'
