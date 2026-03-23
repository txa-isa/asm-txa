// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#ifndef ISA_H
#define ISA_H

#include <stdint.h>
#include "../parser.h"
#include "../symbol.h"

// ISA descriptor: all architecture-specific behaviour is accessed through
// this interface. To add a new ISA, implement these functions and register
// the descriptor.

struct isa_desc_s {
    const char *name;       // e.g. "txa16-1"
    int word_bits;          // data word width, e.g. 16
    int instr_bits;         // instruction word width, e.g. 16
    int revision;           // ISA revision number, e.g. 1

    // Parse a register name (case-insensitive). Returns register number >= 0
    // on success, -1 if not a register in this ISA.
    int (*parse_reg)(const char *name);

    // Returns the byte size of one instruction instance for the given mnemonic
    // and operand list. Used by the first pass to advance the PC.
    // Returns 0 if the mnemonic is completely unknown.
    int (*instr_size)(const char *mnemonic);

    // Expand a pseudo-instruction into one or more real instruction statements.
    // out must have room for at least 4 stmt_t entries.
    // Returns the number of statements written (>= 0), or -1 on error.
    // Returns 0 if the mnemonic is not a pseudo-instruction.
    int (*expand_pseudo)(const char *mnemonic, const operand_t *ops, int nops,
                         stmt_t *out, int line);

    // Encode a real instruction at address pc into out_buf (at least
    // instr_bits/8 bytes). Resolves label operands via syms.
    // Returns bytes written on success, -1 on error (calls error_report).
    int (*encode)(const char *mnemonic, const operand_t *ops, int nops,
                  uint32_t pc, const sym_table_t *syms,
                  uint8_t *out_buf, int line);
};

// Registry of compiled-in ISA descriptors.
const isa_desc_t *isa_find(const char *name);

// Register a new ISA descriptor. Called from ISA implementation init.
void isa_register(const isa_desc_t *desc);

// Iterate over all registered ISAs. Returns NULL when index is out of range.
const isa_desc_t *isa_get(int index);

#endif