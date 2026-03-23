# bash completion for asm-txa
# Install: copy to /usr/share/bash-completion/completions/asm-txa
#          or source this file from ~/.bashrc

_asm_txa() {
    local cur prev words cword split
    _init_completion -s || return

    local -r formats='bin hex srec'
    local -r isas='txa16-1'
    local -r all_opts='-o -f --isa -h --help --version --about'

    case "$prev" in
        -o)
            _filedir
            return
            ;;
        -f)
            COMPREPLY=($(compgen -W "$formats" -- "$cur"))
            return
            ;;
        --isa)
            COMPREPLY=($(compgen -W "$isas" -- "$cur"))
            return
            ;;
        -h|--help|--version|--about)
            return
            ;;
    esac

    $split && return

    if [[ "$cur" == -* ]]; then
        COMPREPLY=($(compgen -W "$all_opts" -- "$cur"))
        return
    fi

    # Positional argument: .asm source file
    _filedir asm
}

complete -F _asm_txa asm-txa
