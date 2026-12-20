#ifndef CHUNK_H
#define CHUNK_H

#include <stdlib.h>

#include "value.h"
#include "common.h"

typedef struct da_chunk {
    int capacity;
    int len;
    union {
        uint8_t *bytes;
        uint8_t *items; //for the macro
    };

    ValueArray constants;
} CHUNK;

typedef enum opcode {
    OP_RETURN = 0,
    OP_CONSTANT,
    OP_PLUS,
    OP_MINUS,
    OP_MULTIPLY,
    OP_DIVIDE,
    OP_EQUAL,
    OP_LESS_THAN,
    OP_GREATER_THAN,
    OP_NOT,
    OP_NIL,
    OP_TRUE,
    OP_FALSE,
    OP_PRINT,
    OP_POP,
    OP_DEFINE_GLOBAL,
    OP_GET_GLOBAL,
    OP_SET_GLOBAL,
    OP_GET_LOCAL,
    OP_SET_LOCAL,
    OP_ADDR,
    OP_ADDR_16,
    OP_JUMP,
    OP_JUMP_FALSE,
    OP_JUMP_BACK
} OPCODE;

int add_constant(CHUNK *chunk, Value constant);
void init_chunk(CHUNK *chunk);
void write_chunk(CHUNK *chunk, uint8_t byte);
void delete_chunk(CHUNK *chunk, int how_many);
void free_chunk(CHUNK *chunk);

#if defined(CHUNK_IMPLEMENTATION)

int add_constant(CHUNK *chunk, Value constant) {
    write_value_array(&(chunk->constants), constant);
    return chunk->constants.len - 1; //index of the new constant
}

void init_chunk(CHUNK *chunk) {
    chunk->capacity = 0;
    chunk->len = 0;
    chunk->bytes = NULL;
    init_value_array(&(chunk->constants));
}

void write_chunk(CHUNK *chunk, uint8_t byte) {
    da_append(chunk, byte);
}

void delete_chunk(CHUNK *chunk, int how_many) {
    chunk->len -= how_many;
}

void free_chunk(CHUNK *chunk) {
    free_value_array(&(chunk->constants));
    free(chunk->bytes);
    init_chunk(chunk);  
}

#endif //CHUNK_IMPLEMENTATION
#endif //CHUNK_H