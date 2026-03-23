// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "txa16_1.h"
#include "../error.h"
#include "../symbol.h"
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

// Condition code names and their 3-bit encodings (same for Bcc and COND).
static const struct { const char *name; int cc; } cc_table[] = {
    { "EQ",  0 }, { "BEQ", 0 }, { "BZ",  0 }, { "Z",   0 },
    { "NE",  1 }, { "BNE", 1 }, { "BNZ", 1 }, { "NZ",  1 },
    { "GT",  2 }, { "BGT", 2 },
    { "LT",  3 }, { "BLT", 3 },
    { "GE",  4 }, { "BGE", 4 },
    { "LE",  5 }, { "BLE", 5 },
    { "CS",  6 }, { "BCS", 6 }, { "BHI", 6 }, { "HI",  6 },
    { "CC",  7 }, { "BCC", 7 }, { "BLO", 7 }, { "LO",  7 },
    { NULL, -1 }
};

static int str_upper_eq(const char *a, const char *b) {
    while (*a && *b) {
        if (toupper((unsigned char)*a) != toupper((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

static int parse_reg(const char *name) {
    char up[16];
    int i;
    for (i = 0; name[i] && i < 15; i++)
        up[i] = (char)toupper((unsigned char)name[i]);
    up[i] = '\0';

    if (up[0] == 'R' && up[1] >= '0' && up[1] <= '7' && up[2] == '\0')
        return up[1] - '0';
    // SP, PC, SR are not GPRs in instruction encodings but we still recognise
    // them so the encoder can handle them specially.
    return -1;
}

static int lookup_cc(const char *name) {
    for (int i = 0; cc_table[i].name; i++) {
        if (str_upper_eq(name, cc_table[i].name))
            return cc_table[i].cc;
    }
    return -1;
}

static int instr_size(const char *mnemonic) {
    // All TXA16-1 instructions (real and pseudo) assemble to exactly 2 bytes.
    (void)mnemonic;
    return 2;
}

// Build a stmt for a real instruction given a mnemonic and operands.
static stmt_t make_instr(const char *mnemonic, const operand_t *ops, int nops,
                          int line) {
    stmt_t s = {0};
    s.kind = STMT_INSTR;
    s.line = line;
    strncpy(s.mnemonic, mnemonic, 31);
    s.num_operands = nops;
    for (int i = 0; i < nops && i < MAX_OPERANDS; i++)
        s.operands[i] = ops[i];
    return s;
}

static operand_t op_imm(int32_t v, int line) {
    operand_t o = {0};
    o.kind = OP_IMM;
    o.imm = v;
    o.line = line;
    return o;
}

static int expand_pseudo(const char *mnemonic, const operand_t *ops, int nops,
                          stmt_t *out, int line) {
    // LOAD Rd, [Rs]  ->  LDW Rd, [Rs, #0]
    if (str_upper_eq(mnemonic, "LOAD")) {
        if (nops == 2 && ops[0].kind == OP_REG && ops[1].kind == OP_MEM) {
            operand_t mem = ops[1];
            mem.mem.has_offset = 1;
            mem.mem.offset = 0;
            operand_t new_ops[2] = { ops[0], mem };
            out[0] = make_instr("LDW", new_ops, 2, line);
            return 1;
        }
    }

    // STORE [Rs], Rd  ->  STW Rd, [Rs, #0]
    if (str_upper_eq(mnemonic, "STORE")) {
        if (nops == 2 && ops[0].kind == OP_MEM && ops[1].kind == OP_REG) {
            operand_t mem = ops[0];
            mem.mem.has_offset = 1;
            mem.mem.offset = 0;
            operand_t new_ops[2] = { ops[1], mem };
            out[0] = make_instr("STW", new_ops, 2, line);
            return 1;
        }
    }

    // ROR Rd, Rs, #n  ->  ROL Rd, Rs, #(16-n)
    if (str_upper_eq(mnemonic, "ROR")) {
        if (nops == 3 && ops[0].kind == OP_REG &&
            ops[1].kind == OP_REG && ops[2].kind == OP_IMM) {
            operand_t new_ops[3] = {
                ops[0], ops[1],
                op_imm(16 - ops[2].imm, line)
            };
            out[0] = make_instr("ROL", new_ops, 3, line);
            return 1;
        }
    }

    // INC Rd  ->  ADDI Rd, Rd, #1
    if (str_upper_eq(mnemonic, "INC")) {
        if (nops == 1 && ops[0].kind == OP_REG) {
            operand_t new_ops[3] = { ops[0], ops[0], op_imm(1, line) };
            out[0] = make_instr("ADDI", new_ops, 3, line);
            return 1;
        }
    }

    // DEC Rd  ->  SUBI Rd, Rd, #1
    if (str_upper_eq(mnemonic, "DEC")) {
        if (nops == 1 && ops[0].kind == OP_REG) {
            operand_t new_ops[3] = { ops[0], ops[0], op_imm(1, line) };
            out[0] = make_instr("SUBI", new_ops, 3, line);
            return 1;
        }
    }

    // CLR Rd  ->  MOVL Rd, #0
    if (str_upper_eq(mnemonic, "CLR")) {
        if (nops == 1 && ops[0].kind == OP_REG) {
            operand_t new_ops[2] = { ops[0], op_imm(0, line) };
            out[0] = make_instr("MOVL", new_ops, 2, line);
            return 1;
        }
    }

    // TST Rs  ->  CMP Rs, Rs  (sets Z and N from Rs)
    if (str_upper_eq(mnemonic, "TST")) {
        if (nops == 1 && ops[0].kind == OP_REG) {
            operand_t new_ops[2] = { ops[0], ops[0] };
            out[0] = make_instr("CMP", new_ops, 2, line);
            return 1;
        }
    }

    // BRA label  ->  JMP label
    if (str_upper_eq(mnemonic, "BRA")) {
        out[0] = make_instr("JMP", ops, nops, line);
        return 1;
    }

    // Branch aliases
    if (str_upper_eq(mnemonic, "BHI")) {
        out[0] = make_instr("BCS", ops, nops, line);
        return 1;
    }
    if (str_upper_eq(mnemonic, "BLO")) {
        out[0] = make_instr("BCC", ops, nops, line);
        return 1;
    }
    if (str_upper_eq(mnemonic, "BZ")) {
        out[0] = make_instr("BEQ", ops, nops, line);
        return 1;
    }
    if (str_upper_eq(mnemonic, "BNZ")) {
        out[0] = make_instr("BNE", ops, nops, line);
        return 1;
    }

    return 0;
}

// Resolve an operand that might be a label or .equ constant to a 32-bit value.
static int resolve_ident(const operand_t *op, const sym_table_t *syms,
                          int32_t *out) {
    if (op->kind == OP_IMM) {
        *out = op->imm;
        return 1;
    }
    if (op->kind == OP_IDENT) {
        if (sym_lookup(syms, op->ident, out)) return 1;
        error_report(op->line, "undefined symbol '%s'", op->ident);
        return 0;
    }
    return 0;
}

// Encode one instruction. Returns bytes written (always 2 on success), -1 on error.
static int encode(const char *mnemonic, const operand_t *ops, int nops,
                  uint32_t pc, const sym_table_t *syms,
                  uint8_t *out, int line) {
    uint16_t word = 0;

#define NEED(n) do { if (nops < (n)) { \
    error_report(line, "'%s' requires %d operand(s)", mnemonic, (n)); return -1; } } while(0)
#define REG(idx) ({ \
    if (ops[idx].kind != OP_REG) { \
        error_report(ops[idx].line, "'%s' operand %d must be a register", mnemonic, (idx)+1); return -1; } \
    ops[idx].reg; })
#define IMM_RESOLVE(idx, v) do { \
    if (!resolve_ident(&ops[idx], syms, &(v))) return -1; } while(0)

    // ALU R-type: ADD SUB AND OR XOR MUL MULH CMP
    // [0000][Rd:3][Rs1:3][Rs2:3][func:3]
    {
        static const struct { const char *mn; int func; } alu[] = {
            {"ADD",0},{"SUB",1},{"AND",2},{"OR",3},
            {"XOR",4},{"MUL",5},{"MULH",6},{"CMP",7},
            {NULL,-1}
        };
        for (int i = 0; alu[i].mn; i++) {
            if (!str_upper_eq(mnemonic, alu[i].mn)) continue;
            if (str_upper_eq(mnemonic, "CMP")) {
                // CMP Rs1, Rs2 — Rd = 000
                NEED(2);
                int rs1 = REG(0), rs2 = REG(1);
                word = (uint16_t)((0 << 12) | (0 << 9) | (rs1 << 6) | (rs2 << 3) | 7);
            } else {
                NEED(3);
                int rd = REG(0), rs1 = REG(1), rs2 = REG(2);
                word = (uint16_t)((0 << 12) | (rd << 9) | (rs1 << 6) | (rs2 << 3) | alu[i].func);
            }
            goto done;
        }
    }

    // ALU2 R-type: MOV NEG NOT LOADB STOREB
    // [0001][Rd:3][Rs1:3][Rs2:3][func:3]
    {
        static const struct { const char *mn; int func; } alu2[] = {
            {"MOV",0},{"NEG",1},{"NOT",2},{"LOADB",3},{"STOREB",4},
            {NULL,-1}
        };
        for (int i = 0; alu2[i].mn; i++) {
            if (!str_upper_eq(mnemonic, alu2[i].mn)) continue;
            int rd, rs1, rs2 = 0;
            if (str_upper_eq(mnemonic, "STOREB")) {
                // STOREB [Rs1], Rs2  — first operand is OP_MEM, second is OP_REG
                NEED(2);
                if (ops[0].kind != OP_MEM) {
                    error_report(line, "STOREB first operand must be [register]");
                    return -1;
                }
                rd = 0;
                rs1 = ops[0].mem.base_reg;
                if (ops[1].kind != OP_REG) {
                    error_report(line, "STOREB second operand must be a register");
                    return -1;
                }
                rs2 = ops[1].reg;
            } else if (str_upper_eq(mnemonic, "LOADB")) {
                // LOADB Rd, [Rs1]
                NEED(2);
                rd = REG(0);
                if (ops[1].kind != OP_MEM) {
                    error_report(line, "LOADB second operand must be [register]");
                    return -1;
                }
                rs1 = ops[1].mem.base_reg;
                rs2 = 0;
            } else {
                NEED(2);
                rd = REG(0);
                rs1 = REG(1);
                rs2 = 0;
            }
            word = (uint16_t)((1 << 12) | (rd << 9) | (rs1 << 6) | (rs2 << 3) | alu2[i].func);
            goto done;
        }
    }

    // Immediate ALU I-type: ADDI SUBI ANDI ORI XORI
    // [opcode:4][Rd:3][Rs:3][imm6:6]
    {
        static const struct { const char *mn; int opc; } imm_alu[] = {
            {"ADDI",2},{"SUBI",3},{"ANDI",4},{"ORI",5},{"XORI",6},
            {NULL,-1}
        };
        for (int i = 0; imm_alu[i].mn; i++) {
            if (!str_upper_eq(mnemonic, imm_alu[i].mn)) continue;
            NEED(3);
            int rd = REG(0), rs = REG(1);
            int32_t imm;
            IMM_RESOLVE(2, imm);
            if (imm < 0 || imm > 63) {
                error_report(line, "'%s' immediate %d out of range [0,63]", mnemonic, imm);
                return -1;
            }
            word = (uint16_t)((imm_alu[i].opc << 12) | (rd << 9) | (rs << 6) | (imm & 0x3F));
            goto done;
        }
    }

    // LDW / STW I-type
    // [opcode:4][Rd:3][Rs:3][imm6:6]  — imm6 is signed word offset
    if (str_upper_eq(mnemonic, "LDW") || str_upper_eq(mnemonic, "STW")) {
        NEED(2);
        int rd = REG(0);
        if (ops[1].kind != OP_MEM) {
            error_report(line, "'%s' second operand must be a memory reference", mnemonic);
            return -1;
        }
        int rs = ops[1].mem.base_reg;
        int32_t off = ops[1].mem.offset;  // word offset as written in assembly
        if (off < -32 || off > 31) {
            error_report(line, "'%s' word offset %d out of range [-32,31]", mnemonic, off);
            return -1;
        }
        int opc = str_upper_eq(mnemonic, "LDW") ? 7 : 8;
        word = (uint16_t)((opc << 12) | (rd << 9) | (rs << 6) | (off & 0x3F));
        goto done;
    }

    // SHIFT I-type (modified): SHL SHR SAR ROL
    // [1001][Rd:3][Rs:3][type:2][amount:4]
    {
        static const struct { const char *mn; int typ; } sh[] = {
            {"SHL",0},{"SHR",1},{"SAR",2},{"ROL",3},
            {NULL,-1}
        };
        for (int i = 0; sh[i].mn; i++) {
            if (!str_upper_eq(mnemonic, sh[i].mn)) continue;
            NEED(3);
            int rd = REG(0), rs = REG(1);
            int32_t amt;
            IMM_RESOLVE(2, amt);
            if (amt < 0 || amt > 15) {
                error_report(line, "'%s' shift amount %d out of range [0,15]", mnemonic, amt);
                return -1;
            }
            uint8_t imm6 = (uint8_t)((sh[i].typ << 4) | (amt & 0xF));
            word = (uint16_t)((9 << 12) | (rd << 9) | (rs << 6) | imm6);
            goto done;
        }
    }

    // MOVL / MOVH S-type: [1010][Rd:3][H:1][imm8:8]
    if (str_upper_eq(mnemonic, "MOVL") || str_upper_eq(mnemonic, "MOVH")) {
        NEED(2);
        int rd = REG(0);
        int32_t imm;
        IMM_RESOLVE(1, imm);
        if (imm < 0 || imm > 255) {
            error_report(line, "'%s' immediate %d out of range [0,255]", mnemonic, imm);
            return -1;
        }
        int h = str_upper_eq(mnemonic, "MOVH") ? 1 : 0;
        word = (uint16_t)((0xA << 12) | (rd << 9) | (h << 8) | (imm & 0xFF));
        goto done;
    }

    // Bcc B-type: [1011][cc:3][offset9:9]
    {
        static const struct { const char *mn; int cc; } bcc[] = {
            {"BEQ",0},{"BNE",1},{"BGT",2},{"BLT",3},
            {"BGE",4},{"BLE",5},{"BCS",6},{"BCC",7},
            {NULL,-1}
        };
        for (int i = 0; bcc[i].mn; i++) {
            if (!str_upper_eq(mnemonic, bcc[i].mn)) continue;
            NEED(1);
            int32_t target;
            if (ops[0].kind == OP_IDENT) {
                if (!sym_lookup(syms, ops[0].ident, &target)) {
                    error_report(line, "undefined label '%s'", ops[0].ident);
                    return -1;
                }
            } else {
                IMM_RESOLVE(0, target);
                // Bare immediate is treated as absolute address.
            }
            // offset9 = (target - (pc+2)) / 2
            int32_t diff = (int32_t)(target - (pc + 2));
            if (diff & 1) {
                error_report(line, "branch target not word-aligned");
                return -1;
            }
            int32_t off = diff / 2;
            if (off < -256 || off > 255) {
                error_report(line, "branch offset %d out of range [-256,255]", off);
                return -1;
            }
            word = (uint16_t)((0xB << 12) | (bcc[i].cc << 9) | (off & 0x1FF));
            goto done;
        }
    }

    // JMP / CALL L-type: [1100][T:1][offset11:11]
    if (str_upper_eq(mnemonic, "JMP") || str_upper_eq(mnemonic, "CALL")) {
        NEED(1);
        int32_t target;
        if (ops[0].kind == OP_IDENT) {
            if (!sym_lookup(syms, ops[0].ident, &target)) {
                error_report(line, "undefined label '%s'", ops[0].ident);
                return -1;
            }
        } else {
            IMM_RESOLVE(0, target);
        }
        int32_t diff = (int32_t)(target - (pc + 2));
        if (diff & 1) {
            error_report(line, "jump target not word-aligned");
            return -1;
        }
        int32_t off = diff / 2;
        if (off < -1024 || off > 1023) {
            error_report(line, "jump offset %d out of range [-1024,1023]", off);
            return -1;
        }
        int t_bit = str_upper_eq(mnemonic, "CALL") ? 1 : 0;
        word = (uint16_t)((0xC << 12) | (t_bit << 11) | (off & 0x7FF));
        goto done;
    }

    // SYS-type: [1101][Rd:3][func:3][000000]
    {
        static const struct { const char *mn; int func; int has_reg; } sys[] = {
            {"PUSH",  0, 1},
            {"POP",   1, 1},
            {"JMP.R", 2, 1},
            {"CALL.R",3, 1},
            {"RDSR",  4, 1},
            {"WRSR",  5, 1},
            {"RET",   6, 0},
            {"RETI",  7, 0},
            {NULL, -1, 0}
        };
        for (int i = 0; sys[i].mn; i++) {
            if (!str_upper_eq(mnemonic, sys[i].mn)) continue;
            int rd = 0;
            if (sys[i].has_reg) {
                NEED(1);
                rd = REG(0);
            }
            word = (uint16_t)((0xD << 12) | (rd << 9) | (sys[i].func << 6));
            goto done;
        }
    }

    // CTL-type: [1110][func:3][000000000]
    {
        static const struct { const char *mn; int func; } ctl[] = {
            {"NOP",  0},{"HALT",1},{"SEI",2},{"CLI",3},
            {"SSAT",4},{"CSAT",5},
            {NULL,-1}
        };
        for (int i = 0; ctl[i].mn; i++) {
            if (!str_upper_eq(mnemonic, ctl[i].mn)) continue;
            word = (uint16_t)((0xE << 12) | (ctl[i].func << 9));
            goto done;
        }
    }

    // COND P-type: [1111][cc:3][cnt:2][0000000]
    if (str_upper_eq(mnemonic, "COND")) {
        NEED(2);
        int cc;
        if (ops[0].kind == OP_IDENT) {
            cc = lookup_cc(ops[0].ident);
            if (cc < 0) {
                error_report(line, "unknown condition code '%s'", ops[0].ident);
                return -1;
            }
        } else {
            error_report(line, "COND first operand must be a condition code");
            return -1;
        }
        int32_t count;
        IMM_RESOLVE(1, count);
        if (count < 1 || count > 4) {
            error_report(line, "COND count %d out of range [1,4]", count);
            return -1;
        }
        int cnt = (int)(count - 1);
        word = (uint16_t)((0xF << 12) | (cc << 9) | (cnt << 7));
        goto done;
    }

    error_report(line, "unknown instruction '%s'", mnemonic);
    return -1;

done:
    out[0] = (uint8_t)(word & 0xFF);         // little-endian
    out[1] = (uint8_t)((word >> 8) & 0xFF);
    return 2;

#undef NEED
#undef REG
#undef IMM_RESOLVE
}

static const isa_desc_t txa16_1_desc = {
    .name        = "txa16-1",
    .word_bits   = 16,
    .instr_bits  = 16,
    .revision    = 1,
    .parse_reg   = parse_reg,
    .instr_size  = instr_size,
    .expand_pseudo = expand_pseudo,
    .encode      = encode,
};

const isa_desc_t *txa16_1_get_desc(void) {
    return &txa16_1_desc;
}