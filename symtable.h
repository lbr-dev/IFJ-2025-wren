#pragma once

#include <stdbool.h>
#include <stddef.h>

// Výchozí velikost hash tabulky
#define SYMTABLE_INIT_SIZE 101

// Poměr naplnění pro resize
#define SYMTABLE_LOAD_FACTOR 0.75

// Stav slotu v hash tabulce
typedef enum {
    SLOT_EMPTY,
    SLOT_OCCUPIED,
    SLOT_DELETED
} ht_slot_status_t;

// Položka v hash tabulce
typedef struct ht_item {
    char* key;                  // klíč (jméno identifikátoru)
    void* value;                // hodnota (data symbolu)
    size_t insert_order;        // pořadí vložení symbolu
    ht_slot_status_t status;    // stav slotu
} ht_item_t;

// Hash tabulka
typedef struct ht_table {
    ht_item_t* items;   // pole symbolů
    size_t size;        // velikost pole symbolů
    size_t count;       // aktuální počet prvků
} ht_table_t;

// Fuknce pro inicializaci a uvolnění hash tabulky
bool symtable_init(ht_table_t* table);
void symtable_dispose(ht_table_t* table);

// Funkce pro práci s hash tabulkou
bool symtable_insert(ht_table_t* table, char* key, void* value, size_t insert_order);
void* symtable_search(ht_table_t* table, char* key);
size_t symtable_get_insert_order(ht_table_t* table, char* key);
bool symtable_exists(ht_table_t* table, char* key);
bool symtable_function_exists(ht_table_t* table, char* func_prefix);
bool symtable_delete(ht_table_t* table, char* key);
bool symtable_update(ht_table_t* table, char* key, void* value);

// Debugging
void symtable_print(ht_table_t* table);
