/*
 * Upravená implementace stacku
 * Kostra a rešení převzato z IAL 1. úkolu Ondřeje Volka
 * Upraveno pro účely compileru
 * Úpravy: Ľubor Pačaj
 *		   Ondřej Volek
 *
 * PŮVODNÍ HLAVIČKA A AUTOŘI (IAL c202):
 * Předmět: Algoritmy (IAL) - FIT VUT v Brně
 * Úkol: c202 - Zásobník znaků v poli
 * Referenční implementace: Petr Přikryl, 1994
 * Vytvořil: Václav Topinka, září 2005
 * Úpravy: Kamil Jeřábek (září 2019), Daniel Dolejška (září 2021)
 */

#include "stack.h"
#include <stdlib.h>

/**
 * Provede inicializaci zásobníku - nastaví vrchol zásobníku.
 * Hodnoty v dynamickém poli neupravujte - po inicializaci
 * zásobníku jsou nedefinované.
 *
 * V případě, že funkce dostane jako parametr stack == NULL,
 * vrátí false jinak true
 * @param stack Ukazatel na strukturu zásobníku
 */
bool stack_unsigned_init( stack_unsigned_t *stack ) {
	// Kontrola parametru
	if(stack == NULL){
		return false;
	}

	// Alokace pro array
	stack->capacity = STACK_SIZE;
	stack->array = malloc(stack->capacity * sizeof(unsigned));
	// Kontrola alokace paměti
	if(stack->array == NULL){
		fprintf(stderr, "Failed allocating memory");
		return false;
	}
	// Nastavení hodnoty topIndex pro prázdný zásobník
	stack->topIndex = -1;
	return true;
}

/**
 * Vrací nenulovou hodnotu, je-li zásobník prázdný, jinak vrací hodnotu 0.
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 * @returns true v případě, že je zásobník prázdný, jinak false
 */
bool stack_unsigned_isempty( const stack_unsigned_t *stack ) {
	return (stack->topIndex == -1);
}

/**
 * Vrací znak z vrcholu zásobníku
 * Tato operace ale prvek z vrcholu zásobníku neodstraňuje.
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 */
unsigned stack_unsigned_top( const stack_unsigned_t *stack ) {
	// Kontrola prázdnosti zásobníku
	if(stack_unsigned_isempty(stack)){
		return 0;
	}

	// Vrácení prvku na vrcholu
	return stack->array[stack->topIndex];
}


/**
 * Odstraní prvek z vrcholu zásobníku. Pro ověření, zda je zásobník prázdný.
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 */
void stack_unsigned_pop( stack_unsigned_t *stack ) {
	// Kontrola prázdnosti zásobníku
	if(stack_unsigned_isempty(stack)){
		return;
	}

	// Odstranění prvku z vrcholu
	stack->topIndex--;
	return;
}


/**
 * Vloží znak na vrchol zásobníku. Pokud je zásobník naplnen z 3/4 kapacity
 * dojde automaticky k realokaci místa na dvojnásobek
 * @param stack Ukazatel na ukazatel na inicializovanou strukturu zásobníku
 * @param data Znak k vložení
 */
bool stack_unsigned_push( stack_unsigned_t **stack, unsigned data ){
	// Kontrola plnosti zásobníku a pripadne realokace
	if (((unsigned)((*stack)->topIndex) +1) >= (((*stack)->capacity) * 3/4)) {
		(*stack)->capacity = (*stack)->capacity * 2;
		unsigned *new = realloc((*stack)->array, (*stack)->capacity * sizeof(unsigned));
		if (new == NULL) {
			return false;
		}
		(*stack)->array = new;
	}
	// Přidání prvku na vrchol zásobníku
	(*stack)->topIndex++;
	(*stack)->array[(*stack)->topIndex] = data;
	return true;
}


/**
 * Zruší a uvolní dynamicky alokované prostředky struktury.
 * Uvede zásobník do prázdného stavu.
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 */
void stack_unsigned_dispose( stack_unsigned_t *stack ) {
	// Uvolnění pole dat a vyprázdnění zásobníku
	if (stack->array != NULL) {
		free(stack->array);
		stack->array = NULL;
	}
	stack->topIndex = -1;
	stack->capacity = 0;
	return;
}


/**
 * Provede inicializaci zásobníku - nastaví vrchol zásobníku.
 * Hodnoty v dynamickém poli neupravujte - po inicializaci
 * zásobníku jsou nedefinované.
 *
 * V případě, že funkce dostane jako parametr stack == NULL,
 * vrátí false jinak true
 * @param stack Ukazatel na strukturu zásobníku
 */
bool stack_ast_node_init( stack_ast_node_t *stack ) {
	// Kontrola parametru
	if(stack == NULL){
		
		return false;
	}
	// Alokace pro array
	stack->array = malloc(STACK_SIZE * sizeof(ast_node_t *));
	// Kontrola alokace paměti
	if(stack->array == NULL){
		fprintf(stderr, "Failed allocating memory");
		return false;
	}
	// Nastavení hodnoty topIndex pro prázdný zásobník
	stack->capacity = STACK_SIZE;
	stack->topIndex = -1;
	return true;
}

/**
 * Vrací nenulovou hodnotu, je-li zásobník prázdný, jinak vrací hodnotu 0.
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 * @returns true v případě, že je zásobník prázdný, jinak false
 */
bool stack_ast_node_isempty( const stack_ast_node_t *stack ) {
	return (stack->topIndex == -1);
}

/**
 * Vrací znak z vrcholu zásobníku
 * Tato operace ale prvek z vrcholu zásobníku neodstraňuje.
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 */
ast_node_t* stack_ast_node_top( const stack_ast_node_t *stack ) {
	// Kontrola prázdnosti zásobníku
	if(stack_ast_node_isempty(stack)){
		return 0;
	}

	// Vrácení prvku na vrcholu
	return stack->array[stack->topIndex];
}


/**
 * Odstraní prvek z vrcholu zásobníku. Pro ověření, zda je zásobník prázdný.
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 */
void stack_ast_node_pop( stack_ast_node_t *stack ) {
	// Kontrola prázdnosti zásobníku
	if(stack_ast_node_isempty(stack)){
		return;
	}

	// Odstranění prvku z vrcholu
	stack->topIndex--;
	return;
}


/**
 * Vloží znak na vrchol zásobníku. Pokud je zásobník naplnen z 3/4 kapacity
 * dojde automaticky k realokaci místa na dvojnásobek
 * @param stack Ukazatel na ukazatel na inicializovanou strukturu zásobníku
 * @param data Znak k vložení
 */
bool stack_ast_node_push( stack_ast_node_t **stack, ast_node_t* data ){
	// Kontrola plnosti zásobníku
	if (((unsigned)((*stack)->topIndex) +1) >= ((*stack)->capacity * 3/4)) {
		(*stack)->capacity = (*stack)->capacity * 2;
		ast_node_t **new = realloc((*stack)->array, (*stack)->capacity * sizeof(ast_node_t *));
		if (new == NULL) {
			return false;
		}
		(*stack)->array = new;
	}
	// Přidání prvku na vrchol zásobníku
	(*stack)->topIndex++;
	(*stack)->array[(*stack)->topIndex] = data;
	return true;
}


/**
 * Zruší a uvolní dynamicky alokované prostředky struktury.
 * Uvede zásobník do prázdného stavu.
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 */
void stack_ast_node_dispose( stack_ast_node_t *stack ) {
    // Uvolnění pole dat a vyprázdnění zásobníku
    if (stack->array != NULL) {
        free(stack->array);
        stack->array = NULL;
    }
    stack->topIndex = -1;
    stack->capacity = 0;
    return;
}
