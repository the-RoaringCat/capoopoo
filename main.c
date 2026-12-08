#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>



#if defined(DEBUG_IMPLEMENTATION)
#include "debug.h"
#endif //DEBUG_IMPLEMENTATION



#include "common.h"
#include "chunk.h"
#include "value.h"
#include "vm.h"

int main(int argc, char **argv) {
    CHUNK chunk;
    init_chunk(&chunk);

    write_chunk(&chunk, OP_CONSTANT_16);
    for (int i = 0; i < 256; i++) {
        add_constant(&chunk, i);
    }
    int index = add_constant(&chunk, 256.1);
    uint8_t h_index = (index & 0xFF00) >> 8;
    uint8_t l_index = index & 0x00FF;
    write_chunk(&chunk, l_index);
    write_chunk(&chunk, h_index);
    write_chunk(&chunk, OP_CONSTANT);
    write_chunk(&chunk, 5);
    write_chunk(&chunk, OP_RETURN);

    interpret(&chunk);
    disassemble_chunk(&chunk);
    

    free_chunk(&chunk);
}

