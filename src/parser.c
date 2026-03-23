// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "parser.h"
#include "lexer.h"
#include "error.h"
#include "isa/isa.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

static void stmt_list_push(stmt_list_t *sl, stmt_t s) {
    if (sl->count >= sl->cap) {
        sl->cap = sl->cap ? sl->cap * 2 : 64;
        sl->stmts = realloc(sl->stmts, sl->cap * sizeof(stmt_t));
    }
    sl->stmts[sl->count++] = s;
}

void stmt_list_free(stmt_list_t *sl) {
    free(sl->stmts);
    free(sl);
}

static void skip_to_newline(lexer_t *l) {
    for (;;) {
        token_t t = lexer_peek(l);
        if (t.kind == TOK_NEWLINE || t.kind == TOK_EOF) break;
        lexer_next(l);
    }
}

static void consume_newline(lexer_t *l) {
    token_t t = lexer_peek(l);
    if (t.kind == TOK_NEWLINE) lexer_next(l);
}

// Parse an immediate value: optional sign, then a number or ident (for .equ).
// On entry the '#' has already been consumed.
static int parse_imm(lexer_t *l, int32_t *out) {
    token_t t = lexer_peek(l);
    int neg = 0;
    if (t.kind == TOK_MINUS) {
        neg = 1;
        lexer_next(l);
        t = lexer_peek(l);
    } else if (t.kind == TOK_PLUS) {
        lexer_next(l);
        t = lexer_peek(l);
    }
    if (t.kind == TOK_NUMBER) {
        lexer_next(l);
        *out = neg ? -t.number : t.number;
        return 1;
    }
    error_report(t.line, "expected number after '#'");
    return 0;
}

// Parse one operand from the token stream.
// Returns 1 on success, 0 on error.
static int parse_operand(lexer_t *l, const isa_desc_t *isa, operand_t *op) {
    token_t t = lexer_peek(l);
    op->line = t.line;

    if (t.kind == TOK_HASH) {
        lexer_next(l);
        // #IDENT: named constant — produce OP_IDENT for symbol resolution.
        token_t peek = lexer_peek(l);
        if (peek.kind == TOK_IDENT) {
            lexer_next(l);
            op->kind = OP_IDENT;
            strncpy(op->ident, peek.text, IDENT_MAX - 1);
            op->ident[IDENT_MAX - 1] = '\0';
            return 1;
        }
        op->kind = OP_IMM;
        return parse_imm(l, &op->imm);
    }

    if (t.kind == TOK_LBRACKET) {
        lexer_next(l);
        op->kind = OP_MEM;
        op->mem.offset = 0;
        op->mem.has_offset = 0;

        token_t reg_tok = lexer_next(l);
        if (reg_tok.kind != TOK_IDENT) {
            error_report(reg_tok.line, "expected register inside '['");
            return 0;
        }
        int r = isa->parse_reg(reg_tok.text);
        if (r < 0) {
            error_report(reg_tok.line, "unknown register '%s'", reg_tok.text);
            return 0;
        }
        op->mem.base_reg = r;

        token_t next = lexer_peek(l);
        if (next.kind == TOK_COMMA) {
            lexer_next(l);
            token_t hash = lexer_next(l);
            if (hash.kind != TOK_HASH) {
                error_report(hash.line, "expected '#' after ',' in memory operand");
                return 0;
            }
            op->mem.has_offset = 1;
            if (!parse_imm(l, &op->mem.offset)) return 0;
            // Consume the closing ']'.
            token_t rb = lexer_next(l);
            if (rb.kind != TOK_RBRACKET) {
                error_report(rb.line, "expected ']' after memory offset");
                return 0;
            }
            return 1;
        }

        token_t rb = lexer_next(l);
        if (rb.kind != TOK_RBRACKET) {
            error_report(rb.line, "expected ']'");
            return 0;
        }
        return 1;
    }

    if (t.kind == TOK_IDENT || t.kind == TOK_DIRECTIVE) {
        lexer_next(l);
        if (t.kind == TOK_IDENT) {
            // Try to resolve as a register.
            int r = isa->parse_reg(t.text);
            if (r >= 0) {
                op->kind = OP_REG;
                op->reg = r;
                return 1;
            }
        }
        // Local label reference (.name) or plain identifier.
        op->kind = OP_IDENT;
        if (t.kind == TOK_DIRECTIVE) {
            // Reconstruct .name from the directive text.
            op->ident[0] = '.';
            strncpy(op->ident + 1, t.text, IDENT_MAX - 2);
            op->ident[IDENT_MAX - 1] = '\0';
        } else {
            strncpy(op->ident, t.text, IDENT_MAX - 1);
            op->ident[IDENT_MAX - 1] = '\0';
        }
        return 1;
    }

    if (t.kind == TOK_NUMBER) {
        // Bare number without '#', e.g. in COND EQ, 2
        lexer_next(l);
        op->kind = OP_IMM;
        op->imm = t.number;
        return 1;
    }

    if (t.kind == TOK_MINUS) {
        // Bare negative number e.g. branch offset -4
        lexer_next(l);
        op->kind = OP_IMM;
        token_t num = lexer_next(l);
        if (num.kind != TOK_NUMBER) {
            error_report(t.line, "expected number after '-'");
            return 0;
        }
        op->imm = -num.number;
        return 1;
    }

    error_report(t.line, "unexpected token in operand");
    return 0;
}

static int parse_operands(lexer_t *l, const isa_desc_t *isa,
                           operand_t *ops, int *nops) {
    *nops = 0;
    token_t t = lexer_peek(l);
    if (t.kind == TOK_NEWLINE || t.kind == TOK_EOF) return 1;

    while (1) {
        if (*nops >= MAX_OPERANDS) {
            error_report(t.line, "too many operands");
            skip_to_newline(l);
            return 0;
        }
        if (!parse_operand(l, isa, &ops[(*nops)++]))
            return 0;

        token_t nxt = lexer_peek(l);
        if (nxt.kind == TOK_COMMA) {
            lexer_next(l);
        } else {
            break;
        }
    }
    return 1;
}

// Parse a directive value (number or label reference).
static int parse_dir_val(lexer_t *l, dir_val_t *v) {
    token_t t = lexer_peek(l);

    int neg = 0;
    if (t.kind == TOK_MINUS) {
        neg = 1;
        lexer_next(l);
        t = lexer_peek(l);
    }

    if (t.kind == TOK_NUMBER) {
        lexer_next(l);
        v->is_label = 0;
        v->num = neg ? -t.number : t.number;
        return 1;
    }
    if (t.kind == TOK_IDENT) {
        lexer_next(l);
        v->is_label = 1;
        strncpy(v->label, t.text, IDENT_MAX - 1);
        v->label[IDENT_MAX - 1] = '\0';
        return 1;
    }
    error_report(t.line, "expected number or label in directive");
    return 0;
}

static int parse_directive(lexer_t *l, directive_t *dir, int line) {
    // The directive name was already lexed as TOK_DIRECTIVE by the caller.
    token_t t = lexer_peek(l);

    if (strcmp(dir->string, "org") == 0) {
        dir->kind = DIR_ORG;
        dir_val_t v = {0};
        if (!parse_dir_val(l, &v)) return 0;
        dir->values[0] = v;
        dir->num_values = 1;
        return 1;
    }

    if (strcmp(dir->string, "dw") == 0) {
        dir->kind = DIR_DW;
        while (1) {
            if (dir->num_values >= MAX_DIR_VALUES) break;
            if (!parse_dir_val(l, &dir->values[dir->num_values++])) return 0;
            t = lexer_peek(l);
            if (t.kind == TOK_COMMA) { lexer_next(l); } else break;
        }
        return 1;
    }

    if (strcmp(dir->string, "db") == 0) {
        dir->kind = DIR_DB;
        while (1) {
            if (dir->num_values >= MAX_DIR_VALUES) break;
            t = lexer_peek(l);
            if (t.kind == TOK_STRING) {
                lexer_next(l);
                for (int i = 0; t.text[i] && dir->num_values < MAX_DIR_VALUES; i++) {
                    dir->values[dir->num_values].is_label = 0;
                    dir->values[dir->num_values].num = (unsigned char)t.text[i];
                    dir->num_values++;
                }
            } else {
                if (!parse_dir_val(l, &dir->values[dir->num_values++])) return 0;
            }
            t = lexer_peek(l);
            if (t.kind == TOK_COMMA) { lexer_next(l); } else break;
        }
        return 1;
    }

    if (strcmp(dir->string, "ds") == 0) {
        dir->kind = DIR_DS;
        dir_val_t v = {0};
        if (!parse_dir_val(l, &v)) return 0;
        dir->values[0] = v;
        dir->num_values = 1;
        return 1;
    }

    if (strcmp(dir->string, "equ") == 0) {
        dir->kind = DIR_EQU;
        t = lexer_next(l);
        if (t.kind != TOK_IDENT) {
            error_report(t.line, ".equ expects a name");
            return 0;
        }
        strncpy(dir->equ_name, t.text, IDENT_MAX - 1);
        t = lexer_peek(l);
        if (t.kind == TOK_COMMA) lexer_next(l);
        dir_val_t v = {0};
        if (!parse_dir_val(l, &v)) return 0;
        dir->values[0] = v;
        dir->num_values = 1;
        return 1;
    }

    if (strcmp(dir->string, "ascii") == 0 || strcmp(dir->string, "asciiz") == 0) {
        dir->kind = (dir->string[5] == 'z') ? DIR_ASCIIZ : DIR_ASCII;
        t = lexer_next(l);
        if (t.kind != TOK_STRING) {
            error_report(t.line, "expected string after .%s", dir->string);
            return 0;
        }
        strncpy(dir->string, t.text, STRING_MAX - 1);
        dir->string[STRING_MAX - 1] = '\0';
        return 1;
    }

    error_report(line, "unknown directive '.%s'", dir->string);
    return 0;
}

stmt_list_t *parse_file(const char *src, int len, const isa_desc_t *isa) {
    lexer_t *l = lexer_new(src, len);
    stmt_list_t *sl = calloc(1, sizeof(stmt_list_t));

    for (;;) {
        token_t t = lexer_peek(l);

        if (t.kind == TOK_EOF) break;

        if (t.kind == TOK_NEWLINE) {
            lexer_next(l);
            continue;
        }

        if (t.kind == TOK_DIRECTIVE) {
            lexer_next(l);
            int line = t.line;

            // Local label definition: .name:
            token_t nxt = lexer_peek(l);
            if (nxt.kind == TOK_COLON) {
                lexer_next(l);
                stmt_t s = {0};
                s.kind = STMT_LABEL;
                s.line = line;
                s.label[0] = '.';
                strncpy(s.label + 1, t.text, IDENT_MAX - 2);
                s.label[IDENT_MAX - 1] = '\0';
                stmt_list_push(sl, s);
                consume_newline(l);
                continue;
            }

            // Otherwise it's a real directive (.org, .dw, etc.).
            stmt_t s = {0};
            s.kind = STMT_DIRECTIVE;
            s.line = line;
            strncpy(s.directive.string, t.text, STRING_MAX - 1);
            if (parse_directive(l, &s.directive, line))
                stmt_list_push(sl, s);
            else
                skip_to_newline(l);
            consume_newline(l);
            continue;
        }

        if (t.kind == TOK_IDENT) {
            lexer_next(l);
            int line = t.line;

            // Check for label definition: IDENT followed by ':'
            token_t next = lexer_peek(l);
            if (next.kind == TOK_COLON) {
                lexer_next(l);
                stmt_t s = {0};
                s.kind = STMT_LABEL;
                s.line = line;
                strncpy(s.label, t.text, IDENT_MAX - 1);
                stmt_list_push(sl, s);
                // A label on its own line is fine; fall through to continue.
                consume_newline(l);
                continue;
            }

            // Otherwise treat as instruction mnemonic.
            stmt_t s = {0};
            s.kind = STMT_INSTR;
            s.line = line;

            // Store mnemonic uppercase.
            int mi = 0;
            for (int i = 0; t.text[i] && mi < 31; i++)
                s.mnemonic[mi++] = (char)toupper((unsigned char)t.text[i]);
            s.mnemonic[mi] = '\0';

            if (!parse_operands(l, isa, s.operands, &s.num_operands)) {
                skip_to_newline(l);
                consume_newline(l);
                continue;
            }
            stmt_list_push(sl, s);
            consume_newline(l);
            continue;
        }

        error_report(t.line, "unexpected token '%s'", t.text[0] ? t.text : "?");
        lexer_next(l);
        skip_to_newline(l);
        consume_newline(l);
    }

    lexer_free(l);
    return sl;
}