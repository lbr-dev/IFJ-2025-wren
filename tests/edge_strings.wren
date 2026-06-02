// Edge cases pre stringy

// Prazdny string
""

// Jednoduche stringy
"hello"
"Hello World"
"123"

// Escape sekvencie
"Hello\nWorld"
"Tab\there"
"Quote\""
"Backslash\\"
"Carriage\rReturn"
"Null\0byte"

// Hex escape
"ASCII\x41"
"Quote\x22"
"Newline\x0A"
"Space\x20"
"Tab\x09"

// Kombinacie escape
"Test\n\t\r\\\"\x41"
"\x48\x65\x6C\x6C\x6F"

// Edge: Neplatne hex escape (musi byt presne 2 cislice)
// "\x1"
// "\xG"
// "\x"
// "\xABCD"

// Edge: Neplatne escape sekvencie
// "\a"
// "\b"
// "\v"
// "\k"

// Edge: ASCII > 31
"abc !@#$%^&*()"
"0123456789"
"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
"abcdefghijklmnopqrstuvwxyz"

// Edge: Neplatne ASCII <= 31 (mimo escape)
// ""
// ""

// Viacriadkove stringy - prazdne
""""""

// Viacriadkove - jednoduche
"""hello"""

// Viacriadkove - s newline
"""line1
line2"""

// Viacriadkove - whitespace na prvom riadku (ignoruje sa)
"""   
text"""

// Viacriadkove - whitespace pred """ (ignoruje sa)
"""text
   """

// Viacriadkove - whitespace + newline pred """ (ignoruje sa aj newline)
"""text
"""

// Viacriadkove - dve uvodzovky vo vnutri (nie tri!)
"""text""more"""

// Viacriadkove - escape sekvencie (DOSLOVNE!)
"""Hello\nWorld"""
"""Tab\there"""
"""Quote\x22"""

// Viacriadkove - komplexne
"""First line
Second line
   Third with indent
"""

// Edge: Prazdny riadok v strede
"""line1

line2"""

// Edge: Leading whitespace (len na prvom riadku sa ignoruje)
"""   leading
   not leading"""

// Edge: Trailing whitespace
"""text   
more   """

// Edge: Newline na konci
"""text
"""

// Edge: Len whitespace na poslednom riadku
"""text
   """

// Edge: Kombinacia vsetkeho
"""   First
Second\nThird
   """

// Neukoncene stringy (CHYBA!)
// "unclosed
// """unclosed
// """unclosed
// still unclosed

// String s newline v jednoriadkovom (CHYBA!)
// "newline
// inside"
