// Author 100% Copilot Claude Sonnet 4.5

#include <stdio.h>
#include <stdlib.h>
#include "scanner.h"

const char* token_type_to_string(token_type_t type) {
	switch (type) {
		// Interne
		case TOK_ERR_LEX: return "ERR_LEX";
		case TOK_ERR_NO: return "ERR_NO";
		
		// File
		case TOK_EOF: return "EOF";
		case TOK_EOL: return "EOL";
		
		// Prolog a keywords
		case TOK_PR_IMPORT: return "IMPORT";
		case TOK_PR_CLASS: return "CLASS";
		case TOK_FOR: return "FOR";
		case TOK_IFJ: return "IFJ";
		
		// Premenne
		case TOK_VAR: return "VAR";
		case TOK_STATIC: return "STATIC";
		case TOK_IDENTIF: return "IDENTIF";
		case TOK_GLOB_VAR: return "GLOB_VAR";
		
		// Podmienky
		case TOK_IF: return "IF";
		case TOK_ELSE: return "ELSE";
		case TOK_IS: return "IS";
		case TOK_IN: return "IN";
		case TOK_NUM_C: return "NUM_TYPE";
		case TOK_STRING_C: return "STRING_TYPE";
		case TOK_NULL_C: return "NULL_TYPE";
		case TOK_WHILE: return "WHILE";
		case TOK_RETURN: return "RETURN";
		case TOK_BREAK: return "BREAK";
		case TOK_CONTINUE: return "CONTINUE";
		
		// Hodnoty
		case TOK_NULL: return "NULL";
		case TOK_NUM_INT: return "NUM_INT";
		case TOK_NUM_FLOAT: return "NUM_FLOAT";
		case TOK_STRING: return "STRING";
		
		// Operatory
		case TOK_PLUS: return "PLUS";
		case TOK_MINUS: return "MINUS";
		case TOK_MUL: return "MUL";
		case TOK_DIV: return "DIV";
		case TOK_ASSIGN: return "ASSIGN";
		case TOK_EQ: return "EQ";
		case TOK_NEQ: return "NEQ";
		case TOK_SMALLER: return "SMALLER";
		case TOK_SMALLER_EQ: return "SMALLER_EQ";
		case TOK_GREATER: return "GREATER";
		case TOK_GREATER_EQ: return "GREATER_EQ";
		
		// Separatory
		case TOK_DOT: return "DOT";
		case TOK_2DOT: return "2DOT";
		case TOK_3DOT: return "3DOT";
		case TOK_COMMA: return "COMMA";
		case TOK_LPAREN: return "LPAREN";
		case TOK_RPAREN: return "RPAREN";
		case TOK_LBRACE: return "LBRACE";
		case TOK_RBRACE: return "RBRACE";
		
		default: return "UNKNOWN";
	}
}

int main(int argc, char* argv[]) {
	//scanner_init();
	token_t* token;
	int token_count = 0;
	
	while ((token = get_next_token()) != NULL && token->type != TOK_EOF) {
		token_count++;
		printf("Token #%-3d: %-15s", token_count, token_type_to_string(token->type));
		
		// Vypis hodnotu pre tokeny s datami
		if (token->type == TOK_NUM_INT) {
			printf(" | Value: %lld (0x%llX)", token->data.num_int, token->data.num_int);
		} else if (token->type == TOK_NUM_FLOAT) {
			printf(" | Value: %.15g", token->data.num_float);
		} else if (token->type == TOK_STRING || 
		           token->type == TOK_IDENTIF || 
		           token->type == TOK_GLOB_VAR) {
			if (token->data.string) {
				printf(" | Value: \"%s\"", token->data.string);
			}
		}
		
		printf("\n");
		
		// Detekcia lexikalnch chyb
		if (token->type == TOK_ERR_LEX) {
			fprintf(stderr, "\n❌ Lexical error encountered at token #%d!\n", token_count);
			free_token(token);
			return 1;
		}
		
		// Uvolni token po vypise
		free_token(token);
	}
	
	// NULL = chyba alokacie (interna chyba 99)
	if (token == NULL) {
		fprintf(stderr, "\n❌ Internal error: Memory allocation failed\n");
		return 99;
	}
	
	// EOF token
	if (token) {
		token_count++;
		printf("Token #%-3d: EOF\n", token_count);
		free_token(token);
	}
	
	printf("\n✅ Successfully scanned %d tokens\n", token_count);
	return 0;
}
