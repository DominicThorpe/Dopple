#include "lexer.h"
#include "parser.h"
#include "types.h"

#include <stdlib.h>
#include <stdio.h>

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
    TokenList* tokens = tokenise(file);
    ParseNode* node = parse(tokens);
    printf("Here 1\n");

    fclose(file);
    print_parse_tree(*node, 0);

    return 1;
}
