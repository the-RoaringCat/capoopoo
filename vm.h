#ifndef VM_H
#define VM_H

#include <stdint.h>
#include <stdlib.h>
#include "chunk.h"
#include "value.h"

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
void interpret(CHUNK *chunk);

#if defined(VM_IMPLEMENTATION)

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
}

Value pop() {
    vm.stack_top--;
    return *(vm.stack_top);
}

void interpret(CHUNK *chunk) {
    init_vm(chunk);

    while (1) {
        uint8_t opcode = *vm.ip++;
        
        switch(opcode) {
            Value constant;
            case OP_RETURN:
                return;

            case OP_CONSTANT:
                constant = vm.chunk->constants.values[*vm.ip++];
                printf("%g\n", constant);
                break;
            case OP_CONSTANT_16:
                constant = vm.chunk->constants.values[(*vm.ip++) + ((*vm.ip++) << 8)]; //low then high
                printf("%g\n", constant);
                break;
            default:
                return;
        }
    }

    free_vm();
}



#endif //VM_IMPLEMENTATION

#endif //VM_H