#include <stdlib.h>

#include "lex_tests.h"
#include "../../lexer.h"

void test(char name[], char src[], TokenType expected[], size_t n, Results* results) {
    TokenList* tokens = tokenise_string(src);
    if (n != tokens->length)
        printf("[%s]" RED " FAIL expected %llu tokens, got %llu" RESET "\n", name, n, tokens->length);

    for (size_t i = 0; i < tokens->length; i++) {
        if (tokens->elems[i].token_type != expected[i]) {
            printf(
                "[%s]" RED " FAIL - Token %03llu type = %02u, target %02u" RESET "\n", 
                name, i, tokens->elems[i].token_type, expected[i]
            );
            results->fail++;
            return;
        }
    }

    // Clean up tokens
    for (size_t i = 0; i < tokens->length; i++)
        free(tokens->elems[i].repr);

    free(tokens->elems);
    free(tokens);

    printf("[%s]" GREEN " PASS" RESET "\n", name);
    results->pass++;
}


void run_lexer_tests(Results* results) {
    // Operators

    TEST("Arithmetic operators", "+ - * ** / %", PLUS, MINUS, STAR, DOUBLE_STAR, SLASH, PERCENT);
    TEST("Comparison operators", "= == != > < >= <=",
        EQUALS, DOUBLE_EQUALS, NOT_EQUALS, GREATER, LESS, GEQ, LEQ
    );

    TEST("Type operators", ": :: ->", COLON, DOUBLE_COLON, RIGHT_ARROW);
    TEST("Logical operators", "and or not", AND_KEYWORD, OR_KEYWORD, NOT_KEYWORD);
    TEST("Differentiation operators", "' ''", APOSTROPHE, APOSTROPHE, APOSTROPHE);

    // Keywords

    TEST("Declaration keywords", "let dif ndif", LET_KEYWORD, DIF_KEYWORD, NDIF_KEYWORD);
    TEST("Conditional keywords", "if then else", IF_KEYWORD, THEN_KEYWORD, ELSE_KEYWORD);
    TEST("Keyword prefixes", "letter iffy thenable elsewhere", IDENTIFIER, IDENTIFIER, IDENTIFIER, IDENTIFIER);
    TEST("Keyword suffixes", "let1 if2 dif3 ndif4", IDENTIFIER, IDENTIFIER, IDENTIFIER, IDENTIFIER);

    // Identifiers

    TEST("Simple identifiers", "x y z", IDENTIFIER, IDENTIFIER, IDENTIFIER);
    TEST("Alphanumeric identifiers", "x1 abc123 field7", IDENTIFIER, IDENTIFIER, IDENTIFIER);
    TEST("Underscore identifiers", "_x my_var __internal", IDENTIFIER, IDENTIFIER, IDENTIFIER);
    TEST("Long identifier", "abcdefghijklmnopqrstuvwxyz", IDENTIFIER);

    // Numeric literals

    TEST("Integers", "0 1 42 123456789", INTEGER, INTEGER, INTEGER, INTEGER);
    TEST("Large integer", "9223372036854775807", INTEGER);
    TEST("Real numbers", "0.0 1.5 3.14159 0.0001", REAL, REAL, REAL, REAL);
    TEST("Leading decimal point", ".5 .75", REAL, REAL);
    TEST("Mixed numeric literals", "1 2.5 3 4.5", INTEGER, REAL, INTEGER, REAL);
    TEST("Negative numbers", "-5 -2.5", MINUS, INTEGER, MINUS, REAL);
    TEST("Positive numbers", "+5 +2.5", PLUS, INTEGER, PLUS, REAL);

    // Delimiters
    TEST("Parentheses", "( )", OPEN_BRACKET, CLOSE_BRACKET);
    TEST("Square brackets", "[ ]", OPEN_SQUARE, CLOSE_SQUARE);
    TEST("Delimiters", ", .", COMMA, STOP);
    TEST("Empty array", "[]", OPEN_SQUARE, CLOSE_SQUARE);

    TEST("Nested brackets", "(([1]))",
        OPEN_BRACKET, OPEN_BRACKET, OPEN_SQUARE, INTEGER, CLOSE_SQUARE, CLOSE_BRACKET, CLOSE_BRACKET
    );

    TEST("Array literal", "[1,2,3]",
        OPEN_SQUARE, INTEGER, COMMA, INTEGER, COMMA, INTEGER, CLOSE_SQUARE
    );

    // Maximal munch checks

    TEST("Adjacent arithmetic operators", "1+2*3-4/5",
        INTEGER, PLUS, INTEGER, STAR, INTEGER, MINUS, INTEGER, SLASH, INTEGER
    );

    TEST("Adjacent comparison operators", "x>=5", IDENTIFIER, GEQ, INTEGER);
    TEST("Adjacent exponentiation", "2**3", INTEGER, DOUBLE_STAR, INTEGER);
    TEST("Adjacent assignment operators", "x::int=5", IDENTIFIER, DOUBLE_COLON, IDENTIFIER, EQUALS, INTEGER);
    TEST("Adjacent function type operators", "int->real", IDENTIFIER, RIGHT_ARROW, IDENTIFIER);
    TEST("Adjacent real literals and operators", "1.5+2.5", REAL, PLUS, REAL);
    TEST("Consecutive operators", "5*-2", INTEGER, STAR, MINUS, INTEGER);

    TEST("Adjacent differentiation", "f''[0]",
        IDENTIFIER, APOSTROPHE, APOSTROPHE, OPEN_SQUARE, INTEGER, CLOSE_SQUARE
    );

    TEST("Adjacent parentheses", "f(5)", IDENTIFIER, OPEN_BRACKET, INTEGER, CLOSE_BRACKET);

    // Whitespace tests

    TokenType empty[] = { EOP };
    test("Empty input", "", empty, 1, results);
    test("Whitespace only", " \n\t\r ", empty, 1, results);
    TEST("Leading whitespace", "   x", IDENTIFIER);
    TEST("Trailing whitespace", "x   ", IDENTIFIER);
    TEST("Multiple spaces", "x    y    z", IDENTIFIER, IDENTIFIER, IDENTIFIER);
    TEST("Newlines", "x\ny\nz", IDENTIFIER, IDENTIFIER, IDENTIFIER);
    TEST("Tabs", "x\ty\tz", IDENTIFIER, IDENTIFIER, IDENTIFIER);
    TEST("Windows line endings", "x\r\ny\r\nz", IDENTIFIER, IDENTIFIER, IDENTIFIER);

    // End of file

    TEST("Integer at EOF", "42", INTEGER);
    TEST("Real at EOF", "3.14", REAL);
    TEST("Keyword at EOF", "let", LET_KEYWORD);
    TEST("Stop at EOF", ".", STOP);
    TEST("Trailing newline", "42\n", INTEGER);

    // Short programs

    TEST("Arithmetic expression",
        "5 + 3 * (2 - 1)",
        INTEGER, PLUS, INTEGER, STAR,
        OPEN_BRACKET, INTEGER, MINUS,
        INTEGER, CLOSE_BRACKET
    );

    TEST("Variable declaration",
        "let x :: int = 5 . x",
        LET_KEYWORD, IDENTIFIER, DOUBLE_COLON,
        IDENTIFIER, EQUALS, INTEGER,
        STOP, IDENTIFIER
    );

    TEST("Nested variable declarations",
        "let x :: int = 5 . let y :: int = 2 . x + y",
        LET_KEYWORD, IDENTIFIER, DOUBLE_COLON,
        IDENTIFIER, EQUALS, INTEGER, STOP,
        LET_KEYWORD, IDENTIFIER, DOUBLE_COLON,
        IDENTIFIER, EQUALS, INTEGER, STOP,
        IDENTIFIER, PLUS, IDENTIFIER
    );

    TEST("Conditional expression",
        "if x > 5 then 1 else 0",
        IF_KEYWORD, IDENTIFIER, GREATER, INTEGER,
        THEN_KEYWORD, INTEGER,
        ELSE_KEYWORD, INTEGER
    );

    TEST("Function declaration",
        "let f :: int x -> int = x * x . f 5",
        LET_KEYWORD, IDENTIFIER, DOUBLE_COLON,
        IDENTIFIER, IDENTIFIER, RIGHT_ARROW,
        IDENTIFIER, EQUALS,
        IDENTIFIER, STAR, IDENTIFIER,
        STOP, IDENTIFIER, INTEGER
    );

    TEST("Curried function declaration",
        "let add :: int a -> int b -> int = a + b . add 2 3",
        LET_KEYWORD, IDENTIFIER, DOUBLE_COLON,
        IDENTIFIER, IDENTIFIER, RIGHT_ARROW,
        IDENTIFIER, IDENTIFIER, RIGHT_ARROW,
        IDENTIFIER, EQUALS,
        IDENTIFIER, PLUS, IDENTIFIER, STOP,
        IDENTIFIER, INTEGER, INTEGER
    );

    TEST("Differentiable function",
        "let f :: dif real x -> real = x ** 2 . f'[0] 3.0",
        LET_KEYWORD, IDENTIFIER, DOUBLE_COLON,
        DIF_KEYWORD, IDENTIFIER, IDENTIFIER,
        RIGHT_ARROW, IDENTIFIER, EQUALS,
        IDENTIFIER, DOUBLE_STAR, INTEGER, STOP,
        IDENTIFIER, APOSTROPHE,
        OPEN_SQUARE, INTEGER, CLOSE_SQUARE, REAL
    );

    TEST("Recursive Fibonacci",
        "let fib :: int n -> int = "
        "if n <= 1 then n "
        "else fib (n - 1) + fib (n - 2) . fib 10",
        LET_KEYWORD, IDENTIFIER, DOUBLE_COLON,
        IDENTIFIER, IDENTIFIER, RIGHT_ARROW,
        IDENTIFIER, EQUALS,
        IF_KEYWORD, IDENTIFIER, LEQ, INTEGER,
        THEN_KEYWORD, IDENTIFIER,
        ELSE_KEYWORD,
        IDENTIFIER, OPEN_BRACKET,
        IDENTIFIER, MINUS, INTEGER, CLOSE_BRACKET,
        PLUS,
        IDENTIFIER, OPEN_BRACKET,
        IDENTIFIER, MINUS, INTEGER, CLOSE_BRACKET,
        STOP, IDENTIFIER, INTEGER
    );
}
