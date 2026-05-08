
#define STB_DS_IMPLEMENTATION
#include "Aloe/stb_ds.h"

#include "Aloe/strndup.h"

char* strndup(const char* s, size_t n) {
    char* result = malloc(n + 1);
    if (result == NULL) {
        return NULL;
    }
    strncpy(result, s, n);
    result[n] = '\0';
    return result;
}

