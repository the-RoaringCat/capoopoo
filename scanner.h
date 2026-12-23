#ifndef SCANNER_H
#define SCANNER_H

#include <string.h>
#include <ctype.h>




typedef enum token_type {
    // Single-character tokens.
    TOKEN_LEFT_PAREN = 0, TOKEN_RIGHT_PAREN,
    TOKEN_LEFT_BRACE, TOKEN_RIGHT_BRACE,
    TOKEN_COMMA, TOKEN_DOT, TOKEN_MINUS, TOKEN_PLUS,
    TOKEN_SEMICOLON, TOKEN_SLASH, TOKEN_STAR,
    // One or two character tokens.
    TOKEN_BANG, TOKEN_BANG_EQUAL,
    TOKEN_EQUAL, TOKEN_EQUAL_EQUAL,
    TOKEN_GREATER, TOKEN_GREATER_EQUAL,
    TOKEN_LESS, TOKEN_LESS_EQUAL, TOKEN_PLUS_EQUAL, TOKEN_MINUS_EQUAL, TOKEN_STAR_EQUAL, TOKEN_SLASH_EQUAL,
    // Literals.
    TOKEN_IDENTIFIER, TOKEN_STRING, TOKEN_NUMBER,
    // Keywords.
    TOKEN_AND, TOKEN_CLASS, TOKEN_CONTINUE, TOKEN_ELSE, TOKEN_FALSE,
    TOKEN_FOR, TOKEN_FUN, TOKEN_IF, TOKEN_NIL, TOKEN_OR,
    TOKEN_PRINT, TOKEN_RETURN, TOKEN_SUPER, TOKEN_THIS,
    TOKEN_TRUE, TOKEN_VAR, TOKEN_WHILE,

    TOKEN_ERROR, TOKEN_EOF
} TokenType;

typedef struct token {
    TokenType type;
    const char *start;
    int len;
    int line;
} TOKEN;

typedef struct scanner {
    const char *start;
    const char *current;
    int line;
} SCANNER;

SCANNER scanner;

void init_scanner(const char *source);
TOKEN make_token(TokenType type);
void skip_whitespace();
TOKEN make_number_token();
TOKEN make_string_token();
TOKEN make_identifier_token();
TOKEN make_error_token(const char *message);
TOKEN scan_a_token();
void scanner_print_a_line();
void print_token(TOKEN t);


#if defined(SCANNER_IMPLEMENTATION)

void init_scanner(const char *source) {
    scanner.start = source;
    scanner.current = source;
    scanner.line = 1;
}

static char scanner_advance() {
    scanner.current++;
    return scanner.current[-1];
}

static char peek(int which) {
    return scanner.current[which];
}

TOKEN make_token(TokenType type) {
    TOKEN t = {.type = type, .start = scanner.start, 
        .len = scanner.current - scanner.start, .line = scanner.line};
    return t;
}

void skip_comment() {
    if (peek(0) == '/' && peek(1) == '/') {
        while (1) {
            char c = peek(0);
            if (c == '\n')
                return;

            scanner_advance();
        }
    }
}

TOKEN scan_a_token() {
    skip_whitespace();
    scanner.start = scanner.current;
    char c = peek(0);
    
    if (c == '\0') 
        return make_token(TOKEN_EOF);

    c = scanner_advance();

    if (isdigit(c)) 
        return make_number_token();

    if (c == '\"')
        return make_string_token();

    if (isalpha(c) || c == '_') 
        return make_identifier_token();

    switch (c) {
        case '(': return make_token(TOKEN_LEFT_PAREN);
        case ')': return make_token(TOKEN_RIGHT_PAREN);
        case '{': return make_token(TOKEN_LEFT_BRACE);
        case '}': return make_token(TOKEN_RIGHT_BRACE);
        case ';': return make_token(TOKEN_SEMICOLON);
        case ',': return make_token(TOKEN_COMMA);
        case '.': return make_token(TOKEN_DOT);
        case '-': 
            if (peek(0) == '=') {
                scanner_advance();     
                return make_token(TOKEN_MINUS_EQUAL); 
            }
            return make_token(TOKEN_MINUS);
        case '+': 
            if (peek(0) == '=') {
                scanner_advance();         
                return make_token(TOKEN_PLUS_EQUAL); 
            }
            return make_token(TOKEN_PLUS);
        case '/': 
            if (peek(0) == '=') {
                scanner_advance();              
                return make_token(TOKEN_SLASH_EQUAL); 
            }
            return make_token(TOKEN_SLASH);
        case '*': 
            if (peek(0) == '=') {
                scanner_advance();
                return make_token(TOKEN_STAR_EQUAL); 
            }
            return make_token(TOKEN_STAR);

        case '=':
            if (peek(0) == '=') {
                scanner_advance();
                return make_token(TOKEN_EQUAL_EQUAL);
            }
            return make_token(TOKEN_EQUAL);

        case '!':
            if (peek(0) == '=') {
                scanner_advance();
                return make_token(TOKEN_BANG_EQUAL);
            }
            return make_token(TOKEN_BANG);

        case '<':
            if (peek(0) == '=') {
                scanner_advance();
                return make_token(TOKEN_LESS_EQUAL);
            }
            return make_token(TOKEN_LESS);

        case '>':
            if (peek(0) == '=') {
                scanner_advance();
                return make_token(TOKEN_GREATER_EQUAL);
            }
            return make_token(TOKEN_GREATER);
    }
    fprintf(stderr, "Unexpected character: 0x%02X\n",
        (unsigned int)(unsigned char)c);
    
    return make_error_token("undefined symbol");
}

void print_token(TOKEN t) {
    printf("%.*s ", t.len, t.start);
}

void scanner_print_a_line() {
    SCANNER scanner_dup = scanner; //make a copy

    while (1) {
        TOKEN t = scan_a_token();

        if (t.line > scanner_dup.line || t.type == TOKEN_ERROR || t.type == TOKEN_EOF) {
            scanner = scanner_dup;
            break;
        }

        print_token(t);
    }
}
void skip_whitespace() {
    while (1) {
        skip_comment();
        char c = peek(0);


        if (!isspace(c)) 
            return;
        
        if (c == '\n')
            scanner.line++;

        scanner_advance();
    }
}

TOKEN make_error_token(const char *message) {
    TOKEN t = make_token(TOKEN_ERROR);

    t.start = message;
    t.len = strlen(message);

    return t;
}

TOKEN make_number_token() {
    while (isdigit(peek(0)))
        scanner_advance();

    if (peek(0) == '.' && isdigit(peek(1)))
        scanner_advance(); //consume the dot

    while (isdigit(peek(0)))
        scanner_advance();

    return make_token(TOKEN_NUMBER);
}

TOKEN make_string_token() {
    scanner.start++; //skip the consumed front "
    while (1) {
        char c = peek(0);

        if (c == '\0')
            return make_error_token("missing terminating \" character");

        if (c == '\"') {
            TOKEN t = make_token(TOKEN_STRING);
            scanner_advance(); //consume but not include in the token
            return t;
        }

        scanner_advance();
    }
    
}

//X-macro learnt from V8
#define KEYWORDS(KEYWORD_GROUP, KEYWORD) \
    KEYWORD_GROUP('a')                   \
    KEYWORD("and", TOKEN_AND)            \
    KEYWORD_GROUP('c')                   \
    KEYWORD("continue", TOKEN_CONTINUE)  \
    KEYWORD_GROUP('e')                   \
    KEYWORD("else", TOKEN_ELSE)          \
    KEYWORD_GROUP('f')                   \
    KEYWORD("false", TOKEN_FALSE)        \
    KEYWORD("for", TOKEN_FOR)            \
    KEYWORD("fun", TOKEN_FUN)            \
    KEYWORD_GROUP('i')                   \
    KEYWORD("if", TOKEN_IF)              \
    KEYWORD_GROUP('n')                   \
    KEYWORD("nil", TOKEN_NIL)            \
    KEYWORD_GROUP('o')                   \
    KEYWORD("or", TOKEN_OR)              \
    KEYWORD_GROUP('p')                   \
    KEYWORD("print", TOKEN_PRINT)        \
    KEYWORD_GROUP('r')                   \
    KEYWORD("return", TOKEN_RETURN)      \
    KEYWORD_GROUP('t')                   \
    KEYWORD("true", TOKEN_TRUE)          \
    KEYWORD_GROUP('v')                   \
    KEYWORD("var", TOKEN_VAR)            \
    KEYWORD_GROUP('w')                   \
    KEYWORD("while", TOKEN_WHILE)                   



TOKEN make_identifier_token() {
    while (1) {
        char c = peek(0);
        if (!(isalpha(c) || c == '_' || isdigit(c))) 
            break;

        scanner_advance();
    }

    TOKEN t = make_token(TOKEN_IDENTIFIER);
    const int max_len = 10;
    if (t.len < 2 || t.len > max_len)
        return t; 

    
    #define KEYWORD_GROUP_CASE(c) \
        break;                \
    case c:

    #define KEYWORD(keyword, token_type) \
        {\
            /*braces to create a scope for the keyword_len variable*/\
            int keyword_len = strlen(keyword);\
            if (keyword_len == t.len &&\
                (keyword[1] == t.start[1]) &&\
                (keyword_len <= 2 || keyword[2] == t.start[2]) &&\
                (keyword_len <= 3 || keyword[3] == t.start[3]) &&\
                (keyword_len <= 4 || keyword[4] == t.start[4]) &&\
                (keyword_len <= 5 || keyword[5] == t.start[5]) &&\
                (keyword_len <= 6 || keyword[6] == t.start[6]) &&\
                (keyword_len <= 7 || keyword[7] == t.start[7]) &&\
                (keyword_len <= 8 || keyword[8] == t.start[8]) &&\
                (keyword_len <= 9 || keyword[9] == t.start[9])) {\
                t.type = token_type;\
                return t;\
            }\
        }    
    switch (t.start[0]) {
        default:
            return t;
        KEYWORDS(KEYWORD_GROUP_CASE, KEYWORD)   
    }

    return t; //if no match at all or partially match
#undef KEYWORD
#undef KEYWORD_GROUP_CASE
#undef KEYWORDS    
}

#endif //SCANNER_IMPLEMENTATION

#endif //SCANNER_H



