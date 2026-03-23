// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "codegen.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define MAX_CODE_SIZE 65536

static void expand_stmts(stmt_list_t *sl, const isa_desc_t *isa) {
    // Expand pseudo-instructions in place.
    // We iterate over a copy and rebuild the list.
    int orig_count = sl->count;
    stmt_t *orig = malloc(orig_count * sizeof(stmt_t));
    memcpy(orig, sl->stmts, orig_count * sizeof(stmt_t));

    sl->count = 0;

    for (int i = 0; i < orig_count; i++) {
        stmt_t *s = &orig[i];
        if (s->kind != STMT_INSTR) {
            // Labels and directives pass through unchanged.
            if (sl->count >= sl->cap) {
                sl->cap *= 2;
                sl->stmts = realloc(sl->stmts, sl->cap * sizeof(stmt_t));
            }
            sl->stmts[sl->count++] = *s;
            continue;
        }

        stmt_t expanded[4];
        int n = isa->expand_pseudo(s->mnemonic, s->operands, s->num_operands,
                                   expanded, s->line);
        if (n > 0) {
            for (int j = 0; j < n; j++) {
                if (sl->count >= sl->cap) {
                    sl->cap *= 2;
                    sl->stmts = realloc(sl->stmts, sl->cap * sizeof(stmt_t));
                }
                sl->stmts[sl->count++] = expanded[j];
            }
        } else {
            // Not a pseudo — keep as-is.
            if (sl->count >= sl->cap) {
                sl->cap *= 2;
                sl->stmts = realloc(sl->stmts, sl->cap * sizeof(stmt_t));
            }
            sl->stmts[sl->count++] = *s;
        }
    }
    free(orig);
}

code_buf_t codegen_run(stmt_list_t *sl, const isa_desc_t *isa, sym_table_t *syms) {
    code_buf_t result = {0};

    // Expand pseudo-instructions first.
    expand_stmts(sl, isa);

    // First pass: assign addresses and collect labels.
    uint32_t pc = 0;
    for (int i = 0; i < sl->count; i++) {
        stmt_t *s = &sl->stmts[i];
        s->address = pc;

        switch (s->kind) {
        case STMT_LABEL:
            if (sym_define(syms, s->label, (int32_t)pc) < 0) {
                int32_t prev;
                sym_lookup(syms, s->label, &prev);
                error_report(s->line, "label '%s' redefined (previous at 0x%04X)",
                             s->label, (unsigned)prev);
            }
            break;

        case STMT_INSTR:
            pc += (uint32_t)isa->instr_size(s->mnemonic);
            break;

        case STMT_DIRECTIVE:
            switch (s->directive.kind) {
            case DIR_ORG:
                pc = (uint32_t)s->directive.values[0].num;
                break;
            case DIR_DW:
                pc += (uint32_t)(s->directive.num_values * 2);
                break;
            case DIR_DB:
                pc += (uint32_t)s->directive.num_values;
                break;
            case DIR_DS:
                pc += (uint32_t)s->directive.values[0].num;
                break;
            case DIR_EQU:
                // Processed below once all labels are known.
                break;
            case DIR_ASCII:
                pc += (uint32_t)strlen(s->directive.string);
                break;
            case DIR_ASCIIZ:
                pc += (uint32_t)(strlen(s->directive.string) + 1);
                break;
            }
            break;
        }
    }

    // Process .equ directives (values may reference forward labels — not
    // supported in a single pass, but simple constants work fine here).
    for (int i = 0; i < sl->count; i++) {
        stmt_t *s = &sl->stmts[i];
        if (s->kind == STMT_DIRECTIVE && s->directive.kind == DIR_EQU) {
            dir_val_t *v = &s->directive.values[0];
            int32_t val;
            if (v->is_label) {
                if (!sym_lookup(syms, v->label, &val)) {
                    error_report(s->line, "undefined symbol '%s' in .equ", v->label);
                    continue;
                }
            } else {
                val = v->num;
            }
            sym_set(syms, s->directive.equ_name, val);
        }
    }

    if (error_count() > 0) return result;

    // Determine the output address range.
    uint32_t addr_min = 0xFFFFFFFF, addr_max = 0;
    for (int i = 0; i < sl->count; i++) {
        stmt_t *s = &sl->stmts[i];
        if (s->kind == STMT_LABEL || s->kind == STMT_DIRECTIVE) continue;
        if (s->address < addr_min) addr_min = s->address;
        if (s->address > addr_max) addr_max = s->address;
    }
    // Also count directives that emit bytes.
    for (int i = 0; i < sl->count; i++) {
        stmt_t *s = &sl->stmts[i];
        if (s->kind != STMT_DIRECTIVE) continue;
        if (s->directive.kind == DIR_ORG || s->directive.kind == DIR_EQU) continue;
        if (s->address < addr_min) addr_min = s->address;
        if (s->address > addr_max) addr_max = s->address;
    }

    if (addr_min == 0xFFFFFFFF) {
        // Empty program.
        result.data = malloc(1);
        result.len = 0;
        result.base_addr = 0;
        return result;
    }

    // Figure out max output byte.
    uint32_t end_addr = addr_max;
    for (int i = 0; i < sl->count; i++) {
        stmt_t *s = &sl->stmts[i];
        if (s->kind == STMT_INSTR && s->address == addr_max)
            end_addr = addr_max + (uint32_t)isa->instr_size(s->mnemonic);
        if (s->kind == STMT_DIRECTIVE && s->address == addr_max) {
            switch (s->directive.kind) {
            case DIR_DW: end_addr = addr_max + (uint32_t)(s->directive.num_values*2); break;
            case DIR_DB: end_addr = addr_max + (uint32_t)s->directive.num_values; break;
            case DIR_DS: end_addr = addr_max + (uint32_t)s->directive.values[0].num; break;
            case DIR_ASCII: end_addr = addr_max + (uint32_t)strlen(s->directive.string); break;
            case DIR_ASCIIZ: end_addr = addr_max + (uint32_t)(strlen(s->directive.string)+1); break;
            default: break;
            }
        }
    }

    uint32_t buf_size = end_addr - addr_min;
    if (buf_size > MAX_CODE_SIZE) {
        error_report(0, "output size %u exceeds %d bytes", buf_size, MAX_CODE_SIZE);
        return result;
    }

    uint8_t *buf = calloc(buf_size, 1);

    // Second pass: encode.
    for (int i = 0; i < sl->count; i++) {
        stmt_t *s = &sl->stmts[i];
        if (s->kind == STMT_LABEL) continue;

        uint32_t off = s->address - addr_min;

        if (s->kind == STMT_INSTR) {
            uint8_t tmp[8];
            int n = isa->encode(s->mnemonic, s->operands, s->num_operands,
                                s->address, syms, tmp, s->line);
            if (n < 0) continue;
            if (off + (uint32_t)n > buf_size) {
                error_report(s->line, "instruction overflows output buffer");
                continue;
            }
            memcpy(buf + off, tmp, n);
            continue;
        }

        // Directive output.
        directive_t *d = &s->directive;
        switch (d->kind) {
        case DIR_ORG:
        case DIR_EQU:
            break;

        case DIR_DW:
            for (int j = 0; j < d->num_values; j++) {
                int32_t v;
                if (d->values[j].is_label) {
                    if (!sym_lookup(syms, d->values[j].label, &v)) {
                        error_report(s->line, "undefined symbol '%s'", d->values[j].label);
                        v = 0;
                    }
                } else {
                    v = d->values[j].num;
                }
                uint32_t o = off + (uint32_t)(j * 2);
                buf[o]     = (uint8_t)(v & 0xFF);
                buf[o + 1] = (uint8_t)((v >> 8) & 0xFF);
            }
            break;

        case DIR_DB:
            for (int j = 0; j < d->num_values; j++) {
                int32_t v;
                if (d->values[j].is_label) {
                    if (!sym_lookup(syms, d->values[j].label, &v)) {
                        error_report(s->line, "undefined symbol '%s'", d->values[j].label);
                        v = 0;
                    }
                } else {
                    v = d->values[j].num;
                }
                buf[off + j] = (uint8_t)(v & 0xFF);
            }
            break;

        case DIR_DS:
            // Already zeroed by calloc.
            break;

        case DIR_ASCII: {
            const char *str = d->string;
            for (int j = 0; str[j]; j++)
                buf[off + j] = (uint8_t)str[j];
            break;
        }

        case DIR_ASCIIZ: {
            const char *str = d->string;
            int j;
            for (j = 0; str[j]; j++)
                buf[off + j] = (uint8_t)str[j];
            buf[off + j] = 0;
            break;
        }
        }
    }

    if (error_count() > 0) {
        free(buf);
        return result;
    }

    result.data = buf;
    result.len = (int)buf_size;
    result.base_addr = addr_min;
    return result;
}

void code_buf_free(code_buf_t *buf) {
    free(buf->data);
    buf->data = NULL;
    buf->len = 0;
}