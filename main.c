#include "lexer.h"

#include <stdio.h>

int main() {
    TokenList* tokens = new_token_list(-1);
    printf("Buffer size: %ld, pos: %ld\n", tokens->buffer_size, tokens->pos);

    Token token = { 0, 0, 6, "token\0", IDENTIFIER };
    add_token(tokens, token);
    printf("Buffer size: %ld, pos: %ld\n", tokens->buffer_size, tokens->pos);

    Token _ = pop_token(tokens);
    printf("Buffer size: %ld, pos: %ld\n", tokens->buffer_size, tokens->pos);

    for (size_t i = 0; i < 2000; i++) {
        add_token(tokens, token);
    }
    
    printf("Buffer size: %ld, pos: %ld\n", tokens->buffer_size, tokens->pos);

    return 1;
}
