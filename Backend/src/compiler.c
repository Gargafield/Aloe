
#include "Aloe/Compiler.h"
#include "Aloe/strndup.h"

void compiler_init(Compiler* compiler, FILE* output, FunctionEntry* ast) {
    compiler->output = output;
    compiler->ast = ast;
}

VariableAnalysisResult compiler_analyze_variables(FunctionEntry entry) {
    VariableAnalysisResult result = {0};
    sh_new_arena(result.variables);

    // Allocate variable entries for parameters
    for (size_t i = 0; i < arrlen(entry.value->declaration_function.parameters); i++) {
        Token parameter = entry.value->declaration_function.parameters[i];
        char* parameter_name = strndup(parameter.lexeme, parameter.length);
        VariableDefinition variable_entry = {
            .key = parameter_name,
            .value = {
                .type = VARIABLE_PARAMETER,
                .index = i,
            },
        };
        shputs(result.variables, variable_entry);
        free(parameter_name);
    }

    // Simple stack-based traversal to find variable declarations in the function body
    AstNode*** stack = NULL;
    arrpush(stack, entry.value->declaration_function.body);

    while (arrlen(stack) > 0) {
        AstNode** current = arrpop(stack);
        for (size_t i = 0; i < arrlen(current); i++) {

            AstNode* node = current[i];
            if (node->type == AST_STATEMENT_VARIABLE) {
                Token variable = node->statement_variable.identifier;
                char* variable_name = strndup(variable.lexeme, variable.length);
                VariableDefinition variable_entry = {
                    .key = variable_name,
                    .value = {
                        .type = VARIABLE_LOCAL,
                        .index = result.num_locals++,
                    },
                };
                result.num_locals++;
                shputs(result.variables, variable_entry);
                free(variable_name);
            }

            // Push child nodes with bodies on the stack
            switch (node->type) {
                case AST_STATEMENT_IF:
                    arrpush(stack, node->statement_if.then_branch);
                    if (node->statement_if.else_branch) {
                        arrpush(stack, node->statement_if.else_branch);
                    }
                    break;
                default:
                    break;
            }
        }
    }

    arrfree(stack);

    return result;
}

void compiler_compile_expression(Compiler* compiler, AstNode* node);

void compiler_compile_call(Compiler* compiler, AstNode* node) {
    Token call_identifier = node->call.identifier;
    char* function_name = strndup(call_identifier.lexeme, call_identifier.length);
    FunctionEntry* function_entry = shgetp(compiler->ast, function_name);
    free(function_name);

    if (function_entry) {
        // Compile arguments
        for (size_t i = 0; i < arrlen(node->call.arguments); i++) {
            AstNode* argument = node->call.arguments[i];
            compiler_compile_expression(compiler, argument);
            fprintf(compiler->output, "\tpush rax\n");
        }
        fprintf(compiler->output, "\tcall %s\n", function_entry->key);
        fprintf(compiler->output, "\tadd rsp, %zu\n", arrlen(node->call.arguments) * 8); // Clean up arguments from stack
    } else {
        fprintf(stderr, "Function '%s' not found in AST\n", function_name);
    }
}

void compiler_compile_expression(Compiler* compiler, AstNode* node) {
    switch (node->type) {
        case AST_EXPRESSION_UNARY:
            compiler_compile_expression(compiler, node->expression_unary.operand);
            if (node->expression_unary.operator.type == TOKEN_OPERATOR_MINUS) {
                fprintf(compiler->output, "\tneg rax\n");
            }
            break;
        case AST_EXPRESSION_NUMBER:
            fprintf(compiler->output, "\tmov rax, %.*s\n", (int)node->expression_number.value.length, node->expression_number.value.lexeme);
            break;
        case AST_EXPRESSION_VARIABLE: {
            Token identifier = node->expression_variable.identifier;
            char* variable_name = strndup(identifier.lexeme, identifier.length);
            VariableDefinition* variable_def = shgetp(compiler->current_variable_analysis.variables, variable_name); 
            free(variable_name);

            if (variable_def) {
                if (variable_def->value.type == VARIABLE_PARAMETER) {
                    fprintf(compiler->output, "\tmov rax, [rbp+%zu]\n", (variable_def->value.index + 1 + 1) * 8);
                } else {
                    fprintf(compiler->output, "\tmov rax, [rbp-%zu]\n", (variable_def->value.index + 1) * 8);
                }
            } else {
                fprintf(stderr, "Variable '%s' not found in variable analysis\n", variable_name);
            }
            break;
        }
        case AST_EXPRESSION_CALL:
            compiler_compile_call(compiler, node);
            break;
        case AST_EXPRESSION_GROUPING:
            compiler_compile_expression(compiler, node->expression_grouping.expression);
            break;
        case AST_EXPRESSION_BINARY:
            compiler_compile_expression(compiler, node->expression_binary.left);
            fprintf(compiler->output, "\tpush rax\n");
            compiler_compile_expression(compiler, node->expression_binary.right);
            fprintf(compiler->output, "\tmov rbx, rax\n");
            fprintf(compiler->output, "\tpop rax\n");
            if (node->expression_binary.operator.type == TOKEN_OPERATOR_PLUS) {
                fprintf(compiler->output, "\tadd rax, rbx\n");
            } else if (node->expression_binary.operator.type == TOKEN_OPERATOR_MINUS) {
                fprintf(compiler->output, "\tsub rax, rbx\n");
            } else if (node->expression_binary.operator.type == TOKEN_OPERATOR_MULTIPLY) {
                fprintf(compiler->output, "\timul rax, rbx\n");
            } else if (node->expression_binary.operator.type == TOKEN_OPERATOR_DIVIDE) {
                fprintf(compiler->output, "\tmov rdx, 0\n"); // Clear rdx for division
                fprintf(compiler->output, "\tdiv rbx\n");
            }
            break;
        default:
            fprintf(stderr, "Unsupported AST node type: %d\n", node->type);
            break;
    }
}

void compiler_compile_statement(Compiler* compiler, AstNode* node) {
    switch (node->type) {
        case AST_STATEMENT_IF:
            // Should output expression result in rax
            compiler_compile_expression(compiler, node->statement_if.condition);
            fprintf(compiler->output, "\tcmp rax, 0\n");
            fprintf(compiler->output, "\tje .Lelse\n");
            for (size_t i = 0; i < arrlen(node->statement_if.then_branch); i++) {
                AstNode* child = node->statement_if.then_branch[i];
                compiler_compile_statement(compiler, child);
            }
            fprintf(compiler->output, "\tjmp .Lend\n");
            fprintf(compiler->output, ".Lelse:\n");
            if (node->statement_if.else_branch) {
                for (size_t i = 0; i < arrlen(node->statement_if.else_branch); i++) {
                    AstNode* child = node->statement_if.else_branch[i];
                    compiler_compile_statement(compiler, child);
                }
            }
            fprintf(compiler->output, ".Lend:\n");
            break;
        case AST_STATEMENT_VARIABLE:
        case AST_STATEMENT_ASSIGNMENT:
            if (node->type == AST_STATEMENT_VARIABLE) {
                compiler_compile_expression(compiler, node->statement_variable.initializer);
            } else if (node->type == AST_STATEMENT_ASSIGNMENT) {
                compiler_compile_expression(compiler, node->statement_assignment.value);
            } else {
                fprintf(stderr, "Unsupported AST node type: %d\n", node->type);
                return;
            }
            
            // Store the result in rax to the appropriate stack slot based on variable analysis
            Token identifier = node->statement_variable.identifier;
            char* variable_name = strndup(identifier.lexeme, identifier.length);
            VariableDefinition* variable_def = shgetp(compiler->current_variable_analysis.variables, variable_name);
            free(variable_name);
            if (variable_def) {
                if (variable_def->value.type == VARIABLE_PARAMETER) {
                    fprintf(compiler->output, "\tmov [rbp+%zu], rax\n", (variable_def->value.index + 1 + 1) * 8);
                } else {
                    fprintf(compiler->output, "\tmov [rbp-%zu], rax\n", (variable_def->value.index + 1) * 8);
                }
            } else {
                fprintf(stderr, "Variable '%s' not found in variable analysis\n", variable_name);
            }
            break;
        case AST_STATEMENT_CALL:
            compiler_compile_call(compiler, node);
            break;
        case AST_STATEMENT_RETURN:
            compiler_compile_expression(compiler, node->statement_return.value);
            fprintf(compiler->output, "\tpop rbp\n");
            fprintf(compiler->output, "\tret\n");
            break;
        default:
            fprintf(stderr, "Unsupported AST node type: %d\n", node->type);
            break;
    }
} 

static const char* parameter_registers[] = {"rcx", "rdx", "r8", "r9"}; 

void compiler_compile_function(Compiler* compiler, FunctionEntry entry) {
    compiler->current_function = &entry;

    VariableAnalysisResult variable_analysis = compiler_analyze_variables(entry);
    compiler->current_variable_analysis = variable_analysis;

    fprintf(compiler->output, "%s:\n", entry.key);
    fprintf(compiler->output, "\tpush rbp\n");
    fprintf(compiler->output, "\tmov rbp, rsp\n");
    // Windows x86-64 calling conventions
    for (size_t i = 0; i < arrlen(entry.value->declaration_function.parameters); i++) {
        if (i < 4) {
            fprintf(compiler->output, "\tmov [rbp+%zu], %s\n", (i + 1 + 1) * 8, parameter_registers[i]);
        } else {
            fprintf(stderr, "Error: More than 4 parameters not supported in this compiler version\n");
            return;
        }
    }

    if (variable_analysis.num_locals > 0) {
        fprintf(compiler->output, "\tsub rsp, %zu\n", variable_analysis.num_locals * 8); // Allocate space for local variables
    }
    for (size_t i = 0; i < arrlen(entry.value->declaration_function.body); i++) {
        AstNode* child = entry.value->declaration_function.body[i];
        compiler_compile_statement(compiler, child);
    }

    AstNode* last_statement = entry.value->declaration_function.body[arrlen(entry.value->declaration_function.body) - 1];
    if (last_statement->type != AST_STATEMENT_RETURN) {
        // If the last statement is not a return, we need to emit a return at the end of the function
        fprintf(compiler->output, "\tmov rax, 0\n"); // Default return value
        fprintf(compiler->output, "\tadd rsp, %zu\n", variable_analysis.num_locals * 8); // Clean up local variable space
        fprintf(compiler->output, "\tret\n");
    }
}

void compiler_compile(Compiler* compiler) {
    for (size_t i = 0; i < shlen(compiler->ast); i++) {
        FunctionEntry entry = compiler->ast[i];
        fprintf(compiler->output, "global %s\n", entry.key);
    }


    fprintf(compiler->output, "section .text\n");
    for (size_t i = 0; i < shlen(compiler->ast); i++) {
        FunctionEntry entry = compiler->ast[i];
        compiler_compile_function(compiler, entry);
    }
}