#include "ast.h"
#include "scanner.h"
#include "syntax_expr.h"
#include "symtable.h"

int main() {
	// Příprava tabulky symbolů
	ht_table_t symtable;
	if (!symtable_init(&symtable)) {
		return PARSE_EVIL_MONSTER_IN_COMPUTER_ERROR;
	}

	token_t* token = get_next_token();
	ast_node_t* ast = NULL;

	char* block_path = strdup("");

	result_t result = parse_expression(&token, &ast, block_path, &symtable);
	symtable_dispose(&symtable);
	return result;
}
