#include "../../lexer.h"
#include "../../parser.h"
#include "../../interpreter.h"
#include "../utils.h"

#include <math.h>
#include <assert.h>
#include <stdlib.h>

void test_interpreter(const char* name, char* program, Value expected, Results* results) {
    // Create the parse tree to interpret
    SymbolTable* symbols = init_symbol_table(-1);
    TokenList* tokens = tokenise_string(program);

    ParseArena* arena = init_arena(0);
    ParseNode* node = parse(tokens, symbols, arena);
    clear_table(symbols);

    symbols = init_symbol_table(-1);
    assert(symbols->length == 0);

    // Interpret the tree and check if it was successful
    Value result = interpret(node, symbols);
    bool success = false;
    if (result.type == expected.type) {
        switch (expected.type) {
            case INT_V:
                success = result.state.int_v == expected.state.int_v;
                break;

            case REAL_V:
                success = result.state.real_v == expected.state.real_v ||
                    fabs(result.state.real_v - expected.state.real_v) < 1e-9;
                break;

            default:
                break;
        }
    }

    // State if the test was successful and if not, why
    if (success) {
        printf("[%s]" GREEN " PASS" RESET "\n", name);
        results->pass++;
    } else {
        printf("[%s]" RED " FAIL" RESET "\n", name);

        if (result.type != expected.type) {
            printf("    Expected type %d, got %d\n", expected.type, result.type);
            print_parse_tree(*result.state.func_v.body, 0);
        }
        else if (expected.type == INT_V)
            printf("    Expected %d, got %d\n", expected.state.int_v, result.state.int_v);
        else if (expected.type == REAL_V)
            printf("    Expected %.10lf, got %.10lf\n", expected.state.real_v, result.state.real_v);
        else
            printf("    Unsupported result type\n");

        results->fail++;
    }

    // Final cleanup
    free_arena(arena);
    clear_table(symbols);

    for (size_t i = 0; i < tokens->length; i++)
        free(tokens->elems[i].repr);

    free(tokens->elems);
    free(tokens);
}

void run_interpreter_tests(Results* results) {
    // Literals

    test_interpreter("Integer literal", "42", INT_V(42), results);
    test_interpreter("Real literal", "3.5", REAL_V(3.5), results);
    test_interpreter("Integer zero", "0", INT_V(0), results);
    test_interpreter("Real zero", "0.0", REAL_V(0.0), results);

    // Integer arithmetic

    test_interpreter("Integer addition", "5 + 3", INT_V(8), results);
    test_interpreter("Integer subtraction", "5 - 3", INT_V(2), results);
    test_interpreter("Integer multiplication", "5 * 3", INT_V(15), results);
    test_interpreter("Integer division", "10 / 3", INT_V(3), results);
    test_interpreter("Integer modulo", "10 % 3", INT_V(1), results);
    test_interpreter("Integer exponentiation", "2 ** 8", INT_V(256), results);
    test_interpreter("Negative result", "3 - 5", INT_V(-2), results);

    // Real arithmetic

    test_interpreter("Real addition", "1.5 + 2.5", REAL_V(4.0), results);
    test_interpreter("Real subtraction", "5.5 - 2.5", REAL_V(3.0), results);
    test_interpreter("Real multiplication", "2.5 * 3.0", REAL_V(7.5), results);
    test_interpreter("Real division", "5.0 / 2.0", REAL_V(2.5), results);
    test_interpreter("Real modulo", "5.5 % 2.0", REAL_V(1.5), results);
    test_interpreter("Real exponentiation", "2.5 ** 2.0", REAL_V(6.25), results);
    test_interpreter("Fractional exponent", "9.0 ** 0.5", REAL_V(3.0), results);
    test_interpreter("Floating point precision", "0.1 + 0.2", REAL_V(0.3), results);

    // Unary operators

    test_interpreter("Integer negation", "-5", INT_V(-5), results);
    test_interpreter("Real negation", "-2.5", REAL_V(-2.5), results);
    test_interpreter("Integer positivity", "+5", INT_V(5), results);
    test_interpreter("Real positivity", "+2.5", REAL_V(2.5), results);
    test_interpreter("Double negation", "-(-5)", INT_V(5), results);
    test_interpreter("Expression negation", "-(2 + 3)", INT_V(-5), results);

    // Operator precedence and associativity

    test_interpreter("Multiplication precedence", "2 + 3 * 4", INT_V(14), results);
    test_interpreter("Division precedence", "2 + 8 / 4", INT_V(4), results);
    test_interpreter("Exponentiation precedence", "2 * 3 ** 2", INT_V(18), results);
    test_interpreter("Parentheses", "(2 + 3) * 4", INT_V(20), results);
    test_interpreter("Nested parentheses", "((2 + 3) * 4) - 5", INT_V(15), results);
    test_interpreter("Subtraction associativity", "10 - 5 - 2", INT_V(3), results);
    test_interpreter("Division associativity", "16 / 4 / 2", INT_V(2), results);
    test_interpreter("Exponentiation associativity", "2 ** 3 ** 2", INT_V(512), results);

    // Integer comparison operators

    test_interpreter("True equality", "5 == 5", INT_V(1), results);
    test_interpreter("False equality", "5 == 3", INT_V(0), results);
    test_interpreter("True inequality", "5 != 3", INT_V(1), results);
    test_interpreter("False inequality", "5 != 5", INT_V(0), results);
    test_interpreter("True greater than", "5 > 3", INT_V(1), results);
    test_interpreter("False greater than", "3 > 5", INT_V(0), results);
    test_interpreter("True less than", "3 < 5", INT_V(1), results);
    test_interpreter("False less than", "5 < 3", INT_V(0), results);
    test_interpreter("Greater than or equal", "5 >= 5", INT_V(1), results);
    test_interpreter("Less than or equal", "5 <= 5", INT_V(1), results);

    // Real comparison operators

    test_interpreter("Real equality", "2.5 == 2.5", INT_V(1), results);
    test_interpreter("Real inequality", "2.5 != 3.5", INT_V(1), results);
    test_interpreter("Real greater than", "3.5 > 2.5", INT_V(1), results);
    test_interpreter("Real less than", "2.5 < 3.5", INT_V(1), results);
    test_interpreter("Real greater or equal", "3.5 >= 3.5", INT_V(1), results);
    test_interpreter("Real less or equal", "3.5 <= 3.5", INT_V(1), results);

    // Logical operators

    test_interpreter("Logical AND true", "1 and 1", INT_V(1), results);
    test_interpreter("Logical AND false", "1 and 0", INT_V(0), results);
    test_interpreter("Logical OR true", "1 or 0", INT_V(1), results);
    test_interpreter("Logical OR false", "0 or 0", INT_V(0), results);
    test_interpreter("Logical NOT true", "not 0", INT_V(1), results);
    test_interpreter("Logical NOT false", "not 1", INT_V(0), results);
    test_interpreter("Logical double negation", "not (not 1)", INT_V(1), results);
    test_interpreter("Logical precedence", "1 or 0 and 0", INT_V(1), results);
    test_interpreter("Comparison and logic", "5 > 3 and 2 < 4", INT_V(1), results);

    // Variable declarations

    test_interpreter("Integer assignment", "let x :: int = 5 . x", INT_V(5), results);
    test_interpreter("Real assignment", "let x :: real = 2.5 . x", REAL_V(2.5), results);
    test_interpreter("Assignment expression", "let x :: int = 2 + 3 . x", INT_V(5), results);
    test_interpreter("Assignment continuation", "let x :: int = 5 . x * 2", INT_V(10), results);
    test_interpreter("Multiple assignments", "let x :: int = 5 . let y :: int = 3 . x + y", INT_V(8), results);
    test_interpreter("Dependent assignments", "let x :: int = 5 . let y :: int = x * 2 . y", INT_V(10), results);
    test_interpreter("Repeated identifier", "let x :: int = 5 . x * x + x", INT_V(30), results);

    // Conditional expressions

    test_interpreter("True conditional", "if 1 then 5 else 3", INT_V(5), results);
    test_interpreter("False conditional", "if 0 then 5 else 3", INT_V(3), results);
    test_interpreter("Comparison conditional", "if 5 > 3 then 10 else 20", INT_V(10), results);
    test_interpreter("Real conditional", "if 5 > 3 then 2.5 else 3.5", REAL_V(2.5), results);
    test_interpreter("Nested conditional", "if 1 then if 0 then 2 else 3 else 4", INT_V(3), results);
    test_interpreter("Conditional arithmetic", "(if 1 then 5 else 3) * 2", INT_V(10), results);
    test_interpreter("Conditional branch evaluation", "if 1 then 5 else 1 / 0", INT_V(5), results);

    // Basic function applications

    test_interpreter("Identity function", "let f :: int x -> int = x . f 5", INT_V(5), results);
    test_interpreter("Square function", "let f :: int x -> int = x * x . f 5", INT_V(25), results);
    test_interpreter("Real function", "let f :: real x -> real = x * x . f 2.5", REAL_V(6.25), results);
    test_interpreter("Constant function", "let f :: int x -> int = 10 . f 5", INT_V(10), results);
    test_interpreter("Application precedence", "let f :: int x -> int = x * x . f 5 + 2", INT_V(27), results);
    test_interpreter("Expression argument", "let f :: int x -> int = x * x . f (2 + 3)", INT_V(25), results);
    test_interpreter("Nested application", "let f :: int x -> int = x + 1 . f (f 5)", INT_V(7), results);
    test_interpreter("Repeated application", "let f :: int x -> int = x * 2 . f 5 + f 3", INT_V(16), results);

    // Curried functions

    test_interpreter("Two arguments",
        "let f :: int x -> int y -> int = x + y . f 5 3",
        INT_V(8), results
    );

    test_interpreter("Three arguments",
        "let f :: int x -> int y -> int z -> int = x + y * z . f 2 3 4",
        INT_V(14), results
    );

    test_interpreter("Argument ordering",
        "let f :: int x -> int y -> int = x - y . f 10 3",
        INT_V(7), results
    );

    test_interpreter("Mixed parameter types",
        "let f :: int x -> real y -> real = if x > 0 then y else 0.0 . f 1 2.5",
        REAL_V(2.5), results
    );

    test_interpreter("Curried real function",
        "let f :: real x -> real y -> real = x * y . f 2.5 4.0",
        REAL_V(10.0), results
    );

    // Lexical scoping and closures

    test_interpreter("Variable shadowing",
        "let x :: int = 5 . let x :: int = 10 . x",
        INT_V(10), results
    );

    test_interpreter("Restored variable scope",
        "let x :: int = 5 . (let x :: int = 10 . x) + x",
        INT_V(15), results
    );

    test_interpreter("Captured variable",
        "let x :: int = 5 . let f :: int y -> int = x + y . f 3",
        INT_V(8), results
    );

    test_interpreter("Closure shadowing",
        "let x :: int = 5 . let f :: int y -> int = x + y . let x :: int = 10 . f 3",
        INT_V(8), results
    );

    test_interpreter("Parameter shadowing",
        "let x :: int = 5 . let f :: int x -> int = x * 2 . f 3 + x",
        INT_V(11), results
    );

    test_interpreter("Local function variable",
        "let f :: int x -> int = let y :: int = x * 2 . y + 1 . f 5",
        INT_V(11), results
    );

    test_interpreter("Nested function closure",
        "let f :: int x -> int = "
        "let g :: int y -> int = x + y . g 3 . f 5",
        INT_V(8), results
    );

    test_interpreter("Independent function calls",
        "let f :: int x -> int = let y :: int = x * 2 . y . f 3 + f 5",
        INT_V(16), results
    );

    // Recursive functions

    test_interpreter("Factorial base case",
        "let fact :: int n -> int = "
        "if n == 0 then 1 else n * fact (n - 1) . fact 0",
        INT_V(1), results
    );

    test_interpreter("Recursive factorial",
        "let fact :: int n -> int = "
        "if n == 0 then 1 else n * fact (n - 1) . fact 5",
        INT_V(120), results
    );

    test_interpreter("Recursive Fibonacci",
        "let fib :: int n -> int = "
        "if n <= 1 then n else fib (n - 1) + fib (n - 2) . fib 10",
        INT_V(55), results
    );

    test_interpreter("Recursive summation",
        "let sum :: int n -> int = "
        "if n == 0 then 0 else n + sum (n - 1) . sum 100",
        INT_V(5050), results
    );

    test_interpreter("Recursive countdown",
        "let count :: int n -> int = "
        "if n == 0 then 0 else count (n - 1) . count 100",
        INT_V(0), results
    );

    test_interpreter("Recursive Euclidean algorithm",
        "let gcd :: int a -> int b -> int = "
        "if b == 0 then a else gcd b (a % b) . gcd 48 18",
        INT_V(6), results
    );

    test_interpreter("Recursive accumulator",
        "let sum :: int n -> int acc -> int = "
        "if n == 0 then acc else sum (n - 1) (acc + n) . sum 10 0",
        INT_V(55), results
    );

    test_interpreter("Recursive real function",
        "let power :: real x -> int n -> real = "
        "if n == 0 then 1.0 else x * power x (n - 1) . power 1.5 3",
        REAL_V(3.375), results
    );

    // Mathematical programs

    test_interpreter("Quadratic function",
        "let f :: real x -> real = 2.0 * x ** 2.0 + 3.0 * x + 1.0 . f 2.0",
        REAL_V(15.0), results
    );

    test_interpreter("Compound interest",
        "let interest :: real p -> real r -> real t -> real = "
        "p * (1.0 + r) ** t . interest 1000.0 0.05 2.0",
        REAL_V(1102.5), results
    );

    test_interpreter("Minimum function",
        "let min :: int a -> int b -> int = "
        "if a < b then a else b . min 5 3",
        INT_V(3), results
    );

    test_interpreter("Maximum function",
        "let max :: int a -> int b -> int = "
        "if a > b then a else b . max 5 3",
        INT_V(5), results
    );

    test_interpreter("Absolute value function",
        "let abs :: int x -> int = "
        "if x < 0 then -x else x . abs (-5)",
        INT_V(5), results
    );

    // Named partial applications

    test_interpreter("Named partial application",
        "let f :: int a -> int b -> int = a + b . "
        "let g :: int -> int = f 10 . g 5",
        INT_V(15), results
    );

    test_interpreter("Independent partial applications",
        "let f :: int a -> int b -> int = a + b . "
        "let g :: int -> int = f 10 . "
        "let h :: int -> int = f 20 . g 5 - h 5",
        INT_V(-10), results
    );

    test_interpreter("Repeated partial application",
        "let f :: int a -> int b -> int = a * b . "
        "let g :: int -> int = f 5 . g 2 + g 3",
        INT_V(25), results
    );

    test_interpreter("Successive partial applications",
        "let f :: int a -> int b -> int c -> int = a + b + c . "
        "let g :: int -> int -> int = f 10 . "
        "let h :: int -> int = g 20 . h 30",
        INT_V(60), results
    );

    test_interpreter("Multiple arguments partially applied",
        "let f :: int a -> int b -> int c -> int = a * b + c . "
        "let g :: int -> int = f 5 3 . g 2",
        INT_V(17), results
    );

    test_interpreter("Real partial application",
        "let f :: real a -> real b -> real = a * b . "
        "let g :: real -> real = f 2.5 . g 4.0",
        REAL_V(10.0), results
    );

    test_interpreter("Mixed type partial application",
        "let f :: int a -> real b -> real = if a > 0 then b else 0.0 . "
        "let g :: real -> real = f 5 . g 2.5",
        REAL_V(2.5), results
    );

    test_interpreter("Expression partial application",
        "let f :: int a -> int b -> int = a * b . "
        "let g :: int -> int = f (2 + 3) . g 4",
        INT_V(20), results
    );

    // Function aliases

    test_interpreter("Function alias",
        "let f :: int x -> int = x * x . "
        "let g :: int -> int = f . g 5",
        INT_V(25), results
    );

    test_interpreter("Curried function alias",
        "let f :: int a -> int b -> int = a + b . "
        "let g :: int -> int -> int = f . g 5 3",
        INT_V(8), results
    );

    test_interpreter("Partial application alias",
        "let f :: int a -> int b -> int = a + b . "
        "let g :: int -> int = f 10 . "
        "let h :: int -> int = g . h 5",
        INT_V(15), results
    );

    test_interpreter("Multiple function aliases",
        "let f :: int x -> int = x + 1 . "
        "let g :: int -> int = f . "
        "let h :: int -> int = g . h 10",
        INT_V(11), results
    );

    // Returned functions

    test_interpreter("Returned closure",
        "let add :: int a -> int b -> int = a + b . "
        "let make_adder :: int x -> int -> int = add x . "
        "let g :: int -> int = make_adder 10 . g 5",
        INT_V(15), results
    );

    test_interpreter("Direct application of returned closure",
        "let add :: int a -> int b -> int = a + b . "
        "let make_adder :: int x -> int -> int = add x . "
        "make_adder 10 5",
        INT_V(15), results
    );

    test_interpreter("Independent returned closures",
        "let add :: int a -> int b -> int = a + b . "
        "let make_adder :: int x -> int -> int = add x . "
        "let g :: int -> int = make_adder 10 . "
        "let h :: int -> int = make_adder 20 . g 1 - h 1",
        INT_V(-10), results
    );

    test_interpreter("Conditional function selection",
        "let f :: int x -> int = x + 1 . "
        "let g :: int x -> int = x * 2 . "
        "let h :: int -> int = if 1 then f else g . h 5",
        INT_V(6), results
    );

    test_interpreter("Conditional partial application",
        "let f :: int a -> int b -> int = a + b . "
        "let g :: int -> int = if 0 then f 10 else f 20 . g 5",
        INT_V(25), results
    );

    // Closure scoping

    test_interpreter("Partial application with captured variable",
        "let x :: int = 5 . "
        "let f :: int a -> int b -> int = x + a + b . "
        "let g :: int -> int = f 10 . g 3",
        INT_V(18), results
    );

    test_interpreter("Partial application with variable shadowing",
        "let x :: int = 5 . "
        "let f :: int a -> int b -> int = x + a + b . "
        "let g :: int -> int = f 10 . "
        "let x :: int = 100 . g 3",
        INT_V(18), results
    );

    test_interpreter("Partial application escaping local scope",
        "let g :: int -> int = "
        "(let f :: int a -> int b -> int = a + b . f 10) . "
        "g 5",
        INT_V(15), results
    );

    test_interpreter("Function alias shadowing",
        "let f :: int x -> int = x + 1 . "
        "let g :: int -> int = f . "
        "let f :: int x -> int = x + 100 . g 5",
        INT_V(6), results
    );

    // Recursive partial applications

    test_interpreter("Partially applied recursive function",
        "let sum :: int n -> int acc -> int = "
        "if n == 0 then acc else sum (n - 1) (acc + n) . "
        "let g :: int -> int = sum 10 . g 5",
        INT_V(60), results
    );

    test_interpreter("Recursive function alias",
        "let fact :: int n -> int = "
        "if n == 0 then 1 else n * fact (n - 1) . "
        "let g :: int -> int = fact . g 5",
        INT_V(120), results
    );

    test_interpreter("Partially applied Euclidean algorithm",
        "let gcd :: int a -> int b -> int = "
        "if b == 0 then a else gcd b (a % b) . "
        "let g :: int -> int = gcd 48 . g 18",
        INT_V(6), results
    );
}
