#ifndef VM_H
#define VM_H

#include <stdint.h>
#include <stdlib.h>
#include "chunk.h"
#include "value.h"
#include "compiler.h"
#include "debug.h"
#include "hash_table.h"

typedef struct virtual_machine {
    CHUNK *chunk;
    uint8_t *ip;
    uint16_t addr;

    Value stack[1024];
    Value *stack_top;

    HashTable global_variables;
    HashTable string_pool;
} VM;

VM vm;

void init_vm(CHUNK *chunk);
void free_vm();
void init_vm_stack();
OBJ_STRING *vm_allocate_string(OBJ_STRING *string);
void push(Value value);
Value pop();
void interpret(const char *source);
void run(CHUNK *chunk);

#if defined(VM_IMPLEMENTATION)

#if defined(DEBUG_IMPLEMENTATION)
static void print_stack() {
    printf("[");
    for (Value *ptr = vm.stack; ptr < vm.stack_top; ptr++) {
        if (ptr == vm.stack_top - 1) {
            print_value(*ptr);
            break;    
        }
        print_value(*ptr);
        printf(",");
    }
    printf("]");
    if (vm.stack_top == vm.stack) {
        printf("->empty stack\n");
    } else {
        printf ("\n");
    }
}       
#endif //DEBUG_IMPLEMENTATION

void init_vm_stack() {
    vm.stack_top = vm.stack;
}

void init_vm(CHUNK *chunk) {
    vm.chunk = chunk;
    vm.ip = chunk->bytes;
    init_vm_stack();
    hash_table_init(&vm.global_variables);
    hash_table_init(&vm.string_pool);
}

void free_vm() {
    #if defined(DEBUG_IMPLEMENTATION)
    print_stack();
    #endif
    free_chunk(vm.chunk);
}

void push(Value value) {
    if (IS_STRING(value)) {
        value.object = (OBJECT *)vm_allocate_string(AS_OBJ_STRING(value));
    }
    *(vm.stack_top) = value;
    vm.stack_top++;
    #if defined(DEBUG_IMPLEMENTATION)
        print_stack();
    #endif //DEBUG_IMPLEMENTATION
}

Value pop() {
    vm.stack_top--;
    return *(vm.stack_top);
    #if defined(DEBUG_IMPLEMENTATION)
        print_stack();
    #endif //DEBUG_IMPLEMENTATION
}

Value vm_stack_peek(int which) {
    return vm.stack_top[-1 - which];
}

void interpret(const char *source) {
    int rc; 
    CHUNK chunk;
    rc = compile(source, &chunk);
    if (rc == -1) return;
    #if defined(DEBUG_IMPLEMENTATION)
    disassemble_chunk(&chunk);
    #endif //DEBUG_IMPLEMENTATION
    run(&chunk);  
}


void vm_compare_values() {
    Value b = vm_stack_peek(0);
    Value a = vm_stack_peek(1);

    uint8_t result = are_values_equal(a, b);

    vm.stack_top[-2] = BOOL_INIT(result);
    pop();
}

void vm_logical_inverse_value() {
    vm.stack_top[-1] = BOOL_INIT((1 - value_booleaness(vm_stack_peek(0))));
}

OBJ_STRING *vm_string_intern(OBJ_STRING *string) {
    if (vm.string_pool.count == 0)
        return NULL;

    int index = string->hash_value % vm.string_pool.capacity;
    while (1) {
        ENTRY *entry = &vm.string_pool.entries[index];
        if (entry->key == NULL) {
            return NULL;
        } else if (entry->key->len == string->len && entry->key->hash_value == string->hash_value &&
                memcmp(GET_STRING(entry->key), GET_STRING(string), string->len) == 0) {
            return entry->key;
        }
        index = (index + 1) % vm.string_pool.capacity;
    }
}

OBJ_STRING *vm_allocate_string(OBJ_STRING *string) {
    OBJ_STRING *intern = vm_string_intern(string);

    if (intern == NULL) {
        hash_set_put(&vm.string_pool, string);
        return string;
    }

    //memory leak?
    return intern;
}

void vm_allocate_global(Value identifier, Value value) {
    OBJ_STRING *key = vm_allocate_string(AS_OBJ_STRING(identifier));

    if (IS_STRING(value)) {
        value.object = (OBJECT *)vm_allocate_string(AS_OBJ_STRING(value));
    }

    hash_table_put(&vm.global_variables, key, value);
}

int vm_get_global(Value identifier, Value *value) {
    OBJ_STRING *key = vm_string_intern(AS_OBJ_STRING(identifier));

    return hash_table_get(&vm.global_variables, key ? key : AS_OBJ_STRING(identifier), value);
}




void run(CHUNK *chunk) {
    init_vm(chunk);

    while (1) {
        uint8_t opcode = *vm.ip++;
        
        switch(opcode) {
            //operand b then operand a
            #define BINARY(RETURN_TYPE, op) do {\
                Value b = vm_stack_peek(0);\
                Value a = vm_stack_peek(1);\
                if (IS_NUMBER(a) && IS_NUMBER(b)) {\
                    vm.stack_top[-2] = RETURN_TYPE(a.number op b.number);\
                    pop();\
                } else {\
                    /*runtime error*/\
                }\
            } while(0)

            case OP_RETURN:
                goto done;

            case OP_ADDR:
            case OP_ADDR_16: 
                vm.addr = (opcode == OP_ADDR) ? (*vm.ip++) : ((*vm.ip++) + ((*vm.ip++) << 8));
                break;

            case OP_JUMP: vm.addr = ((*vm.ip++) + ((*vm.ip++) << 8)); vm.ip += vm.addr; break;
            case OP_JUMP_BACK: vm.addr = ((*vm.ip++) + ((*vm.ip++) << 8)); vm.ip -= vm.addr; break;
            case OP_JUMP_FALSE:
                vm.addr = ((*vm.ip++) + ((*vm.ip++) << 8));
                if (value_booleaness(vm_stack_peek(0)) == 0) {
                    vm.ip += vm.addr;
                }
                break;

            case OP_CONSTANT: {
                Value constant = vm.chunk->constants.values[vm.addr]; 
                push(constant);
                break;
            }   

            case OP_PLUS: 
                if (IS_STRING(vm_stack_peek(1)) && IS_STRING(vm_stack_peek(0))) {
                    //mem leak here
                    vm.stack_top[-2] = STRING_INIT(obj_string_concatenate(vm_stack_peek(1), vm_stack_peek(0)));
                    pop();
                } else {
                    BINARY(NUMBER_INIT, +); 
                }
                break;
            case OP_MINUS: BINARY(NUMBER_INIT, -); break;
            case OP_MULTIPLY: BINARY(NUMBER_INIT, *); break;
            case OP_DIVIDE: BINARY(NUMBER_INIT, /); break;

            case OP_EQUAL: vm_compare_values(); break;
            case OP_LESS_THAN: BINARY(BOOL_INIT, <); break;
            case OP_GREATER_THAN: BINARY(BOOL_INIT, >); break;

            case OP_NOT: vm_logical_inverse_value(); break;

            case OP_NIL: push(NIL_INIT); break;
            case OP_TRUE: push(BOOL_INIT(1)); break;
            case OP_FALSE: push(BOOL_INIT(0)); break;

            case OP_PRINT: print_value(pop()); printf("\n"); break;
            case OP_POP: pop(); break;

            case OP_DEFINE_GLOBAL: 
            case OP_SET_GLOBAL: {
                Value identifier = vm.chunk->constants.values[vm.addr]; 
                vm_allocate_global(identifier, vm_stack_peek(0));
                if (opcode == OP_DEFINE_GLOBAL) pop(); //assignment expression should eval to the value assigned
                break;
            }
            case OP_GET_GLOBAL: {
                Value identifier = vm.chunk->constants.values[vm.addr];
                Value value;
                if (vm_get_global(identifier, &value) == 0) {
                    //run time error
                    printf("TODO, runtime error\n");
                    break;
                }
                push(value);
                break;
            }

            case OP_GET_LOCAL: 
                push(vm.stack[vm.addr]);
                break;
            case OP_SET_LOCAL:
                vm.stack[vm.addr] = vm_stack_peek(0);
                break;
            default:
                goto done;

        #undef BINARY
        }   
    }
done:
    printf("finished\n");
    free_vm();
}




#endif //VM_IMPLEMENTATION

#endif //VM_H