#include <stdio.h>
#include <stdlib.h>
#include "scanner.h"
#include "parser.h"



void walk_ast(EXPRESSION *ast) {
    if (ast->type == BINARY) {
        printf("(");
        TOKEN t = ast->operator;
        switch (t.type) {
            case LEFT_PAREN:  printf("("); break;
            case RIGHT_PAREN: printf(")"); break;
            case COMMA:       printf(","); break;
            case PLUS:        printf("+"); break;
            case MINUS:       printf("-"); break;
            case STAR:        printf("*"); break;
            case SLASH:       printf("/"); break;
            case DOT:         printf("."); break;
        }
        printf(" ");
        walk_ast(ast->left);
        printf(" ");
        walk_ast(ast->right);

        printf(")");
    } else if (ast->type == LITERAL) {
        printf("%lf", ast->literal.number);
    }
}


int main(int argc, char **argv) {

    // const char *number = "123a";
    // char *next = NULL;
    // double d = strtod(&number[1], &next);

    // printf("%lf\n", d);
    // printf("%s\n", next);

    // int index = (next - &number[1]) / sizeof (char);
    // printf("%d\n", index);
    const char *expr = "1 + 2 + 3 * 4 - 5";
    TOKENARRAY ta;
    tokenize(expr, &ta);
    printf("Tokens: \n");
    print_ta(ta);

    EXPRESSION *ast_expr;
    parse(ta, &ast_expr);

    walk_ast(ast_expr);
    return 0;
}

