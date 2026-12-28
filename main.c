#include "lexer.h"
#include "parser.h"
#include "types.h"
#include "interpreter.h"

#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

int main(int argc, char *argv[]) {
    if (argc <= 1) {
        fprintf(stderr, "Expected 1 positional argument: filename!\n");
        exit(-1);
    }

    // Open the file for compilation
    char* filename = argv[1];
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        fprintf(stderr, "Could not open file %s\n", filename);
        exit(-1);
    }

    SymbolTable* symbols = init_symbol_table(-1);
    TokenList* tokens = tokenise_file(file);

    ParseArena* arena = init_arena(0);
    ParseNode* node = parse(tokens, symbols, arena);
    if (tokens->pos != tokens->length - 1) {
        fprintf(stderr, "Expected EOF, got %d\n", tokens->elems[tokens->length].token_type);
        exit(EXIT_FAILURE);
    }

    print_parse_tree(*node, 0);
    free_tokens(tokens);
    printf("Finished parsing\n");

    clear_table(symbols);
    printf("Finished clearning\n");

    symbols = init_symbol_table(-1);
    assert(symbolTable.length == 0);
    
    printf("Starting\n");
    Value result = interpret(node, symbols);
    printf("Finished\n");

    fclose(file);
    free_arena(arena);

    switch (result.type) {
        case INT_V:
            printf("%lld\n", result.state.int_v);
            break;
        
        case REAL_V:
            printf("%lf\n", result.state.real_v);
            break;

        case FUNC_V:
            printf("%s\n", get_type_str(result.state.func_v.body->type));
            print_parse_tree(*result.state.func_v.body, 0);
            break;
        
        default:
            printf("Could not print type %d\n", result.type);
    }

    return EXIT_SUCCESS;
}
