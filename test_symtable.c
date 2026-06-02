/*
 * test_symtable.c - Automatické testy pro hash tabulku
 * Autor: GitHub Copilot
 * IFJ 2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "symtable.h"

// Pomocná struktura pro testovací data
typedef struct {
    int id;
    char name[50];
} test_data_t;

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

/**
 * Test 1: Základní inicializace a dispose
 */
void test_init_dispose() {
    TEST("Inicializace a uvolnění tabulky");
    
    ht_table_t table;
    
    // Inicializace
    bool init_result = symtable_init(&table);
    ASSERT(init_result == true, "Inicializace tabulky úspěšná");
    ASSERT(table.size == SYMTABLE_INIT_SIZE, "Velikost tabulky je správná");
    ASSERT(table.count == 0, "Počet prvků je 0");
    ASSERT(table.items != NULL, "Pole items je alokované");
    
    // Dispose
    symtable_dispose(&table);
    ASSERT(table.items == NULL, "Po dispose je items NULL");
    ASSERT(table.size == 0, "Po dispose je size 0");
    ASSERT(table.count == 0, "Po dispose je count 0");
}

/**
 * Test 2: Vložení a vyhledání jednoho prvku
 */
void test_insert_search_single() {
    TEST("Vložení a vyhledání jednoho prvku");
    
    ht_table_t table;
    symtable_init(&table);
    
    test_data_t data = {1, "test"};
    
    // Vložení
    bool insert_result = symtable_insert(&table, "key1", &data, 0);
    ASSERT(insert_result == true, "Vložení prvku úspěšné");
    ASSERT(table.count == 1, "Počet prvků je 1");
    
    // Vyhledání
    test_data_t* found = (test_data_t*)symtable_search(&table, "key1");
    ASSERT(found != NULL, "Prvek byl nalezen");
    ASSERT(found->id == 1, "ID prvku je správné");
    ASSERT(strcmp(found->name, "test") == 0, "Jméno prvku je správné");
    
    // Vyhledání neexistujícího
    void* not_found = symtable_search(&table, "nonexistent");
    ASSERT(not_found == NULL, "Neexistující prvek nebyl nalezen");
    
    symtable_dispose(&table);
}

/**
 * Test 3: Vložení duplicitního klíče
 */
void test_insert_duplicate() {
    TEST("Vložení duplicitního klíče");
    
    ht_table_t table;
    symtable_init(&table);
    
    test_data_t data1 = {1, "first"};
    test_data_t data2 = {2, "second"};
    
    // První vložení
    bool first_insert = symtable_insert(&table, "duplicate_key", &data1, 0);
    ASSERT(first_insert == true, "První vložení úspěšné");
    ASSERT(table.count == 1, "Počet prvků je 1");

    // Pokus o vložení duplicitního klíče
    bool second_insert = symtable_insert(&table, "duplicate_key", &data2, 1);
    ASSERT(second_insert == false, "Duplicitní vložení odmítnuto");
    ASSERT(table.count == 1, "Počet prvků stále 1");
    
    // Kontrola, že zůstala původní hodnota
    test_data_t* found = (test_data_t*)symtable_search(&table, "duplicate_key");
    ASSERT(found->id == 1, "Zůstala původní hodnota");
    
    symtable_dispose(&table);
}

/**
 * Test 4: Aktualizace existujícího prvku
 */
void test_update() {
    TEST("Aktualizace existujícího prvku");
    
    ht_table_t table;
    symtable_init(&table);
    
    test_data_t data1 = {1, "original"};
    test_data_t data2 = {2, "updated"};
    
    // Vložení
    symtable_insert(&table, "update_key", &data1, 0);
    
    // Aktualizace
    bool update_result = symtable_update(&table, "update_key", &data2);
    ASSERT(update_result == true, "Aktualizace úspěšná");
    
    // Kontrola nové hodnoty
    test_data_t* found = (test_data_t*)symtable_search(&table, "update_key");
    ASSERT(found->id == 2, "Hodnota byla aktualizována");
    ASSERT(strcmp(found->name, "updated") == 0, "Jméno bylo aktualizováno");
    
    // Pokus o aktualizaci neexistujícího
    bool update_nonexistent = symtable_update(&table, "nonexistent", &data2);
    ASSERT(update_nonexistent == false, "Aktualizace neexistujícího odmítnuta");
    
    symtable_dispose(&table);
}

/**
 * Test 5: Smazání prvku
 */
void test_delete() {
    TEST("Smazání prvku");
    
    ht_table_t table;
    symtable_init(&table);
    
    test_data_t data = {1, "to_delete"};
    
    // Vložení a smazání
    symtable_insert(&table, "delete_key", &data, 0);
    ASSERT(table.count == 1, "Po vložení počet 1");
    
    bool delete_result = symtable_delete(&table, "delete_key");
    ASSERT(delete_result == true, "Smazání úspěšné");
    ASSERT(table.count == 0, "Po smazání počet 0");
    
    // Kontrola, že prvek není nalezen
    void* found = symtable_search(&table, "delete_key");
    ASSERT(found == NULL, "Smazaný prvek není nalezen");
    
    // Pokus o smazání neexistujícího
    bool delete_nonexistent = symtable_delete(&table, "nonexistent");
    ASSERT(delete_nonexistent == false, "Smazání neexistujícího odmítnuto");
    
    symtable_dispose(&table);
}

/**
 * Test 6: Vložení více prvků
 */
void test_multiple_inserts() {
    TEST("Vložení více prvků");
    
    ht_table_t table;
    symtable_init(&table);
    
    #define NUM_ITEMS 50
    test_data_t items[NUM_ITEMS];
    char keys[NUM_ITEMS][20];
    
    // Vložení prvků
    for (int i = 0; i < NUM_ITEMS; i++) {
        items[i].id = i;
        snprintf(items[i].name, sizeof(items[i].name), "item_%d", i);
        snprintf(keys[i], sizeof(keys[i]), "key_%d", i);
        
        bool result = symtable_insert(&table, keys[i], &items[i], (size_t)i);
        ASSERT(result == true, "Vložení prvku úspěšné");
    }
    
    ASSERT(table.count == NUM_ITEMS, "Počet prvků je správný");
    
    // Kontrola všech prvků
    int found_count = 0;
    for (int i = 0; i < NUM_ITEMS; i++) {
        test_data_t* found = (test_data_t*)symtable_search(&table, keys[i]);
        if (found != NULL && found->id == i) {
            found_count++;
        }
    }
    ASSERT(found_count == NUM_ITEMS, "Všechny prvky byly nalezeny");
    
    symtable_dispose(&table);
}

/**
 * Test 7: Test resize funkcionality
 */
void test_resize() {
    TEST("Automatický resize tabulky");
    
    ht_table_t table;
    symtable_init(&table);
    
    size_t initial_size = table.size;
    printf("  Počáteční velikost: %zu\n", initial_size);
    
    // Vložení prvků až do resize
    size_t num_items = (size_t)(initial_size * SYMTABLE_LOAD_FACTOR) + 10;
    
    for (size_t i = 0; i < num_items; i++) {
        char key[20];
        snprintf(key, sizeof(key), "resize_key_%zu", i);
        
        int* value = malloc(sizeof(int));
        *value = (int)i;
        
        bool result = symtable_insert(&table, key, value, i);
        ASSERT(result == true, "Vložení před/po resize úspěšné");
    }
    
    printf("  Nová velikost: %zu\n", table.size);
    ASSERT(table.size > initial_size, "Tabulka byla zvětšena");
    ASSERT(table.count == num_items, "Všechny prvky jsou v tabulce");
    
    // Kontrola, že všechny prvky jsou stále dostupné
    size_t found_count = 0;
    for (size_t i = 0; i < num_items; i++) {
        char key[20];
        snprintf(key, sizeof(key), "resize_key_%zu", i);
        
        int* found = (int*)symtable_search(&table, key);
        if (found != NULL && *found == (int)i) {
            found_count++;
        }
    }
    ASSERT(found_count == num_items, "Všechny prvky dostupné po resize");
    
    // Uklizení
    for (size_t i = 0; i < num_items; i++) {
        char key[20];
        snprintf(key, sizeof(key), "resize_key_%zu", i);
        int* value = (int*)symtable_search(&table, key);
        if (value) free(value);
    }
    
    symtable_dispose(&table);
}

/**
 * Test 8: Smazání a opětovné vložení
 */
void test_delete_reinsert() {
    TEST("Smazání a opětovné vložení");
    
    ht_table_t table;
    symtable_init(&table);
    
    test_data_t data1 = {1, "first"};
    test_data_t data2 = {2, "second"};
    
    // Vložení, smazání, opětovné vložení
    symtable_insert(&table, "reinsert_key", &data1, 0);
    symtable_delete(&table, "reinsert_key");

    bool reinsert = symtable_insert(&table, "reinsert_key", &data2, 0);
    ASSERT(reinsert == true, "Opětovné vložení úspěšné");
    
    test_data_t* found = (test_data_t*)symtable_search(&table, "reinsert_key");
    ASSERT(found != NULL, "Prvek nalezen");
    ASSERT(found->id == 2, "Nová hodnota je správná");
    
    symtable_dispose(&table);
}

/**
 * Test 9: Testování kolizí (klíče s podobným hashem)
 */
void test_collisions() {
    TEST("Zpracování kolizí");
    
    ht_table_t table;
    symtable_init(&table);
    
    // Vložení prvků, které mohou způsobit kolize
    char* collision_keys[] = {
        "abc", "bca", "cab",
        "test1", "test2", "test3",
        "collision_a", "collision_b", "collision_c"
    };
    int num_keys = sizeof(collision_keys) / sizeof(collision_keys[0]);
    
    // Vložení
    for (int i = 0; i < num_keys; i++) {
        int* value = malloc(sizeof(int));
        *value = i;
        bool result = symtable_insert(&table, collision_keys[i], value, (size_t)i);
        ASSERT(result == true, "Vložení s možnou kolizí úspěšné");
    }
    
    // Vyhledání všech
    int found_count = 0;
    for (int i = 0; i < num_keys; i++) {
        int* found = (int*)symtable_search(&table, collision_keys[i]);
        if (found != NULL && *found == i) {
            found_count++;
        }
    }
    ASSERT(found_count == num_keys, "Všechny prvky s kolizemi nalezeny");
    
    // Uklizení
    for (int i = 0; i < num_keys; i++) {
        int* value = (int*)symtable_search(&table, collision_keys[i]);
        if (value) free(value);
    }
    
    symtable_dispose(&table);
}

/**
 * Test 10: Práce s NULL ukazateli
 */
void test_null_handling() {
    TEST("Ošetření NULL ukazatelů");
    
    ht_table_t table;
    symtable_init(&table);
    
    // Vložení s NULL klíčem
    bool insert_null_key = symtable_insert(&table, NULL, (void*)123, 0);
    ASSERT(insert_null_key == false, "Vložení s NULL klíčem odmítnuto");
    
    // Vyhledání s NULL klíčem
    void* search_null_key = symtable_search(&table, NULL);
    ASSERT(search_null_key == NULL, "Vyhledání s NULL klíčem vrací NULL");
    
    // Smazání s NULL klíčem
    bool delete_null_key = symtable_delete(&table, NULL);
    ASSERT(delete_null_key == false, "Smazání s NULL klíčem odmítnuto");
    
    // Update s NULL klíčem
    bool update_null_key = symtable_update(&table, NULL, (void*)456);
    ASSERT(update_null_key == false, "Update s NULL klíčem odmítnut");
    
    // Dispose s NULL tabulkou
    symtable_dispose(NULL);
    ASSERT(true, "Dispose s NULL tabulkou nepadá");
    
    symtable_dispose(&table);
}

/**
 * Hlavní funkce - spuštění všech testů
 */
int main() {
    printf("╔═══════════════════════════════════════╗\n");
    printf("║  Test Hash Tabulky - IFJ 2025        ║\n");
    printf("╚═══════════════════════════════════════╝\n");
    
    test_init_dispose();
    test_insert_search_single();
    test_insert_duplicate();
    test_update();
    test_delete();
    test_multiple_inserts();
    test_resize();
    test_delete_reinsert();
    test_collisions();
    test_null_handling();
    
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
