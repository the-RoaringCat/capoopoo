#ifndef DEBUG_H
#define DEBUG_H

#include "value.h"
#include "chunk.h"


int disassemble_instruction(CHUNK *chunk, int offset);
void disassemble_chunk(OBJ_FUNCTION *function);


#if defined(DEBUG_IMPLEMENTATION) 
int disassemble_instruction(CHUNK *chunk, int offset) {
    OPCODE opcode = chunk->bytes[offset];

    printf("%04d ", offset);

    static int16_t addr = 0;
    

    switch (opcode) {
        Value constant;

        case OP_ADDR:
            printf("OP_ADDR         ");
            addr = chunk->bytes[offset + 1];
            printf("    addr set to [%d]\n", addr);
            return offset + 2;

        case OP_JUMP:
        case OP_JUMP_FALSE:
        case OP_JUMP_BACK:
            switch (opcode) {
                case OP_JUMP:       printf("OP_JUMP         "); break;
                case OP_JUMP_FALSE: printf("OP_JUMP_FALSE   "); break;
                case OP_JUMP_BACK:  printf("OP_JUMP_BACK    "); break;
            }
            addr = (chunk->bytes[offset + 2] << 8) + chunk->bytes[offset + 1];
            int jump_offset = opcode == OP_JUMP_BACK ? (int)(0 - addr) : addr;
            printf("    jump offset set to [%d], jumping to [%04d]\n", jump_offset, offset + 3 + jump_offset);
            return offset + 3;
        case OP_ADDR_16:
            addr = (chunk->bytes[offset + 2] << 8) + chunk->bytes[offset + 1];
            printf("    addr set to [%d]\n", addr);
            return offset + 3;

        case OP_DEFINE_GLOBAL:
        case OP_CONSTANT:  
        case OP_GET_GLOBAL:
        case OP_SET_GLOBAL:
            switch (opcode) {
                case OP_DEFINE_GLOBAL: printf("OP_DEFINE_GLOBAL"); break;
                case OP_CONSTANT:      printf("OP_CONSTANT     "); break;           
                case OP_GET_GLOBAL:    printf("OP_GET_GLOBAL   "); break;
                case OP_SET_GLOBAL:    printf("OP_SET_GLOBAL   "); break;
            }
            
            constant = chunk->constants.values[addr];
            printf("    [%d]->", addr);
            print_value(constant);
            printf("\n");
            return offset + 1;
        
        case OP_GET_LOCAL:
        case OP_SET_LOCAL:
            switch (opcode) {
                case OP_GET_LOCAL:    printf("OP_GET_LOCAL    "); break;
                case OP_SET_LOCAL:    printf("OP_SET_LOCAL    "); break;
            }
            printf("    [%d] on the stack\n", addr);
            return offset + 1;
            

        case OP_PLUS:
            printf("OP_PLUS\n");
            return offset + 1;
        case OP_MINUS:
            printf("OP_MINUS\n");
            return offset + 1;
        case OP_MULTIPLY:
            printf("OP_MULTIPLY\n");
            return offset + 1;
        case OP_DIVIDE:
            printf("OP_DIVIDE\n");
            return offset + 1;

        case OP_EQUAL:
            printf("OP_EQUAL\n");
            return offset + 1;

        case OP_LESS_THAN:
            printf("OP_LESS_THAN\n");
            return offset + 1;

        case OP_GREATER_THAN:
            printf("OP_GREATER_THAN\n");
            return offset + 1;

        case OP_NOT:
            printf("OP_NOT\n");
            return offset + 1;

        case OP_NIL:
            printf("OP_NIL\n");
            return offset + 1;

        case OP_TRUE:
            printf("OP_TRUE\n");
            return offset + 1;

        case OP_FALSE:
            printf("OP_FALSE\n");
            return offset + 1;

        case OP_PRINT:
            printf("OP_PRINT\n");
            return offset + 1;

        case OP_POP:
            printf("OP_POP\n");
            return offset + 1;

        case OP_CALL:
            printf("OP_CALL         ");
            printf("    %d argument(s)\n", chunk->bytes[offset + 1]);
            return offset + 2;
        case OP_RETURN:

            printf("OP_RETURN\n");
            return offset + 1;

        case OP_EXIT:
            printf("OP_EXIT\n");
            return offset + 1;

        case OP_BOOLEAN:
            printf("OP_BOOLEAN\n");
            return offset + 1;

        case OP_GET_UPVALUE:
            printf("OP_GET_UPVALUE\n");
            return offset + 1;

        case OP_SET_UPVALUE:
            printf("OP_SET_UPVALUE\n");
            return offset + 1;
        
        case OP_CLOSE_UPVALUE:
            printf("OP_CLOSE_UPVALUE\n");
            return offset + 1;

        case OP_CLOSURE:                     
            printf("OP_CLOSURE          ");
            int count = AS_OBJ_FUNCTION((chunk->constants.values[addr]))->upvalue_count;
            if (count == 0) {
                printf("\n");
            } else {
                printf("is_local | index\n");
            }
            for (int i = 0; i < count; i++) {
                uint8_t is_local = chunk->bytes[offset + 2 * i + 1];
                uint8_t index = chunk->bytes[offset + 2 * i + 2];
                printf("  |                         %s   |  %d\n", is_local == 1 ? "yes" : "no ", index);
            }

            return offset + 1 + 2 * count;
            
        default:
            printf("UNKNOWN OP      ");
            printf("    -> %d\n", opcode);
            return offset + 1;
    }
}

void disassemble_chunk(OBJ_FUNCTION *function) {
    printf("==== ");
    print_value(FUNCTION_INIT((OBJECT *)function));
    printf(" ====\n");

    for (int offset = 0; offset < function->chunk.len;) {
        offset = disassemble_instruction(&function->chunk, offset);
    }
}



#endif //DEBUG_IMPLEMENTATION

#endif //DEBUG_H