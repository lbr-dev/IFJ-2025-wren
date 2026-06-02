#pragma once

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <stdbool.h>
#include "ast.h"
#include "stack.h"
#include "scanner.h"
#include "symtable.h"


#define LABEL_IDX_LEN 32
// Prefixy rámců a literálů
#define _GF " GF@"
#define _LF " LF@"
#define _TF " TF@"
#define _INT " int@"
#define _FLOAT " float@"
#define _STRING " string@"
#define _BOOL " bool@"
#define _NIL " nil@"

#define _B_TRUE " bool@TRUE"        // Literály pro bool a nil
#define _B_FALSE " bool@FALSE"
#define _N_NIL " nil@NIL"

#define _VAR_TYPE_1 " GF@$TYPE1"    // Pomocné proměnné pro kontrolu typů
#define _VAR_TYPE_2 " GF@$TYPE2"
#define _AUX0 " GF@$AUX0"           // Obecné pomocné proměnné
#define _AUX1 " GF@$AUX1"          
#define _OP1 " GF@$OP1"             // Pomocné proměnné pro binární operace
#define _OP2 " GF@$OP2"
#define _BUILT_IN_FUN_ARG1 " LF@$BI_FUN_ARG1"   // Pomocné proměnné pro argumenty vestavěných funkcí
#define _BUILT_IN_FUN_ARG2 " LF@$BI_FUN_ARG2"   
#define _BUILT_IN_FUN_ARG3 " LF@$BI_FUN_ARG3"

#define _ITERATOR_VAL _LF, for_node.for_iterator_name, "$$"         // Název levého výrazu u RANGE
#define _ITERATOR_MAX_VAL _LF, for_node.for_iterator_name, "$$$$"   // Název pravého výrazu u RANGE

#define _STACK_TOP_MARKER " string@\\000S_TOP_MARKER"   // Značka pro rozpoznání původníhi vrcholu zásobníku před / po voláním funkce
#define _MAIN " main*0"             // Název povinné funkce main


void g_generate(const char* instr_name, unsigned arg_count, ...);

void g_begin(ht_table_t *symtable);
void g_glob_var_def(char *name);
void g_loc_var_def(char *name);

char* get_var_frame(ast_node_t name);
char* convert_to_g_string(char* string);

void g_push(ast_node_t value_);
void g_push_op_and_get_op_types(ast_node_t value);
void g_duplicate_stack_top();

void g_type_check(ast_type_t type);

bool g_binary_op(ast_node_t op);
bool g_assign(ast_node_t destination, ast_node_t value);
void g_plus_op(ast_node_t op_node);
void g_minus_op(ast_node_t op_node);
void g_div_op(ast_node_t op_node);
void g_star_op(ast_node_t op_node);
void g_eq_op(ast_node_t op_node);
void g_neq_op(ast_node_t op_node);
void g_lt_op(ast_node_t op_node);
void g_gt_op(ast_node_t op_node);
void g_lte_op(ast_node_t op_node);
void g_gte_op(ast_node_t op_node);
void g_str_iters(char* label_idx);

void g_bin_op_jump_ifsbn(char* op_idx);
void g_bin_op_jump_ifsb(char* op_idx);
void g_bin_op_jump_ifs(char* op_idx);
void g_bin_op_jump_if(char* op_idx);

void g_i2f_stack_top();
void g_i2f_stack_second_top();
void g_f2i_stack_top();

bool g_if_jumps(stack_unsigned_t *stack);
void g_if_then_end(stack_unsigned_t *stack);
void g_if_end(stack_unsigned_t *stack);

bool g_while_start(stack_unsigned_t *stack);
void g_while_check(stack_unsigned_t *stack);
void g_while_end(stack_unsigned_t *stack);

bool g_for_init(stack_unsigned_t *stack, ast_node_t for_node);
void g_for_start(stack_unsigned_t *stack, ast_node_t for_node);
void g_for_end(stack_unsigned_t *stack, ast_node_t for_node);

void g_break(stack_unsigned_t *stack);
void g_continue(stack_unsigned_t *stack);

bool g_fun_dec_start(ast_node_t fun_node, stack_unsigned_t *stack, ht_table_t *symtable);
bool g_getter_dec_start(ast_node_t getter_node, stack_unsigned_t *stack, ht_table_t *symtable);
bool g_setter_dec_start(ast_node_t setter_node, stack_unsigned_t *stack, ht_table_t *symtable);

void g_clear_stack_to_marker();
void g_return(ast_node_t return_node);
void g_force_return();
void g_call(ast_node_t call_node);

void g_def_global_vars(ht_table_t *symtable);
void g_def_local_vars(ht_table_t *symtable, char *prefix);

void g_generate_built_in_funs();
void g_ifj_write_def();
void g_ifj_read_str_def();
void g_ifj_read_num_def();
void g_ifj_floor_def();
void g_ifj_str_def();
void g_ifj_length_def();
void g_ifj_ord_def();
void g_ifj_chr_def();
void g_ifj_strcmp_def();
void g_ifj_substring_def();