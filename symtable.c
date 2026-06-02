/*
 * symtable.c - Hash tabulka s kvadratickým probingem
 * Autor: Šimon Janata (xjanats00)
 * IFJ 2025
 */

// Feature test makro pro POSIX.1-2008 standard (potřeba pro strdup)
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>  // malloc, free
#include <string.h>  // strcmp, strlen, strdup
#include <stdio.h>   // printf (debugging)
#include "symtable.h"


/**
 * Funkce pro výpočet hash hodnoty klíče.
 * Používá jednoduchý hashovací algoritmus (djb2).
 * 
 * @param key Ukazatel na řetězec klíče.
 * @param table_size Velikost hash tabulky (počet symbolů).
 * @return Index v rozsahu velikosti tabulky.
 */
static size_t get_hash(char* key, size_t table_size) {
    size_t hash = 5381; // Magická počáteční hodnota

    for (size_t i = 0; key[i] != '\0'; i++) {
        hash = hash * 33 + key[i];
    }

    return hash % table_size;
}


/**
 * Funkce pro nalezení slotu v hash tabulce pro daný klíč na který je možné vložit nový prvek.
 * Používá kvadratické probing pro řešení kolizí.
 * 
 * @param table Ukazatel na hash tabulku.
 * @param key Klíč (název symbolu).
 * @return Index slotu v tabulce nebo -1 pokud klíč již existuje (také při plné tabulce).
 */
static int find_slot_for_insert(ht_table_t* table, char* key) {
    size_t hash = get_hash(key, table->size);
    size_t i = 0;

    while (i < table->size) {
        // Výpočet indexu slotu pomocí kvadratického probingu
        size_t slot = (hash + i * i) % table->size;

        // Volný slot nalezen
        if (table->items[slot].status != SLOT_OCCUPIED) {
            return slot;
        }

        // Symbol s tímto klíčem již existuje
        if (strcmp(table->items[slot].key, key) == 0) {
            return -1;
        }

        i++;
    }

    // Tabulka je plná (nemělo by nastat díky resize)
    return -1;
}


/**
 * Funkce pro nalezení slotu v hash tabulce pro daný klíč při vyhledávání.
 * Používá kvadratické probing pro řešení kolizí.
 * 
 * @param table Ukazatel na hash tabulku.
 * @param key Klíč (název symbolu).
 * @return Index slotu v tabulce nebo -1 pokud klíč nebyl nalezen.
 */
static int find_slot_for_search(ht_table_t* table, char* key) {
    size_t hash = get_hash(key, table->size);
    size_t i = 0;

    while (i < table->size) {
        // Výpočet indexu slotu pomocí kvadratického probingu
        size_t slot = (hash + i * i) % table->size;

        // Nenalezeno
        if (table->items[slot].status == SLOT_EMPTY) {
            return -1;
        }

        // Slot s klíčem nalezen (kontroluje se zároveň, zda nebyl smazán)
        if (table->items[slot].status == SLOT_OCCUPIED && strcmp(table->items[slot].key, key) == 0) {
            return slot;
        }

        i++;
    }

    // Nenalezeno
    return -1;
}


/**
 * Funkce pro zvětšení velikosti hash tabulky.
 * Alokuje nové pole prvků a přerozdělí existující prvky přepočítáním jejich hash hodnot.
 * 
 * @param table Ukazatel na hash tabulku.
 * @return true pokud se zvětšení podařilo, jinak false.
 */
static bool symtable_resize(ht_table_t* table) {
    ht_item_t* old_items = table->items;
    size_t old_size = table->size;

    // Nová velikost je dvojnásobek plus jedna (vždy liché číslo)
    size_t new_size = old_size * 2 + 1;

    table->items = malloc(new_size * sizeof(ht_item_t));

    // Pokud se alokace nezdaří, obnovíme staré položky a vrátíme false
    if (!table->items) {
        table->items = old_items;
        return false;
    }

    table->size = new_size;
    table->count = 0;

    // Nastavení na počáteční hodnoty
    for (size_t i = 0; i < table->size; i++) {
        table->items[i].key = NULL;
        table->items[i].value = NULL;
        table->items[i].status = SLOT_EMPTY;
    }

    // Přerozdělení starých položek do nové tabulky
    for (size_t i = 0; i < old_size; i++) {
        if (old_items[i].status == SLOT_OCCUPIED) {
            int slot = find_slot_for_insert(table, old_items[i].key);

            table->items[slot].key = old_items[i].key;
            table->items[slot].value = old_items[i].value;
            table->items[slot].status = SLOT_OCCUPIED;

            table->count++;
        }
    }

    free(old_items);
    return true;
}


/**
 * Inicializace hash tabulky.
 * Alokuje paměť pro pole prvků.
 * 
 * @param table Ukazatel na hash tabulku.
 * @return true pokud se inicializace podařila, jinak false.
 */
bool symtable_init(ht_table_t* table) {
    table->size = SYMTABLE_INIT_SIZE;
    table->count = 0;

    table->items = malloc(table->size * sizeof(ht_item_t));

    if (!table->items) {
        return false;
    }

    // Inicializace položek tabulky
    for (size_t i = 0; i < table->size; i++) {
        table->items[i].key = NULL;
        table->items[i].value = NULL;
        table->items[i].insert_order = 0;
        table->items[i].status = SLOT_EMPTY;
    }

    return true;
}


/**
 * Uvolnění paměti hash tabulky.
 * 
 * @param table Ukazatel na hash tabulku.
 */
void symtable_dispose(ht_table_t* table) {
    if (!table) {
        return;
    }

    for (size_t i = 0; i < table->size; i++) {
        if (table->items[i].key != NULL) {
            free(table->items[i].key);
        }
    }

    free(table->items);

    table->items = NULL;
    table->size = 0;
    table->count = 0;
}


/**
 * Funkce pro vložení nového prvku do hash tabulky.
 * 
 * @param table Ukazatel na hash tabulku.
 * @param key Klíč (název symbolu).
 * @param value Hodnota (data symbolu).
 * @return true pokud se vložení podařilo, jinak false.
 */
bool symtable_insert(ht_table_t* table, char* key, void* value, size_t insert_order) {
    if (!table || !key) {
        return false;
    }

    // Resize pokud je potřeba
    if (table->count >= (table->size * SYMTABLE_LOAD_FACTOR)) {
        if (!symtable_resize(table)) {
            return false;
        }
    }

    // Najít slot pro vložení
    int slot = find_slot_for_insert(table, key);

    // Klíč v tabulce již existuje (nebo tabulka plná - nemělo by nastat díky resize)
    if (slot == -1) {
        return false;
    }

    // Pokud je slot označen jako smazaný, uvolníme starý klíč
    if (table->items[slot].status == SLOT_DELETED) {
        free(table->items[slot].key);
    }

    char* new_key = strdup(key);
    if (!new_key) {
        return false;
    }

    table->items[slot].key = new_key;
    table->items[slot].value = value;
    table->items[slot].insert_order = insert_order;
    table->items[slot].status = SLOT_OCCUPIED;

    table->count++;

    return true;
}


/**
 * Funkce pro vyhledání prvku v hash tabulce podle klíče.
 * 
 * @param table Ukazatel na hash tabulku.
 * @param key Klíč (název symbolu).
 * @return Ukazatel na hodnotu (data symbolu) nebo NULL pokud nenalezeno.
 */
void* symtable_search(ht_table_t* table, char* key) {
    if (!table || !key) {
        return NULL;
    }

    int slot = find_slot_for_search(table, key);

    // Nenalezeno
    if (slot == -1) {
        return NULL;
    }

    return table->items[slot].value;
}


/**
 * Funkce pro získání pořadí vložení symbolu podle klíče.
 * Volá se pouze pokud je jistota, že klíč existuje.
 * Proto neprobíhá kontrola existence.
 * 
 * @param table Ukazatel na hash tabulku.
 * @param key Klíč (název symbolu).
 * @return Pořadí vložení symbolu.
 */
size_t symtable_get_insert_order(ht_table_t* table, char* key) {
    int slot = find_slot_for_search(table, key);

    return table->items[slot].insert_order;
}


/**
 * Funkce pro ověření existence prvku v hash tabulce podle klíče.
 * 
 * @param table Ukazatel na hash tabulku.
 * @param key Klíč (název symbolu).
 * @return true pokud prvek existuje, jinak false.
 */
bool symtable_exists(ht_table_t* table, char* key) {
    if (!table || !key) {
        return false;
    }

    int slot = find_slot_for_search(table, key);
    return slot != -1;
}


/**
 * Funkce pro ověření existence funkce v hash tabulce podle prefixu (bez číslovky udávající počet parametrů).
 * 
 * @param table Ukazatel na hash tabulku.
 * @param func_prefix Prefix funkce (název bez koncovky).
 * @return true pokud funkce existuje, jinak false.
 */
bool symtable_function_exists(ht_table_t* table, char* func_prefix) {
    for (size_t i = 0; i < table->size; i++) {
        ht_item_t* item = &table->items[i];
        if (item->status == SLOT_OCCUPIED) {
            if (strncmp(item->key, func_prefix, strlen(func_prefix)) == 0) {
                return true;
            }
        }
    }
    
    return false;
}


/**
 * Funkce pro smazání prvku z hash tabulky podle klíče.
 * 
 * @param table Ukazatel na hash tabulku.
 * @param key Klíč (název symbolu).
 * @return true pokud se smazání podařilo, jinak false.
 */
bool symtable_delete(ht_table_t* table, char* key) {
    if (!table || !key) {
        return false;
    }

    int slot = find_slot_for_search(table, key);

    // Nenalezeno
    if (slot == -1) {
        return false;
    }

    table->items[slot].status = SLOT_DELETED;
    table->count--;

    return true;
}


/**
 * Funkce pro aktualizaci hodnoty prvku v hash tabulce podle klíče.
 * 
 * @param table Ukazatel na hash tabulku.
 * @param key Klíč (název symbolu).
 * @param value Nová hodnota (data symbolu).
 * @return true pokud se aktualizace podařila, jinak false.
 */
bool symtable_update(ht_table_t* table, char* key, void* value) {
    if (!table || !key) {
        return false;
    }

    int slot = find_slot_for_search(table, key);

    // Nenalezeno
    if (slot == -1) {
        return false;
    }

    table->items[slot].value = value;

    return true;
}


/**
 * Funkce pro vypsání obsahu hash tabulky (pro debugging).
 * Filtruje vestavěné funkce začínající na "Ifj?".
 * 
 * @param table Ukazatel na hash tabulku.
 */
void symtable_print(ht_table_t* table) {
    if (!table) {
        printf("Tabulka symbolů neexistuje!\n");
        return;
    }

    printf("=== Tabulka symbolů ===\n");
    printf("Velikost: %zu, Počet prvků: %zu, Zaplněnost: %.1f%%\n\n", table->size, table->count, ((float)table->count / table->size) * 100);

    size_t printed = 0;

    for (size_t i = 0; i < table->size; i++) {
        ht_item_t* item = &table->items[i];
        if (item->status == SLOT_OCCUPIED) {
            // Přeskočit vestavěné funkce
            if (strncmp(item->key, "Ifj?", 4) == 0) {
                continue;
            }
            
            printf("[%zu] (%zu) '%s' -> %p\n", i, item->insert_order, item->key, item->value);
            printed++;
        }
    }

    if (printed == 0) {
        printf("(tabulka neobsahuje žádné symboly)\n");
    }

    printf("======================\n");
}
