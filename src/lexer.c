// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "lexer.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

struct lexer_s {
    const char *src;
    int len;
    int pos;
    int line;
    int has_peek;
    token_t peek_tok;
};

lexer_t *lexer_new(const char *src, int len) {
    lexer_t *l = malloc(sizeof(*l));
    l->src = src;
    l->len = len;
    l->pos = 0;
    l->line = 1;
    l->has_peek = 0;
    return l;
}

void lexer_free(lexer_t *l) {
    free(l);
}

static int peek_char(lexer_t *l) {
    if (l->pos >= l->len) return -1;
    return (unsigned char)l->src[l->pos];
}

static int next_char(lexer_t *l) {
    if (l->pos >= l->len) return -1;
    int c = (unsigned char)l->src[l->pos++];
    if (c == '\n') l->line++;
    return c;
}

static void skip_whitespace(lexer_t *l) {
    while (l->pos < l->len) {
        int c = peek_char(l);
        if (c == ' ' || c == '\t' || c == '\r') {
            next_char(l);
        } else if (c == ';') {
            while (l->pos < l->len && peek_char(l) != '\n')
                next_char(l);
        } else {
            break;
        }
    }
}

static int32_t parse_number_str(const char *s, int base) {
    int32_t val = 0;
    while (*s) {
        int d;
        char c = *s++;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
        else break;
        val = val * base + d;
    }
    return val;
}

static token_t make_token(lexer_t *l, token_kind_t kind) {
    token_t t;
    t.kind = kind;
    t.line = l->line;
    t.text[0] = '\0';
    t.number = 0;
    return t;
}

static token_t lex_one(lexer_t *l) {
    skip_whitespace(l);

    if (l->pos >= l->len) {
        return make_token(l, TOK_EOF);
    }

    int line = l->line;
    int c = peek_char(l);

    if (c == '\n') {
        next_char(l);
        token_t t = make_token(l, TOK_NEWLINE);
        t.line = line;
        return t;
    }

    if (c == '#') { next_char(l); return make_token(l, TOK_HASH); }
    if (c == '[') { next_char(l); return make_token(l, TOK_LBRACKET); }
    if (c == ']') { next_char(l); return make_token(l, TOK_RBRACKET); }
    if (c == ',') { next_char(l); return make_token(l, TOK_COMMA); }
    if (c == ':') { next_char(l); return make_token(l, TOK_COLON); }
    if (c == '+') { next_char(l); return make_token(l, TOK_PLUS); }
    if (c == '-') { next_char(l); return make_token(l, TOK_MINUS); }

    if (c == '"') {
        next_char(l);
        token_t t = make_token(l, TOK_STRING);
        t.line = line;
        int i = 0;
        while (l->pos < l->len && peek_char(l) != '"') {
            int ch = next_char(l);
            if (ch == '\\') {
                ch = next_char(l);
                switch (ch) {
                    case 'n': ch = '\n'; break;
                    case 't': ch = '\t'; break;
                    case 'r': ch = '\r'; break;
                    case '0': ch = '\0'; break;
                    default: break;
                }
            }
            if (i < TOK_TEXT_MAX - 1)
                t.text[i++] = (char)ch;
        }
        if (peek_char(l) == '"') next_char(l);
        t.text[i] = '\0';
        return t;
    }

    if (c == '\'') {
        next_char(l);
        token_t t = make_token(l, TOK_NUMBER);
        t.line = line;
        int ch = next_char(l);
        if (ch == '\\') {
            ch = next_char(l);
            switch (ch) {
                case 'n': ch = '\n'; break;
                case 't': ch = '\t'; break;
                case 'r': ch = '\r'; break;
                case '0': ch = '\0'; break;
                default: break;
            }
        }
        t.number = ch;
        if (peek_char(l) == '\'') next_char(l);
        return t;
    }

    if (c == '.') {
        next_char(l);
        token_t t = make_token(l, TOK_DIRECTIVE);
        t.line = line;
        int i = 0;
        while (l->pos < l->len) {
            int ch = peek_char(l);
            if (isalnum(ch) || ch == '_') {
                if (i < TOK_TEXT_MAX - 1)
                    t.text[i++] = (char)tolower(ch);
                next_char(l);
            } else {
                break;
            }
        }
        t.text[i] = '\0';
        return t;
    }

    if (isdigit(c)) {
        token_t t = make_token(l, TOK_NUMBER);
        t.line = line;
        char buf[64];
        int i = 0;
        while (l->pos < l->len && (isalnum(peek_char(l)) || peek_char(l) == '_')) {
            int ch = next_char(l);
            if (ch != '_' && i < 63)
                buf[i++] = (char)ch;
        }
        buf[i] = '\0';
        if (buf[0] == '0' && (buf[1] == 'x' || buf[1] == 'X'))
            t.number = parse_number_str(buf + 2, 16);
        else if (buf[0] == '0' && (buf[1] == 'b' || buf[1] == 'B'))
            t.number = parse_number_str(buf + 2, 2);
        else if (buf[0] == '0' && (buf[1] == 'o' || buf[1] == 'O'))
            t.number = parse_number_str(buf + 2, 8);
        else
            t.number = parse_number_str(buf, 10);
        return t;
    }

    if (isalpha(c) || c == '_' || c == '.') {
        token_t t = make_token(l, TOK_IDENT);
        t.line = line;
        int i = 0;
        while (l->pos < l->len) {
            int ch = peek_char(l);
            if (isalnum(ch) || ch == '_' || ch == '.') {
                if (i < TOK_TEXT_MAX - 1)
                    t.text[i++] = (char)ch;
                next_char(l);
            } else {
                break;
            }
        }
        t.text[i] = '\0';
        return t;
    }

    error_report(l->line, "unexpected character '%c'", c);
    next_char(l);
    return make_token(l, TOK_EOF);
}

token_t lexer_next(lexer_t *l) {
    if (l->has_peek) {
        l->has_peek = 0;
        return l->peek_tok;
    }
    return lex_one(l);
}

token_t lexer_peek(lexer_t *l) {
    if (!l->has_peek) {
        l->peek_tok = lex_one(l);
        l->has_peek = 1;
    }
    return l->peek_tok;
}