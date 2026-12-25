#include "types.h"
#include "parser.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

SymbolTable symbolTable;

/**
 * @brief Creates a new symbol table vector with a buffer initialised to the length provided or a default.
 * 
 * @param size The size of the symbol table, defaults to `DEFAULT_SYMBOL_TABLE_BUFFER_SIZE` if negative. 
 */
SymbolTable* init_symbol_table(int64_t size) {
    SymbolTable* table = malloc(sizeof(SymbolTable));

    size = size < 0 ? DEFAULT_SYMBOL_TABLE_BUFFER_SIZE : size;
    table->buffer_size = size;
    table->length = 0;

    table->symbols = (SymbolTableRow*) calloc(size, sizeof(SymbolTableRow));
    if (table == NULL || table->symbols == NULL) {
        fprintf(stderr, "Could not initialise symbol table of size %lld!\n", size);
        exit(-1);
    }

    return table;
}

/**
 * @brief Adds the given symbol to the symbol table at the end; will resize the vector's buffer if full.
 * 
 * @param table The symbol table the new symbol should be added to
 * @param line The line on which the symbol is defined.
 * @param col The column on which the symbol is defined.
 * @param type The type of the symbol
 * @param symbol_name The name of the symbol
 * @param value The value (NULL if irrelevant) which the symbol currently represents
 */
void add_symbol(SymbolTable* table, uint32_t line, uint32_t col, ParseType type, const char* symbol_name, Value* value) {
    // Create and initialize the new symbol in memory
    SymbolTableRow new_symbol = { 
        line, col, type, 
        calloc(strlen(symbol_name) + 1, sizeof(char)), 
        value
    };
    strcpy(new_symbol.symbol_name, symbol_name);

    // Resize the list if necessary by doubling capacity
    if (table->length + 1 >= table->buffer_size) {
        table->symbols = realloc(table->symbols, sizeof(SymbolTableRow) * table->buffer_size * 2);
        table->buffer_size *= 2;
    }

    if (table->symbols == NULL) {
        fprintf(stderr, "Could not allocate symbol table buffer of size %llu!\n", table->buffer_size);
        exit(-1);
    }

    // Add the token
    table->symbols[table->length] = new_symbol;
    table->length++;
}

/**
 * @brief Removes the given symbol from the table and reduces the length counter by n where n is the number of null
 * positions at the end of the symbol table's buffer, but does not resize the buffer.
 * 
 * @param table The table the symbol should be removed from
 * @param symbol_name The name of the symbol to remove
 */
void remove_symbol(SymbolTable* table, const char* symbol_name) {
    if (table->length <= 0)
        return;
    
    uint32_t length = table->length - 1;
    for (int64_t i = length; i >= 0; i--) {
        // Remove null elems at the end of the symbol table and reduce length counter 
        if (table->symbols[i].symbol_name == NULL) {
            if (i == table->length - 1) 
                table->length--;
            continue;
        }

        // Remove symbol if found and decrement length if symbol is at the end of the buffer
        if (strcmp(table->symbols[i].symbol_name, symbol_name) == 0) {
            if (i == length)
                table->length--;

            free(table->symbols[i].symbol_name);
            table->symbols[i].symbol_name = NULL;
            return;
        }
    }
}

/**
 * @brief Get the symbol with the name specified, or NULL if symbol could not be found
 * 
 * @param symbols The table to get the symbol from
 * @param symbol_name Name of the symbol to get
 * @return SymbolTableRow* 
 */
SymbolTableRow* get_symbol(SymbolTable* symbols, char* symbol_name) {
    if (symbols->length <= 0)
        return NULL;

    for (long int i = symbols->length - 1; i >= 0; i--) {
        if (symbols->symbols[i].symbol_name == NULL)
            continue;
        else if (strcmp(symbols->symbols[i].symbol_name, symbol_name) == 0) 
            return &symbols->symbols[i];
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
        return assert_return_type_eq(*l.child, *r.child);

    return assert_type_eq(l, r);
}

void clear_table(SymbolTable* symbols) {
    for (size_t i = 0; i < symbolTable.length; i++) {
        free(symbolTable.symbols[i].symbol_name);
    }

    free(symbolTable.symbols);
    free(symbols);
}

/**
 * @brief Create a deep copy of the given symbol table and copy over copies of its symbols.
 * 
 * @param source The table which needs to be copied.
 * @return SymbolTable* 
 */
SymbolTable* copy_symbols(const SymbolTable* source) {
    // Create the shallow copy of the symbols table
    SymbolTable* copy = init_symbol_table(source->buffer_size);
    *copy = *source;
    copy->symbols = calloc(source->buffer_size, sizeof(SymbolTableRow));
    if (copy->symbols == NULL)
        exit(EXIT_FAILURE);

    // Copy the symbols one by one into the new table
    for (size_t i = 0; i < source->length; i++) {
        copy->symbols[i] = source->symbols[i];

        const char* name = source->symbols[i].symbol_name;
        if (name != NULL) {
            copy->symbols[i].symbol_name = malloc(strlen(name) + 1);
            if (copy->symbols[i].symbol_name == NULL)
                exit(EXIT_FAILURE);

            strcpy(copy->symbols[i].symbol_name, name);
        }
    }

    return copy;
}
