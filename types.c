#include "types.h"
#include "parser.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

SymbolTable symbolTable;

void init_symbol_table(int64_t size) {
    size = size < 0 ? DEFAULT_SYMBOL_TABLE_BUFFER_SIZE : size;
    symbolTable.buffer_size = size;
    symbolTable.length = 0;
    symbolTable.next_scope_id = 0;

    symbolTable.symbols = (SymbolTableRow*) malloc(sizeof(SymbolTableRow) * size);
    if (symbolTable.symbols == NULL) {
        fprintf(stderr, "Could not initialise symbol table of size %ld!\n", size);
        exit(-1);
    }
}

void add_symbol(uint32_t line, uint32_t col, ParseType type, const char* symbol_name) {
    // Create and initialize the new symbol in memory
    SymbolTableRow new_symbol = { 
        line, col, type, 
        calloc(strlen(symbol_name) + 1, sizeof(char)), 
        symbolTable.next_scope_id 
    };
    memcpy(new_symbol.symbol_name, symbol_name, strlen(symbol_name) + 1);

    // Resize the list if necessary by doubling capacity
    if (symbolTable.length + 1 >= symbolTable.buffer_size) {
        symbolTable.symbols = (SymbolTableRow*) realloc(symbolTable.symbols, sizeof(SymbolTableRow) * symbolTable.buffer_size * 2);
        symbolTable.buffer_size *= 2;
    }

    if (symbolTable.symbols == NULL) {
        fprintf(stderr, "Could not allocate symbol table buffer of size %ld!\n", symbolTable.buffer_size);
        exit(-1);
    }

    // Add the token
    symbolTable.symbols[symbolTable.length] = new_symbol;
    symbolTable.length++;
}

void remove_symbol(const char* symbol_name) {
    if (symbolTable.length <= 0)
        return;
    
    uint64_t length = symbolTable.length - 1;
    for (long int i = length; i >= 0; i--) {
        if (symbolTable.symbols[i].symbol_name == NULL) {
            if (i == symbolTable.length - 1) 
                symbolTable.length--;
            continue;
        }

        if (strcmp(symbolTable.symbols[i].symbol_name, symbol_name) == 0) {
            if (i == length)
                symbolTable.length--;

            free(symbolTable.symbols[i].symbol_name);
            symbolTable.symbols[i].symbol_name = NULL;
            return;
        }
    }
}

SymbolTableRow* get_symbol(char* symbol_name) {
    if (symbolTable.length <= 0)
        return NULL;

    for (long int i = symbolTable.length - 1; i >= 0; i--) {
        if (symbolTable.symbols[i].symbol_name == NULL)
            continue;
        else if (strcmp(symbolTable.symbols[i].symbol_name, symbol_name) == 0) 
            return &symbolTable.symbols[i];
    }

    return NULL;
}

/**
 * @brief Copies a string literal into a heap object and exits on malloc failure
 * 
 * @param str The string to copy
 * @return char* The heap object
 */
char* copy_string(char* str) {
    char* result = malloc(strlen(str) + 1);
    if (result == NULL) {
        fprintf(stderr, "Could not allocate string!\n");
        exit(-1);
    }

    strcpy(result, str);
    return result;
}

/**
 * @brief Stringify the representation of the given type
 * 
 * @param t The type to stringify
 * @return char* The resulting string representation of the type
 */
char* get_type_str(ParseType t) {
    switch (t.base) {
        case FUNCTION_T: {
            char* param = get_type_str(*t.param_type);
            char* child = get_type_str(*t.child);

            size_t length = strlen(param) + strlen(child) + 5;
            char* result = malloc(length);
            if (result == NULL) {
                fprintf(stderr, "Could not allocate memory for FUNCTION type!\n");
                exit(EXIT_FAILURE);
            }

            snprintf(result, length, "%s -> %s", param, child);

            free(param);
            free(child);
            return result;
        }
        
        case INTEGER_T:
            return copy_string("int");

        case REAL_T:
            return copy_string("real");

        case HYPER_T:
            return copy_string("hyper");

        case CHAR_T:
            return copy_string("char");

        case VOID_T:
            return copy_string("void");

        case ARRAY_T: {
            char* child = get_type_str(*t.child);
            size_t length = strlen(child) + 3;
            char* result = malloc(length);
            if (result == NULL) {
                fprintf(stderr, "Could not allocate memory for ARRAY type!\n");
                exit(-1);
            }

            snprintf(result, length, "[%s]", child);

            free(child);
            return result;
        }

        default:
            return copy_string("UNKNOWN TYPE");
    }
}

/**
 * @brief Checks if two type are structurally equal, including of the recursive fields
 * 
 * @param l Left side of the equality
 * @param r Right side of the equality
 * @return true = equality found
 * @return false = inequality found
 */
bool assert_type_eq(ParseType l, ParseType r) {
    if (l.base != r.base)
        return false;

    if (l.child != NULL && r.child != NULL && !assert_type_eq(*l.child, *r.child))
        return false;

    if (l.param_type != NULL && r.param_type != NULL && !assert_type_eq(*l.param_type, *r.param_type))
        return false;

    return true;
}

/**
 * @brief Asserts if a function's expression returns a value of the same type as the function's return type when
 * defining a function in a let expression.
 * 
 * @param l The type signature of the function, which is recursive
 * @param r The type of the expression
 * @return true 
 * @return false 
 */
bool assert_return_type_eq(ParseType l, ParseType r) {
    if (l.base == FUNCTION_T)
        return assert_return_type_eq(*l.child, r);

    return assert_type_eq(l, r);
}
