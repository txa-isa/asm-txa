# Adding a New ISA

The assembler is designed so that adding support for a new ISA (e.g. a 32-bit revision, a second-revision TXA16, or an entirely different architecture) requires no changes to the core pipeline.

## Steps

### 1. Create the ISA source file

Create `src/isa/<your_isa>.c` and `src/isa/<your_isa>.h`. The header only needs to expose one function:

```c
#include "isa.h"
const isa_desc_t *your_isa_get_desc(void);
```

The implementation file fills an `isa_desc_t` struct and returns a pointer to it:

```c
static const isa_desc_t your_isa_desc = {
    .name        = "your-isa-name",   // used with --isa
    .word_bits   = 32,
    .instr_bits  = 32,
    .revision    = 1,
    .parse_reg   = your_parse_reg,
    .instr_size  = your_instr_size,
    .expand_pseudo = your_expand_pseudo,
    .encode      = your_encode,
};

const isa_desc_t *your_isa_get_desc(void) {
    return &your_isa_desc;
}
```

### 2. Implement the four interface functions

#### `parse_reg(name)`

```c
int parse_reg(const char *name);
```

Returns the register number (>= 0) if `name` is a valid register, or `-1` if not.
The parser calls this during operand parsing to distinguish registers from labels.

#### `instr_size(mnemonic)`

```c
int instr_size(const char *mnemonic);
```

Returns the byte size of one assembled instance of this instruction.
For a fixed-width ISA this is a constant (e.g. `return 4;`).
This is called during the first pass to advance the program counter.
Pseudo-instructions should return the size of their expansion.

#### `expand_pseudo(mnemonic, ops, nops, out, line)`

```c
int expand_pseudo(const char *mnemonic, const operand_t *ops, int nops,
                  stmt_t *out, int line);
```

If `mnemonic` is a pseudo-instruction, expand it into one or more real instruction
`stmt_t` nodes written into `out` (capacity: 4 entries) and return the count.

Return `0` if the mnemonic is not a pseudo-instruction (the encoder will handle it).
Return `-1` on error (call `error_report` first).

Use `make_instr` helpers to build `stmt_t` nodes, or fill them manually:
```c
out[0].kind = STMT_INSTR;
out[0].line  = line;
snprintf(out[0].mnemonic, sizeof(out[0].mnemonic), "REAL_MNEMONIC");
out[0].operands[0]  = ops[0];    // copy/modify operands as needed
out[0].num_operands = 1;
return 1;
```

#### `encode(mnemonic, ops, nops, pc, syms, out_buf, line)`

```c
int encode(const char *mnemonic, const operand_t *ops, int nops,
           uint32_t pc, const sym_table_t *syms,
           uint8_t *out_buf, int line);
```

Encode a single real instruction into `out_buf` (pre-allocated, at least `instr_bits/8` bytes).
Returns the number of bytes written (normally `instr_bits/8`), or `-1` on error.

To resolve a label operand or `.equ` constant:
```c
int32_t value;
if (ops[i].kind == OP_IDENT) {
    if (!sym_lookup(syms, ops[i].ident, &value)) {
        error_report(line, "undefined symbol '%s'", ops[i].ident);
        return -1;
    }
}
```

Write the result in the byte order of your ISA (little-endian example):
```c
out_buf[0] = (uint8_t)(word & 0xFF);
out_buf[1] = (uint8_t)((word >> 8) & 0xFF);
out_buf[2] = (uint8_t)((word >> 16) & 0xFF);
out_buf[3] = (uint8_t)((word >> 24) & 0xFF);
return 4;
```

### 3. Register the ISA

In `src/isa/isa.c`, add an `#include` for your header and call `isa_register` in `ensure_init`:

```c
#include "your_isa.h"

static void ensure_init(void) {
    if (initialised) return;
    initialised = 1;
    isa_register(txa16_1_get_desc());
    isa_register(your_isa_get_desc());   // add this line
}
```

### 4. Add to meson.build

```meson
lib_sources = [
  ...
  'src/isa/your_isa.c',
]
```

### 5. Use it

```
asm-txa --isa your-isa-name program.asm -o program.bin
```

Your ISA will also appear automatically in `asm-txa --help` under **Available ISAs** — no further changes needed.

## Operand types

The `operand_t` struct (defined in `src/parser.h`) has the following kinds:

| Kind | Field | Description |
|------|-------|-------------|
| `OP_REG` | `.reg` | Register number from `parse_reg` |
| `OP_IMM` | `.imm` | Integer immediate |
| `OP_MEM` | `.mem.base_reg`, `.mem.offset`, `.mem.has_offset` | Memory reference `[Rn]` or `[Rn, #off]` |
| `OP_IDENT` | `.ident` | Unresolved name (label, condition code, `.equ` constant via `#NAME`) |

Resolve `OP_IDENT` at encode time using `sym_lookup`. The symbol table contains all label addresses and `.equ` values after the first pass.
