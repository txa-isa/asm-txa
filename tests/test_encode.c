// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "testlib.h"
#include <stdlib.h>
#include <stdio.h>

// R-type ALU: [0000][Rd:3][Rs1:3][Rs2:3][func:3]
static void test_alu_rtype(void) {
    // ADD R0, R1, R2 → 0000_000_001_010_000 = 0x0050
    asm_result_t r = asm_run("ADD R0, R1, R2");
    CHECK_NO_ERRORS(r);
    CHECK_LEN(r, 2);
    CHECK_WORD_LE(r, 0, 0x0050);
    asm_result_free(&r);

    // SUB R3, R4, R5: Rd=3, Rs1=4, Rs2=5, func=1
    // (0<<12)|(3<<9)|(4<<6)|(5<<3)|1 = 0x0600+0x0100+0x0028+1 = 0x0729
    r = asm_run("SUB R3, R4, R5");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x0729);
    asm_result_free(&r);

    // AND R7, R0, R7 → 0000_111_000_111_010 = 0x07C2?
    // Rd=7, Rs1=0, Rs2=7, func=2(AND)
    // 0000_111_000_111_010 → 0000 1110 0011 1010 = 0x0E3A
    r = asm_run("AND R7, R0, R7");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x0E3A);
    asm_result_free(&r);

    // OR R1, R2, R3: Rd=1, Rs1=2, Rs2=3, func=3
    // (0<<12)|(1<<9)|(2<<6)|(3<<3)|3 = 0x0200+0x0080+0x0018+3 = 0x029B
    r = asm_run("OR R1, R2, R3");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x029B);
    asm_result_free(&r);

    // XOR R0, R0, R1 → Rd=0, Rs1=0, Rs2=1, func=4(XOR)
    // 0000_000_000_001_100 = 0x000C
    r = asm_run("XOR R0, R0, R1");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x000C);
    asm_result_free(&r);

    // MUL R0, R1, R2 → func=5: 0000_000_001_010_101 = 0x0055
    r = asm_run("MUL R0, R1, R2");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x0055);
    asm_result_free(&r);

    // MULH R0, R1, R2 → func=6: 0000_000_001_010_110 = 0x0056
    r = asm_run("MULH R0, R1, R2");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x0056);
    asm_result_free(&r);

    // CMP R1, R2 → Rd=0, Rs1=1, Rs2=2, func=7: 0000_000_001_010_111 = 0x0057
    r = asm_run("CMP R1, R2");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x0057);
    asm_result_free(&r);
}

// ALU2 R-type: [0001][Rd:3][Rs1:3][Rs2:3][func:3]
static void test_alu2_rtype(void) {
    // MOV R0, R1 → 0001_000_001_000_000 = 0x1040
    asm_result_t r = asm_run("MOV R0, R1");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x1040);
    asm_result_free(&r);

    // NEG R3, R5 → Rd=3, Rs1=5, func=1: 0001_011_101_000_001 = 0x1B41?
    // 0001 011 101 000 001 = 0001_0111_0100_0001 = 0x1741
    r = asm_run("NEG R3, R5");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x1741);
    asm_result_free(&r);

    // NOT R2, R4 → Rd=2, Rs1=4, func=2: 0001_010_100_000_010 = 0x1502?
    // 0001_010_100_000_010 = 0001 0101 0000 0010 = 0x1502
    r = asm_run("NOT R2, R4");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x1502);
    asm_result_free(&r);

    // LOADB R1, [R0] → Rd=1, Rs1=0, func=3: 0001_001_000_000_011 = 0x1203
    r = asm_run("LOADB R1, [R0]");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x1203);
    asm_result_free(&r);

    // STOREB [R0], R1 → Rd=0, Rs1=0, Rs2=1, func=4: 0001_000_000_001_100 = 0x100C
    r = asm_run("STOREB [R0], R1");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x100C);
    asm_result_free(&r);
}

// Immediate I-type: [opcode:4][Rd:3][Rs:3][imm6:6]
static void test_imm_itype(void) {
    // ADDI R0, R1, #5 → opc=2, Rd=0, Rs=1, imm=5: 0010_000_001_000101 = 0x2045
    asm_result_t r = asm_run("ADDI R0, R1, #5");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x2045);
    asm_result_free(&r);

    // ADDI R0, R0, #63 (max imm): 0010_000_000_111111 = 0x203F
    r = asm_run("ADDI R0, R0, #63");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x203F);
    asm_result_free(&r);

    // ADDI R0, R0, #0 (min imm): 0010_000_000_000000 = 0x2000
    r = asm_run("ADDI R0, R0, #0");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x2000);
    asm_result_free(&r);

    // SUBI R2, R2, #1 → opc=3, Rd=2, Rs=2, imm=1: 0011_010_010_000001 = 0x3481
    r = asm_run("SUBI R2, R2, #1");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x3481);
    asm_result_free(&r);

    // ANDI R0, R1, #0x3F → opc=4, Rd=0, Rs=1, imm=63: 0100_000_001_111111 = 0x407F
    r = asm_run("ANDI R0, R1, #0x3F");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x407F);
    asm_result_free(&r);

    // ORI R5, R5, #1 → opc=5, Rd=5, Rs=5, imm=1: 0101_101_101_000001 = 0x5B41
    r = asm_run("ORI R5, R5, #1");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x5B41);
    asm_result_free(&r);

    // XORI R1, R1, #1 → opc=6, Rd=1, Rs=1, imm=1: 0110_001_001_000001 = 0x6241
    r = asm_run("XORI R1, R1, #0x01");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x6241);
    asm_result_free(&r);
}

// Load/Store I-type (signed word offset)
static void test_ldst(void) {
    // LDW R0, [R1, #0] → opc=7, Rd=0, Rs=1, imm6=0: 0111_000_001_000000 = 0x7040
    asm_result_t r = asm_run("LDW R0, [R1, #0]");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x7040);
    asm_result_free(&r);

    // LDW R2, [R0, #3] → opc=7, Rd=2, Rs=0, imm6=3: 0111_010_000_000011 = 0x7403?
    // 0111_010_000_000011 = 0111 0100 0000 0011 = 0x7403
    r = asm_run("LDW R2, [R0, #3]");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x7403);
    asm_result_free(&r);

    // STW R3, [R4, #0] → opc=8, Rd=3, Rs=4, imm6=0: 1000_011_100_000000 = 0x8700
    r = asm_run("STW R3, [R4, #0]");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x8700);
    asm_result_free(&r);

    // STW R0, [R1, #-1] → imm6 = -1 = 0x3F (6-bit two's complement)
    // opc=8, Rd=0, Rs=1, imm6=0x3F: 1000_000_001_111111 = 0x807F
    r = asm_run("STW R0, [R1, #-1]");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x807F);
    asm_result_free(&r);
}

// Shift I-type (modified): [1001][Rd:3][Rs:3][type:2][amount:4]
static void test_shift(void) {
    // SHL R0, R1, #4 → type=0, amt=4: imm6=0b00_0100=0x04
    // 1001_000_001_000100 = 0x9044
    asm_result_t r = asm_run("SHL R0, R1, #4");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x9044);
    asm_result_free(&r);

    // SHR R0, R1, #8 → type=1, amt=8: imm6=0b01_1000=0x18
    // 1001_000_001_011000 = 0x9058
    r = asm_run("SHR R0, R1, #8");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x9058);
    asm_result_free(&r);

    // SAR R2, R3, #1 → type=2, amt=1: imm6=0b10_0001=0x21
    // 1001_010_011_100001 = 0x94E1?
    // 1001_010_011_100001 = 1001 0100 1110 0001 = 0x94E1
    r = asm_run("SAR R2, R3, #1");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x94E1);
    asm_result_free(&r);

    // ROL R5, R5, #1 → type=3, amt=1: imm6=0b11_0001=0x31
    // 1001_101_101_110001 = 0x9B71?
    // 1001_101_101_110001 = 1001 1011 0111 0001 = 0x9B71
    r = asm_run("ROL R5, R5, #1");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x9B71);
    asm_result_free(&r);

    // ROL R5, R5, #0 (no rotation): imm6=0b11_0000=0x30
    // 1001_101_101_110000 = 0x9B70
    r = asm_run("ROL R5, R5, #0");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0x9B70);
    asm_result_free(&r);
}

// MOV-IMM S-type: [1010][Rd:3][H:1][imm8:8]
static void test_movimm(void) {
    // MOVL R0, #0 → 1010_000_0_00000000 = 0xA000
    asm_result_t r = asm_run("MOVL R0, #0");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xA000);
    asm_result_free(&r);

    // MOVL R0, #0xFF → 1010_000_0_11111111 = 0xA0FF
    r = asm_run("MOVL R0, #0xFF");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xA0FF);
    asm_result_free(&r);

    // MOVH R0, #0xAB → 1010_000_1_10101011 = 0xA1AB
    r = asm_run("MOVH R0, #0xAB");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xA1AB);
    asm_result_free(&r);

    // MOVL R7, #42 → 1010_111_0_00101010 = 0xAE2A
    r = asm_run("MOVL R7, #42");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xAE2A);
    asm_result_free(&r);

    // Character literal: MOVL R0, #'A' (65)
    // 1010_000_0_01000001 = 0xA041
    r = asm_run("MOVL R0, #'A'");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xA041);
    asm_result_free(&r);
}

// Branch B-type: [1011][cc:3][offset9:9]
static void test_branch(void) {
    // BEQ target: BEQ at 0x00, NOP at 0x02, target: NOP at 0x04
    // next=0x02, diff=0x04-0x02=2, off=1
    // 1011_000_000000001 = 0xB001
    asm_result_t r = asm_run(
        "BEQ target\n"
        "NOP\n"
        "target: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xB001);
    asm_result_free(&r);

    // BNE backward (target before branch): -2 words = offset9 = -2 = 0x1FE (9-bit)
    // target at 0x00, BNE at 0x02, next=0x04, diff=-4, off=-2
    // cc=1 (NE), offset9=0x1FE: 1011_001_111111110 = 0xB3FE
    r = asm_run(
        "target: NOP\n"
        "BNE target\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 2, 0xB3FE);
    asm_result_free(&r);

    // All condition codes (forward by 1 word):
    // target at 0x04, pc=0x00, next=0x02, diff=2, off=1
    // cc=2 BGT: 1011_010_000000001 = 0xB401
    r = asm_run("BGT target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xB401);
    asm_result_free(&r);

    // BLT cc=3: 1011_011_000000001 = 0xB601
    r = asm_run("BLT target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xB601);
    asm_result_free(&r);

    // BGE cc=4: 1011_100_000000001 = 0xB801
    r = asm_run("BGE target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xB801);
    asm_result_free(&r);

    // BLE cc=5: 1011_101_000000001 = 0xBA01
    r = asm_run("BLE target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xBA01);
    asm_result_free(&r);

    // BCS cc=6: 1011_110_000000001 = 0xBC01
    r = asm_run("BCS target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xBC01);
    asm_result_free(&r);

    // BCC cc=7: 1011_111_000000001 = 0xBE01
    r = asm_run("BCC target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xBE01);
    asm_result_free(&r);
}

// JMP/CALL L-type: [1100][T:1][offset11:11]
static void test_jmpcall(void) {
    // JMP forward: target at 0x04, pc=0x00, next=0x02, diff=2, off=1
    // T=0: 1100_0_00000000001 = 0xC001
    asm_result_t r = asm_run("JMP target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xC001);
    asm_result_free(&r);

    // CALL forward: T=1: 1100_1_00000000001 = 0xC801
    r = asm_run("CALL target\nNOP\ntarget: NOP\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xC801);
    asm_result_free(&r);

    // JMP backward (self-loop): JMP . (jump to self)
    // target=0x00, pc=0x00, next=0x02, diff=-2, off=-1 = 0x7FF (11-bit)
    // T=0: 1100_0_11111111111 = 0xC7FF
    r = asm_run("here: JMP here\n");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xC7FF);
    asm_result_free(&r);
}

// SYS-type: [1101][Rd:3][func:3][000000]
static void test_sys(void) {
    // PUSH R0 → func=0, Rd=0: 1101_000_000_000000 = 0xD000
    asm_result_t r = asm_run("PUSH R0");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xD000);
    asm_result_free(&r);

    // PUSH R7 → Rd=7: 1101_111_000_000000 = 0xDF00?
    // 1101_111_000_000000 = 1101 1110 0000 0000 = 0xDE00
    r = asm_run("PUSH R7");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xDE00);
    asm_result_free(&r);

    // POP R1 → func=1, Rd=1: 1101_001_001_000000 = 0xD240
    r = asm_run("POP R1");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xD240);
    asm_result_free(&r);

    // JMP.R R2 → func=2, Rd=2: 1101_010_010_000000 = 0xD480
    r = asm_run("JMP.R R2");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xD480);
    asm_result_free(&r);

    // CALL.R R3 → func=3, Rd=3: 1101_011_011_000000 = 0xD6C0
    r = asm_run("CALL.R R3");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xD6C0);
    asm_result_free(&r);

    // RDSR R0 → func=4, Rd=0: 1101_000_100_000000 = 0xD100
    r = asm_run("RDSR R0");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xD100);
    asm_result_free(&r);

    // WRSR R0 → func=5, Rd=0: 1101_000_101_000000 = 0xD140
    r = asm_run("WRSR R0");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xD140);
    asm_result_free(&r);

    // RET → func=6, Rd=0: 1101_000_110_000000 = 0xD180
    r = asm_run("RET");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xD180);
    asm_result_free(&r);

    // RETI → func=7, Rd=0: 1101_000_111_000000 = 0xD1C0
    r = asm_run("RETI");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xD1C0);
    asm_result_free(&r);
}

// CTL-type: [1110][func:3][000000000]
static void test_ctl(void) {
    // NOP → func=0: 1110_000_000000000 = 0xE000
    asm_result_t r = asm_run("NOP");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xE000);
    asm_result_free(&r);

    // HALT → func=1: 1110_001_000000000 = 0xE200
    r = asm_run("HALT");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xE200);
    asm_result_free(&r);

    // SEI → func=2: 1110_010_000000000 = 0xE400
    r = asm_run("SEI");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xE400);
    asm_result_free(&r);

    // CLI → func=3: 1110_011_000000000 = 0xE600
    r = asm_run("CLI");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xE600);
    asm_result_free(&r);

    // SSAT → func=4: 1110_100_000000000 = 0xE800
    r = asm_run("SSAT");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xE800);
    asm_result_free(&r);

    // CSAT → func=5: 1110_101_000000000 = 0xEA00
    r = asm_run("CSAT");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xEA00);
    asm_result_free(&r);
}

// COND P-type: [1111][cc:3][cnt:2][0000000]
static void test_cond(void) {
    // COND EQ, 1 → cc=0, cnt=0: 1111_000_00_0000000 = 0xF000
    asm_result_t r = asm_run("COND EQ, 1");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xF000);
    asm_result_free(&r);

    // COND NE, 2 → cc=1, cnt=1: 1111_001_01_0000000 = 0xF280
    r = asm_run("COND NE, 2");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xF280);
    asm_result_free(&r);

    // COND LT, 3 → cc=3, cnt=2: 1111_011_10_0000000 = 0xF700
    r = asm_run("COND LT, 3");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xF700);
    asm_result_free(&r);

    // COND GT, 4 → cc=2, cnt=3: 1111_010_11_0000000 = 0xF580
    r = asm_run("COND GT, 4");
    CHECK_NO_ERRORS(r);
    CHECK_WORD_LE(r, 0, 0xF580);
    asm_result_free(&r);
}

// Case-insensitive mnemonics and register names
static void test_case_insensitive(void) {
    asm_result_t r1 = asm_run("ADD R0, R1, R2");
    asm_result_t r2 = asm_run("add r0, r1, r2");
    asm_result_t r3 = asm_run("Add R0, r1, R2");
    CHECK_NO_ERRORS(r1);
    CHECK_NO_ERRORS(r2);
    CHECK_NO_ERRORS(r3);
    CHECK(r1.len == r2.len && r2.len == r3.len, "case-insensitive lengths match");
    if (r1.len >= 2 && r2.len >= 2 && r3.len >= 2) {
        CHECK(r1.data[0] == r2.data[0] && r2.data[0] == r3.data[0], "case-insensitive byte 0");
        CHECK(r1.data[1] == r2.data[1] && r2.data[1] == r3.data[1], "case-insensitive byte 1");
    }
    asm_result_free(&r1);
    asm_result_free(&r2);
    asm_result_free(&r3);
}

int main(void) {
    printf("Running encoding tests...\n");
    test_alu_rtype();
    test_alu2_rtype();
    test_imm_itype();
    test_ldst();
    test_shift();
    test_movimm();
    test_branch();
    test_jmpcall();
    test_sys();
    test_ctl();
    test_cond();
    test_case_insensitive();
    print_test_summary("test_encode");
    return g_fail > 0 ? 1 : 0;
}