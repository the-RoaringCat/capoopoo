#ifndef DEBUG_H
#define DEBUG_H

#include "value.h"
#include "chunk.h"
#include "vm.h"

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
        case OP_CONSTANT:
            printf("OP_CONSTANT");
            constant_offset = chunk->bytes[offset + 1];
            constant = chunk->constants.values[constant_offset];
            printf("      [%d]->%g\n", constant_offset, constant);
            return offset + 2;

        case OP_CONSTANT_16:
            printf("OP_CONSTANT_16");
            constant_offset = (chunk->bytes[offset + 2] << 8) + chunk->bytes[offset + 1];
            constant = chunk->constants.values[constant_offset];
            printf("   [%d]->%g\n", constant_offset, constant);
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