#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "scanner.h"
#include "syntax.h"
#include "syntax_expr.h"

//#define DEBUG_OUTPUT_ENABLED

char prec_table[] = {'<', '<', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '<', '<', '<', '<', '<', '>', '<', ' ', '>', '<', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '<', '<', '<', '<', '<', '>', '<', '>', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '<', '<', '<', '<', '<', '>', '<', '>', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '<', '<', '<', '<', '<', '>', '<', '>', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '=', '>', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '<', '<', '<', '<', '<', '>', '<', '>', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '<', '<', '<', '<', '<', '>', '<', '>', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '<', '<', '<', '<', '<', '>', '<', '>', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '<', '<', '<', '<', '<', '>', '<', '>', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '<', '<', '<', '<', '<', '>', '<', '>', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '<', '<', '<', '<', '<', '>', '<', '>', '>', ' ', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '<', '<', '<', '>', '<', '>', '>', ' ', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '<', '<', '<', '>', '<', '>', '>', ' ', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>', '>', ' ', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '=', '<', ' ', '>', ' ', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', ' ', '>', ' ', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '=', '>', ' ', '>', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', ' ', '<', ' '};

// Funkce na získání pozice daného typu tokenu v precedenční tabulce
int get_index(token_type_t token_type) {
    switch (token_type) {
        case TOK_COMMA:         return 0;
        case TOK_ASSIGN:        return 1;
        case TOK_EQ:            return 2;
        case TOK_NEQ:           return 3;
        case TOK_IS:            return 4;
        case TOK_SMALLER:       return 5;
        case TOK_SMALLER_EQ:    return 6;
        case TOK_GREATER:       return 7;
        case TOK_GREATER_EQ:    return 8;
        case TOK_2DOT:          return 9;
        case TOK_3DOT:          return 10;
        case TOK_PLUS:          return 11;
        case TOK_MINUS:         return 12;
        case TOK_MUL:           return 13;
        case TOK_DIV:           return 14;
        case TOK_LPAREN:        return 15;
        case TOK_RPAREN:        return 16;
        case TOK_NULL_C:
        case TOK_STRING_C:
        case TOK_NUM_C:
        case TOK_NULL:
        case TOK_NUM_INT:
        case TOK_NUM_FLOAT:
        case TOK_STRING:
        case TOK_GLOB_VAR:
        case TOK_IDENTIF:       return 17;
        case TOK_EOL:           return 18;

        default:                return -1;
    }
}

char get_prec_table_value(token_type_t input, token_type_t stack_top) {
    int x = get_index(input);
    int y = get_index(stack_top);

    if (x < 0 || y < 0 || x >= 19 || y >= 19)
        return 'e';

    return prec_table[x + y * 19];
}

void print_stack(dyn_ptr_arr_t* stack) {
    for (size_t i = 0; i < stack->idx; i++) {
        token_t* token = ((token_t*)stack->data[i]);
        switch (token->type) {
            case TOK_COMMA:         printf(","); break;
            case TOK_ASSIGN:        printf("="); break;
            case TOK_EQ:            printf("=="); break;
            case TOK_NEQ:           printf("!="); break;
            case TOK_IS:            printf("is"); break;
            case TOK_SMALLER:       printf("<"); break;
            case TOK_SMALLER_EQ:    printf("<="); break;
            case TOK_GREATER:       printf(">"); break;
            case TOK_GREATER_EQ:    printf(">="); break;
            case TOK_2DOT:          printf(".."); break;
            case TOK_3DOT:          printf("..."); break;
            case TOK_PLUS:          printf("+"); break;
            case TOK_MINUS:         printf("-"); break;
            case TOK_MUL:           printf("*"); break;
            case TOK_DIV:           printf("/"); break;
            case TOK_LPAREN:        printf("("); break;
            case TOK_RPAREN:        printf(")"); break;
            case TOK_NULL:          printf("[NULL]"); break;
            case TOK_STRING:        printf("[%s]", token->data.string); break;
            case TOK_NUM_INT:       printf("[%ld]", token->data.num_int); break;
            case TOK_NUM_FLOAT:     printf("[%lf]", token->data.num_float); break;
            case TOK_NULL_C:        printf("Null"); break;
            case TOK_STRING_C:      printf("String"); break;
            case TOK_NUM_C:         printf("Num"); break;
            case TOK_GLOB_VAR:
            case TOK_IDENTIF:       printf("[%s]", token->data.string); break;
            case TOK_EOL:           printf("$"); break;

            case TOK_NTERM_EXPR:    printf("E"); break;
            case TOK_EXPR_OPEN:     printf("<"); break;

            default:                printf("[?]"); break;
        }
    }

    printf("\n");
}

// Najde pozici hned za posledním terminálem
int find_after_last_term(dyn_ptr_arr_t* stack) {
    for (int i = stack->idx - 1; i >= 0; i--) {
        token_type_t type = ((token_t*)stack->data[i])->type;
        if (type != TOK_EXPR_OPEN && type != TOK_NTERM_EXPR)
            return i + 1;
    }

    return 0;
}

// Najde pozici hned za posledním <
int find_after_last_expr_open(dyn_ptr_arr_t* stack) {
    for (int i = stack->idx - 1; i >= 0; i--) {
        token_type_t type = ((token_t*)stack->data[i])->type;
        if (type == TOK_EXPR_OPEN)
            return i + 1;
    }

    return 0;
}

// Odstraní posledních n znaků
bool remove_n_chars(dyn_ptr_arr_t* stack, size_t n) {
    if (n > stack->idx)
        return false;

    for (size_t i = stack->idx - n; i < stack->idx - n; i++) {
        free_token((token_t*)stack->data[i]);
    }

    stack->idx -= n;

    return true;
}

// Najít poslední terminál
token_t* get_last_term(dyn_ptr_arr_t* stack) {
    for (int i = stack->idx - 1; i >= 0; i--) {
        token_t* token = (token_t*)stack->data[i];
        token_type_t type = token->type;
        if (type != TOK_EXPR_OPEN && type != TOK_NTERM_EXPR)
            return token;
    }

    return NULL;
}

// Porovná stack od indexu s referencí
// Vrací true pokud jsou identické, false pokud ne
bool tokcmp(dyn_ptr_arr_t* stack, int index, token_type_t ref[], int ref_length) {
    // Kontrola stejné délky
    if (stack->idx - index != ref_length)
        return false;

    for (size_t i = index; i < stack->idx; i++) {
        token_t* token = (token_t*)stack->data[i];
        token_type_t token_type = token->type;

        // Sloučit všechny literály a proměnné do identify
        if (token_type == TOK_GLOB_VAR ||
            token_type == TOK_STRING ||
            token_type == TOK_NUM_INT ||
            token_type == TOK_NUM_FLOAT ||
            token_type == TOK_NULL ||
            token_type == TOK_NULL_C ||
            token_type == TOK_NUM_C ||
            token_type == TOK_STRING_C)
            token_type = TOK_IDENTIF;

        if (token_type != ref[i - index])
            return false;
    }

    return true;
}

#define free_stack()\
for (size_t i = 0; i < stack->idx; i++) {\
    free_token((token_t*)stack->data[i]);\
}\
dyn_ptr_arr_free(stack);

#define replace_n_toks_with(n, type)\
if (!remove_n_chars(stack, n))\
    return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;\
token_t* nterm;\
\
if ((nterm = allocate_token(TOK_NTERM_EXPR)) == NULL ||\
    !dyn_ptr_arr_add((char*)nterm, stack)) {\
    free_token(nterm);\
    free_stack();\
    return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;\
}

#define create_node(node)\
ast_node_t* node = ast_node_create(NULL);\
if (node == NULL) {\
    free_stack();\
    return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;\
}

#define def_check(fn)\
{\
    result_t result = fn;\
    if (result != PARSE_SUCCESS && result != PARSE_BREAK)\
        return result;\
    if (result == PARSE_BREAK)\
        break;\
}

// Definice binární operace
result_t def_bop(token_type_t input_type, ast_binary_op_t output_type, dyn_ptr_arr_t* stack, int subexpr_start) {
    token_type_t input[] = { TOK_NTERM_EXPR, input_type, TOK_NTERM_EXPR };
    token_type_t replacement_token = TOK_NTERM_EXPR;

    if (tokcmp(stack, subexpr_start, input, sizeof(input)/sizeof(input[0]))) {
        // Vytvořit uzel AST
        create_node(node);
        token_t* param_a = ((token_t*)stack->data[stack->idx - 3]);
        token_t* param_b = ((token_t*)stack->data[stack->idx - 1]);
        node->type = AST_BINARY_OP;
        node->bop_type = output_type;
        node->bop_left = param_a->data.ast_node;
        node->bop_right = param_b->data.ast_node;
        // node->bop_left_allowed_types = 0;
        // node->bop_right_allowed_types = 0;

        // Přiřadit starým uzlům rodiče
        param_a->data.ast_node->parent = node;
        param_b->data.ast_node->parent = node;

        replace_n_toks_with(sizeof(input)/sizeof(token_type_t)+1, replacement_token);

        // Přidat uzel AST do stacku
        token_t* last_token = ((token_t*)stack->data[stack->idx - 1]);
        last_token->data.ast_node = node;
        return PARSE_BREAK;
    }

    return PARSE_SUCCESS;
}

// Definice unární
result_t def_uop(token_type_t input_type, ast_unary_op_t output_type, dyn_ptr_arr_t* stack, int subexpr_start) {
    token_type_t input[] = { input_type, TOK_NTERM_EXPR };
    token_type_t replacement_token = TOK_NTERM_EXPR;

    if (tokcmp(stack, subexpr_start, input, sizeof(input)/sizeof(input[0]))) {
        // Vytvořit uzel AST
        create_node(node);
        token_t* param = ((token_t*)stack->data[stack->idx - 1]);
        node->type = AST_UNARY_OP;
        node->uop_type = output_type;
        node->uop_operand = param->data.ast_node;

        // Přiřadit starému uzlu rodiče
        param->data.ast_node->parent = node;

        replace_n_toks_with(sizeof(input)/sizeof(token_type_t)+1, replacement_token);

        // Přidat uzel AST do stacku
        token_t* last_token = ((token_t*)stack->data[stack->idx - 1]);
        last_token->data.ast_node = node;
        return PARSE_BREAK;
    }

    return PARSE_SUCCESS;
}

result_t join_funcall(token_t** token, token_t* identif_token) {
    while ((*token)->type == TOK_DOT) {
        *token = get_next_token();
        if ((*token)->type == TOK_IDENTIF) {
            // Zjistit potřebné navýšení kapacity identifikátoru
            size_t old_size = strlen(identif_token->data.string);
            size_t needed = snprintf(NULL, 0, "?%s", (*token)->data.string) + 1;

            // Navýšit kapacitu block_path
            char* new_identifier = realloc(identif_token->data.string, old_size + needed);
            if (new_identifier == NULL) {
                free(identif_token->data.string);
                return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
            }
            identif_token->data.string = new_identifier;

            // Provést připojení
            sprintf(identif_token->data.string, "%s?%s", identif_token->data.string, (*token)->data.string);

            // Získat další část vstupu
            *token = get_next_token();
        } else {
            return PARSE_SYNTAX_ERROR;
        }
    }

    return PARSE_SUCCESS;
}

result_t parse_expression(token_t** token, ast_node_t** tree, char* block_path, ht_table_t* symtable) {
    dyn_ptr_arr_t* stack = dyn_ptr_arr_init();
    int paren_counter = 0;

    // Připravit na stack spodní hodnotu
    token_t* bottom = allocate_token(TOK_EOL);
    if (bottom == NULL || !dyn_ptr_arr_add((char*)bottom, stack)) {
        dyn_ptr_arr_free(stack);
        free_token(bottom);
        return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
    }

    while (true) {
        // Pomocné hodnoty
        int token_type = (*token)->type;
        int token_index = get_index(token_type);

        if (token_type == TOK_ERR_LEX) {
            free_stack();
            return PARSE_LEX_ERROR;
        }

        token_t* last_term = get_last_term(stack);
        if (last_term == NULL) {
            free_stack();
            return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
        }

        // Přeskočit konce výrazu za operátory, tečkou a čárkou
        token_t* last_token = (token_t*)stack->data[stack->idx - 1];
        if (token_type == TOK_EOL &&
            (last_token->type == TOK_PLUS ||
            last_token->type == TOK_MUL ||
            last_token->type == TOK_DIV ||
            last_token->type == TOK_EQ ||
            last_token->type == TOK_MINUS ||
            last_token->type == TOK_NEQ ||
            last_token->type == TOK_IS ||
            last_token->type == TOK_GREATER ||
            last_token->type == TOK_GREATER_EQ ||
            last_token->type == TOK_SMALLER ||
            last_token->type == TOK_SMALLER_EQ ||
            last_token->type == TOK_2DOT ||
            last_token->type == TOK_3DOT ||
            last_token->type == TOK_ASSIGN ||
            last_token->type == TOK_COMMA ||
            last_token->type == TOK_DOT ||
            last_token->type == TOK_LPAREN)) {
            *token = get_next_token();
            continue;
        }

        // Detekovat konec výrazu
        if ((token_index == -1 || token_type == TOK_EOL || (token_type == TOK_RPAREN && paren_counter <= 0)))
            token_type = TOK_EOL;

        // Detekovat konec vstupu a prázdný stack (obsah $E)
        if (
            token_type == TOK_EOL && // Konec vstupu
            (((token_t*)stack->data[stack->idx - 1])->type == TOK_NTERM_EXPR && last_term->type == TOK_EOL) // Stack s obsahem $E
        ) {
            #ifdef DEBUG_OUTPUT_ENABLED
            printf("EXIT\n");
            #endif
            goto exit;
        }

        // Nahrazovat Ifj na vstupu za identifikátor toho jména
        if ((*token)->type == TOK_IFJ) {
            (*token)->type = TOK_IDENTIF;
            token_type = TOK_IDENTIF;
            (*token)->data.string = strdup("Ifj");
            if ((*token)->data.string == NULL) {
                free_stack();
                return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
            }
        }

        switch (get_prec_table_value(token_type, last_term->type)) {
            case ' ':
                free_stack();
                return PARSE_SYNTAX_ERROR;
            case '<':;
                // Vložit < za první terminál
                token_t* opening_token;
                if (
                    (opening_token = allocate_token(TOK_EXPR_OPEN)) == NULL ||
                    !dyn_ptr_arr_insert((char*)opening_token, find_after_last_term(stack), stack)) {
                    free_token(opening_token);
                    free_stack();
                    return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                }
                [[fallthrough]];
            case '=':
                // Vložit terminál na stack
                token_t* last_token = *token;
                if (!dyn_ptr_arr_add((char*)(*token), stack)) {
                    free_stack();
                    return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                }

                // Počítadlo závorek
                if (token_type == TOK_LPAREN)
                    paren_counter++;
                else if (token_type == TOK_RPAREN)
                    paren_counter--;

                *token = get_next_token();

                // Detekce volání zabudované funkce
                if (last_token->type == TOK_IDENTIF && (*token)->type == TOK_DOT) {
                    def_check(join_funcall(token, last_token));
                }
                break;
            case '>':;
                // Provést náhradu pomocí pravidla
                int subexpr_start = find_after_last_expr_open(stack);

                // E -> id
                {
                    token_type_t input[] = { TOK_IDENTIF };
                    token_type_t replacement_token = TOK_NTERM_EXPR;
                    if (tokcmp(stack, subexpr_start, input, sizeof(input)/sizeof(input[0]))) {
                        // Vytvořit uzel AST
                        create_node(node);
                        token_t* last_token = ((token_t*)stack->data[stack->idx - 1]);
                        switch (last_token->type) {
                            case TOK_GLOB_VAR:
                                node->type = AST_GLOB_IDENTIFIER;
                                node->identif_name = strdup(last_token->data.string);
                                break;
                            case TOK_IDENTIF:
                                node->type = AST_IDENTIFIER;

                                // Originální obsah identifikátoru
                                node->identif_name_raw = strdup(last_token->data.string);

                                // Cesta k aktuálnímu bloku
                                char* block_path_part = strdup(block_path);

                                // Pokusíme se najít lokální proměnnou odpovídající aktuálnímu identifikátoru
                                bool found = false;

                                while (true) {
                                    // Pokud ne, zkusíme se podívat do rodičovského scopu (a pokud to nezabere, tak ještě výš - atd)
                                    char *candidate = NULL;

                                    // Vytvořit cestu k lokální proměnné odpovídající proměnné v symtable
                                    def_check(append_str_to_block_path_new(&candidate, block_path_part, '$', last_token->data.string) != PARSE_SUCCESS);

                                    // Pokud ji najdeme - uložíme si její jméno do identifikátoru
                                    if (symtable_exists(symtable, candidate)) {
                                        node->identif_name = candidate;
                                        found = true;
                                        break;
                                    }

                                    free(candidate);

                                    // Posuneme se o jednu úroveň dozadu
                                    char *p = strrchr(block_path_part, '$');
                                    if (p != NULL)
                                        *p = '\0';
                                    else
                                        break;
                                }

                                // Pokud jsme nic nenašli, použijeme surové jméno
                                if (!found)
                                    node->identif_name = strdup(last_token->data.string);

                                free(block_path_part);
                                break;
                            case TOK_NUM_INT:
                                node->type = AST_LITERAL_INT;
                                node->int_value = last_token->data.num_int;
                                break;
                            case TOK_NUM_FLOAT:
                                node->type = AST_LITERAL_FLOAT;
                                node->float_value = last_token->data.num_float;
                                break;
                            case TOK_STRING:
                                node->type = AST_LITERAL_STRING;
                                node->string_value = strdup(last_token->data.string);
                                break;
                            case TOK_NULL:
                                node->type = AST_LITERAL_NULL;
                                break;
                            default: // Asi jsme se pokusili použít typ jako výraz
                                ast_tree_dispose(node);
                                free_stack();
                                return PARSE_SYNTAX_ERROR;
                        }

                        replace_n_toks_with(sizeof(input)/sizeof(token_type_t)+1, replacement_token);

                        // Přidat uzel AST do stacku
                        last_token = ((token_t*)stack->data[stack->idx - 1]);
                        last_token->data.ast_node = node;
                        break;
                    }
                };

                // E -> E + E
                def_check(def_bop(TOK_PLUS, OP_ADD, stack, subexpr_start));

                // E -> E - E
                def_check(def_bop(TOK_MINUS, OP_SUB, stack, subexpr_start));

                // E -> E * E
                def_check(def_bop(TOK_MUL, OP_MUL, stack, subexpr_start));

                // E -> E / E
                def_check(def_bop(TOK_DIV, OP_DIV, stack, subexpr_start));

                // E -> E .. E
                def_check(def_bop(TOK_2DOT, OP_2DOT, stack, subexpr_start));

                // E -> E ... E
                def_check(def_bop(TOK_3DOT, OP_3DOT, stack, subexpr_start));

                // E -> E >= E
                def_check(def_bop(TOK_GREATER_EQ, OP_GTE, stack, subexpr_start));

                // E -> E > E
                def_check(def_bop(TOK_GREATER, OP_GT, stack, subexpr_start));

                // E -> E >= E
                def_check(def_bop(TOK_SMALLER_EQ, OP_LTE, stack, subexpr_start));

                // E -> E > E
                def_check(def_bop(TOK_SMALLER, OP_LT, stack, subexpr_start));

                // E -> E is id
                {
                    token_type_t input[] = { TOK_NTERM_EXPR, TOK_IS, TOK_IDENTIF };
                    token_type_t replacement_token = TOK_NTERM_EXPR;
                    if (tokcmp(stack, subexpr_start, input, sizeof(input)/sizeof(input[0]))) {
                        // Vytvořit uzel AST
                        create_node(node);
                        token_t* param_a = ((token_t*)stack->data[stack->idx - 3]);
                        token_t* param_b = ((token_t*)stack->data[stack->idx - 1]);
                        node->type = AST_TYPE_CHECK;
                        node->type_checked_expr = param_a->data.ast_node;
                        switch (param_b->type) {
                            case TOK_STRING_C:
                                node->type_test = TYPE_STRING;
                                break;
                            case TOK_NULL_C:
                                node->type_test = TYPE_NULL;
                                break;
                            case TOK_NUM_C:
                                node->type_test = TYPE_NUM;
                                break;
                            default:
                                ast_node_dispose(node);
                                free_stack();
                                return PARSE_SYNTAX_ERROR;
                        }

                        // Přiřadit starým uzlům rodiče
                        param_a->data.ast_node->parent = node;

                        replace_n_toks_with(sizeof(input)/sizeof(token_type_t)+1, replacement_token);

                        // Přidat uzel AST do stacku
                        token_t* last_token = ((token_t*)stack->data[stack->idx - 1]);
                        last_token->data.ast_node = node;
                        break;
                    }
                };

                // E -> E != E
                def_check(def_bop(TOK_NEQ, OP_NEQ, stack, subexpr_start));

                // E -> E == E
                def_check(def_bop(TOK_EQ, OP_EQ, stack, subexpr_start));

                // E -> id = E
                def_check(def_bop(TOK_ASSIGN, OP_ASSIGN, stack, subexpr_start));

                // E -> (E)
                {
                    token_type_t input[] = { TOK_LPAREN, TOK_NTERM_EXPR, TOK_RPAREN };
                    token_type_t replacement_token = TOK_NTERM_EXPR;
                    if (tokcmp(stack, subexpr_start, input, sizeof(input)/sizeof(input[0]))) {
                        // Zkopírovat uzel AST ze starého výrazu
                        ast_node_t* node = ((token_t*)stack->data[stack->idx - 2])->data.ast_node;
                        replace_n_toks_with(sizeof(input)/sizeof(token_type_t)+1, replacement_token);

                        // Vložit uzel AST do nového výrazu
                        token_t* last_token = ((token_t*)stack->data[stack->idx - 1]);
                        last_token->data.ast_node = node;
                        break;
                    }
                };

                // E -> id()
                {
                    token_type_t input[] = { TOK_IDENTIF, TOK_LPAREN, TOK_RPAREN };
                    token_type_t replacement_token = TOK_NTERM_EXPR;
                    if (tokcmp(stack, subexpr_start, input, sizeof(input)/sizeof(input[0]))) {
                        // Vytvořit uzel AST
                        create_node(node);
                        token_t* name_token = ((token_t*)stack->data[stack->idx - 3]);
                        node->type = AST_CALL_EXPR;

                        // Přidat parametry do uzlu
                        node->funcall_name = name_token->data.string;
                        append_num_to_block_path(&node->funcall_name, '*', 0);
                        node->funcall_args = dyn_ptr_arr_init();

                        if (node->funcall_args == NULL) {
                            ast_node_dispose(node);
                            free_stack();
                            return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                        }

                        replace_n_toks_with(sizeof(input)/sizeof(token_type_t)+1, replacement_token);

                        // Přidat uzel AST do stacku
                        token_t* last_token = ((token_t*)stack->data[stack->idx - 1]);
                        last_token->data.ast_node = node;
                        break;
                    }
                };

                // E -> id(E)
                {
                    token_type_t input[] = { TOK_IDENTIF, TOK_LPAREN, TOK_NTERM_EXPR, TOK_RPAREN };
                    token_type_t replacement_token = TOK_NTERM_EXPR;
                    if (tokcmp(stack, subexpr_start, input, sizeof(input)/sizeof(input[0]))) {
                        // Vytvořit uzel AST
                        create_node(node);
                        token_t* name_token = ((token_t*)stack->data[stack->idx - 4]);
                        node->type = AST_CALL_EXPR;
                        node->funcall_name = name_token->data.string;
                        node->funcall_args = dyn_ptr_arr_init();
                        if (node->funcall_args == NULL) {
                            ast_node_dispose(node);
                            free_stack();
                            return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                        }

                        // Přidat parametry funkce
                        int params = 1; // Počítadlo parametrů
                        ast_node_t* head_node = ((token_t*)stack->data[stack->idx - 2])->data.ast_node;
                        while (head_node->type == AST_BINARY_OP && head_node->bop_type == OP_COMMA) {
                            params++;

                            ast_node_t* new_head_node = head_node->bop_right;
                            if (!dyn_ptr_arr_add((char*)head_node->bop_left, node->funcall_args)) {
                                ast_node_dispose(node);
                                ast_tree_dispose(head_node);
                                ((token_t*)stack->data[stack->idx - 2])->data.ast_node = NULL;
                                free_stack();
                                return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                            }
                            ast_node_dispose(head_node);
                            head_node = new_head_node;
                        }

                        // Přidat počet parametrů do jména funkce
                        node->funcall_name = name_token->data.string;
                        append_num_to_block_path(&node->funcall_name, '*', params);

                        // Přidat poslední parametr
                        if (!dyn_ptr_arr_add((char*)head_node, node->funcall_args)) {
                            ast_node_dispose(node);
                            ast_tree_dispose(head_node);
                            ((token_t*)stack->data[stack->idx - 2])->data.ast_node = NULL;
                            free_stack();
                            return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
                        }

                        replace_n_toks_with(sizeof(input)/sizeof(token_type_t)+1, replacement_token);

                        // Přidat uzel AST do stacku
                        token_t* last_token = ((token_t*)stack->data[stack->idx - 1]);
                        last_token->data.ast_node = node;
                        break;
                    }
                };

                // E -> E, E
                def_check(def_bop(TOK_COMMA, OP_COMMA, stack, subexpr_start));

                // E -> -E
                def_check(def_uop(TOK_MINUS, UNARY_MINUS, stack, subexpr_start));

                // Pokud jsme se sem dostali, žádné pravidlo nezafungovalo
                free_stack();
                return PARSE_SYNTAX_ERROR;
            default:
                #ifdef DEBUG_OUTPUT_ENABLED
                printf("Tádo, někdes zmrvil excelovský výraz na precedenční tabulku - oprav si to.\n");
                #endif
                return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
        }

        #ifdef DEBUG_OUTPUT_ENABLED
        print_stack(stack);
        #endif
    }

    exit:
    #ifdef DEBUG_OUTPUT_ENABLED
    ast_print(((token_t*)stack->data[stack->idx - 1])->data.ast_node, 0);
    #endif

    // Vrátit vygenerovaný podstrom
    *tree = ((token_t*)stack->data[stack->idx - 1])->data.ast_node;
    ((token_t*)stack->data[stack->idx - 1])->data.ast_node = NULL;
    free_stack();

    return PARSE_SUCCESS;
}
