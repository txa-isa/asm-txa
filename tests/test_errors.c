// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "testlib.h"
#include <stdio.h>

// ADDI immediate out of range [0, 63]
static void test_imm_range(void) {
    asm_result_t r;

    r = asm_run("ADDI R0, R1, #64");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    r = asm_run("ADDI R0, R1, #-1");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    r = asm_run("SUBI R0, R0, #100");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    // Boundary: 63 is valid
    r = asm_run("ADDI R0, R0, #63");
    CHECK_NO_ERRORS(r);
    asm_result_free(&r);

    // MOVL immediate out of range [0, 255]
    r = asm_run("MOVL R0, #256");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    r = asm_run("MOVL R0, #-1");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    // Boundary: 255 is valid
    r = asm_run("MOVL R0, #255");
    CHECK_NO_ERRORS(r);
    asm_result_free(&r);
}

// LDW/STW word offset out of range [-32, 31]
static void test_offset_range(void) {
    asm_result_t r;

    r = asm_run("LDW R0, [R1, #32]");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    r = asm_run("LDW R0, [R1, #-33]");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    // Boundaries
    r = asm_run("LDW R0, [R1, #31]");
    CHECK_NO_ERRORS(r);
    asm_result_free(&r);

    r = asm_run("LDW R0, [R1, #-32]");
    CHECK_NO_ERRORS(r);
    asm_result_free(&r);
}

// Shift amount out of range [0, 15]
static void test_shift_range(void) {
    asm_result_t r;

    r = asm_run("SHL R0, R1, #16");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    r = asm_run("SHL R0, R1, #-1");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    // Boundary
    r = asm_run("SHL R0, R1, #15");
    CHECK_NO_ERRORS(r);
    asm_result_free(&r);
}

// Branch offset out of range
static void test_branch_range(void) {
    // Build a snippet where BEQ would need more than 255 word offset.
    // This is hard to hit in a short snippet, so test a known close case.
    // BEQ to self: offset = -1 word (diff = -2, off = -1): valid
    asm_result_t r = asm_run("here: BEQ here\n");
    CHECK_NO_ERRORS(r);
    asm_result_free(&r);
}

// Wrong number of operands
static void test_wrong_operands(void) {
    asm_result_t r;

    // ADD needs 3 operands
    r = asm_run("ADD R0, R1");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    // MOVL needs 2 operands
    r = asm_run("MOVL R0");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    // MOV needs 2 operands
    r = asm_run("MOV R0");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);
}

// Undefined label
static void test_undefined_label(void) {
    asm_result_t r = asm_run("JMP nosuchlabel\n");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);
}

// Redefined label
static void test_redefined_label(void) {
    asm_result_t r = asm_run(
        "foo: NOP\n"
        "foo: NOP\n");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);
}

// Unknown mnemonic
static void test_unknown_mnemonic(void) {
    asm_result_t r = asm_run("FROBBLE R0, R1\n");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);
}

// COND count out of range [1, 4]
static void test_cond_range(void) {
    asm_result_t r;

    r = asm_run("COND EQ, 0");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    r = asm_run("COND EQ, 5");
    CHECK_HAS_ERRORS(r);
    asm_result_free(&r);

    // Valid
    r = asm_run("COND EQ, 4");
    CHECK_NO_ERRORS(r);
    asm_result_free(&r);
}

int main(void) {
    printf("Running error detection tests...\n");
    // Suppress error output during error tests.
    test_imm_range();
    test_offset_range();
    test_shift_range();
    test_branch_range();
    test_wrong_operands();
    test_undefined_label();
    test_redefined_label();
    test_unknown_mnemonic();
    test_cond_range();
    print_test_summary("test_errors");
    return g_fail > 0 ? 1 : 0;
}