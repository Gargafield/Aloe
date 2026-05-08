
#include "stdbool.h"
#include "string.h"

#include "Aloe/Lexer.h"

void lexer_init(Lexer* lexer, const char* input, size_t length) {
    lexer->input = input;
    lexer->length = length;
    lexer->position = 0;
    lexer->line = 1;
    lexer->column = 1;
}

void skip_whitespace(Lexer* lexer) {
    while (lexer->position < lexer->length && 
           (lexer->input[lexer->position] == ' ' || 
            lexer->input[lexer->position] == '\t' || 
            lexer->input[lexer->position] == '\n' || 
            lexer->input[lexer->position] == '\r')) {

        // Handle Windows CRLF newlines :/
        if (lexer->input[lexer->position] == '\r' &&
            lexer->position + 1 < lexer->length &&
            lexer->input[lexer->position + 1] == '\n') {
            lexer->line++;
            lexer->column = 1;
            lexer->position += 2;
        } else if (lexer->input[lexer->position] == '\n' || lexer->input[lexer->position] == '\r') {
            lexer->line++;
            lexer->column = 1;
            lexer->position++;
        } else {
            lexer->column++;
            lexer->position++;
        }
    }
}

bool is_at_end(Lexer* lexer) {
    skip_whitespace(lexer);

    return lexer->position >= lexer->length;
}

bool is_alphanumeric(char c) {
    return (c >= 'a' && c <= 'z') || 
           (c >= 'A' && c <= 'Z') || 
           (c >= '0' && c <= '9') || 
           c == '_';
}

bool is_operator(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/';
}

bool is_symbol(char c) {
    return is_operator(c) || c == '(' || c == ')' || c == '{' || c == '}' || c == ';' || c == ',';
}

bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

bool advance(Lexer* lexer) {
    if (is_at_end(lexer)) return false;
    lexer->position++;
    lexer->column++;
    return true;
}

Token lexer_next_token(Lexer* lexer) {
    Token token = { 0 };

    skip_whitespace(lexer);
    
    if (lexer->position >= lexer->length) {
        token.type = TOKEN_EOF;
        return token;
    }

    char current_char = lexer->input[lexer->position];
    if ((current_char >= 'a' && current_char <= 'z') || 
        (current_char >= 'A' && current_char <= 'Z')) {
        size_t start = lexer->position;
        while (advance(lexer) && is_alphanumeric(lexer->input[lexer->position])) { }
        token.lexeme = &lexer->input[start];
        token.length = lexer->position - start;
        token.type = TOKEN_IDENTIFIER;

        if (token.length == 2 && strncmp(token.lexeme, "if", 2) == 0) {
            token.type = TOKEN_KEYWORD_IF;
        } else if (token.length == 6 && strncmp(token.lexeme, "return", 6) == 0) {
            token.type = TOKEN_KEYWORD_RETURN;
        } else if (token.length == 8 && strncmp(token.lexeme, "function", 8) == 0) {
            token.type = TOKEN_KEYWORD_FUNCTION;
        } else if (token.length == 4 && strncmp(token.lexeme, "else", 4) == 0) {
            token.type = TOKEN_KEYWORD_ELSE;
        }
    } else if (current_char >= '0' && current_char <= '9') {
        size_t start = lexer->position;
        while (advance(lexer) && is_digit(lexer->input[lexer->position])) { }
        token.lexeme = &lexer->input[start];
        token.length = lexer->position - start;
        token.type = TOKEN_NUMBER;
    } else {
        token.lexeme = &lexer->input[lexer->position];
        token.length = 1;
        token.type = TOKEN_UNKNOWN;

        switch (current_char)
        {
        case '+':
            token.type = TOKEN_OPERATOR_PLUS;
            break;
        case '-':
            token.type = TOKEN_OPERATOR_MINUS;
            break;
        case '*':
            token.type = TOKEN_OPERATOR_MULTIPLY;
            break;
        case '/':
            token.type = TOKEN_OPERATOR_DIVIDE;
            break;
        case '(':
            token.type = TOKEN_SYMBOL_LEFT_PAREN;
            break;
        case ')':
            token.type = TOKEN_SYMBOL_RIGHT_PAREN;
            break;
        case '{':
            token.type = TOKEN_SYMBOL_LEFT_BRACE;
            break;
        case '}':
            token.type = TOKEN_SYMBOL_RIGHT_BRACE;
            break;
        case ';':
            token.type = TOKEN_SYMBOL_SEMICOLON;
            break;
        case ',':
            token.type = TOKEN_SYMBOL_COMMA;
            break;
        case '<':
            token.type = TOKEN_OPERATOR_LESS;
            if (advance(lexer)) {
                if (lexer->input[lexer->position] == '=') {
                    token.type = TOKEN_OPERATOR_LESS_EQUAL;
                    token.length++;
                } else {
                    lexer->position--; // Go back to the '<' character
                    lexer->column--;
                }
            }
            break;
        case '>':
            token.type = TOKEN_OPERATOR_GREATER;
            if (advance(lexer)) {
                if (lexer->input[lexer->position] == '=') {
                    token.type = TOKEN_OPERATOR_GREATER_EQUAL;
                    token.length++;
                } else {
                    lexer->position--; // Go back to the '>' character
                    lexer->column--;
                }
            }
            break;
        case '=':
            token.type = TOKEN_OPERATOR_ASSIGNMENT;
            if (advance(lexer)) {
                if (lexer->input[lexer->position] == '=') {
                    token.type = TOKEN_OPERATOR_EQUALITY;
                    token.length++;
                } else {
                    lexer->position--; // Go back to the '=' character
                    lexer->column--;
                }
            }
            break;
        case '!':
            if (advance(lexer)) {
                if (lexer->input[lexer->position] == '=') {
                    token.type = TOKEN_OPERATOR_NOT_EQUAL;
                    token.length++;
                } else {
                    lexer->position--; // Go back to the '!' character
                    lexer->column--;
                    token.type = TOKEN_UNKNOWN;
                }
            } else {
                token.type = TOKEN_UNKNOWN;
            }
            break;
        default:
            token.type = TOKEN_UNKNOWN;
            break;
        }

        advance(lexer);
    }

    return token;
}

Token lexer_peek_token(Lexer* lexer) {
    size_t saved_position = lexer->position;
    size_t saved_line = lexer->line;
    size_t saved_column = lexer->column;

    Token token = lexer_next_token(lexer);

    lexer->position = saved_position;
    lexer->line = saved_line;
    lexer->column = saved_column;

    return token;
}

void lexer_skip_token(Lexer* lexer, Token token) {
    if (token.type == TOKEN_EOF) return; // Don't skip EOF
    
    skip_whitespace(lexer);

    lexer->position += token.length;
    lexer->column += token.length;
}

void lexer_goto_token(Lexer* lexer, Token token) {
    lexer->position = token.lexeme - lexer->input;
    lexer->column = 1; // Reset column to 1 when jumping to a new position
}

bool lexer_is_at_end(Lexer* lexer) {
    return is_at_end(lexer);
}
