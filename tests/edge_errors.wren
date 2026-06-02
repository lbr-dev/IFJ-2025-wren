// Edge cases - CHYBOVE vstupy (kazdy by mal sposobit TOK_ERR_LEX)

// NEPLATNE CISLA
// Leading zeros v intoch
01
0123
00
000

// Leading zeros vo floatoch
01.5
0123.456
00.0

// Neukoncene floaty
// 123.
// .123
// 123e
// 123e+
// 123e-

// Hex s bodkou
// 0xFF.5
// 0x12.34

// NEPLATNE STRINGY
// Neukonceny jednoriadkovy
// "unclosed

// Newline v jednoriadkovom
// "text
// more"

// Neukonceny viacriadkovy
// """unclosed

// Neplatne escape sekvencie
// "\a"
// "\b"
// "\k"

// Neplatne hex escape (nie 2 cislice)
// "\x1"
// "\xG"
// "\x"
// "\xGG"

// ASCII <= 31 v stringu (mimo escape)
// ""
// ""

// NEPLATNE IDENTIFIKATORY
// Zaciatok cislom
// 123abc
// 0test

// Jedna podtrzitka (nie je globalna premenna)
// _
// _test
// _notglobal

// Specialne znaky
// test@var
// my$var
// test#name
// var%value

// NEPLATNE KOMENTARE
// Neukonceny blokovy
// /* unclosed

// Neukonceny vnoreny
// /* outer /* inner */

// Prebytocny ukoncovaci
// */
// test */

// NEPLATNE OPERATORY
// Negacia (nie je v IFJ25!)
// !
// !value

// Neplatne kombinacie
// ===
// !==
// <>

// KOMBINOVANE CHYBY
// Neplatne cislo v jednoriadkovom stringu
// "test 01 test"

// Neplatna escape v stringu
// "test\atest"

// Neplatny identifikator s cislom na zaciatku
// var 1test = 42

// Neplatna globalna premenna (jedna podtrzitka)
// var _global = 42

// Leading zero vo floate vo vyraze
// var x = 01.5 + 2

// Neukonceny string v prirradeni
// var text = "unclosed

// Neukonceny komentar pred tokenmi
// /* unclosed var x = 42

// Prebytocny */ v strede kodu
// var x = 42 */ test

// Neplatny hex escape v stringu
// var text = "Test\x1"

// ASCII < 32 v stringu
// var text = "test test"

// POZNAMKA: Tieto chyby su zakomentovane, aby subor sam o sebe
// nebol neplatny. Pre testovanie ich treba odkomentovat POSTUPNE
// (kazdu chybu samostatne) a ocakavat TOK_ERR_LEX.
