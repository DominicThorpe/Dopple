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

    init_symbol_table(-1);
    TokenList* tokens = tokenise_file(file);
    ParseNode* node = parse(tokens);

    // Clear and reset the symbol table before interpreting the result
    clear_table();
    init_symbol_table(-1);
    assert(symbolTable.length == 0);
    Value result = interpret(node);

    fclose(file);
    // print_parse_tree(*node, 0);

    assert(tokens->pos == tokens->length - 1);

    if (result.type == INT_V)
        printf("%lld\n", result.state.int_v);
    else
        printf("%lf\n", result.state.real_v);

    return EXIT_SUCCESS;
}
