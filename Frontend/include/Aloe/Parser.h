
#pragma once

#include "Aloe/Lexer.h"

typedef struct AstNode {
    enum {
        AST_DECLARATIONS_FUNCTION,
        AST_STATEMENT_IF,
        AST_STATEMENT_VARIABLE,
        AST_STATEMENT_ASSIGNMENT,
        AST_STATEMENT_CALL,
        AST_STATEMENT_RETURN,

        AST_EXPRESSION_BINARY,
        AST_EXPRESSION_UNARY,
        AST_EXPRESSION_VARIABLE,
        AST_EXPRESSION_CALL,
        AST_EXPRESSION_GROUPING,
        AST_EXPRESSION_NUMBER,
    } type;
    union {
        struct {
            Token identifier;
            Token* parameters;
            struct AstNode** body;
        } declaration_function;
        struct {
            struct AstNode* condition;
            struct AstNode** then_branch;
            struct AstNode** else_branch;
        } statement_if;
        struct {
            Token identifier;
            struct AstNode* initializer;
        } statement_variable;
        struct {
            Token identifier;
            struct AstNode* value;
        } statement_assignment;
        struct {
            struct AstNode* value;
        } statement_return;
        struct {
            Token operator;
            struct AstNode* left;
            struct AstNode* right;
        } expression_binary;
        struct {
            Token operator;
            struct AstNode* operand;
        } expression_unary;
        struct {
            Token identifier;
        } expression_variable;
        struct {
            Token identifier;
            struct AstNode** arguments;
        } call;
        struct {
            struct AstNode* expression;
        } expression_grouping;
        struct {
            Token value;
        } expression_number;
    };
} AstNode;

typedef struct {
    char* key;
    AstNode* value;
} FunctionEntry;

typedef enum ExpressionPrecedence {
    PREC_NONE,
    PREC_EQUALITY,    // == !=
    PREC_COMPARISON,    // < > <= >=
    PREC_TERM,        // + -
    PREC_FACTOR,      // * /
    PREC_UNARY,       // ! -
    PREC_CALL,        // . ()
} ExpressionPrecedence;

typedef struct Parser
{
    Lexer lexer;
} Parser;

void parser_init(Parser* parser, const char* input, size_t length);
void parser_init_from_lexer(Parser* parser, Lexer* lexer);

AstNode* parse_expression(Parser* parser, ExpressionPrecedence precedence, const char** error_message);

FunctionEntry* parser_parse(Parser* parser, const char** error_message);

AstNode* parser_alloc(AstNode node);

