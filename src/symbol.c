// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "symbol.h"
#include <stdlib.h>
#include <string.h>

#define SYM_INIT_CAP 64

typedef struct {
    char name[128];
    int32_t value;
} sym_entry_t;

struct sym_table_s {
    sym_entry_t *entries;
    int count;
    int cap;
};

sym_table_t *sym_table_new(void) {
    sym_table_t *t = malloc(sizeof(*t));
    t->entries = malloc(SYM_INIT_CAP * sizeof(sym_entry_t));
    t->count = 0;
    t->cap = SYM_INIT_CAP;
    return t;
}

void sym_table_free(sym_table_t *t) {
    free(t->entries);
    free(t);
}

static sym_entry_t *find_entry(sym_table_t *t, const char *name) {
    for (int i = 0; i < t->count; i++) {
        if (strcmp(t->entries[i].name, name) == 0)
            return &t->entries[i];
    }
    return NULL;
}

static sym_entry_t *new_entry(sym_table_t *t, const char *name) {
    if (t->count >= t->cap) {
        t->cap *= 2;
        t->entries = realloc(t->entries, t->cap * sizeof(sym_entry_t));
    }
    sym_entry_t *e = &t->entries[t->count++];
    strncpy(e->name, name, sizeof(e->name) - 1);
    e->name[sizeof(e->name) - 1] = '\0';
    return e;
}

int sym_define(sym_table_t *t, const char *name, int32_t value) {
    if (find_entry(t, name)) return -1;
    new_entry(t, name)->value = value;
    return 0;
}

int sym_lookup(const sym_table_t *t, const char *name, int32_t *value) {
    sym_entry_t *e = find_entry((sym_table_t *)t, name);
    if (!e) return 0;
    *value = e->value;
    return 1;
}

void sym_set(sym_table_t *t, const char *name, int32_t value) {
    sym_entry_t *e = find_entry(t, name);
    if (e) {
        e->value = value;
    } else {
        new_entry(t, name)->value = value;
    }
}