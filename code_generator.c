/*
 * code_generator.c - Generace cílového kódu IFJcode25 pomocí průchodu AST
 * Autor: Ondřej Volek (xvoleko00)
 * IFJ 2025
 */

#include "code_generator.h"
#include "ast.h"
#include "stack.h"
#include "symtable.h"

stack_ast_node_t* node_stack;
stack_ast_node_t* breakpoint_node_stack;
stack_unsigned_t* label_stack;
stack_unsigned_t* breakpoint_stack;
stack_ast_node_t* operation_stack;
ast_node_t break_point;

/**
 * @brief Vygeeńeruje cílový kód ifj code 25 odpovídající ast
 * @param ast Abstraktní syntaktický strom
 * @param symtable Tabulka symbolů
 */
int generate_ifj_code(ast_node_t* ast, ht_table_t* symtable) {
    // Alokace a inicializace pomocných zásobníků
    node_stack = malloc(sizeof(stack_ast_node_t));
    if(node_stack == NULL) {
        return GENERATOR_FAIL;
    }

    breakpoint_node_stack = malloc(sizeof(stack_ast_node_t));
    if(breakpoint_node_stack == NULL) {
        free(node_stack);
        return GENERATOR_FAIL;
    }
    
    label_stack = malloc(sizeof(stack_unsigned_t));
    if(label_stack == NULL) {
        free(node_stack);
        free(breakpoint_node_stack);
        return GENERATOR_FAIL;
    }

    breakpoint_stack = malloc(sizeof(stack_unsigned_t));
    if(breakpoint_stack == NULL) {
        free(node_stack);
        free(breakpoint_node_stack);
        free(label_stack);
        return GENERATOR_FAIL;
    }

    operation_stack = malloc(sizeof(stack_ast_node_t));
    if(operation_stack == NULL) {
        free(node_stack);
        free(breakpoint_node_stack);
        free(label_stack);
        free(breakpoint_stack);
        return GENERATOR_FAIL;
    }

    // Inicializace a kontrola inicializace zásobníků
    if(!stack_ast_node_init(node_stack)) {
        free(node_stack);
        free(breakpoint_node_stack);
        free(label_stack);
        free(breakpoint_stack);
        free(operation_stack);
        return GENERATOR_FAIL;
    }
    if(!stack_ast_node_init(breakpoint_node_stack)) {
        stack_ast_node_dispose(node_stack);

        free(node_stack);
        free(breakpoint_node_stack);
        free(label_stack);
        free(breakpoint_stack);
        free(operation_stack);
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_init(label_stack)) {
        stack_ast_node_dispose(node_stack);
        stack_ast_node_dispose(breakpoint_node_stack);
        
        free(node_stack);
        free(breakpoint_node_stack);
        free(label_stack);
        free(breakpoint_stack);
        free(operation_stack);
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_init(breakpoint_stack)) {
        stack_ast_node_dispose(node_stack);
        stack_ast_node_dispose(breakpoint_node_stack);
        stack_unsigned_dispose(label_stack);
        
        free(node_stack);
        free(breakpoint_node_stack);
        free(label_stack);
        free(breakpoint_stack);
        free(operation_stack);
        return GENERATOR_FAIL; 
    }
    if(!stack_ast_node_init(operation_stack)) {
        stack_ast_node_dispose(node_stack);
        stack_ast_node_dispose(breakpoint_node_stack);
        stack_unsigned_dispose(label_stack);
        stack_unsigned_dispose(breakpoint_stack);

        free(node_stack);
        free(breakpoint_node_stack);
        free(label_stack);
        free(breakpoint_stack);
        free(operation_stack);
        return GENERATOR_FAIL;
    }

    // Pomocný uzel typu breakpoint
    break_point.type = AST_GENERATE_BREAKPOINT;

    int err_code = GENERATOR_GENERATING;


    // Vložení kořene ast do zásobníku zpracovávaných uzlů
    if(stack_ast_node_push(&node_stack, ast)) {
        // Generace cílového kódu
        while(err_code == GENERATOR_GENERATING) {
            err_code = generate_by_node_type(symtable);
        }
    }
    else {
        err_code = GENERATOR_FAIL;
    }


    // Úklid
    stack_ast_node_dispose(node_stack);
    stack_ast_node_dispose(breakpoint_node_stack);
    stack_ast_node_dispose(operation_stack);
    stack_unsigned_dispose(label_stack);
    stack_unsigned_dispose(breakpoint_stack);

    free(node_stack);
    free(breakpoint_node_stack);
    free(label_stack);
    free(breakpoint_stack);
    free(operation_stack);

    return err_code;
}

/**
 * @brief Vygeneruje cílový kód odpovídající jednomu uzlu ast
 * @param symtable Tabulka symbolů
 */
int generate_by_node_type(ht_table_t* symtable) {
    // Pokud je zásobník zpracovávaných uzlů prázdný, generace skončila
    ast_node_t* node;
    if(stack_ast_node_isempty(node_stack)) {
        return GENERATOR_SUCC;
    }
    // Jinak zpracujeme uzel z vrcholu zásobníku
    else{
        node = stack_ast_node_top(node_stack);
    }
    stack_ast_node_pop(node_stack);

    // Pokud se na zásobník dostane prázdný uzel, přeskočíme ho
    if(node == NULL) {
        return generate_by_node_type(symtable);
    }

    //fprintf(stderr, "generate type = %d\n", node->type);

    // Generace kódu podle typ uzlu
    switch(node->type) {
        case AST_PROGRAM:
            // Pokračujeme tělem programu
            g_begin(symtable);
            if(!stack_ast_node_push(&node_stack, node->program_body)) {
                return GENERATOR_FAIL;
            }
            break;
        case AST_CLASS_BODY:
            // Následně zpracujeme všechny funkce v těle programu
            dyn_ptr_arr_t* functions;
            functions = node->class_body_functions;
            for(int i = functions->idx - 1; i >= 0; i--) {
                if(!stack_ast_node_push(&node_stack, (ast_node_t* )(functions->data)[i])) {
                    return GENERATOR_FAIL;
                }
            }
            break;
        case AST_FUNC_DECL:
            return generate_func_dec(node, symtable);
        case AST_VAR_DECL:
            if(node->var_init_value != NULL) {
                // Pomocný uzel identifikátoru na levé straně přiřazení při inicializaci proměnné
                ast_node_t *var_decl_assign_id;
                var_decl_assign_id= malloc(sizeof(ast_node_t));
                if(var_decl_assign_id == NULL) {
                    return GENERATOR_FAIL;
                }

                var_decl_assign_id = malloc(sizeof(ast_node_t));
                var_decl_assign_id->type = AST_IDENTIFIER;
                var_decl_assign_id->identif_name = node->var_name;

                // Pomocný uzel pro inicializaci lokálních proměnných při deklaraci
                ast_node_t *var_decl_assign_value;
                var_decl_assign_value = malloc(sizeof(ast_node_t));
                if(var_decl_assign_value == NULL) {
                    free(var_decl_assign_id);
                    return GENERATOR_FAIL;
                }

                var_decl_assign_value->type = AST_BINARY_OP;
                var_decl_assign_value->bop_type = OP_ASSIGN;
                var_decl_assign_value->bop_left = var_decl_assign_id;
                var_decl_assign_value->bop_right = node->var_init_value;

                // Generace inicializace při deklaraci
                int ret_val = generate_operation_code(symtable, var_decl_assign_value);
                free(var_decl_assign_id);
                free(var_decl_assign_value);

                return ret_val;
            }
            break;
        case AST_GETTER_DECL:
            return generate_getter_dec(node, symtable);
        case AST_SETTER_DECL:
            return generate_setter_dec(node, symtable);
        case AST_BLOCK:
            // Zpracujeme všechny příkazy / výrazy v bloku
            dyn_ptr_arr_t* statements;
            statements = node->block_statements;
            for(int i = statements->idx - 1; i >= 0; i--) {
                if(!stack_ast_node_push(&node_stack, (ast_node_t* )(statements->data)[i])) {
                    return GENERATOR_FAIL;
                }
            }
            break;
        case AST_IF_STMT:
            return generate_if_stmt(node);
        case AST_WHILE_STMT:
            return generate_while_stmt(node);
        case AST_FOR_STMT:
            return generate_for_stmt(node, symtable);
        case AST_RETURN_STMT:
            return generate_return_stmt(node);
        case AST_BREAK_STMT:
            g_break(label_stack);
            break;
        case AST_CONTINUE_STMT:
            g_continue(label_stack);
            break;
        case AST_BINARY_OP:
        case AST_UNARY_OP:
            return generate_operation_code(symtable, node);
        case AST_CALL_EXPR:
            return generate_call_expr(node);
        case AST_TYPE_CHECK:
            return generate_type_check(node);
        case AST_LITERAL_INT:
        case AST_LITERAL_FLOAT:
        case AST_LITERAL_STRING:
        case AST_LITERAL_NULL:
        case AST_IDENTIFIER:
        case AST_GLOB_IDENTIFIER:
            // Proměnné a literály vkládáme na ifj code zásobník
            g_push(*node);
            break;
        case AST_GENERATE_BREAKPOINT:
            return generate_breakpoint();
        default:
            return GENERATOR_FAIL;
            break;

        break;
    }
    return GENERATOR_GENERATING;
}

/**
 * @brief Vygeneruje kód pro vyhodnocení aritmetických / relačních výrazů
 * @param symtable Tabulka symbolů
 * @param node Uzel ast ke zpracování
 */
int generate_operation_code(ht_table_t* symtable, ast_node_t* node) {
    int err_code = GENERATOR_GENERATING;
    //fprintf(stderr, "binop type %d\n", node->type);

    // Zpracuje uzel podle jeho typu
    switch(node->type) {
        case AST_BINARY_OP:
            // Binární operace zpracováváme průchodem postorder
            err_code = generate_operation_code(symtable, node->bop_left);
            if(err_code == GENERATOR_FAIL) {
                return err_code;
            }
            err_code = generate_operation_code(symtable, node->bop_right);
            if(err_code == GENERATOR_FAIL) {
                return err_code;
            }
            if(!g_binary_op(*node)) {
                return GENERATOR_FAIL;
            }
            break;
        case AST_UNARY_OP:
            // Jediný unární operátor je unární minus
            // Nejprve zpracujeme operand unárního minus
            err_code = generate_operation_code(symtable, node->uop_operand);
            if(err_code == GENERATOR_FAIL) {
                return err_code;
            }
            // Vytvoříme pomocné uzly
            // Provedeme binární operaci "0 - node->uop_operand"
            ast_node_t zero_node;
            zero_node.type = AST_LITERAL_INT;
            zero_node.int_value = 0;

            ast_node_t unary_minus_node;
            unary_minus_node.type = AST_BINARY_OP;
            unary_minus_node.bop_type = OP_SUB;
            unary_minus_node.bop_left = &zero_node;
            unary_minus_node.bop_right = node->uop_operand;

            if(!g_binary_op(unary_minus_node)) {
                return GENERATOR_FAIL;
            }
            break;
        case AST_CALL_EXPR:
            // Pokud je ve výrazu volání funkce, musíme tuto funkci nejprve vyhodnotit
            if(!stack_unsigned_push(&breakpoint_stack, BP_CALL_END)) {
                return GENERATOR_FAIL;
            }
            if(!stack_ast_node_push(&node_stack, &break_point)) {
                return GENERATOR_FAIL;
            }

            if(!stack_ast_node_push(&node_stack, node)) {
                return GENERATOR_FAIL;
            }
            while(err_code != GENERATOR_FAIL) {
                if(stack_ast_node_top(node_stack) == &break_point && stack_unsigned_top(breakpoint_stack) == BP_CALL_END) {
                    stack_ast_node_pop(node_stack);
                    stack_unsigned_pop(breakpoint_stack);
                    break;
                }
                err_code = generate_by_node_type(symtable);
            }

            if(err_code == GENERATOR_FAIL) {
                return err_code;
            }
            break;
        default:
            break;
    }
    return GENERATOR_GENERATING;
}

/**
 * @brief Vygeneruje kód pro speciální uzel breakpoint, který je součástí generace struktur, které mají více částí
 * @brief Např. u cyklů potřebujeme zvlášť vygenerovat začátek, podmínku, tělo a ukončení cyklu
 * @brief Název typu breakpoint odpovídá části konstrukce, kterou generuje
 */
int generate_breakpoint() {
    //fprintf(stderr, "breakpoint %d\n", stack_unsigned_top(breakpoint_stack));
    if(stack_unsigned_isempty(breakpoint_stack)) {
        return GENERATOR_FAIL;
    }

    // Zisk typu breakpoint uzlu z vrcholu zásobníku pro typy breakpoint
    unsigned bp_type = stack_unsigned_top(breakpoint_stack);
    stack_unsigned_pop(breakpoint_stack);
    switch(bp_type) {
        case BP_FORCE_RETURN:
            g_force_return();
            break;
        case BP_IF_JUMPS:
            if(!g_if_jumps(label_stack)) {
                return GENERATOR_FAIL;
            }
            break;
        case BP_IF_THEN_END:
            g_if_then_end(label_stack);
            break;
        case BP_IF_END:
            g_if_end(label_stack);
            break;
        case BP_WHILE_CHECK:
            g_while_check(label_stack);
            break;
        case BP_WHILE_END:
            g_while_end(label_stack);
            break;
        case BP_FOR_END:
            if(stack_ast_node_isempty(breakpoint_node_stack)) {
                return GENERATOR_FAIL;
            }
            ast_node_t for_node = *stack_ast_node_top(breakpoint_node_stack);
            stack_ast_node_pop(breakpoint_node_stack);
            g_for_end(label_stack, for_node);
            break;
        // Volání funkce / getteru / setteru
        case BP_CALL:
            if(stack_ast_node_isempty(breakpoint_node_stack)) {
                return GENERATOR_FAIL;
            }
            ast_node_t call_node = *stack_ast_node_top(breakpoint_node_stack);
            stack_ast_node_pop(breakpoint_node_stack);
            g_call(call_node);
            break;
        // Kontrola typu
        case BP_TYPE_CHECK:
            if(stack_unsigned_isempty(breakpoint_stack)) {
                return GENERATOR_FAIL;
            }
            unsigned check_type = stack_unsigned_top(breakpoint_stack);
            stack_unsigned_pop(breakpoint_stack);
            g_type_check(check_type);
            break;
        // Návrat z funkce / getteru / setteru
        case BP_RETURN:
            if(stack_ast_node_isempty(breakpoint_node_stack)) {
                return GENERATOR_FAIL;
            }
            ast_node_t return_node = *stack_ast_node_top(breakpoint_node_stack);
            stack_ast_node_pop(breakpoint_node_stack);
            g_return(return_node);
            break;
        default:
            return GENERATOR_FAIL;
    }
    return GENERATOR_GENERATING;
}

/**
 * @brief Generace deklarace funkce
 * @param node Uzel ast typu func dec
 * @param symtable Tabulka symbolů
 */
int generate_func_dec(ast_node_t* node, ht_table_t* symtable) {
    // Nejprve vygenerujeme začátek deklarace gunkce
    if(!g_fun_dec_start(*node, label_stack, symtable)) {
        return GENERATOR_FAIL;
    }

    // Potom tělo funkce a automatický return
    if(!stack_ast_node_push(&node_stack, &break_point)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, BP_FORCE_RETURN)) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, node->fun_body)) {
        return GENERATOR_FAIL;
    }

    return GENERATOR_GENERATING;
}

/**
 * @brief Generace deklarace getteru
 * @param node Uzel ast typu getter dec
 * @param symtable Tabulka symbolů
 */
int generate_getter_dec(ast_node_t* node, ht_table_t* symtable) {
    // Nejprve vygenerujeme začátek deklarace getteru
    if(!g_getter_dec_start(*node, label_stack, symtable)) {
        return GENERATOR_FAIL;
    }

    // Potom tělo getteru a automatický return
    if(!stack_ast_node_push(&node_stack, &break_point)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, BP_FORCE_RETURN)) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, node->getter_body)) {
        return GENERATOR_FAIL;
    }

    return GENERATOR_GENERATING;
}

/**
 * @brief Generace deklarace setteru
 * @param node Uzel ast typu setter dec
 * @param symtable Tabulka symbolů
 */
int generate_setter_dec(ast_node_t* node, ht_table_t* symtable) {
    // Nejprve vygenerujeme začátek deklarace setteru
    if(!g_setter_dec_start(*node, label_stack, symtable)) {
        return GENERATOR_FAIL;
    }

    // Potom tělo setteru a automatický return
    if(!stack_ast_node_push(&node_stack, &break_point)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, (unsigned)BP_FORCE_RETURN)) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, node->setter_body)) {
        return GENERATOR_FAIL;
    }

    return GENERATOR_GENERATING;
}

/**
 * @brief Generace if statementu
 * @param node Uzel ast typu if stmt
 */
int generate_if_stmt(ast_node_t* node) {
    // Zpracování podmínky, vyhodnocení podmínky, then větev, konc then větve, else větev, konec ifu
    if(!stack_ast_node_push(&node_stack, &break_point)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, BP_IF_END)) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, (node->if_else_branch))) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, &break_point)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, BP_IF_THEN_END)) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, (node->if_then_branch))) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, &break_point)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, BP_IF_JUMPS)) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, (node->if_condition))) {
        return GENERATOR_FAIL;
    }

    return GENERATOR_GENERATING;
}

/**
 * @brief Generace while statementu
 * @param node Uzel ast typu while stmt
 */
int generate_while_stmt(ast_node_t* node) {
    // Nejprve vygenerujeme začátek cyklu
    if(!g_while_start(label_stack)) {
        return GENERATOR_FAIL;
    }

    // Potom vygenerujeme zpracování podmínky cyklu, vyhodnocení podmínky, tělo cyklu a konec cyklu
    if(!stack_ast_node_push(&node_stack, &break_point)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, BP_WHILE_END)) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, node->while_body)) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, &break_point)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, BP_WHILE_CHECK)) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, node->while_condition)) {
        return GENERATOR_FAIL;
    }

    return GENERATOR_GENERATING;
}

/**
 * @brief Generace for statementu
 * @param node Uzel ast typu for stmt
 * @param symtable Tabulka symbolů
 */
int generate_for_stmt(ast_node_t* node, ht_table_t* symtable) {
    // Nejprve zpracujeme hranice range
    generate_operation_code(symtable, node->for_range_expr->bop_left);
    generate_operation_code(symtable, node->for_range_expr->bop_right);

    // Inicializace for cyklu a generace začátku cyklu
    if(!g_for_init(label_stack, *node)) {
        return GENERATOR_FAIL;
    }
    g_for_start(label_stack, *node);

    // Potom zpracujeme tělo cyklu a nakonec jeho ukončení
    if(!stack_ast_node_push(&breakpoint_node_stack, node)) {
        return GENERATOR_FAIL;
    }
    if(!stack_ast_node_push(&node_stack, &break_point)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, BP_FOR_END)) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, node->for_body)) {
        return GENERATOR_FAIL;
    }

    return GENERATOR_GENERATING;
}

/**
 * @brief Generace return statementu
 * @param node Uzel ast typu return stmt
 */
int generate_return_stmt(ast_node_t* node) {
    // Nejprve vyčistíme zásobník po funkci, potom zpracujem return výraz, nakonec samotné return
    g_clear_stack_to_marker();

    if(!stack_ast_node_push(&breakpoint_node_stack, node)) {
        return GENERATOR_FAIL;
    }
    if(!stack_ast_node_push(&node_stack, &break_point)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, BP_RETURN)) {
        return GENERATOR_FAIL;
    }

    if(node->return_expr != NULL) {
        if(!stack_ast_node_push(&node_stack, node->return_expr)){
            return GENERATOR_FAIL;
        }
    }

    return GENERATOR_GENERATING;
}

/**
 * @brief Generace volání funkce
 * @param node Uzel ast typu call expr
 */
int generate_call_expr(ast_node_t* node) {
    // Nejprve zpracujeme parametry, potom zavoláme funkce
    if(!stack_ast_node_push(&breakpoint_node_stack, node)) {
        return GENERATOR_FAIL;
    }
    if(!stack_ast_node_push(&node_stack, &break_point)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, BP_CALL)) {
        return GENERATOR_FAIL;
    }

    dyn_ptr_arr_t* arguments;
    arguments = node->funcall_args;
    for(size_t i = 0; i < arguments->idx; i++) {
        if(!stack_ast_node_push(&node_stack, (ast_node_t* )(arguments->data)[i])) {
            return GENERATOR_FAIL;
        }
    }

    return GENERATOR_GENERATING;
}

/**
 * @brief Generace kontroly typu
 * @param node Uzel ast typu type check
 */
int generate_type_check(ast_node_t* node) {
    // Nejprve vyhodnotíme kontrolovaný výraz, potom kontrolu typu
    if(!stack_ast_node_push(&node_stack, &break_point)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, node->type_test)) {
        return GENERATOR_FAIL;
    }
    if(!stack_unsigned_push(&breakpoint_stack, BP_TYPE_CHECK)) {
        return GENERATOR_FAIL;
    }

    if(!stack_ast_node_push(&node_stack, node->type_checked_expr)) {
        return GENERATOR_FAIL;
    }

    return GENERATOR_GENERATING;
}