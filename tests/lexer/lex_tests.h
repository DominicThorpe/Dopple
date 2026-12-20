#include "../../lexer.h"
#include "../utils.h"

#define TOKENS(...) = const Token[] = {__VA__ARGS__}
#define TOKEN(type) {type, "", 0, 0}

#define TEST(name, src, ...)                             \
    do {                                                \
        TokenType expected[] = { __VA_ARGS__, EOP };     \
        test(name, src, expected,                       \
             sizeof(expected) / sizeof(expected[0]),     \
             results);                                  \
    } while (0)

void run_lexer_tests(Results* results);
