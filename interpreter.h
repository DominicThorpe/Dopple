#ifndef INTERPRETER_H
#define INTERPRETER_H

#include "parser.h"

#define NUM_OP(left, right, op) \
    left.type == INT_V ? \
        (Value){ INT_V, { .int_v = (left).state.int_v op (right).state.int_v } } : \
        (Value){ REAL_V, { .real_v = (left).state.real_v op (right).state.real_v } }

#define CMP_OP(left, right, op) \
    left.type == INT_V ? \
        (Value){ INT_V, { .int_v = ((left).state.int_v op (right).state.int_v) ? 1 : 0 } } : \
        (Value){ INT_V, { .int_v = ((left).state.real_v op (right).state.real_v) ? 1 : 0 } }

#define TRUTHY(node) (node.type == INT_V ? node.state.int_v > 0 : node.state.real_v > 0)

Value interpret(ParseNode* node);

#endif
