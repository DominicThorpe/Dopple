#ifndef VALUE_H
#define VALUE_H

typedef struct ParseNode ParseNode;
typedef struct SymbolTable SymbolTable;

/**
 * @brief Represents the type of a value.
 */
typedef enum {
    INT_V,
    REAL_V,
    FUNC_V
} ValueType;

/**
 * @brief The value of a function being represented as a value, usually due to partial application
 * or as part of a function assignment.
 */
typedef struct {
    ParseNode* body;
    SymbolTable* environment;
} Func_V; 

/**
 * @brief The variable representing the data contained within a value object, i.e., a number like 1,
 * 2, or 3 within a `Value` struct which contains this union and also metadata.
 */
typedef union {
    double real_v;
    int64_t int_v;
    Func_V func_v;
} ValueState;

/**
 * @brief Represents a value as a result of the interpretation of a parse tree or sub-tree.
 */
typedef struct {
    ValueType type;
    ValueState state;
} Value;

#endif
