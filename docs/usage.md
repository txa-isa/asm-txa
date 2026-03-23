# Usage

## Synopsis

```
asm-txa [options] <input.asm>
```

## Options

| Option | Description |
|--------|-------------|
| `-o <file>` | Output file path (default: `out.bin`) |
| `-f <format>` | Output format: `bin`, `hex`, `srec` (default: `bin`) |
| `--isa <name>` | Target ISA (default: `txa16-1`) |
| `-h`, `--help` | Show usage and list all available ISAs |
| `--version` | Show version |
| `--about` | Show author and license information |

The full list of ISAs compiled into the current build is printed by `--help` under **Available ISAs**.

## Examples

Assemble to raw binary:
```
asm-txa program.asm -o program.bin
```

Assemble to Intel HEX:
```
asm-txa program.asm -f hex -o program.hex
```

Assemble to Motorola SREC:
```
asm-txa program.asm -f srec -o program.srec
```

Explicitly select the ISA:
```
asm-txa --isa txa16-1 program.asm -o program.bin
```

## Output formats

**bin** — raw binary bytes starting from the lowest address emitted by the program.
The file offset of a byte equals its address minus the base address (the first `.org` value or `0x0000`).
Binary files contain raw bytes — use `xxd` or `hexdump -C` to inspect them, not a text editor.

**hex** — Intel HEX records. Supports the extended linear address record (type `0x04`) for addresses above 64 KB, though TXA16-1 has a 16-bit address space.

**srec** — Motorola S-record (S0/S1/S9). Suitable for most embedded programmers.

## Assembly syntax

```
[label:]  MNEMONIC  [operands]   [; comment]
```

- Labels end with `:` and define the address of the next instruction or data.
- Labels starting with `.` (e.g. `.loop:`) are local labels. They are visible from anywhere in the file; there is no automatic scoping in the current implementation.
- Comments begin with `;` and run to end of line.
- Mnemonics and register names are case-insensitive.

### Operand forms

| Syntax | Meaning |
|--------|---------|
| `R0`–`R7` | General-purpose register |
| `#42`, `#0xFF`, `#0b1010`, `#0o77` | Immediate (decimal, hex, binary, octal) |
| `#'A'` | Character immediate (ASCII value) |
| `#-5` | Negative immediate |
| `#NAME` | Named constant defined with `.equ` |
| `[R1]` | Register-indirect memory |
| `[R1, #n]` | Register + word-offset memory |
| `label` | Symbolic address (resolved at assembly time) |

### Directives

| Directive | Description |
|-----------|-------------|
| `.org addr` | Set current address counter |
| `.dw v1, v2, ...` | Emit 16-bit little-endian words (labels allowed) |
| `.db v1, v2, ...` | Emit bytes |
| `.ds count` | Reserve `count` zero-filled bytes |
| `.equ name, value` | Define a named constant (not an address) |
| `.ascii "string"` | Emit string bytes (no terminator) |
| `.asciiz "string"` | Emit null-terminated string |

### Numeric literals

| Format | Example | Value |
|--------|---------|-------|
| Decimal | `42` | 42 |
| Hexadecimal | `0xFF` | 255 |
| Binary | `0b1010` | 10 |
| Octal | `0o77` | 63 |
| Character | `'A'` | 65 |
| Negative | `-5` | -5 |

Underscores in numeric literals are ignored: `0xFF_00` = `0xFF00`.

## Error messages

Errors include the source file name and line number:
```
program.asm:12: error: 'ADDI' immediate 100 out of range [0,63]
program.asm:17: error: undefined label 'typo_label'
```

Input errors are reported before assembly starts:
```
src/: is a directory
program.asm: empty file
```

The assembler continues after recoverable errors to report as many issues as possible in one pass.
