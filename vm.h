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
            printf("%g", *ptr);
            break;    
        }
        printf("%g, ", *ptr);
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

void run(CHUNK *chunk) {
    init_vm(chunk);

    while (1) {
        uint8_t opcode = *vm.ip++;
        
        switch(opcode) {
            #define binary(op) do {\
                Value b = pop();\
                vm.stack_top[-1] = vm.stack_top[-1] op b;\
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
                binary(+);
                break;
            case OP_MINUS:
                binary(-);
                break;
            case OP_MULTIPLY:
                binary(*);
                break;
            case OP_DIVIDE:
                binary(/);
                break;
            case OP_TEST_POP:
                print_stack();
                printf("%g\n", pop());
            default:
                return;

            #undef binary
        }
    }

    free_vm();
}



#endif //VM_IMPLEMENTATION

#endif //VM_H