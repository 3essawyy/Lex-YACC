# Nova: a small C-style language with classes (flex + bison)

Course project for **CMP(N)403 Languages and Compilers**, Cairo University, Fall 2026.

**Team:** *(names and IDs: TBD)*

Nova is a C/C++-style language: variables and constants, expressions, all C control flow plus `repeat … until`, nested scopes, functions with default parameters, and classes (fields, methods, constructors, `this`, `public`/`private`, single inheritance, `new`, member access with `.`). The full specification (tokens, grammar, precedence) is in [`LANGUAGE.md`](docs/architecture/HLD.md) (`docs/architecture/HLD.md` in the repository).

| Phase | Due | Status |
|---|---|---|
| Phase 1: lexer (`src/lexer.l`) + parser (`src/parser.y`) | Wed 2026-12-02 (week 11) | Done |
| Phase 2: symbol table, quadruples, syntax error handler, semantic analyzer, document | Week 14 | Not started |

## Tools

| Tool | Version used |
|---|---|
| flex | 2.6.4 |
| bison (GNU Bison) | 3.8.2 |
| g++ | 13.3.0 (Ubuntu 24.04 in WSL); also tested with g++ 14.2 on Windows |
| GNU make | 4.3 |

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
g++ -std=c++17 -Igenerated -Isrc -o nova generated/parser.tab.cpp generated/lex.yy.cpp src/main.cpp
```

## Run

```sh
./nova program.nv        # or: ./nova < program.nv
```

| Result | Output | Exit code |
|---|---|---|
| Program is valid | `parsed OK` | 0 |
| Lexical error | `line N: unexpected character 'c'` / `unterminated comment` / `unterminated string` (scanning continues) | 1 |
| Syntax error | `line N: syntax error, unexpected X, expecting Y (near 'tok')` (parsing stops) | 1 |
| File can't be opened | system error message | 2 |

Example:
```text
$ ./nova tests/invalid/01_missing_semicolon.nv
line 4: syntax error, unexpected ID, expecting ';' (near 'x')
```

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
| `tests/valid/` | One file per language feature group (declarations, expressions, control flow, scopes, functions, classes) and a full program | `parsed OK` |
| `tests/invalid/` | Lexical and syntax errors; line 1 of each file states the expected error | the stated error and line |
| `tests/ta/` | Discussion test cases from the course | `parsed OK` |

Run them all: `for f in tests/*/*; do echo "$f"; ./nova "$f"; done`

## Layout

| Path | Contents |
|---|---|
| `src/lexer.l` | Lexical analyzer (flex) |
| `src/parser.y` | Syntax analyzer (bison) |
| `src/main.cpp` | Driver: opens the file, runs the parser, reports the result |
| `generated/` | *(zip only)* bison/flex output, for building without flex/bison |
| `tests/` | Sample programs |
| `Makefile` | `make`, `make run F=file`, `make dist`, `make clean` |
| `docs/` | *(repository only)* team documentation: design decisions, tasks, guides |
