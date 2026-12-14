#include "lexer.h"

#include <stdlib.h>
#include <stdio.h>

/**
 * @brief Defines the default number of tokens that can be held by a `TokenList` before any resizing.
 */
#define DEFAULT_TOKEN_LIST_LENGTH 1024

/**
 * @brief Creates a new token list (a dynamically-sized array) and returns a pointer to it.
 * 
 * @param buffer_length The initial size of the buffer in tokens it can hold, doubles when full. Enter -1 for a default buffer
 * size defined as 1024 (or DEFAULT_TOKEN_LIST_LENGTH)
 * 
 * @return TokenList* A pointer to the new token list.
 * 
 * @warning Will fail and exit program if the array cannot be allocated.
 * @related DEFAULT_TOKEN_LIST_LENGTH
 */
TokenList* new_token_list(int64_t buffer_length) {
    // Allocate memory for the tokens, defaulting to DEFAULT_TOKEN_LIST_LENGTH if necessary
    const uint64_t BUFFER_LENGTH = buffer_length < 1 ? DEFAULT_TOKEN_LIST_LENGTH : (uint64_t) buffer_length;
    Token* buffer = (Token*) malloc(sizeof(Token) * BUFFER_LENGTH);

    // Create the token list and initialise it
    TokenList* token_list = (TokenList*) malloc(sizeof(TokenList));
    token_list->pos = 0;
    token_list->length = 0;
    token_list->buffer_size = BUFFER_LENGTH;
    token_list->elems = buffer;

    // Check allocation was healthy
    if (token_list->elems == NULL) {
        fprintf(stderr, "Could not allocate token buffer of size %ld!\n", token_list->buffer_size);
        exit(-1);
    }

    return token_list;
}

/**
 * @brief Adds the given token to the token list and resizes the array if necessary by doubling the length.
 * 
 * @param tokens A `TokenList` of the tokens that have already been tokenised, passed by reference.
 * @param token The token to be added to the list.
 * 
 * @warning Will fail and exit the program if the array requires resizing but memory reallocation fails.
 * @related TokenList
 */
void add_token(TokenList* tokens, Token token) {
    // Resize the list if necessary by doubling capacity
    if (tokens->length + 1 >= tokens->buffer_size) {
        tokens->elems = (Token*) realloc(tokens->elems, sizeof(Token) * tokens->buffer_size * 2);
        tokens->buffer_size *= 2;
    }

    if (tokens->elems == NULL) {
        fprintf(stderr, "Could not allocate token buffer of size %ld!\n", tokens->buffer_size);
        exit(-1);
    }

    // Add the token
    tokens->elems[tokens->length] = token;
    tokens->length++;
}

/**
 * @brief Returns the next element in the queue and increments the internal counter to the next position. 
 * 
 * @param tokens The tokens list to pop from.
 * @return Token The token in the queue.
 * 
 * @warning Will fail and exit the program if there is no next token.
 */
Token pop_token(TokenList* tokens) {
    // Check next token exists
    if (tokens->pos + 1 >= tokens->buffer_size) {
        fprintf(stderr, "Could not get element %d from a token buffer of length %d!\n", tokens->pos + 1, tokens->buffer_size);
        exit(-1);
    }

    // Increment counter and return next token
    tokens->pos++;
    return tokens->elems[tokens->pos];
}

/**
 * @brief Gets the nth next token without changing the internal queue counter.
 * 
 * @param tokens The list of tokens to get the token from
 * @param n The position to get the token from (must be positive), 0 returns current token
 * @return Token The token at that position in the queue
 * 
 * @warning Will fail and exit the program if there is no token at that position.
 */
Token peek_token(TokenList tokens, uint64_t n) {
    if (tokens.pos + n >= tokens.buffer_size) {
        fprintf(stderr, "Could not get element %d from a token buffer of length %d!\n", tokens.pos + n, tokens.buffer_size);
        exit(-1);
    }

    return tokens.elems[tokens.pos + n];
}
