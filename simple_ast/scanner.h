#ifndef SCANNER_H
#define SCANNER_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdarg.h>

#include "common.h"

typedef enum {
    NUMBER,
    PLUS,
    MINUS,
    STAR,
    SLASH,

    LEFT_PAREN,
    RIGHT_PAREN,
    COMMA,
    DOT,

    VOID
} TOKENTYPE;

typedef struct token {
    TOKENTYPE type;
    union {
        char *string;
        double number;
        int boolean;
    };
} TOKEN;

typedef struct da_tokens {
    size_t len;
    size_t capacity;
    TOKEN *items;
} TOKENARRAY;

typedef struct tokenarray_iterator {
    TOKENARRAY ta;
    int next;
} TaIterator;

typedef enum {
    NORMAL,
    QUOTE,
    NUMERAL
} STATE;

int tokenize(const char *input, TOKENARRAY *user_t_array);
TOKEN get_previous_token(TaIterator *iter);
int match_tokens(TaIterator *iter, int count, ...);


#if defined(SCANNER_IMPLEMENTATION)

TOKEN get_previous_token(TaIterator *iter) {
    if (iter->next == 0) return (TOKEN){VOID};

    return iter->ta.items[iter->next - 1];
}



int match_tokens(TaIterator *iter, int count, ...) {
    va_list args;
    va_start(args, count);

    for (int i = 0; i < count; i++) {
        TOKENTYPE type = va_arg(args, TOKENTYPE);
        if (type == iter->ta.items[iter->next].type) {
            iter->next++; //consume
            return 1;
        }
    }

    va_end(args);
    return 0;
}

static TOKENTYPE find_type(char c) {
    switch(c) {
        case '(': 
            return LEFT_PAREN;         
        case ')':
            return RIGHT_PAREN;
        case ',':
            return COMMA;
        case '+':
            return PLUS;
        case '-':
            return MINUS;
        case '*':
            return STAR;
        case '/':
            return SLASH;
        case '.':
            return DOT;
        default:
            return VOID;
    }
}

void print_ta(TOKENARRAY ta) {
    for (size_t i = 0; i < ta.len; i++) {
        TOKEN t = ta.items[i];

        if (t.type == NUMBER) {
            printf("%lf", t.number);
        } else {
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

        }
    }
    printf("\n");
    
}


int tokenize(const char *input, TOKENARRAY *user_t_array) {
    TOKENARRAY t_array = da_INIT(TOKENARRAY);  
    

    STATE state = NORMAL;
    char left_quote = '\0';
    int word_started = 0; //need this bcos token no necessarily delim by whitespace


    for (size_t i = 0; input[i] != '\0'; i++) {
        
        char c = input[i];
        
        switch (state) {
        case NORMAL:   
            if (isdigit(c)) {
                i--;    //so that next iteration still looking at the same char
                state = NUMERAL;
            } else {
                TOKENTYPE token_type = find_type(c);
                //emit
                if (token_type != VOID) {
                    TOKEN t = {.type = token_type};
                    da_append(t_array, t);
                }
            }
            break;
        
        case NUMERAL:
            char *end_of_number = NULL;
            double d = strtod(&input[i], &end_of_number);
            
            TOKEN t;
            t.type = NUMBER;
            t.number = d;
            da_append(t_array, t);
            
            i = (end_of_number - input) / sizeof(char); //i now points to the char after the number
            i--;    //so that next iteration looking at the same char after the number
            state = NORMAL;
            break;
        } 
    } 

    *user_t_array = t_array;
    return 0;

    // error:
    //     //free whatever emitted, then free the stringbuilder
    //     for (size_t i = 0; i < t_array.len; i++) {
    //         free(t_array.items[i].value); //char *
    //     }
    //     free(sb.items);
    //     return -1;
}
#endif //SCANNER_IMPLEMENTATION
#endif //SCANNER_H