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

    int index = add_constant(&chunk, 10);
    write_chunk(&chunk, OP_CONSTANT);
    write_chunk(&chunk, index);
    write_chunk(&chunk, OP_CONSTANT);
    index = add_constant(&chunk, 5);
    write_chunk(&chunk, index);
    write_chunk(&chunk, OP_DIVIDE);
    write_chunk(&chunk, OP_TEST_POP);

    interpret(&chunk);
    disassemble_chunk(&chunk);
    

    free_chunk(&chunk);
}

