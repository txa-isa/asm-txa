// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#ifndef OUTPUT_H
#define OUTPUT_H

#include "codegen.h"
#include <stdio.h>

typedef enum {
    OUT_BIN,   // raw binary
    OUT_HEX,   // Intel HEX
    OUT_SREC,  // Motorola S-record
} output_format_t;

// Write the assembled code to a file.
// Returns 0 on success, -1 on I/O error.
int output_write(const code_buf_t *buf, const char *path, output_format_t fmt);

// Parse format name string. Returns -1 if unknown.
output_format_t output_parse_format(const char *name);

#endif