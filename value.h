#ifndef VALUE_H
#define VALUE_H

typedef struct ParseNode ParseNode;
typedef struct SymbolTable SymbolTable;

typedef enum {
    INT_V,
    REAL_V,
    FUNC_V
} ValueType;

typedef struct {
    ParseNode* body;
    SymbolTable* environment;
} Func_V; 

typedef union {
    double real_v;
    int64_t int_v;
    Func_V func_v;
} ValueState;

typedef struct {
    ValueType type;
    ValueState state;
} Value;

#endif
