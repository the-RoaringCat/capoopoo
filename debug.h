#ifndef DEBUG_H
#define DEBUG_H

#include "value.h"
#include "chunk.h"


int disassemble_instruction(CHUNK *chunk, int offset);
void disassemble_chunk(CHUNK *chunk);


#if defined(DEBUG_IMPLEMENTATION) 
int disassemble_instruction(CHUNK *chunk, int offset) {
    OPCODE opcode = chunk->bytes[offset];

    printf("%04d ", offset);

    switch (opcode) {
        int constant_offset;
        Value constant;

        case OP_RETURN:
            printf("OP_RETURN\n");
            return offset + 1;

        case OP_DEFINE_GLOBAL:
        case OP_CONSTANT:
        case OP_GET_GLOBAL:
            switch (opcode) {
                case OP_DEFINE_GLOBAL: printf("OP_DEFINE_GLOBAL");break;
                case OP_CONSTANT: printf("OP_CONSTANT");break;
                case OP_GET_GLOBAL: printf("OP_GET_GLOBAL");break;
            }
            constant_offset = chunk->bytes[offset + 1];
            constant = chunk->constants.values[constant_offset];
            printf("      [%d]->", constant_offset);
            print_value(constant);
            printf("\n");
            return offset + 2;

        case OP_DEFINE_GLOBAL_16:
        case OP_CONSTANT_16:
        case OP_GET_GLOBAL_16:
            switch (opcode) {
                case OP_DEFINE_GLOBAL_16: printf("OP_DEFINE_GLOBAL_16");break;
                case OP_CONSTANT_16: printf("OP_CONSTANT_16");break;
                case OP_GET_GLOBAL_16: printf("OP_GET_GLOBAL_16");break;
            }
            constant_offset = (chunk->bytes[offset + 2] << 8) + chunk->bytes[offset + 1];
            constant = chunk->constants.values[constant_offset];
            printf("   [%d]->", constant_offset);
            print_value(constant);
            printf("\n");
            return offset + 3;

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

            
        default:
            printf("UNKNOWN OP\n");
            return offset + 1;
    }
}

void disassemble_chunk(CHUNK *chunk) {
    printf("==== disassemble ====\n");

    for (int offset = 0; offset < chunk->len;) {
        offset = disassemble_instruction(chunk, offset);
    }
}



#endif //DEBUG_IMPLEMENTATION

#endif //DEBUG_H