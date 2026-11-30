# Nova: a small C-style language with classes (flex + bison)

Course project for **CMP(N)403 Languages and Compilers**, Cairo University, Fall 2026.

**Team** (each member owns one language area in both phases; details in `docs/modules/README.md` in the repository):

| Name | ID | Area (Phase 1 grammar/lexer + Phase 2 checks and quadruples) |
|---|---|---|
| Yousef Mohamed Elessawy Elnaqieb | 1220300 | Front end and pipeline: lexer, driver, syntax tree, GUI, g++ differential test |
| Ahmed Sameh Salah Moselhi | 4230138 | Declarations, scopes, functions: their grammar, symbol table, declaration/initialization checks, function quadruples, test runner, report build |
| Mohamed Reda Mohamed Osman | 1220142 | Statements and expressions: their grammar, type checks, quadruple generator core, statement/expression and conversion quadruples |
| Mohamed Ashraf Mohamed Karamallah | 4230167 | Classes, objects, syntax errors: their grammar, error recovery and messages, class checks, extra checks, class/object quadruples, quad VM |

Nova is a C/C++-style language: variables and constants, expressions, all C control flow plus `repeat … until`, nested scopes, functions with default parameters, and classes (fields, methods, constructors, `this`, `public`/`private`, single inheritance, `new`, member access with `.`). The full specification (tokens, grammar, precedence) is in [`LANGUAGE.md`](docs/architecture/HLD.md) (`docs/architecture/HLD.md` in the repository).

| Phase | Due | Status |
|---|---|---|
| Phase 1: lexer (`src/lexer.l`) + parser (`src/parser.y`) | Wed 2026-12-02 (week 11) | Done |
| Phase 2: symbol table, quadruples, syntax error handler, semantic analyzer, document, GUI | Week 14 | Done |

<!-- team-start: this section is for the team only; make dist removes it from the hand-in zip -->
## 👋 Teammates: start here (first-time review guide)

Welcome! Everything is built and tested. Your job is to **own and be able to defend your slice**, and to sanity-check it against last semester's project. Plan about 2 hours.

### 1. Get it running (15 min)

```sh
git clone https://github.com/3essawyy/Lex-YACC && cd Lex-YACC
# WSL / Linux (see docs/SystemGuides/SG-001-setup-and-build.md for the full guide)
sudo apt install -y flex bison g++ make python3
make            # -> ./nova
make test       # expect: 36/36 passed
./nova --tokens tests/run/04_classes.nv   # token stream, symbol table, quadruples
python3 gui/nova_gui.py                   # the GUI (bonus)
```

Two branches matter:

| Branch | What | How to look at it |
|---|---|---|
| `main` | Phase 2 (everything) | default |
| `phase1-submission` | The Phase 1 hand-in (lexer + parser only, plus error recovery and `--tokens`) | `git switch phase1-submission`, then `make && make test` (26/26), then `git switch main` |

### 2. Find your slice

Each person owns one language area **in both phases**. The split is measured to be equal per phase; the full table with file and function names is in [docs/modules/README.md](docs/modules/README.md).

| You | Slice | Phase 1: read | Phase 2: read | Your tests | Defense notes ("Explain it" sections) |
|---|---|---|---|---|---|
| Yousef | Front end and pipeline | `src/lexer.l`, `yylex` at the end of `src/parser.y`, `src/main.cpp` | `src/ast.*`, the actions in `src/parser.y`, `gui/nova_gui.py`, `tools/difftest.py` | `invalid/03 04 05 12` | T-004, T-007, T-012 |
| Ahmed | Declarations, scopes, functions | `parser.y` rules `program` … `param`, `block`, `stmt_list`, `for_init`; `tests/run_tests.py` | `src/symtab.*`, `src/types.hpp`, declaration/initialization parts of `src/semantic.cpp`, function quads in `src/quads.cpp` | `valid/01 04 05 07`, `semantic/01 03 05`, `run/03` | T-003, T-008, T-009 |
| Mohamed Reda | Statements and expressions | `parser.y` rules `stmt` … `arg_list` (precedence levels, dangling else) | expression/statement checks in `src/semantic.cpp`, core + statement/expression quads in `src/quads.cpp` | `valid/02 03`, `invalid/01 02 10 13`, `semantic/02`, `run/01 02` | T-005, T-009, T-010 |
| Mohamed Ashraf | Classes, objects, syntax errors | `parser.y` rules `class_decl` … `ctor_def`, every `error` rule, `yyreport_syntax_error`; `src/diag.*` | class checks and extra checks in `src/semantic.cpp`, class quads in `src/quads.cpp`, `tools/quadvm.py` | `valid/06`, `invalid/06 07 08 09 11`, `semantic/04 06`, `run/04` | T-005, T-007, T-009, T-010 |

Task files are in [docs/tasks/closed/](docs/tasks/closed/). The language spec is [docs/architecture/HLD.md](docs/architecture/HLD.md) and the architecture diagram is [docs/architecture/architecture.png](docs/architecture/architecture.png).

### 3. Review your bit (checklist)

- [ ] Read your Phase 1 rules and your Phase 2 functions. Can you explain each one in two sentences?
- [ ] Run your tests: `./nova tests/<folder>/<file>`. Add `--tokens`, `--symbols` or `--quads` to see each stage.
- [ ] Try to break it: write 3 small programs in your area (one valid, one with a syntax error, one with a semantic error) and check the output makes sense. If you find a bug, write it down with the program (don't fix it silently).
- [ ] Read your "Explain it" sections and the decisions behind your area ([docs/decisions/](docs/decisions/): ADR-003 language, ADR-005 zero conflicts, ADR-006 semantic rules, ADR-007 quadruples, ADR-008 GUI).
- [ ] Practice the two questions the TA is most likely to ask you: *"show me where X is handled"* and *"what happens if I write Y?"*

### 4. Compare with last semester's work

A friend's Spring 2026 project (full mark, lost some bonus marks; **their brief had no classes**) is in [docs/RefrenceDocs/previous-semester/Compilers-Project.zip](docs/RefrenceDocs/previous-semester/Compilers-Project.zip). The full comparison, topic by topic with which side we took and why, is [docs/reports/comparison-previous-semester.md](docs/reports/comparison-previous-semester.md).

| You | Read these sections of the comparison | Look at these files in their zip |
|---|---|---|
| Yousef | 2.1 Lexer, 3.1 Architecture, 3.5 GUI, 3.6 Tooling | `lexer.l`, `gui.py`, `makefile` |
| Ahmed | 2.2 (functions, declarations), 3.3 Symbol table, 3.4 (initialization, unused), bug 3 in 3.2 | `Include/SymbolTable.h`, `Source/SymbolTable.c`, `Source/Parameter.c` |
| Mohamed Reda | 2.2 (precedence, statements), 3.2 bugs 1, 2, 4, 3.5 conversions | `parser.y` (expression and loop rules), `Source/Quadruple.c` |
| Mohamed Ashraf | 2.3 Syntax errors, 3.4 (extra checks), 3.5 bonuses (theirs has no classes: our class work is all new) | `parser.y` (`error` rules), `Source/ErrorHandler.c`, `Source/WarningHandler.c` |

To run theirs yourself (WSL, in a separate folder): `unzip Compilers-Project.zip && cd Compilers-Project && mkdir -p exe && bison -d parser.y && flex lexer.l && gcc -w -IInclude parser.tab.c lex.yy.c Source/*.c -o exe/compiler -lm`, then `./exe/compiler prog.txt` (it writes `exe/quadruples.txt`). Their syntax differs: functions are `function int f(int a) { … }`, and `if`/`while` bodies need braces.

> ⚠️ **Reference only. Never copy code from it.** Our design and code must stay our own; the comparison is for understanding and for defending our choices.

### 5. Team rules

- Work on `main`, commit messages `T-NNN: summary` or `docs: …`; keep `make` at **0 bison conflicts** and `make test` green before every commit.
- A syntax change updates `docs/architecture/HLD.md` in the same commit.
- Tell Yousef before pushing anything that changes behaviour. Don't touch `phase1-submission` (it's the hand-in).
- Questions or bugs: write them in the team chat with the file, the program you ran, and the output.
<!-- team-end -->

## Tools

| Tool | Version used |
|---|---|
| flex | 2.6.4 |
| bison (GNU Bison) | 3.8.2 |
| g++ | 13.3.0 (Ubuntu 24.04 in WSL); also tested with g++ 14.2 on Windows |
| GNU make | 4.3 |
| Python 3 (GUI and tests only) | 3.12 / 3.13 |

The scanner and parser are generated as C and compiled as C++17.

## Build

> **Requirements:** bison **≥ 3.6** and **g++** (C++17), not gcc. The old GnuWin32 tools from the course hints (bison 2.4, `bison --yacc`, `gcc y.tab.c lex.yy.c`) will **not** build this project. Use Option A, or Option B, which needs only g++.

**Option A: Linux / WSL (regenerates the lexer and parser):**
```sh
sudo apt install -y flex bison g++ make
make                 # -> ./nova
```

**Option B: only g++ (Windows or Linux, no flex/bison needed).** The submission zip includes the already-generated sources in `generated/`:
```sh
g++ -std=c++17 -Igenerated -Isrc -o nova generated/parser.tab.cpp generated/lex.yy.cpp src/*.cpp
```
On Windows add `-static` and use `-o nova.exe`.

## Run

```sh
./nova program.nv              # symbol table and quadruples
./nova --quads program.nv      # quadruples only (--symbols for the table only)
./nova --tokens program.nv     # also print every token the lexer produces
```

| Result | Output | Exit code |
|---|---|---|
| Program is valid | symbol table and quadruples; `compiled OK: N warning(s)` | 0 |
| Lexical or syntax error | `line N: ... error: ...` for each (the parser recovers and continues) | 1 |
| Semantic error | each error, and the symbol table; no quadruples | 1 |
| Wrong usage or unreadable file | message | 2 |

Errors and warnings go to stderr, the tables to stdout.

```text
$ ./nova tests/invalid/01_missing_semicolon.nv
line 3: syntax error: missing ';' at end of line (before 'x')
compilation failed: 1 error(s)
```

## GUI

```sh
python gui/nova_gui.py         # Windows
python3 gui/nova_gui.py        # Linux (needs python3-tk)
```
Build the compiler first. On Windows the GUI uses `nova.exe`; without it, it runs `./nova` through WSL.

## Example program

```cpp
class Point {
    int x;
    int y;
    Point(int px, int py) { x = px; this.y = py; }
    int sum() { return x + y; }
}

Point p = new Point(1, 2);
p.x = 10;
for (int i = 0; i < 3; i++) {
    if (p.sum() > 12) break;
    p.y += i;
}
repeat { p.x--; } until (p.x == 0);
print("sum:", p.sum());
```

## Tests

| Folder | Contents | Expected |
|---|---|---|
| `tests/valid/` | One file per language feature group and a full program | compiles |
| `tests/invalid/` | Lexical and syntax errors; line 1 states the expected error | the stated error lines |
| `tests/semantic/` | One file per semantic check; each line is marked with its expected error or warning | exactly those |
| `tests/run/` | Programs with a `.out` file | their quadruples, executed, print it |
| `tests/ta/` | Discussion test cases from the course | compile, except `test6.txt` (uses an uninitialized variable) |

```sh
make test        # or: python3 tests/run_tests.py
```

## Layout

| Path | Contents |
|---|---|
| `src/lexer.l`, `src/parser.y` | Lexical and syntax analyzers (flex, bison) |
| `src/ast.*`, `src/types.hpp` | Syntax tree and type helpers |
| `src/symtab.*`, `src/semantic.*` | Symbol table and semantic checks |
| `src/quads.*` | Quadruple generation |
| `src/diag.*`, `src/main.cpp` | Error collection and driver |
| `gui/` | GUI |
| `tools/quadvm.py` | Test tool: executes quadruples |
| `generated/` | *(zip only)* bison/flex output, for building without flex/bison |
| `tests/` | Test programs |
| `Makefile` | `make`, `make test`, `make run F=file`, `make dist`, `make clean` |
| `docs/` | *(repository only)* design decisions, report, tasks, guides |
