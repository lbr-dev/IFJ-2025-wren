// Edge cases pre whitespace a EOL

// Prazdne riadky



// Len whitespace
   
	
   	   

// Mix whitespace
 	 	 

// Tokeny s whitespace
   42   
	"test"	
   identifier   

// Viac tokenov s whitespace
1   +   2
"a"   +   "b"
test   =   42

// Newline medzi tokenmi
1
+
2

// Viac newlines
1


+


2

// Whitespace na zaciatku suboru
   42

// Whitespace na konci suboru
42   

// Tab characters
	42
42	
	test	

// Kombinacia medzier a tabu
 	 	test 	 	

// Whitespace okolo operatorov
5 + 5
5+5
5 +5
5+ 5

// Whitespace okolo separatorov
( 5 )
(5)
( 5)
(5 )

// Dlhe whitespace
                    42
42                    

// Whitespace v stringoch (zachovane!)
"test   test"
"	tab	"
"   leading"
"trailing   "

// Whitespace vo viacriadkovych stringoch
"""   leading"""
"""trailing   """
"""   both   """

// Newline v stringoch (jednoriadkove - CHYBA!)
// "test
// test"

// Newline vo viacriadkovych (OK!)
"""test
test"""

// EOL tokeny
test

test

// Viac EOL za sebou



// EOL s whitespace

   
	

// Edge: Whitespace pred komentom
   // komentar
	/* komentar */

// Edge: Whitespace v komentari
// test   test
/* test   test */

// Edge: Len whitespace bez tokenov
   	   

// Edge: Prazdny subor (len whitespace)
// (tento subor nie je prazdny, ale mozno vytvorit samostatny)

// Kombinacia vsetkeho
   	test   	+   	42   	
	"string"	*	3.14	

