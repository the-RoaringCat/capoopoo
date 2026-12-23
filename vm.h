#ifndef VM_H
#define VM_H

#include <stdint.h>
#include <stdlib.h>
#include <stdarg.h>
#include "chunk.h"
#include "value.h"
#include "compiler.h"
#include "debug.h"
#include "hash_table.h"

typedef struct call_frame {
    uint8_t *return_ip;
    Value *frame_pointer;
    CHUNK *chunk;
} CallFrame;

typedef struct virtual_machine {
    CHUNK *chunk;
    uint8_t *ip;
    uint16_t addr;

    CallFrame frames[1024];
    CallFrame *frame_top;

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
void vm_call(CHUNK *chunk, uint8_t arity);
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

void init_vm_frames() {
    vm.frame_top = vm.frames;
}

void init_vm(CHUNK *chunk) {
    init_vm_stack();
    init_vm_frames();
    vm_call(chunk, 0);
    hash_table_init(&vm.global_variables);
    hash_table_init(&vm.string_pool);
}

void free_vm() {
    #if defined(DEBUG_IMPLEMENTATION)
    print_stack();
    #endif
    free_chunk(vm.chunk);
}

void vm_call(CHUNK *chunk, uint8_t arity) {
    CallFrame new_frame = {.return_ip = vm.ip, .frame_pointer = vm.stack_top - arity, .chunk = vm.chunk};

    vm.chunk = chunk;
    vm.ip = chunk->bytes;

    *vm.frame_top = new_frame;
    vm.frame_top++;
}

void vm_return() {
    Value return_value = pop();
    vm.frame_top--;

    CallFrame top = vm.frame_top[0];
    vm.chunk = top.chunk;
    vm.ip = top.return_ip;
    vm.stack_top = top.frame_pointer;
    //pop();
    push(return_value);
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
    OBJ_FUNCTION *obj_fun_p = compile(source);
    if (obj_fun_p == NULL) return;
    
    run(&obj_fun_p->chunk);  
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

void runtime_error(char *message, ...) {
    va_list args;
    va_start(args, message);

    printf("\x1b[31merror: \x1b[0m");
    vprintf(message, args);
    printf("\n");
    va_end(args);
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
                    runtime_error("operands must be number");\
                    return;\
                }\
            } while(0)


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
                    vm.stack_top[-2] = STRING_INIT((obj_string_concatenate(vm_stack_peek(1), vm_stack_peek(0))));
                    vm.stack_top[-2].object = (OBJECT *)vm_allocate_string(AS_OBJ_STRING(vm.stack_top[-2]));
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
                    runtime_error("global variable %*.s does not exist", AS_OBJ_STRING(identifier)->len, GET_STRING(AS_OBJ_STRING(identifier)));
                    return;
                }
                push(value);
                break;
            }

            case OP_GET_LOCAL: 
                push(vm.frame_top[-1].frame_pointer[vm.addr]);
                break;
            case OP_SET_LOCAL:
                vm.frame_top[-1].frame_pointer[vm.addr] = vm_stack_peek(0);
                break;

            case OP_CALL:
                uint8_t arg_count = *vm.ip++;
                OBJ_FUNCTION *f = AS_OBJ_FUNCTION(vm_stack_peek(arg_count));
                if (f->arity != arg_count + 1) {
                    runtime_error("expecting %d arguments but received %d\n", f->arity, arg_count);
                    return;
                }
                vm_call(&f->chunk, f->arity);
                break;

            case OP_BOOLEAN:
                vm.stack_top[-1] = BOOL_INIT((value_booleaness(vm_stack_peek(0))));
                break;

            case OP_RETURN:
                vm_return();
                break;

            case OP_EXIT:
                goto done;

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