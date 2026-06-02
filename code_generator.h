#pragma once

#include "generator.h"

// Typy speciálního uzlu ast BREAKPOINT pro generaci částí konstrukcí
typedef enum {
    BP_FORCE_RETURN,
    BP_IF_JUMPS,
    BP_IF_THEN_END,
    BP_IF_END,
    BP_WHILE_CHECK,
    BP_WHILE_END,
    BP_FOR_END,
    BP_RETURN,
    BP_CALL,
    BP_TYPE_CHECK,
    BP_CALL_END
} generator_breakpoint_t;

// Pomocné návratové hodnoty funkcí při generaci kódu
typedef enum {
    GENERATOR_SUCC = 0,
    GENERATOR_GENERATING,
    GENERATOR_FAIL = 99
} generator_err_t;

int generate_ifj_code(ast_node_t* ast, ht_table_t* symt);
int generate_operation_code(ht_table_t* symtable, ast_node_t* node);
int generate_breakpoint();
int generate_by_node_type(ht_table_t* symtable);

int generate_func_dec(ast_node_t* node, ht_table_t* symtable);
int generate_getter_dec(ast_node_t* node, ht_table_t* symtable);
int generate_setter_dec(ast_node_t* node, ht_table_t* symtable);
int generate_if_stmt(ast_node_t* node);
int generate_while_stmt(ast_node_t* node);
int generate_for_stmt(ast_node_t* node, ht_table_t* symtable);
int generate_return_stmt(ast_node_t* node);
int generate_call_expr(ast_node_t* node);
int generate_type_check(ast_node_t* node);