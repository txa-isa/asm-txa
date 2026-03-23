// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#ifndef SYMBOL_H
#define SYMBOL_H

#include <stdint.h>

typedef struct sym_table_s sym_table_t;

sym_table_t *sym_table_new(void);
void sym_table_free(sym_table_t *t);

// Returns 0 on success, -1 if already defined.
int sym_define(sym_table_t *t, const char *name, int32_t value);

// Returns 1 if found (writes to *value), 0 if not found.
int sym_lookup(const sym_table_t *t, const char *name, int32_t *value);

// Re-define or create (used for .equ override).
void sym_set(sym_table_t *t, const char *name, int32_t value);

#endif