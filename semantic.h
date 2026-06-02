#pragma once

#include <stdbool.h>
#include "ast.h"
#include "symtable.h"
#include "syntax.h" // Pro result_t

// Kontext pro sémantickou analýzu
typedef struct {
    ht_table_t* symtable;
    bool in_function;
    bool in_loop;
    char* current_path;
} semantic_context_t;

// Hlavní funkce pro sémantickou analýzu
result_t semantic_analysis(ast_node_t* root, ht_table_t* symtable);

// Funkce pro kontrolu existence v symtable
bool is_local_var_defined(ht_table_t* symtable, const char* var_path, size_t var_command_number);
bool is_getter_defined(ht_table_t* symtable, char* getter_name);
bool is_setter_defined(ht_table_t* symtable, char* setter_name);
