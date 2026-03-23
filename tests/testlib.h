// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#ifndef TESTLIB_H
#define TESTLIB_H

#include <stdint.h>
#include <stdio.h>

// Assembles a source snippet (origin 0x0000) and returns the binary output.
// Caller must free result.data.
typedef struct {
    uint8_t *data;
    int len;
    int errors;
} asm_result_t;

asm_result_t asm_run(const char *src);
void asm_result_free(asm_result_t *r);

// Test state
extern int g_pass;
extern int g_fail;

#define CHECK(cond, msg) do { \
    if (cond) { \
        g_pass++; \
    } else { \
        fprintf(stderr, "  FAIL [%s:%d] %s\n", __FILE__, __LINE__, (msg)); \
        g_fail++; \
    } \
} while(0)

#define CHECK_BYTE(result, offset, expected) do { \
    if ((result).len > (offset) && (uint8_t)(result).data[(offset)] == (uint8_t)(expected)) { \
        g_pass++; \
    } else { \
        uint8_t got = ((result).len > (offset)) ? (result).data[(offset)] : 0xFF; \
        fprintf(stderr, "  FAIL [%s:%d] byte[%d]: expected 0x%02X got 0x%02X\n", \
                __FILE__, __LINE__, (offset), (uint8_t)(expected), got); \
        g_fail++; \
    } \
} while(0)

#define CHECK_WORD_LE(result, offset, expected) do { \
    uint16_t exp = (uint16_t)(expected); \
    CHECK_BYTE(result, (offset),     (exp) & 0xFF); \
    CHECK_BYTE(result, (offset) + 1, ((exp) >> 8) & 0xFF); \
} while(0)

#define CHECK_LEN(result, expected_len) \
    CHECK((result).len == (expected_len), "output length mismatch")

#define CHECK_NO_ERRORS(result) \
    CHECK((result).errors == 0, "unexpected assembler errors")

#define CHECK_HAS_ERRORS(result) \
    CHECK((result).errors > 0, "expected assembler errors but got none")

void print_test_summary(const char *suite_name);

#endif