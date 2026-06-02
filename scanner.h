#pragma once

// Default velkost dyn buff
#define DEF_STRING_SIZE 256
// Meni velkost podla obsadenosti
#define READ_END_SIZE (int)(sizeof(READ_END) / sizeof(READ_END[0]))
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "ast.h"

extern char* strdup(const char*);

// TOKEN TYPY
typedef enum {
    // Interne
    TOK_ERR_LEX, // Chyba lexikalnej analyzy
    TOK_ERR_NO, // Vyuzivane na niektore vnutorne funkcie lex
    //TOK_ERR_IMPLEMENT, // Chyba (IBA DEBUG/NEPOUZIVANE)

    // Interne pre parser
    TOK_EXPR_OPEN,      // < (> se nevklada na stack)
    TOK_NTERM_EXPR,     // Neterminal zastupujuci podvyraz
    
    // File
    TOK_EOF, // Koniec suboru
    TOK_EOL, // Newline (slouzi aj ako ukoncovaci terminal pre ucely parseru vyrazov)

    // Prolog
    TOK_PR_IMPORT,
    TOK_PR_CLASS,
    TOK_FOR, // aj cykly
    TOK_IFJ, // prolog aj Integrovane funkcie !!!
    
    // Premenne 
    TOK_VAR, // iba VAR
    TOK_STATIC, // funkcia
    
    // Identifikatory
    TOK_IDENTIF, // vseobecny
    TOK_GLOB_VAR, // globalny __
    
    // Podmienky a cykly
    TOK_IF, 
    TOK_ELSE,
    TOK_IS, // Berie Num String Null
    TOK_IN,
    TOK_NUM_C, // Num typ
    TOK_STRING_C, // String typ
    TOK_NULL_C, // Null typ
    TOK_WHILE,
    TOK_RETURN,
    TOK_BREAK,
    TOK_CONTINUE,

    // Hodnoty
    TOK_NULL, // null hodnota
    TOK_NUM_INT, // cislo aj hex prevedeny
    TOK_NUM_FLOAT, 
    TOK_STRING,

    TOK_PLUS, // +
    TOK_MINUS, // -
    TOK_MUL, // *
    TOK_DIV, // /
    TOK_ASSIGN, // =

    TOK_EQ, // ==// Dynamicky buffer na pointre
    TOK_NEQ, // !=
    TOK_SMALLER, // <
    TOK_SMALLER_EQ, // <=
    TOK_GREATER, // >
    TOK_GREATER_EQ, // >=
    
    TOK_DOT, // . bodka mimo float
    TOK_2DOT, // .. pre cyklus
    TOK_3DOT, // ... pre cyklus
    TOK_COMMA, // ,
    TOK_LPAREN, // (
    TOK_RPAREN, // )
    TOK_LBRACE, // {
    TOK_RBRACE, // }

} token_type_t;

// Data v tokene
typedef struct {
    int64_t num_int;
    double num_float;
    char* string; // Vyuzivane aj ako nazov ID

    ast_node_t* ast_node; // Pro interní použití parseru výrazů
} token_data_t;

// Token ktory funkcia vracia
typedef struct {
    token_type_t type;
    token_data_t data;

} token_t;

// Dynamicky buffer na retazce (moze mat neobmedzenu velkost)
typedef struct {
    char* data; // ptr
    size_t idx; // aktualny index
    size_t capacity; // maximalna kapacita
} dyn_buff_t;

// Dynamicky buffer na pointre (moze mat neobmedzenu velkost)
typedef struct dyn_ptr_arr {
    char** data; // ptr
    size_t idx; // aktualny index
    size_t capacity; // maximalna kapacita
} dyn_ptr_arr_t;

// Scanner
token_t* get_next_token();

token_t* allocate_token(token_type_t type);

bool free_token(token_t* token);


// Dynamicky buffer (nekonecny char string)
dyn_buff_t* dyn_buff_init();

bool dyn_buff_add(char c, dyn_buff_t* buffer);

bool dyn_buff_free(dyn_buff_t* buffer);

// Dynamicky array pointerov
dyn_ptr_arr_t* dyn_ptr_arr_init();

bool dyn_ptr_arr_add(char* c, dyn_ptr_arr_t* buffer);

bool dyn_ptr_arr_insert(char* c, int index, dyn_ptr_arr_t* buffer);

bool dyn_ptr_arr_free(dyn_ptr_arr_t* buffer);
