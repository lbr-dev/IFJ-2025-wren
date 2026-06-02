// Edge cases pre komentare

// Jednoduche komentare
// toto je komentar
//komentar bez medzery
//	komentar s tabom

// Komentar na konci riadka
42 // cislo
"test" // string

// Prazdny komentar
//

// Blokove komentare
/* jednoduchy */
/*bez medzier*/
/* s
newline */

// Vnorene blokove komentare
/* outer /* inner */ still outer */

// Viac urovni vnorovania
/* level1 /* level2 /* level3 */ level2 */ level1 */

// Blokovy komentar s hviezdickami
/** special comment **/
/*** multiple stars ***/

// Edge: Neukonceny blokovy komentar (CHYBA!)
// /* unclosed

// Edge: Neukonceny vnoreny (CHYBA!)
// /* outer /* inner */

// Edge: Ukoncovaci */ bez otvarania (CHYBA!)
// */

// Edge: Ukoncovaci */ v strede kodu (CHYBA!)
// 42 */ test

// Kombinacie komentarov a kodu
42 /* komentar */ + /* iny */ 5
"test" /* komentar */ + /* iny */ "string"

// Komentare s operatormi vo vnutri
/* / */
/* // */
/* /* */
/* */ */

// Komentar pred a po tokene
/* pred */42/* po */

// Viacriadkovy s escape v komentari
/* toto je \n escape v komentari */

// Blokovy komentar cez viac riadkov
/*
line 1
line 2
line 3
*/

// Kombinacia jednoriadkoveho a blokoveh
// /* toto nie je blokovy */
/* // toto nie je jednoriadkovy */

// Edge: Slash bez dalsieho (delenie)
42/5

// Edge: Hviezdicka bez dalsieho (nasobenie)
42*5

// Edge: Slash a hviezdicka oddelene
42 / * test

// Whitespace v komentaroch
//     medzery
/*     medzery     */
/*	tab	*/

// Prazdny blokovy komentar
/**/

// Vnoreny prazdny
/* /* */ */

// Komentar na konci suboru
// posledny komentar
