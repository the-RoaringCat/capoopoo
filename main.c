#include <stdio.h>
#include <stdlib.h>
#include "scanner.h"

int main(int argc, char **argv) {

    // const char *number = "123a";
    // char *next = NULL;
    // double d = strtod(&number[1], &next);

    // printf("%lf\n", d);
    // printf("%s\n", next);

    // int index = (next - &number[1]) / sizeof (char);
    // printf("%d\n", index);
    const char *expr = "(1 + 123) / 55 * (1 - 1)";
    TOKENARRAY ta;
    tokenize(expr, &ta);
    print_ta(ta);


    return 0;



}

