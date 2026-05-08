
#pragma once

#include "stdint.h"
#include "stdbool.h"

typedef enum TokenType {
    TOKEN_EOF,
    TOKEN_UNKNOWN,
    TOKEN_IDENTIFIER,
    TOKEN_NUMBER,
    TOKEN_KEYWORD_IF,
    TOKEN_KEYWORD_ELSE,
    TOKEN_KEYWORD_RETURN,
    TOKEN_KEYWORD_FUNCTION,
    TOKEN_OPERATOR_PLUS,
    TOKEN_OPERATOR_MINUS,
    TOKEN_OPERATOR_MULTIPLY,
    TOKEN_OPERATOR_DIVIDE,
    TOKEN_OPERATOR_ASSIGNMENT,
    TOKEN_OPERATOR_EQUALITY,
    TOKEN_OPERATOR_NOT_EQUAL,
    TOKEN_OPERATOR_LESS,
    TOKEN_OPERATOR_LESS_EQUAL,
    TOKEN_OPERATOR_GREATER,
    TOKEN_OPERATOR_GREATER_EQUAL,
    TOKEN_SYMBOL_LEFT_PAREN,
    TOKEN_SYMBOL_RIGHT_PAREN,
    TOKEN_SYMBOL_LEFT_BRACE,
    TOKEN_SYMBOL_RIGHT_BRACE,
    TOKEN_SYMBOL_SEMICOLON,
    TOKEN_SYMBOL_COMMA
} TokenType;

typedef struct Token {
    const char* lexeme;
    size_t length;
    TokenType type;
} Token;

typedef struct Lexer {
    const char* input;
    size_t length;
    size_t position;
    size_t line;
    size_t column;
} Lexer;

void lexer_init(Lexer* lexer, const char* input, size_t length);
Token lexer_next_token(Lexer* lexer);
Token lexer_peek_token(Lexer* lexer);
void lexer_skip_token(Lexer* lexer, Token token);
void lexer_goto_token(Lexer* lexer, Token token);
bool lexer_is_at_end(Lexer* lexer);
