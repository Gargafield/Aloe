
#include "Aloe/VM.h"
#include "Aloe/stb_ds.h"
#include "Aloe/strndup.h"

void vm_init(VM* vm, FunctionEntry* ast) {
    vm->ast = ast;
}

#define VM_ASSERT(condition, err_message) \
    do { \
        if (!(condition)) { \
            return (VMResult){ .type = VM_RESULT_ERROR, .error_message = err_message }; \
        } \
    } while (0)

VMResult vm_execute_expression(VM* vm, AstNode* node) {
    switch (node->type) {
        case AST_EXPRESSION_UNARY:
            VMResult operand_result = vm_execute_expression(vm, node->expression_unary.operand);
            if (operand_result.type == VM_RESULT_ERROR) {
                return operand_result;
            }
            if (node->expression_unary.operator.type == TOKEN_OPERATOR_MINUS) {
                return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = -operand_result.int_value };
            } else {
                return (VMResult){ .type = VM_RESULT_ERROR, .error_message = "Unsupported unary operator" };
            }
        case AST_EXPRESSION_NUMBER:
            char* number_str = strndup(node->expression_number.value.lexeme, node->expression_number.value.length);
            int64_t number = atoll(number_str);
            free(number_str);
            return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = number };
        case AST_EXPRESSION_VARIABLE:
            char* var_name = strndup(node->expression_variable.identifier.lexeme, node->expression_variable.identifier.length);
            VariableEntry* var = shgetp_null(vm->variables, var_name);
            free(var_name);
            if (var != NULL) {
                return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = var->value };
            } else {
                return (VMResult){ .type = VM_RESULT_ERROR, .error_message = "Undefined variable" };
            }
        case AST_STATEMENT_CALL:
        case AST_EXPRESSION_CALL:
            VM_ASSERT(node->call.identifier.type == TOKEN_IDENTIFIER, "Function call identifier is not a token");
            char* func_name = strndup(node->call.identifier.lexeme, node->call.identifier.length);
            FunctionEntry* func = shgetp_null(vm->ast, func_name);
            free(func_name);
            VM_ASSERT(func != NULL, "Function not found in AST");
            VM_ASSERT(func->value->type == AST_DECLARATIONS_FUNCTION, "AST node is not a function declaration");

            int64_t* args = NULL;
            for (size_t i = 0; i < arrlen(node->call.arguments); i++) {
                VMResult arg_result = vm_execute_expression(vm, node->call.arguments[i]);
                if (arg_result.type == VM_RESULT_ERROR) {
                    return arg_result;
                }
                arrput(args, arg_result.int_value);
            }

            VMResult result = vm_execute_identifier(vm->ast, node->call.identifier, args);
            arrfree(args);

            return result;
        case AST_EXPRESSION_GROUPING:
            return vm_execute_expression(vm, node->expression_grouping.expression);
        case AST_EXPRESSION_BINARY: {
            VMResult left_result = vm_execute_expression(vm, node->expression_binary.left);
            if (left_result.type == VM_RESULT_ERROR) {
                return left_result;
            }
            VMResult right_result = vm_execute_expression(vm, node->expression_binary.right);
            if (right_result.type == VM_RESULT_ERROR) {
                return right_result;
            }
            switch (node->expression_binary.operator.type) {
                case TOKEN_OPERATOR_PLUS:
                    return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = left_result.int_value + right_result.int_value };
                case TOKEN_OPERATOR_MINUS:
                    return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = left_result.int_value - right_result.int_value };
                case TOKEN_OPERATOR_MULTIPLY:
                    return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = left_result.int_value * right_result.int_value };
                case TOKEN_OPERATOR_DIVIDE:
                    if (right_result.int_value == 0) {
                        return (VMResult){ .type = VM_RESULT_ERROR, .error_message = "Division by zero" };
                    }
                    return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = left_result.int_value / right_result.int_value };
                case TOKEN_OPERATOR_GREATER:
                    return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = left_result.int_value > right_result.int_value ? 1 : 0 };
                case TOKEN_OPERATOR_GREATER_EQUAL:
                    return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = left_result.int_value >= right_result.int_value ? 1 : 0 };
                case TOKEN_OPERATOR_LESS:
                    return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = left_result.int_value < right_result.int_value ? 1 : 0 };
                case TOKEN_OPERATOR_LESS_EQUAL:
                    return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = left_result.int_value <= right_result.int_value ? 1 : 0 };
                case TOKEN_OPERATOR_EQUALITY:
                    return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = left_result.int_value == right_result.int_value ? 1 : 0 };
                case TOKEN_OPERATOR_NOT_EQUAL:
                    return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = left_result.int_value != right_result.int_value ? 1 : 0 };
                default:
                    return (VMResult){ .type = VM_RESULT_ERROR, .error_message = "Unsupported binary operator" };
            }
        }
        default:
            return (VMResult){ .type = VM_RESULT_ERROR, .error_message = "Unsupported AST node type in expression" };
    }
}

VMResult vm_execute_ast(VM* vm, AstNode** ast_nodes) {
    for (size_t i = 0; i < arrlen(ast_nodes); i++) {
        AstNode* node = ast_nodes[i];
        switch (node->type) {
            case AST_STATEMENT_IF: {
                VMResult condition_result = vm_execute_expression(vm, node->statement_if.condition);
                if (condition_result.type == VM_RESULT_ERROR) {
                    return condition_result;
                }
                if (condition_result.int_value != 0) {
                    VMResult then_result = vm_execute_ast(vm, node->statement_if.then_branch);
                    if (then_result.type == VM_RESULT_ERROR || vm->is_returning) {
                        return then_result;
                    }
                } else if (node->statement_if.else_branch != NULL) {
                    VMResult else_result = vm_execute_ast(vm, node->statement_if.else_branch);
                    if (else_result.type == VM_RESULT_ERROR || vm->is_returning) {
                        return else_result;
                    }
                }
                break;
            }
            case AST_STATEMENT_VARIABLE: {
                VMResult initializer_result = vm_execute_expression(vm, node->statement_variable.initializer);
                if (initializer_result.type == VM_RESULT_ERROR) {
                    return initializer_result;
                }
                char* var_name = strndup(node->statement_variable.identifier.lexeme, node->statement_variable.identifier.length);
                shput(vm->variables, var_name, initializer_result.int_value);
                free(var_name);
                break;
            }
            case AST_STATEMENT_ASSIGNMENT: {
                VMResult value_result = vm_execute_expression(vm, node->statement_assignment.value);
                if (value_result.type == VM_RESULT_ERROR) {
                    return value_result;
                }
                char* var_name = strndup(node->statement_assignment.identifier.lexeme, node->statement_assignment.identifier.length);
                VariableEntry* var = shgetp_null(vm->variables, var_name);
                free(var_name);
                if (var != NULL) {
                    var->value = value_result.int_value;
                } else {
                    return (VMResult){ .type = VM_RESULT_ERROR, .error_message = "Undefined variable in assignment" };
                }
                break;
            }
            case AST_STATEMENT_CALL: {
                // HACK: We reuse the expression call logic for call statements
                VMResult call_result = vm_execute_expression(vm, node);
                if (call_result.type == VM_RESULT_ERROR) {
                    return call_result;
                }
                break;
            }
            case AST_STATEMENT_RETURN: {
                VMResult result = vm_execute_expression(vm, node->statement_return.value);
                if (result.type == VM_RESULT_ERROR) {
                    return result;
                }
                vm->is_returning = true;
                return result;
            }
            default:
                return (VMResult){ .type = VM_RESULT_ERROR, .error_message = "Unsupported AST node type in function body" };
        }
    }

    return (VMResult){ .type = VM_RESULT_SUCCESS, .int_value = 0 }; // Default return value if no return statement is encountered
}

VMResult vm_execute(FunctionEntry* ast, const char* function_name, int64_t* args) {
    VM vm;
    vm.ast = ast;
    AstNode* function = shget(ast, function_name);
    VM_ASSERT(function != NULL, "Function not found");
    VM_ASSERT(function->type == AST_DECLARATIONS_FUNCTION, "AST node is not a function declaration");
    vm.current_function = function;

    sh_new_arena(vm.variables);
    VM_ASSERT((arrlen(args) == arrlen(function->declaration_function.parameters)), "Argument count mismatch");
    
    for (size_t i = 0; i < arrlen(function->declaration_function.parameters); i++) {
        Token param = function->declaration_function.parameters[i];
        VM_ASSERT(param.type == TOKEN_IDENTIFIER, "Function parameter is not an identifier token");
        char* param_name = strndup(param.lexeme, param.length);
        shput(vm.variables, param_name, args[i]);
    }
    
    VM_ASSERT(function->declaration_function.body != NULL, "Function body is NULL");    

    VMResult result = vm_execute_ast(&vm, function->declaration_function.body);
    shfree(vm.variables);

    return result;
}

VMResult vm_execute_identifier(FunctionEntry* ast, Token identifier, int64_t* args) {
    VM_ASSERT(identifier.type == TOKEN_IDENTIFIER, "Identifier token is not of type TOKEN_IDENTIFIER");
    char* func_name = strndup(identifier.lexeme, identifier.length);
    VMResult result = vm_execute(ast, func_name, args);
    free(func_name);
    return result;
}
