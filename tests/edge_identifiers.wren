// Edge cases pre identifikatory a keywordy

// Platne identifikatory
a
abc
myVariable
myVar123
test_var
CamelCase
snake_case
MixedCase123

// Identifikatory s podtrzitkami
a_b
test_
_test_var
test__var
___test

// Edge: Identifikatory podobne keywordom
iff
ifj
Var
VAR
Static
Return
whilee
elsee
nulll

// Keywords (musia byt rozpoznane)
import
class
for
if
else
while
static
return
Num
String
Null
is
null
var
Ifj

// Edge: Keywordy s terminatormi
if(
else)
while{
return}
var=
import,
class.

// Globalne premenne (zacinaju __)
__global
__test
__my_var123
__CamelCase
__CAPS

// Edge: Jedna podtrzitka (CHYBA!)
// _
// _notglobal
// _test

// Edge: Podtrzitka vo vnutri (OK)
test_var
my_test_123

// Dlhe identifikatory (test dynamickeho buffera)
thisIsAVeryLongIdentifierNameThatShouldTestTheDynamicBufferAllocationAndResizingMechanismInTheLexerImplementation
a123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789

// Kombinacie s operatormi
myVar+yourVar
test-value
a*b
x/y
result==expected
count!=0
value<max
value<=max
value>min
value>=min

// Whitespace okolo
  identifier  
	test	
__global   

// Identifikatory na zaciatku riadka
test
abc
xyz

// Edge: Cislo na zaciatku (NEPLLATNY identifikator, musi zacat pismenom)
// 123abc
// 0test

// Edge: Specialne znaky (NEPLATNE)
// test@var
// my$var
// test#123
// var%name
