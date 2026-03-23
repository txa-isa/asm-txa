// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "testlib.h"
#include <stdio.h>

// INC Rd → ADDI Rd, Rd, #1
static void test_inc(void) {
    // INC R0 → ADDI R0, R0, #1: opc=2, Rd=0, Rs=0, imm=1: 0010_000_000_000001 = 0x2001
    asm_result_t r = asm_run("INC R0");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 2);
    CHECK_WORD_LE(r, 0, 0x2001);
    asm_result_free(&r);

    // INC R7 → ADDI R7, R7, #1: Rd=7, Rs=7: 0010_111_111_000001 = 0x2FC1
    r = asm_run("INC R7");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x2FC1);
    asm_result_free(&r);
}

// DEC Rd → SUBI Rd, Rd, #1
static void test_dec(void) {
    // DEC R3 → SUBI R3, R3, #1: opc=3, Rd=3, Rs=3, imm=1: 0011_011_011_000001 = 0x36C1
    asm_result_t r = asm_run("DEC R3");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x36C1);
    asm_result_free(&r);
}

// CLR Rd → MOVL Rd, #0
static void test_clr(void) {
    // CLR R0 → MOVL R0, #0: 1010_000_0_00000000 = 0xA000
    asm_result_t r = asm_run("CLR R0");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xA000);
    asm_result_free(&r);

    // CLR R5 → MOVL R5, #0: 1010_101_0_00000000 = 0xAA00
    r = asm_run("CLR R5");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xAA00);
    asm_result_free(&r);
}

// TST Rs → CMP Rs, Rs
static void test_tst(void) {
    // TST R1 → CMP R1, R1: Rd=0, Rs1=1, Rs2=1, func=7: 0000_000_001_001_111 = 0x004F
    asm_result_t r = asm_run("TST R1");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x004F);
    asm_result_free(&r);
}

// LOAD Rd, [Rs] → LDW Rd, [Rs, #0]
static void test_load(void) {
    // LOAD R3, [R0] → LDW R3, [R0, #0]: opc=7, Rd=3, Rs=0, imm=0: 0111_011_000_000000 = 0x7600
    asm_result_t r = asm_run("LOAD R3, [R0]");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x7600);
    asm_result_free(&r);
}

// STORE [Rs], Rd → STW Rd, [Rs, #0]
static void test_store(void) {
    // STORE [R1], R3 → STW R3, [R1, #0]: opc=8, Rd=3, Rs=1, imm=0: 1000_011_001_000000 = 0x8640
    asm_result_t r = asm_run("STORE [R1], R3");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x8640);
    asm_result_free(&r);
}

// ROR Rd, Rs, #n → ROL Rd, Rs, #(16-n)
static void test_ror(void) {
    // ROR R0, R1, #1 → ROL R0, R1, #15: type=3, amt=15=0xF: imm6=0b11_1111=0x3F
    // 1001_000_001_111111 = 0x907F
    asm_result_t r = asm_run("ROR R0, R1, #1");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x907F);
    asm_result_free(&r);

    // ROR R2, R3, #4 → ROL R2, R3, #12: type=3, amt=12: imm6=0b11_1100=0x3C
    // 1001_010_011_111100 = 0x94FC
    r = asm_run("ROR R2, R3, #4");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x94FC);
    asm_result_free(&r);
}

// BRA label → JMP label
static void test_bra(void) {
    // BRA target (forward 1 word): same as JMP: offset=1, T=0: 0xC001
    asm_result_t r = asm_run("BRA target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xC001);
    asm_result_free(&r);
}

// Branch aliases: BHI=BCS, BLO=BCC, BZ=BEQ, BNZ=BNE
static void test_branch_aliases(void) {
    // BHI → BCS (cc=6), forward 1 word: 1011_110_000000001 = 0xBC01
    asm_result_t r = asm_run("BHI target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xBC01);
    asm_result_free(&r);

    // BLO → BCC (cc=7): 1011_111_000000001 = 0xBE01
    r = asm_run("BLO target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xBE01);
    asm_result_free(&r);

    // BZ → BEQ (cc=0): 1011_000_000000001 = 0xB001
    r = asm_run("BZ target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xB001);
    asm_result_free(&r);

    // BNZ → BNE (cc=1): 1011_001_000000001 = 0xB201
    r = asm_run("BNZ target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xB201);
    asm_result_free(&r);
}

// Local labels (.name:)
static void test_local_labels(void) {
    asm_result_t r = asm_run(
        "    CLR R0\n"
        ".loop:\n"
        "    INC R0\n"
        "    BNE .loop\n");
    CHECK_NO_ERRORS(r);
    // 3 instructions: CLR(=MOVL R0,#0), INC(=ADDI R0,R0,#1), BNE .loop
    CHECK_LEN(r, 6);
    // BNE .loop: .loop is at offset 2, BNE is at offset 4, next=6, diff=-4, off=-2=0x1FE
    // 1011_001_111111110 = 0xB3FE
    CHECK_WORD_LE(r, 4, 0xB3FE);
    asm_result_free(&r);
}

int main(void) {
    printf("Running pseudo-instruction tests...\n");
    test_inc();
    test_dec();
    test_clr();
    test_tst();
    test_load();
    test_store();
    test_ror();
    test_bra();
    test_branch_aliases();
    test_local_labels();
    print_test_summary("test_pseudo");
    return g_fail > 0 ? 1 : 0;
}