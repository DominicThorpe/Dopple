#ifndef LEXER_H
#define LEXER_H

#include <stdint.h>
#include <stdio.h>

/**
 * @brief Enumerates all the various types of token currently expected in the language.
 */
typedef enum : int {
    IDENTIFIER,
    INTEGER,
    REAL,
    HYPERDUAL,
    CHARACTER,
    STRING,
    DIF_KEYWORD,
    NDIF_KEYWORD,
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
    DOUBLE_COLON,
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
    PERCENT,
    APOSTROPHE,
    COMMA,
    STOP,
    EOP,

    INVALID    = -1,
    INCOMPLETE = -2
} TokenType;

/**
 * @brief Encodes positional information about each token and its type.
 * @related TokenType
 */
typedef struct {
    uint32_t line;
    uint32_t col;
    uint32_t length;
    char* repr;
    TokenType token_type;
} Token;

/**
 * @brief A dynamically-sized vector of tokens used during tokenisations which can also function as a queue.
 */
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
Token new_token(uint32_t line, uint32_t col, char* repr, TokenType t);
void print_tokens(TokenList tokens);
TokenList* tokenise_file(void* file);
TokenList* tokenise_string(const char* str);
void free_tokens(TokenList* tokens);

#endif