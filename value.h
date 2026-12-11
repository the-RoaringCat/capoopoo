#ifndef VALUE_H
#define VALUE_H

#include <stdlib.h>
#include "common.h"

#define BOOL_INIT(value)    (Value){.type = VAL_BOOL, .boolean = ((value) > 0 ? 1 : 0)}
#define NIL_INIT            ((Value){.type = VAL_NIL, .number = 0})
#define NUMBER_INIT(value)  (Value){.type = VAL_NUMBER, .number = (value)}

#define IS_NUMBER(value)    (value.type == VAL_NUMBER)
#define IS_NIL(value)       (value.type == VAL_NIL)
#define IS_BOOL(value)      (value.type == VAL_BOOL)

typedef enum {
    VAL_BOOL = 0,
    VAL_NIL,
    VAL_NUMBER
} ValueType;

typedef struct value {
    ValueType type;
    union {
        double number;
        uint8_t boolean;
    };
} Value;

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
void print_value(Value value);
uint8_t are_values_equal(Value a, Value b);
uint8_t value_booleaness(Value a);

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

void print_value(Value value) {
    if (IS_NUMBER(value)) {
        printf("%g", value.number);
    } else if (IS_BOOL(value)) {
        printf("%s", value.boolean ? "true" : "false");
    } else if (IS_NIL(value)) {
        printf("nil");
    }
}

uint8_t are_values_equal(Value a, Value b) {
    if (a.type != b.type) 
        return 0;

    if (IS_NIL(a))
        return 1;

    if (IS_BOOL(a))
        return (a.boolean == b.boolean) ? 1 : 0;

    if (IS_NUMBER(a))
        return (a.number == b.number) ? 1 : 0;
}

//only nil and boolean.false are false
uint8_t value_booleaness(Value a) {
    if (IS_NIL(a) || (IS_BOOL(a) && a.boolean == 0))
        return 0;

    return 1;
}

#endif //VALUE_IMPLEMENTATION

#endif //VALUE_H