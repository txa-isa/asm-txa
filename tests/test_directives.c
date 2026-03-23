// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "testlib.h"
#include <string.h>
#include <stdio.h>

// .org sets the origin address
static void test_org(void) {
    // Without .org, base is 0x0000 (two NOPs = 4 bytes).
    asm_result_t r = asm_run("NOP\nNOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 4);
    asm_result_free(&r);

    // With .org 0x0100: output still 4 bytes, but base_addr would be 0x100.
    // We only check the byte content here.
    r = asm_run(".org 0x0100\nNOP\nNOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 4);
    // NOP = 0xE000
    CHECK_WORD_LE(r, 0, 0xE000);
    CHECK_WORD_LE(r, 2, 0xE000);
    asm_result_free(&r);
}

// .dw emits 16-bit little-endian words
static void test_dw(void) {
    asm_result_t r = asm_run(".dw 0x1234");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 2);
    CHECK_BYTE(r, 0, 0x34);
    CHECK_BYTE(r, 1, 0x12);
    asm_result_free(&r);

    // Multiple words
    r = asm_run(".dw 0x1234, 0x5678, 0xABCD");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 6);
    CHECK_BYTE(r, 0, 0x34); CHECK_BYTE(r, 1, 0x12);
    CHECK_BYTE(r, 2, 0x78); CHECK_BYTE(r, 3, 0x56);
    CHECK_BYTE(r, 4, 0xCD); CHECK_BYTE(r, 5, 0xAB);
    asm_result_free(&r);

    // .dw with label reference
    r = asm_run(
        ".dw target\n"
        "target: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 4);
    // target is at offset 2 (after the .dw word)
    CHECK_BYTE(r, 0, 0x02);
    CHECK_BYTE(r, 1, 0x00);
    asm_result_free(&r);
}

// .db emits bytes
static void test_db(void) {
    asm_result_t r = asm_run(".db 0x41, 0x42, 0x43");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 3);
    CHECK_BYTE(r, 0, 0x41);
    CHECK_BYTE(r, 1, 0x42);
    CHECK_BYTE(r, 2, 0x43);
    asm_result_free(&r);

    // .db with negative value (truncated to byte)
    r = asm_run(".db 0xFF");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 1);
    CHECK_BYTE(r, 0, 0xFF);
    asm_result_free(&r);
}

// .ds reserves zeroed bytes
static void test_ds(void) {
    asm_result_t r = asm_run(".ds 4");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 4);
    CHECK_BYTE(r, 0, 0x00);
    CHECK_BYTE(r, 3, 0x00);
    asm_result_free(&r);
}

// .equ defines a named constant
static void test_equ(void) {
    // MOVL with .equ constant
    asm_result_t r = asm_run(
        ".equ VALUE, 42\n"
        "MOVL R0, #VALUE\n");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 2);
    // MOVL R0, #42: 1010_000_0_00101010 = 0xA02A
    CHECK_WORD_LE(r, 0, 0xA02A);
    asm_result_free(&r);

    // .equ with hex value
    r = asm_run(
        ".equ PORT, 0xFF\n"
        "MOVL R1, #PORT\n");
    CHECK_NO_ERRORS(r);
    // MOVL R1, #0xFF: 1010_001_0_11111111 = 0xA2FF
    CHECK_WORD_LE(r, 0, 0xA2FF);
    asm_result_free(&r);
}

// .ascii and .asciiz
static void test_ascii(void) {
    asm_result_t r = asm_run(".ascii \"Hi\"");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 2);
    CHECK_BYTE(r, 0, 'H');
    CHECK_BYTE(r, 1, 'i');
    asm_result_free(&r);

    r = asm_run(".asciiz \"Hi\"");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 3);
    CHECK_BYTE(r, 0, 'H');
    CHECK_BYTE(r, 1, 'i');
    CHECK_BYTE(r, 2, 0x00);
    asm_result_free(&r);
}

// Mixed: .org + IVT + code (pattern from spec examples)
static void test_ivt_layout(void) {
    asm_result_t r = asm_run(
        "    .org 0x0000\n"
        "    .dw start\n"
        "    .dw handler\n"
        "start:\n"
        "    NOP\n"
        "    HALT\n"
        "handler:\n"
        "    RETI\n");
    CHECK_NO_ERRORS(r);
    // IVT: 2 words = 4 bytes; start at 0x04; handler at 0x08
    CHECK_LEN(r, 10);
    // .dw start = 0x0004
    CHECK_BYTE(r, 0, 0x04); CHECK_BYTE(r, 1, 0x00);
    // .dw handler = 0x0008
    CHECK_BYTE(r, 2, 0x08); CHECK_BYTE(r, 3, 0x00);
    // NOP at 0x04
    CHECK_WORD_LE(r, 4, 0xE000);
    // HALT at 0x06
    CHECK_WORD_LE(r, 6, 0xE200);
    // RETI at 0x08
    CHECK_WORD_LE(r, 8, 0xD1C0);
    asm_result_free(&r);
}

int main(void) {
    printf("Running directive tests...\n");
    test_org();
    test_dw();
    test_db();
    test_ds();
    test_equ();
    test_ascii();
    test_ivt_layout();
    print_test_summary("test_directives");
    return g_fail > 0 ? 1 : 0;
}