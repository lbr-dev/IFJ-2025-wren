#pragma once

#include <stdlib.h>

#include "scanner.h"

typedef enum {
	PARSE_SUCCESS = 0,
	PARSE_LEX_ERROR = 1,
	PARSE_SYNTAX_ERROR = 2,
	PARSE_UNDEF_FN_ERROR = 3,
	PARSE_VAR_REDEF_ERROR = 4,
	PARSE_FN_PARAM_ERROR = 5,
	PARSE_TYPE_ERROR = 6,
	PARSE_OTHER_SEM_ERROR = 10,
	PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR = 99,

	// Speciální hodnory
	PARSE_BREAK = -1 // Indikuje, že kód, který volá funkci, která toto vrací, má provést break
} result_t;

// Struktura, která se bude používat jako value v tabulce symbolů
typedef struct {
} symbol_t;

#define try_to_free_token()\
if (token != NULL && !free_token(token))\
	return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;\
token = NULL

#define next_token()\
try_to_free_token();\
token = get_next_token()

#define expect_token(expected_token)\
if (token->type == TOK_ERR_LEX)\
	return PARSE_LEX_ERROR;\
if (token->type != expected_token)\
	return PARSE_SYNTAX_ERROR

#define expect_new_token(expected_token)\
next_token();\
expect_token(expected_token)

#define check(command)\
if ((result = command) != 0) {\
	try_to_free_token();\
	return result;\
}

#define ast_descend(desc_type)\
ast_node = ast_node_create(ast_node);\
ast_node->type = desc_type;\
if (ast_node == NULL)\
	return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

// Funkce pro přidávání do cesty v tabulce symbolů
result_t append_num_to_block_path(char** block_path, char symbol, int number);
result_t append_str_to_block_path(char** block_path, char symbol, char* string);
result_t append_num_to_block_path_new(char** new_block_path, char* block_path, char symbol, int number);
result_t append_str_to_block_path_new(char** new_block_path, char* block_path, char symbol, char* string);

result_t parse_program(ast_node_t* ast_node);
result_t eat_newlines();
result_t parse_prolog();
result_t parse_fn_params(bool multiple_params, int* param_count_ret, dyn_ptr_arr_t* param_arr);
result_t parse_declaration(char* block_path, ast_node_t* ast_node);
result_t parse_block(char* block_path, ast_node_t* ast_node);
result_t parse_function(ast_node_t* ast_node);
result_t parse_epilog();
