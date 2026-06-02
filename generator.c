/*
 * generator.c - Funkce pro generaci cílového kódu IFJcode25
 * Autor: Ondřej Volek (xvoleko00)
 * IFJ 2025
 */

#include "generator.h"
#include "ast.h"
#include "syntax.h"

static unsigned op_label_idx = 0;       // Index obecných návěští
static unsigned clear_idx = 0;          // Index pro návěští vymazání dtového zásobníku
static unsigned statement_counter = 0;  // Index pro návěští konstrukcí if, cyklů, getterů a setterů

/**
 * @brief Vygeneruje text jedné instrukce
 * @param instr_name Název instrukce
 * @param arg_count Počet dalších argumentů
 * @param ... další informace potřebné pro instrukci. (operandy, rámce, atd)
 */
void g_generate(const char* instr_name, unsigned arg_count, ...){
    va_list args;
    va_start(args, arg_count);

    printf("%s", instr_name);
    for (unsigned i = 0; i < arg_count; i++) {
        char *arg = va_arg(args, char*);
        printf("%s", arg);

        if(strcmp(arg, _INT) == 0){
            i++;
            int64_t val = va_arg(args, int64_t);
            printf("%ld", val);
        }
        else if(strcmp(arg, _FLOAT) == 0){
            i++;
            double val = va_arg(args, double);
            printf("%a", val);
        }
    }
    printf("\n");

    va_end(args);
}

/**
 * @brief Vygeneruje počátek programus
 * @param symtable Tabulka symbolů
 */
void g_begin(ht_table_t *symtable) {
    g_generate(".IFJcode25", 0);
    g_generate("DEFVAR", 1, _VAR_TYPE_1);
    g_generate("DEFVAR", 1, _VAR_TYPE_2);
    g_generate("DEFVAR", 1, _AUX0);
    g_generate("DEFVAR", 1, _AUX1);
    g_generate("DEFVAR", 1, _OP1);
    g_generate("DEFVAR", 1, _OP2);

    g_def_global_vars(symtable);

    g_generate("CALL", 1, _MAIN);
    g_generate("CLEARS", 0);
    g_generate("EXIT", 1, " int@0");

    g_generate("LABEL", 1, " $$lab_err");
    g_generate("CLEARS", 0);
    g_generate("EXIT", 1, " int@26");

    g_generate("LABEL", 1, " $$lab_fun_param_err");
    g_generate("CLEARS", 0);
    g_generate("EXIT", 1, " int@25");

    g_generate_built_in_funs();
}

/**
 * @brief Vygeneruje definici globální proměnné
 * @param name Název proměnné bez názvu rámce
 */
void g_glob_var_def(char *name) {
    g_generate("DEFVAR", 2, _GF, name);
    g_generate("MOVE", 3 , _GF, name, _N_NIL);
}

/**
 * @brief Vygeneruje definici globální proměnné
 * @param name Název proměnné bez názvu rámce
 */
void g_loc_var_def(char *name) {
    g_generate("DEFVAR", 2, _LF, name);
    g_generate("MOVE", 3 , _LF, name, _N_NIL);
}

/***************************************************** 
*                 operace type check                 *
*****************************************************/

/**
 * @brief Vygeneruje operaci is
 * @brief Na zásobník uloží výsledek operace
 * @brief Levý operand (výraz) očekává na zásobníku
 * @param type Pravý operand
 */
void g_type_check(ast_type_t type) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", op_label_idx);
    op_label_idx++;

    g_generate("TYPES", 0);
    g_generate("POPS", 1, _VAR_TYPE_1);

    switch(type) {
        case TYPE_NULL:
            g_generate("JUMPIFEQ", 4, " $$lab_is_true", label_idx, _VAR_TYPE_1, " string@nil");
            break;
        case TYPE_NUM:
            g_generate("JUMPIFEQ", 4, " $$lab_is_true", label_idx, _VAR_TYPE_1, " string@int");
            g_generate("JUMPIFEQ", 4, " $$lab_is_true", label_idx, _VAR_TYPE_1, " string@float");
            break;
        case TYPE_STRING:
            g_generate("JUMPIFEQ", 4, " $$lab_is_true", label_idx, _VAR_TYPE_1, " string@string");
            break;
        default:
            return;
    }
    g_generate("PUSHS", 1, " bool@false");
    g_generate("JUMP", 2, " $$lab_is_end", label_idx);

    g_generate("LABEL", 2, " $$lab_is_true", label_idx);
    g_generate("PUSHS", 1, " bool@true");

    g_generate("LABEL", 2, " $$lab_is_end", label_idx);
}

/***************************************************** 
*                   binární operace                  *
*****************************************************/

/**
 * @brief Vygeneruje příslušnou binární operaci
 * @param op Uzel ast typu AST_BINARY_OP
 */
bool g_binary_op(ast_node_t op) {
    switch(op.bop_type) {
        case OP_ASSIGN:
            return g_assign(*(op.bop_left), *(op.bop_right));
        case OP_ADD:
            g_plus_op(op);
            break;
        case OP_SUB:
            g_minus_op(op);
            break;
        case OP_DIV:
            g_div_op(op);
            break;
        case OP_MUL:
            g_star_op(op);
            break;
        case OP_EQ:
            g_eq_op(op);
            break;
        case OP_NEQ:
            g_neq_op(op);
            break;
        case OP_LT:
            g_lt_op(op);
            break;
        case OP_GT:
            g_gt_op(op);
            break;
        case OP_LTE:
            g_lte_op(op);
            break;
        case OP_GTE:
            g_gte_op(op);
            break;
        default:
            break;
    }
    return true;
}

/**
 * @brief Vygeneruje vykonání operace '='
 * @param destination Uzel obsahující ID cíle pro uložení
 * @param value Uzel obsahující ID / literál k uložení
 */
bool g_assign(ast_node_t destination, ast_node_t value) {
    // Pokud je na levé straně přiřazení proměnná
    if(destination.type != AST_IDENTIFIER || strchr(destination.string_value, '$')) {
        char* dest_frame = get_var_frame(destination);
        switch(value.type) {
            case AST_LITERAL_INT:
                g_generate("MOVE", 4, dest_frame, destination.identif_name, _INT, value.int_value);
                break;
            case AST_LITERAL_FLOAT:
                g_generate("MOVE", 4, dest_frame, destination.identif_name, _FLOAT, value.float_value);
                break;
            case AST_LITERAL_STRING:
                char* string;
                string = convert_to_g_string(value.string_value);
                if(string == NULL) {
                    return false;
                }
                g_generate("MOVE", 4, dest_frame, destination.identif_name, _STRING, string);
                free(string);
                break;
            case AST_LITERAL_NULL:
                g_generate("MOVE", 3, dest_frame, destination.identif_name, _N_NIL);
                break;
            case AST_IDENTIFIER:
                // Je to ID?
                if(strchr(value.string_value, '$')) {
                    g_generate("MOVE", 4, dest_frame, destination.identif_name, _LF, value.identif_name);
                }
                else {
                    // je to getter
                    g_generate("CALL", 2, " ", value.string_value);
                    g_generate("POPS", 2, dest_frame, destination.identif_name);
                    break;
                }
                break;
            case AST_GLOB_IDENTIFIER:
                g_generate("MOVE", 4, dest_frame, destination.identif_name, _GF, value.identif_name);
                break;
            case AST_BINARY_OP:
            case AST_UNARY_OP:
            case AST_CALL_EXPR:
                // Výsledky operací a funkcí jsou uloženy na zásobníku
                g_generate("POPS", 2, dest_frame, destination.identif_name);
                break;
            default:
                break;
        }
    }
    // Pokud je na levé straně setter
    else {
        switch(value.type) {
            case AST_LITERAL_INT:
            case AST_LITERAL_FLOAT:
            case AST_LITERAL_STRING:
            case AST_LITERAL_NULL:
            case AST_IDENTIFIER:
            case AST_GLOB_IDENTIFIER:
                g_push(value);
                break;
            default:
                break;
        }
        g_generate("CALL", 3, " ", destination.identif_name, "!");
    }

    return true;
}

/** 
 * @brief Vygeneruje provedení operace '+'
 * @param op_node Uzel ast typu AST_BINARY_OP
 */
void g_plus_op(ast_node_t op_node) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", op_label_idx);
    op_label_idx++;

    g_push_op_and_get_op_types(op_node);

    // Skoky podle typu op1
    g_bin_op_jump_ifs(label_idx);

    // Pokud je op1 int, sčítání
    g_generate("LABEL", 2, " $$lab_op_int", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op1i2f", label_idx, _VAR_TYPE_2, " string@float");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_2, " string@int");
    g_generate("ADDS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 int a op2 float, převedeme op1 na float
    g_generate("LABEL", 2, " $$lab_op_op1i2f", label_idx);
    g_i2f_stack_second_top();
    g_generate("ADDS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 float, sčítání
    g_generate("LABEL", 2, " $$lab_op_float", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op2i2f", label_idx, _VAR_TYPE_2, " string@int");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_2, " string@float");
    g_generate("ADDS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 float a op2 int, převedeme op2 na float
    g_generate("LABEL", 2, " $$lab_op_op2i2f", label_idx);
    g_i2f_stack_top();
    g_generate("ADDS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 string, konkatenace
    g_generate("LABEL", 2, " $$lab_op_string", label_idx);
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_2, " string@string");
    g_generate("POPS", 1, _OP2);
    g_generate("POPS", 1, _OP1);
    g_generate("CONCAT", 3, _OP1, _OP1, _OP2);
    g_generate("PUSHS", 1, _OP1);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Konec operace
    g_generate("LABEL", 2, " $$lab_op_end", label_idx);
}

/** 
 * @brief Vygeneruje provedení operace '-'
 * @param op_node Uzel ast typu AST_BINARY_OP
 */
void g_minus_op(ast_node_t op_node) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", op_label_idx);
    op_label_idx++;

    g_push_op_and_get_op_types(op_node);

    // Skoky podle typu op1
    g_bin_op_jump_if(label_idx);

    // Pokud je op1 int
    g_generate("LABEL", 2, " $$lab_op_int", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op1i2f", label_idx, _VAR_TYPE_2, " string@float");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_2, " string@int");
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 int a op2 float, převedeme op1 na float
    g_generate("LABEL", 2, " $$lab_op_op1i2f", label_idx);
    g_i2f_stack_second_top();
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 float
    g_generate("LABEL", 2, " $$lab_op_float", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op2i2f", label_idx, _VAR_TYPE_2, " string@int");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_2, " string@float");
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 float a op2 int, převedeme op2 na float
    g_generate("LABEL", 2, " $$lab_op_op2i2f", label_idx);
    g_i2f_stack_top();
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Konec operace
    g_generate("LABEL", 2, " $$lab_op_end", label_idx);
    g_generate("SUBS", 0);
}

/** 
 * @brief Vygeneruje provedení operace '/'
 * @param op_node Uzel ast typu AST_BINARY_OP
 */
void g_div_op(ast_node_t op_node) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", op_label_idx);
    op_label_idx++;

    g_push_op_and_get_op_types(op_node);

    // Skoky podle typu op1
    g_bin_op_jump_if(label_idx);

    // Pokud je op1 int
    g_generate("LABEL", 2, " $$lab_op_int", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op1i2f", label_idx, _VAR_TYPE_2, " string@float");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_2, " string@int");
    g_generate("IDIVS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 int a op2 float, převedeme op1 na float
    g_generate("LABEL", 2, " $$lab_op_op1i2f", label_idx);
    g_i2f_stack_second_top();
    g_generate("DIVS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 float
    g_generate("LABEL", 2, " $$lab_op_float", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op2i2f", label_idx, _VAR_TYPE_2, " string@int");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_2, " string@float");
    g_generate("DIVS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 float a op2 int, převedeme op2 na float
    g_generate("LABEL", 2, " $$lab_op_op2i2f", label_idx);
    g_i2f_stack_top();
    g_generate("DIVS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Konec operace
    g_generate("LABEL", 2, " $$lab_op_end", label_idx);
}

/** 
 * @brief Vygeneruje provedení operace '*'
 * @param op_node Uzel ast typu AST_BINARY_OP
 */
void g_star_op(ast_node_t op_node) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", op_label_idx);
    op_label_idx++;

    g_push_op_and_get_op_types(op_node);

    // Skoky podle typu op1
    g_bin_op_jump_ifs(label_idx);

    // Pokud je op1 int
    g_generate("LABEL", 2, " $$lab_op_int", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op1i2f", label_idx, _VAR_TYPE_2, " string@float");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_2, " string@int");
    g_generate("MULS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 int a op2 float, převedeme op1 na float
    g_generate("LABEL", 2, " $$lab_op_op1i2f", label_idx);
    g_i2f_stack_second_top();
    g_generate("MULS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 float
    g_generate("LABEL", 2, " $$lab_op_float", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op2i2f", label_idx, _VAR_TYPE_2, " string@int");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_2, " string@float");
    g_generate("MULS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 float a op2 int, převedeme op2 na float
    g_generate("LABEL", 2, " $$lab_op_op2i2f", label_idx);
    g_i2f_stack_top();
    g_generate("MULS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Pokud je op1 string
    g_generate("LABEL", 2, " $$lab_op_string", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op2f2i", label_idx, _VAR_TYPE_2, " string@float");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_2, " string@int");
    g_generate("JUMP", 2, " $$lab_op_iter", label_idx);

    // Pokud je op1 string a op2 int, převedeme op2 na int, pokud je to možné
    g_generate("LABEL", 2, " $$lab_op_op2f2i", label_idx);
    g_duplicate_stack_top();
    g_generate("ISINTS", 0);
    g_generate("POPS", 1, _VAR_TYPE_2);
    g_generate("JUMPIFEQ", 3, " $$lab_err", _VAR_TYPE_2, _B_FALSE); // Pokud nelze převést na int, err
    g_f2i_stack_top();
    g_generate("JUMP", 2, " $$lab_op_iter", label_idx);

    // Iterace řetězce
    g_generate("LABEL", 2, " $$lab_op_iter", label_idx);
    g_str_iters(label_idx);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Konec operace
    g_generate("LABEL", 2, " $$lab_op_end", label_idx);
}

/** 
 * @brief Vygeneruje provedení operace '=='
 * @param op_node Uzel ast typu AST_BINARY_OP
 */
void g_eq_op(ast_node_t op_node) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", op_label_idx);
    op_label_idx++;

    g_push_op_and_get_op_types(op_node);

    // Skoky podle typu op1
    g_bin_op_jump_ifsbn(label_idx);

    // Pokud je op1 int
    g_generate("LABEL", 2, " $$lab_op_int", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op1i2f", label_idx, _VAR_TYPE_2, " string@float");
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@int");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 int a op2 float, převedeme op1 na float
    g_generate("LABEL", 2, " $$lab_op_op1i2f", label_idx);
    g_i2f_stack_second_top();
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 float
    g_generate("LABEL", 2, " $$lab_op_float", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op2i2f", label_idx, _VAR_TYPE_2, " string@int");
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@float");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 int a op2 float, převedeme op1 na float
    g_generate("LABEL", 2, " $$lab_op_op2i2f", label_idx);
    g_i2f_stack_top();
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 string
    g_generate("LABEL", 2, " $$lab_op_string", label_idx);
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@string");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 bool
    g_generate("LABEL", 2, " $$lab_op_bool", label_idx);
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@bool");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 nil
    g_generate("LABEL", 2, " $$lab_op_nil", label_idx);
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@nil");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Typy se shodují, vyhodnotíme
    g_generate("LABEL", 2, " $$lab_op_success", label_idx);
    g_generate("EQS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Typy se neshodují, vracíme false
    g_generate("LABEL", 2, " $$lab_op_false", label_idx);
    g_generate("POPS", 1, _AUX0);
    g_generate("POPS", 1, _AUX0);
    g_generate("PUSHS", 1, _B_FALSE);

    // Konec operace
    g_generate("LABEL", 2, " $$lab_op_end", label_idx);
}

/** 
 * @brief Vygeneruje provedení operace '!='
 * @param op_node Uzel ast typu AST_BINARY_OP
 */
void g_neq_op(ast_node_t op_node) {
    // Znegujeme výsledek operace eq '='
    g_eq_op(op_node);
    g_generate("NOTS", 0);
}

/** 
 * @brief Vygeneruje provedení operace '<'
 * @param op_node Uzel ast typu AST_BINARY_OP
 */
void g_lt_op(ast_node_t op_node) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", op_label_idx);
    op_label_idx++;

    g_push_op_and_get_op_types(op_node);

    // Skoky podle typu op1
    g_bin_op_jump_ifsb(label_idx);

    // Pokud je op1 int
    g_generate("LABEL", 2, " $$lab_op_int", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op1i2f", label_idx, _VAR_TYPE_2, " string@float");
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@int");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 int a op2 float, převedeme op1 na float
    g_generate("LABEL", 2, " $$lab_op_op1i2f", label_idx);
    g_i2f_stack_second_top();
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 float
    g_generate("LABEL", 2, " $$lab_op_float", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op2i2f", label_idx, _VAR_TYPE_2, " string@int");
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@float");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 int a op2 float, převedeme op1 na float
    g_generate("LABEL", 2, " $$lab_op_op2i2f", label_idx);
    g_i2f_stack_top();
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 string
    g_generate("LABEL", 2, " $$lab_op_string", label_idx);
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@string");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 bool
    g_generate("LABEL", 2, " $$lab_op_bool", label_idx);
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@bool");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Typy se shodují, vyhodnotíme
    g_generate("LABEL", 2, " $$lab_op_success", label_idx);
    g_generate("LTS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Typy se neshodují, vracíme false
    g_generate("LABEL", 2, " $$lab_op_false", label_idx);
    g_generate("POPS", 1, _AUX0);
    g_generate("POPS", 1, _AUX0);
    g_generate("PUSHS", 1, _B_FALSE);

    // Konec operace
    g_generate("LABEL", 2, " $$lab_op_end", label_idx);
}

/** 
 * @brief Vygeneruje provedení operace '>'
 * @param op_node Uzel ast typu AST_BINARY_OP
 */
void g_gt_op(ast_node_t op_node) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", op_label_idx);
    op_label_idx++;

    g_push_op_and_get_op_types(op_node);

    // Skoky podle typu op1
    g_bin_op_jump_ifsb(label_idx);

    // Pokud je op1 int
    g_generate("LABEL", 2, " $$lab_op_int", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op1i2f", label_idx, _VAR_TYPE_2, " string@float");
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@int");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 int a op2 float, převedeme op1 na float
    g_generate("LABEL", 2, " $$lab_op_op1i2f", label_idx);
    g_i2f_stack_second_top();
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 float
    g_generate("LABEL", 2, " $$lab_op_float", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_op_op2i2f", label_idx, _VAR_TYPE_2, " string@int");
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@float");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 int a op2 float, převedeme op1 na float
    g_generate("LABEL", 2, " $$lab_op_op2i2f", label_idx);
    g_i2f_stack_top();
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 string
    g_generate("LABEL", 2, " $$lab_op_string", label_idx);
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@string");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Pokud je op1 bool
    g_generate("LABEL", 2, " $$lab_op_bool", label_idx);
    g_generate("JUMPIFNEQ", 4, " $$lab_op_false", label_idx, _VAR_TYPE_2, " string@bool");
    g_generate("JUMP", 2, " $$lab_op_success", label_idx);

    // Typy se shodují, vyhodnotíme
    g_generate("LABEL", 2, " $$lab_op_success", label_idx);
    g_generate("GTS", 0);
    g_generate("JUMP", 2, " $$lab_op_end", label_idx);

    // Typy se neshodují, vracíme false
    g_generate("LABEL", 2, " $$lab_op_false", label_idx);
    g_generate("POPS", 1, _AUX0);
    g_generate("POPS", 1, _AUX0);
    g_generate("PUSHS", 1, _B_FALSE);

    // Konec operace
    g_generate("LABEL", 2, " $$lab_op_end", label_idx);
}

/** 
 * @brief Vygeneruje provedení operace '<='
 * @param op_node Uzel ast typu AST_BINARY_OP
 */
void g_lte_op(ast_node_t op_node) {
    // Znegujeme výsledek operace gt '>'
    g_gt_op(op_node);
    g_generate("NOTS", 0);
}

/** 
 * @brief Vygeneruje provedení operace '>='
 * @param op_node Uzel ast typu AST_BINARY_OP
 */
void g_gte_op(ast_node_t op_node) {
    // Znegujeme výsledek operace lt '<'
    g_lt_op(op_node);
    g_generate("NOTS", 0);
}

/**
 * @brief Provede iteraci řetězce na zásobníku
 */
void g_str_iters(char *label_idx) {
    g_generate("POPS", 1, _OP2); // Počet iterací do OP2
    g_generate("POPS", 1, _OP1); // String do OP1
    g_generate("MOVE", 2, _AUX0, " int@1"); // Aktuální počet iterací do AUX0
    g_generate("MOVE", 2, _AUX1, _OP1);     // Výsledek do AUX1
    
    // Počet musí být větší nebo roven nule
    g_generate("LT", 3, _VAR_TYPE_1,  _OP2, " int@0");
    g_generate("JUMPIFEQ", 3, " $$lab_err", _VAR_TYPE_1, " bool@true");
    g_generate("JUMPIFNEQ", 4, " $$lab_iter_start", label_idx, _OP2, " int@0");
    // Iterace 0, prázdný řetězec
    g_generate("PUSHS", 1, " string@");
    g_generate("JUMP", 2, " $$lab_iter_return", label_idx);

    // Iterace
    g_generate("LABEL", 2, " $$lab_iter_start", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_iter_end", label_idx, _OP2, _AUX0);
    g_generate("ADD", 3, _AUX0, _AUX0, " int@1");
    g_generate("CONCAT", 3, _AUX1, _AUX1, _OP1);
    g_generate("JUMP", 2, " $$lab_iter_start", label_idx);

    g_generate("LABEL", 2, " $$lab_iter_end", label_idx);
    g_generate("PUSHS", 1, _AUX1);

    g_generate("LABEL", 2, " $$lab_iter_return", label_idx);
}

/***************************************************** 
*                  if then else                      *
*****************************************************/

/*
* Pořadí operací:
* - condition -> jumps -> then větev -> then_end -> else větev ->end
*/

/**
 * @brief Vygeneruje skok podle splnění / nesplnění podmínky
 * @param stack Ukazatel na zásobník pro indexaci návěští konstrukce if then else
 */
bool g_if_jumps(stack_unsigned_t *stack) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", statement_counter);

    g_generate("POPS", 1, _AUX0);
    // Podmínka je false pokudy je výtraz typu nil nebo je bool@false, jinak je true
    g_generate("TYPE", 2, _VAR_TYPE_1, _AUX0);
    g_generate("JUMPIFEQ", 4, " $$lab_else", label_idx, _VAR_TYPE_1, " string@nil");
    g_generate("JUMPIFNEQ", 4, " $$lab_then", label_idx, _VAR_TYPE_1, " string@bool");
    // Pokud podmínka není splněna, proveď skok na větev else
    g_generate("JUMPIFEQ", 4, " $$lab_else", label_idx, _AUX0, _B_FALSE);

    g_generate("LABEL", 2, " $$lab_then", label_idx);
    if(!stack_unsigned_push(&stack, statement_counter)) {
        return false;
    }
    statement_counter++;

    return true;
}

/**
 * @brief Vygeneruje ukončení then větve a návěští začátku else větve konstrukce if then else
 * @param stack Ukazatel na zásobník pro indexaci návěští konstrukce if then else
 */
void g_if_then_end(stack_unsigned_t *stack) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", stack_unsigned_top(stack));

    g_generate("JUMP", 2, " $$lab_endif", label_idx);
    g_generate("LABEL", 2, " $$lab_else", label_idx);
}

/**
 * @brief Vygeneruje návěští konce instrukce if then else
 * @param stack Ukazatel na zásobník pro indexaci návěští konstrukce if then else
 */
void g_if_end(stack_unsigned_t *stack) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", stack_unsigned_top(stack));
    stack_unsigned_pop(stack);
    g_generate("LABEL", 2, " $$lab_endif", label_idx);
}

/***************************************************** 
*                   while cyklus                     *
*****************************************************/

/*
* Pořadí operací:
* - start -> condition -> check -> body -> end
*/

/**
 * @brief Vygeneruje návěští začátku cyklu while
 * @param stack Ukazatel na zásobník pro indexaci návěští while
 */
bool g_while_start(stack_unsigned_t *stack) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", statement_counter);

    g_generate("LABEL", 2, " $$lab_while_start", label_idx);
    g_generate("LABEL", 2, " $$lab_continue", label_idx);
    if(!stack_unsigned_push(&stack, statement_counter)) {
        return false;
    }
    statement_counter++;

    return true;
}

/**
 * @brief Vygeneruje kontrolu podmínky cyklu while
 * @param stack Ukazatel na zásobník pro indexaci návěští while
 */
void g_while_check(stack_unsigned_t *stack) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", stack_unsigned_top(stack));

    g_generate("POPS", 1, _AUX0);
    // Podmínka je false pokudy je výtraz typu nil nebo je bool@false, jinak je true
    g_generate("TYPE", 2, _VAR_TYPE_1, _AUX0);
    g_generate("JUMPIFEQ", 4, " $$lab_while_end", label_idx, _VAR_TYPE_1, " string@nil");
    g_generate("JUMPIFNEQ", 4, " $$lab_while_continue", label_idx, _VAR_TYPE_1, " string@bool");
    // Pokud podmínka není splněna, proveď skok na konec cyklu
    g_generate("JUMPIFEQ", 4, " $$lab_while_end", label_idx, _AUX0, _B_FALSE);

    g_generate("LABEL", 2, " $$lab_while_continue", label_idx);
}

/**
 * @brief Vygeneruje konec cyklu while
 * @param stack Ukazatel na zásobník pro indexaci návěští while
 */
void g_while_end(stack_unsigned_t *stack) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", stack_unsigned_top(stack));
    stack_unsigned_pop(stack);

    g_generate("JUMP", 2, " $$lab_while_start", label_idx);
    g_generate("LABEL", 2, " $$lab_while_end", label_idx);
    g_generate("LABEL", 2, " $$lab_break", label_idx);
}

/***************************************************** 
*                     for cyklus                     *
*****************************************************/

/*
* Pořadí operací:
* - init -> start -> body -> end
*/

/**
 * @brief Vygeneruje vyhodnocení range cyklu for
 * @param stack Ukazatel na zásobník pro indexaci návěští
 * @param for_node Uzel ast typu for
 */
bool g_for_init(stack_unsigned_t *stack, ast_node_t for_node) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", statement_counter);
    if(!stack_unsigned_push(&stack, statement_counter)) {
        return false;
    }
    statement_counter++;

    ast_node_t range = *(for_node.for_range_expr);
    // Kontrola pravé hranice range
    g_push_op_and_get_op_types(range);
    g_generate("JUMPIFEQ", 4, " $$lab_for_rf2i", label_idx, _VAR_TYPE_2, " string@float");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_2, " string@int");
    g_generate("JUMP", 2, " $$lab_check_range_left", label_idx);

    // Pokud je pravá hranice range float
    g_generate("LABEL", 2, " $$lab_for_rf2i", label_idx);
    g_duplicate_stack_top();
    g_generate("ISINTS", 0);
    g_generate("POPS", 1, _VAR_TYPE_2);
    g_generate("JUMPIFEQ", 3, " $$lab_err", _VAR_TYPE_2, _B_FALSE); // Pokud nelze převést na int, err
    g_f2i_stack_top();

    // kontrola levé hranice range
    g_generate("LABEL", 2, " $$lab_check_range_left", label_idx);
    g_generate("JUMPIFEQ", 4, " $$lab_for_lf2i", label_idx, _VAR_TYPE_1, " string@float");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_1, " string@int");
    g_generate("JUMP", 2, " $$lab_check_range_end", label_idx);

    // Pokud je pravá hranice range float
    g_generate("LABEL", 2, " $$lab_for_lf2i", label_idx);
    g_generate("POPS", 1, _AUX1);
    g_duplicate_stack_top();
    g_generate("ISINTS", 0);
    g_generate("POPS", 1, _VAR_TYPE_1);
    g_generate("JUMPIFEQ", 3, " $$lab_err", _VAR_TYPE_1, _B_FALSE); // Pokud nelze převést na int, err
    g_f2i_stack_top();
    g_generate("PUSHS", 1, _AUX1);

    g_generate("LABEL", 2, " $$lab_check_range_end", label_idx);
    g_generate("POPS", 3, _ITERATOR_MAX_VAL);
    g_generate("POPS", 3, _ITERATOR_VAL);

    // Ve for_check je použito less than, proto u operátoru .. navýšíme pravou hranici o 1
    if(range.bop_type == OP_2DOT) {
        g_generate("ADD", 7, _ITERATOR_MAX_VAL, _ITERATOR_MAX_VAL, " int@1");
    }

    return true;
}

/**
 * @brief Vygeneruje kontrolu podmínky cyklu for a aktuální přiřazení iterátoru
 * @param stack Ukazatel na zásobník pro indexaci návěští
 * @param for_node Uzel ast typu for
 */
void g_for_start(stack_unsigned_t *stack, ast_node_t for_node) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", stack_unsigned_top(stack));

    g_generate("JUMP", 2, " $$lab_for_start", label_idx);
    g_generate("LABEL", 2, " $$lab_continue", label_idx);
    g_generate("ADD", 7, _ITERATOR_VAL, _ITERATOR_VAL, " int@1");

    g_generate("LABEL", 2, " $$lab_for_start", label_idx);
    g_generate("LT", 7, _VAR_TYPE_1, _ITERATOR_VAL, _ITERATOR_MAX_VAL);
    g_generate("JUMPIFEQ", 4, " $$lab_for_end", label_idx, _VAR_TYPE_1, " bool@false");
    g_generate("MOVE", 5, _LF, for_node.for_iterator_name, _ITERATOR_VAL);
}

/**
 * @brief Vygeneruje konec cyklu for
 * @param stack Ukazatel na zásobník pro indexaci návěští
 */
void g_for_end(stack_unsigned_t *stack, ast_node_t for_node) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", stack_unsigned_top(stack));
    stack_unsigned_pop(stack);

    g_generate("ADD", 7, _ITERATOR_VAL, _ITERATOR_VAL, " int@1");
    g_generate("JUMP", 2, " $$lab_for_start", label_idx);
    g_generate("LABEL", 2, " $$lab_for_end", label_idx);
    g_generate("LABEL", 2, " $$lab_break", label_idx);
}

/***************************************************** 
*                  break a continue                  *
*****************************************************/

/**
 * @brief Vygeneruje break uvnitř cyklu
 * @param stack Ukazatel na zásobník pro indexaci návěští
 */
void g_break(stack_unsigned_t *stack) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", stack_unsigned_top(stack));

    g_generate("JUMP", 2, " $$lab_break", label_idx);
}

/**
 * @brief Vygeneruje continue uvnitř cyklu
 * @param stack Ukazatel na zásobník pro indexaci návěští
 */
void g_continue(stack_unsigned_t *stack) {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", stack_unsigned_top(stack));

    g_generate("JUMP", 2, " $$lab_continue", label_idx);
}

/***************************************************** 
*              deklarace a volánífunkcí              *
*****************************************************/
/**
 * Deklarace: dec_start -> body -> clear_s -> (return výraz) -> return
 * Něco jako stdcall:
 *  - Předávání parametrů přes zásobník
 *  - Výsledek vrací na zásobníku
 *  - Zásobník uklízí volaný
 */

/**
 * @brief Vygeneruje začátek deklarace funkce
 * @param fun_node Uzel ast typu FUNC_DECL
 * @param stack Ukazatel na zásobník pro indexaci návěští
 */
bool g_fun_dec_start(ast_node_t fun_node, stack_unsigned_t *stack, ht_table_t *symtable) {
    if(!stack_unsigned_push(&stack, statement_counter)) {
        return false;
    }
    statement_counter++;

    g_generate("LABEL", 2, " ", fun_node.fun_name);
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);

    g_def_local_vars(symtable, fun_node.fun_name);

    dyn_ptr_arr_t params = *(fun_node.fun_params);

    size_t params_count = params.idx;

    for(size_t par_idx = 0; par_idx < params_count; par_idx++) {
        char *param_name = params.data[par_idx];
        g_generate("POPS", 4, _LF, fun_node.fun_name, "$", param_name);
    }

    // Označení vrcholu zásobníku pro pozdější vyčíštění
    g_generate("PUSHS", 1, _STACK_TOP_MARKER);

    return true;
}

/***************************************************** 
*                  gettery a settery                 *
*****************************************************/
/**
 * Deklarace: dec_start -> body -> force_return
 * Volání: getter - call, setter - push param -> call
 * Getter vrátí hodnotu return na zásobník
 */

/**
 * @brief Vygeneruje začátek deklarace getteru
 * @param getter_node Uzel ast typu GETTER_DECL
 * @param stack Ukazatel na zásobník pro indexaci návěští
 */
bool g_getter_dec_start(ast_node_t getter_node, stack_unsigned_t *stack, ht_table_t *symtable) {
    if(!stack_unsigned_push(&stack, statement_counter)) {
        return false;
    }
    statement_counter++;

    g_generate("LABEL", 2, " ", getter_node.getter_name);
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);

    g_def_local_vars(symtable, getter_node.getter_name);

    // Označení vrcholu zásobníku pro pozdější vyčištění
    g_generate("PUSHS", 1, _STACK_TOP_MARKER);
    return true;
}

/**
 * @brief Vygeneruje začátek deklarace setteru
 * @param fun_node Uzel ast typu FUNC_DECL
 * @param stack Ukazatel na zásobník pro indexaci návěští
 */
bool g_setter_dec_start(ast_node_t setter_node, stack_unsigned_t *stack, ht_table_t *symtable) {
    if(!stack_unsigned_push(&stack, statement_counter)) {
        return false;
    }
    statement_counter++;

    g_generate("LABEL", 2, " ", setter_node.setter_name);
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);

    g_def_local_vars(symtable, setter_node.setter_name);

    char *param_name = setter_node.setter_param_name;
    //g_generate("DEFVAR", 2, _LF, param_name);
    g_generate("POPS", 4, _LF, setter_node.setter_name, "$", param_name);

    // Označení vrcholu zásobníku pro pozdější vyčíštění
    g_generate("PUSHS", 1, _STACK_TOP_MARKER);

    return true;
}

/***************************************************** 
*                    call a return                   *
*****************************************************/

/**
 * Volání return: clear_stack -> (return výraz) -> return
 */

/**
 * @brief Vygeneruje vyčištění zásobníku po hodnotu STACK TOP MARKER
 * @param stack Ukazatel na zásobník pro indexaci návěští
 */
void g_clear_stack_to_marker() {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", clear_idx);
    clear_idx++;

    g_generate("LABEL", 2, " $$lab_clear_s", label_idx);
    g_generate("POPS", 1, _AUX0);
    g_generate("TYPE", 2, _VAR_TYPE_1, _AUX0);
    g_generate("JUMPIFNEQ", 4, " $$lab_clear_s", label_idx, _VAR_TYPE_1, " string@string");
    g_generate("JUMPIFNEQ", 4, " $$lab_clear_s", label_idx, _AUX0, _STACK_TOP_MARKER);

}

/**
 * @brief Vygeneruje návrat z funkce / getteru /setteru
 * @param return_node Uzel ast typu RETURN_STMT
 */
void g_return(ast_node_t return_node) {
    g_generate("POPFRAME", 0);

    if(return_node.return_expr == NULL) {
        g_generate("PUSHS", 1, _N_NIL);
    }

    g_generate("RETURN", 0);
}

/**
 * @brief Vygeneruje návrat z funkce / getteru /setteru za jejím koncem
 * @brief Slouží k návratům z funkcí v jejichž těle chybí return
 * @param stack Ukazatel na zásobník pro indexaci návěští
 */
void g_force_return() {
    char label_idx[LABEL_IDX_LEN];
    snprintf(label_idx, LABEL_IDX_LEN - 1, "%u", clear_idx);
    clear_idx++;

    g_generate("LABEL", 2, " $$lab_clear_s", label_idx);
    g_generate("POPS", 1, _AUX0);
    g_generate("TYPE", 2, _VAR_TYPE_1, _AUX0);
    g_generate("JUMPIFNEQ", 4, " $$lab_clear_s", label_idx, _VAR_TYPE_1, " string@string");
    g_generate("JUMPIFNEQ", 4, " $$lab_clear_s", label_idx, _AUX0, _STACK_TOP_MARKER);
    g_generate("POPFRAME", 0);

    g_generate("PUSHS", 1, _N_NIL);
    g_generate("RETURN", 0);
}

/**
 * @brief Vygeneruje volání funkce / getteru / setteru
 * @param return_node Uzel ast typu CALL_EXPR
 */
void g_call(ast_node_t call_node) {
    g_generate("CALL", 2, " ", call_node.funcall_name);
}

/***************************************************** 
*                   kontrola typů                    *
*****************************************************/

/**
 * @brief Vygeneruje skoky při kontrole typů int, float, string, bool a nil u binárních operací
 */ 
void g_bin_op_jump_ifsbn(char* label_idx) {
    g_generate("JUMPIFEQ", 4, " $$lab_op_int", label_idx, _VAR_TYPE_1, " string@int");
    g_generate("JUMPIFEQ", 4, " $$lab_op_float", label_idx, _VAR_TYPE_1, " string@float");
    g_generate("JUMPIFEQ", 4, " $$lab_op_string", label_idx, _VAR_TYPE_1, " string@string");
    g_generate("JUMPIFEQ", 4, " $$lab_op_bool", label_idx, _VAR_TYPE_1, " string@bool");
    g_generate("JUMPIFEQ", 4, " $$lab_op_nil", label_idx, _VAR_TYPE_1, " string@nil");
    g_generate("JUMP", 1, " $$lab_err");
}

/**
 * @brief Vygeneruje skoky při kontrole typů int, float, string a bool u binárních operací
 */ 
void g_bin_op_jump_ifsb(char* label_idx) {
    g_generate("JUMPIFEQ", 4, " $$lab_op_int", label_idx, _VAR_TYPE_1, " string@int");
    g_generate("JUMPIFEQ", 4, " $$lab_op_float", label_idx, _VAR_TYPE_1, " string@float");
    g_generate("JUMPIFEQ", 4, " $$lab_op_string", label_idx, _VAR_TYPE_1, " string@string");
    g_generate("JUMPIFEQ", 4, " $$lab_op_bool", label_idx, _VAR_TYPE_1, " string@bool");
    g_generate("JUMP", 1, " $$lab_err");
}

/**
 * @brief Vygeneruje skoky při kontrole typů int, float a string u binárních operací
 */ 
void g_bin_op_jump_ifs(char* label_idx) {
    g_generate("JUMPIFEQ", 4, " $$lab_op_int", label_idx, _VAR_TYPE_1, " string@int");
    g_generate("JUMPIFEQ", 4, " $$lab_op_float", label_idx, _VAR_TYPE_1, " string@float");
    g_generate("JUMPIFEQ", 4, " $$lab_op_string", label_idx, _VAR_TYPE_1, " string@string");
    g_generate("JUMP", 1, " $$lab_err");
}

/**
 * @brief Vygeneruje skoky při kontrole typů int a float u binárních operací
 */ 
void g_bin_op_jump_if(char* label_idx) {
    g_generate("JUMPIFEQ", 4, " $$lab_op_int", label_idx, _VAR_TYPE_1, " string@int");
    g_generate("JUMPIFEQ", 4, " $$lab_op_float", label_idx, _VAR_TYPE_1, " string@float");
    g_generate("JUMP", 1, " $$lab_err");
}

/***************************************************** 
*       pomocné funkce pro práci se zásobníkem       *
*****************************************************/

/**
 * @brief Zduplikuje prvek z vrcholu zásobníku
 */
void g_duplicate_stack_top() {
    g_generate("POPS", 1, _AUX0);
    g_generate("PUSHS", 1, _AUX0);
    g_generate("PUSHS", 1, _AUX0);
}

/**
 * Převede int z vrcholu zásobníku na float
 */
void g_i2f_stack_top() {
    g_generate("POPS", 1, _AUX0);
    g_generate("INT2FLOAT", 2, _AUX0, _AUX0);
    g_generate("PUSHS", 1, _AUX0);
}

/**
 * @brief Převede float z vrcholu zásobníku na int
 */
void g_f2i_stack_top() {
    g_generate("POPS", 1, _AUX0);
    g_generate("FLOAT2INT", 2, _AUX0, _AUX0);
    g_generate("PUSHS", 1, _AUX0);
}

/**
 * @brief Převede int z pozice pod vrcholem zásobníku na float
 */
void g_i2f_stack_second_top() {
    g_generate("POPS", 1, _AUX0);
    g_generate("POPS", 1, _AUX1);
    g_generate("INT2FLOAT", 2, _AUX1, _AUX1);
    g_generate("PUSHS", 1, _AUX1);
    g_generate("PUSHS", 1, _AUX0);
}

/** 
 * @brief Vrátí frame proměnné podle názvu proměnné
 * @param name Název proměnné
 */
char* get_var_frame(ast_node_t name) {
    if(name.type == AST_GLOB_IDENTIFIER) {
        return _GF;
    }
    else {
        return _LF;
    }
}

/**
 * @brief Rozpozná jestli je node typu id nebo literál
 * @param node Uzel ast
 * @return True pokud je node typu id nebo literál, jinak false
 */
bool node_is_id_or_lit(ast_node_t* node) {
    switch(node->type) {
        case AST_LITERAL_INT:
        case AST_LITERAL_FLOAT:
        case AST_LITERAL_STRING:
        case AST_LITERAL_NULL:
        case AST_IDENTIFIER:
        case AST_GLOB_IDENTIFIER:
            return true;
        default:
            return false;
    }
}

/**
 * @brief Vygeneruje uložení value na zásobník
 */
void g_push(ast_node_t value) {
    switch(value.type) {
        case AST_LITERAL_INT:
            g_generate("PUSHS", 2, _INT, value.int_value);
            break;
        case AST_LITERAL_FLOAT:
            g_generate("PUSHS", 2, _FLOAT, value.float_value);
            break;
        case AST_LITERAL_STRING:
            char* string;
            string = convert_to_g_string(value.string_value);
            if(string == NULL) {
                exit(99);
            }
            g_generate("PUSHS", 2, _STRING, string);
            free(string);
            break;
        case AST_LITERAL_NULL:
            g_generate("PUSHS", 1, _N_NIL);
            break;
        case AST_IDENTIFIER:
            // Je to ID?
            if(strchr(value.string_value, '$')) {
                g_generate("PUSHS", 2, _LF, value.identif_name);
            }
            else {
                // je to getter
                g_generate("CALL", 2, " ", value.string_value);
                break;
            }
            break;
        case AST_GLOB_IDENTIFIER:
            g_generate("PUSHS", 2, _GF, value.identif_name);
            break;
        default:
            return;
    }
}

/**
 * @brief Vygeneruje uložení operandu na zásobník a do var_type1 a 2 uloží typy operandů
 * @param operation Uzel ast typu
 */
void g_push_op_and_get_op_types(ast_node_t operation) {
    ast_node_t* left = operation.bop_left;
    ast_node_t* right = operation.bop_right;

    // Pokud je na obou stranách literál nebo id, vložíme obě hodnoty na zásobník
    if(node_is_id_or_lit(left) && node_is_id_or_lit(right)) {
        g_push(*left);
        g_generate("TYPES", 0);
        g_generate("POPS", 1, _VAR_TYPE_1);
        g_push(*left);

        g_push(*right);
        g_generate("TYPES", 0);
        g_generate("POPS", 1, _VAR_TYPE_2);
        g_push(*right);
    }
    // Pokud je na pravé straně literál nebo id, vložíme pravý operand na zásobník
    else if(!node_is_id_or_lit(left) && node_is_id_or_lit(right)) {
        g_duplicate_stack_top();
        g_generate("TYPES", 0);
        g_generate("POPS", 1, _VAR_TYPE_1);

        g_push(*right);
        g_generate("TYPES", 0);
        g_generate("POPS", 1, _VAR_TYPE_2);
        g_push(*right);
    }
    // Pokud je na levé straně literál nebo id, vložíme levý operand na zásobník
    else if(node_is_id_or_lit(left) && !node_is_id_or_lit(right)) {
        g_generate("POPS", 1, _OP2);

        g_push(*left);
        g_generate("TYPES", 0);
        g_generate("POPS", 1, _VAR_TYPE_1);
        g_push(*left);

        g_generate("PUSHS", 1, _OP2);
        g_generate("TYPES", 0);
        g_generate("POPS", 1, _VAR_TYPE_2);
        g_generate("PUSHS", 1, _OP2);
    }
    // Pokud je na obou stranách proměnná, oba operandy už se nacházejí na zásobníku
    else {
        g_generate("POPS", 1, _OP2);

        g_duplicate_stack_top();
        g_generate("TYPES", 0);
        g_generate("POPS", 1, _VAR_TYPE_1);

        g_generate("PUSHS", 1, _OP2);
        g_generate("TYPES", 0);
        g_generate("POPS", 1, _VAR_TYPE_2);
        g_generate("PUSHS", 1, _OP2);
    }
}

/***************************************************** 
*                 definice proměnných                *
*****************************************************/

/**
 * @brief Definuje všechny globální proměnné 
 * @param symtable Tabulka symbolů
 */
void g_def_global_vars(ht_table_t *symtable) {
    size_t size = symtable->size;
    ht_item_t* items = symtable->items;

    for(size_t i = 0; i < size; i++) {
        if(items[i].key == NULL) {
            continue;
        }

        // Pokud je znak v tabulce globální proměnná
        if((items[i].key)[0] == '_' &&(items[i].key)[1] == '_') {
            g_glob_var_def(items[i].key);
        }
    }
}

/**
 * @brief Definuje všechny lokální proměnné uvnitř funkce včetně iterátorů for cyklu
 * @param symtable Tabulka symbolů
 * @param prefix Název funkce / getteru / setteru, ve které je proměnná definována
 */
void g_def_local_vars(ht_table_t *symtable, char *prefix) {
    size_t size = symtable->size;
    ht_item_t* items = symtable->items;

    // Projdeme všechny položky tabulky symbolů
    for(size_t i = 0; i < size; i++) {
        if(items[i].key != NULL) {
            char *item_name = items[i].key;
            bool generate = false;
            int char_idx = 0;
            int prefix_len = strlen(prefix);
            int item_len = strlen(item_name);

            // Pokud klíč obsahuje korektní prefix současného bloku nebo podbloku, definujeme tuto proměnnou
            while(!generate) {
                if(char_idx >= item_len) {
                    break;
                }

                // Pokud jsme porovnali celý prefix
                if(char_idx >= prefix_len) {
                    if(item_name[char_idx] == '$') {
                        generate = true;
                    }
                    else{
                        break;
                    }
                }
                
                if(item_name[char_idx] != prefix[char_idx]) {
                    break;
                }

                char_idx++;
            } 
            
            if(generate){
                g_loc_var_def(item_name);            
            }
        }
    }
}


/***************************************************** 
*         pomocné funkce pro práci s řetězci         *
*****************************************************/

/**
 * @brief Převede běžný string na string typu IFJcode25
 * @param string Řetězec k převedení do ifj code 25 formy
 */
char* convert_to_g_string(char* string) {
    size_t str_size = DEF_STRING_SIZE;
    char* g_string = malloc(str_size);

    if(g_string == NULL) {
        return NULL;
    }

    // String procházíme znak po znaku
    size_t g_str_idx = 0;
    for(int i = 0; string[i] != '\0'; i++) {
        // Pokud je třeba alokovat více paměti
        if(str_size >= g_str_idx - 5) { // Potřebujeme místo pro \xxx a \0
            char* g_string_new;
            g_string_new = realloc(g_string, str_size + DEF_STRING_SIZE);

            if(g_string_new == NULL) {
                free(g_string);
                return NULL;
            }

            g_string = g_string_new;
        }

        // Pokud je přečtený znak escape sekvence, nahradíme ji posloupností \xxx
        if((string[i] >= 0 && string[i] <= 32) ||
            string[i] == 35 || string[i] == 92) {
            
            g_string[g_str_idx] = '\\';
            g_str_idx++;

            char escape_seq[10];
            snprintf(escape_seq, 9, "%d", (int)string[i]);
            
            // Počet nul podel ascii hodnoty escape sekvence
            if(string[i] < 10) {
                g_string[g_str_idx] = '0';
                g_string[g_str_idx + 1] = '0';
                g_string[g_str_idx + 2] = escape_seq[0];
            }
            else if(string[i] < 100) {
                g_string[g_str_idx] = '0';
                g_string[g_str_idx + 1] = escape_seq[0];
                g_string[g_str_idx + 2] = escape_seq[1];
            }
            else {
                g_string[g_str_idx] = escape_seq[0];
                g_string[g_str_idx + 1] = escape_seq[1];
                g_string[g_str_idx + 2] = escape_seq[2];
            }
            g_str_idx += 2;

        }
        else{
            g_string[g_str_idx] = string[i];
        }

        g_str_idx++;
    }

    g_string[g_str_idx] = '\0';
    return g_string;
}

/***************************************************** 
*             definice vestavěných funkcí            *
*****************************************************/

/**
 * @brief Vygeneruje definice všech vestavěných funkcí
 */
void g_generate_built_in_funs() {
    g_ifj_write_def();
    g_ifj_read_str_def();
    g_ifj_read_num_def();
    g_ifj_floor_def();
    g_ifj_str_def();
    g_ifj_length_def();
    g_ifj_ord_def();
    g_ifj_chr_def();
    g_ifj_strcmp_def();
    g_ifj_substring_def();
}

/**
 * @brief Vygeneruje definici vestavěné funkce Ifj.write
 */
void g_ifj_write_def() {
    g_generate("LABEL", 1, " Ifj?write*1");
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);

    g_generate("DEFVAR", 1, _BUILT_IN_FUN_ARG1);
    g_generate("POPS", 1, _BUILT_IN_FUN_ARG1);

    // Provedeme kontrolu, jeslti argument není celočíselná hodnota uložená ve float
    g_generate("TYPE", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG1);
    g_generate("JUMPIFEQ", 3, " $$$lab_write_float", _VAR_TYPE_1, " string@float");
    g_generate("JUMP", 1, " $$$lab_write_end");

    g_generate("LABEL", 1, " $$$lab_write_float");
    g_generate("ISINT", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG1);
    g_generate("JUMPIFNEQ", 3, " $$$lab_write_end", _VAR_TYPE_1, _B_TRUE);
    g_generate("FLOAT2INT", 2, _BUILT_IN_FUN_ARG1, _BUILT_IN_FUN_ARG1);

    g_generate("LABEL", 1, " $$$lab_write_end");
    g_generate("WRITE", 1, _BUILT_IN_FUN_ARG1);

    g_generate("PUSHS", 1, _N_NIL);
    g_generate("POPFRAME", 0);
    g_generate("RETURN", 0);
}

/**
 * @brief Vygeneruje definici vestavěné funkce Ifj.read_string
 */
void g_ifj_read_str_def() {
    g_generate("LABEL", 1, " Ifj?read_str*0");
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);

    g_generate("READ", 2, _AUX0, " string");

    g_generate("PUSHS", 1, _AUX0);
    g_generate("POPFRAME", 0);
    g_generate("RETURN", 0);
}

/**
 * @brief Vygeneruje definici vestavěné funkce Ifj.read_num
 */
void g_ifj_read_num_def() {
    g_generate("LABEL", 1, " Ifj?read_num*0");
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);

    g_generate("READ", 2, _AUX0, " float");

    g_generate("PUSHS", 1, _AUX0);
    g_generate("POPFRAME", 0);
    g_generate("RETURN", 0);
}

/**
 * @brief Vygeneruje definici vestavěné funkce Ifj.floor
 */
void g_ifj_floor_def() {
    g_generate("LABEL", 1, " Ifj?floor*1");
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);

    g_generate("DEFVAR", 1, _BUILT_IN_FUN_ARG1);
    g_generate("POPS", 1, _BUILT_IN_FUN_ARG1);

    // Kontrola argumentu - musí být float
    g_generate("TYPE", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG1);
    g_generate("JUMPIFEQ", 3, " $$$lab_floor_int", _VAR_TYPE_1, " string@int");
    g_generate("JUMPIFNEQ", 3, " $$lab_fun_param_err", _VAR_TYPE_1, " string@float");

    g_generate("FLOAT2INT", 2, _AUX0, _BUILT_IN_FUN_ARG1);
    g_generate("PUSHS", 1, _AUX0);
    g_generate("JUMP", 1, " $$$lab_floor_end");

    g_generate("LABEL", 1, " $$$lab_floor_int");
    g_generate("PUSHS", 1, _BUILT_IN_FUN_ARG1);

    g_generate("LABEL", 1, " $$$lab_floor_end");
    g_generate("POPFRAME", 0);
    g_generate("RETURN", 0);
}

/**
 * @brief Vygeneruje definici vestavěné funkce Ifj.str
 */
void g_ifj_str_def() {
    g_generate("LABEL", 1, " Ifj?str*1");
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);
    g_generate("DEFVAR", 1, _BUILT_IN_FUN_ARG1);

    g_duplicate_stack_top();

    // Konverze argumentu podle jeho typu
    g_generate("TYPES", 0);
    g_generate("POPS", 1, _VAR_TYPE_1);
    g_generate("JUMPIFEQ", 3, " $$$lab_ifj_str_end", _VAR_TYPE_1, " string@string");
    g_generate("JUMPIFEQ", 3, " $$$lab_ifj_str_int", _VAR_TYPE_1, " string@int");
    g_generate("JUMPIFEQ", 3, " $$$lab_ifj_str_float", _VAR_TYPE_1, " string@float");
    g_generate("JUMPIFEQ", 3, " $$$lab_ifj_str_bool", _VAR_TYPE_1, " string@bool");

    // Pokud je typu nil
    g_generate("PUSHS", 1, " string@null");
    g_generate("JUMP", 1, " $$$lab_ifj_str_end");

    // Pokud je typu int
    g_generate("LABEL", 1, " $$$lab_ifj_str_int");
    g_generate("INT2STRS", 0);
    g_generate("JUMP", 1, " $$$lab_ifj_str_end");

    // Pokud je typu float
    g_generate("LABEL", 1, " $$$lab_ifj_str_float");
    g_generate("POPS", 1, _BUILT_IN_FUN_ARG1);
    g_generate("ISINT", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG1);
    g_generate("JUMPIFNEQ", 3, " $$$lab_str_float_float", _VAR_TYPE_1, _B_TRUE);
    // Pokud je float hodnota celočíselná, převedeme ji
    g_generate("FLOAT2INT", 2, _BUILT_IN_FUN_ARG1, _BUILT_IN_FUN_ARG1);
    g_generate("PUSHS", 1, _BUILT_IN_FUN_ARG1);
    g_generate("JUMP", 1, " $$$lab_ifj_str_int");

    g_generate("LABEL", 1, " $$$lab_str_float_float");
    g_generate("PUSHS", 1, _BUILT_IN_FUN_ARG1);
    g_generate("FLOAT2STRS", 0);
    g_generate("JUMP", 1, " $$$lab_ifj_str_end");

    // Pokud je typu bool
    g_generate("LABEL", 1, " $$$lab_ifj_str_bool");
    g_generate("PUSHS", 1, _B_FALSE);
    g_generate("JUMPIFEQS", 1, " $$$lab_ifj_str_bool_false");
    // Pokud je typu bool hodnoty true
    g_generate("PUSHS", 1, " string@true");
    g_generate("JUMP", 1, " $$$lab_ifj_str_end");
    // Pokud je typu bool hodnoty false
    g_generate("LABEL", 1, " $$$lab_ifj_str_bool_false");
    g_generate("PUSHS", 1, " string@false");

    // Konec
    g_generate("LABEL", 1, " $$$lab_ifj_str_end");
    g_generate("POPFRAME", 0);
    g_generate("RETURN", 0);
}

/**
 * @brief Vygeneruje definici vestavěné funkce Ifj.length
 */
void g_ifj_length_def() {
    g_generate("LABEL", 1, " Ifj?length*1");
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);

    g_generate("DEFVAR", 1, _BUILT_IN_FUN_ARG1);
    g_generate("POPS", 1, _BUILT_IN_FUN_ARG1);

    // Kontrola argumentu - jestli je string
    g_generate("TYPE", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG1);
    g_generate("JUMPIFNEQ", 3, " $$lab_fun_param_err", _VAR_TYPE_1, " string@string");

    // Strlen
    g_generate("STRLEN", 2, _AUX0, _BUILT_IN_FUN_ARG1);

    // Výsledek
    g_generate("PUSHS", 1, _AUX0);
    g_generate("POPFRAME", 0);
    g_generate("RETURN", 0);
}

/**
 * @brief Vygeneruje definici vestavěné funkce Ifj.ord
 */
void g_ifj_ord_def() {
    g_generate("LABEL", 1, " Ifj?ord*2");
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);

    g_generate("DEFVAR", 1, _BUILT_IN_FUN_ARG1);
    g_generate("POPS", 1, _BUILT_IN_FUN_ARG1);
    g_generate("DEFVAR", 1, _BUILT_IN_FUN_ARG2);
    g_generate("POPS", 1, _BUILT_IN_FUN_ARG2);

    // Kontrola argumentu 1 - jestli je string
    g_generate("TYPE", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG1);
    g_generate("JUMPIFNEQ", 3, " $$lab_fun_param_err", _VAR_TYPE_1, " string@string");
    g_generate("JUMPIFEQ", 3, " $$$lab_ord_fail", _BUILT_IN_FUN_ARG1, " string@");

    // Kontrola argumentu 2 - jeslti je int
    g_generate("TYPE", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG2);
    g_generate("JUMPIFEQ", 3, " $$$lab_ord_succ", _VAR_TYPE_1, " string@int");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_1, " string@float");

    g_generate("ISINT", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG2);
    g_generate("JUMPIFEQ", 3, " $$lab_err", _VAR_TYPE_1, _B_FALSE); // Pokud nelze převést na int, err
    g_generate("FLOAT2INT", 2, _BUILT_IN_FUN_ARG2, _BUILT_IN_FUN_ARG2);

    g_generate("LABEL", 1, " $$$lab_ord_succ");
    g_generate("LT", 3, _VAR_TYPE_1, _BUILT_IN_FUN_ARG2, " int@0");
    g_generate("JUMPIFEQ", 3, " $$$lab_ord_fail", _VAR_TYPE_1, _B_TRUE);

    g_generate("STRLEN", 2, _AUX0, _BUILT_IN_FUN_ARG1);
    g_generate("SUB", 3, _AUX0, _AUX0, " int@1");
    g_generate("GT", 3, _VAR_TYPE_1, _BUILT_IN_FUN_ARG2, _AUX0);
    g_generate("JUMPIFEQ", 3, " $$$lab_ord_fail", _VAR_TYPE_1, _B_TRUE);

    g_generate("STRI2INT", 3, _AUX0, _BUILT_IN_FUN_ARG1, _BUILT_IN_FUN_ARG2);
    g_generate("JUMP", 1, " $$$lab_ord_end");

    g_generate("LABEL", 1, " $$$lab_ord_fail");
    g_generate("MOVE", 2, _AUX0, " int@0");

    // Vysledok
    g_generate("LABEL", 1, " $$$lab_ord_end");
    g_generate("PUSHS", 1, _AUX0);
    g_generate("POPFRAME", 0);
    g_generate("RETURN", 0);
}

/**
 * @brief Vygeneruje definici vestavěné funkce Ifj.chr
 */
void g_ifj_chr_def() {
    g_generate("LABEL", 1, " Ifj?chr*1");
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);

    g_generate("DEFVAR", 1, _BUILT_IN_FUN_ARG1);
    g_generate("POPS", 1, _BUILT_IN_FUN_ARG1);

    // Kontrola argumentu 1 - jestli je int
    g_generate("TYPE", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG1);
    g_generate("JUMPIFEQ", 3, " $$$lab_chr_succ", _VAR_TYPE_1, " string@int");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_1, " string@float");

    g_generate("ISINT", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG1);
    g_generate("JUMPIFEQ", 3, " $$lab_err", _VAR_TYPE_1, _B_FALSE); // Pokud nelze převést na int, err
    g_generate("FLOAT2INT", 2, _BUILT_IN_FUN_ARG1, _BUILT_IN_FUN_ARG1);

    g_generate("LABEL", 1, " $$$lab_chr_succ");
    g_generate("INT2CHAR", 2, _AUX0, _BUILT_IN_FUN_ARG1);

    // Výsledek
    g_generate("PUSHS", 1, _AUX0);
    g_generate("POPFRAME", 0);
    g_generate("RETURN", 0);
}

/**
 * @brief Vygeneruje definici vestavěné funkce Ifj.strcmp
 */
void g_ifj_strcmp_def() {
    g_generate("LABEL", 1, " Ifj?strcmp*2");
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);

    g_generate("DEFVAR", 1, _BUILT_IN_FUN_ARG1);
    g_generate("POPS", 1, _BUILT_IN_FUN_ARG1);
    g_generate("DEFVAR", 1, _BUILT_IN_FUN_ARG2);
    g_generate("POPS", 1, _BUILT_IN_FUN_ARG2);

    // Kontrola argumentu 1 - jestli je string
    g_generate("TYPE", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG1);
    g_generate("JUMPIFNEQ", 3, " $$lab_fun_param_err", _VAR_TYPE_1, " string@string");

    // Kontrola argumentu 2 - jestli je string
    g_generate("TYPE", 2, _VAR_TYPE_2, _BUILT_IN_FUN_ARG2);
    g_generate("JUMPIFNEQ", 3, " $$lab_fun_param_err", _VAR_TYPE_2, " string@string");

    g_generate("LT", 3, _VAR_TYPE_1, _BUILT_IN_FUN_ARG1, _BUILT_IN_FUN_ARG2);
    g_generate("JUMPIFEQ", 3, " $$$lab_strcmp_lt", _VAR_TYPE_1, _B_TRUE);

    g_generate("GT", 3, _VAR_TYPE_1, _BUILT_IN_FUN_ARG1, _BUILT_IN_FUN_ARG2);
    g_generate("JUMPIFEQ", 3, " $$$lab_strcmp_gt", _VAR_TYPE_1, _B_TRUE);

    g_generate("PUSHS", 1, " int@0");
    g_generate("JUMP", 1, " $$$lab_strcmp_end");

    g_generate("LABEL", 1, " $$$lab_strcmp_lt");
    g_generate("PUSHS", 1, " int@-1");
    g_generate("JUMP", 1, " $$$lab_strcmp_end");

    g_generate("LABEL", 1, " $$$lab_strcmp_gt");
    g_generate("PUSHS", 1, " int@1");

    // Vysledok
    g_generate("LABEL", 1, " $$$lab_strcmp_end");
    g_generate("POPFRAME", 0);
    g_generate("RETURN", 0);
}

/**
 * @brief Vygeneruje definici vestavěné funkce Ifj.substring
 */
void g_ifj_substring_def() {
    g_generate("LABEL", 1, " Ifj?substring*3");
    g_generate("CREATEFRAME", 0);
    g_generate("PUSHFRAME", 0);

    g_generate("DEFVAR", 1, _BUILT_IN_FUN_ARG1);
    g_generate("POPS", 1, _BUILT_IN_FUN_ARG1);
    g_generate("DEFVAR", 1, _BUILT_IN_FUN_ARG2);
    g_generate("POPS", 1, _BUILT_IN_FUN_ARG2);
    g_generate("DEFVAR", 1, _BUILT_IN_FUN_ARG3);
    g_generate("POPS", 1, _BUILT_IN_FUN_ARG3);

    // Kontrola argumentu 1 - jestli je string
    g_generate("TYPE", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG1);
    g_generate("JUMPIFNEQ", 3, " $$lab_fun_param_err", _VAR_TYPE_1, " string@string");

    // Kontrola argumentu 2 - jestli je int
    g_generate("TYPE", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG2);
    g_generate("JUMPIFEQ", 3, " $$$lab_substring_check_arg_3", _VAR_TYPE_1, " string@int");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_1, " string@float");

    g_generate("ISINT", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG2);
    g_generate("JUMPIFEQ", 3, " $$lab_err", _VAR_TYPE_1, _B_FALSE); // Pokud nelze převést na int, err
    g_generate("FLOAT2INT", 2, _BUILT_IN_FUN_ARG2, _BUILT_IN_FUN_ARG2);

    // Kontrola argumentu 3 - jetli je int
    g_generate("LABEL", 1, " $$$lab_substring_check_arg_3");
    g_generate("TYPE", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG3);
    g_generate("JUMPIFEQ", 3, " $$$lab_substring_check_index", _VAR_TYPE_1, " string@int");
    g_generate("JUMPIFNEQ", 3, " $$lab_err", _VAR_TYPE_1, " string@float");

    g_generate("ISINT", 2, _VAR_TYPE_1, _BUILT_IN_FUN_ARG3);
    g_generate("JUMPIFEQ", 3, " $$lab_err", _VAR_TYPE_1, _B_FALSE); // Pokud nelze převést na int, err
    g_generate("FLOAT2INT", 2, _BUILT_IN_FUN_ARG3, _BUILT_IN_FUN_ARG3);

    // Kontrola indexů arg2 a arg3
    g_generate("LABEL", 1, " $$$lab_substring_check_index");
    g_generate("LT", 3, _VAR_TYPE_1, _BUILT_IN_FUN_ARG2, " int@0");
    g_generate("JUMPIFEQ", 3, " $$$lab_substring_fail", _VAR_TYPE_1, _B_TRUE); // arg 2 < 0
    g_generate("LT", 3, _VAR_TYPE_1, _BUILT_IN_FUN_ARG3, " int@0");
    g_generate("JUMPIFEQ", 3, " $$$lab_substring_fail", _VAR_TYPE_1, _B_TRUE); // arg 3 < 0
    g_generate("GT", 3, _VAR_TYPE_1, _BUILT_IN_FUN_ARG2, _BUILT_IN_FUN_ARG3);
    g_generate("JUMPIFEQ", 3, " $$$lab_substring_fail", _VAR_TYPE_1, _B_TRUE); // arg2 > arg3

    g_generate("STRLEN", 2, _AUX0, _BUILT_IN_FUN_ARG1);
    g_generate("GT", 3, _VAR_TYPE_1, _BUILT_IN_FUN_ARG3, _AUX0);
    g_generate("JUMPIFEQ", 3, " $$$lab_substring_fail", _VAR_TYPE_1, _B_TRUE); // arg3 > strlen(arg1)

    g_generate("SUB", 3, _AUX0, _AUX0, " int@1");
    g_generate("GT", 3, _VAR_TYPE_1, _BUILT_IN_FUN_ARG2, _AUX0);
    g_generate("JUMPIFEQ", 3, " $$$lab_substring_fail", _VAR_TYPE_1, _B_TRUE); // arg2 >= strlen(arg1)

    // Kontrola je v pořádku, generace substringu
    g_generate("MOVE", 2, _AUX0, _STRING);
    g_generate("LABEL", 1, " $$$lab_substring_concat");

    g_generate("JUMPIFEQ", 3, " $$$lab_substring_end", _BUILT_IN_FUN_ARG2, _BUILT_IN_FUN_ARG3);
    g_generate("STRI2INT", 3, _AUX1,_BUILT_IN_FUN_ARG1, _BUILT_IN_FUN_ARG2);
    g_generate("INT2CHAR", 2, _AUX1, _AUX1);
    g_generate("CONCAT", 3, _AUX0, _AUX0, _AUX1);
    g_generate("ADD", 3, _BUILT_IN_FUN_ARG2, _BUILT_IN_FUN_ARG2, " int@1");
    g_generate("JUMP", 1, " $$$lab_substring_concat");

    // Chyba ve velikosti arg2 a arg3 vede na null
    g_generate("LABEL", 1, " $$$lab_substring_fail");
    g_generate("MOVE", 2, _AUX0, _N_NIL);

    // Vysledok
    g_generate("LABEL", 1, " $$$lab_substring_end");
    g_generate("PUSHS", 1, _AUX0);
    g_generate("POPFRAME", 0);
    g_generate("RETURN", 0);
}