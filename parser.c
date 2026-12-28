#include "parser.h"
#include "types.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Represents the binding power of a binary operation such as +, -, or *.
 */
struct binding_powers {
    int16_t left;
    int16_t right;
};

/**
 * @brief Contains the binding powers of the hitherto implemented operations s.t. lower numbers
 * come higher in the parse tree.
 */
static const struct binding_powers binding_table[20] = {
    [OR_PO]    = {1, 2},
    [AND_PO]   = {3, 4},
    [EQ_PO]    = {5, 6},
    [NEQ_PO]   = {5, 6},
    [LT_PO]    = {7, 8},
    [GT_PO]    = {7, 8},
    [LTE_PO]   = {7, 8},
    [GTE_PO]   = {7, 8},
    [ADD_PO]   = {9, 10},
    [SUB_PO]   = {9, 10},
    [MUL_PO]   = {11, 12},
    [DIV_PO]   = {11, 12},
    [MOD_PO]   = {11, 12},
    [POWER_PO] = {13, 13}, 
    [APPLY_PO] = {15, 16},
    [NOT_PO]   = {-1, 17},
    [CONDITIONAL_PO] = {-1, 17}
};

/**
 * @brief Aligns the given pointer so that it works with the given memory alignment boundaries.
 *  
 * @param ptr The pointer to align
 * @param alignment The alignment to align with
 * @return uintptr_t 
 */
uintptr_t align_forward(uintptr_t ptr, size_t alignment) {
    uintptr_t p, a, modulo;
    if (!is_power_of_two(alignment))
        return 0;

    p = ptr;
    a = (uintptr_t)alignment;
    modulo = p & (a - 1);

    if (modulo)
        p += a - modulo;

    return p;
}

/**
 * @brief Initialises an arena in which to store allocated memory dedicated to the parse tree.
 * 
 * @param size The size (in bytes) of the memory to allocate, defaults to PARSE_ARENA_DEFAULT_SIZE
 * if 0
 * @return ParseArena* 
 */
ParseArena* init_arena(size_t size) {
    if (size == 0)
        size = PARSE_ARENA_DEFAULT_SIZE;

    ParseArena* arena = malloc(sizeof(ParseArena));
    if (arena == NULL) {
        fprintf(stderr, "Could not allocate memory for arena struct.\n");
        exit(EXIT_FAILURE);
    }

    arena->arena = malloc(size);
    if (arena->arena == NULL) {
        fprintf(stderr, "Could not allocate memory for arena buffer.\n");
        exit(EXIT_FAILURE);
    }

    arena->offset = 0;
    arena->size = size;
    arena->full = false;
    arena->next = NULL;
    return arena;
}

/**
 * @brief Makes an allocation adjusted for a given alignment
 * 
 * @param arena The arena in which to make the allocation
 * @param size The size of the allocation in bytes
 * @param alignment The alignment of the allocation
 * @return void* 
 */
void* arena_alloc_aligned(ParseArena* arena, size_t size, size_t alignment) {
    if (arena->full)
        return arena_alloc_aligned(arena->next, size, alignment);

    uintptr_t curr_ptr = (uintptr_t)arena->arena + (uintptr_t)arena->offset;
    uintptr_t offset = align_forward(curr_ptr, alignment);
    offset -= (uintptr_t)arena->arena;

    if (offset + size > arena->size) {
        arena->next = init_arena(arena->size * 2);
        arena->full = true;
        return arena_alloc_aligned(arena->next, size, alignment);
    }

    void* ptr = (uint8_t*) arena->arena + offset;
    arena->offset = offset + size;
    return ptr;
}

/**
 * @brief Allocates a ParseNode within the given arena and returns a pointer to it, aligned to the
 * default alignment.
 * 
 * @param arena The arena to allocate within
 * @return ParseNode* 
 */
ParseNode* malloc_node(ParseArena* arena) {
    return (ParseNode*) arena_alloc_aligned(arena, sizeof(ParseNode), DEFAULT_ALIGNMENT);
}

/**
 * @brief Allocates memory in an arena of a specified size aligned to the default alignment.
 * 
 * @param arena The arena to allocate within
 * @param size The amount of memory to allocate, in bytes
 * @return void* 
 */
void* alloc_arena(ParseArena* arena, size_t size) {
    return (ParseNode*) arena_alloc_aligned(arena, size, DEFAULT_ALIGNMENT);
}

/**
 * @brief Frees the given arena and all its memory
 * 
 * @param arena The arena to free, must not be used hereafter
 */
void free_arena(ParseArena* arena) {
    if (arena->next != NULL)
        free_arena(arena->next);

    free(arena->arena);
    free(arena);
}

char* get_op_str(ParserOperation op) {
    switch (op) {
        case GT_PO: return ">";
        case LT_PO: return "<";
        case GTE_PO: return ">=";
        case LTE_PO: return "<=";
        case EQ_PO: return "==";
        case NEQ_PO: return "!=";
        case AND_PO: return "AND";
        case OR_PO: return "OR";
        case NOT_PO: return "NOT";
        case ADD_PO: return "+";
        case SUB_PO: return "-";
        case MUL_PO: return "*";
        case DIV_PO: return "/";
        case MOD_PO: return "%";
        case POWER_PO: return "**";
        case CONDITIONAL_PO: return "IF";
        case APPLY_PO: return "APPLY";
        default: return NULL;
    }
}

/**
 * @brief Recursively prints a given parse tree
 * 
 * @param tree The node of the parse tree to print
 * @param depth Levels of indentation to print with
 */
void print_parse_tree(ParseNode tree, size_t depth) {
    for (size_t i = 0; i < depth; i++) {
        printf("  ");
    }
    
    switch (tree.node_type) {
        case ASSIGNMENT_N:
            printf("ASSIGN %s :: %s = \n", tree.traits.var_name, get_type_str(*tree.traits.assignment_type));
            print_parse_tree(*tree.traits.assignment_expr, depth + 1);
            print_parse_tree(*tree.traits.assignment_cont, depth + 1);
            break;

        case FUNCTION_N:
            printf("FUNC %s: %s\n", tree.traits.param_name, get_type_str(tree.type));
            print_parse_tree(*tree.traits.func_body, depth + 1);
            break;

        case UNARY_OP_N:
            printf("OP: %s\n", get_op_str(tree.traits.unary_op));
            print_parse_tree(*tree.traits.unary_arg, depth + 1);
            break;

        case BINARY_OP_N:
            printf("OP: %s\n", get_op_str(tree.traits.binary_op));
            print_parse_tree(*tree.traits.binary_left, depth + 1);
            print_parse_tree(*tree.traits.binary_right, depth + 1);
            break;

        case CONDITIONAL_N:
            printf("IF:\n");
            print_parse_tree(*tree.traits.condition, depth + 1);
            print_parse_tree(*tree.traits.true_value, depth + 1);
            print_parse_tree(*tree.traits.false_value, depth + 1);
            break;

        case INTEGER_N:
            printf("INT %lld\n", tree.traits.int_atom);
            break;

        case FLOAT_N:
            printf("REAL %lf\n", tree.traits.real_atom);
            break;

        case IDENTIFIER_N:
            printf("IDENTIFIER %s\n", tree.traits.identifier);
            break;
        
        default:
            printf("UNKNOWN NODE TYPE %d!\n", tree.node_type);
            break;
    }
}

/**
 * @brief Checks that the type of a token matches a given type and exits the program if not
 * 
 * @param token The token whose type needs checking
 * @param type The type to check against
 */
void assert_token_type(Token token, TokenType type) {
    if (token.token_type == type)
        return;

    fprintf(
        stderr, "Token %s on line %d, col %d is not of the correct type, expected %d!\n", 
        token.repr, token.line, token.col,
        type
    );
    exit(-1);
}

/**
 * @brief Parses a type from a stream of tokens
 * 
 * @param tokens The stream of tokens prefixed with the type to be parsed - is modified as a side-effect
 * @return ParseType* Ptr to a struct representing the type recursively
 * 
 * @warning Will exit the program if a syntax error is found.
 */
ParseType* parse_type(TokenList* tokens, ParseArena* arena) {
    Token next_token = pop_token(tokens);

    // Get the type, which could be a parameter
    assert_token_type(next_token, IDENTIFIER);
    ParseTypeBase base = VOID_T;
    if (strcmp(next_token.repr, "int") == 0)
        base = INTEGER_T;
    else if (strcmp(next_token.repr, "real") == 0)
        base = REAL_T;
    else if (strcmp(next_token.repr, "dual") == 0)
        base = HYPER_T;
    else if (strcmp(next_token.repr, "void") == 0)
        base = VOID_T;
    else {
        fprintf(stderr, 
            "Found invalid base type '%s' on line %d, col %d!", 
            next_token.repr, next_token.line, next_token.col
        );
        exit(-1);
    }
 
    ParseType* base_type = (ParseType*) alloc_arena(arena, sizeof(*base_type));
    *base_type = (ParseType) {
        .base = base,
        .start_line = next_token.line,
        .start_col = next_token.col,
        .end_line = next_token.line,
        .end_col = next_token.col + next_token.length
    };
    
    // This is not a function signature
    next_token = peek_token(*tokens, 1);
    if (next_token.token_type != IDENTIFIER && next_token.token_type != RIGHT_ARROW)
        return base_type;

    // Process optional parameter name, '_' counts as a void name
    char* param_id = NULL;
    if (next_token.token_type == IDENTIFIER) {
        next_token = pop_token(tokens);
        if (strcmp(next_token.repr, "_") != 0) {
            param_id = alloc_arena(arena, strlen(next_token.repr) + 1);
            strcpy(param_id, next_token.repr);
        }
    }

    next_token = pop_token(tokens);
    assert_token_type(next_token, RIGHT_ARROW);

    // This is a function signature
    ParseType* child = parse_type(tokens, arena);
    ParseType* type = (ParseType*) alloc_arena(arena, sizeof(*base_type));
    type->base = FUNCTION_T; 
    type->param_type = base_type;
    type->child = child;
    type->param_name = param_id;
    type->start_line = next_token.line;
    type->start_col = next_token.col;
    type->end_line = child->end_line; 
    type->end_col = child->end_col;

    return type;
}

/**
 * @brief Parses the expression of a function using `parse`, but adds and removes the parameters' and function's
 * symbols from the symbol table to make them available only within the expression.
 * 
 * @param tokens The stream of tokens to get the expression from
 * @param signature The type signature of the function itself
 * @param LET_TOKEN The first token used in the definition of the function, should be a `let` token 
 * @param FUNC_ID The name of the function for use in its symbol
 * @return ParseNode* 
 * 
 * @todo Add anonymous functions, maybe of the form `ANON := \ <IDENTIFIER> :: <TYPE> = <EXPRESSION>`
 */
ParseNode* parse_func_expr(TokenList* tokens, ParseType* signature, const Token LET_TOKEN, SymbolTable* symbols, ParseArena* arena) {
    // Add symbol to symbol table externally
    if (signature->base != FUNCTION_T || signature->param_name == NULL)
        return parse(tokens, symbols, arena);

    add_symbol(symbols, LET_TOKEN.line, LET_TOKEN.col, *signature->param_type, signature->param_name, NULL);
    ParseNode* child_node = parse_func_expr(tokens, signature->child, LET_TOKEN, symbols, arena);
    remove_symbol(symbols, signature->param_name);

    if (!assert_type_eq(*signature->child, child_node->type)) {
        fprintf(stderr, "Function does not return the correct type on line %d, col %d\n", LET_TOKEN.line, LET_TOKEN.col);
        exit(-1);
    }

    ParseNode* node = malloc_node(arena);
    *node = (ParseNode) {
        .start_line = LET_TOKEN.line,
        .start_col = LET_TOKEN.col,
        .end_line = child_node->end_line,
        .end_col = child_node->end_col,
        .node_type = FUNCTION_N,
        .type = (ParseType) { .base = FUNCTION_T, .param_type = signature->param_type, .child = signature->child },
        .traits = (ParseTraits) { 
            .param_name = signature->param_name, 
            .func_body = child_node,
            .symbols = copy_symbols(symbols) // TODO: manage this allocation
        }
    };

    return node;
}

/**
 * @brief Parses an assignment of the form `ASSIGNMENT := let <IDENTIFIER> :: <TYPE> = <EXPRESSION> . <EXPRESSION>`
 * and returns a ParseNode representing that assignment.
 * 
 * @param tokens A stream of tokens represeting the program which starts with the tokens of the assignment and which
 * is modified by the function.
 * @param let_token The first token of the assignment which is popped outside the function.
 * @return ParseNode* Ptr to the parse node representing the assignment.
 * 
 * @warning Will exit the program if a syntax error is found.
 */
ParseNode* parse_assignment(SymbolTable* symbols, ParseArena* arena, TokenList* tokens, const Token LET_TOKEN) {
    // Pop the let token
    assert_token_type(LET_TOKEN, LET_KEYWORD);

    const Token IDENTIFIER_TOKEN = pop_token(tokens);
    assert_token_type(IDENTIFIER_TOKEN, IDENTIFIER);

    const Token TYPE_MARKER = pop_token(tokens);
    assert_token_type(TYPE_MARKER, DOUBLE_COLON);

    ParseType* signature = parse_type(tokens, arena);

    const Token EQUALS_OP = pop_token(tokens);
    assert_token_type(EQUALS_OP, EQUALS);
    
    // Permit recursion by only adding id to the symbol table if the type is a function so that functions
    // can be defined in terms of themselves, but not variables, when the variable is added to the table
    // after parsing
    ParseNode* expression;
    if (signature->base == FUNCTION_T && signature->param_name != NULL) {
        add_symbol(symbols, LET_TOKEN.line, LET_TOKEN.col, *signature, IDENTIFIER_TOKEN.repr, NULL);
        expression = parse_func_expr(tokens, signature, LET_TOKEN, symbols, arena);
    }
    else {
        expression = parse(tokens, symbols, arena);
        add_symbol(symbols, LET_TOKEN.line, LET_TOKEN.col, *signature, IDENTIFIER_TOKEN.repr, NULL);
    }

    // Typecheck that functions' expressions are the correct return type and that simple
    // variables have a correctly typed expression
    if (!assert_type_eq(*signature, expression->type)) {
        fprintf(stderr, 
            "Value of type %s cannot be assigned to variable of type %s at line %d, col %d\n",
            get_type_str(*signature), get_type_str(expression->type), LET_TOKEN.line, LET_TOKEN.col
        );
        exit(-1);
    }

    const Token DOT_TOKEN = pop_token(tokens);
    assert_token_type(DOT_TOKEN, STOP);
        
    ParseNode* continuation = parse(tokens, symbols, arena);
    remove_symbol(symbols, IDENTIFIER_TOKEN.repr);

    ParseTraits traits;
    traits.assignment_type = signature;
    traits.assignment_expr = expression;
    traits.assignment_cont = continuation;

    // char* var_name = calloc(strlen(IDENTIFIER_TOKEN.repr) + 1, sizeof(char));
    char* var_name = alloc_arena(arena, strlen(IDENTIFIER_TOKEN.repr) + 1);
    strcpy(var_name, IDENTIFIER_TOKEN.repr);
    traits.var_name = var_name;

    ParseNode* node = malloc_node(arena);
    node->start_line = LET_TOKEN.line;
    node->start_col = LET_TOKEN.col;
    node->end_line = continuation->end_line;
    node->end_col = continuation->end_col;
    node->node_type = ASSIGNMENT_N;
    node->type = continuation->type;
    node->traits = traits;

    return node;
}

/**
 * @brief Takes a token which should represent a literal and then return a ptr to a parse node representing it.
 * 
 * @param token The token representing the literal
 * @return ParseNode* A ptr to the node representing the literal
 * 
 * @warning Will terminate the program if a non-literal token is found
 */
ParseNode* parse_literal(Token token, SymbolTable* symbols, ParseArena* arena) {
    // Initialise and populate a node to represent the literal
    ParseType type = { -1, NULL, NULL, NULL, token.line, token.col, token.line, token.col + token.length };
    ParseNode* node = malloc_node(arena);
    node->type = type;
    node->start_line = token.line;
    node->end_line = token.line;
    node->start_col = token.col;
    node->end_col = token.col + token.length;

    char* ENDPTR = token.repr + token.length - 1;
    if (token.token_type == INTEGER) {
        node->traits.int_atom = strtol(token.repr, &ENDPTR, 10);
        node->type = (ParseType) { INTEGER_T, .child = NULL, .param_type = NULL };
        node->node_type = INTEGER_N;
    } else if (token.token_type == REAL) {
        node->traits.real_atom = strtod(token.repr, &ENDPTR);
        node->type = (ParseType) { REAL_T, .child = NULL, .param_type = NULL };
        node->node_type = FLOAT_N;
    } else if (token.token_type == IDENTIFIER) {
        SymbolTableRow* symbol = get_symbol(symbols, token.repr);
        if (symbol == NULL) {
            fprintf(stderr, "Undefined variable %s at line %d, col %d!\n", token.repr, token.line, token.col);
            exit(-1);
        }

        const size_t ID_LEN = strlen(token.repr) + 1;
        node->traits.identifier = alloc_arena(arena, ID_LEN);
        memcpy(node->traits.identifier, token.repr, ID_LEN);
        node->type = symbol->type;

        node->node_type = IDENTIFIER_N;
    } else {
        fprintf(stderr, "Unrecognised literal '%s' at line %d, col %d!\n", token.repr, token.line, token.col);
        exit(-1);
    }

    return node;
}

/**
 * @brief Get the parser op object from the given token type
 * 
 * @param token The token to convert to a ParserOperation
 * @return ParserOperation 
 */
ParserOperation get_parser_op(Token token) {
    switch (token.token_type){
        case PLUS: return ADD_PO;
        case MINUS: return SUB_PO;
        case STAR: return MUL_PO;
        case SLASH: return DIV_PO;
        case PERCENT: return MOD_PO;
        case DOUBLE_STAR: return POWER_PO;     
        case OR_KEYWORD: return OR_PO;
        case AND_KEYWORD: return AND_PO;
        case DOUBLE_EQUALS: return EQ_PO;
        case NOT_EQUALS: return NEQ_PO;
        case LESS: return LT_PO;
        case GREATER: return GT_PO;
        case LEQ: return LTE_PO;
        case GEQ: return GTE_PO;
        case NOT_KEYWORD: return NOT_PO;
        case IF_KEYWORD: return CONDITIONAL_PO;
        default: return UNKNOWN_PO;
    }
}

/**
 * @brief Creates a new ParseNode based on the operation and arguments given for a binary operation
 * 
 * @param op The operation being used
 * @param lhs The expression of the left argument of the operation
 * @param rhs The expression of the right argument of the operation
 * @return ParseNode* ParseNode* The resulting node
 */
ParseNode* new_binary_op_node(ParserOperation op, ParseNode* lhs, ParseNode* rhs, ParseArena* arena) {
    ParseTraits traits;
    traits.binary_left = lhs;
    traits.binary_right = rhs;
    traits.binary_op = op;

    // Check the operands are of the right (same) type
    if (!assert_type_eq(lhs->type, rhs->type)) {
        fprintf(stderr, 
            "Invalid types %s and %s for operation at line %llu, col %llu\n", 
            get_type_str(lhs->type), get_type_str(rhs->type),
            lhs->start_line, lhs->start_col
        );
        exit(-1);
    }

    // Binary comparative operations will always output an integer
    ParseType node_type = { 0 };
    switch (op) {
    case EQ_PO:
    case NEQ_PO:
    case LT_PO:
    case GT_PO:
    case LTE_PO:
    case GTE_PO:
    case AND_PO:
    case OR_PO:
        node_type.base = INTEGER_T;
        node_type.start_line = lhs->start_line;
        node_type.start_col = lhs->start_col;
        node_type.end_line = rhs->end_line;
        node_type.end_col = rhs->end_col;
        break;
    
    default:
        node_type = lhs->type;
        break;
    }

    ParseNode* new_node = malloc_node(arena);
    new_node->node_type = BINARY_OP_N;
    new_node->type = node_type;
    new_node->start_line = lhs->start_line;
    new_node->start_col = lhs->start_col;
    new_node->end_col = rhs->end_col;
    new_node->end_line = rhs->end_line;
    new_node->traits = traits;

    return new_node;
}

/**
 * @brief Creates a new ParseNode based on the operation and argument given for a unary operation
 * 
 * @param t The token representing the unary operation
 * @param op The ParserOperation representing the unary operation
 * @param arg The expression passed an an argument to the operation
 * @return ParseNode* The resulting node
 * 
 * @todo Maybe merge the `t` and `arg` params and handle them inside the function?
 * @todo Make sure only numeric types go here
 */
ParseNode* new_unary_op_node(Token t, ParserOperation op, ParseNode* arg, ParseArena* arena) {
    ParseTraits traits;
    traits.unary_arg = arg;
    traits.unary_op = op;

    ParseType type = arg->type;
    if (op == NOT_PO)
        type.base = INTEGER_T;

    ParseNode* new_node = malloc_node(arena);
    new_node->node_type = UNARY_OP_N;
    new_node->type = type;
    new_node->start_line = t.line;
    new_node->start_col = t.col;
    new_node->end_col = arg->end_col;
    new_node->end_line = arg->end_line;
    new_node->traits = traits;

    return new_node;
}

/**
 * @brief Creates a new ParseNode to represent a conditional operation
 * 
 * @param tokens The stream of tokens to parse which is modified as a side-effect
 * @param t The original if token used to locate this node
 * @return ParseNode* 
 */
ParseNode* parse_conditional(TokenList* tokens, Token t, SymbolTable* symbols, ParseArena* arena) {
    ParseNode* condition = parse_expr(symbols, arena, tokens, 0);
    if (condition->type.base != INTEGER_T && condition->type.base != REAL_T) {
        fprintf(stderr, 
            "Condition is not an integer at line %llu, col %llu!", 
            condition->start_line, condition->start_col
        );
        exit(-1);
    }

    Token next = pop_token(tokens);
    assert_token_type(next, THEN_KEYWORD);
    ParseNode* true_branch = parse_expr(symbols, arena, tokens, 0);

    next = pop_token(tokens);
    assert_token_type(next, ELSE_KEYWORD);
    ParseNode* false_branch = parse_expr(symbols, arena, tokens, 0);

    ParseTraits traits;
    traits.condition = condition;
    traits.true_value = true_branch;
    traits.false_value = false_branch;
    if (!assert_type_eq(true_branch->type, false_branch->type)) {
        fprintf(stderr, 
            "Condition branches must have the same type %llu, col %llu!", 
            condition->start_line, condition->start_col
        );
        exit(-1);
    }

    ParseNode* new_node = malloc_node(arena);
    new_node->node_type = CONDITIONAL_N;
    new_node->type = true_branch->type;
    new_node->start_line = t.line;
    new_node->start_col = t.col;
    new_node->end_col = false_branch->end_col;
    new_node->end_line = false_branch->end_line;
    new_node->traits = traits;

    return new_node;
}

/**
 * @brief True if the token could be the first token on the right side of an application operation
 * 
 * @param token The token to check
 * @return true 
 * @return false 
 */
bool is_application_arg(Token token) {
    switch (token.token_type) {
        case IDENTIFIER:
        case INTEGER:
        case REAL:
        case OPEN_BRACKET:
            return true;

        default:
            return false;
    }
}

/**
 * @brief Generates a parse node for a given left and right hand side, typechecking that the application is valid (i.e.)
 * that the left side is a function whose next parameter is the same type as the right side, and then returns a node
 * with the child type of the function type.
 * 
 * @param lhs The left side argument, must be a function type
 * @param rhs The right side argument, can be any type provided it is the correct type for the parameter
 * @return ParseNode* 
 */
ParseNode* new_application_node(ParseNode* lhs, ParseNode* rhs, ParseArena* arena) {
    // Check that the left side is a function
    if (lhs->type.base != FUNCTION_T) {
        fprintf(stderr, 
            "Cannot apply a non-function expression at line %llu, col %llu!\n", 
            lhs->start_line, lhs->start_col
        );
        exit(-1);
    }

    // Check that the right side is the right type for the next parameter
    if (!assert_type_eq(*lhs->type.param_type, rhs->type)) {
        fprintf(stderr,
            "Function expected argument of type %s, but received %s at line %llu, col %llu!\n",
            get_type_str(*lhs->type.param_type),
            get_type_str(rhs->type),
            lhs->start_line, lhs->start_col
        );
        exit(-1);
    }
    
    // Initialise and populate the parse node
    ParseNode* node = malloc_node(arena);
    if (node == NULL) {
        fprintf(stderr, "Could not allocate parse node at line %llu, col %llu\n", lhs->start_line, lhs->start_col);
        exit(-1);
    }

    node->node_type = BINARY_OP_N;
    node->type = *lhs->type.child;

    node->start_line = lhs->start_line;
    node->start_col = lhs->start_col;
    node->end_line = rhs->end_line;
    node->end_col = rhs->end_col;

    node->traits.binary_op = APPLY_PO;
    node->traits.binary_left = lhs;
    node->traits.binary_right = rhs;

    return node;
}

/**
 * @brief Uses pratt parsing to parse expressions
 * 
 * @param tokens The stream of tokens to parse which is modified as a side-effect
 * @param min_bp The minimum binding power which is a recursive parameter initially 0
 * @return ParseNode* Pointer to the head node of the resulting expression
 * 
 * @warning Will crash the program if an invalid expression is found
 */
ParseNode* parse_expr(SymbolTable* symbols, ParseArena* arena, TokenList* tokens, uint16_t min_bp) {
    Token next = pop_token(tokens);

    // Handle the special cases of prefix operators and parentheses
    ParseNode* lhs;
    if (next.token_type == OPEN_BRACKET) {
        lhs = parse_expr(symbols, arena, tokens, 0);
        next = pop_token(tokens);
        assert_token_type(next, CLOSE_BRACKET);
    } else if (next.token_type == NOT_KEYWORD || next.token_type == MINUS || next.token_type == PLUS) {
        int op = get_parser_op(next);
        lhs = parse_expr(symbols, arena, tokens, binding_table[op].right);
        lhs = new_unary_op_node(next, op, lhs, arena);
    } else if (next.token_type == IF_KEYWORD) {
        lhs = parse_conditional(tokens, next, symbols, arena);
    } else if (next.token_type == LET_KEYWORD) {
        lhs = parse_assignment(symbols, arena, tokens, next);
    } else {
        lhs = parse_literal(next, symbols, arena);
    }

    // Run the main body of the pratt parser
    while (true) {
        next = peek_token(*tokens, 1);
        // Handle a possible application argument (left associative)
        if (is_application_arg(next)) {
            if (binding_table[APPLY_PO].left < min_bp)
                break;

            ParseNode* rhs = parse_expr(symbols, arena, tokens, binding_table[APPLY_PO].right);
            lhs = new_application_node(lhs, rhs, arena);
            continue;
        }

        int op = get_parser_op(next);
        if (op < 0) 
            break;

        struct binding_powers bp = binding_table[op];
        if (bp.left < min_bp)
            break;
        else
            pop_token(tokens);

        ParseNode* rhs = parse_expr(symbols, arena, tokens, bp.right);
        lhs = new_binary_op_node(op, lhs, rhs, arena);
    }

    return lhs;
}

/**
 * @brief The main entry point for parsing a program or a given expression from a list of tokens.
 * 
 * @param tokens The list of tokens to parse which is modified as a side-effect.
 * @return ParseNode* The root node of the produced parse tree.
 */
ParseNode* parse(TokenList* tokens, SymbolTable* symbols, ParseArena* arena) {
    const Token NEXT_TOKEN = peek_token(*tokens, 1);
    switch (NEXT_TOKEN.token_type) {
        case LET_KEYWORD:
        case IDENTIFIER:
        case INTEGER:
        case REAL:
        case OPEN_BRACKET:
        case NOT_KEYWORD:
        case IF_KEYWORD:
        case MINUS:
        case PLUS:
            return parse_expr(symbols, arena, tokens, 0);
        
        default:
            fprintf(
                stderr, "Could not parse token '%s' on line %d, col %d.\n", 
                NEXT_TOKEN.repr, NEXT_TOKEN.line, NEXT_TOKEN.col
            );
            exit(-1);
    }
}
