// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#ifndef CODEGEN_H
#define CODEGEN_H

#include "parser.h"
#include "symbol.h"
#include "isa/isa.h"
#include <stdint.h>

typedef struct {
    uint8_t *data;
    int len;
    uint32_t base_addr;
} code_buf_t;

// Assemble a parsed statement list using the given ISA.
// Returns a code_buf_t on success (caller frees data), or .data == NULL on error.
code_buf_t codegen_run(stmt_list_t *sl, const isa_desc_t *isa, sym_table_t *syms);

void code_buf_free(code_buf_t *buf);

#endif