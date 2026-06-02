# IFJ-2025-Wren-Compiler
Projekt na predmet IFJ - Formálne jazyky a prekladače

Krátky popis
------------

Tento repozitár obsahuje implementáciu prekladača pre projekt predmetu IFJ (IFJ-2025, inšpirovaný jazykom Wren). Projekt pokrýva lexikálnu analýzu, syntaktickú analýzu, sémantickú kontrolu a generovanie IFJcode25.

Zadanie
-------

Plné znenie zadania nájdete v [Zadání.pdf](docs/Zadání.pdf).

Dokumentácia
------------

Prehľad dokumentácie a interných pravidiel (precedencia, zostupy, FSM pre scanner) je v [dokumentace.pdf](dokumentace.pdf).

Implementované rozšírenia
-------------------------

Projekt podporuje nasledujúce implementované rozšírenia (popis v [Zadání.pdf](docs/Zadání.pdf)):

- FUNEXP
- EXTFUN
- ONELINEBLOCK
- CYCLES
- OPERATORS

Tím
----

- *Ľubor Pačaj* (xpacajl00) — vedúci tímu, lexikálny analyzátor
- *Tadeáš Erban* (xerbant00) — syntaktický analyzátor
- *Šimon Janata* (xjanats00) — sémantický analyzátor
- *Ondřej Volek* (xvoleko00) — generátor kódu

Hodnotenie
----------

**Celkové body: 17,73 / 18b** (+1,5b bonus za súťaž)

### Moduly prekladača (bez rozšírení)

| Modul | % | Body | Zlé kódy | Nesúhlasné výpisy |
| --- | ---: | ---: | ---: | ---: |
| Lexikálna analýza | 92 % | 166 / 180 | 7 % | — |
| Syntaktická analýza | 92 % | 232 / 250 | 7 % | — |
| Sémantická analýza | 80 % | 168 / 210 | 20 % | — |
| Sémantické/behové chyby | 80 % | 129 / 160 | 19 % | — |
| Interpretácia — základná | 91 % | 227 / 247 | 6 % | 2 % |
| Interpretácia — výrazy, vstavaná funkce | 90 % | 285 / 314 | 0 % | 9 % |
| Interpretácia — komplexná | 78 % | 371 / 471 | 21 % | 0 % |
| **Celkom bez rozšírení** | **86 %** | **1578 / 1832** | | |

### Rozšírenia

| Rozšírenie | % | Body |
| --- | ---: | ---: |
| FUNEXP | 100 % | 150 / 150 |
| EXTFUN | 100 % | 10 / 10 |
| CYCLES | 25 % | 25 / 100 |
| OPERATORS | 40 % | 10 / 25 |
| ONELINEBLOCK | 0 % | 0 / 25 |
| EXTSTAT | 0 % | 0 / 25 |
| BOOLTHEN | 0 % | 0 / 100 |
| STATICAN | 0 % | 0 / 215 |
| **Celkom rozšírenia** | **30 %** | **195 / 650** |

### Bonus

**Rýchlostná súťaž výstupného kódu: 4. miesto (1,5b)** — v rámci ročníka

Kompilácia a spustenie
------------

- Kompilácia projektu:
```bash
make
```

- Kompilácia a spustenie všetkých testov:
```bash
make tests-all
```

- Spustenie jednotlivých testov:

```bash
# Spustenie komunitných bash testov (lex/syntax/sémantika/codegen)
make run-com-tests
# Spustenie samostatného scanneru s výpisom tokenov
make run-test-scanner
# Spustenie automatických lexikálnych testov (python tester)
make run-test-scanner-py
# Spustenie symtable testov
make run-test-symtable
# Spustenie AST testov
make run-test-ast
# Spustenie testov s Valgrindom
make run-valgrind-symtable
make run-valgrind-ast
```

- Docker / kontajnerový interpret IFJcode25:

Makefile obsahuje ciele na spustenie interpretéra IFJcode25 v kontajneri (používa `podman` a obraz `docker.io/leondryaso/ic25int:latest`). Funkčné aj na ARMe :)  
Príklady:

```bash
# Spustenie interpretéra pre súbor
make run-docker FILE=path/to/program.ifjcode25

# Verbózne spustenie
make run-docker-v FILE=path/to/program.ifjcode25

# Spustenie s argumentami (prepíše sa premenná ARGS)
make run-docker-args FILE=path/to/program.ifjcode25 ARGS='some input'
```

- Poznámka: pre použitie kontajnerového obrazu je potrebné mať nainštalovaný `podman` alebo upraviť ciele na `docker` podľa systému. Alternativne sa v tests/tools nachádza binárka interpretéru pre linux `ic25int-linux-x86_64`, ktorú je možné spustiť priamo bez kontajnera.

### Testované na

| Operačný systém | Verzia | Architektúra |
| --- | --- | --- |
| Ubuntu | 24.04 LTS | x86_64, aarch64 |
| Debian | 13 | x86_64 |
| Arch Linux | — | x86_64 |
| Fedora | 42 | x86_64 |
| macOS | Tahoe | aarch64 |  
