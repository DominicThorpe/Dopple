#include "interpreter.h"
#include "parser.h"
#include "types.h"

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

/**
 * @brief Creates a new `Value` struct representing a partially-applied function from a given parse 
 * node representing a function.
 * 
 * @param body The body of the function being represented. 
 * @return Value 
 */
Value new_func_val(ParseNode* body, SymbolTable* environment) {
    Func_V value;
    value.body = body;
    value.environment = copy_symbols(environment);

    return (Value) { \
        .state = (ValueState) { .func_v = value },
        .type = FUNC_V
    };
}

/**
 * @brief Performs a binary operation on the given arguments and returns the result.
 * 
 * @param op The operation to perform.
 * @param left The left hand operand.
 * @param right The right hand operand.
 * @param symbols The environment in which to run the interpretation.
 * @return Value 
 */
Value interpret_binary_op(ParserOperation op, ParseNode* left, ParseNode* right, SymbolTable* symbols) {
    Value left_val = interpret(left, symbols);
    Value right_val = interpret(right, symbols);

    switch (op) {
        case ADD_PO: return NUM_OP(left_val, right_val, +);
        case SUB_PO: return NUM_OP(left_val, right_val, -);
        case MUL_PO: return NUM_OP(left_val, right_val, *);
        case DIV_PO:
            if (right_val.state.int_v == 0 && right_val.state.real_v == 0) {
                fprintf(stderr, 
                    "Cannot divide by 0 at line %llu, col %llu!\n", 
                    left->start_line, left->start_col
                );
                exit(EXIT_FAILURE);
            }

            return NUM_OP(left_val, right_val, /);

        case AND_PO: return CMP_OP(left_val, right_val, &&);
        case OR_PO: return CMP_OP(left_val, right_val, ||);
        case GTE_PO: return CMP_OP(left_val, right_val, >=);
        case LTE_PO: return CMP_OP(left_val, right_val, <=);
        case NEQ_PO: return CMP_OP(left_val, right_val, !=);
        case EQ_PO: return CMP_OP(left_val, right_val, ==);
        case GT_PO: return CMP_OP(left_val, right_val, >);
        case LT_PO: return CMP_OP(left_val, right_val, <);

        case MOD_PO: 
            if (right_val.state.int_v == 0 && right_val.state.real_v == 0) {
                fprintf(stderr, 
                    "Cannot modulo by 0 at line %llu, col %llu!\n", 
                    left->start_line, left->start_col
                );
                exit(EXIT_FAILURE);
            }

            return left_val.type == INT_V ? 
                (Value) { INT_V, { .int_v = left_val.state.int_v % right_val.state.int_v } } :
                (Value) { REAL_V, { .real_v = fmod(left_val.state.real_v, right_val.state.real_v) } };

        case POWER_PO: return left_val.type == INT_V ? 
            (Value) { INT_V, { .int_v = powl(left_val.state.int_v, right_val.state.int_v) } } :
            (Value) { REAL_V, { .real_v = pow(left_val.state.real_v, right_val.state.real_v) } };

        case APPLY_PO:
            if (left_val.type != FUNC_V) {
                fprintf(stderr, 
                    "Cannot apply a non-function value at line %llu, col %llu!\n", 
                    left->start_line, left->start_col
                );
                exit(EXIT_FAILURE);
            }

            ParseNode* func = left_val.state.func_v.body;
            SymbolTable* local = copy_symbols(left_val.state.func_v.environment);
            Value* argument = malloc(sizeof(Value));
            if (argument == NULL)
                exit(EXIT_FAILURE);

            *argument = right_val;
            add_symbol(local, right->start_line, right->start_col, right->type, func->traits.param_name, argument);
            Value value = interpret(func->traits.func_body, local);
            
            clear_table(local);
            return value;

        default: 
            fprintf(stderr, "Operator %d not yet implemented or is not a binary operator!", op);
            exit(-1);
    }
}

/**
 * @brief Interprets a given unaru operation and gives the resulting value.
 * 
 * @param op The operation to perform.
 * @param arg The value, or sub-tree of nodes, on which to perform the operation.
 * @param symbols The environment in which to interpret the operation.
 * @return Value 
 */
Value interpret_unary_op(ParserOperation op, ParseNode* arg, SymbolTable* symbols) {
    Value arg_value = interpret(arg, symbols);
    switch (op) {
        case NOT_PO: return arg_value.type == INT_V ?
            (Value){ INT_V, { .int_v = ((arg_value).state.int_v > 0) ? 0 : 1 } } :
            (Value){ INT_V, { .int_v = ((arg_value).state.real_v > 0) ? 0 : 1 } };

        case ADD_PO: return arg_value.type == INT_V ?
            (Value){ INT_V, { .int_v = +(arg_value).state.int_v } } :
            (Value){ REAL_V, { .real_v = +(arg_value).state.real_v } };

        case SUB_PO: return arg_value.type == INT_V ?
            (Value){ INT_V, { .int_v = (-(arg_value).state.int_v) } } :
            (Value){ REAL_V, { .real_v = (-(arg_value).state.real_v) } };
        
        default:
            fprintf(stderr, "Operator %d not yet implemented or is not a unary operator!", op);
            exit(-1);
    }
}

/**
 * @brief Interprets the given node using the given environment and returns the value thereof
 * 
 * @param node The node to interpret, including its child nodes.
 * @param symbols The environment in which the node is to be interpreted.
 * @return Value 
 */
Value interpret(ParseNode* node, SymbolTable* symbols) {
    switch (node->node_type) {
        case INTEGER_N: return INT_V(node->traits.int_atom);
        case FLOAT_N: return REAL_V(node->traits.real_atom);
        case FUNCTION_N: return new_func_val(node, symbols);

        case IDENTIFIER_N: {
            SymbolTableRow* symbol = get_symbol(symbols, node->traits.identifier);
            if (symbol != NULL)
                return *symbol->value;

            fprintf(stderr, 
                "Could not find identifier %s in scope at line %llu, col %llu!\n", 
                node->traits.identifier, node->start_line, node->start_col
            );
            exit(-1);
        }

        case UNARY_OP_N:
            return interpret_unary_op(node->traits.unary_op, node->traits.unary_arg, symbols);

        case BINARY_OP_N:
            ParserOperation op = node->traits.binary_op;
            ParseNode* left = node->traits.binary_left;
            ParseNode* right = node->traits.binary_right;
            return interpret_binary_op(op, left, right, symbols);

        case CONDITIONAL_N:
            Value condition = interpret(node->traits.condition, symbols);
            return TRUTHY(condition) ? 
                interpret(node->traits.true_value, symbols) : 
                interpret(node->traits.false_value, symbols);
        
        case ASSIGNMENT_N:
            ParseNode* expr = node->traits.assignment_expr;
            Value* value = malloc(sizeof(Value));
            if (value == NULL)
                exit(EXIT_FAILURE);

            if (expr->node_type != FUNCTION_N)
                *value = interpret(expr, symbols);

            add_symbol(
                symbols,
                node->start_line, node->start_col,
                *node->traits.assignment_type,
                node->traits.var_name,
                value
            );

            if (expr->node_type == FUNCTION_N)
                *value = interpret(expr, symbols);

            Value result = interpret(node->traits.assignment_cont, symbols);
            remove_symbol(symbols, node->traits.var_name);
            return result;
        
        default:
            fprintf(stderr, 
                "Could not interpret node %u at line %llu, col %llu\n", 
                node->node_type, node->start_line, node->start_col
            );
            exit(-1);
    }
}