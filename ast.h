#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>  // Pro int64_t

// Forward definovane v scanner.h
struct dyn_ptr_arr;

// Typy uzlů AST stromu
typedef enum {
    AST_EMPTY,              // Prázdný node

    // KOŘEN A TĚLO PROGRAMU
    AST_PROGRAM,            // Celý program (kořen AST)
    AST_CLASS_BODY,         // Tělo třídy Program { ... }

    // DEKLARACE
    AST_FUNC_DECL,          // Deklarace funkce: static foo(...) { ... }
    AST_GETTER_DECL,        // Getter: static name { ... }
    AST_SETTER_DECL,        // Setter: static name = (value) { ... }
    AST_VAR_DECL,           // Deklarace proměnné: var x = 5

    // PŘÍKAZY (STATEMENTS)
    AST_BLOCK,              // Blok kódu: { ... }
    AST_IF_STMT,            // If statement: if (cond) { ... } else { ... }
    AST_WHILE_STMT,         // While loop: while (cond) { ... }
    AST_FOR_STMT,           // For loop: for (...) { ... }
    AST_RETURN_STMT,        // Return: return expr
    AST_BREAK_STMT,         // Break: break expr
    AST_CONTINUE_STMT,      // Continue: continue expr
    AST_EXPR_STMT,          // Výrazový příkaz (volání funkce samostatně)

    // VÝRAZY (EXPRESSIONS)
    AST_BINARY_OP,          // Binární operace: +, -, *, /, ==, !=, <, >, <=, >=, =
    AST_UNARY_OP,           // Unární operace: -, !
    AST_CALL_EXPR,          // Volání funkce: foo(...) nebo Ifj.length(str)
    AST_TYPE_CHECK,         // Kontrola typu: x is String/Num/Null

    // LITERÁLY A IDENTIFIKÁTORY
    AST_LITERAL_INT,        // Celé číslo: 18
    AST_LITERAL_FLOAT,      // Desetinné číslo: 3.14
    AST_LITERAL_STRING,     // Řetězec: "hello world"
    AST_LITERAL_NULL,       // null
    AST_IDENTIFIER,         // Identifikátor: název proměnné/funkce
    AST_GLOB_IDENTIFIER,    // Globální proměnná

    AST_GENERATE_BREAKPOINT
} ast_node_type_t;

// Binární operátory
typedef enum {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_EQ,
    OP_NEQ,
    OP_LT,
    OP_GT,
    OP_LTE,
    OP_GTE,
    OP_ASSIGN,
    OP_COMMA, // Nebude se vyskytovat v konečném AST - pokud ano, je to chyba
    OP_2DOT,
    OP_3DOT
} ast_binary_op_t;

// Unární operátory
typedef enum {
    UNARY_MINUS,
    UNARY_NOT
} ast_unary_op_t;

// Typy pro kontrolu typů
typedef enum {
    TYPE_NUM,
    TYPE_STRING,
    TYPE_NULL
} ast_type_t;


// Deklarace uzlu AST stromu
typedef struct ast_node ast_node_t;

// Uzel AST stromu
struct ast_node {
    ast_node_type_t type;
    ast_node_t* parent;

    size_t command_number;

    union {
        // AST_PROGRAM: Kořenový uzel
        ast_node_t* program_body;

        // AST_CLASS_BODY: Tělo programu
        // Pole ukazatelů na funkce v programu
        struct dyn_ptr_arr* class_body_functions;

        // AST_LITERAL_INT: Hodnota celého čísla
        int64_t int_value;
        
        // AST_LITERAL_FLOAT: Hodnota desetinného čísla
        double float_value;
        
        // AST_LITERAL_STRING: Obsah řetězce
        char* string_value;

        // AST_IDENTIFIER: Identifikátor lokální proměnné, getteru nebo setteru
        // AST_GLOB_IDENTIFIER: Identifikátor globální proměnné (jen identif_name)
        struct {
            char* identif_name; // Název lokální, nebo globální proměnné
            char* identif_name_raw; // Název bez přidaných znaků (pro gettery a settery)
        };

        // AST_BLOCK: Blok příkazů
        // Pole ukazatelů na příkazy v bloku
        struct {
            struct dyn_ptr_arr* block_statements;
            char* block_path; // Pro Ondru
        };

        // AST_FUNC_DECL: Deklarace funkce
        struct {
            // AST_FUNC_DECL: Název funkce
            char* fun_name;
            // AST_FUNC_DECL: Pole ukazatelů na názvy parametrů
            struct dyn_ptr_arr* fun_params;
            // AST_FUNC_DECL: Tělo funkce
            ast_node_t* fun_body;
        };

        // AST_GETTER_DECL: Deklarace getteru
        struct {
            // AST_GETTER_DECL: Název getteru
            char* getter_name;
            // AST_GETTER_DECL: Tělo getteru
            ast_node_t* getter_body;
        };

        // AST_SETTER_DECL: Deklarace setteru
        struct {
            // AST_SETTER_DECL: Název setteru
            char* setter_name;
            // AST_SETTER_DECL: Název parametru setteru
            char* setter_param_name;
            // AST_SETTER_DECL: Tělo setteru
            ast_node_t* setter_body;
        };

        // AST_VAR_DECL: Deklarace proměnné
        struct {
            // AST_VAR_DECL: Název proměnné
            char* var_name;
            // AST_VAR_DECL: Inicializační hodnota (může být NULL)
            ast_node_t* var_init_value;
        };

        // AST_IF_STMT: Podmínka if-else
        struct {
            // AST_IF_STMT: Podmínka
            ast_node_t* if_condition;
            // AST_IF_STMT: Then větev
            ast_node_t* if_then_branch;
            // AST_IF_STMT: Else větev (může být NULL)
            ast_node_t* if_else_branch;
        };

        // AST_WHILE_STMT: Cyklus while
        struct {
            // AST_WHILE_STMT: Podmínka cyklu
            ast_node_t* while_condition;
            // AST_WHILE_STMT: Tělo cyklu
            ast_node_t* while_body;
        };

        // AST_FOR_STMT: Cyklus for
        struct {
            // AST_FOR_STMT: Název iterátoru
            char* for_iterator_name;
            // AST_FOR_STMT: Výraz rozsahu
            ast_node_t* for_range_expr;
            // AST_FOR_STMT: Tělo cyklu
            ast_node_t* for_body;
        };

        // AST_RETURN_STMT: Návratová hodnota (může být NULL)
        ast_node_t* return_expr;
        
        // AST_CONTINUE_STMT: Výraz pro continue (může být NULL)
        ast_node_t* continue_expr;
        
        // AST_BREAK_STMT: Výraz pro break (může být NULL)
        ast_node_t* break_expr;

        // AST_BINARY_OP: Binární operace
        struct {
            // AST_BINARY_OP: Typ operátoru (+, -, *, /, ==, !=, <, >, <=, >=, =)
            ast_binary_op_t bop_type;
            // AST_BINARY_OP: Levý operand
            ast_node_t* bop_left;
            // AST_BINARY_OP: Pravý operand
            ast_node_t* bop_right;
        };

        // AST_UNARY_OP: Unární operace
        struct {
            // AST_UNARY_OP: Typ operátoru (zatím jen unární mínus)
            ast_unary_op_t uop_type;
            // AST_UNARY_OP: Operand
            ast_node_t* uop_operand;
        };

        // AST_CALL_EXPR: Volání funkce
        struct {
            // AST_CALL_EXPR: Název volané funkce
            char* funcall_name;
            // AST_CALL_EXPR: Pole ukazatelů na argumenty
            struct dyn_ptr_arr* funcall_args;
        };
        
        // AST_TYPE_CHECK: Kontrola typu (is Num/String/Null)
        struct {
            // AST_TYPE_CHECK: Kontrolovaný výraz
            ast_node_t* type_checked_expr;
            // AST_TYPE_CHECK: Testovaný typ
            ast_type_t type_test;
        };
    };
};

// Funkce pro práci s AST
ast_node_t* ast_node_create(ast_node_t* parent);
void ast_tree_dispose(ast_node_t* node);
void ast_node_dispose(ast_node_t* node);

// Debugging
void ast_print(ast_node_t* node, int indent);
