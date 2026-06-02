/*
 * test_ast.c - Automatické testy pro AST
 * Autor: GitHub Copilot
 * IFJ 2025
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "ast.h"
#include "scanner.h"

// Počítadlo úspěšných/neúspěšných testů
static int tests_passed = 0;
static int tests_failed = 0;

// Makro pro kontrolu testů
#define TEST(name) printf("\n=== Test: %s ===\n", name)
#define ASSERT(condition, message) \
    do { \
        if (condition) { \
            printf("  ✓ %s\n", message); \
            tests_passed++; \
        } else { \
            printf("  ✗ %s\n", message); \
            tests_failed++; \
        } \
    } while(0)

// ============================================================================
// TESTY ast_node_create
// ============================================================================

void test_node_create_without_parent() {
    TEST("Vytvoření uzlu bez rodiče");
    
    ast_node_t* node = ast_node_create(NULL);
    ASSERT(node != NULL, "Uzel byl vytvořen");
    ASSERT(node->parent == NULL, "Rodič je NULL");
    
    free(node);
}

void test_node_create_with_parent() {
    TEST("Vytvoření uzlu s rodičem");
    
    ast_node_t* parent = ast_node_create(NULL);
    ASSERT(parent != NULL, "Rodičovský uzel byl vytvořen");
    
    ast_node_t* child = ast_node_create(parent);
    ASSERT(child != NULL, "Potomek byl vytvořen");
    ASSERT(child->parent == parent, "Potomek má správného rodiče");
    
    free(child);
    free(parent);
}

// ============================================================================
// TESTY ast_tree_dispose - literály
// ============================================================================

void test_dispose_literal_int() {
    TEST("Dispose literálu - celé číslo");
    
    ast_node_t* node = ast_node_create(NULL);
    ASSERT(node != NULL, "Uzel vytvořen");
    
    node->type = AST_LITERAL_INT;
    node->int_value = 42;
    
    ast_tree_dispose(node);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_literal_float() {
    TEST("Dispose literálu - desetinné číslo");
    
    ast_node_t* node = ast_node_create(NULL);
    ASSERT(node != NULL, "Uzel vytvořen");
    
    node->type = AST_LITERAL_FLOAT;
    node->float_value = 3.14;
    
    ast_tree_dispose(node);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_literal_null() {
    TEST("Dispose literálu - null");
    
    ast_node_t* node = ast_node_create(NULL);
    ASSERT(node != NULL, "Uzel vytvořen");
    
    node->type = AST_LITERAL_NULL;
    
    ast_tree_dispose(node);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_literal_string() {
    TEST("Dispose literálu - řetězec");
    
    ast_node_t* node = ast_node_create(NULL);
    ASSERT(node != NULL, "Uzel vytvořen");
    
    node->type = AST_LITERAL_STRING;
    node->string_value = strdup("hello world");
    ASSERT(node->string_value != NULL, "Řetězec byl zkopírován");
    
    ast_tree_dispose(node);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_identifier() {
    TEST("Dispose identifikátoru");
    
    ast_node_t* node = ast_node_create(NULL);
    ASSERT(node != NULL, "Uzel vytvořen");
    
    node->type = AST_IDENTIFIER;
    node->identif_name = strdup("variable_name");
    ASSERT(node->identif_name != NULL, "Název identifikátoru zkopírován");
    
    ast_tree_dispose(node);
    ASSERT(true, "Dispose proběhl bez pádu");
}

// ============================================================================
// TESTY ast_tree_dispose - deklarace
// ============================================================================

void test_dispose_func_decl() {
    TEST("Dispose deklarace funkce");
    
    ast_node_t* func = ast_node_create(NULL);
    ASSERT(func != NULL, "Funkční uzel vytvořen");
    func->type = AST_FUNC_DECL;
    func->fun_name = strdup("factorial");
    ASSERT(func->fun_name != NULL, "Název funkce zkopírován");
    func->fun_params = NULL;  // Bez parametrů
    
    ast_node_t* body = ast_node_create(func);
    ASSERT(body != NULL, "Tělo funkce vytvořeno");
    body->type = AST_RETURN_STMT;
    body->return_expr = NULL;
    
    func->fun_body = body;
    
    ast_tree_dispose(func);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_getter_decl() {
    TEST("Dispose deklarace getteru");
    
    ast_node_t* getter = ast_node_create(NULL);
    ASSERT(getter != NULL, "Getter uzel vytvořen");
    getter->type = AST_GETTER_DECL;
    getter->getter_name = strdup("name");
    ASSERT(getter->getter_name != NULL, "Název getteru zkopírován");
    
    ast_node_t* body = ast_node_create(getter);
    ASSERT(body != NULL, "Tělo getteru vytvořeno");
    body->type = AST_LITERAL_STRING;
    body->string_value = strdup("John");
    
    getter->getter_body = body;
    
    ast_tree_dispose(getter);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_setter_decl() {
    TEST("Dispose deklarace setteru");
    
    ast_node_t* setter = ast_node_create(NULL);
    ASSERT(setter != NULL, "Setter uzel vytvořen");
    setter->type = AST_SETTER_DECL;
    setter->setter_name = strdup("name");
    setter->setter_param_name = strdup("value");
    ASSERT(setter->setter_name != NULL, "Název setteru zkopírován");
    
    ast_node_t* body = ast_node_create(setter);
    ASSERT(body != NULL, "Tělo setteru vytvořeno");
    body->type = AST_LITERAL_NULL;
    
    setter->setter_body = body;
    
    ast_tree_dispose(setter);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_var_decl_with_init() {
    TEST("Dispose deklarace proměnné s inicializací");
    
    ast_node_t* var = ast_node_create(NULL);
    ASSERT(var != NULL, "Proměnná vytvořena");
    var->type = AST_VAR_DECL;
    var->var_name = strdup("x");
    ASSERT(var->var_name != NULL, "Název proměnné zkopírován");
    
    ast_node_t* init = ast_node_create(var);
    ASSERT(init != NULL, "Inicializace vytvořena");
    init->type = AST_LITERAL_INT;
    init->int_value = 42;
    
    var->var_init_value = init;
    
    ast_tree_dispose(var);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_var_decl_without_init() {
    TEST("Dispose deklarace proměnné bez inicializace");
    
    ast_node_t* var = ast_node_create(NULL);
    ASSERT(var != NULL, "Proměnná vytvořena");
    var->type = AST_VAR_DECL;
    var->var_name = strdup("y");
    var->var_init_value = NULL;
    ASSERT(var->var_name != NULL, "Název proměnné zkopírován");
    
    ast_tree_dispose(var);
    ASSERT(true, "Dispose proběhl bez pádu");
}

// ============================================================================
// TESTY ast_tree_dispose - příkazy
// ============================================================================

void test_dispose_if_stmt_with_else() {
    TEST("Dispose if příkazu s else větví");
    
    ast_node_t* if_stmt = ast_node_create(NULL);
    ASSERT(if_stmt != NULL, "If uzel vytvořen");
    if_stmt->type = AST_IF_STMT;
    
    ast_node_t* cond = ast_node_create(if_stmt);
    cond->type = AST_LITERAL_INT;
    cond->int_value = 1;
    if_stmt->if_condition = cond;
    
    ast_node_t* then_branch = ast_node_create(if_stmt);
    then_branch->type = AST_RETURN_STMT;
    then_branch->return_expr = NULL;
    if_stmt->if_then_branch = then_branch;
    
    ast_node_t* else_branch = ast_node_create(if_stmt);
    else_branch->type = AST_RETURN_STMT;
    else_branch->return_expr = NULL;
    if_stmt->if_else_branch = else_branch;
    
    ast_tree_dispose(if_stmt);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_if_stmt_without_else() {
    TEST("Dispose if příkazu bez else větve");
    
    ast_node_t* if_stmt = ast_node_create(NULL);
    ASSERT(if_stmt != NULL, "If uzel vytvořen");
    if_stmt->type = AST_IF_STMT;
    
    ast_node_t* cond = ast_node_create(if_stmt);
    cond->type = AST_LITERAL_INT;
    cond->int_value = 1;
    if_stmt->if_condition = cond;
    
    ast_node_t* then_branch = ast_node_create(if_stmt);
    then_branch->type = AST_LITERAL_NULL;
    if_stmt->if_then_branch = then_branch;
    
    if_stmt->if_else_branch = NULL;
    
    ast_tree_dispose(if_stmt);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_while_stmt() {
    TEST("Dispose while cyklu");
    
    ast_node_t* while_stmt = ast_node_create(NULL);
    ASSERT(while_stmt != NULL, "While uzel vytvořen");
    while_stmt->type = AST_WHILE_STMT;
    
    ast_node_t* cond = ast_node_create(while_stmt);
    cond->type = AST_LITERAL_INT;
    cond->int_value = 1;
    while_stmt->while_condition = cond;
    
    ast_node_t* body = ast_node_create(while_stmt);
    body->type = AST_BREAK_STMT;
    body->break_expr = NULL;
    while_stmt->while_body = body;
    
    ast_tree_dispose(while_stmt);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_for_stmt() {
    TEST("Dispose for cyklu");
    
    ast_node_t* for_stmt = ast_node_create(NULL);
    ASSERT(for_stmt != NULL, "For uzel vytvořen");
    for_stmt->type = AST_FOR_STMT;
    
    for_stmt->for_iterator_name = strdup("i");
    
    ast_node_t* range = ast_node_create(for_stmt);
    range->type = AST_LITERAL_INT;
    range->int_value = 10;
    for_stmt->for_range_expr = range;
    
    ast_node_t* body = ast_node_create(for_stmt);
    body->type = AST_CONTINUE_STMT;
    body->continue_expr = NULL;
    for_stmt->for_body = body;
    
    ast_tree_dispose(for_stmt);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_return_stmt_with_expr() {
    TEST("Dispose return příkazu s výrazem");
    
    ast_node_t* ret = ast_node_create(NULL);
    ASSERT(ret != NULL, "Return uzel vytvořen");
    ret->type = AST_RETURN_STMT;
    
    ast_node_t* expr = ast_node_create(ret);
    expr->type = AST_LITERAL_INT;
    expr->int_value = 42;
    ret->return_expr = expr;
    
    ast_tree_dispose(ret);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_return_stmt_without_expr() {
    TEST("Dispose return příkazu bez výrazu");
    
    ast_node_t* ret = ast_node_create(NULL);
    ASSERT(ret != NULL, "Return uzel vytvořen");
    ret->type = AST_RETURN_STMT;
    ret->return_expr = NULL;
    
    ast_tree_dispose(ret);
    ASSERT(true, "Dispose proběhl bez pádu");
}

// ============================================================================
// TESTY ast_tree_dispose - výrazy
// ============================================================================

void test_dispose_binary_op() {
    TEST("Dispose binární operace");
    
    ast_node_t* binop = ast_node_create(NULL);
    ASSERT(binop != NULL, "Binární operace vytvořena");
    binop->type = AST_BINARY_OP;
    binop->bop_type = OP_ADD;
    
    ast_node_t* left = ast_node_create(binop);
    left->type = AST_LITERAL_INT;
    left->int_value = 1;
    binop->bop_left = left;
    
    ast_node_t* right = ast_node_create(binop);
    right->type = AST_LITERAL_INT;
    right->int_value = 2;
    binop->bop_right = right;
    
    ast_tree_dispose(binop);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_unary_op() {
    TEST("Dispose unární operace");
    
    ast_node_t* unop = ast_node_create(NULL);
    ASSERT(unop != NULL, "Unární operace vytvořena");
    unop->type = AST_UNARY_OP;
    unop->uop_type = UNARY_MINUS;
    
    ast_node_t* operand = ast_node_create(unop);
    operand->type = AST_LITERAL_INT;
    operand->int_value = 5;
    unop->uop_operand = operand;
    
    ast_tree_dispose(unop);
    ASSERT(true, "Dispose proběhl bez pádu");
}

/* test_dispose_ternary_op removed: AST_TERNARY_OP is not defined in this AST */

void test_dispose_call_expr() {
    TEST("Dispose volání funkce");
    
    ast_node_t* call = ast_node_create(NULL);
    ASSERT(call != NULL, "Volání funkce vytvořeno");
    call->type = AST_CALL_EXPR;
    call->funcall_name = strdup("print");
    call->funcall_args = NULL;  // Bez argumentů
    
    ast_tree_dispose(call);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_type_check() {
    TEST("Dispose kontroly typu");
    
    ast_node_t* typecheck = ast_node_create(NULL);
    ASSERT(typecheck != NULL, "Kontrola typu vytvořena");
    typecheck->type = AST_TYPE_CHECK;
    typecheck->type_test = TYPE_NUM;
    
    ast_node_t* expr = ast_node_create(typecheck);
    expr->type = AST_IDENTIFIER;
    expr->identif_name = strdup("x");
    typecheck->type_checked_expr = expr;
    
    ast_tree_dispose(typecheck);
    ASSERT(true, "Dispose proběhl bez pádu");
}

// ============================================================================
// TESTY ast_tree_dispose - složitější stromy
// ============================================================================

void test_dispose_nested_binary_ops() {
    TEST("Dispose vnořených binárních operací");
    
    ast_node_t* mul = ast_node_create(NULL);
    ASSERT(mul != NULL, "Kořenová operace vytvořena");
    mul->type = AST_BINARY_OP;
    mul->bop_type = OP_MUL;
    
    ast_node_t* add = ast_node_create(mul);
    add->type = AST_BINARY_OP;
    add->bop_type = OP_ADD;
    
    ast_node_t* one = ast_node_create(add);
    one->type = AST_LITERAL_INT;
    one->int_value = 1;
    add->bop_left = one;
    
    ast_node_t* two = ast_node_create(add);
    two->type = AST_LITERAL_INT;
    two->int_value = 2;
    add->bop_right = two;
    
    mul->bop_left = add;
    
    ast_node_t* three = ast_node_create(mul);
    three->type = AST_LITERAL_INT;
    three->int_value = 3;
    mul->bop_right = three;
    
    ast_tree_dispose(mul);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_block_with_statements() {
    TEST("Dispose bloku s příkazy (dyn_ptr_arr_t)");
    
    ast_node_t* block = ast_node_create(NULL);
    ASSERT(block != NULL, "Blok vytvořen");
    block->type = AST_BLOCK;
    
    // Vytvoř dynamické pole pro příkazy
    block->block_statements = dyn_ptr_arr_init();
    ASSERT(block->block_statements != NULL, "Dynamické pole vytvořeno");
    
    // Přidej několik příkazů do bloku
    ast_node_t* stmt1 = ast_node_create(block);
    stmt1->type = AST_LITERAL_INT;
    stmt1->int_value = 1;
    dyn_ptr_arr_add((char*)stmt1, block->block_statements);
    
    ast_node_t* stmt2 = ast_node_create(block);
    stmt2->type = AST_LITERAL_INT;
    stmt2->int_value = 2;
    dyn_ptr_arr_add((char*)stmt2, block->block_statements);
    
    ast_node_t* stmt3 = ast_node_create(block);
    stmt3->type = AST_RETURN_STMT;
    stmt3->return_expr = NULL;
    dyn_ptr_arr_add((char*)stmt3, block->block_statements);
    
    ASSERT(block->block_statements->idx == 3, "Tři příkazy v bloku");
    
    ast_tree_dispose(block);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_func_with_params() {
    TEST("Dispose funkce s parametry (dyn_ptr_arr_t)");
    
    ast_node_t* func = ast_node_create(NULL);
    ASSERT(func != NULL, "Funkce vytvořena");
    func->type = AST_FUNC_DECL;
    func->fun_name = strdup("add");
    ASSERT(func->fun_name != NULL, "Název funkce zkopírován");
    
    // Vytvoř pole parametrů
    func->fun_params = dyn_ptr_arr_init();
    ASSERT(func->fun_params != NULL, "Pole parametrů vytvořeno");
    
    // Přidej parametry (identifikátory)
    ast_node_t* param1 = ast_node_create(func);
    param1->type = AST_IDENTIFIER;
    param1->identif_name = strdup("a");
    dyn_ptr_arr_add((char*)param1, func->fun_params);
    
    ast_node_t* param2 = ast_node_create(func);
    param2->type = AST_IDENTIFIER;
    param2->identif_name = strdup("b");
    dyn_ptr_arr_add((char*)param2, func->fun_params);
    
    ASSERT(func->fun_params->idx == 2, "Dva parametry");
    
    // Tělo funkce
    ast_node_t* body = ast_node_create(func);
    body->type = AST_RETURN_STMT;
    body->return_expr = NULL;
    func->fun_body = body;
    
    ast_tree_dispose(func);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_call_with_args() {
    TEST("Dispose volání funkce s argumenty (dyn_ptr_arr_t)");
    
    ast_node_t* call = ast_node_create(NULL);
    ASSERT(call != NULL, "Volání funkce vytvořeno");
    call->type = AST_CALL_EXPR;
    call->funcall_name = strdup("print");
    ASSERT(call->funcall_name != NULL, "Název funkce zkopírován");
    
    // Vytvoř pole argumentů
    call->funcall_args = dyn_ptr_arr_init();
    ASSERT(call->funcall_args != NULL, "Pole argumentů vytvořeno");
    
    // Přidej argumenty
    ast_node_t* arg1 = ast_node_create(call);
    arg1->type = AST_LITERAL_STRING;
    arg1->string_value = strdup("Hello");
    dyn_ptr_arr_add((char*)arg1, call->funcall_args);
    
    ast_node_t* arg2 = ast_node_create(call);
    arg2->type = AST_LITERAL_INT;
    arg2->int_value = 42;
    dyn_ptr_arr_add((char*)arg2, call->funcall_args);
    
    ASSERT(call->funcall_args->idx == 2, "Dva argumenty");
    
    ast_tree_dispose(call);
    ASSERT(true, "Dispose proběhl bez pádu");
}

void test_dispose_empty_arrays() {
    TEST("Dispose s prázdnými dyn_ptr_arr_t");
    
    // Blok s prázdným polem příkazů
    ast_node_t* block = ast_node_create(NULL);
    block->type = AST_BLOCK;
    block->block_statements = dyn_ptr_arr_init();
    ASSERT(block->block_statements->idx == 0, "Prázdné pole");
    
    ast_tree_dispose(block);
    ASSERT(true, "Dispose prázdného bloku proběhl bez pádu");
}

void test_dispose_null_node() {
    TEST("Dispose NULL uzlu");
    
    ast_tree_dispose(NULL);
    ASSERT(true, "Dispose NULL uzlu proběhl bez pádu");
}

// ============================================================================
// MAIN
// ============================================================================

int main() {
    printf("╔═══════════════════════════════════════╗\n");
    printf("║  AST Testy                            ║\n");
    printf("╚═══════════════════════════════════════╝\n");
    
    // Testy ast_node_create
    test_node_create_without_parent();
    test_node_create_with_parent();
    
    // Testy ast_tree_dispose - literály
    test_dispose_literal_int();
    test_dispose_literal_float();
    test_dispose_literal_null();
    test_dispose_literal_string();
    test_dispose_identifier();
    
    // Testy ast_tree_dispose - deklarace
    test_dispose_func_decl();
    test_dispose_getter_decl();
    test_dispose_setter_decl();
    test_dispose_var_decl_with_init();
    test_dispose_var_decl_without_init();
    
    // Testy ast_tree_dispose - příkazy
    test_dispose_if_stmt_with_else();
    test_dispose_if_stmt_without_else();
    test_dispose_while_stmt();
    test_dispose_for_stmt();
    test_dispose_return_stmt_with_expr();
    test_dispose_return_stmt_without_expr();
    
    // Testy ast_tree_dispose - výrazy
    test_dispose_binary_op();
    test_dispose_unary_op();
    /* test_dispose_ternary_op skipped: AST_TERNARY_OP not defined */
    test_dispose_call_expr();
    test_dispose_type_check();
    
    // Testy složitějších stromů
    test_dispose_nested_binary_ops();
    
    // Testy s dyn_ptr_arr_t
    test_dispose_block_with_statements();
    test_dispose_func_with_params();
    test_dispose_call_with_args();
    test_dispose_empty_arrays();
    
    test_dispose_null_node();
    
    printf("\n╔═══════════════════════════════════════╗\n");
    printf("║  Výsledky testů                       ║\n");
    printf("╠═══════════════════════════════════════╣\n");
    printf("║  ✓ Úspěšné testy: %-3d                ║\n", tests_passed);
    printf("║  ✗ Neúspěšné testy: %-3d              ║\n", tests_failed);
    printf("╚═══════════════════════════════════════╝\n");
    
    if (tests_failed == 0) {
        printf("\n🎉 Všechny testy prošly úspěšně!\n");
        return 0;
    } else {
        printf("\n⚠️  Některé testy selhaly!\n");
        return 1;
    }
}
