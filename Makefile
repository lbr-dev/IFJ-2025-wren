# Kompilátor
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g
# Hlavný program
TARGET = ifj-compiler
OBJS = syntax.o scanner.o symtable.o syntax_expr.o ast.o semantic.o generator.o code_generator.o stack.o
# Testy
TEST_SCANNER = test-scanner
OBJS_TEST_SCANNER = test_scanner.o scanner.o ast.o
TEST_SYMTABLE = test_symtable
TEST_AST = test_ast
TEST_EXPR_SANDBOX = expr_sandbox
OBJS_SANDBOX_EXPR = test_syntax_expr.o scanner.o symtable.o syntax_expr.o ast.o syntax.o semantic.o
ALL_TESTS= $(TEST_SCANNER) $(TEST_SYMTABLE) $(TEST_AST) $(TEST_EXPR_SANDBOX)
# Interpret generovaného kódu
DOCKER_INTERPRETER = docker.io/leondryaso/ic25int:latest

# ============================================================================
# Kompilácia hlavného programu
# ============================================================================

all: $(TARGET)

# Linkovanie hlavného programu
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# Všeobecné pravidlo pre kompiláciu .c na .o
%.o: %.c %.h
	$(CC) $(CFLAGS) -c $<

# ============================================================================
# Kompilácia testov
# ============================================================================

# Kompilácia testov pre scanner
$(TEST_SCANNER): $(OBJS_TEST_SCANNER)
	$(CC) $(CFLAGS) -o $@ $^

# Kompilácia testov pre symtable
$(TEST_SYMTABLE): test_symtable.o symtable.o
	$(CC) $(CFLAGS) -o $@ $^

# Kompilácia testov pre AST
$(TEST_AST): test_ast.o ast.o scanner.o
	$(CC) $(CFLAGS) -o $@ $^

# Kompilácia jednoduchého rozhrania pre parser výrazov
$(TEST_EXPR_SANDBOX): CFLAGS := $(CFLAGS) -DDEBUG_OUTPUT_ENABLED -DEXPR_SANDBOX
$(TEST_EXPR_SANDBOX): $(OBJS_SANDBOX_EXPR)
	$(CC) $(CFLAGS) -o $@ $^

# Kompilácia všetkých testov
tests-all: $(ALL_TESTS)

# ============================================================================
# Spustenie testov
# ============================================================================

# Spustenie komunitných testov
run-com-tests: $(TARGET)
	cd tests && bash run_all_tests.sh

# Spustenie testera scanneru
run-test-scanner: $(TEST_SCANNER)
	./test-scanner

# Spustenie automatických testov scanneru (Python tester)
run-test-scanner-py: $(TEST_SCANNER)
	./scanner_tests.py

# Spustenie testov symtable
run-test-symtable: $(TEST_SYMTABLE)
	./$(TEST_SYMTABLE)

# Spustenie testov symtable s Valgrindom
run-valgrind-symtable: $(TEST_SYMTABLE)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(TEST_SYMTABLE)

# Spustenie testov AST
run-test-ast: $(TEST_AST)
	./$(TEST_AST)

# Spustenie testov AST s Valgrindom
run-valgrind-ast: $(TEST_AST)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(TEST_AST)

# ============================================================================
# Docker interpreter - spustenie IFJcode25 súboru
# Použitie: make run-docker FILE=code.ifjcode25 (cesta k súboru)
# ============================================================================

run-docker:
	@if [ -z "$(FILE)" ]; then \
		echo "Chyba: Nezadaná cesta k souboru. Použití: make run-docker FILE=neco.ifjcode25"; \
		exit 1; \
	fi && \
	echo "!=> Spouštím interpret kódu Docker pro soubor: $(FILE)" && \
	podman run --rm --platform linux/amd64 -v $(CURDIR)/$(FILE):/app/prog:ro \
		$(DOCKER_INTERPRETER) prog

run-docker-v:
	@if [ -z "$(FILE)" ]; then \
		echo "Chyba: Nezadaná cesta k souboru. Použití: make run-docker-v FILE=neco.ifjcode25"; \
		exit 1; \
	fi && \
	echo "!=> Spouštím interpret kódu Docker pro soubor: $(FILE)" && \
	podman run --rm --platform linux/amd64 -v $(CURDIR)/$(FILE):/app/prog:ro \
		$(DOCKER_INTERPRETER) prog -v


run-docker-args:
	@if [ -z "$(FILE)" ]; then \
		echo "Chyba: Nezadaná cesta k souboru. Použití: make run-docker-args FILE=neco.ifjcode25 ARGS=..."; \
		exit 1; \
	fi && \
	echo "!=> Spouštím interpret kódu Docker pro soubor: $(FILE) se vstupem: $(ARGS)" && \
	echo "$(ARGS)" | podman run -i --rm --platform linux/amd64 -v $(CURDIR)/$(FILE):/app/prog:ro \
		$(DOCKER_INTERPRETER) prog


# ============================================================================
# Zabalenie pre odovzdanie
# ============================================================================

pdfize: docs/dokumentace.docx
	libreoffice --headless --convert-to pdf:writer_pdf_Export --outdir docs/ docs/dokumentace.docx

bundle: pdfize
	@rm -f xpacajl00.zip &&\
	mkdir -p neodovzdavane &&\
	mv test*.c neodovzdavane/ &&\
	zip xpacajl00.zip *.c *.h Makefile rozsireni rozdeleni dokumentace.pdf

unbundle:
	cd neodovzdavane &&\
	mv test*.c .. &&\
	rm -rf neodovzdavane

# ============================================================================
# Ostatné
# ============================================================================

# Upratanie vytvorených súborov
clean:
	rm -f $(OBJS) $(OBJS_TEST_SCANNER) $(OBJS_SANDBOX_EXPR) $(OBJS_GENERATE) $(TARGET) \
		test_symtable.o test_ast.o $(TEST_SYMTABLE) $(TEST_AST) $(TEST_SCANNER) $(TEST_EXPR_SANDBOX)

.PHONY: all tests-all clean bundle \
		run-test-scanner run-test-symtable run-test-ast run-test-generate run-test-generate-nosem \
		run-valgrind-symtable run-valgrind-ast run-tests
