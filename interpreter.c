#include "interpreter.h"
#include "parser.h"
#include "types.h"

#include <stdlib.h>
#include <stdio.h>
#include <math.h>

Value new_int_value(uint64_t state) {
    ValueState s;
    s.int_v = state;
    
    Value v;
    v.state = s;
    v.type = INT_V;
    return v;
}

Value new_float_value(double state) {
    ValueState s;
    s.real_v = state;
    
    Value v;
    v.state = s;
    v.type = REAL_V;
    return v;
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
        case INTEGER_N: return new_int_value(node->traits.int_atom);
        case FLOAT_N: return new_float_value(node->traits.real_atom);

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