#ifndef VALUE_H
#define VALUE_H

typedef struct ParseNode ParseNode;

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

#endif
