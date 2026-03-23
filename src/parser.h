// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#ifndef PARSER_H
#define PARSER_H

#include <stdint.h>

#define MAX_OPERANDS 4
#define MAX_DIR_VALUES 64
#define IDENT_MAX 128
#define STRING_MAX 512

typedef enum {
    OP_REG,    // GPR number in reg
    OP_IMM,    // immediate in imm
    OP_MEM,    // [base_reg] or [base_reg, #offset]
    OP_IDENT,  // bare identifier: unresolved label, condition code, constant name
} operand_kind_t;

typedef struct {
    operand_kind_t kind;
    int line;
    union {
        int reg;
        int32_t imm;
        struct {
            int base_reg;
            int32_t offset;
            int has_offset;
        } mem;
        char ident[IDENT_MAX];
    };
} operand_t;

// A value in a directive (.dw, .db) can be a literal or a label reference.
typedef struct {
    int is_label;
    int32_t num;
    char label[IDENT_MAX];
} dir_val_t;

typedef enum {
    DIR_ORG,
    DIR_DW,
    DIR_DB,
    DIR_DS,
    DIR_EQU,
    DIR_ASCII,
    DIR_ASCIIZ,
} directive_kind_t;

typedef struct {
    directive_kind_t kind;
    char equ_name[IDENT_MAX];
    dir_val_t values[MAX_DIR_VALUES];
    int num_values;
    char string[STRING_MAX];
} directive_t;

typedef enum {
    STMT_LABEL,
    STMT_INSTR,
    STMT_DIRECTIVE,
} stmt_kind_t;

typedef struct {
    stmt_kind_t kind;
    int line;
    // STMT_LABEL: label name in label field
    // STMT_INSTR: mnemonic + operands
    // STMT_DIRECTIVE: directive data
    char label[IDENT_MAX];
    char mnemonic[32];
    operand_t operands[MAX_OPERANDS];
    int num_operands;
    directive_t directive;
    // Filled by first pass:
    uint32_t address;
} stmt_t;

typedef struct stmt_list_s {
    stmt_t *stmts;
    int count;
    int cap;
} stmt_list_t;

// Forward declaration for the ISA interface (used for register resolution).
typedef struct isa_desc_s isa_desc_t;

stmt_list_t *parse_file(const char *src, int len, const isa_desc_t *isa);
void stmt_list_free(stmt_list_t *sl);

#endif