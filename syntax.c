#include <stdlib.h>
#include <string.h>
#include <stdio.h> // Tohle je tu akorát na debugování

#include "syntax.h"
#include "ast.h"
#include "syntax_expr.h"
#include "scanner.h"
#include "symtable.h"
#include "semantic.h"
#include "code_generator.h"

token_t* token = NULL;
result_t result;
ht_table_t symtable;
size_t command_counter = 1; // Počítadlo pro pořadí symbolů v tabulce symbolů

token_type_t correct_prolog[] = { TOK_PR_IMPORT, TOK_STRING, TOK_FOR, TOK_IFJ, TOK_EOL, TOK_PR_CLASS, TOK_IDENTIF, TOK_LBRACE, TOK_EOL };
int correct_prolog_length = sizeof(correct_prolog) / sizeof(correct_prolog[0]);

// #define DEBUG_OUTPUT_ENABLED

/**
 * @brief Odstraní nové řádky ze vstupu
 * @return Výsledek uvolnění starého tokenu (řeší makro next_token)
 */
result_t eat_newlines() {
	while (token->type == TOK_EOL) {
		next_token();
	}

	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která zkontroluje, zdali je vstup validní prolog programu
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_prolog() {
	for (int i = 0; i < correct_prolog_length; ) {
		next_token();
		if (token->type == correct_prolog[i]) {
			// Zkontrolovat korektní data pro tokeny, které to vyžadují
			if ((i == 1 && strcmp(token->data.string, "ifj25") != 0) ||
				(i == 6 && strcmp(token->data.string, "Program") != 0))
				return PARSE_SYNTAX_ERROR;
			i++;
		} else {
			// Předat lexikální chybu
			if (token->type == TOK_ERR_LEX)
				return PARSE_LEX_ERROR;

			// Před stringem "ifj25", za for a mezi Ifj a class je povoleno zbytečné odřádkování
			if (token->type == TOK_EOL && (i < 2 || i == 3 || i == 5))
				continue;

			return PARSE_SYNTAX_ERROR;
		}
	}

	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která vezme z tokenové formy parametrů definice funkce, getteru nebo setteru a vytáhne z nich užitečné info
 * @param multiple_params Pokud očekáváme více, než jeden parametr - funkce vs. setter
 * @param param_count_ret Číslo, do kterého zapíšeme výsledný počet parametrů
 * @param param_arr Dynamický seznam řetězců, do kterého zapíšeme jednotlivé oddělené parametry
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_fn_params(bool multiple_params, int* param_count_ret, dyn_ptr_arr_t* param_arr) {
	bool time_for_identifiers = true;
	int param_count = 0;

	while (true) {
		switch (token->type) {
			case TOK_IDENTIF:
				if (!time_for_identifiers)
					return PARSE_SYNTAX_ERROR;

				time_for_identifiers = false;
				param_count++;

				// Přidat parametr do tabulky symbolů
				if (!dyn_ptr_arr_add(strdup(token->data.string), param_arr)) {
					// Uvolnit všechny existující stringy
					for (size_t i = 0; i < param_arr->idx; i++) {
						free(param_arr->data[i]);
					}

					dyn_ptr_arr_free(param_arr);

					return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
				}
				break;
			case TOK_COMMA:
				if (time_for_identifiers || !multiple_params)
					return PARSE_SYNTAX_ERROR;

				time_for_identifiers = true;
				break;
			case TOK_RPAREN:
				if (
					// Pokud nějaký parametr existuje, tak musí být konec seznamu parametrů hned za tím posledním - může být (), (param), (param, param), ale ne (param, )
					(time_for_identifiers && param_count != 0) ||

					// Pokud je seznam parametrů prázdný a očekáváme právě jeden, je to chyba
					(!multiple_params && param_count == 0)
				)
					return PARSE_SYNTAX_ERROR;

				goto success;
			case TOK_EOL:
				// Nový řádek nesmí být za parametrem, ale může být za ( a ,
				if (!time_for_identifiers)
					return PARSE_SYNTAX_ERROR;
				break;
			case TOK_ERR_LEX:
				return PARSE_LEX_ERROR;
			default:
				return PARSE_FN_PARAM_ERROR;
		}

		next_token();
	}

	success:
	if (param_count_ret != NULL) {
		*param_count_ret = param_count;
	}
	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která zkontroluje, zdali je vstup validní deklarace proměnné (a přidá ji do AST a tabulky symbolů)
 * @param block_path Řetězec označující cestu k rodičovskému bloku pro účely tabulky symbolů
 * @param ast_node Uzel AST ke kterému budeme připojovat tuto deklaraci
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_declaration(char* block_path, ast_node_t* ast_node) {
	// Vytvořit uzel AST
	ast_descend(AST_VAR_DECL);
	ast_node->command_number = command_counter;
	if (!dyn_ptr_arr_add((char*)ast_node, ast_node->parent->block_statements))
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

	// Sežrat identifikátor
	expect_new_token(TOK_IDENTIF);

	// Přidat proměnnou do tabulky symbolů
	char* block_path_new;
	check(append_str_to_block_path_new(&block_path_new, block_path, '$', token->data.string));
	
	// Kontrola, zda nekoliduje s gettery
	if (is_getter_defined(&symtable, token->data.string)) {
		free(block_path_new);
		return PARSE_VAR_REDEF_ERROR;
	}
	// Kontrola, zda nekoliduje se settery
	if (is_setter_defined(&symtable, token->data.string)) {
		free(block_path_new);
		return PARSE_VAR_REDEF_ERROR;
	}

	// Kontrola, zda proměnná již existuje v lokálním scope
	if (symtable_exists(&symtable, block_path_new)) {
		free(block_path_new);
		return PARSE_VAR_REDEF_ERROR;
	}
	// Přidat proměnnou do tabulky symbolů
	if (!symtable_insert(&symtable, block_path_new, NULL, command_counter)) {
		free(block_path_new);
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
	}
	// Přidat jméno proměnné do AST
	ast_node->var_name = strdup(block_path_new);
	free(block_path_new);

	next_token();
	switch (token->type) {
		case TOK_ASSIGN:
			// Sežrat přiřazení hodnoty (rozšíření)
			next_token();
			check(parse_expression(&token, &ast_node->var_init_value, block_path, &symtable));
			[[fallthrough]];
		case TOK_EOL: // Konec příkazu
			return PARSE_SUCCESS;
		case TOK_RBRACE:
			return PARSE_SUCCESS;
		case TOK_ERR_LEX:
			return PARSE_LEX_ERROR;
		default:
			return PARSE_SYNTAX_ERROR;
	}
}

/**
 * @brief Funkce která zkontroluje, zdali je vstup validní podmínka (a přidá ji do AST a tabulky symbolů)
 * @param block_path Řetězec označující cestu k rodičovskému bloku pro účely tabulky symbolů
 * @param ast_node Uzel AST ke kterému budeme připojovat tuto podmínku
 * @param block_num Počítadlo bloků, které jsou dětmi rodičovského bloku (aby se nebily v tabulce symbolů)
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_if(char* block_path, int* block_num, ast_node_t* ast_node) {
	// Vytvořit uzel AST
	ast_descend(AST_IF_STMT);
	ast_node->command_number = command_counter;
	if (!dyn_ptr_arr_add((char*)ast_node, ast_node->parent->block_statements))
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

	// Sežrat podmínku
	expect_new_token(TOK_LPAREN);
	next_token();
	check(parse_expression(&token, &ast_node->if_condition, block_path, &symtable));
	expect_token(TOK_RPAREN);

	// Sežrat blok "then"
	expect_new_token(TOK_LBRACE);
	char* block_path_then;
	check(append_num_to_block_path_new(&block_path_then, block_path, '$', *block_num));
	check(parse_block(block_path_then, ast_node));
	free(block_path_then);
	(*block_num)++;

	// Zjistit zdali bude pokračovat else
	next_token();
	switch (token->type) {
		case TOK_ELSE:
			expect_new_token(TOK_LBRACE);
			char* block_path_else;
			check(append_num_to_block_path_new(&block_path_else, block_path, '$', *block_num));
			check(parse_block(block_path_else, ast_node));
			free(block_path_else);
			(*block_num)++;
			next_token();
			return PARSE_SUCCESS;
		case TOK_EOL: // Rozšíření BOOLTHEN
			return PARSE_SUCCESS;
		case TOK_RBRACE: // Rozšíření ONELINEBLOCK
			return PARSE_SUCCESS;
		case TOK_ERR_LEX:
			return PARSE_LEX_ERROR;
		default:
			return PARSE_SYNTAX_ERROR;
	}
}

/**
 * @brief Funkce která zkontroluje, zdali je vstup validní cyklus while (a přidá jej do AST a tabulky symbolů)
 * @param block_path Řetězec označující cestu k rodičovskému bloku pro účely tabulky symbolů
 * @param ast_node Uzel AST ke kterému budeme připojovat tento cyklus
 * @param block_num Počítadlo bloků, které jsou dětmi rodičovského bloku (aby se nebily v tabulce symbolů)
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_while(char* block_path, int* block_num, ast_node_t* ast_node) {
	// Vytvořit uzel AST
	ast_descend(AST_WHILE_STMT);
	ast_node->command_number = command_counter;
	if (!dyn_ptr_arr_add((char*)ast_node, ast_node->parent->block_statements))
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

	// Sežrat podmínku
	expect_new_token(TOK_LPAREN);
	next_token();
	check(parse_expression(&token, &ast_node->while_condition, block_path, &symtable));
	expect_token(TOK_RPAREN);

	// Sežrat blok
	expect_new_token(TOK_LBRACE);
	char* block_path_new;
	check(append_num_to_block_path_new(&block_path_new, block_path, '$', *block_num));
	check(parse_block(block_path_new, ast_node));
	free(block_path_new);
	(*block_num)++;
	next_token();

	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která zkontroluje, zdali je vstup validní cyklus for (a přidá jej do AST a tabulky symbolů)
 * @param block_path Řetězec označující cestu k rodičovskému bloku pro účely tabulky symbolů
 * @param ast_node Uzel AST ke kterému budeme připojovat tento cyklus
 * @param block_num Počítadlo bloků, které jsou dětmi rodičovského bloku (aby se nebily v tabulce symbolů)
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_for(char* block_path, int* block_num, ast_node_t* ast_node) {
	// Vytvořit uzel AST
	ast_descend(AST_FOR_STMT);
	ast_node->command_number = command_counter;
	if (!dyn_ptr_arr_add((char*)ast_node, ast_node->parent->block_statements))
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

	// Sežrat iterátor
	expect_new_token(TOK_LPAREN);
	expect_new_token(TOK_IDENTIF);

	char* iterator_name = strdup(token->data.string);
	if (iterator_name == NULL)
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
	// Připravit se na blok
	char* block_path_new;
	check(append_num_to_block_path_new(&block_path_new, block_path, '$', *block_num));

	// Přidat iterátor do tabulky symbolů
	char* block_path_iter;
	check(append_str_to_block_path_new(&block_path_iter, block_path_new, '$', token->data.string));
	// Kontrola, zda iterátor již existuje v lokálním scope
	if (symtable_exists(&symtable, block_path_iter)) {
		free(block_path_iter);
		free(block_path_new);
		return PARSE_VAR_REDEF_ERROR;
	}
	// Přidat iterátor do tabulky symbolů
	if (!symtable_insert(&symtable, block_path_iter, NULL, command_counter)) {
		free(block_path);
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
	}
	ast_node->for_iterator_name = strdup(block_path_iter);

	// Přidat první pomocnou proměnnou pro range do tabulky symbolů
	char* block_path_range_1;
	check(append_str_to_block_path_new(&block_path_range_1, block_path_iter, '$', "$"));
	// Kontrola, zda iterátor již existuje v lokálním scope
	if (symtable_exists(&symtable, block_path_range_1)) {
		free(block_path_range_1);
		free(block_path_new);
		return PARSE_VAR_REDEF_ERROR;
	}
	// Přidat iterátor do tabulky symbolů
	if (!symtable_insert(&symtable, block_path_range_1, NULL, command_counter)) {
		free(block_path);
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
	}
	free(block_path_range_1);

	// Přidat druhou pomocnou proměnnou pro range do tabulky symbolů
	char* block_path_range_2;
	check(append_str_to_block_path_new(&block_path_range_2, block_path_iter, '$', "$$$"));
	// Kontrola, zda iterátor již existuje v lokálním scope
	if (symtable_exists(&symtable, block_path_range_2)) {
		free(block_path_range_2);
		free(block_path_new);
		return PARSE_VAR_REDEF_ERROR;
	}
	// Přidat iterátor do tabulky symbolů
	if (!symtable_insert(&symtable, block_path_range_2, NULL, command_counter)) {
		free(block_path);
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
	}
	free(block_path_range_2);
	free(block_path_iter);

	// Sežrat rozsah
	expect_new_token(TOK_IN);
	next_token();
	check(parse_expression(&token, &ast_node->for_range_expr, block_path, &symtable));
	expect_token(TOK_RPAREN);

	// Sežrat blok
	expect_new_token(TOK_LBRACE);
	check(parse_block(block_path_new, ast_node));
	free(block_path_new);
	(*block_num)++;
	next_token();

	// Sežrat rozsah
	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která zkontroluje, zdali je vstup validní příkaz return (a přidá jej do AST a tabulky symbolů)
 * @param block_path Řetězec označující cestu k rodičovskému bloku pro účely tabulky symbolů
 * @param ast_node Uzel AST ke kterému budeme připojovat tento příkaz
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_return(ast_node_t* ast_node, char* block_path) {
	// Vytvořit uzel AST
	ast_descend(AST_RETURN_STMT);
	ast_node->command_number = command_counter;
	if (!dyn_ptr_arr_add((char*)ast_node, ast_node->parent->block_statements))
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

	next_token();
	if (token->type != TOK_EOL)
		check(parse_expression(&token, &ast_node->return_expr, block_path, &symtable));

	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která zkontroluje, zdali je vstup validní příkaz break (a přidá jej do AST a tabulky symbolů)
 * @param ast_node Uzel AST ke kterému budeme připojovat tento příkaz
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_break(ast_node_t* ast_node) {
	// Vytvořit uzel AST
	ast_descend(AST_BREAK_STMT);
	ast_node->command_number = command_counter;
	if (!dyn_ptr_arr_add((char*)ast_node, ast_node->parent->block_statements))
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

	next_token();

	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která zkontroluje, zdali je vstup validní příkaz continue (a přidá jej do AST a tabulky symbolů)
 * @param ast_node Uzel AST ke kterému budeme připojovat tento příkaz
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_continue(ast_node_t* ast_node) {
	// Vytvořit uzel AST
	ast_descend(AST_CONTINUE_STMT);
	ast_node->command_number = command_counter;
	if (!dyn_ptr_arr_add((char*)ast_node, ast_node->parent->block_statements))
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

	next_token();

	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která přidá do dynamicky alokovaného řetězce znak a číslo
 * @param block_path Řetězec označující cestu k nějakému bloku
 * @param symbol Symbol, který přidáváme
 * @param number Číslo, které přidáváme
 * @return Jaká chyba nastala při přidávání, pokud nějaká nastala
 */
result_t append_num_to_block_path(char** block_path, char symbol, int number) {
	// Zjistit potřebné navýšení kapacity block_path
	size_t old_size = strlen(*block_path);
	size_t needed = snprintf(NULL, 0, "%c%d", symbol, number) + 1;

	// Navýšit kapacitu block_path
	char* new_block_path = realloc(*block_path, old_size + needed);
	if (new_block_path == NULL) {
		free(*block_path);
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
	}

	// Provést připojení */
	sprintf(new_block_path + old_size, "%c%d", symbol, number);
	*block_path = new_block_path;

	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která přidá do dynamicky alokovaného řetězce znak a řetězec
 * @param block_path Řetězec označující cestu k nějakému bloku
 * @param symbol Symbol, který přidáváme
 * @param string Řetězec, který přidáváme
 * @return Jaká chyba nastala při přidávání, pokud nějaká nastala
 */
result_t append_str_to_block_path(char** block_path, char symbol, char* string) {
	// Zjistit potřebné navýšení kapacity block_path
	size_t old_size = strlen(*block_path);
	size_t needed = snprintf(NULL, 0, "%c%s", symbol, string) + 1;

	// Navýšit kapacitu block_path
	char* new_block_path = malloc(old_size + needed);
	if (new_block_path == NULL) {
		free(*block_path);
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
	}

	// Provést připojení
	sprintf(new_block_path, "%s%c%s", *block_path, symbol, string);
	*block_path = new_block_path;

	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která vytvoří nový dynamicky alokovaný řetězec spojením řetězce, znaku a čísla
 * @param new_block_path Ukazatel, do kterého budeme vrzat výsledek
 * @param block_path Řetězec označující cestu k nějakému bloku
 * @param symbol Symbol, který přidáváme
 * @param number Číslo, které přidáváme
 * @return Jaká chyba nastala při přidávání, pokud nějaká nastala
 */
result_t append_num_to_block_path_new(char** new_block_path, char* block_path, char symbol, int number) {
	// Zjistit potřebné navýšení kapacity block_path
	size_t old_size = strlen(block_path);
	size_t needed = snprintf(NULL, 0, "%c%d", symbol, number) + 1;

	// Navýšit kapacitu block_path
	*new_block_path = malloc(old_size + needed);
	if (*new_block_path == NULL) {
		free(block_path);
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
	}

	/* Provést připojení */
	sprintf(*new_block_path, "%s%c%d", block_path, symbol, number);

	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která vytvoří nový dynamicky alokovaný řetězec spojením řetězce, znaku a jiného řetězce
 * @param new_block_path Ukazatel, do kterého budeme vrzat výsledek
 * @param block_path Řetězec označující cestu k nějakému bloku
 * @param symbol Symbol, který přidáváme
 * @param string Řetězec, který přidáváme
 * @return Jaká chyba nastala při přidávání, pokud nějaká nastala
 */
result_t append_str_to_block_path_new(char** new_block_path, char* block_path, char symbol, char* string) {
	// Zjistit potřebné navýšení kapacity block_path

	size_t old_size = strlen(block_path);
	size_t needed = snprintf(NULL, 0, "%c%s", symbol, string) + 1;

	// Navýšit kapacitu block_path
	*new_block_path = malloc(old_size + needed);
	if (*new_block_path == NULL) {
		free(block_path);
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
	}

	// Provést připojení
	sprintf(*new_block_path, "%s%c%s", block_path, symbol, string);

	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která zkontroluje, zdali je vstup validní blok (a přidá jej do AST a tabulky symbolů)
 * @param block_path Řetězec označující cestu k rodičovskému bloku pro účely tabulky symbolů
 * @param ast_node Uzel AST ke kterému budeme připojovat tento příkaz
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_block(char* block_path, ast_node_t* ast_node) {
	// Vytvořit uzel AST
	ast_descend(AST_BLOCK);
	ast_node->command_number = command_counter;
	ast_node->block_path = strdup(block_path);
	ast_node->block_statements = dyn_ptr_arr_init();
	if (ast_node->block_statements == NULL)
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

	// Přivinout se k rodiči
	switch (ast_node->parent->type) {
		case AST_FUNC_DECL:
			ast_node->parent->fun_body = ast_node;
			break;
		case AST_GETTER_DECL:
			ast_node->parent->getter_body = ast_node;
			break;
		case AST_SETTER_DECL:
			ast_node->parent->setter_body = ast_node;
			break;
		case AST_IF_STMT:
			if (ast_node->parent->if_then_branch == NULL)
				ast_node->parent->if_then_branch = ast_node;
			else
				ast_node->parent->if_else_branch = ast_node;
			break;
		case AST_WHILE_STMT:
			ast_node->parent->while_body = ast_node;
			break;
		case AST_FOR_STMT:
			ast_node->parent->for_body = ast_node;
			break;
		case AST_BLOCK:
			if (!dyn_ptr_arr_add((char*)ast_node, ast_node->parent->block_statements))
				return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
			break;
		default:
			#ifdef DEBUG_OUTPUT_ENABLED
			printf("Neošetřený rodič bloku\n");
			#endif
			return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
	}

	int block_num = 0;

	// Podpora rozšíření ONELINEBLOCK
	next_token();
	bool one_line_block = token->type != TOK_EOL;
	if (!one_line_block) {
		next_token();
		check(eat_newlines());
	}

	// Sežrat příkazy
	while (true) {
		skip_eol_check:
		switch (token->type) {
			case TOK_VAR: // Deklarace proměnné
				check(parse_declaration(block_path, ast_node));
				break;
			case TOK_IF: // Blok if
				check(parse_if(block_path, &block_num, ast_node));
				break;
			case TOK_WHILE: // Blok while
				check(parse_while(block_path, &block_num, ast_node));
				break;
			case TOK_FOR: // Blok for
				check(parse_for(block_path, &block_num, ast_node));
				break;
			case TOK_RETURN:
				check(parse_return(ast_node, block_path));
				break;
			case TOK_BREAK:
				check(parse_break(ast_node));
				break;
			case TOK_CONTINUE:
				check(parse_continue(ast_node));
				break;
			case TOK_LBRACE: { // Samostatný blok
				char* new_block_path;
				check(append_num_to_block_path_new(&new_block_path, block_path, '$', block_num));
				check(parse_block(new_block_path, ast_node));
				free(new_block_path);
				block_num++;
				next_token();
				break;
			}
			case TOK_RBRACE:
				goto exit_loop;
			case TOK_EOL:
				check(eat_newlines());
				goto skip_eol_check;
			case TOK_ERR_LEX:
				return PARSE_LEX_ERROR;
			default:;
				ast_node_t* expr_node;
				check(parse_expression(&token, &expr_node, block_path, &symtable));
				if (!dyn_ptr_arr_add((char*)expr_node, ast_node->block_statements)) {
					ast_tree_dispose(expr_node);
					return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
				}
				expr_node->command_number = command_counter;
				break;
		}

		command_counter++;

		// Podpora rozšíření ONELINEBLOCK
		if (one_line_block)
			goto exit_loop;

		// Na konci každého příkazu je nový řádek
		expect_token(TOK_EOL);
	}

	exit_loop:
	// Sežrat }
	expect_token(TOK_RBRACE);
	return PARSE_SUCCESS;
}

/**
 * @brief Pomocná funkce pro parse_function, která přidá všechny parametry ze vstupu do tabulky symbolů a AST
 * @param block_path Řetězec označující cestu k rodičovskému bloku pro účely tabulky symbolů
 * @param ast_node Uzel AST ke kterému budeme připojovat tyto parametry
 * @param param_arr Seznam parametrů na přidávání
 * @param is_setter Je to, do čeho to vrzáme, setter?
 * @return Jaká chyba nastala při strkání to tam, pokud nějaká nastala
 */
result_t add_fn_params_to_symtable_and_ast(char* block_path, dyn_ptr_arr_t* param_arr, ast_node_t* ast_node, bool is_setter) {
	for (size_t i = 0; i < param_arr->idx; i++) {
		char* new_block_path;
		result = append_str_to_block_path_new(&new_block_path, block_path, '$', param_arr->data[i]);

		// Pokud selže append
		if (result != PARSE_SUCCESS) {
			for (size_t j = i; j < param_arr->idx; j++) {
				free(param_arr->data[j]);
			}

			dyn_ptr_arr_free(param_arr);
			return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
		}

		// Kontrola duplicitního parametru
		if (symtable_exists(&symtable, new_block_path)) {
			free(new_block_path);
			for (size_t j = i; j < param_arr->idx; j++) {
				free(param_arr->data[j]);
			}

			dyn_ptr_arr_free(param_arr);
			return PARSE_VAR_REDEF_ERROR;
		}

		// Když selže vložení do tabulky symbolů, nebo do AST
		if (!symtable_insert(&symtable, new_block_path, NULL, command_counter) || (!is_setter && !dyn_ptr_arr_add(param_arr->data[i], ast_node->fun_params))) {
			free(new_block_path);
			for (size_t j = i; j < param_arr->idx; j++) {
				free(param_arr->data[j]);
			}

			dyn_ptr_arr_free(param_arr);
			return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
		}

		// Pokud se jedná o setter, překopírujeme parametr
		if (is_setter) {
			ast_node->setter_param_name = param_arr->data[i];
		}

		free(new_block_path);
		// free(param_arr->data[i]);
	}

	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která zkontroluje, zdali je vstup validní definice funkce, getteru nebo setteru (a přidá to do AST a tabulky symbolů)
 * @param ast_node Uzel AST ke kterému budeme připojovat tento příkaz
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_function(ast_node_t* ast_node) {
	// Tato funkce bude zavolána pouze pokud token == TOK_STATIC, takže jej můžeme přeskočit
	next_token();

	char* block_path;

	switch (token->type) {
		case TOK_ERR_LEX:
			return PARSE_LEX_ERROR;
		case TOK_IDENTIF:
			block_path = strdup(token->data.string);
			break;
		default:
			return PARSE_SYNTAX_ERROR;
	}

	// Teď se rozhodne jestli to, co tu máme je funkce, getter nebo setter
	next_token();
	switch (token->type) {
		case TOK_ERR_LEX:
			return PARSE_LEX_ERROR;
		case TOK_LPAREN: { // Funkce
			next_token();
			check(eat_newlines());

			// Sežrat parametry
			int param_count;
			dyn_ptr_arr_t* param_arr = dyn_ptr_arr_init();
			check(parse_fn_params(true, &param_count, param_arr));

			// Připojit počet parametrů do cesty
			check(append_num_to_block_path(&block_path, '*', param_count));

			// Kontrola, zda funkce již existuje
			if (symtable_exists(&symtable, block_path)) {
				free(block_path);
				if (!dyn_ptr_arr_free(param_arr)) {
					return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
				}
				return PARSE_VAR_REDEF_ERROR;
			}
			// Přidat funkci do tabulky symbolů
			if (!symtable_insert(&symtable, block_path, NULL, command_counter)) {
				free(block_path);
				return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
			}

			// Přidat funkci do AST
			ast_descend(AST_FUNC_DECL);
			ast_node->funcall_name = strdup(block_path);
			if (!dyn_ptr_arr_add((char*)ast_node, ast_node->parent->class_body_functions) ||
				(ast_node->funcall_args = dyn_ptr_arr_init()) == NULL ||
				ast_node->funcall_name == NULL) {
				free(block_path);
				return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
			}

			// Přidat parametry do symtable a AST
			check(add_fn_params_to_symtable_and_ast(block_path, param_arr, ast_node, false));
			if (!dyn_ptr_arr_free(param_arr)) {
				free(block_path);
				return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
			}

			// Funkce je příkaz (ne doopravdy, ale pro účely semantické analýzy jo)
			command_counter++;

			// Sežrat blok funkce
			expect_new_token(TOK_LBRACE);
			check(parse_block(block_path, ast_node));

			free(block_path);

			// Sežrat nový řádek za funkcí
			expect_new_token(TOK_EOL);
			break;
			}
		case TOK_LBRACE: // Getter
			// Kontrola, zda getter již existuje
			if (symtable_exists(&symtable, block_path)) {
				free(block_path);
				return PARSE_VAR_REDEF_ERROR;
			}

			// Kontrola, zda neexistuje proměnná se stejným jménem
			for (size_t i = 0; i < symtable.size; i++) {
				if (symtable.items[i].status == SLOT_OCCUPIED) {
					char* key = symtable.items[i].key;
					// Proměnné mají v block_path '$', gettery ne
					char* last_dollar = strrchr(key, '$');
					if (last_dollar && strcmp(last_dollar + 1, block_path) == 0) {
						free(block_path);
						return PARSE_VAR_REDEF_ERROR;
					}
				}
			}

			// Přidat getter do tabulky symbolů
			if (!symtable_insert(&symtable, block_path, NULL, command_counter))
				return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

			// Přidat getter do AST
			ast_descend(AST_GETTER_DECL);
			ast_node->getter_name = strdup(block_path);
			if (!dyn_ptr_arr_add((char*)ast_node, ast_node->parent->class_body_functions)) {
				free(block_path);
				return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
			}

			// Funkce je příkaz (ne doopravdy, ale pro účely semantické analýzy jo)
			command_counter++;

			check(parse_block(block_path, ast_node));

			// Sežrat nový řádek za funkcí
			expect_new_token(TOK_EOL);
			break;
		case TOK_ASSIGN: { // Setter
			expect_new_token(TOK_LPAREN);
			next_token();

			// Sežrat parametr
			dyn_ptr_arr_t* param_arr = dyn_ptr_arr_init();
			check(parse_fn_params(false, NULL, param_arr));

			// Kontrola, zda neexistuje proměnná se stejným jménem
			for (size_t i = 0; i < symtable.size; i++) {
				if (symtable.items[i].status == SLOT_OCCUPIED) {
					char* key = symtable.items[i].key;
					// Proměnné mají v block_path '$', settery ne
					char* last_dollar = strrchr(key, '$');
					if (last_dollar && strcmp(last_dollar + 1, block_path) == 0) {
						free(block_path);
						return PARSE_VAR_REDEF_ERROR;
					}
				}
			}

			// Přidat ! do jména setteru
			size_t old_size = strlen(block_path);
			char* new_block_path = realloc(block_path, old_size + 2);
			if (new_block_path == NULL) {
				free(block_path);
				return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
			}
			block_path = new_block_path;
			block_path[old_size] = '!';
			block_path[old_size+1] = '\0';

			// Kontrola, zda setter již existuje
			if (symtable_exists(&symtable, block_path)) {
				free(block_path);
				if (!dyn_ptr_arr_free(param_arr)) {
					return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
				}
				return PARSE_VAR_REDEF_ERROR;
			}
			// Přidat setter do tabulky symbolů
			if (!symtable_insert(&symtable, block_path, NULL, command_counter))
				return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

			// Přidat funkci do AST
			ast_descend(AST_SETTER_DECL);
			ast_node->setter_name = strdup(block_path);
			if (!dyn_ptr_arr_add((char*)ast_node, ast_node->parent->class_body_functions)) {
				free(block_path);
				return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
			}

			// Přidat parametr setteru do tabulky symbolů a AST
			check(add_fn_params_to_symtable_and_ast(block_path, param_arr, ast_node, true));
			if (!dyn_ptr_arr_free(param_arr))
				return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

			// Funkce je příkaz (ne doopravdy, ale pro účely semantické analýzy jo)
			command_counter++;

			// Sežrat blok funkce
			expect_new_token(TOK_LBRACE);
			check(parse_block(block_path, ast_node));

			// Sežrat nový řádek za funkcí
			expect_new_token(TOK_EOL);
			break;
			}
		default:
			return PARSE_SYNTAX_ERROR;
	}

	return PARSE_SUCCESS;
}

/**
 * @brief Funkce která zkontroluje, zdali je vstup validní konec programu
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_epilog() {
	expect_token(TOK_RBRACE);

	next_token();
	check(eat_newlines());
	expect_token(TOK_EOF);

	return PARSE_SUCCESS;
}


/**
 * @brief Funkce která zkontroluje, zdali je vstup validní program v Ifj25
 * @param ast_node Uzel AST ke kterému budeme připojovat tento program
 * @return Jaká chyba nastala při parsování, pokud nějaká nastala
 */
result_t parse_program(ast_node_t* ast_node) {
	// Vytvořit uzel AST
	check(parse_prolog());
	ast_descend(AST_CLASS_BODY);
	ast_node->parent->program_body = ast_node;
	ast_node->class_body_functions = dyn_ptr_arr_init();
	if (ast_node->class_body_functions == NULL)
        return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

	while (true) {
		next_token();

		switch (token->type) {
			case TOK_ERR_LEX:
				return PARSE_LEX_ERROR;
			case TOK_STATIC:
				check(parse_function(ast_node));
				break;
			case TOK_EOL:
				break;
			default:
				return parse_epilog();
		}
	}
}

/**
 * @brief Tady je zdroj všeho utrpení - toto všechny funkce komanduje s pevnou tvrdou rukou
 * @param nope Žádné nepotřebuje (i když specifikace C by to možná chtěla tak MAIN je na to příliš epická)
 * @return Jak moc dosral vstup programátor nebo jak moc je špatný počítač, na kterém program běží
 */
#ifndef EXPR_SANDBOX
int main() {
	// Příprava AST
	ast_node_t* ast = ast_node_create(NULL);
	if (ast == NULL)
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;

	// Příprava tabulky symbolů
	ast->type = AST_PROGRAM;
	if (!symtable_init(&symtable)) {
		ast_tree_dispose(ast);
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
	}

	// Syntaktická analýza
	result = parse_program(ast);

	// Sémantická analýza
	if (result == PARSE_SUCCESS) {
		result = semantic_analysis(ast, &symtable);
	}

	// Debugovací výstup
	#ifdef DEBUG_OUTPUT_ENABLED
	ast_print(ast, 0);
	symtable_print(&symtable);
	#endif
	if (result != PARSE_SUCCESS) {
		#ifdef DEBUG_OUTPUT_ENABLED
		switch (result) {
			case PARSE_LEX_ERROR:
				fprintf(stderr, "Lexikální chyba (Chyba %d)\n", result);
				break;
			case PARSE_SYNTAX_ERROR:
				fprintf(stderr, "Syntaktická chyba (Chyba %d)\n", result);
				break;
			case PARSE_UNDEF_FN_ERROR:
				fprintf(stderr, "Použití nedefinované funkce/proměnné (Chyba %d)\n", result);
				break;
			case PARSE_VAR_REDEF_ERROR:
				fprintf(stderr, "Opakované definování proměnné (Chyba %d)\n", result);
				break;
			case PARSE_FN_PARAM_ERROR:
				fprintf(stderr, "Chybné parametry funkce (Chyba %d)\n", result);
				break;
			case PARSE_TYPE_ERROR:
				fprintf(stderr, "Typová chyba (Chyba %d)\n", result);
				break;
			case PARSE_OTHER_SEM_ERROR:
				fprintf(stderr, "Nejaká jiná sémantická chyba (Chyba %d)\n", result);
				break;
			case PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR:
				fprintf(stderr, "Počítač udělal AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA!!!!!!!!!! (Chyba %d)\n", result);
				break;
			default:
				fprintf(stderr, "Neznámá chyba (Chyba %d)\n", result);
		}
		#endif
		try_to_free_token();
		ast_tree_dispose(ast);
		symtable_dispose(&symtable);
		return result;
	}

	result = generate_ifj_code(ast, &symtable);

	// Úklid
	try_to_free_token();
	ast_tree_dispose(ast);
	symtable_dispose(&symtable);

	return result;
}
#endif
