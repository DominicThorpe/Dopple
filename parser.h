#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"
#include "types.h"

#include <stdint.h>

#define is_power_of_two(x) ((x != 0) && ((x & (x - 1)) == 0))
#define DEFAULT_ALIGNMENT (2 * sizeof(void *))
#define PARSE_ARENA_DEFAULT_SIZE 1024 * 8

typedef struct ParseNode ParseNode;
typedef struct ParseArena ParseArena;

/**
 * @brief The operations available in the parser
 */
typedef enum : int {
    ADD_PO,
    SUB_PO,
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
    APPLY_PO,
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

    struct {
        char* param_name;
        struct ParseNode* func_body;
        SymbolTable* symbols;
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

struct ParseArena {
    size_t size;
    size_t offset;
    void* arena;
    bool full;
    ParseArena* next;
};

ParseNode* parse_expr(SymbolTable* symbols, ParseArena* arena, TokenList* tokens, uint16_t min_bp);
ParseNode* parse(TokenList* tokens, SymbolTable* symbols, ParseArena* arena);
void print_parse_tree(ParseNode tree, size_t depth);

ParseArena* init_arena(size_t size);
ParseNode* malloc_node(ParseArena* arena);
void* alloc_arena(ParseArena* arena, size_t size);
void free_arena(ParseArena* arena);

#endif
