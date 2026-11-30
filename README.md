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
