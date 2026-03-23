// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#ifndef LEXER_H
#define LEXER_H

#include <stdint.h>

typedef enum {
    TOK_EOF = 0,
    TOK_NEWLINE,
    TOK_IDENT,       // identifier, mnemonic, register, label ref, condition code
    TOK_DIRECTIVE,   // .something — text field holds name without the dot
    TOK_NUMBER,      // integer literal — number field holds value
    TOK_STRING,      // "..." — text field holds content without quotes
    TOK_HASH,        // #
    TOK_LBRACKET,    // [
    TOK_RBRACKET,    // ]
    TOK_COMMA,       // ,
    TOK_COLON,       // :
    TOK_PLUS,        // +
    TOK_MINUS,       // -
} token_kind_t;

#define TOK_TEXT_MAX 128

typedef struct {
    token_kind_t kind;
    int line;
    char text[TOK_TEXT_MAX];
    int32_t number;
} token_t;

typedef struct lexer_s lexer_t;

lexer_t *lexer_new(const char *src, int len);
void lexer_free(lexer_t *l);
token_t lexer_next(lexer_t *l);
token_t lexer_peek(lexer_t *l);

#endif