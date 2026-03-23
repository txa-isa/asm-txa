# asm-txa

Assembler for the TXA ISA family.

Built to be ISA-agnostic: the core pipeline (lexer, parser, two-pass code generation, output) is shared across all supported targets. ISA-specific behaviour (register names, instruction encoding, pseudo-instruction expansion) is provided through a descriptor interface, making it straightforward to add support for new revisions or word widths without touching the core.

**Currently supported:** TXA16-1 (16-bit, revision 1).

## Building

Requires a C11 compiler and [Meson](https://mesonbuild.com/) (≥ 0.55).

```sh
meson setup build
ninja -C build
```

The binary is at `build/asm-txa`. To install system-wide:

```sh
ninja -C build install
```

Shell completions for bash, zsh, and fish are installed automatically.

## Running the tests

```sh
meson test -C build
```

## Usage

```
asm-txa [options] <input.asm>

Options:
  -o <file>        Output file (default: out.bin)
  -f <format>      Output format: bin, hex, srec (default: bin)
  --isa <name>     Target ISA (default: txa16-1)
  -h, --help       Show this help and list available ISAs
  --version        Show version
  --about          Show author and license information
```

Run `asm-txa --help` to see the full list of ISAs compiled into the current build.

### Quick example

```sh
asm-txa examples/blinker.asm -o blinker.bin
asm-txa examples/blinker.asm -f hex -o blinker.hex
```

## Assembly syntax

```asm
[label:]  MNEMONIC  [operands]   [; comment]
```

- Comments: `;` to end of line
- Mnemonics and register names: case-insensitive
- Labels: `name:` (global) or `.name:` (local, file-scoped)
- Immediates: `#42`, `#0xFF`, `#0b1010`, `#0o77`, `#'A'`, `#-1`
- Named constants: `.equ NAME, value` then `#NAME`

### Directives

| Directive | Description |
|-----------|-------------|
| `.org addr` | Set address counter |
| `.dw v, ...` | Emit 16-bit words (labels allowed) |
| `.db v, ...` | Emit bytes |
| `.ds count` | Reserve zero-filled bytes |
| `.equ name, val` | Define constant |
| `.ascii "s"` | Emit string bytes |
| `.asciiz "s"` | Emit null-terminated string |

## TXA16-1 instruction summary

### ALU (3-operand)

| Mnemonic | Operation |
|----------|-----------|
| `ADD Rd, Rs1, Rs2` | Rd = Rs1 + Rs2 |
| `SUB Rd, Rs1, Rs2` | Rd = Rs1 - Rs2 |
| `AND Rd, Rs1, Rs2` | Rd = Rs1 & Rs2 |
| `OR  Rd, Rs1, Rs2` | Rd = Rs1 \| Rs2 |
| `XOR Rd, Rs1, Rs2` | Rd = Rs1 ^ Rs2 |
| `MUL Rd, Rs1, Rs2` | Rd = (Rs1 × Rs2)[15:0] |
| `MULH Rd, Rs1, Rs2` | Rd = (Rs1 × Rs2)[31:16] |
| `CMP Rs1, Rs2` | flags(Rs1 − Rs2) |

### ALU (2-operand)

| Mnemonic | Operation |
|----------|-----------|
| `MOV Rd, Rs` | Rd = Rs |
| `NEG Rd, Rs` | Rd = −Rs |
| `NOT Rd, Rs` | Rd = ~Rs |
| `LOADB Rd, [Rs]` | Rd = zero_ext(MEM[Rs]) |
| `STOREB [Rs1], Rs2` | MEM[Rs1] = Rs2[7:0] |

### Immediate arithmetic

| Mnemonic | Operation | imm range |
|----------|-----------|-----------|
| `ADDI Rd, Rs, #imm` | Rd = Rs + imm | 0–63 |
| `SUBI Rd, Rs, #imm` | Rd = Rs − imm | 0–63 |
| `ANDI Rd, Rs, #imm` | Rd = Rs & imm | 0–63 |
| `ORI  Rd, Rs, #imm` | Rd = Rs \| imm | 0–63 |
| `XORI Rd, Rs, #imm` | Rd = Rs ^ imm | 0–63 |

### Load / store (word, signed word offset)

| Mnemonic | Operation | offset range |
|----------|-----------|-------------|
| `LDW Rd, [Rs, #off]` | Rd = MEM16[Rs + off×2] | −32 to +31 |
| `STW Rd, [Rs, #off]` | MEM16[Rs + off×2] = Rd | −32 to +31 |

### Shifts

| Mnemonic | Operation | amount |
|----------|-----------|--------|
| `SHL Rd, Rs, #n` | logical left shift | 0–15 |
| `SHR Rd, Rs, #n` | logical right shift | 0–15 |
| `SAR Rd, Rs, #n` | arithmetic right shift | 0–15 |
| `ROL Rd, Rs, #n` | rotate left | 0–15 |

### Move immediate

| Mnemonic | Operation |
|----------|-----------|
| `MOVL Rd, #imm8` | Rd[7:0] = imm8; Rd[15:8] = 0 |
| `MOVH Rd, #imm8` | Rd[15:8] = imm8 (low byte unchanged) |

### Branches (PC-relative, word offset)

| Mnemonic | Condition | Range |
|----------|-----------|-------|
| `BEQ label` | Z=1 | ±512 bytes |
| `BNE label` | Z=0 | ±512 bytes |
| `BGT label` | Z=0 and N=OV | ±512 bytes |
| `BLT label` | N≠OV | ±512 bytes |
| `BGE label` | N=OV | ±512 bytes |
| `BLE label` | Z=1 or N≠OV | ±512 bytes |
| `BCS label` | C=1 | ±512 bytes |
| `BCC label` | C=0 | ±512 bytes |

### Jump / call (PC-relative, word offset)

| Mnemonic | Operation | Range |
|----------|-----------|-------|
| `JMP label` | PC = target | ±2 KB |
| `CALL label` | push PC+2; PC = target | ±2 KB |
| `JMP.R Rd` | PC = Rd | anywhere |
| `CALL.R Rd` | push PC+2; PC = Rd | anywhere |

### Stack / SR

| Mnemonic | Operation |
|----------|-----------|
| `PUSH Rd` | SP−=2; MEM[SP] = Rd |
| `POP Rd` | Rd = MEM[SP]; SP+=2 |
| `RDSR Rd` | Rd = SR |
| `WRSR Rd` | SR = Rd |
| `RET` | PC = MEM[SP]; SP+=2 |
| `RETI` | restore SR then PC from stack |

### Control

| Mnemonic | Operation |
|----------|-----------|
| `NOP` | no operation |
| `HALT` | stop clock |
| `SEI` | SR[IE] = 1 (enable interrupts) |
| `CLI` | SR[IE] = 0 (disable interrupts) |
| `SSAT` | SR[SAT] = 1 (saturating mode on) |
| `CSAT` | SR[SAT] = 0 (saturating mode off) |
| `COND cc, n` | predicate next n (1–4) instructions on condition cc |

### Pseudo-instructions

| Pseudo | Expands to |
|--------|-----------|
| `INC Rd` | `ADDI Rd, Rd, #1` |
| `DEC Rd` | `SUBI Rd, Rd, #1` |
| `CLR Rd` | `MOVL Rd, #0` |
| `TST Rs` | `CMP Rs, Rs` |
| `LOAD Rd, [Rs]` | `LDW Rd, [Rs, #0]` |
| `STORE [Rs], Rd` | `STW Rd, [Rs, #0]` |
| `ROR Rd, Rs, #n` | `ROL Rd, Rs, #(16−n)` |
| `BRA label` | `JMP label` |
| `BHI label` | `BCS label` |
| `BLO label` | `BCC label` |
| `BZ label` | `BEQ label` |
| `BNZ label` | `BNE label` |

## Output formats

**bin** — raw binary bytes. View with `xxd out.bin` or `hexdump -C out.bin`, not a text editor.

**hex** — Intel HEX records. Supports extended linear address (type `0x04`) for addresses above 64 KB.

**srec** — Motorola S-record (S0/S1/S9). Suitable for most embedded programmers.

## Error messages

Errors include the source file name and line number:

```
program.asm:12: error: 'ADDI' immediate 100 out of range [0,63]
program.asm:17: error: undefined label 'typo_label'
src/: is a directory
empty.asm: empty file
```

The assembler continues after recoverable errors to report as many issues as possible in one pass.

## Adding a new ISA

See [docs/adding-isa.md](docs/adding-isa.md). New ISAs appear automatically in `asm-txa --help`.

## License

GNU General Public License v3.0 or later. See `LICENSE`.

## Author

AnmiTaliDev &lt;anmitalidev@nuros.org&gt;
