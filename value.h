#ifndef VALUE_H
#define VALUE_H

#include <stdlib.h>
#include "common.h"

typedef double Value;

typedef struct da_ValueArray {
    int capacity;
    int len;
    union {
        Value *values;
        Value *items; //for the macro
    };
} ValueArray;

void init_value_array(ValueArray *va);
void free_value_array(ValueArray *va);
void write_value_array(ValueArray *va, Value constant);

#if defined(VALUE_IMPLEMENTATION)

void init_value_array(ValueArray *va) {
    va->capacity = 0;
    va->len = 0;
    va->values = NULL;
}

void free_value_array(ValueArray *va) {
    free(va->values);
    init_value_array(va);
}

void write_value_array(ValueArray *va, Value constant) {
    da_append(va, constant);
}

#endif //VALUE_IMPLEMENTATION

#endif //VALUE_H