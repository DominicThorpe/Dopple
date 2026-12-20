#ifndef INTERPRETER_H
#define INTERPRETER_H

#include "parser.h"

#include <stdint.h>

#define NUM_OP(left, right, op) \
    left.type == INT_V ? \
        (Value){ INT_V, { .int_v = (left).state.int_v op (right).state.int_v } } : \
        (Value){ REAL_V, { .real_v = (left).state.real_v op (right).state.real_v } }

typedef enum {
    INT_V,
    REAL_V,
    FUNC_V
} ValueType;

typedef union {
    double real_v;
    int64_t int_v;
    ParseNode* func_v;
} ValueState;

typedef struct {
    ValueType type;
    ValueState state;
} Value;

Value interpret(ParseNode* node);

#endif
