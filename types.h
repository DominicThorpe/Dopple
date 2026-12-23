#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>

#include "value.h"

/**
 * @brief Defines the default number of symbols that can be held by the symbol table before any resizing.
 */
#define DEFAULT_SYMBOL_TABLE_BUFFER_SIZE 512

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
    FUNCTION_N,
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
 * @brief Represents a single symbol in the symbol table with type and debug info.
 */
typedef struct {
    uint32_t line;
    uint32_t col;
    ParseType type;
    char* symbol_name;
    Value* value;
} SymbolTableRow;

/**
 * @brief Represents all the symbols currently in scope in the program.
 */
typedef struct SymbolTable {
    uint64_t buffer_size;
    uint32_t length;
    uint32_t next_scope_id;
    SymbolTableRow* symbols;
} SymbolTable;

extern SymbolTable symbolTable;

char* get_type_str(ParseType t);
bool assert_type_eq(ParseType l, ParseType r);
bool assert_return_type_eq(ParseType l, ParseType r);
SymbolTable* init_symbol_table(int64_t size);
void add_symbol(SymbolTable* symbols, uint32_t line, uint32_t col, ParseType type, const char* symbol_name, Value* value);
void remove_symbol(SymbolTable* symbols, const char* symbol_name);
SymbolTableRow* get_symbol(SymbolTable* symbols, char* symbol_name);
void clear_table(SymbolTable* symbols);
SymbolTable* copy_symbols(const SymbolTable* source);

#endif
