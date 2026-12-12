#ifndef VM_H
#define VM_H

#include <stdint.h>
#include <stdlib.h>
#include "chunk.h"
#include "value.h"
#include "compiler.h"
#include "debug.h"

typedef struct virtual_machine {
    CHUNK *chunk;
    uint8_t *ip;

    Value stack[1024];
    Value *stack_top;
} VM;

VM vm;

void init_vm(CHUNK *chunk);
void free_vm();
void init_vm_stack();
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
    printf("]\n");
}       
#endif //DEBUG_IMPLEMENTATION

void init_vm_stack() {
    vm.stack_top = vm.stack;
}

void init_vm(CHUNK *chunk) {
    vm.chunk = chunk;
    vm.ip = chunk->bytes;
    init_vm_stack();
}

void free_vm() {
    free_chunk(vm.chunk);
}

void push(Value value) {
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

    run(&chunk);

    #if defined(DEBUG_IMPLEMENTATION)
    disassemble_chunk(&chunk);
    #endif //DEBUG_IMPLEMENTATION
}


void vm_compare_values() {
    Value b = vm_stack_peek(0);
    Value a = vm_stack_peek(1);

    uint8_t result = are_values_equal(a, b);

    vm.stack_top[-2] = BOOL_INIT(result);
    pop();
}



void vm_inverse_value() {
    vm.stack_top[-1] = BOOL_INIT((1 - value_booleaness(vm_stack_peek(0))));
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
                return;

            case OP_CONSTANT:
            case OP_CONSTANT_16:     
                int offset = (opcode == OP_CONSTANT ? (*vm.ip++) : ((*vm.ip++) + ((*vm.ip++) << 8))); 
                Value constant = vm.chunk->constants.values[offset]; 
                push(constant);
                break;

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

            case OP_NOT: vm_inverse_value(); break;

            case OP_NIL: push(NIL_INIT); break;
            case OP_TRUE: push(BOOL_INIT(1)); break;
            case OP_FALSE: push(BOOL_INIT(0)); break;

            case OP_TEST_POP:
                print_stack();
                print_value(pop());
                printf("\n");
            default:
                return;

#undef BINARY
        }
    }

    free_vm();
}



#endif //VM_IMPLEMENTATION

#endif //VM_H