/*
 * semantic.c - Sémantická analýza AST
 * Některé sémantické kontroly jsou implementované v syntax.c
 * Autor: Šimon Janata (xjanats00)
 * IFJ 2025
 */

#include <stddef.h>
#include <string.h>
#include <stdio.h>

#include "semantic.h"
#include "scanner.h"

// #define DEBUG_OUTPUT_ENABLED

// Deklarace interních funkcí
static result_t semantic_check_node(ast_node_t* node, semantic_context_t* ctx, size_t command_number);
static result_t visit_children(ast_node_t* node, semantic_context_t* ctx, size_t command_number);
static result_t validate_node(ast_node_t* node, semantic_context_t* ctx, size_t command_number);


/**
 * Hlavní funkce pro sémantickou analýzu AST.
 *
 * @param root Ukazatel na kořenový uzel AST stromu.
 * @return Výsledek sémantické analýzy (result_t).
 */
result_t semantic_analysis(ast_node_t* root, ht_table_t* symtable) {
    if (root == NULL) {
        return PARSE_SUCCESS;
    }

    // Přidání vestavěných funkcí Ifj do tabulka symbolů
    if (!symtable_insert(symtable, "Ifj?read_str*0", NULL, 0)) return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
    if (!symtable_insert(symtable, "Ifj?read_num*0", NULL, 0)) return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
    if (!symtable_insert(symtable, "Ifj?write*1", NULL, 0)) return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
    if (!symtable_insert(symtable, "Ifj?floor*1", NULL, 0)) return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
    if (!symtable_insert(symtable, "Ifj?str*1", NULL, 0)) return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
    if (!symtable_insert(symtable, "Ifj?length*1", NULL, 0)) return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
    if (!symtable_insert(symtable, "Ifj?substring*3", NULL, 0)) return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
    if (!symtable_insert(symtable, "Ifj?strcmp*2", NULL, 0)) return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
    if (!symtable_insert(symtable, "Ifj?ord*2", NULL, 0)) return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
    if (!symtable_insert(symtable, "Ifj?chr*1", NULL, 0)) return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

    // Kontrola, zda funkce main() existuje a má 0 parametrů
    if (!symtable_exists(symtable, "main*0")) {
        return PARSE_UNDEF_FN_ERROR;
    }

    semantic_context_t ctx = {
        .symtable = symtable,
        .in_function = false,
        .in_loop = false,
        .current_path = NULL
    };

    result_t res = semantic_check_node(root, &ctx, 0);
    if (res != PARSE_SUCCESS) {
        return res;
    }
    
    return PARSE_SUCCESS;
}


/**
 * Nastaví aktuální cestu v kontextu na jméno funkce.
 *
 * @param ctx Ukazatel na sémantický kontext.
 * @param fun_name Jméno funkce ve formátu nazev_funkce*pocet_parametru.
 */
static void enter_function_scope(semantic_context_t* ctx, char* fun_name) {
    if (ctx->current_path != NULL) {
        free(ctx->current_path);
    }
    ctx->current_path = strdup(fun_name);
}


/**
 * Přidá číslo bloku do aktuální cesty v kontextu.
 *
 * @param ctx Ukazatel na sémantický kontext.
 * @param block_num Číslo bloku k přidání.
 * @return true, pokud bylo přidání úspěšné, jinak false.
 */
static bool append_block_to_path(semantic_context_t* ctx, size_t block_num) {
    if (ctx->current_path == NULL) {
        return false;
    }

    size_t needed = snprintf(NULL, 0, "%s$%zu", ctx->current_path, block_num) + 1;
    char* new_path = malloc(needed);
    if (!new_path) {
        return false;
    }

    sprintf(new_path, "%s$%zu", ctx->current_path, block_num);
    free(ctx->current_path);
    ctx->current_path = new_path;
    return true;
}


/**
 * Odebere poslední blok z aktuální cesty v kontextu.
 *
 * @param ctx Ukazatel na sémantický kontext.
 */
static void remove_last_block_from_path(semantic_context_t* ctx) {
    if (ctx->current_path == NULL) {
        return;
    }

    char* last_dollar = strrchr(ctx->current_path, '$');
    if (last_dollar) {
        *last_dollar = '\0';
    }
}


/**
 * Extrahuje počet parametrů z klíče funkce ve formátu "nazev_funkce*pocet_parametru".
 *
 * @param funcall_name Klíč funkce ve formátu "nazev_funkce*pocet_parametru".
 * @return Počet parametrů funkce.
 */
static size_t get_param_count(char* funcall_name) {
    char* asterisk_pos = strrchr(funcall_name, '*');
    if (asterisk_pos == NULL) {
        return 0;
    }
    return (size_t)atoi(asterisk_pos + 1);
}


/**
 * Funkce pro kontrolu existence deklarované lokální proměnné v rámci aktuálního bloku a jeho nadřazených bloků.
 *
 * @param symtable Ukazatel na tabulku symbolů.
 * @param var_path Úplná cesta k proměnné
 * @return true, pokud proměnná existuje, jinak false.
 */
bool is_local_var_defined(ht_table_t* symtable, const char* var_path, size_t var_command_number) {
    // Vypreparování názvu proměnné
    char* last_dollar = strrchr(var_path, '$');
    if (!last_dollar) {
        return false;
    }
    
    char* var_name = last_dollar + 1;

    #ifdef DEBUG_OUTPUT_ENABLED
    printf("var_path: '%s'\n", var_path);
    #endif

    // Získání cesty bez názvu proměnné (jen funkce a bloky)
    size_t scope_len = last_dollar - var_path;
    char* scope_path = malloc(scope_len + 1);
    if (!scope_path) {
        return false;
    }
    strncpy(scope_path, var_path, scope_len);
    scope_path[scope_len] = '\0';

    // Buffer pro sestavení plné cesty pro hledání
    size_t needed = strlen(var_path) + 1;
    char* test_path = malloc(needed);
    if (!test_path) {
        free(scope_path);
        return false;
    }

    while (true) {
        sprintf(test_path, "%s$%s", scope_path, var_name);

        if (symtable_exists(symtable, test_path) && (symtable_get_insert_order(symtable, test_path) < var_command_number)) {
            free(scope_path);
            free(test_path);
            return true;
        }

        char* scope_dollar = strrchr(scope_path, '$');
        if (!scope_dollar) {
            break;
        }
        *scope_dollar = '\0';
    }

    free(scope_path);
    free(test_path);
    return false;
}


/**
 * Funkce pro kontrolu existence deklarovaného getteru v tabulce symbolů.
 *
 * @param symtable Ukazatel na tabulku symbolů.
 * @param getter_name Název getteru.
 * @return true, pokud getter existuje, jinak false.
 */
bool is_getter_defined(ht_table_t* symtable, char* getter_name) {
    return symtable_exists(symtable, getter_name);
}


/**
 * Funkce pro kontrolu existence deklarovaného setteru v tabulce symbolů.
 *
 * @param symtable Ukazatel na tabulku symbolů.
 * @param setter_name Název setteru.
 * @return true, pokud setter existuje, jinak false.
 */
bool is_setter_defined(ht_table_t* symtable, char* setter_name) {
    size_t needed = snprintf(NULL, 0, "%s!", setter_name) + 1;
    char* full_setter_name = malloc(needed);
    if (!full_setter_name) {
        return false;
    }

    sprintf(full_setter_name, "%s!", setter_name);

    if (!symtable_exists(symtable, full_setter_name)) {
        free(full_setter_name);
        return false;
    }
    
    free(full_setter_name);
    return true;
}


/**
 * Rekurzivní funkce pro sémantickou kontrolu jednotlivých uzlů AST.
 *
 * @param node Ukazatel na aktuální uzel AST.
 * @param ctx Ukazatel na sémantický kontext.
 * @return Výsledek sémantické kontroly (result_t).
 */
static result_t semantic_check_node(ast_node_t* node, semantic_context_t* ctx, size_t command_number) {
    if (node == NULL) {
        return PARSE_SUCCESS;
    }

    bool old_in_function = ctx->in_function;
    bool old_in_loop = ctx->in_loop;

    if (node->type == AST_FUNC_DECL || node->type == AST_GETTER_DECL || node->type == AST_SETTER_DECL) {
        ctx->in_function = true;
    }
    else if (node->type == AST_WHILE_STMT || node->type == AST_FOR_STMT) {
        ctx->in_loop = true;
    }

    result_t res = visit_children(node, ctx, command_number);
    if (res != PARSE_SUCCESS) {
        return res;
    }

    res = validate_node(node, ctx, command_number);
    if (res != PARSE_SUCCESS) {
        return res;
    }

    ctx->in_function = old_in_function;
    ctx->in_loop = old_in_loop;

    return PARSE_SUCCESS;
}


/**
 * Projde všechny potomky uzlu AST a provede na nich sémantickou kontrolu.
 *
 * @param node Ukazatel na aktuální uzel AST.
 * @param ctx Ukazatel na sémantický kontext.
 * @return Výsledek sémantické kontroly (result_t).
 */
static result_t visit_children(ast_node_t* node, semantic_context_t* ctx, size_t command_number) {
    result_t res;

    switch (node->type) {
        case AST_PROGRAM:
            return semantic_check_node(node->program_body, ctx, 0);

        case AST_CLASS_BODY:
            if (node->class_body_functions != NULL) {
                for (size_t i = 0; i < node->class_body_functions->idx; i++) {
                    res = semantic_check_node((ast_node_t*)node->class_body_functions->data[i], ctx, 0);
                    if (res != PARSE_SUCCESS) {
                        return res;
                    }
                }
            }
            return PARSE_SUCCESS;

        case AST_FUNC_DECL:
            enter_function_scope(ctx, node->fun_name);
            res = semantic_check_node(node->fun_body, ctx, 0);
            free(ctx->current_path);
            ctx->current_path = NULL;
            return res;

        case AST_GETTER_DECL:
            enter_function_scope(ctx, node->getter_name);
            res = semantic_check_node(node->getter_body, ctx, 0);
            free(ctx->current_path);
            ctx->current_path = NULL;
            return res;

        case AST_SETTER_DECL:
            enter_function_scope(ctx, node->setter_name);
            res = semantic_check_node(node->setter_body, ctx, 0);
            free(ctx->current_path);
            ctx->current_path = NULL;
            return res;

        case AST_VAR_DECL:
            return semantic_check_node(node->var_init_value, ctx, node->command_number);

        case AST_BLOCK:
            size_t block_counter = 0;

            if (node->block_statements != NULL) {
                for (size_t i = 0; i < node->block_statements->idx; i++) {
                    ast_node_t* stmt = (ast_node_t*)node->block_statements->data[i];

                    // Vnořený samostatný blok
                    if (stmt->type == AST_BLOCK) {
                        if (!append_block_to_path(ctx, block_counter++)) {
                            return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                        }
                        res = semantic_check_node(stmt, ctx, 0);
                        remove_last_block_from_path(ctx);
                        if (res != PARSE_SUCCESS) {
                            return res;
                        }
                    }
                    // IF vytváří 2 bloky (then=0, else=1)
                    else if (stmt->type == AST_IF_STMT) {
                        if (!append_block_to_path(ctx, block_counter++)) {
                            return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                        }

                        if (stmt->if_condition->type == AST_BINARY_OP) {
                            if ((stmt->if_condition->bop_type == OP_ADD || stmt->if_condition->bop_type == OP_SUB || stmt->if_condition->bop_type == OP_MUL || stmt->if_condition->bop_type == OP_DIV)) {
                                remove_last_block_from_path(ctx);
                                return PARSE_OTHER_SEM_ERROR;
                            }
                        } else if (stmt->if_condition->type != AST_TYPE_CHECK) {
                            remove_last_block_from_path(ctx);
                            return PARSE_OTHER_SEM_ERROR;
                        }

                        res = semantic_check_node(stmt->if_condition, ctx, stmt->command_number);
                        if (res != PARSE_SUCCESS) {
                            remove_last_block_from_path(ctx);
                            return res;
                        }

                        res = semantic_check_node(stmt->if_then_branch, ctx, 0);
                        remove_last_block_from_path(ctx);
                        if (res != PARSE_SUCCESS) {
                            return res;
                        }

                        // Else větev - blok block_counter
                        if (stmt->if_else_branch != NULL) {
                            if (!append_block_to_path(ctx, block_counter++)) {
                                return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                            }
                            res = semantic_check_node(stmt->if_else_branch, ctx, 0);
                            remove_last_block_from_path(ctx);
                            if (res != PARSE_SUCCESS) {
                                return res;
                            }
                        }
                    }
                    // WHILE/FOR vytváří 1 blok
                    else if (stmt->type == AST_WHILE_STMT || stmt->type == AST_FOR_STMT) {
                        if (!append_block_to_path(ctx, block_counter++)) {
                            return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                        }
                        res = semantic_check_node(stmt, ctx, stmt->command_number);
                        remove_last_block_from_path(ctx);
                        if (res != PARSE_SUCCESS) {
                            return res;
                        }
                    }
                    // Ostatní příkazy
                    else {
                        res = semantic_check_node(stmt, ctx, stmt->command_number);
                        if (res != PARSE_SUCCESS) {
                            return res;
                        }
                    }
                }
            }
            return PARSE_SUCCESS;

        case AST_IF_STMT:
            // Kontrola je provedena v rámci bloku
            return PARSE_SUCCESS;

        case AST_WHILE_STMT:
            if (node->while_condition->type == AST_BINARY_OP) {
                if ((node->while_condition->bop_type == OP_ADD || node->while_condition->bop_type == OP_SUB || node->while_condition->bop_type == OP_MUL || node->while_condition->bop_type == OP_DIV)) {
                    return PARSE_OTHER_SEM_ERROR;
                }
            } else if (node->while_condition->type != AST_TYPE_CHECK) {
                return PARSE_OTHER_SEM_ERROR;
            }

            res = semantic_check_node(node->while_condition, ctx, node->command_number);
            if (res != PARSE_SUCCESS) {
                return res;
            }
            return semantic_check_node(node->while_body, ctx, 0);

        case AST_FOR_STMT:
            if (node->for_iterator_name == NULL) {
                return PARSE_SYNTAX_ERROR;
            }
            res = semantic_check_node(node->for_range_expr, ctx, node->command_number);
            if (res != PARSE_SUCCESS) {
                return res;
            }
            return semantic_check_node(node->for_body, ctx, 0);

        case AST_RETURN_STMT:
            return semantic_check_node(node->return_expr, ctx, node->command_number);

        case AST_BREAK_STMT:
            return semantic_check_node(node->break_expr, ctx, 0);

        case AST_CONTINUE_STMT:
            return semantic_check_node(node->continue_expr, ctx, 0);

        case AST_BINARY_OP:
            if (node->bop_type == OP_COMMA) {
                return PARSE_SYNTAX_ERROR;
            }
            if (node->bop_type == OP_ASSIGN) {
                if (node->bop_left->type == AST_IDENTIFIER) {
                    // Může být lokální proměnná
                    size_t needed = snprintf(NULL, 0, "%s$%s", ctx->current_path, node->bop_left->identif_name_raw) + 1;
                    char* var_path = malloc(needed);
                    if (!var_path) {
                        return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                    }
                    sprintf(var_path, "%s$%s", ctx->current_path, node->bop_left->identif_name_raw);
                    bool is_variable = is_local_var_defined(ctx->symtable, var_path, command_number);
                    free(var_path);

                    // Může být setter
                    bool is_setter = is_setter_defined(ctx->symtable, node->bop_left->identif_name_raw);

                    if (!is_variable && !is_setter) {
                        return PARSE_UNDEF_FN_ERROR;
                    }
                } else if (node->bop_left->type == AST_GLOB_IDENTIFIER) {
                    if (!symtable_exists(ctx->symtable, node->bop_left->identif_name)) {
                        if (!symtable_insert(ctx->symtable, node->bop_left->identif_name, NULL, 0)) {
                            return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                        }
                    }
                } else {
                    return PARSE_SYNTAX_ERROR;
                }
                res = PARSE_SUCCESS;
            } else {
                res = semantic_check_node(node->bop_left, ctx, command_number == 0 ? node->command_number : command_number);
            }
            if (res != PARSE_SUCCESS) {
                return res;
            }
            return semantic_check_node(node->bop_right, ctx, command_number == 0 ? node->command_number : command_number);

        case AST_UNARY_OP:
            return semantic_check_node(node->uop_operand, ctx, command_number == 0 ? node->command_number : command_number);

        case AST_CALL_EXPR:
            if (node->funcall_args != NULL) {
                for (size_t i = 0; i < node->funcall_args->idx; i++) {
                    res = semantic_check_node((ast_node_t*)node->funcall_args->data[i], ctx, command_number == 0 ? node->command_number : command_number);
                    if (res != PARSE_SUCCESS) {
                        return res;
                    }
                }
            }
            return PARSE_SUCCESS;

        case AST_TYPE_CHECK:
            return semantic_check_node(node->type_checked_expr, ctx, command_number == 0 ? node->command_number : command_number);

        default:
            return PARSE_SUCCESS; // Literály nemají potomky
    }
}


/**
 * Provede sémantickou validaci konkrétního uzlu AST.
 *
 * @param node Ukazatel na aktuální uzel AST.
 * @param ctx Ukazatel na sémantický kontext.
 * @return Výsledek sémantické kontroly (result_t).
 */
static result_t validate_node(ast_node_t* node, semantic_context_t* ctx, size_t command_number) {
    size_t needed = 0;

    switch (node->type) {
        case AST_RETURN_STMT:
            if (!ctx->in_function) {
                return PARSE_OTHER_SEM_ERROR;
            }
            break;

        case AST_BREAK_STMT:
            if (!ctx->in_loop) {
                return PARSE_OTHER_SEM_ERROR;
            }
            break;

        case AST_CONTINUE_STMT:
            if (!ctx->in_loop) {
                return PARSE_OTHER_SEM_ERROR;
            }
            break;

        case AST_CALL_EXPR:
            needed = strlen(node->funcall_name) - 1;
            char* func_prefix = malloc(needed);
            if (!func_prefix) {
                return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
            }

            strncpy(func_prefix, node->funcall_name, needed);
            func_prefix[needed] = '\0';

            // Kontrola, zda funkce existuje. Hledá se name* (bez počtu parametrů)
            if (!symtable_function_exists(ctx->symtable, func_prefix)) {
                free(func_prefix);
                return PARSE_UNDEF_FN_ERROR;
            }
            free(func_prefix);

            // Kontrola počtu parametrů
            if (!symtable_exists(ctx->symtable, node->funcall_name)) {
                return PARSE_FN_PARAM_ERROR;
            }

            // Kontrola typu parametrů vestavěných funkcí Ifj (kontroluje jen literály)
            if (strncmp(node->funcall_name, "Ifj?", 4) != 0 || get_param_count(node->funcall_name) == 0) {
                // Není vestavěná funkce Ifj, nebo nemá parametry
                break;
            }

            dyn_ptr_arr_t* args = node->funcall_args;
            ast_node_t* arg0 = (ast_node_t*)args->data[0];

            if (strcmp(node->funcall_name, "Ifj?floor*1") == 0) {
                // Ifj.floor očekává Num (int nebo float)
                if (arg0->type == AST_LITERAL_STRING || arg0->type == AST_LITERAL_NULL) {
                    return PARSE_FN_PARAM_ERROR;
                }
            } else if (strcmp(node->funcall_name, "Ifj?length*1") == 0) {
                // Ifj.length očekává String
                if (arg0->type == AST_LITERAL_INT || arg0->type == AST_LITERAL_FLOAT || arg0->type == AST_LITERAL_NULL) {
                    return PARSE_FN_PARAM_ERROR;
                }
            } else if (strcmp(node->funcall_name, "Ifj?substring*3") == 0) {
                // Ifj.substring očekává (String, Int, Int)
                ast_node_t* arg1 = (ast_node_t*)args->data[1];
                ast_node_t* arg2 = (ast_node_t*)args->data[2];
                
                if (arg0->type == AST_LITERAL_INT || arg0->type == AST_LITERAL_FLOAT || arg0->type == AST_LITERAL_NULL) {
                    return PARSE_FN_PARAM_ERROR;
                }
                if (arg1->type == AST_LITERAL_STRING || arg1->type == AST_LITERAL_NULL) {
                    return PARSE_FN_PARAM_ERROR;
                } else if (arg1->type == AST_LITERAL_FLOAT) {
                    return PARSE_TYPE_ERROR;
                }
                if (arg2->type == AST_LITERAL_STRING || arg2->type == AST_LITERAL_NULL) {
                    return PARSE_FN_PARAM_ERROR;
                } else if (arg2->type == AST_LITERAL_FLOAT) {
                    return PARSE_TYPE_ERROR;
                }
            } else if (strcmp(node->funcall_name, "Ifj?strcmp*2") == 0) {
                // Ifj.strcmp očekává (String, String)
                ast_node_t* arg1 = (ast_node_t*)args->data[1];
                
                if (arg0->type == AST_LITERAL_INT || arg0->type == AST_LITERAL_FLOAT || arg0->type == AST_LITERAL_NULL) {
                    return PARSE_FN_PARAM_ERROR;
                }
                if (arg1->type == AST_LITERAL_INT || arg1->type == AST_LITERAL_FLOAT || arg1->type == AST_LITERAL_NULL) {
                    return PARSE_FN_PARAM_ERROR;
                }
            } else if (strcmp(node->funcall_name, "Ifj?ord*2") == 0) {
                // Ifj.ord očekává (String, Int)
                ast_node_t* arg1 = (ast_node_t*)args->data[1];
                
                if (arg0->type == AST_LITERAL_INT || arg0->type == AST_LITERAL_FLOAT || arg0->type == AST_LITERAL_NULL) {
                    return PARSE_FN_PARAM_ERROR;
                }
                if (arg1->type == AST_LITERAL_STRING || arg1->type == AST_LITERAL_NULL) {
                    return PARSE_FN_PARAM_ERROR;
                } else if (arg1->type == AST_LITERAL_FLOAT) {
                    return PARSE_TYPE_ERROR;
                }
            } else if (strcmp(node->funcall_name, "Ifj?chr*1") == 0) {
                // Ifj.chr očekává Int
                if (arg0->type == AST_LITERAL_STRING || arg0->type == AST_LITERAL_NULL) {
                    return PARSE_FN_PARAM_ERROR;
                } else if (arg0->type == AST_LITERAL_FLOAT) {
                    return PARSE_TYPE_ERROR;
                }
            }
            break;

        case AST_IDENTIFIER:;
            needed = snprintf(NULL, 0, "%s$%s", ctx->current_path, node->identif_name_raw) + 1;
            char* var_path = malloc(needed);
            if (!var_path) {
                return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
            }

            sprintf(var_path, "%s$%s", ctx->current_path, node->identif_name_raw);

            bool is_variable = is_local_var_defined(ctx->symtable, var_path, command_number);
            free(var_path);

            bool is_getter = is_getter_defined(ctx->symtable, node->identif_name_raw);

            if (!is_variable && !is_getter) {
                return PARSE_UNDEF_FN_ERROR;
            }
            break;

        case AST_GLOB_IDENTIFIER:
            #ifdef DEBUG_OUTPUT_ENABLED
            printf("glob_var_name: %s\n", node->identif_name);
            #endif

            if (!symtable_exists(ctx->symtable, node->identif_name)) {
                if (!symtable_insert(ctx->symtable, node->identif_name, NULL, 0)) {
                    return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                }
            }
            break;
            
        default:
            break;
    }

    return PARSE_SUCCESS;
}
