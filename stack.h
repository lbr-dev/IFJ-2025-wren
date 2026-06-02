#ifndef _STACK_H_
#define _STACK_H_

#include <stdio.h>
#include <stdbool.h>
#include "ast.h"

// Defaultní velikost stacku
#define STACK_SIZE 200

/** Celkový počet možných chyb. */
#define MAX_SERR    3
/** Chyba při Stack_Init. */
#define SERR_INIT   1
/** Chyba při Stack_Push. */
#define SERR_PUSH   2
/** Chyba při Stack_Top. */
#define SERR_TOP    3

/** ADT zásobník implementovaný v dynamickém poli. */
typedef struct {
	/** Pole pro uložení hodnot. */
	unsigned* array;
	/** Index prvku na vrcholu zásobníku. */
	int topIndex;
	/** Kapacita pro dynamické zvětšení. */
	unsigned capacity;
} stack_unsigned_t;

void stack_unsigned_error( int );

bool stack_unsigned_init( stack_unsigned_t * );

bool stack_unsigned_isempty( const stack_unsigned_t * );

bool stack_unsigned_isfull( const stack_unsigned_t * );

unsigned stack_unsigned_top( const stack_unsigned_t * );

void stack_unsigned_pop( stack_unsigned_t * );

bool stack_unsigned_push( stack_unsigned_t **, unsigned );

void stack_unsigned_dispose( stack_unsigned_t * );

/** ADT zásobník implementovaný v dynamickém poli. */
typedef struct {
	/** Pole pro uložení hodnot. */
	ast_node_t** array;
	/** Index prvku na vrcholu zásobníku. */
	int topIndex;
	/** Kapacita pro dynamické zvětšení. */
	unsigned capacity;
} stack_ast_node_t;

void stack_ast_node_error( int );

bool stack_ast_node_init( stack_ast_node_t * );

bool stack_ast_node_isempty( const stack_ast_node_t * );

bool stack_ast_node_isfull( const stack_ast_node_t * );

ast_node_t* stack_ast_node_top( const stack_ast_node_t * );

void stack_ast_node_pop( stack_ast_node_t * );

bool stack_ast_node_push( stack_ast_node_t **,  ast_node_t * );

void stack_ast_node_dispose( stack_ast_node_t * );

#endif