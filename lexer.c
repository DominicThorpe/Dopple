#include "lexer.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

/**
 * @brief Defines the default number of tokens that can be held by a `TokenList` before any resizing.
 */
#define DEFAULT_TOKEN_LIST_LENGTH 1024

/**
 * @brief Defines the maximum length a token can be including null-terminator.
 */
#define MAX_TOKEN_LENGTH 128

/**
 * @brief Creates a new token list (a dynamically-sized array) and returns a pointer to it.
 * 
 * @param buffer_length The initial size of the buffer in tokens it can hold, doubles when full. Enter -1 for a default buffer
 * size defined as 1024 (or DEFAULT_TOKEN_LIST_LENGTH)
 * 
 * @return TokenList* A pointer to the new token list.
 * 
 * @warning Will fail and exit program if the array cannot be allocated.
 * @related DEFAULT_TOKEN_LIST_LENGTH
 */
TokenList* new_token_list(int64_t buffer_length) {
    // Allocate memory for the tokens, defaulting to DEFAULT_TOKEN_LIST_LENGTH if necessary
    const uint64_t BUFFER_LENGTH = buffer_length < 1 ? DEFAULT_TOKEN_LIST_LENGTH : (uint64_t) buffer_length;
    Token* buffer = (Token*) malloc(sizeof(Token) * BUFFER_LENGTH);

    // Create the token list and initialise it
    TokenList* token_list = (TokenList*) malloc(sizeof(TokenList));
    token_list->pos = 0;
    token_list->length = 0;
    token_list->buffer_size = BUFFER_LENGTH;
    token_list->elems = buffer;

    // Check allocation was healthy
    if (token_list->elems == NULL) {
        fprintf(stderr, "Could not allocate token buffer of size %llu!\n", token_list->buffer_size);
        exit(-1);
    }

    return token_list;
}

/**
 * @brief Adds the given token to the token list and resizes the array if necessary by doubling the length.
 * 
 * @param tokens A `TokenList` of the tokens that have already been tokenised, passed by reference.
 * @param token The token to be added to the list.
 * 
 * @warning Will fail and exit the program if the array requires resizing but memory reallocation fails.
 * @related TokenList
 */
void add_token(TokenList* tokens, Token token) {
    // Resize the list if necessary by doubling capacity
    if (tokens->length + 1 >= tokens->buffer_size) {
        tokens->elems = (Token*) realloc(tokens->elems, sizeof(Token) * tokens->buffer_size * 2);
        tokens->buffer_size *= 2;
    }

    if (tokens->elems == NULL) {
        fprintf(stderr, "Could not allocate token buffer of size %llu!\n", tokens->buffer_size);
        exit(-1);
    }

    // Add the token
    tokens->elems[tokens->length] = token;
    tokens->length++;
}

/**
 * @brief Returns the next element in the queue and increments the internal counter to the next position. 
 * 
 * @param tokens The tokens list to pop from.
 * @return Token The token in the queue.
 * 
 * @warning Will fail and exit the program if there is no next token.
 */
Token pop_token(TokenList* tokens) {
    // Check next token exists
    if (tokens->pos + 1 >= tokens->buffer_size) {
        fprintf(stderr, 
            "Could not get element %llu from a token buffer of length %llu!\n", 
            tokens->pos + 1, tokens->buffer_size
        );
        exit(-1);
    }

    // Increment counter and return next token
    return tokens->elems[tokens->pos++];
}

/**
 * @brief Gets the nth next token without changing the internal queue counter.
 * 
 * @param tokens The list of tokens to get the token from
 * @param n The position to get the token from (must be positive), 0 returns current token
 * @return Token The token at that position in the queue
 * 
 * @warning Will fail and exit the program if there is no token at that position.
 */
Token peek_token(TokenList tokens, uint64_t n) {
    if (tokens.pos + n >= tokens.buffer_size) {
        fprintf(stderr, "Could not get element %llu from a token buffer of length %llu!\n", tokens.pos + n, tokens.buffer_size);
        exit(-1);
    }

    return tokens.elems[tokens.pos + n - 1];
}

/**
 * @brief Creates a new token struct from the given parameters and auto-calculates the length of the representation. 
 * 
 * @param line The 1-indexed line on which the token starts
 * @param col The 1-indexed column in which the token starts
 * @param repr A string representing the token
 * @param t The type of the token
 * @return Token A Token object representing the token
 * 
 * @warning May fail if enough memory cannot be allocated for representation string.
 */
Token new_token(uint32_t line, uint32_t col, char* repr, TokenType t) {
    Token token = { line, col, strlen(repr), NULL, t };

    token.repr = (char*) malloc(sizeof(char) * token.length + 1);
    if (token.repr == NULL) {
        fprintf(
            stderr, "Could not allocate enough memory for token allocation '%s' on line %u, col %u\n",
            token.repr, token.line, token.col
        );
        exit(-1);
    }

    memcpy(token.repr, repr, token.length + 1);

    return token;
}

/**
 * @brief Checks that the given string is a valid identifier such that the first character is alphabetic or an underscore and
 * subsequent characters are all alphanumeric or underscores.
 * 
 * @param repr The representation to check
 * @return `int` -  True if the representation is a valid identifier, otherwise false
 */
int is_identifier(char* repr) {
    // Check that a non-empty string was passed
    const size_t REPR_LEN = strlen(repr);
    if (REPR_LEN < 1)
        return false;

    // Check that the first character is a-z, A-Z, or an underscore
    if (!(isalpha(repr[0]) || repr[0] == '_'))
        return false;

    // Check the remaining characters (if any) are a-z, A-Z, 0-9, or an underscore
    for (size_t i = 1; i < REPR_LEN; i++) {
        if (!(isalpha(repr[i]) || isdigit(repr[i]) || repr[i] == '_')) 
            return false;
    }

    // All above checks passed, so identifier is valid
    return true;
}

/**
 * @brief Checks if a passed representation of a token is a vaid integer constant, returns incomplete if followed by
 * a decimal point.
 * 
 * @param repr The representation to check
 * @return int 1 = valid, 0 = incomplete, -1 = invalid
 */
int is_integer(char* repr) {
    if (repr[0] == '\0')
        return INVALID;

    const size_t LENGTH = strlen(repr);
    for (size_t i = 0; i < LENGTH; i++) {
        if (!isdigit((uint8_t) repr[i]))
            return INVALID;
    }

    return 1;
}

/**
 * @brief Checks if a repr string is a valid float such that there is a decimal point and digits after it.
 * 
 * @param repr The representation of a token to check.
 * @return int 1 = valid, 0 = incomplete, -1 = invalid
 */
int is_real(char* repr) {
    bool found_decimal = false;
    bool post_decimal = false;

    const size_t LENGTH = strlen(repr);
    for (size_t i = 0; i < LENGTH; i++) {
        if (repr[i] == '.') {
            if (found_decimal)
                return INVALID;

            found_decimal = true;
        }
        else if (isdigit((uint8_t) repr[i])) {
            if (found_decimal)
                post_decimal = true;
        }
        else
            return INVALID;
    }

    return found_decimal && post_decimal;
}

/**
 * @brief Get the token type object
 * 
 * @param repr A string representing the token
 * @return TokenType The type of the token
 */
TokenType get_token_type(char* repr) {
    if (strcmp(repr, "let") == 0)
        return LET_KEYWORD;
    if (strcmp(repr, "dif") == 0)
        return DIF_KEYWORD;
    if (strcmp(repr, "ndif") == 0)
        return NDIF_KEYWORD;
    else if (strcmp(repr, "if") == 0)
        return IF_KEYWORD;
    else if (strcmp(repr, "then") == 0)
        return THEN_KEYWORD;
    else if (strcmp(repr, "else") == 0)
        return ELSE_KEYWORD;
    else if (strcmp(repr, "not") == 0)
        return NOT_KEYWORD;
    else if (strcmp(repr, "and") == 0)
        return AND_KEYWORD;
    else if (strcmp(repr, "or") == 0)
        return OR_KEYWORD;
    else if (strcmp(repr, "->") == 0)
        return RIGHT_ARROW;
    else if (strcmp(repr, "==") == 0)
        return DOUBLE_EQUALS;
    else if (strcmp(repr, "!=") == 0)
        return NOT_EQUALS;
    else if (strcmp(repr, "<=") == 0)
        return LEQ;
    else if (strcmp(repr, ">=") == 0)
        return GEQ;
    else if (strcmp(repr, "**") == 0)
        return DOUBLE_STAR;
    else if (strcmp(repr, "::") == 0)
        return DOUBLE_COLON;
    else if (is_identifier(repr))
        return IDENTIFIER;
    else if (is_integer(repr) == 1)
        return INTEGER;
    else if (is_real(repr) == 1)
        return REAL;
    else if (strcmp(repr, ".") == 0)
        return STOP;
    else if (is_real(repr) == 0)
        return INCOMPLETE;
    else if (strlen(repr) > 1) // no multi-character match found
        return -1;

    switch (repr[0]) {
        case ':': return COLON;
        case '.': return STOP;
        case '=': return EQUALS;
        case '(': return OPEN_BRACKET;
        case ')': return CLOSE_BRACKET;
        case '[': return OPEN_SQUARE;
        case ']': return CLOSE_SQUARE;
        case ',': return COMMA;
        case '+': return PLUS;
        case '-': return MINUS;
        case '*': return STAR;
        case '/': return SLASH;
        case '>': return GREATER;
        case '<': return LESS;
        case '%': return PERCENT;
        case '\'': return APOSTROPHE;

        case '!': return INCOMPLETE;

        default: break;
    }

    // No valid token type found for this repr
    return -1;
}

/**
 * @brief Prints a sentence with the key information of every token in the token list
 * 
 * @param tokens A list of tokens to print the info of
 */
void print_tokens(TokenList tokens) {
    for (size_t i = 0; i < tokens.length; i++) {
        const Token t = tokens.elems[i];
        switch (t.token_type) {
            case EOP:
                printf("Token at (%04d, %04d) EOP\n", t.line, t.col);   
                break;
            
            case IDENTIFIER:
                printf("Token at (%04d, %04d) type IDENTIFIER '%s'\n", t.line, t.col, t.repr);   
                break;

            case INTEGER:
            case REAL:
                printf("Token at (%04d, %04d) type CONSTANT '%s'\n", t.line, t.col, t.repr);   
                break;

            case LET_KEYWORD:
            case DIF_KEYWORD:
            case NDIF_KEYWORD:
            case IF_KEYWORD:
            case THEN_KEYWORD:
            case ELSE_KEYWORD:
            case NOT_KEYWORD:
            case AND_KEYWORD:
            case OR_KEYWORD:
                printf("Token at (%04d, %04d) type KEYWORD '%s'\n", t.line, t.col, t.repr);
                break;

            case OPEN_BRACKET:
            case CLOSE_BRACKET:
            case OPEN_SQUARE:
            case CLOSE_SQUARE:
                printf("Token at (%04d, %04d) type BRACKET '%s'\n", t.line, t.col, t.repr);
                break;

            case LESS:
            case LEQ:
            case GREATER:
            case GEQ:
            case DOUBLE_EQUALS:
            case EQUALS:
            case PLUS:
            case COLON:
            case MINUS:
            case STAR:
            case RIGHT_ARROW:
            case SLASH:
            case NOT_EQUALS:
            case APOSTROPHE:
            case PERCENT:
                printf("Token at (%04d, %04d) type OPERATOR '%s'\n", t.line, t.col, t.repr);
                break;

            case DOUBLE_COLON:
            case DOUBLE_STAR:
            case COMMA:
            case STOP:
                printf("Token at (%04d, %04d) type MISC '%s'\n", t.line, t.col, t.repr);
                break;
            
            default:
                printf("Token at (%04d, %04d) type UNKNOWN '%s'\n", t.line, t.col, t.repr);
                break;
        }
    }
}

/**
 * @brief Tokenises the contents of a given file and returns a list of tokens
 * 
 * @param file Pointer to the file to tokenise
 * @return TokenList* Vector of tokens found in the file
 */
TokenList* tokenise(void* input, int (*reader)(void*)) {
    // Initialise variables
    uint32_t line = 1,  token_line = 1;
    uint32_t col = 1,   token_col = 1;
    char* repr = malloc(MAX_TOKEN_LENGTH);
    size_t repr_index = 0;

    TokenList* tokens = new_token_list(-1);

    // Scan each character in the file and tokenise it with a maximum munch approach
    int c;
    while ((c = reader(input)) != EOF) {
        // Update the line and col for the next token if no token in progress
        if (repr_index == 0) {
            token_line = line;
            token_col = col;
        }

        // Append this character to the repr string
        repr[repr_index] = c;
        repr[repr_index + 1] = '\0';
        repr_index++;

        // Check if this repr remains a valid token and continue in the loop if yes
        // If an incomplete token is found, then keep scanning forward without pushing a new token or backtracking
        TokenType t_type = get_token_type(repr);
        if (t_type != INVALID) {
            col++;
            continue;
        }
        
        // Otherwise, backtrack 1 character and add the previous repr as a token to the vector
        repr[repr_index - 1] = '\0';
        t_type = get_token_type(repr);
        if (strlen(repr) > 0) {
            Token new_t = new_token(token_line, token_col, repr, t_type);
            add_token(tokens, new_t);
        }

        // If the new character is a space, ignore, else reset the repr buffer and start a new token
        if (isspace(c)) {
            repr[0] = '\0';
            repr_index = 0;
        } else {
            repr[0] = c;
            repr[1] = '\0';
            repr_index = 1;
        } 

        // Handle newline if necessary and increment column counter
        if (c == '\n') {
            line++;
            col = 1;
        } else {
            col++;
        }
    }

    // Add any remaining token before terminating
    if (repr_index > 0) {
        TokenType t_type = get_token_type(repr);
        if (t_type == INVALID || t_type == INCOMPLETE) {
            fprintf(stderr,
                "Invalid or incomplete token '%s' at line %d, col %d!\n",
                repr, token_line, token_col
            );
            exit(-1);
        }

        add_token(tokens, new_token(token_line, token_col, repr, t_type));
    }

    free(repr);

    // Add the End of Program token
    Token eop_token = new_token(line, col, "", EOP);
    add_token(tokens, eop_token);

    return tokens;
}

static int read_file(void* input) {
    return fgetc((FILE*) input);
}

TokenList* tokenise_file(void* file) {
    return tokenise(file, read_file);
}

static int read_string(void* input) {
    const char** cursor = input;
    if (**cursor == '\0')
        return EOF;

    return (unsigned char) *(*cursor)++;
}

TokenList* tokenise_string(const char* str) {
    const char* cursor = str;
    return tokenise(&cursor, read_string);
}

void free_tokens(TokenList* tokens) {
    for (size_t i = 0; i < tokens->length; i++)
        free(tokens->elems[i].repr);
    
    free(tokens->elems);
    free(tokens);
}
