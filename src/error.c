// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

static const char *g_filename = "<unknown>";
static int g_errors = 0;

void error_set_file(const char *filename) {
    g_filename = filename;
}

void error_report(int line, const char *fmt, ...) {
    va_list ap;
    fprintf(stderr, "%s:%d: error: ", g_filename, line);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "\n");
    g_errors++;
}

void error_fatal(int line, const char *fmt, ...) {
    va_list ap;
    fprintf(stderr, "%s:%d: fatal: ", g_filename, line);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "\n");
    exit(1);
}

int error_count(void) {
    return g_errors;
}

void error_reset(void) {
    g_errors = 0;
}