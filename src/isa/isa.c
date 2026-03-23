// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "isa.h"
#include "txa16_1.h"
#include <string.h>
#include <stdlib.h>

#define MAX_ISAS 16

static const isa_desc_t *registry[MAX_ISAS];
static int registry_count = 0;
static int initialised = 0;

static void ensure_init(void) {
    if (initialised) return;
    initialised = 1;
    isa_register(txa16_1_get_desc());
}

void isa_register(const isa_desc_t *desc) {
    if (registry_count < MAX_ISAS)
        registry[registry_count++] = desc;
}

const isa_desc_t *isa_get(int index) {
    ensure_init();
    if (index < 0 || index >= registry_count) return NULL;
    return registry[index];
}

const isa_desc_t *isa_find(const char *name) {
    ensure_init();
    for (int i = 0; i < registry_count; i++) {
        if (strcmp(registry[i]->name, name) == 0)
            return registry[i];
    }
    return NULL;
}