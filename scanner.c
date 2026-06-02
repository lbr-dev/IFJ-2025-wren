/*
 * LEXIKÁLNY ANALYZÁTOR IFJ 2025
 * Autor: Ľubor Pačaj (xpacajl00)
*/

#include <stddef.h>
#include <stdio.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "scanner.h"
#include "ast.h"


// Aktualne citany znak
static int current_char;

// Dvojice keywordy a ich typ
typedef struct {
    const char* keyword;
    token_type_t type;
}keyword_table_t;

// Dvojice keyword a ich token type
// (zakazane ako nazov premennych)
static const keyword_table_t KEYWORDS[] = {
    // Prolog a kostra
    {"import", TOK_PR_IMPORT},
    {"class", TOK_PR_CLASS},
    // Mozu mat potencialne iny vyznam ako prolog
    {"for", TOK_FOR},
    {"Ifj", TOK_IFJ},
    // Podmienky
    {"if", TOK_IF},
    {"else", TOK_ELSE},
    // Cykly
    {"while", TOK_WHILE},
    {"in", TOK_IN},
    {"break", TOK_BREAK},
    {"continue", TOK_CONTINUE},
    // Funkcie
    {"static", TOK_STATIC},
    {"return", TOK_RETURN},
    // Datove typy pre porovnanie
    {"Num", TOK_NUM_C},
    {"String", TOK_STRING_C},
    {"Null", TOK_NULL_C},
    // Operator
    {"is", TOK_IS},
    // Hodnota null
    {"null", TOK_NULL},
    // Premenna
    {"var", TOK_VAR},
    {NULL, TOK_ERR_NO}
};

// Znaky ktore ukoncuju citanie (separatory)
static const int READ_END[] = {
    '+', // moze mat viac vyznamov (osetrene)
    '-', // moze mat viac vyznamov (osetrene)
    '*',
    '/',
    '=', // moze mat viac vyznamov (osetrene)
    '!', // moze mat viac vyznamov (osetrene)
    '<', // moze mat viac vyznamov (osetrene)
    '>', // moze mat viac vyznamov (osetrene)
    '.', // moze mat viac vyznamov (osetrene)
    ',',
    '(',
    ')',
    '{',
    '}',
};

// +/-/*... bez = ! < >
static token_type_t single_separator(int c) {
    switch (c) {
        case '+': return TOK_PLUS;
        case '-': return TOK_MINUS;
        case '*': return TOK_MUL;
        case '/': return TOK_DIV;
        //case '.': return TOK_DOT; FOR CYKLUS UPRAVA
        case ',': return TOK_COMMA;
        case '(': return TOK_LPAREN;
        case ')': return TOK_RPAREN;
        case '{': return TOK_LBRACE;
        case '}': return TOK_RBRACE;
        default: return TOK_ERR_NO;
    }
}


//DYNAMICKY BUFFER FUNKCIE:

/**
 * @brief Inicializuje dynamicky buffer
 * @return Ukazatel na strukturu buffera alebo NULL pri chybe malloc
*/
dyn_buff_t* dyn_buff_init() {
    dyn_buff_t* buffer = malloc(sizeof(dyn_buff_t));
    if (buffer == NULL){
        return NULL;
    }
    buffer->idx = 0;
    buffer->capacity = DEF_STRING_SIZE;
    buffer->data = malloc(sizeof(char)*DEF_STRING_SIZE);
    if (buffer->data == NULL) {
        free (buffer);
        return NULL;
    }
    return buffer;
}

/**
 * @brief Uvolni dynamicy buffer
 * @param buffer Ukazatel na buffer
 * @return true/false podla uspechu
*/
bool dyn_buff_free(dyn_buff_t* buffer) {
    // Ak zly ptr chyba
    if (buffer == NULL) {
        return false;
    }
    free(buffer->data);
    free(buffer);
    return true;
}

/**
 * @brief Prida znak do buffera
 * V pripade potreby sa automaticky zvacsi (realloc)
 * @param c Znak pre pridanie
 * @param buffer Ukazatel na buffer
 * @return true/false podla uspechu (false chyba realloc)
*/
bool dyn_buff_add(char c, dyn_buff_t* buffer) {
    // Pokial je naplneny do 3/4 zvacsi sa
    if (buffer->idx >= buffer->capacity * 3/4) {
        size_t larger_capacity = buffer->capacity * 2;
        char* larger_data = realloc(buffer->data, larger_capacity);
        // Chyba realokacie
        if (larger_data == NULL){
            return false;
        }
        buffer->data = larger_data;
        buffer->capacity = larger_capacity;
    }
    buffer->data[buffer->idx] = c;
    buffer->idx++;
    return true;
}


/**
 * @brief Inicializacia dynamickeho pola ukazatelov
 * @return Ukazatel na strukturu alebo NULL pri chybe
 */
dyn_ptr_arr_t* dyn_ptr_arr_init() {
    dyn_ptr_arr_t* buffer = malloc(sizeof(dyn_ptr_arr_t));
    if (buffer == NULL){
        return NULL;
    }
    buffer->idx = 0;
    buffer->capacity = DEF_STRING_SIZE;
    buffer->data = malloc(sizeof(char*) * DEF_STRING_SIZE);
    if (buffer->data == NULL) {
        free (buffer);
        return NULL;
    }
    return buffer;
}

// 
/**
 * @brief Uvolnenie dynamickeho pola ukazatelov
 * @note Neuvolnuje objekty v poli, len samotne pole
 * @param buffer Ukazatel na buffer
 * @return true/false podla uspechu
*/
bool dyn_ptr_arr_free(dyn_ptr_arr_t* buffer) {
    // Ak zly ptr chyba
    if (buffer == NULL) {
        return false;
    }
    free(buffer->data);
    free(buffer);
    return true;
}

/**
 * @brief Pridanie pointru do dynamickeho pola ukazatelov
 * V pripade potreby sa automaticky zvacsi (realloc)
 * @param c Pointer pre pridanie
 * @param buffer Ukazatel na buffer
 * @return true/false podla uspechu (false chyba realloc)
*/
bool dyn_ptr_arr_add(char* c, dyn_ptr_arr_t* buffer) {
    // Pokial je naplneny do 3/4 zvacsi sa
    if (buffer->idx >= buffer->capacity * 3/4) {
        size_t larger_capacity = buffer->capacity * 2;
        // Realokacia
        char** larger_data = realloc(buffer->data, sizeof(char*) * larger_capacity);
        if (larger_data == NULL){
            return false;
        }
        buffer->data = larger_data;
        buffer->capacity = larger_capacity;
    }
    buffer->data[buffer->idx] = c;
    buffer->idx++;
    return true;
}
/**
 * @brief Vlozenie na konkrétny index do dynamickeho pola ukazatelov
 * V pripade potreby sa automaticky zvacsi (realloc)
 * @param c Pointer pre pridanie
 * @param index Index pre pridanie
 * @param buffer Ukazatel na buffer
 * @return true/false podla uspechu (false chyba realloc)
*/
bool dyn_ptr_arr_insert(char* c, int index, dyn_ptr_arr_t* buffer) {
    // Pokial je naplney do 3/4, zvacsi sa 
    if (buffer->idx >= buffer->capacity * 3/4) {
        size_t larger_capacity = buffer->capacity * 2;
        // Realokacia
        char** larger_data = realloc(buffer->data, sizeof(char*) * larger_capacity);
        if (larger_data == NULL){
            return false;
        }
        buffer->data = larger_data;
        buffer->capacity = larger_capacity;
    }
    // Posunoute starych dat
    memmove(buffer->data + index + 1, buffer->data + index, (buffer->idx - index) * sizeof(char*));
    // Vlozenie na uvonene miesto
    buffer->data[index] = c;
    buffer->idx++;
    return true;
}


// FUNKCIE NA PRACU S TOKENMI:

/**
 * @brief Alokuje novy token a nastavi jeho typ
 * @param type Typ tokenu.
 * @return Ukazatel na token alebo NULL pri chybe alokacie
 */
token_t* allocate_token(token_type_t type) {
    token_t* token = calloc(1, sizeof(token_t));
    if (token == NULL) {
        return NULL;
    }
    token->type = type;
    return token;
}

// Vrati True pokial sa podarilo dealokovat token
// Vrati False pokial bol ptr NULL
/**
 * @brief Delokuje token a jeho data (ak ma)
 * @param token Ukazatel na token
 * @return true/false podla uspechu
 */
bool free_token(token_t* token) {
    if (token == NULL) {
        return false;
    }
    // Dealokuje iba typy tokenov co maju .string a neNULL
    if ((token->type == TOK_STRING ||
        token->type == TOK_IDENTIF ||
        token->type == TOK_GLOB_VAR) &&
        token->data.string != NULL) {
            free(token->data.string);
    }
    // Dealokuje pointery na AST node u tokenů, které je mají
    if (token->type == TOK_NTERM_EXPR)
        ast_tree_dispose(token->data.ast_node);
    free (token);
    return true;
}



// POMOCNE FUNKCIE NA NACITAVANIE VSTUPU:

/**
 * @brief Nacita dalsi char zo vstupu
 */
static void next_char() {
    current_char = getchar();
}

/**
 * @brief Pozrie na nasledujuci znak bez jeho nacitavania
 * @return Znak
 */
static int next_is() {
    int next = getchar();
    ungetc(next,stdin);
    return next;
}

/**
 * @brief Pozrie dopredu o dva na znak bez jeho nacitavania
 * @return Znak
 */
static int next_next_is() {
    int next = getchar();
    int next_next = getchar();
    ungetc(next_next, stdin);
    ungetc(next, stdin);
    return next_next;
}

// POMOCNE FUNCKIE NA ZISTOVANIE ZNAKOV:

/**
 * @brief Zisti ci je biely znak (okrem newline).
 * Wraper na isspace aby nedetekoval newline ako biely znak
 * @return true/false
 */
static bool is_space(int c) {
    if ((isspace(c)) && c != '\n'){
        return true;
    }
    return false;
}

/**
 * @brief Zisti ci je newline "\n"
 * @return true/false
 */
static bool is_newline(int c) {
    if (c == '\n'){
        return true;
    }
    return false;
}

/**
 * @brief Zisti ci je hex znak cislo/a-f/A-F
 * @return true/false
 */
static bool is_hex(int c) {
    if (('0' <= c && c <= '9') ||
        ('A' <= c && c <= 'F') ||
        ('a' <= c && c <= 'f')) {
            return true;
        }
    return false;
}

/**
 * @brief Zisti ci je terminator (znak oddelujuci tokeny)
 * @return true/false
 */
static bool is_terminator(int c) {
    for (int i = 0; i < READ_END_SIZE; i++) {
        if (c == READ_END[i]){
            return true;
        }
    }
    if (is_space(c) || is_newline(c) || c == EOF){
        return true;
    }
    return false;
}


/**
 * @brief Zisti ci je float symbol ./e/E
 * @return true/false
 */
static bool is_float_symbol(int c) {
    bool value = false;
    if (c == '.' || c == 'e' || c == 'E'){
        value = true;
    }
    return value;
}


// POMOCNE FUNKCIE NA SKENOVANIE VSTUPU

/**
 * @brief Spracuvava cisla int, hex int, float/exponent
 * @return Ukazatel na token TOK_NUM_INT, TOK_NUM_FLOAT, TOK_ERR_LEX alebo NULL.
 */
static token_t* scan_numbers() {
    // Inicializacia dynamickeho bufferu na cisla
    dyn_buff_t* buffer = dyn_buff_init();
    if (buffer == NULL) {
        return NULL;
    }

    // Zapise 1. znak(cislo)
    if (!dyn_buff_add(current_char, buffer)) {
        dyn_buff_free(buffer);
        return NULL;
    }
    // Ak je iba jedno cislo konci a vracia
    if((is_terminator(next_is())) && (!is_float_symbol(next_is()))) {
        // Zapise ukoncovaci string
        if (!dyn_buff_add('\0', buffer)) {
            dyn_buff_free(buffer);
            return NULL;
        }
        // Alokacia tokenu a vratenie 
        token_t* token = allocate_token(TOK_NUM_INT);
        if (token == NULL) {
            dyn_buff_free(buffer);
            return token;
        }
        token->data.num_int = strtoll(buffer->data, NULL, 10);
        dyn_buff_free(buffer);
        return token;
    }


    // Ak je HEX 0x"nieco"
    if (current_char == '0' && next_is() == 'x') {
        next_char(); // nacita x
        // Zapise x a riesi HEX
        if (!dyn_buff_add(current_char, buffer)) {
            dyn_buff_free(buffer);
            return NULL;
        }
        // Ide sa cely zvysok zapisat dalsie musi byt hex
        if (!is_hex(next_is())) {
            dyn_buff_free(buffer);
            return allocate_token(TOK_ERR_LEX);
        }
        // pokial nedoslojde az po posledny terminator zapisuje
        while (!is_terminator(next_is())) {
            // je hex zapise
            if (is_hex(next_is())) {
                // Zapise znak
                next_char();
                if (!dyn_buff_add(current_char, buffer)) {
                    dyn_buff_free(buffer);
                    return NULL;
                }
            }
            //bolo nieco ine ako hex a terminator chyba
            else {
                dyn_buff_free(buffer);
                return allocate_token(TOK_ERR_LEX);}
        }
        // Specialne riesenie bodky (nesmie byt ako posledne pri hex inte)
        // Pretoze is_terminator vracia potencialne aj .
        if (next_is() == '.') {
            // FOR extension ...
            // je len jedna bodka a nieco divne
            if (next_next_is() != '.') {
                dyn_buff_free(buffer);
                return allocate_token(TOK_ERR_LEX);
            }
        }
        // Prekonvertuje a posle token
        token_t* token = allocate_token(TOK_NUM_INT);
        // Zapise ukoncovaci string
        if (!dyn_buff_add('\0', buffer)) {
            dyn_buff_free(buffer);
            return NULL;
        }
        token->data.num_int = strtoll(buffer->data, NULL, 16);
        dyn_buff_free(buffer);
        return token;
    }

    // Zapisuj cisla zatial nevie ci int alebo float
    while ((isdigit(next_is()))) {
        next_char();
        if (!dyn_buff_add(current_char, buffer)) {
            dyn_buff_free(buffer);
            return NULL;
        }
    }

    // Vrati cislo int ak nie je float
    // FOR moze byt ale dalsie ..
    if ( (is_terminator(next_is())) &&
         ( !(is_float_symbol(next_is())) || ( (next_is() == '.') && (next_next_is() == '.') ) )) {
        // Nesmie byt 0 na zaciatku INTu (ak nie je samostatna)
        if (buffer->data[0] == '0' && buffer->idx > 1){
            dyn_buff_free(buffer);
            return allocate_token(TOK_ERR_LEX);
        }
        // Zapise ukoncovac stringu
        if (!dyn_buff_add('\0', buffer)) {
            dyn_buff_free(buffer);
            return NULL;
        }

        token_t* token = allocate_token(TOK_NUM_INT);
        token->data.num_int = strtoll(buffer->data, NULL, 10);
        // Kontrola privelkeho cisla
        if (errno == ERANGE){
            free_token(token);
            dyn_buff_free(buffer);
            return allocate_token(TOK_ERR_LEX);
        }
        dyn_buff_free(buffer);
        return token;
    }

    // Vyzera ze je float (ked je ./e/E je to float)
    else if (is_float_symbol(next_is())) {
        // Kontrola ci to nie je .. alebo ... (range operatory)
        if (next_is() == '.' && (next_next_is() == '.')) {
            // Je to range operator vrati INT
            if (!dyn_buff_add('\0', buffer)) {
                dyn_buff_free(buffer);
                return NULL;
            }
            token_t* token = allocate_token(TOK_NUM_INT);
            errno = 0; // Pre kontrolu pretecenia cisel
            token->data.num_int = strtoll(buffer->data, NULL, 10);
            // Kontrola privelkeho cisla
            if (errno == ERANGE){
                free_token(token);
                dyn_buff_free(buffer);
                return allocate_token(TOK_ERR_LEX);
            }
            dyn_buff_free(buffer);
            return token;
        }
        next_char();
        // zapise ./e/E
        if (!dyn_buff_add(current_char, buffer)) {
            dyn_buff_free(buffer);
            return NULL;
        }
        // Osetrenie aby nebolo viac znakov ./e/E
        bool has_dot = false;

        // ".cislo" + potencialne "Ecislo"
        if (current_char == '.'){
            // za bodkou musi byt cislo (range operator uz vyrieseny)
            if (!isdigit(next_is())) {
                return allocate_token(TOK_ERR_LEX);
            }
            has_dot = true;
            // zapisuje cisla
            while (isdigit(next_is())){
                next_char();
                if (!dyn_buff_add(current_char, buffer)) {
                    dyn_buff_free(buffer);
                    return NULL;
                }
            }
            // moze byt E
            if (next_is() == 'E' || next_is() == 'e') {
                // zapise E
                next_char();
                if (!dyn_buff_add(current_char, buffer)) {
                    dyn_buff_free(buffer);
                    return NULL;
                }
                //Optional + - hned za E
                if (next_is() == '+' || next_is() == '-'){
                    next_char();
                    // zapise
                    if (!dyn_buff_add(current_char, buffer)) {
                        dyn_buff_free(buffer);
                        return NULL;
                    }
                }
                // musi byt cislo po E(+/-)
                if (!isdigit(next_is())) {
                    dyn_buff_free(buffer);
                    return allocate_token(TOK_ERR_LEX);
                }
                // zapisuje cisla uz po koniec
                while (isdigit(next_is())){
                    next_char();
                    if (!dyn_buff_add(current_char, buffer)) {
                        dyn_buff_free(buffer);
                        return NULL;
                    }
                }
            }
        }

        // alternativa iba "cilso E" bez .
        else if(current_char == 'E' || current_char == 'e') {
            //Optional + -
            if (next_is() == '+' || next_is() == '-'){
                next_char();
                // zapise
                if (!dyn_buff_add(current_char, buffer)) {
                    dyn_buff_free(buffer);
                    return NULL;
                }
            }
            // za E(+/-) musi byt cislo
            if (!isdigit(next_is())) {
                dyn_buff_free(buffer);
                return allocate_token(TOK_ERR_LEX);
            }
            // zapisuje cisla uz po koniec
            while (isdigit(next_is())){
                next_char();
                if (!dyn_buff_add(current_char, buffer)) {
                    dyn_buff_free(buffer);
                    return NULL;
                }
            }
        }

        // overenie ze nezacina nulou
        if (has_dot && buffer->data[0] == '0' && isdigit(buffer->data[1])){
            dyn_buff_free(buffer);
            return allocate_token(TOK_ERR_LEX);
        }

        // Na konci floatu moze byt len terminator vratane +- ale bez bodky
        if ((next_is() != '.') && is_terminator(next_is())) {
            if (!dyn_buff_add('\0', buffer)) {
                dyn_buff_free(buffer);
                return NULL;
            }
            token_t* token = allocate_token(TOK_NUM_FLOAT);
            errno = 0; // Pre kontrolu pretecenia cisel
            token->data.num_float = strtod(buffer->data, NULL);
            // Kontrola privelkeho cisla
            if (errno == ERANGE){
                free_token(token);
                dyn_buff_free(buffer);
                return allocate_token(TOK_ERR_LEX);
            }
            dyn_buff_free(buffer);
            return token;
        }
    }
    // Hocico ine je chyba
    dyn_buff_free(buffer);
    return allocate_token(TOK_ERR_LEX);
}

/**
 * @brief Skontroluje ci je separator a vrati jeho TOKEN_TYPE
 * Riesi aj viacznakove (==, <=, >= )
 * @return TOKEN_TYPE najdeneho alebo TOK_ERR_LEX alebo TOK_NO (nejedna sa o separator)
 */
static token_type_t check_separator(int c) {
    switch (c) {
        case '=':
            if(next_is() == '='){
                next_char();
                return TOK_EQ; // ==
            }
            else {
               return TOK_ASSIGN; // =
            }
        case '<':
            if(next_is() == '='){
                next_char();
                return TOK_SMALLER_EQ; // <=
            }
            else {
               return TOK_SMALLER; // <
            }
        case '>':
            if(next_is() == '='){
                next_char();
                return TOK_GREATER_EQ; // >=
            }
            else {
               return TOK_GREATER; // >
            }
        // EXTENSION "FOR" BODKY
        case '.':
            if (next_is() == '.'){
                // Je ..
                next_char();
                if (next_is() == '.'){
                    // Je ...
                    next_char();
                    return TOK_3DOT;
                }
                else {
                    return TOK_2DOT;
                }
            }
            // Je .
            else {
                return TOK_DOT;
            }
        case '!':
            if(next_is() == '='){
                next_char();
                return TOK_NEQ; // !=
            }
            else {
                // NOT OPERATOR NIE JE V IFJ CODE
               return TOK_ERR_LEX; // !
            }
        default:
            return TOK_ERR_NO;
        }
}


/**
 * @brief Spracuje globalnu premennu (lexer uz pri volani detekoval _)
 * Kontroluje povinny prefix "__" a validne znaky
 * @return Token TOK_GLOB_VAR alebo TOK_ERR_LEX alebo NULL (chyba alokacie)
 */
static token_t* check_global() {
    dyn_buff_t* buffer = dyn_buff_init();
    if (buffer == NULL) {
        return NULL;
    }
    
    if (!dyn_buff_add(current_char, buffer)) {
        dyn_buff_free(buffer);
        return NULL;
    }
    
    // Musi zacinat dvoma __
    if (next_is() != '_'){
        dyn_buff_free(buffer);
        return allocate_token(TOK_ERR_LEX);
    }
    next_char();
    if (!dyn_buff_add(current_char, buffer)) {
        dyn_buff_free(buffer);
        return NULL;
    }
    
    // Musi mat nejaky nazov _ pismeno alebo cislo
    if (next_is() != '_' && !isalnum(next_is())) {
        dyn_buff_free(buffer);
        return allocate_token(TOK_ERR_LEX);
    }
    // pokial su povovlene znaky tak je to glob
    while (next_is() == '_' || isalnum(next_is())) {
        next_char();
        if(!dyn_buff_add(current_char, buffer)) {
            dyn_buff_free(buffer);
            return NULL;
        }
    }
    // Musi bys spravne oddelene
    if (!is_terminator(next_is())) {
        dyn_buff_free(buffer);
        return allocate_token(TOK_ERR_LEX);
    }
    
    // Ukonci string
    if (!dyn_buff_add('\0', buffer)) {
        dyn_buff_free(buffer);
        return NULL;
    }
    
    // Zapise sa lebo je za nim spravne terminator nejaky
    token_t* token = allocate_token(TOK_GLOB_VAR);
    token->data.string = strdup(buffer->data); // Nazov
    dyn_buff_free(buffer);
    if (token->data.string == NULL) {
        free(token);
        return NULL;// chyba interna
    }
    return token;
}


// Vytvori novy identifikator
// Pokial sa matchol s keywordom a mal separator tak je keyword
/**
 * @brief Spracuje identifikator alebo potenciany keyword
 * Nacita validny, a porovna s keywordom 
 * @return Token typu TOK_IDENTIF, TOK_nejaky_keyword alebo NULL (chyba alokacie)
 */
static token_t* scan_identif() {
    dyn_buff_t* buffer = dyn_buff_init();
    if (buffer == NULL) {
        return NULL;
    }
    
    // Prida prvy znak na buffer
    if (!dyn_buff_add(current_char, buffer)) {
        dyn_buff_free(buffer);
        return NULL;
    }
    
    // Pokial nedojde na terminator zapisuje do stringu
    while (!is_terminator(next_is())) {
        // Pokial to nie je ani cislo ani pismeno ani _ ani terminator
        // Konci (nejaka blbost)
        if (!(isalnum(next_is())) && (next_is() != '_')){
            dyn_buff_free(buffer);
            return allocate_token(TOK_ERR_LEX);
        }
        // Ak su to validne znaky tak zapisuje
        next_char();
        if (!dyn_buff_add(current_char, buffer)) {
            dyn_buff_free(buffer);
            return NULL;
        }
    }
    
    // Ukonci string
    if (!dyn_buff_add('\0', buffer)) {
        dyn_buff_free(buffer);
        return NULL;
    }

    // Porovna ho so vsetkymi identifikatormi
    for (int i=0; KEYWORDS[i].keyword != NULL; i++){
        // Pokial sa zhoduje
        if (strcmp(KEYWORDS[i].keyword, buffer->data) == 0){
            // Vytvori token o ktory sa jednalo a posle ho
            dyn_buff_free(buffer);
            return allocate_token(KEYWORDS[i].type);
        }
    }
    // Ak nebol keyword a splnuje identifikator
    token_t* token = allocate_token(TOK_IDENTIF);
    token->data.string = strdup(buffer->data); // Nazov
    dyn_buff_free(buffer);
    if (token->data.string == NULL) {
        free(token);
        return NULL;// chyba interna
    }
    return token;
}


/**
 * @brief Preskoci blokove komentare 
 * Podporuje vnorene komentare
 * @return Rekurzivne vysledok get_next_token() po komentari
 */
token_t* scan_comments(){
    next_char(); //nacita detekovanu *
    int depth = 1; //moznost vnorenych
    // prechadza kym nenajde protikomentare */
    while (depth > 0) {
        next_char();
        if (current_char == EOF) {
            return allocate_token(TOK_ERR_LEX);
        }
        // naslo postupnost /*
        if (current_char == '/' && next_is() == '*') {
            depth++;
            next_char(); // aby nedetekovalo 2x *
            continue;
        }
        // naslo protiklad */
        if (current_char == '*' && next_is() == '/') {
            next_char(); // aby nedetekovalo 2x /
            depth--;
            continue;
        }
    }
    // Skoncil spravne komentar vrat najblizsi token
    return get_next_token();
}

/**
 * @brief Spracuje jednoriadkove retazce
 * Riesi aj escape sekvvencie
 * Cita pokial nenarazi na newline alebo koniec stringu
 * @return Token TOK_STRING, TOK_ERR_LEX alebo NULL (chyba alokacie)
 */
static token_t* scan_string_single() {
    // Moze mat lubovolnu velkost takze dyn_buffer
    dyn_buff_t* buffer = dyn_buff_init();
    if (buffer == NULL){
        return NULL;
    }
    // Pokial nedojde na koniec zapisuje
    while (!is_newline(next_is()) && (next_is() != '"') && next_is() != EOF) {
        next_char(); // nacita ho
        // pokial je \ (escape sekvencia)
        if (current_char == '\\') {
            next_char();
            switch (current_char){
                case '"':
                    // prida s errhandlingom
                    if (!dyn_buff_add('"', buffer)) {
                        dyn_buff_free(buffer);
                        return NULL;
                    }
                    break;

                case 'n':
                    // prida s errhandlingom
                    if (!dyn_buff_add('\n', buffer)) {
                        dyn_buff_free(buffer);
                        return NULL;
                    }
                    break;

                case 'r':
                    // prida s errhandlingom
                    if (!dyn_buff_add('\r', buffer)) {
                        dyn_buff_free(buffer);
                        return NULL;
                    }
                    break;

                case 't':
                    // prida s errhandlingom
                    if (!dyn_buff_add('\t', buffer)) {
                        dyn_buff_free(buffer);
                        return NULL;
                    }
                    break;

                case '\\':
                    // prida s errhandlingom
                    if (!dyn_buff_add('\\', buffer)) {
                        dyn_buff_free(buffer);
                        return NULL;
                    }
                    break;

                case 'x':
                    next_char();// prida dalsi
                    // Musia byt dva hex znaky za nim
                    if (is_hex(current_char)&&is_hex(next_is())) {
                        char hex [3];
                        hex[0] = current_char;
                        next_char();
                        hex[1] = current_char;
                        hex[2] = '\0';
                        // prida s errhandlingom
                        if (!dyn_buff_add(strtoll(hex, NULL, 16), buffer)) {
                            dyn_buff_free(buffer);
                            return NULL;
                        }
                    }
                    // Ked nie je za x hex lexikalna chyba
                    else {
                        dyn_buff_free(buffer);
                        return allocate_token(TOK_ERR_LEX);
                    }
                    break;

                default:
                    // Zla escape sekvencia iba /nedefinovane
                    dyn_buff_free(buffer);
                    return allocate_token(TOK_ERR_LEX);
            }
        }
        // Nie je escape ani ukoncenie zapisuje
        else if (current_char > 31){
            // prida s errhandlingom
            if (!dyn_buff_add(current_char, buffer)) {
                dyn_buff_free(buffer);
                return NULL;
            }
        }
        // Je nieco divne konci podla zadania (pod 31 ASCII)
        else {
            dyn_buff_free(buffer);
            return allocate_token(TOK_ERR_LEX);
        }
    }

    next_char();
    // Pokial nie je spravne zakonceny tak lex chyba
    if (current_char != '"'){
        dyn_buff_free(buffer);
        return allocate_token(TOK_ERR_LEX);
    }

    // Ukonci buffer s errhandlingom
    if (!dyn_buff_add('\0', buffer)) {
        dyn_buff_free(buffer);
        return NULL;
    }

    // Spravne zakonceny zapise
    token_t* token = allocate_token(TOK_STRING);
    if (token == NULL) {
        return NULL;
    }

    // Zapise a uvolni buffer
    token->data.string = strdup(buffer->data);
    dyn_buff_free(buffer);
    if (token->data.string == NULL) {
        free_token(token);
        return NULL;
    }
    return token;
}

/**
 * @brief Spracuje viacriadkove retazce
 * Riesi aj odstranenie odsadenia a biele znaky podla zadania
 * @return Token TOK_STRING, TOK_ERR_LEX alebo NULL (chyba alokacie)
 */
static token_t* scan_string_multi() {
    next_char(); // nacita 3. "
    dyn_buff_t* buffer = dyn_buff_init();
    bool found = false;
    if (buffer == NULL){
        return NULL;
    }

    // Pokial neni koniec suboru alebo predchadzajuci, aktualny a dalsi nie su """
    // Zapisuje znaky
    while (next_is() != EOF) {
        next_char();
        // ak idu dve po sebe ""
        if (current_char == '"' && next_is() == '"') {
            next_char();
            // Ak je aj 3. tak konci
            if (next_is() == '"') {
                next_char(); // nacita 3.
                found = true;
                break; // konci
            }
            // Inak normalene zapise
            else {
                // zapise predchadzajucu
                if (!dyn_buff_add('"', buffer)) {
                    dyn_buff_free(buffer);
                    return NULL;
                }
                // Nizsie sa zapise aj aktualna "
            }
        }
        // prida s errhandlingom
        if (!dyn_buff_add(current_char, buffer)) {
            dyn_buff_free(buffer);
            return NULL;
        }
    }

    // Pokial doslo na koniec a nenaslo protisekvenciu """ lex chyba
    if (next_is() == EOF && !found) {
        dyn_buff_free(buffer);
        return allocate_token(TOK_ERR_LEX);
    }

    // Odstrani koncove whitespaces z konca bufferu
    while (is_space(buffer->data[buffer->idx - 1]) &&
        !(is_newline(buffer->data[buffer->idx - 1])) &&
        buffer->idx > 0){
            // Zmensuje index (neskor bude ukonceny skor)
            buffer->idx--;
    } // Ak je najblizsie iba newline aj ten odstrani
    if (is_newline(buffer->data[buffer->idx - 1]) && buffer->idx > 0){
        buffer->idx--;
    }

    // Odstranenie prvotnych potencialnych bielych znakov
    size_t index = 0; //pokial dosiel
    // Hlada biele znaky
    while (is_space(buffer->data[index])){
        index++;
    }
    // Pokial dalsi znak je newline, tak po ten znak musi zmazat (vratane)
    // Inak nic nerobi a pokracuje
    if (is_newline(buffer->data[index])){
        index++;
        // Odstrani zaciatocnyche prebytocne znaky
        if (index > 0) {
            memmove(buffer->data, buffer->data+index, buffer->idx-index);
            buffer->idx -= index;
        }
    }

    // Ukonci buffer s errhandlingom
    if (!dyn_buff_add('\0', buffer)) {
        dyn_buff_free(buffer);
        return NULL;
    }

    // Spravne zakonceny zapise
    token_t* token = allocate_token(TOK_STRING);
    if (token == NULL) {
        return NULL;
    }

    // Zapise a uvolni buffer
    token->data.string = strdup(buffer->data);
    dyn_buff_free(buffer);
    if (token->data.string == NULL) {
        free_token(token);
        return NULL;
    }
    return token;
}

/**
 * @brief Rozhoduje a zavola scan_string_signle() alebo scan_string_multi()
 * @return Token TOK_STRING, TOK_ERR_LEX alebo NULL (chyba alokacie)
 */
static token_t* scan_string() {
    // Ak je dalsi tiez " moze sa jednat o prazdny alebo viacriadkovy
    if (next_is() == '"') {
        next_char();
        // pokial nie je 3. " tak vrati prazdny retazec
        if (next_is() !='"') {
            token_t* token = allocate_token(TOK_STRING);
            token->data.string = strdup("");
            if (token->data.string == NULL) {
                free(token);
                return NULL;// chyba interna
            }
            return token;
        }
        // ak je aj 3." tak pracuje s viacriadkovym
        else {
            return scan_string_multi();
        }
    }
    // jedna sa o jednoriadkovy
    else {
        return scan_string_single();
    }
}


/**
 * @brief Hlavna funkcia skenera
 * Cita vstup znak po znaku a generuje prislusny token
 * Ignoruje biele znaky a komentare (okrem EOL).
 * @return Nacitany token alebo NULL (chyba alokacie)
 */
token_t* get_next_token() {
    next_char();
    token_t* token = NULL;
    // Ak je aktualny biely znak
    while (is_space(current_char)) {
        next_char(); // preskoci ich
    }

    // Ak je newline vrati token
    if (is_newline(current_char)) {
        return allocate_token(TOK_EOL);
    }

    // Ak uz skoncil subor
    if (current_char == EOF) {
        return allocate_token(TOK_EOF);
    }

    // Komentare (skontroluje skor ako single separators kovli / *)
    if (current_char == '/') {
        // Jednoriadkovy skip riadka
        if (next_is() == '/') {
            next_char(); // nacita aj /
            // Skipne vsetko az po koniec riadka alebo uplny koniec
            while (next_is() != '\n' && next_is() != EOF) {
                next_char();
            }
            // Znovu vola get_next_token a vrati co je po komentari
            return get_next_token();
        }
        else if (next_is() == '*') {
            // Prejde komentare aj vnorene a vrati rekurzivne get_next_token
            return scan_comments();
        }
        // keby nahodu nezachytilo vyssie tak berie / ako delenie
        else {
            // Mozno zbytocne ale lepsie ako chyba
            return allocate_token(TOK_DIV);
        }
    }

    // Ak je operator/separator jednoznakovy rovno ho vrat
    if (single_separator(current_char) != TOK_ERR_NO){
        return allocate_token(single_separator(current_char));
    }

    // Chekni ci nie je = > < ! a podla toho rozhodni o variante
    token_type_t sep_type = check_separator(current_char);
    if (sep_type != TOK_ERR_NO){
        return allocate_token(sep_type);
    }

    // Cisla
    if (isdigit(current_char)) {
        token = scan_numbers();
        return token;
    }

    // Glob var zacinajuca "__" overi ci je ak nie skonci chybou
    if (current_char == '_') {
        return check_global();
    }

    // Pismena (potencialne identifikatory) alebo Keywords
    if (isalpha(current_char)) {
        return scan_identif();
    }

    // Stringy
    if (current_char == '"') {
        return scan_string();
    }

    // Chyba zapisu (nesedelo na ziadnu funkciu/stav vyssie)
    return allocate_token(TOK_ERR_LEX);
}
