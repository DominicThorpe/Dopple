#include "../../parser.h"
#include "../utils.h"

#include <stdint.h>

#define INT(v)   { .node_type = INTEGER_N, .int_value = (v) }
#define FUNC(v)  { .node_type = FUNCTION_N, .identifier = (v) }
#define REAL(v)  { .node_type = FLOAT_N, .real_value = (v) }
#define ID(v)    { .node_type = IDENTIFIER_N, .identifier = (v) }
#define BIN(v)   { .node_type = BINARY_OP_N, .op = (v) }
#define UN(v)    { .node_type = UNARY_OP_N, .op = (v) }
#define LET(v)   { .node_type = ASSIGNMENT_N, .identifier = (v) }
#define IF       { .node_type = CONDITIONAL_N }
#define APPLY    BIN(APPLY_PO)

#define TEST_PARSER(name, src, ...)                     \
    do {                                                \
        ExpectedNode expected[] = { __VA_ARGS__ };      \
        test_parser(                                    \
            name, src, expected,                        \
            sizeof(expected) / sizeof(expected[0]),     \
            false, results                              \
        );                                              \
    } while (0)

#define TEST_INVALID(name, src) test_parser(name, src, NULL, 0, true, results)

typedef struct {
    ParserTypes node_type;
    ParserOperation op;
    int64_t int_value;
    double real_value;
    const char* identifier;
} ExpectedNode;

void run_parser_tests(Results* results);
