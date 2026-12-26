#ifndef VALUE_H
#define VALUE_H

#include <string.h>
#include <stdlib.h>
#include "common.h"


#define BOOL_INIT(value)        (Value){.type = VAL_BOOL, .boolean = ((value) > 0 ? 1 : 0)}
#define NIL_INIT                ((Value){.type = VAL_NIL, .number = 0})
#define NUMBER_INIT(value)      (Value){.type = VAL_NUMBER, .number = (value)}
#define TOMB_INIT               (Value){.type = VAL_TOMB}

#define STRING_INIT(obj_p)      (Value){.type = VAL_STRING, .object = (obj_p)}
#define FUNCTION_INIT(obj_p)    (Value){.type = VAL_FUNCTION, .object = (obj_p)}
#define CLOSURE_INIT(obj_p)     (Value){.type = VAL_CLOSURE, .object = (obj_p)}
#define UPVALUE_INIT(obj_p)     (Value){.type = VAL_UPVALUE, .object = (obj_p)}


#define IS_NUMBER(value)        (value.type == VAL_NUMBER)
#define IS_NIL(value)           (value.type == VAL_NIL)
#define IS_BOOL(value)          (value.type == VAL_BOOL)
#define IS_STRING(value)        (value.type == VAL_STRING)
#define IS_FUNCTION(value)      (value.type == VAL_FUNCTION)
#define IS_TOMB(value)          (value.type == VAL_TOMB)
#define IS_CLOSURE(value)       (value.type == VAL_CLOSURE)
#define IS_UPVALUE(value)       (value.type == VAL_UPVALUE)

#define AS_OBJ_STRING(value)    ((OBJ_STRING *)value.object)
#define AS_OBJ_FUNCTION(value)  ((OBJ_FUNCTION *)value.object)
#define AS_OBJ_CLOSURE(value)   ((OBJ_CLOSURE *)value.object)
#define AS_OBJ_UPVALUE(value)   ((OBJ_UPVALUE *)value.object)

#define GET_STRING(obj_string)  (((obj_string)->constant_string == NULL) ? (obj_string)->string : (obj_string)->constant_string)

typedef enum {
    STRING = 0,
    FUNCTION,
    CLOSURE,
    UPVALUE
} ObjectType;

typedef struct object {
    ObjectType type; 
} OBJECT;

typedef struct obj_string {
    OBJECT object;
    int len;
    uint32_t hash_value;
    const char *constant_string;
    char string[];
} OBJ_STRING;

typedef enum {
    VAL_NIL = 0,
    VAL_BOOL,
    VAL_NUMBER,
    VAL_STRING,
    VAL_FUNCTION,
    VAL_CLOSURE,
    VAL_UPVALUE,
    VAL_TOMB
} ValueType;

typedef struct value {
    ValueType type;
    union {
        double number;
        uint8_t boolean;
        OBJECT *object;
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

typedef struct da_chunk {
    int capacity;
    int len;
    union {
        uint8_t *bytes;
        uint8_t *items; //for the macro
    };

    ValueArray constants;
} CHUNK;

typedef struct obj_function {
    OBJECT object;
    int arity;
    int upvalue_count;
    CHUNK chunk;
    OBJ_STRING *name;
} OBJ_FUNCTION;

typedef struct obj_upvalue {
    OBJECT object;
    Value *vp;
    Value value;
    struct obj_upvalue *next;
} OBJ_UPVALUE;

typedef struct obj_closure {
    OBJECT object;
    OBJ_FUNCTION *function;
    int upvalue_count;
    OBJ_UPVALUE **upvalues; //array of pointer to upvalue, as upvalue are created dynamically
} OBJ_CLOSURE;

void init_value_array(ValueArray *va);
void free_value_array(ValueArray *va);
void write_value_array(ValueArray *va, Value constant);
void print_value(Value value);
uint8_t are_values_equal(Value a, Value b);
uint8_t value_booleaness(Value a);

OBJECT *obj_constant_string_init(int len, const char *start);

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
    } else if (IS_STRING(value)) {
        OBJ_STRING *obj_str_p = AS_OBJ_STRING(value);
        printf("\"%.*s\"", obj_str_p->len, (obj_str_p->constant_string ? obj_str_p->constant_string : obj_str_p->string));
    } else if (IS_FUNCTION(value) || IS_CLOSURE(value)) {
        OBJ_FUNCTION *obj_fun_p;
        if (IS_FUNCTION(value)) {
            obj_fun_p = AS_OBJ_FUNCTION(value);
        } else {
            obj_fun_p = AS_OBJ_CLOSURE(value)->function;
        }
        if (obj_fun_p->name == NULL) {
            printf("<script>");
            return;
        }
        printf("<function: \"%.*s\">", obj_fun_p->name->len, obj_fun_p->name->constant_string);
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

    if (IS_STRING(a))
        return (AS_OBJ_STRING(a) == AS_OBJ_STRING(b));

    if (IS_FUNCTION(a))
        return (AS_OBJ_FUNCTION(a) == AS_OBJ_FUNCTION(b));
    
}

//only nil and boolean.false are false
uint8_t value_booleaness(Value a) {
    if (IS_NIL(a) || (IS_BOOL(a) && a.boolean == 0))
        return 0;

    return 1;
}

uint32_t hash_string(const char *string, int len) {
    uint32_t hash_value = 2166136261u;

    for (int i = 0; i < len; i++) {
        hash_value ^= (uint8_t)string[i];
        hash_value *= 16777619u;
    }

    return hash_value;
}

OBJECT *obj_constant_string_init(int len, const char *start) {
    uint32_t hash_value = hash_string(start, len);
    OBJ_STRING *obj_str_p = (OBJ_STRING *)malloc(sizeof(OBJ_STRING));
    obj_str_p->len = len;
    obj_str_p->constant_string = start;
    obj_str_p->hash_value = hash_value;

    OBJECT *obj_p = (OBJECT *)obj_str_p;
    obj_p->type = STRING;
    return obj_p;
}



OBJECT *obj_string_concatenate(Value a, Value b) {
    //a then b
    OBJ_STRING *obj_str_a = AS_OBJ_STRING(a);
    OBJ_STRING *obj_str_b = AS_OBJ_STRING(b);

    int new_len = obj_str_a->len + obj_str_b->len;

    OBJ_STRING *obj_str_new = (OBJ_STRING *)malloc(sizeof(OBJ_STRING) + sizeof(char) * new_len);
    obj_str_new->len = new_len;
    obj_str_new->constant_string = NULL;

    
    strncpy(obj_str_new->string, 
        obj_str_a->constant_string == NULL ? obj_str_a->string : obj_str_a->constant_string, 
        obj_str_a->len);
    
    strncpy(obj_str_new->string + obj_str_a->len, 
        obj_str_b->constant_string == NULL ? obj_str_b->string : obj_str_b->constant_string, 
        obj_str_b->len);  

    obj_str_new->hash_value = hash_string(obj_str_new->string, obj_str_new->len);
        
    OBJECT *obj_new = (OBJECT *)obj_str_new;
    obj_new->type = STRING;
    return obj_new;
}

#endif //VALUE_IMPLEMENTATION

#endif //VALUE_H