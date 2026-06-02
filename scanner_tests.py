#!/usr/bin/env python3
"""
Automatický testovací program pre IFJ lexer
Spúšťa jednotlivé edge case testy a vypisuje výsledky
AI generovaný kód
"""

import subprocess
import os
import sys
from dataclasses import dataclass
from typing import List, Optional

@dataclass
class TestCase:
	"""Reprezentácia jedného test case"""
	name: str
	input_code: str
	should_pass: bool  # True = očakáva úspech, False = očakáva TOK_ERR_LEX
	description: str

@dataclass
class TestResult:
	"""Výsledok testu"""
	test_case: TestCase
	passed: bool
	exit_code: int
	output: str
	error: str

class LexerTester:
	def __init__(self, lexer_path: str = "./test-scanner"):
		self.lexer_path = lexer_path
		self.test_results: List[TestResult] = []
		
	def run_test(self, test_case: TestCase) -> TestResult:
		"""Spustí jeden test case"""
		try:
			# Spusti lexer s vstupom
			process = subprocess.Popen(
				[self.lexer_path],
				stdin=subprocess.PIPE,
				stdout=subprocess.PIPE,
				stderr=subprocess.PIPE,
				text=True
			)
			
			stdout, stderr = process.communicate(input=test_case.input_code, timeout=5)
			exit_code = process.returncode
			
			# Vyhodnotenie
			if test_case.should_pass:
				# Očakáva úspech (exit code 0)
				passed = (exit_code == 0)
			else:
				# Očakáva lexikálnu chybu (exit code 1)
				passed = (exit_code == 1)
			
			return TestResult(
				test_case=test_case,
				passed=passed,
				exit_code=exit_code,
				output=stdout,
				error=stderr
			)
			
		except subprocess.TimeoutExpired:
			return TestResult(
				test_case=test_case,
				passed=False,
				exit_code=-1,
				output="",
				error="TIMEOUT - Lexer zamrzol!"
			)
		except Exception as e:
			return TestResult(
				test_case=test_case,
				passed=False,
				exit_code=-2,
				output="",
				error=f"CHYBA: {str(e)}"
			)
	
	def run_all_tests(self, test_cases: List[TestCase]):
		"""Spustí všetky testy"""
		total = len(test_cases)
		
		print(f"{'='*70}")
		print(f"  IFJ LEXER - AUTOMATICKÉ TESTY")
		print(f"{'='*70}")
		print(f"Celkový počet testov: {total}\n")
		
		for i, test_case in enumerate(test_cases, 1):
			print(f"[{i}/{total}] {test_case.description}...", end=" ", flush=True)
			
			result = self.run_test(test_case)
			self.test_results.append(result)
			
			if result.passed:
				print("✅ PASSED")
				print(f"    Input: {repr(test_case.input_code)}")
				for line in result.output.splitlines():
					if line.strip().startswith("Token #"):
						print(f"    {line.strip()}")
			else:
				print(f"❌ FAILED (exit code: {result.exit_code})")
				print(f"    Input: {repr(test_case.input_code)}")
				if result.error:
					print(f"    └─ {result.error.strip()[:100]}")
		
		self.print_summary()
	
	def print_summary(self):
		"""Vypíše zhrnutie výsledkov"""
		total = len(self.test_results)
		passed = sum(1 for r in self.test_results if r.passed)
		failed = total - passed
		
		print(f"\n{'='*70}")
		print(f"  ZHRNUTIE")
		print(f"{'='*70}")
		print(f"Celkom testov:   {total}")
		print(f"✅ Úspešné:      {passed} ({passed/total*100:.1f}%)")
		print(f"❌ Neúspešné:    {failed} ({failed/total*100:.1f}%)")
		print(f"{'='*70}\n")
		
		# Vypíš neúspešné testy
		if failed > 0:
			print("NEÚSPEŠNÉ TESTY:")
			for i, result in enumerate(self.test_results, 1):
				if not result.passed:
					print(f"  {i}. {result.test_case.description}")
					print(f"     Input: {repr(result.test_case.input_code)}")
					print(f"     Očakávané: exit {'0' if result.test_case.should_pass else '1'}, " 
					      f"Dostané: exit {result.exit_code}")
					if result.error:
						print(f"     Chyba: {result.error.strip()[:150]}")
					# Vypísať output ak je dostupný
					if result.output:
						lines = result.output.strip().split('\n')
						print(f"     Output:")
						for line in lines:
							print(f"       {line.strip()}")
			print()

# =============================================================================
# DEFINÍCIA TESTOV
# =============================================================================

def get_test_cases() -> List[TestCase]:
	"""Vráti všetky test cases"""
	tests = []
	
	# -------------------------------------------------------------------------
	# ČÍSLA - PLATNÉ
	# -------------------------------------------------------------------------
	tests.extend([
		TestCase("int_zero", "0", True, "Test: Integer 0"),
		TestCase("int_simple", "42", True, "Test: Integer 42"),
		TestCase("int_large", "999999999", True, "Test: Veľký integer"),
		
		TestCase("hex_zero", "0x0", True, "Test: Hex 0x0"),
		TestCase("hex_simple", "0xFF", True, "Test: Hex 0xFF"),
		TestCase("hex_large", "0xDEADBEEF", True, "Test: Hex 0xDEADBEEF"),
		
		TestCase("float_simple", "0.5", True, "Test: Float 0.5"),
		TestCase("float_zero", "0.0", True, "Test: Float 0.0"),
		TestCase("float_complex", "123.456", True, "Test: Float 123.456"),
		
		TestCase("float_exp_pos", "1e5", True, "Test: Float s exponentom 1e5"),
		TestCase("float_exp_neg", "1e-5", True, "Test: Float s exponentom 1e-5"),
		TestCase("float_exp_plus", "1e+5", True, "Test: Float s exponentom 1e+5"),
		TestCase("float_exp_complex", "123.456e-2", True, "Test: Float 123.456e-2"),
		
		TestCase("float_exp_leading_zeros", "1e00", True, "Test: Exponent s leading zeros 1e00 (PLATNÉ!)"),
	])
	
	# -------------------------------------------------------------------------
	# ČÍSLA - NEPLATNÉ
	# -------------------------------------------------------------------------
	tests.extend([
		TestCase("int_leading_zero_01", "01", False, "Test: CHYBA - Leading zero 01"),
		TestCase("int_leading_zero_0123", "0123", False, "Test: CHYBA - Leading zero 0123"),
		TestCase("int_leading_zero_00", "00", False, "Test: CHYBA - Leading zero 00"),
		
		TestCase("float_leading_zero_01.5", "01.5", False, "Test: CHYBA - Float s leading zero 01.5"),
		TestCase("float_leading_zero_0123.456", "0123.456", False, "Test: CHYBA - Float s leading zero 0123.456"),
	])
	
	# -------------------------------------------------------------------------
	# STRINGY - PLATNÉ (podľa zadania: \", \n, \t, \r, \\, \xdd)
	# -------------------------------------------------------------------------
	tests.extend([
		TestCase("string_empty", '""', True, "Test: Prázdny string"),
		TestCase("string_simple", '"hello"', True, "Test: Jednoduchý string"),
		TestCase("string_escape_n", '"hello\\nworld"', True, "Test: String s \\n"),
		TestCase("string_escape_t", '"tab\\there"', True, "Test: String s \\t"),
		TestCase("string_escape_r", '"carriage\\rreturn"', True, "Test: String s \\r"),
		TestCase("string_escape_quote", '"quote\\""', True, "Test: String s \\\""),
		TestCase("string_escape_backslash", '"back\\\\slash"', True, "Test: String s \\\\"),
		
		TestCase("string_hex_escape", '"ASCII\\x41"', True, "Test: String s hex escape \\x41"),
		TestCase("string_hex_quote", '"Quote\\x22"', True, "Test: String s hex escape \\x22"),
		
		TestCase("string_multi_empty", '""""""', True, "Test: Prázdny viacriadkový string"),
		TestCase("string_multi_simple", '"""hello"""', True, "Test: Viacriadkový string"),
		TestCase("string_multi_newline", '"""line1\nline2"""', True, "Test: Viacriadkový s newline"),
		TestCase("string_multi_quotes", '"""text""more"""', True, "Test: Viacriadkový s \"\""),
	])
	
	# -------------------------------------------------------------------------
	# STRINGY - NEPLATNÉ
	# -------------------------------------------------------------------------
	tests.extend([
		TestCase("string_unclosed", '"unclosed', False, "Test: CHYBA - Neukončený string"),
		TestCase("string_newline", '"test\ntest"', False, "Test: CHYBA - Newline v jednoriadkovom stringu"),
	])
	
	# -------------------------------------------------------------------------
	# IDENTIFIKÁTORY - PLATNÉ
	# -------------------------------------------------------------------------
	tests.extend([
		TestCase("ident_simple", "abc", True, "Test: Identifikátor abc"),
		TestCase("ident_underscore", "test_var", True, "Test: Identifikátor test_var"),
		TestCase("ident_number", "test123", True, "Test: Identifikátor test123"),
		TestCase("ident_long", "a" * 300, True, "Test: Dlhý identifikátor (300 znakov)"),
		
		TestCase("global_var", "__global", True, "Test: Globálna premenná __global"),
		TestCase("global_var_complex", "__my_var_123", True, "Test: Globálna premenná __my_var_123"),
	])
	
	# -------------------------------------------------------------------------
	# IDENTIFIKÁTORY - NEPLATNÉ
	# -------------------------------------------------------------------------
	tests.extend([
		TestCase("ident_underscore_single", "_", False, "Test: CHYBA - Jedna podčiarka _"),
		TestCase("ident_underscore_prefix", "_test", False, "Test: CHYBA - Identifikátor _test"),
	])
	
	# -------------------------------------------------------------------------
	# KEYWORDY
	# -------------------------------------------------------------------------
	tests.extend([
		TestCase("keyword_if", "if", True, "Test: Keyword if"),
		TestCase("keyword_else", "else", True, "Test: Keyword else"),
		TestCase("keyword_while", "while", True, "Test: Keyword while"),
		TestCase("keyword_var", "var", True, "Test: Keyword var"),
		TestCase("keyword_return", "return", True, "Test: Keyword return"),
		TestCase("keyword_null", "null", True, "Test: Keyword null"),
		TestCase("keyword_break", "break", True, "Test: Keyword break"),
		TestCase("keyword_continue", "continue", True, "Test: Keyword continue"),
	])
	
	# -------------------------------------------------------------------------
	# KOMENTÁRE - PLATNÉ
	# -------------------------------------------------------------------------
	tests.extend([
		TestCase("comment_line", "42 // komentar", True, "Test: Jednoriadkový komentár"),
		TestCase("comment_line_no_space", "//komentar", True, "Test: Komentár bez medzery"),
		TestCase("comment_line_tab", "//\tkomentar", True, "Test: Komentár s tabom"),
		TestCase("comment_line_eol", '42 // cislo\n"test" // string', True, "Test: Komentár na konci riadka"),
		TestCase("comment_empty", "//", True, "Test: Prázdny komentár"),
		
		# FIX: EOL po // komentároch - lexer musí generovať EOL token po jednoriadkovom komentári
		TestCase("comment_line_eol_after", "42 // komentar\nvar x", True, "Test: EOL po // komentári"),
		TestCase("comment_line_multiline", "a = 1 // first\nb = 2 // second\nc = 3", True, "Test: Viac // komentárov s EOL"),
		TestCase("comment_line_before_token", "// komentar\n42", True, "Test: // komentár pred tokenom"),
		
		TestCase("comment_block", "42 /* komentar */ 5", True, "Test: Blokový komentár"),
		TestCase("comment_block_no_space", "/*bez medzier*/", True, "Test: Blokový bez medzier"),
		TestCase("comment_block_newline", "/* s\nnewline */", True, "Test: Blokový s newline"),
		
		TestCase("comment_nested", "42 /* outer /* inner */ outer */ 5", True, "Test: Vnorený komentár"),
		TestCase("comment_nested_3", "/* l1 /* l2 /* l3 */ l2 */ l1 */ 42", True, "Test: 3 úrovne vnorovania"),
		TestCase("comment_nested_empty", "/* /* */ */", True, "Test: Vnorený prázdny"),
		
		TestCase("comment_stars", "/** special **/", True, "Test: Komentár s hviezdičkami"),
		TestCase("comment_multi_stars", "/*** multiple ***/", True, "Test: Viac hviezdičiek"),
		
		TestCase("comment_empty_block", "/**/", True, "Test: Prázdny blokový komentár"),
		TestCase("comment_operators", "/* / */ 42", True, "Test: Komentár s operátorom /"),
		TestCase("comment_line_in_block", "/* // */", True, "Test: // v blokovom komentári"),
		TestCase("comment_multiline", "/*\nline 1\nline 2\n*/", True, "Test: Viacriadkový blokový"),
	])
	
	# -------------------------------------------------------------------------
	# KOMENTÁRE - NEPLATNÉ
	# -------------------------------------------------------------------------
	tests.extend([
		TestCase("comment_unclosed", "/* unclosed", False, "Test: CHYBA - Neukončený komentár"),
		TestCase("comment_unclosed_nested", "/* outer /* inner */", False, "Test: CHYBA - Neukončený vnorený"),
		TestCase("comment_extra_close", "*/", False, "Test: CHYBA - Prebytočný */"),
		TestCase("comment_extra_close_mid", "42 */ test", False, "Test: CHYBA - */ v strede kódu"),
	])
	
	# -------------------------------------------------------------------------
	# OPERÁTORY A SEPARÁTORY
	# -------------------------------------------------------------------------
	tests.extend([
		# Základné operátory
		TestCase("op_plus", "5+5", True, "Test: Operátor +"),
		TestCase("op_minus", "5-5", True, "Test: Operátor -"),
		TestCase("op_mul", "5*5", True, "Test: Operátor *"),
		TestCase("op_div", "5/5", True, "Test: Operátor /"),
		TestCase("op_assign", "x=5", True, "Test: Operátor ="),
		
		# Range operátory (for cyklus)
		TestCase("op_range_0_10", "0..10", True, "Test: Range 0..10"),
		TestCase("op_range_exclusive", "0...10", True, "Test: Range exclusive 0...10"),
		
		# Porovnávacie - FIX: check_separator sa nesmie volať 2x (!=, ==, <=, >=)
		TestCase("op_eq", "5==5", True, "Test: Operátor =="),
		TestCase("op_neq", "5!=5", True, "Test: Operátor !="),
		TestCase("op_lt", "5<5", True, "Test: Operátor <"),
		TestCase("op_lte", "5<=5", True, "Test: Operátor <="),
		TestCase("op_gt", "5>5", True, "Test: Operátor >"),
		TestCase("op_gte", "5>=5", True, "Test: Operátor >="),
		
		# FIX: Test pre dvojité volanie check_separator - musí správne detekovať != ako jeden token
		TestCase("op_neq_in_expr", "if (a != b) {}", True, "Test: != v podmienke"),
		TestCase("op_eq_in_expr", "if (a == b) {}", True, "Test: == v podmienke"),
		TestCase("op_lte_in_expr", "while (i <= 10) {}", True, "Test: <= v while"),
		TestCase("op_gte_in_expr", "while (i >= 0) {}", True, "Test: >= v while"),
		TestCase("op_all_compare", "a != b == c <= d >= e < f > g", True, "Test: Všetky porovnávacie"),
		TestCase("op_neq_with_null", "if (x != null) {}", True, "Test: != null (častý prípad)"),
		TestCase("op_eq_with_null", "if (x == null) {}", True, "Test: == null (častý prípad)"),
		
		# Separátory
		TestCase("sep_dot", ".", True, "Test: Bodka"),
		TestCase("sep_comma", ",", True, "Test: Čiarka"),
		TestCase("sep_lparen", "(", True, "Test: Ľavá zátvorka"),
		TestCase("sep_rparen", ")", True, "Test: Pravá zátvorka"),
		TestCase("sep_lbrace", "{", True, "Test: Ľavá kučeravá"),
		TestCase("sep_rbrace", "}", True, "Test: Pravá kučeravá"),
		
		# Kombinácie
		TestCase("op_double_plus", "++", True, "Test: Dvojité ++"),
		TestCase("op_double_minus", "--", True, "Test: Dvojité --"),
		TestCase("op_double_star", "**", True, "Test: Dvojité **"),
		TestCase("op_double_slash", "//", True, "Test: Dvojité // (komentár)"),
		
		# Komplexné výrazy
		TestCase("expr_complex", "5+5*3", True, "Test: Výraz 5+5*3"),
		TestCase("expr_parens", "(5+5)*3", True, "Test: Výraz so zátvorkami"),
		TestCase("expr_negative", "5+-3", True, "Test: Záporné číslo vo výraze"),
		
		# Operátory s identifikátormi
		TestCase("op_ident", "a+b", True, "Test: Operátor s identifikátormi"),
		TestCase("op_ident_minus", "test-value", True, "Test: Identifikátor s -"),
		TestCase("op_ident_compare", "value==expected", True, "Test: Porovnanie identifikátorov"),
	])
	
	# -------------------------------------------------------------------------
	# WHITESPACE A EOL
	# -------------------------------------------------------------------------
	tests.extend([
		TestCase("ws_spaces", "   42   ", True, "Test: Medzery okolo čísla"),
		TestCase("ws_tabs", "\t42\t", True, "Test: Taby okolo čísla"),
		TestCase("ws_mixed", " \t \t42 \t \t", True, "Test: Mix medzier a tabu"),
		TestCase("ws_newlines", "1\n+\n2", True, "Test: Newlines medzi tokenmi"),
		TestCase("ws_multiple_newlines", "1\n\n\n+\n\n\n2", True, "Test: Viac newlines"),
		TestCase("ws_empty_lines", "\n\n\n", True, "Test: Prázdne riadky"),
		
		# Whitespace v stringoch
		TestCase("ws_in_string", '"test   test"', True, "Test: Whitespace v stringu"),
		TestCase("ws_in_string_tabs", '"\\ttab\\t"', True, "Test: Taby v stringu"),
		TestCase("ws_in_multi", '"""   leading"""', True, "Test: Whitespace vo viacriadkovom"),
	])
	
	# -------------------------------------------------------------------------
	# KOMPLEXNÉ PRÍPADY
	# -------------------------------------------------------------------------
	tests.extend([
		TestCase("complex_expr", "var x = 42 + 3.14", True, "Test: Komplexný výraz"),
		TestCase("complex_string", 'var s = "Hello\\nWorld"', True, "Test: String s escape"),
		TestCase("complex_multi", 'var m = """line1\nline2"""', True, "Test: Viacriadkový string"),
		TestCase("complex_comment", "var x = 42 /* test */ + 5", True, "Test: Komentár vo výraze"),
		TestCase("complex_global", "__global = 100", True, "Test: Globálna premenná v priradení"),
		
		# Z edge_mixed.wren
		TestCase("complex_result", "result = (42 + 3.14) * 2 - 1.5e2", True, "Test: Komplexný výpočet"),
		TestCase("complex_hex", "var hex1 = 0xFF", True, "Test: Hex premenná"),
		TestCase("complex_sci", "var sci1 = 1.5e10", True, "Test: Vedecká notácia"),
		TestCase("complex_compare", "if (x == 42) {}", True, "Test: Podmienka s porovnaním"),
		TestCase("complex_nested_parens", "result = (((1 + 2) * 3) - 4)", True, "Test: Vnorené zátvorky"),
		
		# Keywordy v kontexte
		TestCase("kw_import", "import test", True, "Test: Import statement"),
		TestCase("kw_class", "class MyClass {}", True, "Test: Class definition"),
		TestCase("kw_for", "for (var i = 0) {}", True, "Test: For cyklus"),
		TestCase("kw_if_else", "if (true) {} else {}", True, "Test: If-else"),
		TestCase("kw_while", "while (x > 0) {}", True, "Test: While cyklus"),
		TestCase("kw_static", "static func() { return null }", True, "Test: Statická funkcia"),
		TestCase("kw_types", "var n = Num", True, "Test: Typ Num"),
		TestCase("kw_is", "if (x is Num) {}", True, "Test: Operátor is"),
		TestCase("kw_break", "while (true) { break }", True, "Test: Break v cykle"),
		TestCase("kw_continue", "while (true) { continue }", True, "Test: Continue v cykle"),
		TestCase("kw_break_continue", "while (x > 0) { if (x == 5) { break } else { continue } }", True, "Test: Break a continue"),
	])
	
	# -------------------------------------------------------------------------
	# EDGE CASES ZO SÚBOROV
	# -------------------------------------------------------------------------
	tests.extend([
		# edge_numbers.wren - hraničné hodnoty
		TestCase("edge_hex_zeros", "0x0000", True, "Test: Hex so 4 nulami"),
		TestCase("edge_hex_max", "0xFFFFFFFF", True, "Test: Hex maximum"),
		TestCase("edge_int_large", "9999999999999999", True, "Test: Veľký integer"),
		TestCase("edge_float_small", "0.00000000001", True, "Test: Malý float"),
		TestCase("edge_exp_max", "1e308", True, "Test: Exponent maximum"),
		TestCase("edge_exp_min", "1e-308", True, "Test: Exponent minimum"),
		
		# edge_numbers.wren - terminátory
		TestCase("edge_num_plus", "42+5", True, "Test: Číslo s +"),
		TestCase("edge_num_comma", "42,43", True, "Test: Číslo s čiarkou"),
		TestCase("edge_num_paren", "(42)", True, "Test: Číslo v zátvorkách"),
		TestCase("edge_num_brace", "{42}", True, "Test: Číslo v kučeravých"),
		
		# edge_strings.wren - všetky escape
		TestCase("edge_str_all_escape", '"\\n\\t\\r\\\\\\"\\x41"', True, "Test: Všetky escape sekvencie"),
		TestCase("edge_str_hex_hello", '"\\x48\\x65\\x6C\\x6C\\x6F"', True, "Test: Hello v hex"),
		TestCase("edge_str_ascii", '"abc !@#$%^&*()"', True, "Test: ASCII znaky"),
		TestCase("edge_str_digits", '"0123456789"', True, "Test: Číslice v stringu"),
		TestCase("edge_str_letters", '"ABCDEFGHIJKLMNOPQRSTUVWXYZ"', True, "Test: Veľké písmená"),
		
		# edge_strings.wren - viacriadkové edge cases
		TestCase("edge_multi_empty_line", '"""line1\n\nline2"""', True, "Test: Prázdny riadok v strede"),
		TestCase("edge_multi_indent", '"""text\n   """', True, 'Test: Indent pred """'),
		TestCase("edge_multi_escape", '"""Hello\\nWorld"""', True, "Test: Escape vo viacriadkovom (doslovný)"),
		
		# edge_identifiers.wren - podčiarkovníky
		TestCase("edge_ident_underscore", "a_b", True, "Test: Identifikátor s _"),
		TestCase("edge_ident_trailing_underscore", "test_", True, "Test: _ na konci"),
		TestCase("edge_ident_double_underscore", "test__var", True, "Test: Dvojité __"),
		TestCase("edge_ident_triple_underscore", "___test", True, "Test: Globálna premenná ___test (OK)"),
		
		# edge_identifiers.wren - podobné keywordom
		TestCase("edge_ident_iff", "iff", True, "Test: Identifikátor iff"),
		TestCase("edge_ident_var_caps", "VAR", True, "Test: Identifikátor VAR"),
		TestCase("edge_ident_whilee", "whilee", True, "Test: Identifikátor whilee"),
		TestCase("edge_ident_nulll", "nulll", True, "Test: Identifikátor nulll"),
		
		# edge_identifiers.wren - s terminátormi
		TestCase("edge_kw_if_paren", "if(", True, "Test: if s ("),
		TestCase("edge_kw_else_paren", "else)", True, "Test: else s )"),
		TestCase("edge_kw_while_brace", "while{", True, "Test: while s {"),
		TestCase("edge_kw_var_assign", "var=", True, "Test: var s ="),
	])
	
	# -------------------------------------------------------------------------
	# CHYBOVÉ PRÍPADY Z edge_errors.wren
	# -------------------------------------------------------------------------
	tests.extend([
		# Neplatné escape sekvencie
		TestCase("err_bad_escape", '"test\\z"', False, "Test: CHYBA - Neplatná escape sekvencia \\z"),
		TestCase("err_hex_incomplete", '"\\x4"', False, "Test: CHYBA - Neúplný hex escape (len 1 cifra)"),
	])
	
	# -------------------------------------------------------------------------
	# KOMPLEXNÉ MULTI-TOKENOVÉ SEKVENCIE
	# -------------------------------------------------------------------------
	tests.extend([
		# Import statements
		TestCase("seq_import_simple", 'import "ifj25"', True, "Test: SEKV - import string"),
		TestCase("seq_import_for", 'import "ifj25" for Ifj', True, "Test: SEKV - import for identifier"),
		TestCase("seq_import_complex", 'import "module" for MyClass', True, "Test: SEKV - import s class názvom"),
		
		# Class definitions
		TestCase("seq_class_empty", "class Program {}", True, "Test: SEKV - prázdna class"),
		TestCase("seq_class_method", "class Test { static main() {} }", True, "Test: SEKV - class s metodou"),
		TestCase("seq_class_nested", "class Outer { class Inner {} }", True, "Test: SEKV - vnorené classy"),
		
		# Function definitions
		TestCase("seq_func_no_params", "static func() { return 42 }", True, "Test: SEKV - funkcia bez parametrov"),
		TestCase("seq_func_one_param", "static func(x) { return x }", True, "Test: SEKV - funkcia s 1 parametrom"),
		TestCase("seq_func_multi_params", "static func(a, b, c) {}", True, "Test: SEKV - funkcia s viac parametrami"),
		TestCase("seq_func_complex", "static compute(x, y) { return x * y + 42 }", True, "Test: SEKV - funkcia s výrazom"),
		
		# Variable declarations
		TestCase("seq_var_decl", "var x", True, "Test: SEKV - var deklarácia"),
		TestCase("seq_var_assign", "var x = 42", True, "Test: SEKV - var s priradením"),
		TestCase("seq_var_expr", "var result = (a + b) * c", True, "Test: SEKV - var s výrazom"),
		TestCase("seq_var_string", 'var message = "Hello World"', True, "Test: SEKV - var so stringom"),
		TestCase("seq_var_multi", 'var text = """line1\nline2"""', True, "Test: SEKV - var s multiline"),
		
		# If statements
		TestCase("seq_if_simple", "if (true) {}", True, "Test: SEKV - if prázdny"),
		TestCase("seq_if_else", "if (x > 0) {} else {}", True, "Test: SEKV - if-else"),
		TestCase("seq_if_compare", "if (a == b) { return true } else { return false }", True, "Test: SEKV - if s return"),
		TestCase("seq_if_nested", "if (x > 0) { if (y > 0) {} }", True, "Test: SEKV - vnorené if"),
		TestCase("seq_if_complex", "if ((a + b) * c > d - e) {}", True, "Test: SEKV - if s komplexným výrazom"),
		
		# While loops
		TestCase("seq_while_simple", "while (true) {}", True, "Test: SEKV - while prázdny"),
		TestCase("seq_while_counter", "while (i < 10) { i = i + 1 }", True, "Test: SEKV - while s počítadlom"),
		TestCase("seq_while_compare", "while (x > 0) { x = x - 1 }", True, "Test: SEKV - while s porovnaním"),
		TestCase("seq_while_break", "while (true) { if (x > 10) { break } }", True, "Test: SEKV - while s break"),
		TestCase("seq_while_continue", "while (i < 10) { i = i + 1 continue }", True, "Test: SEKV - while s continue"),
		
		# For loops
		TestCase("seq_for_simple", "for (var i = 0) {}", True, "Test: SEKV - for s deklaráciou"),
		TestCase("seq_for_iterate", "for (i in collection) {}", True, "Test: SEKV - for iterácia"),
		
		# Expressions
		TestCase("seq_expr_arith", "result = 1 + 2 - 3 * 4 / 5", True, "Test: SEKV - aritmetický výraz"),
		TestCase("seq_expr_parens", "result = ((1 + 2) * (3 - 4)) / 5", True, "Test: SEKV - výraz so zátvorkami"),
		TestCase("seq_expr_compare", "result = (a == b) != (c == d)", True, "Test: SEKV - porovnávacie výrazy"),
		TestCase("seq_expr_mixed", "result = (x + 3.14) * 2 - 1e5", True, "Test: SEKV - mix int/float/exp"),
		
		# Function calls
		TestCase("seq_call_no_args", "Ifj.write()", True, "Test: SEKV - volanie bez argumentov"),
		TestCase("seq_call_one_arg", "Ifj.write(42)", True, "Test: SEKV - volanie s 1 argumentom"),
		TestCase("seq_call_multi_args", 'Ifj.write("test", 42, 3.14)', True, "Test: SEKV - volanie s viac argumentmi"),
		TestCase("seq_call_nested", "func1(func2(func3()))", True, "Test: SEKV - vnorené volania"),
		TestCase("seq_call_chain", "obj.method1().method2().prop", True, "Test: SEKV - reťazenie volaní"),
		
		# String operations
		TestCase("seq_str_concat", '"Hello" + " " + "World"', True, "Test: SEKV - spájanie stringov"),
		TestCase("seq_str_multiply", '"test" * 3', True, "Test: SEKV - násobenie stringu"),
		TestCase("seq_str_compare", '"a" == "b"', True, "Test: SEKV - porovnanie stringov"),
		TestCase("seq_str_escape", '"Line1\\nLine2\\tTab\\x41"', True, "Test: SEKV - string s escape"),
		
		# Comments with code
		TestCase("seq_comment_inline", "var x = 42 // komentar", True, "Test: SEKV - inline komentár"),
		TestCase("seq_comment_block", "var x = /* init */ 42", True, "Test: SEKV - blokový komentár v kóde"),
		TestCase("seq_comment_multi", "x = /* a */ 1 + /* b */ 2", True, "Test: SEKV - viac komentárov"),
		TestCase("seq_comment_nested", "/* outer /* inner */ */ var x = 1", True, "Test: SEKV - vnorený komentár pred kódom"),
		
		# Global variables
		TestCase("seq_global_assign", "__config = 100", True, "Test: SEKV - globálna premenná priradenie"),
		TestCase("seq_global_use", "result = __global + 42", True, "Test: SEKV - použitie globálnej"),
		TestCase("seq_global_complex", "__data = (x + y) * z", True, "Test: SEKV - globálna s výrazom"),
		
		# Return statements
		TestCase("seq_return_simple", "return 42", True, "Test: SEKV - return s hodnotou"),
		TestCase("seq_return_null", "return null", True, "Test: SEKV - return null"),
		TestCase("seq_return_expr", "return (a + b) * c", True, "Test: SEKV - return s výrazom"),
		TestCase("seq_return_call", "return func(x, y)", True, "Test: SEKV - return s volaním"),
		
		# Type checks
		TestCase("seq_type_num", "if (x is Num) {}", True, "Test: SEKV - type check Num"),
		TestCase("seq_type_string", "if (s is String) {}", True, "Test: SEKV - type check String"),
		TestCase("seq_type_null", "if (val is Null) {}", True, "Test: SEKV - type check Null"),
		
		# Complex real-world snippets
		TestCase("seq_real_factorial", 
			"static factorial(n) { if (n < 2) { return 1 } else { return n * factorial(n - 1) } }",
			True, "Test: SEKV - faktoriál funkcia"),
		
		TestCase("seq_real_loop",
			"var i = 0\nwhile (i < 10) { Ifj.write(i)\ni = i + 1 }",
			True, "Test: SEKV - loop s outputom"),
		
		TestCase("seq_real_input",
			'Ifj.write("Enter number:\\n")\nvar x = Ifj.read_num()\nif (x != null) { Ifj.write(x) }',
			True, "Test: SEKV - input/output sekvencia"),
		
		TestCase("seq_real_class_full",
			'import "ifj25" for Ifj\nclass Program { static main() { var x = 42\nIFj.write(x) } }',
			True, "Test: SEKV - celý mini program"),
		
		TestCase("seq_real_nested_blocks",
			"{ var x = 1\n{ var y = 2\n{ var z = 3\nresult = x + y + z } } }",
			True, "Test: SEKV - vnorené bloky"),
		
		# Edge: Whitespace variations
		TestCase("seq_ws_minimal", "var x=42", True, "Test: SEKV - bez medzier"),
		TestCase("seq_ws_maximal", "var   x   =   42", True, "Test: SEKV - veľa medzier"),
		TestCase("seq_ws_newlines", "var\nx\n=\n42", True, "Test: SEKV - newlines medzi tokenmi"),
		TestCase("seq_ws_mixed", " \tvar\t \tx\t=\t42 \t", True, "Test: SEKV - mix whitespace"),
		
		# Edge: Complex expressions from examples
		TestCase("seq_from_ex1",
			'var a = Ifj.read_num()\nif (a != null) { if (a < 0) {} else { var vysl = 1 } }',
			True, "Test: SEKV - z príkladu 1"),
		
		TestCase("seq_from_ex3",
			'var str1 = "Text"\nvar str2 = ", pokracovanie"\nstr2 = str1 + (str2 * 3)',
			True, "Test: SEKV - z príkladu 3"),
		
		TestCase("seq_from_ex4",
			'var s = """ahoj\n    """\nvar d = printChars(s)',
			True, "Test: SEKV - z príkladu 4 multiline"),
		
		# Edge: All operators in sequence
		TestCase("seq_all_ops",
			"a + b - c * d / e == f != g < h <= i > j >= k",
			True, "Test: SEKV - všetky operátory"),
		
		# Edge: All keywords in sequence
		TestCase("seq_all_keywords",
			"import class for if else while static return var Num String Null is null break continue in",
			True, "Test: SEKV - všetky keywordy"),
		
		# Edge: Long token sequence
		TestCase("seq_long_chain",
			"var result = obj.method().property.another().field.get()",
			True, "Test: SEKV - dlhý reťazec tokenov"),
		
		# Edge: Multiple statements
		TestCase("seq_multi_statements",
			"var x = 1\nvar y = 2\nvar z = x + y\nreturn z",
			True, "Test: SEKV - viac príkazov za sebou"),
	])
	
	# -------------------------------------------------------------------------
	# RANDOM EDGE CASES - POTENCIÁLNE CHYBY
	# -------------------------------------------------------------------------
	tests.extend([
		# Edge: Čísla na hraniciach
		TestCase("edge_zero_variants", "0 0x0 0.0 0e0 0e+0 0e-0", True, "Test: EDGE - všetky formy nuly"),
		TestCase("edge_one_variants", "1 0x1 1.0 1e0 1e+0 1e-0", True, "Test: EDGE - všetky formy jednotky"),
		TestCase("edge_negative_expr", "0-1 0-0x1 0-1.0 0-1e5", True, "Test: EDGE - záporné výrazy"),
		TestCase("edge_hex_lowercase", "0xabcdef 0x123456", True, "Test: EDGE - hex lowercase"),
		TestCase("edge_hex_uppercase", "0xABCDEF 0xFFFFFF", True, "Test: EDGE - hex uppercase"),
		TestCase("edge_float_exp_case", "1e5 1E5 1.5e-10 1.5E+10", True, "Test: EDGE - exponent case"),
		
		# Edge: String hraničné prípady
		TestCase("edge_str_only_escape", '"\\n\\t\\r\\\\\\"\\x20"', True, "Test: EDGE - len escape sekvencie"),
		TestCase("edge_str_hex_boundary", '"\\x00\\xFF\\x7F"', True, "Test: EDGE - hex hranice"),
		TestCase("edge_str_repeated_escape", '"\\n\\n\\n\\t\\t\\t"', True, "Test: EDGE - opakované escape"),
		TestCase("edge_str_backslash_end", '"test\\\\"', True, "Test: EDGE - backslash na konci"),
		TestCase("edge_str_quotes_escape", '"\\"\\"\\"\\""', True, "Test: EDGE - samé úvodzovky"),
		TestCase("edge_multiline_only_ws", '"""   \n\t  \n   """', True, "Test: EDGE - multiline len whitespace"),
		TestCase("edge_multiline_two_quotes", '"""a""b"""', True, "Test: EDGE - dve úvodzovky vo vnútri"),
		TestCase("edge_multiline_escape_literal", '"""\\x41\\n"""', True, "Test: EDGE - escape literal v multiline"),
		
		# Edge: Identifikátory hraničné
		TestCase("edge_ident_all_underscore", "test_____var", True, "Test: EDGE - veľa podčiarknutí"),
		TestCase("edge_ident_numbers_end", "test123456789", True, "Test: EDGE - veľa číslic"),
		TestCase("edge_ident_case_sensitive", "Test TEST test TeSt", True, "Test: EDGE - case sensitivity"),
		TestCase("edge_global_long", "__" + "g" * 50, True, "Test: EDGE - dlhá globálna premenná"),
		TestCase("edge_ident_keyword_prefix", "ifj import0 class1", True, "Test: EDGE - začína ako keyword"),
		TestCase("edge_ident_all_caps", "VARIABLE CONSTANT VALUE", True, "Test: EDGE - CAPS identifikátory"),
		
		# Edge: Operátory a separátory kombinácie
		TestCase("edge_ops_no_space", "1+2-3*4/5", True, "Test: EDGE - operátory bez medzier"),
		TestCase("edge_ops_many_space", "1  +  2  -  3", True, "Test: EDGE - veľa medzier"),
		TestCase("edge_compare_chain", "a<b b<=c c>d d>=e", True, "Test: EDGE - reťaz porovnaní"),
		TestCase("edge_assign_chain", "a=b=c=d=0", True, "Test: EDGE - reťaz priradení"),
		TestCase("edge_dot_multiple", "obj.a.b.c.d.e", True, "Test: EDGE - veľa bodiek"),
		TestCase("edge_parens_deep", "((((((1))))))", True, "Test: EDGE - hlboké zátvorky"),
		TestCase("edge_braces_deep", "{{{{{{}}}}}}", True, "Test: EDGE - hlboké kučeravé"),
		TestCase("edge_mixed_brackets", "({({()})})", True, "Test: EDGE - mix zátvoriek"),
		TestCase("edge_comma_separated", "a,b,c,d,e,f,g", True, "Test: EDGE - veľa čiarok"),
		
		# Edge: Komentáre extrémne prípady
		TestCase("edge_comment_long_line", "// " + "x" * 200, True, "Test: EDGE - dlhý jednoriadkový"),
		TestCase("edge_comment_many_nested", "/* 1 /* 2 /* 3 /* 4 */ 3 */ 2 */ 1 */", True, "Test: EDGE - 4 úrovne vnorovania"),
		TestCase("edge_comment_stars_inside", "/* ** *** **** ***** */", True, "Test: EDGE - hviezdy vo vnútri"),
		TestCase("edge_comment_slashes_inside", "/* / // /// //// */", True, "Test: EDGE - lomky vo vnútri"),
		TestCase("edge_comment_code_like", "/* if (x > 0) { return x } */", True, "Test: EDGE - kód v komentári"),
		TestCase("edge_comment_between_tokens", "var/* */x/* */=/* */42", True, "Test: EDGE - komentáre medzi tokenmi"),
		TestCase("edge_comment_newlines", "/*\n\n\n\n\n*/", True, "Test: EDGE - samé newlines v komentári"),
		
		# Edge: Whitespace extrémne
		TestCase("edge_ws_tabs_only", "\t\t\t42\t\t\t", True, "Test: EDGE - len taby"),
		TestCase("edge_ws_spaces_many", "     " + " " * 50 + "42", True, "Test: EDGE - veľa medzier"),
		TestCase("edge_ws_newlines_many", "\n\n\n\n\n42\n\n\n\n\n", True, "Test: EDGE - veľa newlines"),
		TestCase("edge_ws_mixed_crazy", " \t \n \t\n\t 42 \n\t \n\t ", True, "Test: EDGE - crazy mix whitespace"),
		
		# Edge: Kombinácie tokenov
		TestCase("edge_number_string_number", '42 "test" 3.14', True, "Test: EDGE - číslo string číslo"),
		TestCase("edge_keyword_ident_keyword", "if test else", True, "Test: EDGE - keyword ident keyword"),
		TestCase("edge_global_local_global", "__a b __c", True, "Test: EDGE - globálna lokálna globálna"),
		TestCase("edge_hex_float_hex", "0xFF 3.14 0xAB", True, "Test: EDGE - hex float hex"),
		TestCase("edge_multiline_single_multi", '"""a""" "b" """c"""', True, "Test: EDGE - multi single multi string"),
		
		# Edge: Expressions extrémne
		TestCase("edge_expr_precedence", "1+2*3-4/5", True, "Test: EDGE - precedencia operátorov"),
		TestCase("edge_expr_unary_like", "0-0-0-0-0", True, "Test: EDGE - unárne mínus simulácia"),
		TestCase("edge_expr_bool_like", "1==1!=0", True, "Test: EDGE - boolean výrazy"),
		TestCase("edge_expr_nested_call", "f(g(h(i(j()))))", True, "Test: EDGE - hlboko vnorené volania"),
		TestCase("edge_expr_arithmetic_all", "a+b-c*d/e", True, "Test: EDGE - všetky aritmetické"),
		TestCase("edge_expr_comparison_all", "a<b b<=c c>d d>=e e==f f!=g", True, "Test: EDGE - všetky porovnania"),
		
		# Edge: Keywords v rôznych kombináciách
		TestCase("edge_kw_all_types", "Num String Null", True, "Test: EDGE - všetky typy"),
		TestCase("edge_kw_control_flow", "if else while for in return break continue", True, "Test: EDGE - control flow"),
		TestCase("edge_kw_declaration", "var class static import", True, "Test: EDGE - deklarácie"),
		TestCase("edge_kw_in_expression", "x is Num", True, "Test: EDGE - is vo výraze"),
		TestCase("edge_kw_null_operations", "null==null null!=x", True, "Test: EDGE - null operácie"),
		
		# Edge: Hraničné prípady zo zadania
		TestCase("edge_import_variants", 'import "a" import "b" for C', True, "Test: EDGE - viac importov"),
		TestCase("edge_class_minimal", "class X{}", True, "Test: EDGE - minimálna class"),
		TestCase("edge_func_minimal", "static f(){}", True, "Test: EDGE - minimálna funkcia"),
		TestCase("edge_if_minimal", "if(1){}", True, "Test: EDGE - minimálny if"),
		TestCase("edge_while_minimal", "while(1){}", True, "Test: EDGE - minimálny while"),
		TestCase("edge_for_minimal", "for(i in x){}", True, "Test: EDGE - minimálny for"),
		TestCase("edge_for_range", "for(i in 0..10){}", True, "Test: EDGE - for s range"),
		TestCase("edge_for_range_exclusive", "for(i in 0...10){}", True, "Test: EDGE - for s exclusive range"),
		
		# Edge: Reálne scenáre potenciálne problematické
		TestCase("edge_real_empty_func", "static main(){}", True, "Test: EDGE - prázdna main"),
		TestCase("edge_real_getter", "static x{return __x}", True, "Test: EDGE - getter"),
		TestCase("edge_real_setter", "static x=(v){__x=v}", True, "Test: EDGE - setter"),
		TestCase("edge_real_oneliner", 'static f(x){return x*2}Ifj.write(f(21))', True, "Test: EDGE - all on one line"),
		TestCase("edge_real_nested_if", "if(a){if(b){if(c){}}}", True, "Test: EDGE - 3x vnorený if"),
		TestCase("edge_real_nested_while", "while(a){while(b){while(c){}}}", True, "Test: EDGE - 3x vnorený while"),
		
		# Edge: Potenciálne problémové sekvencie
		TestCase("edge_prob_zero_exp", "0e0 0e+0 0e-0 0.0e0", True, "Test: EDGE - nula s exponentom"),
		TestCase("edge_prob_dot_after_num", "42 . method", True, "Test: EDGE - bodka po čísle"),
		TestCase("edge_prob_ops_in_expr", "a + b - c * d / e", True, "Test: EDGE - operátory vo výraze"),
		TestCase("edge_prob_quote_simple", '"\\"" """test"""', True, "Test: EDGE - quotes patterns"),
		TestCase("edge_prob_globals", "__a __b __c", True, "Test: EDGE - globálne premenné"),
		
		# Edge: String obsahy špeciálne
		TestCase("edge_str_numbers", '"0123456789"', True, "Test: EDGE - string len čísla"),
		TestCase("edge_str_operators", '"+--*/==!="', True, "Test: EDGE - string operátory"),
		TestCase("edge_str_keywords", '"if else while for"', True, "Test: EDGE - string keywords"),
		TestCase("edge_str_special_chars", '"!@#$%^&*()_+-={}[]|:;<>,.?/"', True, "Test: EDGE - special chars"),
		TestCase("edge_str_spaces_only", '"     "', True, "Test: EDGE - string len medzery"),
		TestCase("edge_str_tabs_only", '"\\t\\t\\t\\t"', True, "Test: EDGE - string len taby"),
		
		# Edge: Multiline extrémne
		TestCase("edge_multi_empty_lines", '"""\\n\\n\\n\\n"""', True, "Test: EDGE - multiline prázdne riadky"),
		TestCase("edge_multi_long_text", '"""' + 'a' * 100 + '"""', True, "Test: EDGE - multiline dlhý text"),
		TestCase("edge_multi_trim_test", '"""   \\ntext\\n   """', True, "Test: EDGE - multiline trim test"),
		
		# Edge: Chybové prípady pre overenie (musia zlyhať!)
		TestCase("edge_err_single_underscore", "_", False, "Test: EDGE ERR - jedna podčiarka"),
		TestCase("edge_err_underscore_prefix", "_test", False, "Test: EDGE ERR - začína _"),
		TestCase("edge_err_leading_zero", "01 02 03", False, "Test: EDGE ERR - leading zeros"),
		TestCase("edge_err_unclosed_str", '"test', False, "Test: EDGE ERR - neukončený string"),
		TestCase("edge_err_unclosed_multi", '"""test', False, "Test: EDGE ERR - neukončený multiline"),
		TestCase("edge_err_unclosed_comment", "/* test", False, "Test: EDGE ERR - neukončený komentár"),
		TestCase("edge_err_bad_hex_escape", '"\\xGG"', False, "Test: EDGE ERR - zlý hex escape"),
		TestCase("edge_err_bad_escape", '"\\z"', False, "Test: EDGE ERR - neplatný escape"),
		TestCase("edge_err_str_with_real_newline", '"test\n"', False, "Test: EDGE ERR - reálny newline v stringu"),
		
		# Edge: Kombinácie všetkého
		TestCase("edge_combo_mega",
			'class X{static f(){var __g=0xFF while(__g>0){__g=__g-1}return __g}}',
			True, "Test: EDGE - mega kombinácia"),
		
		TestCase("edge_combo_all_tokens",
			'import "ifj25" for Ifj class P { static main() { var x = 42 if (x > 0) { Ifj.write(x) } else { return null } } }',
			True, "Test: EDGE - všetky typy tokenov"),
		
		TestCase("edge_combo_nested_everything",
			'{{{var a=1}{{var b=2}}{var c=3}}}',
			True, "Test: EDGE - vnorené všetko"),
		
		TestCase("edge_combo_operators_everywhere",
			'a+b-c*d/e==f!=g<h<=i>j>=k',
			True, "Test: EDGE - operátory všade"),
		
		TestCase("edge_combo_strings_everywhere",
			'"a"+"b"+"c"*3',
			True, "Test: EDGE - stringy všade"),
	])
	
	return tests

# =============================================================================
# HLAVNÝ PROGRAM
# =============================================================================

def main():
	# Kontrola, či existuje lexer
	if not os.path.exists("./test-scanner"):
		print("❌ CHYBA: Lexer './test-scanner' neexistuje!")
		print("   Spusti najprv: make")
		sys.exit(1)
	
	# Vytvor tester
	tester = LexerTester("./test-scanner")
	
	# Získaj test cases
	test_cases = get_test_cases()
	
	# Spusti testy
	tester.run_all_tests(test_cases)
	
	# Exit code podľa výsledkov
	failed_count = sum(1 for r in tester.test_results if not r.passed)
	sys.exit(0 if failed_count == 0 else 1)

if __name__ == "__main__":
	main()
