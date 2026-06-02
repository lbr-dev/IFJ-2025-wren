// Edge cases - zmiesane komplexne pripady

// Kombinacia cisel, stringov a identifikatorov
var test = 42
var text = "Hello"
var result = 3.14

// Komplexny vyraz
result = (42 + 3.14) * 2 - 1.5e2

// Stringy s escape a hex
var message = "Line1\nLine2\tTab\x41"

// Viacriadkovy string v prirradeni
var multi = """First
Second
Third"""

// Komentare v kode
var x = 42 // jednoriadkovy
var y = /* blokovy */ 5

// Vnorene komentare
/* outer /* inner */ still outer */ var z = 10

// Globalne premenne
__global = 100
__config = "test"

// Hex cisla
var hex1 = 0xFF
var hex2 = 0xDEADBEEF

// Floaty s exponentom
var sci1 = 1.5e10
var sci2 = 3.14e-5
var sci3 = 2E+3

// Porovnania
if (x == 42) {}
if (y != 0) {}
if (z < 100) {}
if (z <= 100) {}
if (z > 0) {}
if (z >= 0) {}

// Keywordy a identifikatory
import test
class MyClass {}
for (var i = 0) {}
if (true) {} else {}
while (x > 0) {}
static func() { return null }

// Typy
var n = Num
var s = String
var nl = Null

// Operator is
if (x is Num) {}

// Edge: Podobne keywordom
var iff = 1
var whilee = 2
var nulll = 3

// Edge: Podtrzitka
var test_var = 1
var _global = 2 // CHYBA! (nie je __)
var __real_global = 3

// Edge: Dlhe identifikatory
var thisIsAVeryLongVariableNameThatTestsTheDynamicBufferAllocation = 42

// Edge: Cisla na hranici
var max_int = 9999999999999999
var min_float = 0.00000000001
var max_exp = 1e308

// Edge: Prazdny string
var empty = ""

// Edge: String s vsetkymi escape
var all_escape = "\n\t\r\\\"\x00\x41"

// Edge: Viacriadkovy s ""
var multi_quotes = """text""more"""

// Edge: Viacriadkovy s escape (DOSLOVNE!)
var multi_escape = """Hello\nWorld"""

// Edge: Kombinacia operatorov
var complex = ((1 + 2) * (3 - 4)) / (5 == 5)

// Edge: Whitespace
   var   spaced   =   42   

// Edge: Viac priradeni
a = b = c = 42

// Edge: Retazenie
result = func().method().property

// Edge: Vnorene zatvorky
result = (((1 + 2) * 3) - 4)

// Edge: Mix vsetkych tokenov
import Ifj
class Test {
	static func(a, b) {
		var __result = 0
		if (a > b) {
			__result = a - b
		} else {
			__result = b - a
		}
		return __result
	}
}

// Edge: Komentar na konci
var last = 42 // posledny token

// Edge: Viacriadkovy string na konci
var final = """
Last string
"""
