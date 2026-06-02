#pragma once

#include "ast.h"
#include "syntax.h"
#include "scanner.h"
#include "symtable.h"

// Dynamický buffer na výrazy
typedef struct {
	token_t** data;		// Pointer
	size_t idx;			// Aktuální index
	size_t capacity;	// Maximální kapacita
} dyn_expr_arr_t;

result_t parse_expression(token_t** token, ast_node_t** output_ast, char* block_path, ht_table_t* symtable);
