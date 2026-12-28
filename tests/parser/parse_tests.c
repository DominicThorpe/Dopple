#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>

#include "parse_tests.h"
#include "../../parser.h"

bool compare_tree(ParseNode* node, ExpectedNode expected[], size_t n, size_t* pos) {
    if (node == NULL || *pos >= n)
        return false;

    const ExpectedNode exp = expected[(*pos)++];
    if (node->node_type != exp.node_type)
        return false;

    switch (node->node_type) {
        case INTEGER_N: return node->traits.int_atom == exp.int_value;
        case FLOAT_N: return node->traits.real_atom == exp.real_value;
        case IDENTIFIER_N: return strcmp(node->traits.identifier, exp.identifier) == 0;

        case FUNCTION_N:
            return strcmp(node->traits.param_name, exp.identifier) == 0
                && compare_tree(node->traits.func_body, expected, n, pos);

        case BINARY_OP_N:
            return node->traits.binary_op == exp.op
                && compare_tree(node->traits.binary_left, expected, n, pos)
                && compare_tree(node->traits.binary_right, expected, n, pos);

        case UNARY_OP_N:
            return node->traits.unary_op == exp.op
                && compare_tree(node->traits.unary_arg, expected, n, pos);

        case ASSIGNMENT_N:
            return strcmp(node->traits.var_name, exp.identifier) == 0
                && compare_tree(node->traits.assignment_expr, expected, n, pos)
                && compare_tree(node->traits.assignment_cont, expected, n, pos);

        case CONDITIONAL_N:
            return compare_tree(node->traits.condition, expected, n, pos)
                && compare_tree(node->traits.true_value, expected, n, pos)
                && compare_tree(node->traits.false_value, expected, n, pos);

        default:
            return false;
    }
}

void test_parser(const char* name, char src[], const ExpectedNode expected[], size_t n, bool should_fail, Results* results) {
    fflush(NULL);

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        results->fail++;
        return;
    }

    if (pid == 0) {
        SymbolTable* symbols = init_symbol_table(-1);
        ParseArena* arena = init_arena(0);

        TokenList* tokens = tokenise_string(src);
        ParseNode* tree = parse(tokens, symbols, arena);

        if (tokens->pos != tokens->length - 1) {
            fprintf(stderr, "Expected EOF, got %d\n", tokens->elems[tokens->length].token_type);
            exit(EXIT_FAILURE);
        }

        // Ensure that the entire program was consumed
        if (tokens->pos >= tokens->length ||
            peek_token(*tokens, 1).token_type != EOP) {
            exit(2);
        }

        if (should_fail)
            exit(EXIT_SUCCESS);

        size_t pos = 0;
        bool success = compare_tree(tree, expected, n, &pos) && pos == n;

        free_arena(arena);
        exit(success ? EXIT_SUCCESS : 2);
    }

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        results->fail++;
        return;
    }

    bool success = false;
    if (WIFEXITED(status)) {
        int code = WEXITSTATUS(status);
        success = should_fail ? (code == 1 || code == 255) : (code == 0);
    }

    if (success) {
        printf("[%s] " GREEN "PASS" RESET "\n", name);
        results->pass++;
    } else {
        printf("[%s] " RED "FAIL" RESET "\n", name);
        results->fail++;
    }
}


void run_parser_tests(Results* results) {
    // Literals

    TEST_PARSER("Integer literal", "42", INT(42));
    TEST_PARSER("Real literal", "3.5", REAL(3.5));
    TEST_PARSER("Zero", "0", INT(0));

    // Arithmetic operators

    TEST_PARSER("Addition", "1 + 2", BIN(ADD_PO), INT(1), INT(2));
    TEST_PARSER("Subtraction", "5 - 3", BIN(SUB_PO), INT(5), INT(3));
    TEST_PARSER("Multiplication", "2 * 3", BIN(MUL_PO), INT(2), INT(3));
    TEST_PARSER("Division", "10 / 2", BIN(DIV_PO), INT(10), INT(2));
    TEST_PARSER("Modulo", "10 % 3", BIN(MOD_PO), INT(10), INT(3));
    TEST_PARSER("Exponentiation", "2 ** 3", BIN(POWER_PO), INT(2), INT(3));

    // Comparison operators

    TEST_PARSER("Equality", "1 == 2", BIN(EQ_PO), INT(1), INT(2));
    TEST_PARSER("Inequality", "1 != 2", BIN(NEQ_PO), INT(1), INT(2));
    TEST_PARSER("Greater than", "1 > 2", BIN(GT_PO), INT(1), INT(2));
    TEST_PARSER("Less than", "1 < 2", BIN(LT_PO), INT(1), INT(2));
    TEST_PARSER("Greater than or equal", "1 >= 2", BIN(GTE_PO), INT(1), INT(2));
    TEST_PARSER("Less than or equal", "1 <= 2", BIN(LTE_PO), INT(1), INT(2));

    // Precedence and associativity

    TEST_PARSER("Multiplication precedence", "1 + 2 * 3",
        BIN(ADD_PO), INT(1), BIN(MUL_PO), INT(2), INT(3)
    );

    TEST_PARSER("Parenthesised precedence", "(1 + 2) * 3",
        BIN(MUL_PO), BIN(ADD_PO), INT(1), INT(2), INT(3)
    );

    TEST_PARSER("Subtraction associativity", "10 - 5 - 2",
        BIN(SUB_PO), BIN(SUB_PO), INT(10), INT(5), INT(2)
    );

    TEST_PARSER("Division associativity", "8 / 4 / 2",
        BIN(DIV_PO), BIN(DIV_PO), INT(8), INT(4), INT(2)
    );

    TEST_PARSER("Exponentiation associativity", "2 ** 3 ** 4",
        BIN(POWER_PO), INT(2), BIN(POWER_PO), INT(3), INT(4)
    );

    TEST_PARSER("Comparison precedence", "1 + 2 > 3 * 4",
        BIN(GT_PO), BIN(ADD_PO), INT(1), INT(2), BIN(MUL_PO), INT(3), INT(4)
    );

    TEST_PARSER("Logical precedence", "1 < 2 or 3 < 4 and 5 < 6",
        BIN(OR_PO), BIN(LT_PO), INT(1), INT(2),
        BIN(AND_PO), BIN(LT_PO), INT(3), INT(4), BIN(LT_PO), INT(5), INT(6)
    );

    TEST_PARSER("Nested parentheses", "(((5)))", INT(5));

    // Unary operators

    TEST_PARSER("Negation", "-5", UN(SUB_PO), INT(5));
    TEST_PARSER("Positivity", "+5", UN(ADD_PO), INT(5));
    TEST_PARSER("Double negation", "- -5", UN(SUB_PO), UN(SUB_PO), INT(5));

    TEST_PARSER("Parenthesised negation", "-(1 + 2)",
        UN(SUB_PO), BIN(ADD_PO), INT(1), INT(2)
    );

    TEST_PARSER("Logical negation", "not (1 == 2)",
        UN(NOT_PO), BIN(EQ_PO), INT(1), INT(2)
    );

    // Variable declarations

    TEST_PARSER("Integer declaration", "let x :: int = 5 . x", LET("x"), INT(5), ID("x"));
    TEST_PARSER("Real declaration", "let x :: real = 2.5 . x", LET("x"), REAL(2.5), ID("x"));

    TEST_PARSER("Expression declaration", "let x :: int = 1 + 2 . x",
        LET("x"), BIN(ADD_PO), INT(1), INT(2), ID("x")
    );

    TEST_PARSER("Nested declarations", "let x :: int = 5 . let y :: int = 10 . x + y",
        LET("x"), INT(5), LET("y"), INT(10), BIN(ADD_PO), ID("x"), ID("y")
    );

    TEST_PARSER("Variable shadowing", "let x :: int = 5 . let x :: int = 10 . x",
        LET("x"), INT(5), LET("x"), INT(10), ID("x")
    );

    // Conditional expressions

    TEST_PARSER("Simple conditional", "if 1 < 2 then 3 else 4",
        IF, BIN(LT_PO), INT(1), INT(2), INT(3), INT(4)
    );

    TEST_PARSER("Conditional expressions", "if 1 < 2 then 3 + 4 else 5 * 6",
        IF, BIN(LT_PO), INT(1), INT(2),
        BIN(ADD_PO), INT(3), INT(4), BIN(MUL_PO), INT(5), INT(6)
    );

    TEST_PARSER("Nested conditional", "if 1 < 2 then if 3 < 4 then 5 else 6 else 7",
        IF, BIN(LT_PO), INT(1), INT(2),
        IF, BIN(LT_PO), INT(3), INT(4), INT(5), INT(6), INT(7)
    );

    // Function declarations and applications

    TEST_PARSER("Identity function", "let f :: int x -> int = x . f 5",
        LET("f"), FUNC("x"), ID("x"), APPLY, ID("f"), INT(5)
    );

    TEST_PARSER("Square function", "let f :: int x -> int = x * x . f 5",
        LET("f"), FUNC("x"), BIN(MUL_PO), ID("x"), ID("x"), APPLY, ID("f"), INT(5)
    );

    TEST_PARSER("Curried function", "let f :: int x -> int y -> int = x + y . f 2 3",
        LET("f"), FUNC("x"), FUNC("y"), BIN(ADD_PO), ID("x"), ID("y"),
        APPLY, APPLY, ID("f"), INT(2), INT(3)
    );

    TEST_PARSER("Application precedence", "let f :: int x -> int = x . f 2 + 3",
        LET("f"), FUNC("x"), ID("x"), BIN(ADD_PO), APPLY, ID("f"), INT(2), INT(3)
    );

    TEST_PARSER("Expression argument", "let f :: int x -> int = x . f (2 + 3)",
        LET("f"), FUNC("x"), ID("x"), APPLY, ID("f"), BIN(ADD_PO), INT(2), INT(3)
    );

    TEST_PARSER("Nested application", "let f :: int x -> int = x . f (f 5)",
        LET("f"), FUNC("x"), ID("x"), APPLY, ID("f"), APPLY, ID("f"), INT(5)
    );

    // Recursive functions

    TEST_PARSER("Recursive factorial",
        "let f :: int n -> int = if n == 0 then 1 else n * f (n - 1) . f 5",
        LET("f"), FUNC("n"), IF, BIN(EQ_PO), ID("n"), INT(0), INT(1),
        BIN(MUL_PO), ID("n"), APPLY, ID("f"), BIN(SUB_PO), ID("n"), INT(1),
        APPLY, ID("f"), INT(5)
    );

    TEST_PARSER("Recursive Fibonacci",
        "let f :: int n -> int = if n <= 1 then n else f (n - 1) + f (n - 2) . f 10",
        LET("f"), FUNC("n"), IF, BIN(LTE_PO), ID("n"), INT(1), ID("n"),
        BIN(ADD_PO),
        APPLY, ID("f"), BIN(SUB_PO), ID("n"), INT(1),
        APPLY, ID("f"), BIN(SUB_PO), ID("n"), INT(2),
        APPLY, ID("f"), INT(10)
    );

    // Invalid syntax

    TEST_INVALID("Empty expression", "");
    TEST_INVALID("Missing right operand", "5 +");
    TEST_INVALID("Unclosed parentheses", "(5 + 2");
    TEST_INVALID("Unopened parentheses", "5 + 2)");
    TEST_INVALID("Missing assignment value", "let x :: int = . x");
    TEST_INVALID("Missing continuation", "let x :: int = 5 .");
    TEST_INVALID("Missing assignment operator", "let x :: int 5 . x");
    TEST_INVALID("Missing else branch", "if 1 < 2 then 3");
    TEST_INVALID("Missing then branch", "if 1 < 2 then else 3");
    TEST_INVALID("Missing type", "let x :: = 5 . x");
    TEST_INVALID("Unknown type", "let x :: unknown = 5 . x");

    // Invalid types

    TEST_INVALID("Incorrect integer assignment", "let x :: int = 3.5 . x");
    TEST_INVALID("Incorrect real assignment", "let x :: real = 5 . x");
    TEST_INVALID("Incorrect function return type", "let f :: int x -> int = 3.5 . f 2");
    TEST_INVALID("Incorrect function argument type", "let f :: int x -> int = x . f 2.5");
    TEST_INVALID("Application of non-function", "5 10");
    TEST_INVALID("Excess function arguments", "let f :: int x -> int = x . f 1 2");
    TEST_INVALID("Incompatible conditional branches", "if 1 < 2 then 5 else 2.5");

    // Lexical scoping

    TEST_INVALID("Undefined variable", "x");
    TEST_INVALID("Undefined function", "f 5");
    TEST_INVALID("Undefined variable in expression", "let x :: int = 5 . x + y");
    TEST_INVALID("Variable escaping scope", "(let x :: int = 5 . x) + x");
    TEST_INVALID("Parameter escaping scope", "let f :: int x -> int = x . x");
    TEST_INVALID("Local variable escaping scope", "let f :: int n -> int = let local :: int = n . local . local");
    TEST_INVALID("Recursive variable declaration", "let x :: int = x + 1 . x");
    TEST_INVALID("Forward reference", "let x :: int = y . let y :: int = 5 . x");

    // Function-valued declarations

    TEST_PARSER("Named partial application",
        "let f :: int a -> int b -> int = a + b . "
        "let g :: int _ -> int = f 10 . g 5",
        LET("f"), FUNC("a"), FUNC("b"), BIN(ADD_PO), ID("a"), ID("b"),
        LET("g"), APPLY, ID("f"), INT(10),
        APPLY, ID("g"), INT(5)
    );

    TEST_PARSER("Function alias",
        "let f :: int x -> int = x . "
        "let g :: int _ -> int = f . g 5",
        LET("f"), FUNC("x"), ID("x"),
        LET("g"), ID("f"),
        APPLY, ID("g"), INT(5)
    );

    TEST_PARSER("Successive partial applications",
        "let f :: int a -> int b -> int c -> int = a + b + c . "
        "let g :: int _ -> int _ -> int = f 10 . "
        "let h :: int _ -> int = g 20 . h 30",
        LET("f"), FUNC("a"), FUNC("b"), FUNC("c"),
        BIN(ADD_PO), BIN(ADD_PO), ID("a"), ID("b"), ID("c"),
        LET("g"), APPLY, ID("f"), INT(10),
        LET("h"), APPLY, ID("g"), INT(20),
        APPLY, ID("h"), INT(30)
    );

    TEST_PARSER("Function returning a closure",
        "let f :: int a -> int b -> int = a + b . "
        "let g :: int x -> int _ -> int = f x . g 2 3",
        LET("f"), FUNC("a"), FUNC("b"), BIN(ADD_PO), ID("a"), ID("b"),
        LET("g"), FUNC("x"), APPLY, ID("f"), ID("x"),
        APPLY, APPLY, ID("g"), INT(2), INT(3)
    );

    TEST_PARSER("Conditional function selection",
        "let f :: int x -> int = x . "
        "let g :: int x -> int = x + 1 . "
        "let h :: int _ -> int = if 1 then f else g . h 5",
        LET("f"), FUNC("x"), ID("x"),
        LET("g"), FUNC("x"), BIN(ADD_PO), ID("x"), INT(1),
        LET("h"), IF, INT(1), ID("f"), ID("g"),
        APPLY, ID("h"), INT(5)
    );

    // Invalid function-valued declarations

    TEST_INVALID("Non-function assigned to function",
        "let f :: int _ -> int = 5 . f 2"
    );

    TEST_INVALID("Function assigned to non-function",
        "let f :: int x -> int = x . "
        "let g :: int = f . g"
    );

    TEST_INVALID("Incorrect partial parameter type",
        "let f :: int a -> int b -> int = a + b . "
        "let g :: real _ -> int = f 10 . g 5.0"
    );

    TEST_INVALID("Incorrect partial return type",
        "let f :: int a -> int b -> int = a + b . "
        "let g :: int _ -> real = f 10 . g 5"
    );

    TEST_INVALID("Incorrect partial arity",
        "let f :: int a -> int b -> int = a + b . "
        "let g :: int _ -> int _ -> int = f 10 . g 2 3"
    );

    TEST_INVALID("Fully applied function assigned to function",
        "let f :: int x -> int = x . "
        "let g :: int _ -> int = f 5 . g 2"
    );

    TEST_INVALID("Incorrect argument to partial application",
        "let f :: int a -> int b -> int = a + b . "
        "let g :: int _ -> int = f 2.5 . g 5"
    );

    TEST_INVALID("Incorrect argument to partial closure",
        "let f :: int a -> int b -> int = a + b . "
        "let g :: int _ -> int = f 10 . g 2.5"
    );

    TEST_INVALID("Recursive function alias without existing binding",
        "let f :: int _ -> int = f . f 5"
    );

    TEST_INVALID("Partial application escaping scope",
        "(let f :: int a -> int b -> int = a + b . "
        "let g :: int _ -> int = f 10 . g 5) + g 5"
    );

    TEST_INVALID("Incompatible conditional function types",
        "let f :: int x -> int = x . "
        "let g :: real x -> real = x . "
        "let h :: int _ -> int = if 1 then f else g . h 5"
    );
}
