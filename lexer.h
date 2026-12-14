#ifndef LEXER_H
#define LEXER_H

#include <stdint.h>
#include <stdio.h>

typedef enum {
    IDENTIFIER,
    LET_KEYWORD,
    IF_KEYWORD,
    THEN_KEYWORD,
    ELSE_KEYWORD,
    NOT_KEYWORD,
    AND_KEYWORD,
    OR_KEYWORD,
    OPEN_BRACKET,
    CLOSE_BRACKET,
    OPEN_SQUARE,
    CLOSE_SQUARE,
    COLON,
    RIGHT_ARROW,
    EQUALS,
    DOUBLE_EQUALS,
    NOT_EQUALS,
    LESS,
    LEQ,
    GREATER,
    GEQ,
    PLUS,
    MINUS,
    STAR,
    DOUBLE_STAR,
    SLASH,
    DOLLAR,
    APOSTROPHE,
    COMMA,
    STOP
} TokenType;

typedef struct {
    uint32_t line;
    uint32_t col;
    uint32_t length;
    char* repr;
    TokenType token_type;
} Token;

typedef struct {
    uint64_t buffer_size;
    uint64_t length;
    uint64_t pos;
    Token* elems;
} TokenList;

TokenList* new_token_list(int64_t token);
void add_token(TokenList* tokens, Token token);
Token pop_token(TokenList* tokens);
Token peek_token(TokenList tokens, uint64_t n);
TokenList* tokenise(FILE* file);

#endif