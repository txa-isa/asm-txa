// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "testlib.h"
#include "../src/error.h"
#include "../src/parser.h"
#include "../src/symbol.h"
#include "../src/codegen.h"
#include "../src/isa/isa.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

int g_pass = 0;
int g_fail = 0;

asm_result_t asm_run(const char *src) {
    asm_result_t r = {0};

    error_reset();

    const isa_desc_t *isa = isa_find("txa16-1");
    if (!isa) {
        fprintf(stderr, "ISA txa16-1 not found\n");
        r.errors = 1;
        return r;
    }

    stmt_list_t *sl = parse_file(src, (int)strlen(src), isa);
    if (error_count() > 0) {
        r.errors = error_count();
        stmt_list_free(sl);
        return r;
    }

    sym_table_t *syms = sym_table_new();
    code_buf_t code = codegen_run(sl, isa, syms);
    stmt_list_free(sl);
    sym_table_free(syms);

    r.errors = error_count();
    if (code.data) {
        r.data = code.data;
        r.len  = code.len;
    }
    return r;
}

void asm_result_free(asm_result_t *r) {
    free(r->data);
    r->data = NULL;
    r->len = 0;
}

void print_test_summary(const char *suite_name) {
    int total = g_pass + g_fail;
    printf("%s: %d/%d passed", suite_name, g_pass, total);
    if (g_fail > 0)
        printf(" (%d FAILED)", g_fail);
    printf("\n");
}