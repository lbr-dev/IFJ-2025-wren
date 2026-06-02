/*
 * ast.c - Abstraktní syntaktický strom (AST)
 * Autor: Šimon Janata (xjanats00), Tadeáš Erban (xerbant00)
 * IFJ 2025
 */

#include <stdlib.h>
#include <stdio.h>

#include "scanner.h"
#include "ast.h"

/**
 * Funkce pro vytvoření nového uzlu AST stromu.
 * Wrapper kolem mallocu + přiřazení k rodiči.
 *
 * @param parent Ukazatel na rodičovský uzel (může být NULL).
 * @return Ukazatel na nově vytvořený uzel AST nebo NULL při chybě alokace.
 */
ast_node_t* ast_node_create(ast_node_t* parent) {
	ast_node_t* node = calloc(1, sizeof(ast_node_t));

	if (node == NULL) {
		return NULL;
	}

	node->parent = parent;
	node->type = AST_EMPTY;

	return node;
}

/**
 * Funkce pro uvolnění paměti AST uzlu.
 *
 * @param node Ukazatel na uzel AST stromu.
 */
void ast_node_dispose(ast_node_t* node) {
	if (node == NULL) {
		return;
	}

	switch (node->type) {
		case AST_LITERAL_STRING:
			free(node->string_value);
			break;

		case AST_GLOB_IDENTIFIER:
		case AST_IDENTIFIER:
			free(node->identif_name);
			free(node->identif_name_raw);
			break;

		case AST_FUNC_DECL:
			free(node->fun_name);

			if (node->fun_params != NULL) {
				dyn_ptr_arr_free(node->fun_params);
			}
			break;

		case AST_GETTER_DECL:
			free(node->getter_name);
			break;

		case AST_SETTER_DECL:
			free(node->setter_name);
			free(node->setter_param_name);
			break;

		case AST_VAR_DECL:
			free(node->var_name);
			break;

		case AST_CALL_EXPR:
			free(node->funcall_name);
			break;

		default:
			break;
	}

	free(node);
}

/**
 * Funkce pro uvolnění paměti AST stromu.
 * Rekurzivně uvolní všechny potomky a nakonec i daný uzel.
 *
 * @param node Ukazatel na kořenový uzel AST stromu.
 */
void ast_tree_dispose(ast_node_t* node) {
	if (node == NULL) {
		return;
	}

	switch (node->type) {
		case AST_PROGRAM:
			ast_tree_dispose(node->program_body);
			break;

		case AST_CLASS_BODY:
			if (node->class_body_functions != NULL) {
				for (size_t i = 0; i < node->class_body_functions->idx; i++) {
					ast_tree_dispose((ast_node_t*)node->class_body_functions->data[i]);
				}
				dyn_ptr_arr_free(node->class_body_functions);
			}
			break;

		case AST_LITERAL_STRING:
			free(node->string_value);
			break;

		case AST_GLOB_IDENTIFIER:
		case AST_IDENTIFIER:
			free(node->identif_name);
			free(node->identif_name_raw);
			break;

		case AST_BLOCK:
			if (node->block_statements != NULL) {
				for (size_t i = 0; i < node->block_statements->idx; i++) {
					ast_tree_dispose((ast_node_t*)node->block_statements->data[i]);
				}
				dyn_ptr_arr_free(node->block_statements);

				if (node->block_path != NULL)
					free(node->block_path);
			}
			break;

		case AST_FUNC_DECL:
			free(node->fun_name);

			if (node->fun_params != NULL) {
				for (size_t i = 0; i < node->fun_params->idx; i++) {
					ast_tree_dispose((ast_node_t*)node->fun_params->data[i]);
				}
				dyn_ptr_arr_free(node->fun_params);
			}
			ast_tree_dispose(node->fun_body);
			break;

		case AST_GETTER_DECL:
			free(node->getter_name);
			ast_tree_dispose(node->getter_body);
			break;

		case AST_SETTER_DECL:
			free(node->setter_name);
			free(node->setter_param_name);
			ast_tree_dispose(node->setter_body);
			break;

		case AST_VAR_DECL:
			free(node->var_name);
			ast_tree_dispose(node->var_init_value);
			break;

		case AST_IF_STMT:
			ast_tree_dispose(node->if_condition);
			ast_tree_dispose(node->if_then_branch);
			ast_tree_dispose(node->if_else_branch);
			break;

		case AST_WHILE_STMT:
			ast_tree_dispose(node->while_condition);
			ast_tree_dispose(node->while_body);
			break;

		case AST_FOR_STMT:
			ast_tree_dispose(node->for_range_expr);
			ast_tree_dispose(node->for_body);
			break;

		case AST_RETURN_STMT:
			ast_tree_dispose(node->return_expr);
			break;

		case AST_CONTINUE_STMT:
			ast_tree_dispose(node->continue_expr);
			break;

		case AST_BREAK_STMT:
			ast_tree_dispose(node->break_expr);
			break;

		case AST_BINARY_OP:
			ast_tree_dispose(node->bop_left);
			ast_tree_dispose(node->bop_right);
			break;

		case AST_UNARY_OP:
			ast_tree_dispose(node->uop_operand);
			break;

		case AST_CALL_EXPR:
			free(node->funcall_name);

			if (node->funcall_args != NULL) {
				for (size_t i = 0; i < node->funcall_args->idx; i++) {
					ast_tree_dispose((ast_node_t*)node->funcall_args->data[i]);
				}
				dyn_ptr_arr_free(node->funcall_args);
			}
			break;

		case AST_TYPE_CHECK:
			ast_tree_dispose(node->type_checked_expr);
			break;

		default:
			// AST_LITERAL_INT, AST_LITERAL_FLOAT, AST_LITERAL_NULL
			// Nemají dynamicky alokovaná data
			break;
	}

	free(node);
}

void ast_print(ast_node_t* node, int indent) {
	if (node == NULL) {
		return;
	}

	for (int i = 0; i < indent; i++) {
		printf(" ");
	}

	printf("COMMAND: %ld\n", node->command_number);

	for (int i = 0; i < indent; i++) {
		printf(" ");
	}

	indent += 4;

	switch (node->type) {
		case AST_PROGRAM:
			printf("AST_PROGRAM\n");
			ast_print(node->program_body, indent);
			break;

		case AST_CLASS_BODY:
			printf("AST_CLASS_BODY\n");
			if (node->class_body_functions != NULL) {
				for (size_t i = 0; i < node->class_body_functions->idx; i++) {
					ast_print((ast_node_t*)node->class_body_functions->data[i], indent);
				}
			}
			break;

		case AST_LITERAL_STRING:
			printf("AST_LITERAL_STRING: %s\n", node->string_value);
			break;

		case AST_GLOB_IDENTIFIER:
			printf("AST_GLOB_IDENTIFIER: %s\n", node->identif_name);
			break;

		case AST_IDENTIFIER:
			printf("AST_IDENTIFIER: %s\n", node->identif_name);
			break;

		case AST_BLOCK:
			printf("AST_BLOCK\n");
			if (node->block_statements != NULL) {
				for (size_t i = 0; i < node->block_statements->idx; i++) {
					ast_print((ast_node_t*)node->block_statements->data[i], indent);
				}
			}
			break;

		case AST_FUNC_DECL:
			printf("AST_FUNC_DECL: %s(", node->fun_name);

			if (node->fun_params != NULL) {
				for (size_t i = 0; i < node->fun_params->idx; i++) {
					printf("%s%s", node->fun_params->data[i], (i != node->fun_params->idx - 1)?", ":"");
				}
			}

			printf(")\n");
			ast_print(node->fun_body, indent);
			break;

		case AST_GETTER_DECL:
			printf("AST_GETTER_DECL: %s\n", node->getter_name);
			ast_print(node->getter_body, indent);
			break;

		case AST_SETTER_DECL:
			printf("AST_SETTER_DECL: %s(%s)\n", node->setter_name, node->setter_param_name);
			ast_print(node->setter_body, indent);
			break;

		case AST_VAR_DECL:
			printf("AST_VAR_DECL: %s%s\n", node->var_name, (node->var_init_value==NULL)?"":" =");
			ast_print(node->var_init_value, indent);
			break;

		case AST_IF_STMT:
			printf("AST_IF_STMT\n");
			ast_print(node->if_condition, indent);
			for (int i = 0; i < indent - 4; i++) {
				printf(" ");
			}
			printf("THEN\n");
			ast_print(node->if_then_branch, indent);
			if (node->if_else_branch != NULL) {
				for (int i = 0; i < indent - 4; i++) {
					printf(" ");
				}
				printf("ELSE\n");
				ast_print(node->if_else_branch, indent);
			}
			break;

		case AST_WHILE_STMT:
			printf("AST_WHILE_STMT\n");
			ast_print(node->while_condition, indent);
			for (int i = 0; i < indent - 4; i++) {
				printf(" ");
			}
			printf("DO\n");
			ast_print(node->while_body, indent);
			break;

		case AST_FOR_STMT:
			printf("AST_FOR_STMT\n");
			printf("IT_NAME: %s\n", node->for_iterator_name);

			//ast_print(node->for_iterator_name, indent);
			for (int i = 0; i < indent - 4; i++) {
				printf(" ");
			}
			printf("IN\n");
			ast_print(node->for_range_expr, indent);
			for (int i = 0; i < indent - 4; i++) {
				printf(" ");
			}
			printf("DO\n");
			ast_print(node->for_body, indent);
			break;

		case AST_RETURN_STMT:
			printf("AST_RETURN_STMT\n");
			ast_print(node->return_expr, indent);
			break;

		case AST_CONTINUE_STMT:
			printf("AST_CONTINUE_STMT\n");
			ast_print(node->continue_expr, indent);
			break;

		case AST_BREAK_STMT:
			printf("AST_BREAK_STMT\n");
			ast_print(node->break_expr, indent);
			break;

		case AST_BINARY_OP:
			printf("AST_BINARY_OP: ");
			switch (node->bop_type) {
				case OP_ADD:
					printf("+\n");
					break;
				case OP_SUB:
					printf("-\n");
					break;
				case OP_MUL:
					printf("*\n");
					break;
				case OP_DIV:
					printf("/\n");
					break;
				case OP_EQ:
					printf("==\n");
					break;
				case OP_NEQ:
					printf("!=\n");
					break;
				case OP_LT:
					printf("<\n");
					break;
				case OP_GT:
					printf(">\n");
					break;
				case OP_LTE:
					printf("<=\n");
					break;
				case OP_GTE:
					printf(">=\n");
					break;
				case OP_ASSIGN:
					printf("=\n");
					break;
				case OP_COMMA:
					printf(",\n");
					break;
				case OP_2DOT:
					printf("..\n");
					break;
				case OP_3DOT:
					printf("...\n");
					break;
			}
			ast_print(node->bop_left, indent);
			ast_print(node->bop_right, indent);
			break;

		case AST_UNARY_OP:
			printf("AST_UNARY_OP: ");
			switch (node->uop_type) {
				case UNARY_MINUS:
					printf("-\n");
					break;
				case UNARY_NOT:
					printf("!\n");
					break;
			}
			ast_print(node->uop_operand, indent);
			break;

		case AST_CALL_EXPR:
			printf("AST_CALL_EXPR: %s\n", node->funcall_name);

			if (node->funcall_args != NULL) {
				for (size_t i = 0; i < node->funcall_args->idx; i++) {
					ast_print((ast_node_t*)node->funcall_args->data[i], indent);
				}
			}
			break;

		case AST_TYPE_CHECK:
			printf("AST_TYPE_CHECK: ");
			switch (node->type_test) {
				case TYPE_NULL:
					printf("Null\n");
					break;
				case TYPE_STRING:
					printf("String\n");
					break;
				case TYPE_NUM:
					printf("Num\n");
					break;
			}
			ast_print(node->type_checked_expr, indent);
			break;

		case AST_LITERAL_FLOAT:
			printf("AST_LITERAL_FLOAT: %lf\n", node->float_value);
			break;

		case AST_LITERAL_INT:
			printf("AST_LITERAL_INT: %ld\n", node->int_value);
			break;

		case AST_LITERAL_NULL:
			printf("AST_LITERAL_NULL\n");
			break;

		default:
			printf("?\n");
			break;
	}
}
