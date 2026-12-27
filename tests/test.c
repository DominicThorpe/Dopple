#include "lexer/lex_tests.h"
#include "parser/parse_tests.h"
#include "interpreter/interpreter_tests.h"
#include "utils.h"

#include <stdlib.h>

int main() {
    Results* results = calloc(1, sizeof(Results));
    run_lexer_tests(results);
    run_parser_tests(results);
    run_interpreter_tests(results);

    printf(GREEN "Passed: %u\n", results->pass);
    printf(RED "Failed: %u\n" RESET, results->fail);
    printf("Total:  %u\n", results->pass + results->fail);
    free(results);
    
    return 0;
}
