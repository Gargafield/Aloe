
#pragma once

#include "Aloe/Lexer.h"
#include "Aloe/Parser.h"
#include "Aloe/stb_ds.h"

#include <stdio.h>

typedef struct {
    char* key;
    struct {
        enum {
            VARIABLE_LOCAL,
            VARIABLE_PARAMETER,
        } type;
        size_t index;
    } value;
} VariableDefinition;

typedef struct {
    VariableDefinition* variables;
    size_t num_locals;
} VariableAnalysisResult;

VariableAnalysisResult compiler_analyze_variables(FunctionEntry entry);

typedef struct Compiler {
    FILE* output;
    FunctionEntry* ast;
    FunctionEntry* current_function;
    VariableAnalysisResult current_variable_analysis;
} Compiler;

void compiler_init(Compiler* compiler, FILE* output, FunctionEntry* ast);
void compiler_compile(Compiler* compiler);


