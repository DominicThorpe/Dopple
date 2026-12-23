#ifndef INTERPRETER_H
#define INTERPRETER_H

#include "parser.h"

#define INT_V(s) (Value) { .state = (ValueState) { .int_v = s }, .type = INT_V }
#define REAL_V(s) (Value) { .state = (ValueState) { .real_v = s }, .type = REAL_V }
#define FUNC_V(s, e) (Value) { \
        .state = (ValueState) { .func_v = (Func_V) { .body = s, .environment = e } }, \
        .type = FUNC_V \
    }

#define NUM_OP(left, right, op) \
    left.type == INT_V ? \
        (Value){ INT_V, { .int_v = (left).state.int_v op (right).state.int_v } } : \
        (Value){ REAL_V, { .real_v = (left).state.real_v op (right).state.real_v } }

#define CMP_OP(left, right, op) \
    left.type == INT_V ? \
        (Value){ INT_V, { .int_v = ((left).state.int_v op (right).state.int_v) ? 1 : 0 } } : \
        (Value){ INT_V, { .int_v = ((left).state.real_v op (right).state.real_v) ? 1 : 0 } }

#define TRUTHY(node) (node.type == INT_V ? node.state.int_v > 0 : node.state.real_v > 0)

Value interpret(ParseNode* node, SymbolTable* symbols);

#endif
