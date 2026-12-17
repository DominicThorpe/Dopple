#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

#include <stdint.h>

typedef struct ParseNode ParseNode;
typedef struct ParseType ParseType;

/** 
 * @brief Different categories of parse nodes 
 */
typedef enum ParserTypes {
    IDENTIFIER_N,
    ASSIGNMENT_N,
    UNARY_OP_N,
    BINARY_OP_N,
    INTEGER_N,
    FLOAT_N,
    APPLICATION_N,
    CONTINUATION_N,
    CONDITIONAL_N,
} ParserTypes;

/**
 * @brief Different categories of the base types available
 * 
 * @todo Add compound types tuples, structs, and unions
 */
typedef enum {
    VOID_T,
    INTEGER_T,
    REAL_T,
    HYPER_T,
    ARRAY_T,
    CHAR_T,
    FUNCTION_T
} ParseTypeBase;

/**
 * @brief Represents all the information necessary for the parser concerning a type, including the
 * name of a parameter and recursive types.
 */
struct ParseType {
    ParseTypeBase base;
    struct ParseType* param_type;
    char* param_name;
    struct ParseType* child;
    uint64_t start_line;
    uint64_t start_col;
    uint64_t end_line;
    uint64_t end_col;
};

/**
 * @brief The operations available in the parser
 */
typedef enum : int {
    ADD_PO,
    POS_PO,
    SUB_PO,
    NEG_PO,
    MUL_PO,
    DIV_PO,
    MOD_PO,
    POWER_PO,
    GT_PO,
    GTE_PO,
    LT_PO,
    LTE_PO,
    EQ_PO,
    NEQ_PO,
    AND_PO,
    OR_PO,
    NOT_PO,
    DESTRUCT_PO,
    CONDITIONAL_PO,
    UNKNOWN_PO = -1
} ParserOperation;

/**
 * @brief Represents the details required for individual node types not shared between them.
 */
typedef union {
    /**
     * @brief Describes an assignment of the form 
     * `ASSIGNMENT := let <IDENTIFIER> :: <TYPE> = <EXPRESSION> . <EXPRESSION>`
     */
    struct {
        /** @brief The identifier of the assignment */
        char* var_name;
        /** @brief The type of the value the assignment takes which the expression must also have */
        struct ParseType* assignment_type;
        /** @brief The expression of the value given to the assignment */
        struct ParseNode* assignment_expr;
        /** @brief The expression to execute after the assignment is completed */
        struct ParseNode* assignment_cont;
    };

    /**
     * @brief Describes a conditional structure of the form 
     * `CONDITIONAL := if <EXPRESSION> then <EXPRESSION> else <EXPRESSION>`
     */
    struct {
        /** @brief The condition the conditional branches on */
        struct ParseNode* condition;
        /** @brief The value returned if the conditional is true */
        struct ParseNode* true_value;
        /** @brief The value returned if the conditional is false */
        struct ParseNode* false_value;
    };

    /** @brief Describes a binary operation of the form `BINARY_OP := <EXPRESSION> <OPERATION> <EXPRESSION>` */
    struct {
        struct ParseNode* binary_left;
        struct ParseNode* binary_right;
        ParserOperation binary_op;
    };

    /** @brief Describes a unary operation of the form `UNARY_OP := <EXPRESSION> <OPERATION>` */
    struct {
        struct ParseNode* unary_arg;
        ParserOperation unary_op;
    };

    /** @brief Describes a function application of the form `APPLICATION := <EXPRESSION> <EXPRESSION>` */
    struct {
        struct ParseNode* applicand_expr;
        struct ParseNode* applicant_expr;
    };

    /** @brief Describes a idenifier on its own. */
    struct {
        char* identifier;
    };

    /** @brief Describes a literal of the real type. */
    struct {
        double real_atom;
    };

    /** @brief Describes a literal of the integer type. */
    struct {
        int64_t int_atom;
    };

    /** @brief Describes a literal of the hyperdual type. */
    struct {
        double real_hyper_atom;
        double epsilon_hyper_atom;
    };
} ParseTraits;

/**
 * @brief Represents info required about all parse nodes, including of debug info.
 */
struct ParseNode {
    uint64_t start_line;
    uint64_t start_col;
    uint64_t end_line;
    uint64_t end_col;
    ParserTypes node_type;
    ParseTraits traits;
    ParseType type;
};

ParseNode* parse_expr(TokenList* tokens, uint16_t min_bp);
ParseNode* parse(TokenList* tokens);
void print_parse_tree(ParseNode tree, size_t depth);

#endif
