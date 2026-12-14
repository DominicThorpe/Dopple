#include "lexer.h"

#include <stdlib.h>
#include <stdio.h>

#define DEFAULT_TOKEN_LIST_LENGTH 1024

TokenList* new_token_list(int64_t buffer_length) {
    const uint64_t BUFFER_LENGTH = buffer_length < 1 ? DEFAULT_TOKEN_LIST_LENGTH : (uint64_t) buffer_length;
    printf("Allocating %d\n", BUFFER_LENGTH);
    Token* buffer = (Token*) malloc(sizeof(Token) * BUFFER_LENGTH);

    TokenList* token_list = (TokenList*) malloc(sizeof(TokenList));
    token_list->pos = 0;
    token_list->length = 0;
    token_list->buffer_size = BUFFER_LENGTH;
    token_list->elems = buffer;

    if (token_list->elems == NULL) {
        fprintf(stderr, "Could not allocate token buffer of size %ld!\n", token_list->buffer_size);
        exit(-1);
    }

    return token_list;
}

void add_token(TokenList* tokens, Token token) {
    if (tokens->length + 1 >= tokens->buffer_size) {
        tokens->elems = (Token*) realloc(tokens->elems, sizeof(Token) * tokens->buffer_size * 2);
        tokens->buffer_size *= 2;
    }

    if (tokens->elems == NULL) {
        fprintf(stderr, "Could not allocate token buffer of size %ld!\n", tokens->buffer_size);
        exit(-1);
    }

    tokens->elems[tokens->length] = token;
    tokens->length++;
}

Token pop_token(TokenList* tokens) {
    if (tokens->pos + 1 >= tokens->buffer_size) {
        fprintf(stderr, "Could not get element %d from a token buffer of length %d!\n", tokens->pos + 1, tokens->buffer_size);
        exit(-1);
    }

    tokens->pos++;
    return tokens->elems[tokens->pos];
}

Token peek_token(TokenList tokens, uint64_t n) {
    if (tokens.pos + n >= tokens.buffer_size) {
        fprintf(stderr, "Could not get element %d from a token buffer of length %d!\n", tokens.pos + n, tokens.buffer_size);
        exit(-1);
    }

    return tokens.elems[tokens.pos + n];
}
