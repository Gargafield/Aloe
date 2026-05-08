
#pragma once

#include "Aloe/Parser.h"
#include "Aloe/Lexer.h"

typedef long long int64_t;

typedef struct {
    char* key;
    int64_t value; // Ensure 64-bit integer
} VariableEntry;

typedef struct VM {
    FunctionEntry* ast;
    AstNode* current_function;
    VariableEntry* variables;
    bool is_returning;
} VM;

typedef struct VMResult {
    enum {
        VM_RESULT_SUCCESS,
        VM_RESULT_ERROR,
    } type;
    union {
        int64_t int_value;
        const char* error_message;
    };
} VMResult;

VMResult vm_execute(FunctionEntry* ast, const char* function_name, int64_t* args);
VMResult vm_execute_identifier(FunctionEntry* ast, Token identifier, int64_t* args);
