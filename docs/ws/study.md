# Study guide (defense prep)

## Who owns what

Four slices; each member owns one language area in **both** phases and should explain it from token to quadruple. Proposed 2026-11-30, swap freely but keep sizes level. Size = non-blank lines of code and tests.

| Member (ID) | Phase 1: lexer + parser | Phase 2: symbols, checks, quads | Size P1 / P2 |
|---|---|---|---|
| Yousef Mohamed Elessawy Elnaqieb (1220300) | `lexer.l`; `--tokens` wrapper (`yylex` in `parser.y` epilogue); `main.cpp`; tests `invalid/03 04 05 12` | `ast.*` and parser actions; driver output; `gui/nova_gui.py`; `tools/difftest.py` | 210 / 690 |
| Ahmed Sameh Salah Moselhi (4230138) | rules `program` … `param`, `block`, `stmt_list`, `for_init`; `tests/run_tests.py`; tests `valid/01 04 05 07` | `symtab.*`, `types.hpp`; names, initialization, unused; function checks and quads; `tools/make_report.py`. In `semantic.cpp`: `Flow`, `declareFunctions`, `checkParams`, `functionBody`, `declaration`, `returnStatement`, `lookup`, `useValue`, `identifier`, `unusedWarnings`. In `quads.cpp`: `function`, `call`, `arguments` | 240 / 640 |
| Mohamed Reda Mohamed Osman (1220142) | rules `stmt` (not the `error` ones), `expr_opt`, `case_list`, `case_clause`, `expr` … `arg_list`; `%expect 0`; tests `valid/02 03`, `invalid/01 02 10 13` | type rules; quad core, statements, expressions, conversions; `tools/fuzz.py`. In `semantic.cpp`: `statement`, loops, `condition`, `convertible`, `typeOf`, `binaryOp`, `unaryOp`, `target`, `assignment`, `incDec` | 210 / 690 |
| Mohamed Ashraf Mohamed Karamallah (4230167) | rules `class_decl` … `ctor_def`, every `error` rule, `yyreport_syntax_error`, `diag.*`; tests `valid/06`, `invalid/06 07 08 09 11` | class checks, `switch` labels, constant folding, division by zero; class quads; `tools/quadvm.py`. In `semantic.cpp`: `declareClasses` … `declareCtor`, `classBody`, `canAccess`, `objectType`, `member`, `creation`, `switchStatement`, `caseLabel`, `isZero`. In `quads.cpp`: `describeClass`, `classCode`, `field`, `creation` | 220 / 680 |

Everyone: Phase 2 tests and report sections for their own slice.

## Explain it

### Build and packaging (T-002, T-006, T-013)
- `make` runs bison → flex → g++; generated files go to `build/`. Compiled as C++ for the Phase 2 data structures.
- *Why does the lexer depend on the parser?* Bison defines the token numbers (`%token`) in `parser.tab.hpp`.
- `make dist` zips the hand-in, including `generated/` so the grader needs no flex/bison.
- *Can it build on Windows?* `g++ -std=c++17 -Igenerated -Isrc -o nova generated/parser.tab.cpp generated/lex.yy.cpp src/*.cpp`
- The report is Markdown (reviewable in git), turned into `docs/Report.docx` by `tools/make_report.py`.

### Language spec (T-003, [HLD.md](design/HLD.md): §3 tokens, §4 grammar, §5 conflicts, §6 deferred checks)
- One nonterminal per precedence level (`E → E + T | T`), so precedence is visible in the grammar.
- *`Point p;` vs `p = 3;`?* One token of lookahead after the first ID: another ID means it was a type name.
- *Dangling else?* `%precedence IFX` below `ELSE`, so `else` shifts onto the nearest `if`.
- *Why is the assignment target a `unary_expr`?* So `p.x = 1` and `this.x = 1` parse in LALR(1); assignability is checked in Phase 2.
- *Declarations anywhere?* C++ style, a superset of the brief's "beginning of blocks".

### Lexer (T-004)
- Keyword rules precede `{ID}`: longest match wins, ties go to the first rule, so `int` is INT and `integer` is ID. The same longest match keeps `<<=` whole.
- Single-char operators return their own character, so the grammar writes `'+'`.
- Block comments use an exclusive start condition (`%x COMMENT`).
- Lexical errors are counted, not fatal; `main()` still fails.
- `\r` is whitespace (Windows line ends). `42` gives `INT_LIT` with `yylval.ival = 42`. `%option yylineno` tracks lines.

### Parser (T-005)
- Bottom-up LALR(1): shift pushes, reduce replaces a right side with its left side; success is reducing to `program`. Left recursion keeps the stack small.
- *Why is a missing `;` noticed late?* The first impossible token is on the next line (the reporter moves the message back).
- `%expect 0` fails the build on any conflict. `bison -v` writes every state to `parser.output`.

### Syntax tree and recovery (T-007)
- Actions build nodes (`ast.hpp`) with a `kind` tag, so each pass is a `switch`; `@n` gives lines. A tree allows names used before their definition.
- `error` is a pseudo-token: bison pops until a state accepts it, then discards to `;` or `}`. `yyerrok` re-enables messages (otherwise quiet for three shifts).
- No semantic checks after a syntax error: the tree has holes.

### Symbol table (T-008)
- A tree of `Scope`s (name → `Symbol`), kept after closing so it can all be printed. `ClassInfo` links a class to its base.
- Lookup walks `parent` pointers, so the nearest shadowing entry wins (quad name `x#2`); `findMember` follows base classes; `declare` rejects a duplicate in the same scope.

### Semantic analyzer (T-009)
- Two passes: classes and functions first, then bodies in order. An `<error>` type stops cascades.
- `convertible()` allows widening and records `castTo` for the quads.
- Initialization is flow analysis: at a join, definite = intersection, possible = union. Never assigned is an error; assigned on some paths is a warning.
- Arguments: count between required and total, then each type convertible.
- Name equivalence: class types match by name; a subclass converts to its base.
- *Why is `main` exempt from the unused-function warning?* Nothing calls it automatically, yet the TA samples define it. Methods are exempt as a class's interface.

### Quadruples (T-010)
- Generated after checking, so types are known and nothing is backpatched. Each expression returns the place of its value.
- `value()` adds `ITOF`/`CTOI`/`CTOF` from `castTo`; `protect()` copies a variable that later code may change (`x + x++`).
- `switch`: all comparisons first, then bodies in order, so fall-through works. `&&`: jump over the right side if the left is false.
- Default arguments become extra `PARAM`s at the call site. `CALLM obj m/n`: the object supplies `this`, its class picks the body.

### Tests and GUI (T-011, T-012)
- *How do you know the quadruples are right?* `quadvm.py` executes them against expected output, and `difftest.py` compares random programs with g++.
- The GUI (Tkinter, standard library) runs the real `nova` on stdin and parses its output into tables; highlighting is one regular expression.

## Nova vs the previous-semester implementation

AI-written (2026-11-30), checked by running both compilers. Theirs: [`Compilers-Project.zip`](../source-of-truth/previous-semester/Compilers-Project.zip), Spring 2026, final version only, **no classes** in their brief. Reference only, never copy from it.

**Summary:** they reported full marks with some bonus marks lost, despite 0/6 TA tests parsing and three quadruple bugs. So the TA grades against your own spec and the brief: design from the brief, use the TA tests as a sanity check.

### 1. Context
Built theirs with `bison`, `flex`, `gcc` in WSL (0 conflicts). Their result says nothing about the class part of our grade.

### 2. Phase 1

#### 2.1 Lexer
| Aspect | Theirs | Ours, and why |
|---|---|---|
| Type keywords | one `DATATYPE` token | one per keyword: clearer grammar and messages with classes |
| Single-char tokens | named | char codes (`'+'`): reads like the language |
| Token trace | always printed | `--tokens`, off by default (**their idea**) |
| Floats | `5.`, `.5`, no exponent | `2.5`, `1e5`; no bare dot, which clashes with member access |
| Bad literals | stops before `;` | same trick adopted, plus empty and multi-char cases |
| Unclosed `/*` | silently lexed as `/` `*` | `unterminated comment` on its opening line |
| Integer overflow | silent | `integer literal out of range` |

#### 2.2 Grammar
| Aspect | Theirs | Ours, and why |
|---|---|---|
| Precedence | `%left`/`%right` | one nonterminal per level, as in lectures |
| `if`/loop bodies | must be blocks | any statement, as in C |
| Assignment | statement only | expression with compound ops and `p.x` targets (REQ-08) |
| `for` step | assignment only | any expression |
| Functions | `function` keyword | C style with defaults |
| `case` labels | literals, identifiers | any expression, constness checked in Phase 2 |
| Operators | `**` | bitwise and shifts (`**` is not in the brief) |
| Classes | none | required by our brief |

#### 2.3 Syntax errors
- Theirs has about 100 `error` rules with hand-written messages; ours has 8 targeted rules plus bison's expected-token list, which stays accurate and keeps `%expect 0` meaningful.
- Missing `;`: theirs always blames the previous line. Ours does so only when a `;` would fit and that token can end a statement (their idea, improved; a stray `else` proved the need).

### 3. Phase 2

#### 3.1 Single pass vs syntax tree
Theirs emits quads inside parser actions, in **reduce** order, not **run** order, and writes output even after errors. Ours builds a tree, checks it, then generates, and stops on errors (ADR-004). Bug 2 below is the "why a syntax tree" answer.

#### 3.2 Their quadruple bugs (confirmed)
| # | Program | What goes wrong | Ours |
|---|---|---|---|
| 1 | `y = y + 2;` | no `=` quad, the result is never stored | `ADD y 2 $t1` · `ASSIGN $t1 y` |
| 2 | `while (x > 0) …` | condition computed once, before the loop label: infinite loop | condition after `LABEL L1` |
| 3 | `function int sq(int a)` | body inline in main code, runs at start; `CALL` has no target | `FUNC sq` … `ENDFUNC` after `HALT` |
| 4 | `float f = x + 2.5;` | no int→float conversion inside expressions | `ITOF x $t1` |
| 5 | `int z = y + 1;` (y unset) | accepted | used-before-initialized error |
| 6 | `int k = 2.7;` | silently truncated | type mismatch error |

Quad correctness is the **first** grading criterion.

#### 3.3 Symbol table
Theirs: a hash table per scope, freed on exit and dumped to files, holding current values, knowing only variables and functions. Ours: scoped tree kept whole, with classes and members, read/write counts, printed to stdout. If asked about hashing: a hash map per scope is a drop-in change in `symtab.cpp`.

#### 3.4 Semantic checks
| Check | Theirs | Ours |
|---|---|---|
| Redeclaration | yes | also members and classes |
| Types | only logical operators; else converts | strict (ADR-006) |
| Used before initialized | no | path-sensitive error or warning |
| Unused | variables, functions | also constants, objects, parameters; `main` exempt |
| Classes (REQ-23 … 27) | none | all |
| Extras | const, jumps, void, missing return | those plus `case` labels, division by zero, `this`, private access |

#### 3.5 Bonuses
| Bonus | Theirs | Ours |
|---|---|---|
| Conversion quads | declarations only | wherever widening is needed |
| Extra checks | several | more |
| GUI | Tkinter, highlighting, assembly tab | Tkinter, highlighting |
| Constructors | none | yes |
| Pseudo-assembly | yes | no: not in the brief |

Our guess for their lost marks: partial conversion quads, or a thin GUI or checks.

#### 3.6 Tooling
They ship no tests and a 5 KB document. We have `make test`, the quad VM, the g++ differential test, an ASan/UBSan fuzzer and a full report.

### 4. Adopted from them
`--tokens`, the missing-`;` line, specific char-literal errors, recovery already in Phase 1. Not adopted: everything marked above as different.

### 5. Action items
1. Keep `make test` and `difftest.py` green; rehearse the loop label layout.
2. Prepare a 1-minute "why a syntax tree" answer (bug 2).
3. One demo file per bonus: conversions, constructors, extra checks, GUI.
4. Ask the friend which bonuses lost marks and what the TA asked and ran.

### Appendix: reproduce
```sh
bison -d -v parser.y && flex lexer.l        # theirs, from an extracted copy
gcc -w -IInclude parser.tab.c lex.yy.c Source/*.c -o exe/compiler -lm && ./exe/compiler prog.txt
make && ./nova --quads prog.nv              # ours
```
