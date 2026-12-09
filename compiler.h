#ifndef COMPILER_H
#define COMPILER_H

#include "scanner.h"

int compile(const char *source);

#if defined(COMPILER_IMPLEMENTATION)

int compile(const char *source) {
    init_scanner(source);

    while (1) {
        TOKEN t = scan_a_token();

        if (t.type == TOKEN_EOF) return 1;

        printf("type: %d, content: ", t.type);

        for (int i = 0; i < t.len; i++) {
            printf("%c", t.start[i]);
        }

        printf("\n");
    }
    
}


#endif //COMPILER_IMPLEMENTATION

#endif //COMPILER_H