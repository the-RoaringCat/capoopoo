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


void repl() {
    char line[1024];
    while (1) {
        printf("> ");
        if (fgets(line, 1024, stdin) == NULL) {
            printf("\n");
            return;
        }     
        printf("\n");
        interpret(line);   
    }

    
}

void run_file(char *path) {
    FILE *fp = fopen(path, "rb");

    fseek(fp, 0L, SEEK_END);
    size_t len = ftell(fp);
    rewind(fp);

    char *code = (char *)malloc(sizeof(char) * (len + 1));
    size_t byte_read = fread(code, 1, len, fp);
    code[byte_read] = '\0'; //mark end of file 
    printf("script:\n%s\n=========\n", code);

    interpret(code);  
}

int main(int argc, char **argv) {
    if (argc == 1) {
        repl();
    } else if (argc == 2) {
        run_file(argv[1]);
    } else {
        fprintf(stderr, "Usage: main [path]\n");
        exit(1);
    }
}

