#include <stdio.h>

#include "Aloe/Lexer.h"
#include "Aloe/Parser.h"
#include "Aloe/VM.h"
#include "Aloe/Compiler.h"

#include "Aloe/stb_ds.h"

#define CREATE_LEXER(_lexer, input_str) \
    lexer_init(&_lexer, input_str, strlen(input_str));

#define CREATE_PARSER(_parser, input_str) \
    Lexer lexer; \
    CREATE_LEXER(lexer, input_str) \
    parser_init_from_lexer(&_parser, &lexer);

#define PARSE_INPUT(_ast, input_str) \
    Parser parser; \
    CREATE_PARSER(parser, input_str) \
    const char* error_message = NULL; \
    _ast = parser_parse(&parser, &error_message); \
    if (_ast == NULL) { \
        fprintf(stderr, "Parser error: %s\n", error_message); \
        return 1; \
    }

#define CREATE_COMPILER(_compiler, ast) \
    Compiler _compiler; \
    compiler_init(&_compiler, stdout, ast);

#define CREATE_VM(_vm, ast) \
    VM _vm; \
    vm_init(&_vm, ast);

#define ASSERT(condition, ...) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, __VA_ARGS__); \
            return 1; \
        } \
    } while (0)

#define ASSERT_LEXER_TOKEN(lexer, expected_type, expected_lexeme) \
    do { \
        Token token = lexer_next_token(lexer); \
        if (token.type != expected_type || strncmp(token.lexeme, expected_lexeme, token.length) != 0) { \
            fprintf(stderr, "Assertion failed: expected token type %d with lexeme '%s', got type %d with lexeme '%.*s'\n", \
                    expected_type, expected_lexeme, token.type, (int)token.length, token.lexeme); \
            return 1; \
        } \
    } while (0)

Lexer create_lexer_function_definition() {
    const char* input = "function add(a, b) { return a + b; }";
    Lexer lexer;
    lexer_init(&lexer, input, strlen(input));
    return lexer;
}

int test_lexer_function_definition() {
    Lexer lexer = {0};
    CREATE_LEXER(lexer, "function add(a, b) { return a + b; }");

    ASSERT_LEXER_TOKEN(&lexer, TOKEN_KEYWORD_FUNCTION, "function");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_IDENTIFIER, "add");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_SYMBOL_LEFT_PAREN, "(");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_IDENTIFIER, "a");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_SYMBOL_COMMA, ",");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_IDENTIFIER, "b");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_SYMBOL_RIGHT_PAREN, ")");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_SYMBOL_LEFT_BRACE, "{");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_KEYWORD_RETURN, "return");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_IDENTIFIER, "a");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_OPERATOR_PLUS, "+");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_IDENTIFIER, "b");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_SYMBOL_SEMICOLON, ";");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_SYMBOL_RIGHT_BRACE, "}");
    ASSERT_LEXER_TOKEN(&lexer, TOKEN_EOF, "");
    return 0;
}

int test_parser_function_definition() {
    FunctionEntry* ast = NULL;
    PARSE_INPUT(ast, "function add(a, b) { return a + b; }");
    
    ASSERT(ast != NULL, "Parser failed with error message: %s\n", error_message);
    ASSERT(shlen(ast) == 1, "Expected parser to return an AST with 1 function declaration, got %zu\n", shlen(ast));
    ASSERT(ast[0].key != NULL, "Expected function entry key to be non-NULL\n");
    ASSERT(strncmp(ast[0].key, "add", strlen("add")) == 0, "Expected function name to be 'add', got '%s'\n", ast[0].key);

    AstNode* function = shget(ast, "add");
    ASSERT(function != NULL, "Expected to find function 'add' in AST\n");

    ASSERT(function->type == AST_DECLARATIONS_FUNCTION, "Expected first AST node to be a function declaration\n");
    
    ASSERT(function->declaration_function.identifier.type == TOKEN_IDENTIFIER, "Expected function identifier to be a token\n");
    ASSERT(strncmp(function->declaration_function.identifier.lexeme, "add", function->declaration_function.identifier.length) == 0, "Expected function name to be 'add'\n");
    ASSERT(function->declaration_function.parameters != NULL, "Expected function parameters to be non-NULL\n");
    
    ASSERT(arrlen(function->declaration_function.parameters) == 2, "Expected function to have 2 parameters\n");
    ASSERT(function->declaration_function.parameters[0].type == TOKEN_IDENTIFIER, "Expected first parameter to be a token\n");
    ASSERT(strncmp(function->declaration_function.parameters[0].lexeme, "a", function->declaration_function.parameters[0].length) == 0, "Expected first parameter name to be 'a'\n");
    ASSERT(function->declaration_function.parameters[1].type == TOKEN_IDENTIFIER, "Expected second parameter to be a token\n");
    ASSERT(strncmp(function->declaration_function.parameters[1].lexeme, "b", function->declaration_function.parameters[1].length) == 0, "Expected second parameter name to be 'b'\n");
    ASSERT(function->declaration_function.body != NULL, "Expected function body to be non-NULL\n");
    ASSERT(arrlen(function->declaration_function.body) == 1, "Expected function body to have 1 statement\n");

    AstNode* return_statement = function->declaration_function.body[0];
    ASSERT(return_statement->type == AST_STATEMENT_RETURN, "Expected function body to contain a return statement\n");
    ASSERT(return_statement->statement_return.value != NULL, "Expected return statement to have a value\n");
    AstNode* return_value = return_statement->statement_return.value;
    ASSERT(return_value->type == AST_EXPRESSION_BINARY, "Expected return value to be a binary expression\n");
    ASSERT(return_value->expression_binary.operator.type == TOKEN_OPERATOR_PLUS, "Expected binary operator to be '+'\n");

    AstNode* left_operand = return_value->expression_binary.left;
    AstNode* right_operand = return_value->expression_binary.right;

    ASSERT(left_operand->type == AST_EXPRESSION_VARIABLE, "Expected left operand to be a variable expression\n");
    ASSERT(left_operand->expression_variable.identifier.type == TOKEN_IDENTIFIER, "Expected left operand identifier to be a token\n");
    ASSERT(strncmp(left_operand->expression_variable.identifier.lexeme, "a", left_operand->expression_variable.identifier.length) == 0, "Expected left operand variable name to be 'a'\n");
    ASSERT(right_operand->type == AST_EXPRESSION_VARIABLE, "Expected right operand to be a variable expression\n");
    ASSERT(right_operand->expression_variable.identifier.type == TOKEN_IDENTIFIER, "Expected right operand identifier to be a token\n");
    ASSERT(strncmp(right_operand->expression_variable.identifier.lexeme, "b", right_operand->expression_variable.identifier.length) == 0, "Expected right operand variable name to be 'b'\n");

    return 0;
}

int test_parser_complex_expression() {
    Parser parser = {0};
    CREATE_PARSER(parser, "2 * add(a, b) + 5 * 3");

    AstNode* expression = parse_expression(&parser, PREC_NONE, NULL);
    ASSERT(expression != NULL, "Failed to parse complex expression\n");

    ASSERT(expression->type == AST_EXPRESSION_BINARY, "Expected top-level expression to be a binary expression\n");
    ASSERT(expression->expression_binary.operator.type == TOKEN_OPERATOR_PLUS, "Expected top-level operator to be '+'\n");
    AstNode* left_term = expression->expression_binary.left;
    AstNode* right_term = expression->expression_binary.right;
    ASSERT(left_term->type == AST_EXPRESSION_BINARY, "Expected left term to be a binary expression\n");
    ASSERT(left_term->expression_binary.operator.type == TOKEN_OPERATOR_MULTIPLY, "Expected left term operator to be '*'\n");
    ASSERT(right_term->type == AST_EXPRESSION_BINARY, "Expected right term to be a binary expression\n");
    ASSERT(right_term->expression_binary.operator.type == TOKEN_OPERATOR_MULTIPLY, "Expected right term operator to be '*'\n");
    AstNode* left_factor1 = left_term->expression_binary.left;
    AstNode* left_factor2 = left_term->expression_binary.right;
    ASSERT(left_factor1->type == AST_EXPRESSION_NUMBER, "Expected left factor of left term to be a number\n");
    ASSERT(left_factor1->expression_number.value.type == TOKEN_NUMBER, "Expected left factor of left term to be a number token\n");
    ASSERT(strncmp(left_factor1->expression_number.value.lexeme, "2", left_factor1->expression_number.value.length) == 0, "Expected left factor of left term to be '2'\n");
    ASSERT(left_factor2->type == AST_EXPRESSION_CALL, "Expected right factor of left term to be a function call\n");
    ASSERT(left_factor2->call.identifier.type == TOKEN_IDENTIFIER, "Expected function call identifier to be a token\n");
    ASSERT(strncmp(left_factor2->call.identifier.lexeme, "add", left_factor2->call.identifier.length) == 0, "Expected function call identifier to be 'add'\n");
    AstNode** arguments = left_factor2->call.arguments;
    ASSERT(arrlen(arguments) == 2, "Expected function call to have 2 arguments\n");
    ASSERT(arguments[0]->type == AST_EXPRESSION_VARIABLE, "Expected first argument to be a variable expression\n");
    ASSERT(arguments[0]->expression_variable.identifier.type == TOKEN_IDENTIFIER, "Expected first argument identifier to be a token\n");
    ASSERT(strncmp(arguments[0]->expression_variable.identifier.lexeme, "a", arguments[0]->expression_variable.identifier.length) == 0, "Expected first argument variable name to be 'a'\n");
    ASSERT(arguments[1]->type == AST_EXPRESSION_VARIABLE, "Expected second argument to be a variable expression\n");
    ASSERT(arguments[1]->expression_variable.identifier.type == TOKEN_IDENTIFIER, "Expected second argument identifier to be a token\n");
    ASSERT(strncmp(arguments[1]->expression_variable.identifier.lexeme, "b", arguments[1]->expression_variable.identifier.length) == 0, "Expected second argument variable name to be 'b'\n");
    AstNode* right_factor1 = right_term->expression_binary.left;
    AstNode* right_factor2 = right_term->expression_binary.right;
    ASSERT(right_factor1->type == AST_EXPRESSION_NUMBER, "Expected left factor of right term to be a number\n");
    ASSERT(right_factor1->expression_number.value.type == TOKEN_NUMBER, "Expected left factor of right term to be a number token\n");
    ASSERT(strncmp(right_factor1->expression_number.value.lexeme, "5", right_factor1->expression_number.value.length) == 0, "Expected left factor of right term to be '5'\n");
    ASSERT(right_factor2->type == AST_EXPRESSION_NUMBER, "Expected right factor of right term to be a number\n");
    ASSERT(right_factor2->expression_number.value.type == TOKEN_NUMBER, "Expected right factor of right term to be a number token\n");
    ASSERT(strncmp(right_factor2->expression_number.value.lexeme, "3", right_factor2->expression_number.value.length) == 0, "Expected right factor of right term to be '3'\n");

    return 0;
}

int test_parser_single_statement_block() {
    FunctionEntry* ast = NULL;
    PARSE_INPUT(ast,
    "function main() {\n"
    "    if (x > 0)\n"
    "        return x;\n"
    "    else\n"
    "        return -x;\n"
    "}");

    ASSERT(ast != NULL, "Parser failed with error message: %s\n", error_message);
    ASSERT(shlen(ast) == 1, "Expected parser to return an AST with 1 function declaration, got %zu\n", shlen(ast));
    ASSERT(shgetp(ast, "main") != NULL, "Expected to find function 'main' in AST\n");
}

int test_parser_multi_definition() {
    FunctionEntry* ast = NULL;
    PARSE_INPUT(ast, "\n"
        "function add(a, b) {\n"
        "    return a + b;\n"
        "}\n"
        "function sub(a, b) {\n"
        "    return a - b;\n"
        "}\n"
        "function main() {\n"
        "    return add(2, 3) + sub(5, 2);\n"
        "}\n");
    
    ASSERT(ast != NULL, "Parser failed with error message: %s\n", error_message);
    ASSERT(shlen(ast) == 3, "Expected parser to return an AST with 3 function declarations, got %zu\n", shlen(ast));
    ASSERT(shgetp(ast, "add") != NULL, "Expected to find function 'add' in AST\n");
    ASSERT(shgetp(ast, "sub") != NULL, "Expected to find function 'sub' in AST\n");
    ASSERT(shgetp(ast, "main") != NULL, "Expected to find function 'main' in AST\n");

    return 0;
}

int test_vm_function_definition() {
    Lexer lexer = create_lexer_function_definition();
    Parser parser;
    parser_init_from_lexer(&parser, &lexer);
    const char* error_message = NULL;
    FunctionEntry* ast = parser_parse(&parser, &error_message);
    ASSERT(ast != NULL, "Parser failed with error message: %s\n", error_message);

    int64_t* args = NULL;
    arrput(args, 2);
    arrput(args, 3);

    VMResult result = vm_execute(ast, "add", args);
    ASSERT(result.type == VM_RESULT_SUCCESS, "Expected successful function execution, got error: %s\n", result.error_message);
    ASSERT(result.int_value == 5LL, "Expected function result to be 5\n");

    arrfree(args);

    return 0;
}

int test_vm_fibonacci() {
    FunctionEntry* ast = NULL;
    PARSE_INPUT(ast, "function fib(n) { if (n <= 1) { return n; } else { return fib(n - 1) + fib(n - 2); } }");

    int64_t* args = NULL;
    arrput(args, 3);

    VMResult result = vm_execute(ast, "fib", args);
    ASSERT(result.type == VM_RESULT_SUCCESS, "Expected successful function execution, got error: %s\n", result.error_message);
    ASSERT(result.int_value == 2LL, "Expected fibonacci of 3 to result in 2, got %lld\n", result.int_value);

    arrfree(args);
    arrput(args, 10);

    result = vm_execute(ast, "fib", args);
    ASSERT(result.type == VM_RESULT_SUCCESS, "Expected successful function execution, got error: %s\n", result.error_message);
    ASSERT(result.int_value == 55LL, "Expected fibonacci of 10 to result in 55, got %lld\n", result.int_value);

    arrfree(args);

    return 0;
}

int test_compiler_function_definition() {
    Lexer lexer = create_lexer_function_definition();
    Parser parser = {0};
    parser_init_from_lexer(&parser, &lexer);
    const char* error_message = NULL;
    FunctionEntry* ast = parser_parse(&parser, &error_message);
    ASSERT(ast != NULL, "Parser failed with error message: %s\n", error_message);

    FILE* output = fopen("test_asm.asm", "wb");
    ASSERT(output != NULL, "Failed to open output file for writing\n");

    Compiler compiler = {0};
    compiler_init(&compiler, output, ast);

    compiler_compile(&compiler);
    fclose(output);
    return 0;
}

int test_lexer() {
    return test_lexer_function_definition();
}

int main(int argc, char *argv[]) {
    // int err = test_lexer() || test_parser_function_definition() || test_vm_function_definition();
    int err = test_parser_single_statement_block();
    if (err) {
        fprintf(stderr, "\nTests failed with error code %d\n", err);
        return err;
    }
    printf("All tests passed successfully!\n");
    return 0;
}