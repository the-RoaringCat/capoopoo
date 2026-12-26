#ifndef COMPILER_H
#define COMPILER_H

#include <stdarg.h>


#include "scanner.h"
#include "chunk.h"
#include "value.h"

typedef struct parser {
    TOKEN previous_token;
    TOKEN current_token;

    int is_error;
    int is_panic;
    int previous_instruction_offset;
    int previous_instruction_len;
} PARSER;

typedef struct {
    TOKEN name;
    uint16_t depth;
    int is_captured;
} LOCAL;

typedef struct {
    int start_depth;
    int update_offset;
} LOOP;

typedef struct {
    int is_local;
    int index;
} Upvalue;

typedef struct compiler{
    struct compiler *previous_compiler;
    OBJ_FUNCTION *function;
    int is_function;

    LOCAL locals[UINT8_MAX + 1];
    int depth;
    int count;

    Upvalue upvalues[UINT8_MAX + 1];
    int upvalue_count; 

    LOOP loops[UINT8_MAX + 1];
    int loop_count;

} COMPILER;

typedef enum {
  PREC_NONE = 0,
  PREC_ASSIGNMENT,  // =
  PREC_OR,          // or
  PREC_AND,         // and
  PREC_EQUALITY,    // == !=
  PREC_COMPARISON,  // < > <= >=
  PREC_TERM,        // + -
  PREC_FACTOR,      // * /
  PREC_UNARY,       // ! -
  PREC_CALL,        // . ()
  PREC_PRIMARY
} Precedence;



typedef void (*Operation)();

typedef struct {
    Operation prefix_op;
    Operation infix_op;
    Precedence precedence;
} ParseRule;
OBJ_FUNCTION *compile(const char *source);
void expression_statement();
void expression();
void grouping();
void variable();
void unary();
void binary();
void assignment();
void number();
void string();
void literal();
void declaration();
void statement();
void init_parser();
void or();
void and();
void call();
void emit_bytes(int count, ...);
int remove_last_instruction();

ParseRule rules[] = {
  [TOKEN_LEFT_PAREN]    = {grouping, call,   PREC_CALL},
  [TOKEN_RIGHT_PAREN]   = {NULL,     NULL,   PREC_NONE},
  [TOKEN_LEFT_BRACE]    = {NULL,     NULL,   PREC_NONE}, 
  [TOKEN_RIGHT_BRACE]   = {NULL,     NULL,   PREC_NONE},
  [TOKEN_COMMA]         = {NULL,     NULL,   PREC_NONE},
  [TOKEN_DOT]           = {NULL,     NULL,   PREC_NONE},
  [TOKEN_MINUS]         = {unary,    binary, PREC_TERM},
  [TOKEN_PLUS]          = {NULL,     binary, PREC_TERM},
  [TOKEN_SEMICOLON]     = {NULL,     NULL,   PREC_NONE},
  [TOKEN_SLASH]         = {NULL,     binary, PREC_FACTOR},
  [TOKEN_STAR]          = {NULL,     binary, PREC_FACTOR},
  [TOKEN_BANG]          = {unary,     NULL,   PREC_NONE},
  [TOKEN_BANG_EQUAL]    = {NULL,     binary, PREC_EQUALITY},
  [TOKEN_EQUAL]         = {NULL,     assignment,   PREC_ASSIGNMENT},
  [TOKEN_PLUS_EQUAL]    = {NULL,     assignment,   PREC_ASSIGNMENT},
  [TOKEN_MINUS_EQUAL]   = {NULL,     assignment,   PREC_ASSIGNMENT},
  [TOKEN_STAR_EQUAL]    = {NULL,     assignment,   PREC_ASSIGNMENT},
  [TOKEN_SLASH_EQUAL]   = {NULL,     assignment,   PREC_ASSIGNMENT},
  [TOKEN_EQUAL_EQUAL]   = {NULL,     binary, PREC_EQUALITY},
  [TOKEN_GREATER]       = {NULL,     binary, PREC_COMPARISON},
  [TOKEN_GREATER_EQUAL] = {NULL,     binary, PREC_COMPARISON},
  [TOKEN_LESS]          = {NULL,     binary, PREC_COMPARISON},
  [TOKEN_LESS_EQUAL]    = {NULL,     binary, PREC_COMPARISON},
  [TOKEN_IDENTIFIER]    = {variable,     NULL,   PREC_NONE},
  [TOKEN_STRING]        = {string,     NULL,   PREC_NONE},
  [TOKEN_NUMBER]        = {number,   NULL,   PREC_NONE},
  [TOKEN_AND]           = {NULL,     and,   PREC_AND},
  [TOKEN_CLASS]         = {NULL,     NULL,   PREC_NONE},
  [TOKEN_CONTINUE]      = {NULL,     NULL,   PREC_NONE},
  [TOKEN_ELSE]          = {NULL,     NULL,   PREC_NONE},
  [TOKEN_FALSE]         = {literal,     NULL,   PREC_NONE},
  [TOKEN_FOR]           = {NULL,     NULL,   PREC_NONE},
  [TOKEN_FUN]           = {NULL,     NULL,   PREC_NONE},
  [TOKEN_IF]            = {NULL,     NULL,   PREC_NONE},
  [TOKEN_NIL]           = {literal,     NULL,   PREC_NONE},
  [TOKEN_OR]            = {NULL,     or,   PREC_OR},
  [TOKEN_PRINT]         = {NULL,     NULL,   PREC_NONE},
  [TOKEN_RETURN]        = {NULL,     NULL,   PREC_NONE},
  [TOKEN_SUPER]         = {NULL,     NULL,   PREC_NONE},
  [TOKEN_THIS]          = {NULL,     NULL,   PREC_NONE},
  [TOKEN_TRUE]          = {literal,     NULL,   PREC_NONE},
  [TOKEN_VAR]           = {NULL,     NULL,   PREC_NONE},
  [TOKEN_WHILE]         = {NULL,     NULL,   PREC_NONE},
  [TOKEN_ERROR]         = {NULL,     NULL,   PREC_NONE},
  [TOKEN_EOF]           = {NULL,     NULL,   PREC_NONE},
};

PARSER parser;
COMPILER *current_compiler = NULL;




#if defined(COMPILER_IMPLEMENTATION)
static CHUNK *get_current_chunk() {
    return &current_compiler->function->chunk;
}

static void compile_error(const char *message) {
    if (parser.is_panic) {
        return;
    }
    parser.is_error = 1;
    parser.is_panic = 1;
    printf("At line %d: \x1b[31merror:\x1b[0m %s\n", parser.current_token.line, message);
    printf(" |  ");
    print_token(parser.current_token);
    scanner_print_a_line();
    printf("\n");
    printf(" |  \n");
}

static void parser_advance() {
    parser.previous_token = parser.current_token;

    while (1) {
        parser.current_token = scan_a_token();
       
        if (parser.current_token.type != TOKEN_ERROR) {
            //print_token(parser.current_token);
            break;
        }
        
        compile_error(parser.current_token.start);
    }
}

TOKEN consume(TokenType type, char *message) {
    if (parser.current_token.type == type) {
        parser_advance();
        return parser.previous_token;
    }

    compile_error(message);
    return parser.previous_token;
}

int match(TokenType type) {
    if (parser.current_token.type != type)
        return 0;

    parser_advance();
    return 1;
}

static void emit_constant(Value constant, OPCODE opcode) {
    int index;
    if (opcode == OP_GET_LOCAL || opcode == OP_GET_UPVALUE) {
        index = (int)constant.number;
    } else {
        index = add_constant(get_current_chunk(), constant);
    }
    uint8_t index_high = (index & 0xFF00) >> 8; //higher 8bit
    uint8_t index_low = index & 0x00FF;         //lower 8bit

    if (index_high == 0) {
        emit_bytes(3, OP_ADDR, index_low, opcode);
        return;
    }
    emit_bytes(4, OP_ADDR_16, index_low, index_high, opcode);
}

void init_parser() {
    parser.is_error = 0;
    parser.is_panic = 0;
}

OBJECT *new_function() {
    OBJ_FUNCTION *obj_fun_p = (OBJ_FUNCTION *)malloc(sizeof(OBJ_FUNCTION));

    obj_fun_p->arity = 0;
    obj_fun_p->upvalue_count = 0;
    obj_fun_p->name = NULL;
    init_chunk(&obj_fun_p->chunk);

    OBJECT *obj_p = (OBJECT *)obj_fun_p;
    obj_p->type = FUNCTION;
    return obj_p;
}

OBJ_CLOSURE *new_closure(OBJ_FUNCTION *function) {
    OBJ_CLOSURE *closure = (OBJ_CLOSURE *)malloc(sizeof(OBJ_CLOSURE));

    closure->object.type = CLOSURE;
    closure->function = function;
    closure->upvalue_count = function->upvalue_count;

    closure->upvalues = (OBJ_UPVALUE **)malloc(sizeof(OBJ_UPVALUE *) * function->upvalue_count);
    for (int i = 0; i < closure->upvalue_count; i++) {
        closure->upvalues[i] = NULL;
    }
    return closure;
}

OBJ_UPVALUE *new_upvalue(Value *vp) {
    OBJ_UPVALUE *upvalue = (OBJ_UPVALUE *)malloc(sizeof(OBJ_UPVALUE));

    upvalue->object.type = UPVALUE;
    upvalue->vp = vp;
    upvalue->next = NULL;
    return upvalue;
}

void init_compiler(COMPILER *compiler, int is_function) {
    compiler->previous_compiler = current_compiler;
    current_compiler = compiler;

    compiler->is_function = is_function;
    compiler->count = 0;
    compiler->depth = 0;
    compiler->loop_count = 0;
    compiler->upvalue_count = 0;
    compiler->function = (OBJ_FUNCTION *)new_function();    
}

OBJECT *end_compiler() {
    OBJ_FUNCTION *obj_fun_p = current_compiler->function;
    obj_fun_p->upvalue_count = current_compiler->upvalue_count;

#if defined(DEBUG_IMPLEMENTATION)
    if (parser.is_error == 0)
        disassemble_chunk(obj_fun_p);
#endif

    current_compiler = current_compiler->previous_compiler;
    return (OBJECT *)obj_fun_p;
}

OBJ_FUNCTION *compile(const char *source) {

    COMPILER compiler;
    init_compiler(&compiler, 0);
    
    init_parser();
    init_scanner(source);

    
    parser_advance();
    while (parser.current_token.type != TOKEN_EOF) {
        declaration();
    }

    consume(TOKEN_EOF, "expecting an EOF token at the end of file");
    emit_bytes(1, OP_EXIT);

    OBJ_FUNCTION *function = (OBJ_FUNCTION *)end_compiler();

    if (parser.is_error)
        return NULL;

    return function;
}

void parse_precedence(Precedence precedence) {
    parser_advance();
    TokenType operation = parser.previous_token.type;
    Operation prefix_op = rules[operation].prefix_op;
    if (prefix_op == NULL) {
        compile_error("expecting an expression");
    }
   
    prefix_op();

    while (precedence <= rules[parser.current_token.type].precedence) {
        parser_advance();
        Operation infix_op = rules[parser.previous_token.type].infix_op;
        infix_op();
    }
}


int remove_last_instruction(uint8_t bytes_removed[4]) {
    CHUNK *chunk = get_current_chunk();
    int len = chunk->len - parser.previous_instruction_offset;
    delete_chunk(chunk, len);
    for (int i = 0; i < 4; i++) {
        bytes_removed[i] = (i < len) ? chunk->bytes[chunk->len + i] : '\0';
    }
    return len;
}


void assignment() {
    TokenType operator = parser.previous_token.type;

    if (get_current_chunk()->len == (parser.previous_instruction_offset + 1)) {
        //reason: OP_GET is at least 3 bytes, if there is a single byte op at the end, it is not an lvalue
        compile_error("expecting lvalue before assignment");
    }

    uint8_t prev[4];
    int len = remove_last_instruction(prev); //remove get instruction

    if (operator != TOKEN_EQUAL) {
        //restore the get instruction
        if (len == 3) {
            emit_bytes(len, prev[0], prev[1], prev[2]);
        } else {
            emit_bytes(len, prev[0], prev[1], prev[2], prev[3]);
        }
    }

    parse_precedence(PREC_ASSIGNMENT); //right associate

    switch (operator) {
        case TOKEN_PLUS_EQUAL:   emit_bytes(1, (uint8_t)OP_PLUS); break;
        case TOKEN_MINUS_EQUAL:  emit_bytes(1, (uint8_t)OP_MINUS); break;
        case TOKEN_STAR_EQUAL:   emit_bytes(1, (uint8_t)OP_MULTIPLY); break;
        case TOKEN_SLASH_EQUAL:  emit_bytes(1, (uint8_t)OP_DIVIDE); break;
        default :                break;
    }

    //+ 1 to change to set instruction
    if (len == 3) {
        emit_bytes(len, prev[0], prev[1], prev[2] + 1);
        return;
    }
    emit_bytes(len, prev[0], prev[1], prev[2], prev[3] + 1);
}

int add_upvalue(COMPILER *compiler, int index, int is_local) {
    for (int i = 0; i < compiler->upvalue_count; i++) {
        if (index == compiler->upvalues[i].index &&
            is_local == compiler->upvalues[i].is_local) return i;
    }
    
    compiler->upvalues[compiler->upvalue_count].index = index;
    compiler->upvalues[compiler->upvalue_count].is_local = is_local;
    return compiler->upvalue_count++;
}


int find_local(TOKEN name, COMPILER *compiler) {
    //search in all enclosing scope within a function
    for (int i = compiler->count - 1; i >= 0; i--) {
        LOCAL local = compiler->locals[i];

        if (local.name.len == name.len && memcmp(local.name.start, name.start, name.len) == 0)
            return i;

    }
    return -1; //not in locals then must be global
}

int find_upvalue(TOKEN name, COMPILER *compiler) {
    if (compiler->previous_compiler == NULL) return -1;

    int index = find_local(name, compiler->previous_compiler); //find the enclosing function's local
    int upvalue_index;
    if (index != -1) {
        compiler->previous_compiler->locals[index].is_captured = 1;
        upvalue_index = add_upvalue(compiler, index, 1); 
        return upvalue_index;
    } 

    upvalue_index = find_upvalue(name, compiler->previous_compiler);
    if (upvalue_index != -1) {
       
        return add_upvalue(compiler, upvalue_index, 0);
    }
    
    return -1;
}



void variable() {
    int local_index = find_local(parser.previous_token, current_compiler);
    if (local_index != -1) {
        emit_constant(NUMBER_INIT(local_index), OP_GET_LOCAL);
        return;
    }

    int upvalue_index= find_upvalue(parser.previous_token, current_compiler);
    if (upvalue_index != -1) {
        emit_constant(NUMBER_INIT(upvalue_index), OP_GET_UPVALUE);
        return;
    }

    emit_constant(STRING_INIT(obj_constant_string_init(parser.previous_token.len, parser.previous_token.start)), OP_GET_GLOBAL);
}

void add_local_variable(TOKEN t) {
    int index = find_local(t, current_compiler);
    if (index != -1 && current_compiler->locals[index].depth == current_compiler->depth) {
        compile_error("local variable redefination");
    }

    LOCAL *new_local = &current_compiler->locals[current_compiler->count++];
    new_local->name = t;
    new_local->depth = current_compiler->depth;
    new_local->is_captured = 0;
}

void variable_declaration() {
    TOKEN t = consume(TOKEN_IDENTIFIER, "expecting an identifier after keyword \"var\"");
    

    if (match(TOKEN_EQUAL)) {
        expression();
    } else {
        emit_bytes(1, (uint8_t)OP_NIL);
    }

    if (current_compiler->depth == 0) {
        //only global requires look up, locals are already on the stack, done by above lines
        emit_constant(STRING_INIT(obj_constant_string_init(t.len, t.start)), OP_DEFINE_GLOBAL);
    } else {
        add_local_variable(t);
    }

    consume(TOKEN_SEMICOLON, "expecting a semicolon ';' at the end of a variable declaration");
}

void begin_scope() {
    current_compiler->depth++;
}

void close_upvalue() {

}

void end_scope() {
    current_compiler->depth--;
    while (current_compiler->count > 0 && current_compiler->locals[current_compiler->count - 1].depth > current_compiler->depth) {
        if (current_compiler->locals[current_compiler->count - 1].is_captured) {
            emit_bytes(1, OP_CLOSE_UPVALUE);
        } else {
            emit_bytes(1, OP_POP);
        }
        current_compiler->count--;
    }
}

void block() {
    begin_scope();
    while (parser.current_token.type != TOKEN_RIGHT_BRACE && parser.current_token.type != TOKEN_EOF) {
        declaration();
    }
    end_scope();
    consume(TOKEN_RIGHT_BRACE, "expecting an ending right brace '}' at the end of a block");
}

void sync() {
    parser.is_panic = 0;

    while (parser.current_token.type != TOKEN_EOF) {
        if (parser.previous_token.type == TOKEN_SEMICOLON) return;

        switch (parser.current_token.type) {
            case TOKEN_VAR:
            case TOKEN_WHILE:
            case TOKEN_FUN:
            case TOKEN_FOR:
            case TOKEN_IF:
            case TOKEN_RETURN:
            case TOKEN_PRINT:
            case TOKEN_LEFT_BRACE:
                return;
        }

        parser_advance();
    }
}

uint8_t argument_list() {
    uint8_t count = 0;
    if (parser.current_token.type == TOKEN_RIGHT_PAREN) return count;
    while (1) {
        expression();
        count++;

        if (!match(TOKEN_COMMA)) {
            return count;
        }
    }
}

void call() {
    uint8_t arg_count = argument_list();
    consume(TOKEN_RIGHT_PAREN, "expecting a right parenthesis after function parameters");
    emit_bytes(2, OP_CALL, arg_count);
}

void return_statement() {
    if (current_compiler->is_function == 0) {
        emit_bytes(1, OP_EXIT);
        expression();
        consume(TOKEN_SEMICOLON, "expecting a semicolon ';' at the end of a statement");
        return;
    }

    if (parser.current_token.type == TOKEN_SEMICOLON) {
        emit_bytes(1, OP_NIL);
    } else {
        expression();
    }

    consume(TOKEN_SEMICOLON, "expecting a semicolon ';' at the end of a statement");
    emit_bytes(1, OP_RETURN);
}

int parameter_list() {
    int count = 0;
    if (parser.current_token.type == TOKEN_RIGHT_PAREN) return count;
    while (1) {
        TOKEN t = consume(TOKEN_IDENTIFIER, "expecting a function parameter");
        add_local_variable(t);
        count++;

        if (!match(TOKEN_COMMA)) {
            return count;
        }
    }
}

void function_defination(TOKEN name) {
    COMPILER compiler;
    init_compiler(&compiler, 1);   
    current_compiler->function->name = (OBJ_STRING *)obj_constant_string_init(parser.previous_token.len, parser.previous_token.start);
    
    begin_scope(); //so that parameters live in the stack
    add_local_variable(name); //name of the function
    consume(TOKEN_LEFT_PAREN, "expecting a left parenthesis '(' after function identifier");
    current_compiler->function->arity = parameter_list() + 1;
    consume(TOKEN_RIGHT_PAREN, "expecting a right parenthesis ')' after function parameters");
    consume(TOKEN_LEFT_BRACE, "expecting a left brace '{' before function body");
    block();
    CHUNK *chunk = get_current_chunk();
    if (chunk->len == 0 || chunk->bytes[chunk->len - 1] != OP_RETURN) {
        emit_bytes(2, OP_NIL, OP_RETURN);
    }
    OBJECT *function = end_compiler();

    emit_constant(FUNCTION_INIT(function), OP_CLOSURE); //push to the stack, tell vm to create a closure

    for (int i = 0; i < compiler.upvalue_count; i++) {
        emit_bytes(1, (uint8_t)compiler.upvalues[i].is_local);
        emit_bytes(1, (uint8_t)compiler.upvalues[i].index);
    }


}

void function_declaration() {
    TOKEN t = consume(TOKEN_IDENTIFIER, "expecting a function identifier");

    function_defination(t); //this should leave a function object on the stack

    if (current_compiler->depth == 0) {
        //global
        emit_constant(STRING_INIT(obj_constant_string_init(t.len, t.start)), OP_DEFINE_GLOBAL);
    } else {
        add_local_variable(t);
    }
}

void declaration() {
    if (match(TOKEN_VAR)) {
        variable_declaration();
    } else if (match(TOKEN_FUN)) {
        function_declaration();
    } else {
        statement();
    }

    if (parser.is_panic) 
        sync();
}

void set_jump_distance_backward(int jump_instruction_offset, int target_offset) {
    int distance = jump_instruction_offset + 3 - target_offset;
    uint8_t low_distance = distance & 0x00FF;
    uint8_t high_distance = (distance >> 8) & 0xFF;

    get_current_chunk()->bytes[jump_instruction_offset + 1] = low_distance;
    get_current_chunk()->bytes[jump_instruction_offset + 2] = high_distance;
}

void set_jump_distance_to_current(int jump_instruction_offset, int is_skipping_last) {
    int distance = parser.previous_instruction_offset - (jump_instruction_offset + 3); //+3 for jump instruction is 3 byte long

    if (is_skipping_last) distance += parser.previous_instruction_len;

    if (distance > UINT16_MAX) {
        compile_error("jump distance too large");
        return;
    }

    uint8_t low_distance = distance & 0x00FF;
    uint8_t high_distance = (distance >> 8) & 0xFF;

    get_current_chunk()->bytes[jump_instruction_offset + 1] = low_distance;
    get_current_chunk()->bytes[jump_instruction_offset + 2] = high_distance;
}

void if_statement() {
    //*********************//
    //     if condition    //    
    //*********************//
    consume(TOKEN_LEFT_PAREN, "expecting a left parenthesis '(' after if");
    expression(); //condition
    consume(TOKEN_RIGHT_PAREN, "expecting a right parenthese ')' after a condition");

    emit_bytes(4, OP_JUMP_FALSE, 0, 0, OP_POP); //offset not yet computed
    int then_skip_jump_offset = parser.previous_instruction_offset;
    
    
    //*********************//
    //    then block      //    
    //*********************//
    statement();
    emit_bytes(3, OP_JUMP, 0, 0);
    int then_finish_jump_offset = parser.previous_instruction_offset;
    
    emit_bytes(1, OP_POP);
    set_jump_distance_to_current(then_skip_jump_offset, 0); //at the second OP_POP

    //*********************//
    //     else block      //    
    //*********************//

    if (match(TOKEN_ELSE)) statement();

    set_jump_distance_to_current(then_finish_jump_offset, 1); //after second OP_POP when no else OR after else
}

void begin_loop(){
    current_compiler->loops[current_compiler->loop_count++].start_depth = current_compiler->depth;
}

void save_loop_body_offset(int update_offset) {
    current_compiler->loops[current_compiler->loop_count - 1].update_offset = update_offset;
}

void end_loop() {
    current_compiler->loop_count--;
}

void while_statement() {
    begin_loop();
    int start_offset = get_current_chunk()->len;
    save_loop_body_offset(start_offset);
    
    consume(TOKEN_LEFT_PAREN, "expecting a left parenthesis '(' after while");
    expression(); //condition
    consume(TOKEN_RIGHT_PAREN, "expecting a right parenthese ')' after a condition");
    
    emit_bytes(4, OP_JUMP_FALSE, 0, 0, OP_POP); //offset not yet computed
    int body_skip_jump_offset = parser.previous_instruction_offset;
    
    //*********************//
    //        body         //    
    //*********************//
    statement();
    emit_bytes(3, OP_JUMP_BACK, 0, 0);
    int body_loop_jump_offset = parser.previous_instruction_offset;
    set_jump_distance_backward(body_loop_jump_offset, start_offset);
    
    emit_bytes(1, OP_POP);
    set_jump_distance_to_current(body_skip_jump_offset, 0); 
    end_loop();
}

void for_statement() {
    begin_scope();
    begin_loop();
    consume(TOKEN_LEFT_PAREN, "expecting a left parenthesis '(' after for");
    //*********************//
    //        init         //    
    //*********************//
    if (parser.current_token.type != TOKEN_SEMICOLON) {
        declaration();
    } else {
        expression_statement();
    }
    
    //*********************//
    //      condition      //    
    //*********************//
    int condition_offset = get_current_chunk()->len;
    if (parser.current_token.type != TOKEN_SEMICOLON) {
        expression();
    } else {
        emit_bytes(1, OP_TRUE);
    }
    consume(TOKEN_SEMICOLON, "expecting a semicolon ';' after condition");
    emit_bytes(4, OP_JUMP_FALSE, 0, 0, OP_POP);
    int body_skip_jump_offset = parser.previous_instruction_offset;
    emit_bytes(3, OP_JUMP, 0, 0);
    int body_enter_jump_offset = parser.previous_instruction_offset;

    //*********************//
    //      update         //    
    //*********************//
    int update_offset = get_current_chunk()->len;
    save_loop_body_offset(update_offset);
    if (parser.current_token.type != TOKEN_RIGHT_PAREN) {
        expression();
        emit_bytes(1, OP_POP);
    }
    emit_bytes(3, OP_JUMP_BACK, 0, 0);
    int body_loop_jump_offset = parser.previous_instruction_offset;
    set_jump_distance_backward(body_loop_jump_offset, condition_offset);

    consume(TOKEN_RIGHT_PAREN, "expecting a right parenthese ')' after for clauses");

    //*********************//
    //        body         //    
    //*********************//
    set_jump_distance_to_current(body_enter_jump_offset, 1);

    statement();
    emit_bytes(3, OP_JUMP_BACK, 0, 0);
    int body_finish_jump_offset = parser.previous_instruction_offset;
    set_jump_distance_backward(body_finish_jump_offset, update_offset);
    emit_bytes(1, OP_POP);
    set_jump_distance_to_current(body_skip_jump_offset, 0);
    end_loop();
    end_scope();
}

void continue_statement() {
    if (current_compiler->loop_count == 0) {
        compile_error("continue should only be used in a loop");
        return;
    }
    int current_depth = current_compiler->depth;
    int current_local_count = current_compiler->count;
    for (int i = current_depth; i > current_compiler->loops[current_compiler->loop_count - 1].start_depth; i--) {
        end_scope();
    }

    //restore so that end of a block could call end_scope as if there is no continue
    current_compiler->depth = current_depth; 
    current_compiler->count = current_local_count;

    emit_bytes(3, OP_JUMP_BACK, 0, 0);
    int jump_instruction_offset = parser.previous_instruction_offset;
    set_jump_distance_backward(jump_instruction_offset, current_compiler->loops[current_compiler->loop_count - 1].update_offset);
    consume(TOKEN_SEMICOLON, "expecting a semicolon after a continue statement");
}

void and() {
    emit_bytes(3, OP_JUMP_FALSE, 0, 0); //short circuit
    int jump_false_offset = parser.previous_instruction_offset;
    emit_bytes(1, OP_POP);
    parse_precedence(PREC_AND + 1);
    set_jump_distance_to_current(jump_false_offset, 1);
    emit_bytes(1, OP_BOOLEAN);
}

void or() {
    emit_bytes(3, OP_JUMP_FALSE, 0, 0); //goto eval the second
    int jump_false_offset = parser.previous_instruction_offset;
    emit_bytes(3, OP_JUMP, 0, 0); //short circuit
    int jump_offset = parser.previous_instruction_offset;
    emit_bytes(1, OP_POP);
    set_jump_distance_to_current(jump_false_offset, 0);
    
    parse_precedence(PREC_OR + 1);

    set_jump_distance_to_current(jump_offset, 1);
    emit_bytes(1, OP_BOOLEAN);
}

void statement() {
    if (match(TOKEN_PRINT)) {
        expression();
        consume(TOKEN_SEMICOLON, "expecting a semicolon ';' at the end of a statement");
        emit_bytes(1, (uint8_t)OP_PRINT);
    } else if (match(TOKEN_IF)) {
        if_statement();
    } else if (match(TOKEN_LEFT_BRACE)) {
        block();
    } else if (match(TOKEN_WHILE)) {
        while_statement();
    } else if (match(TOKEN_FOR)) {
        for_statement();
    } else if (match(TOKEN_CONTINUE)) {
        continue_statement();
    } else if(match(TOKEN_RETURN)) {
        return_statement();
    } else {
        expression_statement();
    }
}

void expression_statement() {
    expression();
    consume(TOKEN_SEMICOLON, "expecting a semicolon ';' at the end of an expression");
    emit_bytes(1, (uint8_t)OP_POP);
}

void expression() {
    parse_precedence(PREC_ASSIGNMENT);
}

void literal() {
    TokenType type = parser.previous_token.type;

    switch (type) {
        case TOKEN_NIL: emit_bytes(1, (uint8_t)OP_NIL); break;
        case TOKEN_TRUE: emit_bytes(1, (uint8_t)OP_TRUE); break;
        case TOKEN_FALSE: emit_bytes(1, (uint8_t)OP_FALSE); break;
    }
}

void grouping() {
    expression();
    consume(TOKEN_RIGHT_PAREN, "expecting a right parenthesis ')'");
}

void unary() {
    TokenType operation = parser.previous_token.type;
    //Precedence precedence = rules[operaiton].precedence;

    switch (operation) {
        case TOKEN_MINUS:
            emit_constant(NUMBER_INIT(0), OP_CONSTANT);  //(-a) = (0 - a)
            break;
    }

    parse_precedence(PREC_UNARY); //right associate

    switch (operation) {
        case TOKEN_MINUS:
            emit_bytes(1, (uint8_t)OP_MINUS);
            break;

        case TOKEN_BANG:
            emit_bytes(1, (uint8_t)OP_NOT);
            break;
    }
}

void binary() {
    TokenType operation = parser.previous_token.type;
    Precedence precedence = rules[operation].precedence;

    parse_precedence(precedence + 1); //left associate

    switch (operation) {
        case TOKEN_PLUS: 
            emit_bytes(1, (uint8_t)OP_PLUS);
            return;
        case TOKEN_MINUS:
            emit_bytes(1, (uint8_t)OP_MINUS);
            return;
        case TOKEN_STAR:
            emit_bytes(1, (uint8_t)OP_MULTIPLY);
            return;
        case TOKEN_SLASH:
            emit_bytes(1, (uint8_t)OP_DIVIDE);
            return;

        case TOKEN_BANG_EQUAL:
            emit_bytes(2, (uint8_t)OP_EQUAL, (uint8_t)OP_NOT);
            return;
        case TOKEN_EQUAL_EQUAL:
            emit_bytes(1, (uint8_t)OP_EQUAL);
            return;
        case TOKEN_LESS:
            emit_bytes(1, (uint8_t)OP_LESS_THAN);
            return;
        case TOKEN_LESS_EQUAL:
            emit_bytes(2, (uint8_t)OP_GREATER_THAN, (uint8_t)OP_NOT);
            return;
        case TOKEN_GREATER:
            emit_bytes(1, (uint8_t)OP_GREATER_THAN);
            return;
        case TOKEN_GREATER_EQUAL:
            emit_bytes(2, (uint8_t)OP_LESS_THAN, (uint8_t)OP_NOT);
            return;
    }
}

void string() {
    emit_constant(STRING_INIT(
        obj_constant_string_init(parser.previous_token.len, parser.previous_token.start)), OP_CONSTANT);
}

void number() {    
    double constant = strtod(parser.previous_token.start, NULL);

    emit_constant(NUMBER_INIT(constant), OP_CONSTANT);   
}

void emit_bytes(int count, ...) {
    va_list bytes;
    va_start(bytes, count);

    parser.previous_instruction_offset = get_current_chunk()->len;
    parser.previous_instruction_len = count;

    for (int i = 0; i < count; i++) {
        uint8_t byte = va_arg(bytes, int);
        write_chunk(get_current_chunk(), byte); 
    }
    va_end(bytes);
}



#endif //COMPILER_IMPLEMENTATION

#endif //COMPILER_H