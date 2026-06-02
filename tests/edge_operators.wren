// Edge cases pre operatory a separatory

// Aritmeticke operatory
+
-
*
/

// Kombinacie
++
--
**
//

// Priradenie
=
==
!=

// Porovnanie
<
<=
>
>=

// Edge: Kombinacie < >
<<
>>
<>

// Edge: Kombinacie =
===
!==

// Separatory
.
,
(
)
{
}

// Kombinacie separatorov
()
[]
{}
.,
;.

// Edge: Bodka vs float
.5
5.
5.5
.

// Edge: Bodka s medzerami
. 5
5 .
5 . 5

// Operatory s medzerami
+ 5
5 +
5 + 5
5+5

// Operatory bez medzier
5+5*3
(5+5)*3
5<3
5<=3
5>3
5>=3
5==3
5!=3

// Kombinacie operatorov a identifikatorov
a+b
test-value
x*y
result/count
value==expected
a!=b
min<max
min<=max
max>min
max>=min

// Edge: Negacia (nie je v IFJ!)
// !value
// !

// Edge: Operator na zaciatku/konci
+
+42
42+

// Viac operatorov za sebou
5+-3
5*-3
5/-3

// Separatory s whitespace
( 5 )
{ test }
[ array ]

// Edge: Prazdne zatvorky
()
{}
[]

// Edge: Vnorene zatvorky
((()))
{{{}}}
[[[]]]

// Edge: Neuzavrete zatvorky (syntakticka chyba, ale lexer OK)
(
{
[

// Edge: Prebytocne uzavrecie (syntakticka chyba, ale lexer OK)
)
}
]

// Kombinacie vsetkych operatorov
1+2-3*4/5
(1+2)*(3-4)/5
a==b && c!=d
x<y || z>w

// Edge: Operatory s newline
5+
5
5
-5

// Edge: Operatory s komentarmi
5 /* komentar */ + /* iny */ 3
5 // komentar
+ 3

// Operatory s stringami
"test" + "string"
"a" == "b"
"x" != "y"
