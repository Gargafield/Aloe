
#include "Aloe/Parser.h"
#include "Aloe/stb_ds.h"

#include <stdio.h>

void parser_init(Parser* parser, const char* input, size_t length) {
    lexer_init(&parser->lexer, input, length);
}

void parser_init_from_lexer(Parser* parser, Lexer* lexer) {
    parser->lexer = *lexer;
}

#define PARSER_ASSERT(condition, err_message) \
    do { \
        if (!(condition)) { \
            *error_message = err_message; \
            return NULL; \
        } \
    } while (0)

AstNode* parse_expression(Parser* parser, ExpressionPrecedence precedence, const char** error_message);
AstNode** parse_block(Parser* parser, const char** error_message);

bool parser_eat_semicolon(Parser* parser, const char** error_message) {
    Token semicolon = lexer_peek_token(&parser->lexer);
    if (semicolon.type != TOKEN_SYMBOL_SEMICOLON) {
        *error_message = "Expected ';' after statement";
        return false;
    }
    lexer_skip_token(&parser->lexer, semicolon);
    return true;
}

AstNode** parse_call_arguments(Parser* parser, const char** error_message) {
    AstNode** arguments = NULL;

    while (!lexer_is_at_end(&parser->lexer))
    {
        Token next_token = lexer_peek_token(&parser->lexer);
        if (next_token.type == TOKEN_SYMBOL_RIGHT_PAREN) {
            lexer_skip_token(&parser->lexer, next_token);
            break;
        }

        AstNode* argument = parse_expression(parser, PREC_NONE, error_message);
        if (argument == NULL) {
            return NULL;
        }
        arrput(arguments, argument);

        next_token = lexer_peek_token(&parser->lexer);
        if (next_token.type == TOKEN_SYMBOL_COMMA) {
            lexer_skip_token(&parser->lexer, next_token);
        } else if (next_token.type != TOKEN_SYMBOL_RIGHT_PAREN) {
            PARSER_ASSERT(false, "Expected ',' or ')' after argument in a call statement");
            return NULL;
        }
    }

    return arguments;
}

AstNode* parse_call(Parser* parser, Token identifier, const char** error_message) {
    PARSER_ASSERT(identifier.type == TOKEN_IDENTIFIER, "Expected function identifier in function call expression");
    Token left_paren = lexer_next_token(&parser->lexer);
    PARSER_ASSERT(left_paren.type == TOKEN_SYMBOL_LEFT_PAREN, "Expected '(' after function identifier in function call expression");

    AstNode** arguments = parse_call_arguments(parser, error_message);
    if (arguments == NULL) {
        return NULL;
    }

    AstNode* result = parser_alloc((AstNode){
        .type = AST_EXPRESSION_CALL,
        .call = {
            .identifier = identifier,
            .arguments = arguments
        }
    });

    PARSER_ASSERT(result != NULL, "Failed to allocate memory for function call expression AST node");
    return result;
}

AstNode* parse_simple_expression(Parser* parser, const char** error_message) {
    Token next_token = lexer_peek_token(&parser->lexer);
    if (next_token.type == TOKEN_NUMBER) {
        lexer_skip_token(&parser->lexer, next_token);
        AstNode* result = parser_alloc((AstNode){
            .type = AST_EXPRESSION_NUMBER,
            .expression_number = {
                .value = next_token
            }
        });
        PARSER_ASSERT(result != NULL, "Failed to allocate memory for number expression AST node");
        return result;
    } else if (next_token.type == TOKEN_IDENTIFIER) {
        // Variable or function call
        lexer_skip_token(&parser->lexer, next_token);
        Token identifier = next_token;

        next_token = lexer_peek_token(&parser->lexer);
        if (next_token.type == TOKEN_SYMBOL_LEFT_PAREN) {
            // Function call
            AstNode* result = parse_call(parser, identifier, error_message);
            if (result == NULL) {
                return NULL;
            }
            return result;
        } else {
            // Variable
            AstNode* result = parser_alloc((AstNode){
                .type = AST_EXPRESSION_VARIABLE,
                .expression_variable = {
                    .identifier = identifier
                }
            });

            PARSER_ASSERT(result != NULL, "Failed to allocate memory for variable expression AST node");
            return result;
        }
    } else if (next_token.type == TOKEN_SYMBOL_LEFT_PAREN) {
        // Grouping
        lexer_skip_token(&parser->lexer, next_token);
        AstNode* expression = parse_expression(parser, PREC_NONE, error_message);
        if (expression == NULL) {
            return NULL;
        }

        Token right_paren = lexer_next_token(&parser->lexer);
        PARSER_ASSERT(right_paren.type == TOKEN_SYMBOL_RIGHT_PAREN, "Expected ')' after expression in grouping");

        AstNode* result = parser_alloc((AstNode){
            .type = AST_EXPRESSION_GROUPING,
            .expression_grouping = {
                .expression = expression
            }
        });

        PARSER_ASSERT(result != NULL, "Failed to allocate memory for grouping expression AST node");
        return result;
    } else {
        PARSER_ASSERT(false, "Unexpected token at the beginning of an expression");
        return NULL;
    }
}

// https://en.wikipedia.org/w/index.php?title=Order_of_operations&oldid=1349761492#Programming_languages
AstNode* parse_expression(Parser* parser, ExpressionPrecedence precedence, const char** error_message) {
    Token next_token = lexer_peek_token(&parser->lexer);
    AstNode* left = NULL;
    if (next_token.type == TOKEN_OPERATOR_MINUS && precedence <= PREC_UNARY) {
        lexer_skip_token(&parser->lexer, next_token);
        AstNode* operand = parse_expression(parser, PREC_UNARY, error_message);
        if (operand == NULL) {
            return NULL;
        }

        left = parser_alloc((AstNode){
            .type = AST_EXPRESSION_UNARY,
            .expression_unary = {
                .operator = next_token,
                .operand = operand
            }
        });

        PARSER_ASSERT(left != NULL, "Failed to allocate memory for unary expression AST node");
    } else {
        left = parse_simple_expression(parser, error_message);
        if (left == NULL) {
            return NULL;
        }
    }

    while (!lexer_is_at_end(&parser->lexer)) {
        next_token = lexer_peek_token(&parser->lexer);
        ExpressionPrecedence next_precedence;
        switch (next_token.type) {
            case TOKEN_OPERATOR_EQUALITY:
            case TOKEN_OPERATOR_NOT_EQUAL:
                next_precedence = PREC_EQUALITY;
                break;
            case TOKEN_OPERATOR_LESS:
            case TOKEN_OPERATOR_LESS_EQUAL:
            case TOKEN_OPERATOR_GREATER:
            case TOKEN_OPERATOR_GREATER_EQUAL:
                next_precedence = PREC_COMPARISON;
                break;
            case TOKEN_OPERATOR_PLUS:
            case TOKEN_OPERATOR_MINUS:
                next_precedence = PREC_TERM;
                break;
            case TOKEN_OPERATOR_MULTIPLY:
            case TOKEN_OPERATOR_DIVIDE:
                next_precedence = PREC_FACTOR;
                break;
            default:
                return left; // No more binary operators, return the expression
        }

        if (next_precedence < precedence) {
            return left; // Next operator has lower precedence, return the expression
        }

        lexer_skip_token(&parser->lexer, next_token);

        AstNode* right = parse_expression(parser, next_precedence + 1, error_message);
        if (right == NULL) {
            return NULL;
        }

        left = parser_alloc((AstNode){
            .type = AST_EXPRESSION_BINARY,
            .expression_binary = {
                .operator = next_token,
                .left = left,
                .right = right
            }
        });

        PARSER_ASSERT(left != NULL, "Failed to allocate memory for binary expression AST node");
    }

    return left;
}

AstNode* parse_if_statement(Parser* parser, const char** error_message) {
    Token if_keyword = lexer_next_token(&parser->lexer);
    PARSER_ASSERT(if_keyword.type == TOKEN_KEYWORD_IF, "Expected 'if' keyword at the beginning of an if statement");

    Token left_paren = lexer_next_token(&parser->lexer);
    PARSER_ASSERT(left_paren.type == TOKEN_SYMBOL_LEFT_PAREN, "Expected '(' after 'if' keyword");

    AstNode* condition = parse_expression(parser, PREC_NONE, error_message);
    if (condition == NULL) {
        return NULL;
    }

    Token right_paren = lexer_next_token(&parser->lexer);
    PARSER_ASSERT(right_paren.type == TOKEN_SYMBOL_RIGHT_PAREN, "Expected ')' after condition expression in if statement");

    AstNode** then_branch = parse_block(parser, error_message);
    if (then_branch == NULL) {
        return NULL;
    }

    AstNode** else_branch = NULL;
    Token next_token = lexer_peek_token(&parser->lexer);
    if (next_token.type == TOKEN_KEYWORD_ELSE) {
        lexer_skip_token(&parser->lexer, next_token);
        else_branch = parse_block(parser, error_message);
        if (else_branch == NULL) {
            return NULL;
        }
    }

    AstNode* result = parser_alloc((AstNode){
        .type = AST_STATEMENT_IF,
        .statement_if = {
            .condition = condition,
            .then_branch = then_branch,
            .else_branch = else_branch
        }
    });

    PARSER_ASSERT(result != NULL, "Failed to allocate memory for if statement AST node");
    return result;
}

AstNode* parse_return_statement(Parser* parser, const char** error_message) {
    Token return_keyword = lexer_next_token(&parser->lexer);
    PARSER_ASSERT(return_keyword.type == TOKEN_KEYWORD_RETURN, "Expected 'return' keyword at the beginning of a return statement");

    AstNode* value = parse_expression(parser, PREC_NONE, error_message);
    if (value == NULL) {
        return NULL;
    } else if (!parser_eat_semicolon(parser, error_message)) {
        return NULL;
    }

    AstNode* result = parser_alloc((AstNode){
        .type = AST_STATEMENT_RETURN,
        .statement_return = {
            .value = value
        }
    });

    PARSER_ASSERT(result != NULL, "Failed to allocate memory for return statement AST node");
    return result;
}

AstNode* parse_assignment_statement(Parser* parser, const char** error_message) {
    Token identifier = lexer_next_token(&parser->lexer);
    PARSER_ASSERT(identifier.type == TOKEN_IDENTIFIER, "Expected identifier at the beginning of an assignment statement");

    Token equals = lexer_next_token(&parser->lexer);
    PARSER_ASSERT(equals.type == TOKEN_OPERATOR_ASSIGNMENT, "Expected '=' after identifier in an assignment statement");

    AstNode* value = parse_expression(parser, PREC_NONE, error_message);
    if (value == NULL) {
        return NULL;
    } else if (!parser_eat_semicolon(parser, error_message)) {
        return NULL;
    }

    AstNode* result = parser_alloc((AstNode){
        .type = AST_STATEMENT_ASSIGNMENT,
        .statement_assignment = {
            .identifier = identifier,
            .value = value
        }
    });

    PARSER_ASSERT(result != NULL, "Failed to allocate memory for assignment statement AST node");
    return result;
}

AstNode* parse_statement(Parser* parser, const char** error_message) {
    Token next_token = lexer_peek_token(&parser->lexer);
    switch (next_token.type) {
        case TOKEN_KEYWORD_FUNCTION:
            PARSER_ASSERT(false, "Function declarations are not allowed inside blocks");
            return NULL;
        case TOKEN_KEYWORD_IF:
            return parse_if_statement(parser, error_message);
        case TOKEN_KEYWORD_RETURN:
            return parse_return_statement(parser, error_message);
        case TOKEN_IDENTIFIER: {
            lexer_skip_token(&parser->lexer, next_token);
            Token next_next_token = lexer_peek_token(&parser->lexer);
            lexer_goto_token(&parser->lexer, next_token);

            if (next_next_token.type == TOKEN_SYMBOL_LEFT_PAREN) {
                AstNode* result = parse_call(parser, next_token, error_message);
                if (result == NULL) {
                    return NULL;
                } else if (!parser_eat_semicolon(parser, error_message)) {
                    return NULL;
                }
                result->type = AST_STATEMENT_CALL; // HACK: We reuse the expression call AST node for call statements, we just need to change the type.
                return result;
            } else {
                return parse_assignment_statement(parser, error_message);
            }
            break;
        }
        default:
            PARSER_ASSERT(false, "Unexpected token at the beginning of a statement");
            return NULL;
    }
}

AstNode** parse_block(Parser* parser, const char** error_message) {
    AstNode** block = NULL;

    Token left_brace = lexer_peek_token(&parser->lexer);

    if (left_brace.type != TOKEN_SYMBOL_LEFT_BRACE) {
        // Single statement block
        AstNode* statement = parse_statement(parser, error_message);
        if (statement == NULL) {
            return NULL;
        }
        
        arrput(block, statement);
        return block;
    }

    lexer_skip_token(&parser->lexer, left_brace);

    while (!lexer_is_at_end(&parser->lexer)) {
        Token next_token = lexer_peek_token(&parser->lexer);
        if (next_token.type == TOKEN_SYMBOL_RIGHT_BRACE) {
            lexer_skip_token(&parser->lexer, next_token);
            break;
        }

        AstNode* statement = parse_statement(parser, error_message);
        if (statement == NULL) {
            return NULL;
        } else if (statement->type == AST_STATEMENT_RETURN) {
            if (lexer_peek_token(&parser->lexer).type != TOKEN_SYMBOL_RIGHT_BRACE) {
                *error_message = "Unexpected tokens after return statement in block";
                return NULL;
            }
        }
        
        arrput(block, statement);
    }

    return block;
}    

AstNode* parse_declaration(Parser* parser, const char** error_message) {
    Token func_keyword = lexer_next_token(&parser->lexer);
    PARSER_ASSERT(func_keyword.type == TOKEN_KEYWORD_FUNCTION, "Expected 'function' keyword at the beginning of a function declaration");
    Token identifier = lexer_next_token(&parser->lexer);
    PARSER_ASSERT(identifier.type == TOKEN_IDENTIFIER, "Expected function name after 'function' keyword");
    Token left_paren = lexer_next_token(&parser->lexer);
    PARSER_ASSERT(left_paren.type == TOKEN_SYMBOL_LEFT_PAREN, "Expected '(' after function name");
    
    Token* parameters = NULL;
    Token next_token = lexer_next_token(&parser->lexer);
    while (next_token.type != TOKEN_SYMBOL_RIGHT_PAREN) {
        PARSER_ASSERT(next_token.type == TOKEN_IDENTIFIER, "Expected parameter name in function declaration");
        arrput(parameters, next_token);
        next_token = lexer_next_token(&parser->lexer);
        if (next_token.type == TOKEN_SYMBOL_COMMA) {
            next_token = lexer_next_token(&parser->lexer);
        } else if (next_token.type != TOKEN_SYMBOL_RIGHT_PAREN) {
            PARSER_ASSERT(false, "Expected ',' or ')' after parameter name in function declaration");
        }
    }

    AstNode** body = parse_block(parser, error_message);
    if (body == NULL) {
        return NULL;
    }

    AstNode* result = parser_alloc((AstNode){
        .type = AST_DECLARATIONS_FUNCTION,
        .declaration_function = {
            .identifier = identifier,
            .parameters = parameters,
            .body = body
        }
    });

    PARSER_ASSERT(result != NULL, "Failed to allocate memory for function declaration AST node");
    return result;
}

FunctionEntry* parser_parse(Parser* parser, const char** error_message) {
    FunctionEntry* result = NULL;
    sh_new_arena(result);

    while (!lexer_is_at_end(&parser->lexer)) {
        AstNode* decleration = parse_declaration(parser, error_message);
        if (decleration == NULL) {
            return NULL;
        }
        // HACK: We know the identifier token for the function,
        // however we need to create a null-terminated string for the hash map key.
        // We simply use %.*s format specifier to create a temporary null-terminated string on the stack.
        char key_buffer[100];
        snprintf(key_buffer, sizeof(key_buffer), "%.*s", (int)decleration->declaration_function.identifier.length, decleration->declaration_function.identifier.lexeme);
        
        shput(result, key_buffer, decleration);
    }

    return result;
}

AstNode* parser_alloc(AstNode node) {
    AstNode* allocated_node = malloc(sizeof(AstNode));
    if (allocated_node == NULL) {
        return NULL;
    }
    *allocated_node = node;
    return allocated_node;
}
