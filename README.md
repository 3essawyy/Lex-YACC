# Nova: a small C-style language with classes (flex + bison)

Course project for **CMP(N)403 Languages and Compilers**, Cairo University, Fall 2026.

**Team:**

| Name | ID | Phase 1 part (each member keeps the same language area in Phase 2) |
|---|---|---|
| Yousef Mohamed Elessawy Elnaqieb | 1220300 | Lexer (`lexer.l`: tokens, literals, lexical errors), `--tokens` token wrapper, driver (`main.cpp`) |
| Ahmed Sameh Salah Moselhi | 4230138 | Grammar: program, types, variables and constants, functions with default parameters, blocks and nested scopes; test runner (`make test`) |
| Mohamed Reda Mohamed Osman | 1220142 | Grammar: control flow (if/else, while, do-while, repeat-until, for, switch, jumps, print), expression precedence, zero conflicts |
| Mohamed Ashraf Mohamed Karamallah | 4230167 | Grammar: classes and objects (fields, methods, constructors, access, inheritance, `new`, `this`, `.`); syntax error recovery, messages and error collector (`diag.cpp`) |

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
g++ -std=c++17 -Igenerated -Isrc -o nova generated/parser.tab.cpp generated/lex.yy.cpp src/main.cpp src/diag.cpp
```
On Windows add `-static` and use `-o nova.exe` (otherwise a different `libstdc++` DLL on the PATH can stop it from starting).

## Run

```sh
./nova program.nv            # or: ./nova < program.nv
./nova --tokens program.nv   # also print every token the lexer produces
```

| Result | Output | Exit code |
|---|---|---|
| Program is valid | `parsed OK` | 0 |
| Lexical or syntax errors | every error, ordered by line, then `parsing failed: K error(s)` (on stderr) | 1 |
| Bad usage / file can't be opened | usage or system error message | 2 |

The parser **recovers** from syntax errors (bison `error` rules), so it reports every error in the file, not only the first. Messages:

| Kind | Examples |
|---|---|
| Lexical | `unexpected character '@'` · `unterminated comment` · `unterminated string` · `empty char literal` · `unterminated char literal` · `char literal holds more than one character` · `integer literal out of range` |
| Syntax | `unexpected X, expecting Y (near 'tok')` · `missing ';' at end of line (before 'tok')`, reported on the line where the `;` is missing |

Example:
```text
$ ./nova tests/invalid/11_many_errors.nv
line 3: syntax error: unexpected '*' (near '*')
line 5: syntax error: unexpected ')' (near ')')
line 7: syntax error: unexpected ')' (near ')')
line 10: syntax error: unexpected '=', expecting identifier (near '=')
parsing failed: 4 error(s)

$ printf 'int x = 5;\n' | ./nova --tokens
   1  int              int
   1  identifier       x
   1  '='              =
   1  integer          5
   1  ';'              ;
   2  end of file
parsed OK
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
| `tests/invalid/` | Lexical and syntax errors; line 1 of each file states the expected error line(s) | the stated error line(s) |
| `tests/ta/` | Discussion test cases from the course | `parsed OK` |

Run them all: `make test` (needs python3), or `for f in tests/*/*; do echo "$f"; ./nova "$f"; done`

## Layout

| Path | Contents |
|---|---|
| `src/lexer.l` | Lexical analyzer (flex) |
| `src/parser.y` | Syntax analyzer (bison) |
| `src/main.cpp` | Driver: reads the options and file, runs the parser, reports the result |
| `src/diag.cpp` | Collects lexical and syntax errors and prints them ordered by line |
| `generated/` | *(zip only)* bison/flex output, for building without flex/bison |
| `tests/` | Sample programs |
| `Makefile` | `make`, `make run F=file`, `make test`, `make dist`, `make clean` |
| `docs/` | *(repository only)* team documentation: design decisions, tasks, guides |
