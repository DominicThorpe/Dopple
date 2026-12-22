#include "interpreter.h"
#include "parser.h"
#include "types.h"

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

#define INT_V(s) (Value) { .state = (ValueState) { .int_v = s }, .type = INT_V }
#define REAL_V(s) (Value) { .state = (ValueState) { .real_v = s }, .type = REAL_V }
#define FUNC_V(s) (Value) { .state = (ValueState) { .func_v = s }, .type = FUNC_V }

ParseNode* apply(ParseNode* left, ParseNode* right, const char* id) {
    if (left->node_type == IDENTIFIER_N) {
        if (strcmp(left->traits.identifier, id) == 0)
            return right;

        return left;
    }

    ParseNode* node = malloc(sizeof(ParseNode));
    if (node == NULL) exit(-1);

    *node = *left;
    switch (node->node_type) {
        case ASSIGNMENT_N:
            node->traits.assignment_expr = apply(left->traits.assignment_expr, right, id);
            if (strcmp(left->traits.var_name, id) != 0)
                node->traits.assignment_cont = apply(left->traits.assignment_cont, right, id);
            break;

        case UNARY_OP_N:
            node->traits.unary_arg = apply(left->traits.unary_arg, right, id);
            break;

        case BINARY_OP_N:
            node->traits.binary_left = apply(left->traits.binary_left, right, id);
            node->traits.binary_right = apply(left->traits.binary_right, right, id);
            break;

        case FUNCTION_N:
            if (strcmp(left->traits.param_name, id) != 0)
                node->traits.func_body = apply(left->traits.func_body, right, id);
            break;

        case CONDITIONAL_N:
            node->traits.condition = apply(left->traits.condition, right, id);
            node->traits.true_value = apply(left->traits.true_value, right, id);
            node->traits.false_value = apply(left->traits.false_value, right, id);
            break;

        default:
            break;
    }

    return node;
}

Value interpret_binary_op(ParserOperation op, ParseNode* left, ParseNode* right) {
    Value left_val = interpret(left);
    Value right_val = interpret(right);

    switch (op) {
        case ADD_PO: return NUM_OP(left_val, right_val, +);
        case SUB_PO: return NUM_OP(left_val, right_val, -);
        case MUL_PO: return NUM_OP(left_val, right_val, *);
        case DIV_PO: return NUM_OP(left_val, right_val, /);

        case AND_PO: return CMP_OP(left_val, right_val, &&);
        case OR_PO: return CMP_OP(left_val, right_val, ||);
        case GTE_PO: return CMP_OP(left_val, right_val, >=);
        case LTE_PO: return CMP_OP(left_val, right_val, <=);
        case NEQ_PO: return CMP_OP(left_val, right_val, !=);
        case EQ_PO: return CMP_OP(left_val, right_val, ==);
        case GT_PO: return CMP_OP(left_val, right_val, >);
        case LT_PO: return CMP_OP(left_val, right_val, <);

        case MOD_PO: return left_val.type == INT_V ? 
            (Value) { INT_V, { .int_v = left_val.state.int_v % right_val.state.int_v } } :
            (Value) { REAL_V, { .real_v = fmod(left_val.state.real_v, right_val.state.real_v) } };

        case POWER_PO: return left_val.type == INT_V ? 
            (Value) { INT_V, { .int_v = powl(left_val.state.int_v, right_val.state.int_v) } } :
            (Value) { REAL_V, { .real_v = pow(left_val.state.real_v, right_val.state.real_v) } };

        case APPLY_PO:
            if (left_val.type != FUNC_V) {
                fprintf(stderr, "Cannot apply a non-function value!\n");
                exit(EXIT_FAILURE);
            }

            ParseNode* func = left_val.state.func_v;
            ParseNode* body = apply(func->traits.func_body, right, func->traits.param_name);
            return interpret(body);

        default: 
            fprintf(stderr, "Operator %d not yet implemented or is not a binary operator!", op);
            exit(-1);
    }
}

Value interpret_unary_op(ParserOperation op, ParseNode* arg) {
    Value arg_value = interpret(arg);
    switch (op) {
        case NOT_PO: return arg_value.type == INT_V ?
            (Value){ INT_V, { .int_v = ((arg_value).state.int_v > 0) ? 0 : 1 } } :
            (Value){ INT_V, { .int_v = ((arg_value).state.real_v > 0) ? 0 : 1 } };

        case ADD_PO: return arg_value.type == INT_V ?
            (Value){ INT_V, { .int_v = llabs((arg_value).state.int_v) } } :
            (Value){ REAL_V, { .real_v = fabs((arg_value).state.real_v) } };

        case SUB_PO: return arg_value.type == INT_V ?
            (Value){ INT_V, { .int_v = (-(arg_value).state.int_v) } } :
            (Value){ REAL_V, { .real_v = (-(arg_value).state.real_v) } };
        
        default:
            fprintf(stderr, "Operator %d not yet implemented or is not a unary operator!", op);
            exit(-1);
    }
}

Value interpret(ParseNode* node) {
    switch (node->node_type) {
        case INTEGER_N: return INT_V(node->traits.int_atom);
        case FLOAT_N: return REAL_V(node->traits.real_atom);
        case FUNCTION_N: return FUNC_V(node);

        case IDENTIFIER_N: {
            SymbolTableRow* symbol = get_symbol(node->traits.identifier);
            if (symbol != NULL)
                return *symbol->value;

            fprintf(stderr, 
                "Could not find identifier %s in scope at line %llu, col %llu!\n", 
                node->traits.identifier, node->start_line, node->start_col
            );
            exit(-1);
        }

        case UNARY_OP_N:
            return interpret_unary_op(node->traits.unary_op, node->traits.unary_arg);

        case BINARY_OP_N:
            ParserOperation op = node->traits.binary_op;
            ParseNode* left = node->traits.binary_left;
            ParseNode* right = node->traits.binary_right;
            return interpret_binary_op(op, left, right);

        case CONDITIONAL_N:
            Value condition = interpret(node->traits.condition);
            return TRUTHY(condition) ? interpret(node->traits.true_value) : interpret(node->traits.false_value);
        
        case ASSIGNMENT_N:
            Value expr_val = interpret(node->traits.assignment_expr);
            add_symbol(node->start_line, node->start_col, *node->traits.assignment_type, node->traits.var_name, &expr_val);
            Value continuation = interpret(node->traits.assignment_cont);
            remove_symbol(node->traits.var_name);
            return continuation;
        
        default:
            fprintf(stderr, 
                "Could not interpret node %u at line %llu, col %llu\n", 
                node->node_type, node->start_line, node->start_col
            );
            exit(-1);
    }
}