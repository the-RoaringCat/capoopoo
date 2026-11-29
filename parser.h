#ifndef PARSER_H
#define PARSER_H

#include "scanner.h"
#include "common.h"

/*  ----RULE----
    expr -> term
    term -> factor (+|- factor)*
    factor -> primary (*|/ primary)*
    primary -> NUMBER | "(" expr ")"
*/

typedef enum expression_type {
    BINARY,
    LITERAL,
    GROUP
} ExprType;

typedef struct expression {
    ExprType type;

    union {
        TOKEN operator;
        TOKEN literal;
    };
    struct expression *left;
    struct expression *right; 
} EXPRESSION;

#if defined(PARSER_IMPLEMENTATION)

//TODO, need an iterator for the ta
EXPRESSION *primary(TaIterator *iter) {
    EXPRESSION *expression = malloc(sizeof(EXPRESSION));
    TOKEN current_token = iter->ta.items[iter->next];
    iter->next++; //consume

    if (current_token.type == NUMBER) {
        expression->type = LITERAL;
        expression->literal = current_token;
        return expression;
    } 

    // if (current_token == LEFT_PAREN) {
    //     EXPRESSION *group = expr();
    //     consume(RIGHT_PAREN);
    //     expression->type = GROUP;
    //     expression->left = group;
    //     return expression;
    // }
}

EXPRESSION *factor(TaIterator *iter) {
    EXPRESSION *left = primary(iter);
    while (match_tokens(iter, 2, STAR, SLASH)) {
        TOKEN operator = get_previous_token(iter);
        EXPRESSION *right = primary(iter);
        
        EXPRESSION *temp = left;
        left = malloc(sizeof(EXPRESSION));
        left->type = BINARY;
        left->operator = operator;
        left->left = temp;
        left->right = right;
    }

    return left;
}

EXPRESSION *term(TaIterator *iter) {
    EXPRESSION *left = factor(iter);
    while (match_tokens(iter, 2, PLUS, MINUS)) {
        TOKEN operator = get_previous_token(iter);
        EXPRESSION *right = factor(iter);
        
        EXPRESSION *temp = left;
        left = malloc(sizeof(EXPRESSION));
        left->type = BINARY;
        left->operator = operator;
        left->left = temp;
        left->right = right;
    }

    return left;
}

EXPRESSION *expr(TaIterator *iter) {
    return term(iter);
}

int parse(TOKENARRAY ta, EXPRESSION **ast_expr) {
    TaIterator iter = {ta, 0};
    EXPRESSION *ast = expr(&iter);

    *ast_expr = ast;

    return 1;
}



#endif //PARSER_IMPLEMENTATION

#endif //PARSER_H