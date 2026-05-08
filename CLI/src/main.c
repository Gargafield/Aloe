
#include "Aloe/Lexer.h"
#include "Aloe/Parser.h"
#include "Aloe/VM.h"
#include "Aloe/Compiler.h"

#include <stdio.h>

char* read_file(const char* filename, size_t* file_size) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        fprintf(stderr, "Failed to open file: %s\n", filename);
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    *file_size = (size_t)length;
    fseek(file, 0, SEEK_SET);
    char* buffer = malloc(length + 1);
    fread(buffer, 1, length, file);
    buffer[length] = '\0';
    fclose(file);
    return buffer;
}

FunctionEntry* parse_source(const char* source_code, size_t file_size) {
    Parser parser;
    parser_init(&parser, source_code, file_size);
    const char* error_message = NULL;
    FunctionEntry* ast = parser_parse(&parser, &error_message);
    if (ast == NULL) {
        fprintf(stderr, "Parser error: %s\n", error_message);
        return NULL;
    }
    return ast;
}

int run(const char* source_file) {
    size_t file_size;
    char* source_code = read_file(source_file, &file_size);
    if (source_code == NULL) {
        return 1;
    }

    FunctionEntry* ast = parse_source(source_code, file_size);
    if (ast == NULL) {
        free(source_code);
        return 1;
    }

    VMResult result = vm_execute(ast, "main", NULL);
    if (result.type == VM_RESULT_ERROR) {
        fprintf(stderr, "Runtime error: %s\n", result.error_message);
        free(source_code);
        return 1;
    }

    printf("Program exited with result: %lld\n", result.int_value);

    free(source_code);
    return 0;
}

int build(const char* source_file) {
    size_t file_size;
    char* source_code = read_file(source_file, &file_size);
    if (source_code == NULL) {
        return 1;
    }

    FunctionEntry* ast = parse_source(source_code, file_size);
    if (ast == NULL) {
        free(source_code);
        return 1;
    }

    FILE* output = fopen("output.asm", "wb");
    if (output == NULL) {
        fprintf(stderr, "Failed to open output file for writing\n");
        free(source_code);
        return 1;
    }

    Compiler compiler;
    compiler_init(&compiler, output, ast);
    compiler_compile(&compiler);

    fclose(output);
    free(source_code);
    return 0;
}

int main(int argc, char *argv[]) {
    // Simple argument parsing to determine whether to run the VM or the compiler
    if (argc < 2) {
        fprintf(stderr, "Usage: %s [run|build] <source_file>\n", argv[0]);
        return 1;
    }

    const char* mode = argv[1];
    if (strcmp(mode, "run") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Usage: %s run <source_file>\n", argv[0]);
            return 1;
        }
        return run(argv[2]);
    } else if (strcmp(mode, "build") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Usage: %s build <source_file>\n", argv[0]);
            return 1;
        }
        return build(argv[2]);
    } else {
        fprintf(stderr, "Usage: %s [run|build] <source_file>\n", argv[0]);
        return 1;
    }
}