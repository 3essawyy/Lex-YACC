# Nova vs the previous-semester implementation

> AI-written analysis (S004, 2026-11-30). The source is the friend's final submission, [`Compilers-Project.zip`](../RefrenceDocs/previous-semester/Compilers-Project.zip) (Spring 2026). Every behaviour claim below was checked by building both compilers in WSL and running the same programs through both. The commands are in the [appendix](#appendix-how-to-reproduce).

## TL;DR

| | Previous semester (theirs) | Nova (ours) |
|---|---|---|
| Result they reported | Full mark, but lost some bonus marks | Not graded yet |
| Brief | **No classes** (a different brief) | Classes and objects are required and graded |
| Pipeline | Single pass: quads emitted inside the parser actions | Parser builds a syntax tree; separate semantic pass and quad generator |
| Language | C-like with a `function` keyword, `**`; `if`/`while` bodies must be blocks | C/C++-like: compound ops, `do`, classes, inheritance, constructors, default params |
| Syntax errors | All reported (about 100 `error` rules) | All reported (8 targeted `error` rules + a custom reporter) |
| Quadruple correctness | **3 confirmed code-generation bugs** (section 3.2) | Executed by a VM and matched against g++ on 200 random programs |
| Semantic checks | 25 messages, no use-before-initialized, no type-mismatch errors | REQ-20 … REQ-29 plus extras, strict typing |
| SP26 TA discussion tests | 0 / 6 parse (their syntax differs) | 6 / 6 parse |
| Verification | none shipped | 36 tests, quad VM, g++ differential test, ASan fuzzer |

**Main lesson** (assuming this zip is what they handed in): they got full marks even though their compiler rejects every TA test and has wrong quadruples for loops, assignments and functions. The TA grades your language against your own spec, plus the brief's evaluation criteria. That confirms our rule: *design from the brief, use the TA tests as a sanity check* ([TA-notes](../RefrenceDocs/TA-notes.md)).

---

## 1. Context and method

- **What we have from them:** the final zip only (Phase 2 level: `lexer.l`, `parser.y`, C sources for the symbol table, quads, an assembler, error/warning handlers, a Tkinter `gui.py`, a 5 KB `Documentation.md`). We do **not** have their Phase 1 hand-in.
- **Brief difference:** their language has no classes. Our brief adds classes and objects as required features with their own grading line ("correct implementation of classes and objects", "class-related semantic errors"). So their result says nothing about the class part of our grade.
- **Method:** built theirs with `bison -d -v`, `flex`, `gcc` in WSL (0 conflicts, builds cleanly). Ran both compilers on (a) the SP26 TA tests, (b) small programs written in each language's syntax that do the same thing, (c) error cases.

---

## 2. Phase 1: lexer and parser

### 2.1 Lexer

| Aspect | Theirs | Ours | Side we took | Why |
|---|---|---|---|---|
| Type keywords | One token `DATATYPE` carrying the string (`int`, `float`, …) | One token per keyword (`INT`, `FLOAT`, …) | **Ours** | With classes, a type can also be an identifier (`Point p;`). Separate tokens keep the grammar explicit and give exact messages (`unexpected int`). |
| Single-char tokens | Named (`PLUS`, `SEMI_COLON`, …) | Returned as their char code (`'+'`, `';'`) | **Ours** | Bison convention. The grammar reads like the language (`expr '+' term`), and messages print `';'` directly. |
| Token trace | `printf("Rule … matched")` for every token, **always on** (mixes with the program's output) | `--tokens` flag, off by default, clean table | **Theirs (idea), ours (form)** | Showing the token stream is good for the Phase 1 discussion. We adopted it this session, but made it opt-in so normal output stays clean. |
| Float literals | `5.`, `.5`, `2.5`; no exponent | `2.5`, `1.5e2`, and since this session `1e5` | **Ours** | `.5`/`5.` are ambiguous next to member access `.` in a language with objects (`a.5`?). Exponents are standard. Documented as a choice in LANGUAGE.md. |
| Bad char/string literals | `Unterminated Character Literal`, `Unterminated String Literal`; stops before `;` | Since this session: `empty char literal`, `unterminated char literal` (stops before `;`), `char literal holds more than one character` | **Theirs (idea), extended** | Their "stop before `;`" trick keeps the statement intact, so no cascade. We copied it and added the empty and multi-char cases. |
| Block comments | One regex; an unclosed `/*` silently becomes `/` and `*` tokens | Exclusive start condition; `unterminated comment` reported on the line it opened | **Ours** | Precise message instead of a confusing syntax error. |
| Integer range | none (`atoi` overflows silently) | `integer literal out of range` above 2147483647 | **Ours** | Backported to Phase 1 this session. |
| CRLF input | `\r` skipped | `\r` skipped | Same | The TA files are CRLF. |

### 2.2 Grammar

| Aspect | Theirs | Ours | Side we took | Why |
|---|---|---|---|---|
| Operator precedence | `%left` / `%right` declarations | One nonterminal per level (`or_expr` → … → `unary_expr`), as in the lectures (`E → E + T \| T`) | **Ours** | Matches the course material, and every level is visible in the grammar for the discussion. Both have 0 conflicts. |
| `if` / `while` / `for` bodies | Must be a `{ block }` | Any statement; dangling else solved with `%prec` | **Ours** | Matches C. The TA tests use `if (…) break;`. |
| Assignment | Statement only, `ID = expr`, `ID++`, `++ID` | An expression: right-associative, chained `a = b = 5`, all compound ops (`+=` … `>>=`), targets like `p.x` | **Ours** | Needed for `p.x = 3`, `this.y = py` (REQ-08), and the TA tests use compound ops. |
| `for` step | Only an `ASSIGNMENT` | Any expression (`i++`, `i += 2`) | **Ours** | C behaviour; the TA tests use `i++`. |
| Functions | `function int f(int a) { … }` | `int f(int a = 10) { … }` with default parameters | **Ours** | C style; TA test3 uses defaults. |
| `case` labels | Literals and identifiers only | Any expression (constant-ness checked in Phase 2) | **Ours** | The grammar stays permissive; the semantic pass gives a precise error. |
| Extra operators | `**` power | Bitwise `& \| ^ ~ << >>` | Ours | `**` is not in the brief and not in C; the TA tests use the bitwise operators. |
| Classes | none | `class`, fields, methods, constructors, `public`/`private`, single inheritance, `new`, `this`, `.` | **Ours** | Required by our brief. |
| TA tests (SP26) | 0 / 6 parse | 6 / 6 parse | Ours | Theirs fail on the first line (they require `function`). It cost them nothing, but passing is safer. |

### 2.3 Syntax error handling

| Aspect | Theirs | Ours | Side we took | Why |
|---|---|---|---|---|
| Recovery | About 100 `error` productions, one per possible failure point (`PLUS error`, `IF LEFT_ROUND_BRACKET error`, …) | 8 targeted rules: statement (`error ';'`), block, class member, class header, `if`/`while`/`for`/`switch` headers | **Ours** | Few rules are easy to explain and keep `%expect 0` meaningful. One rule per operator multiplies states and risks cascades. |
| Messages | Hand-written per rule: `Expected ';'`, `Expected Expression After '+'` | Bison's expected-token list (`unexpected ')', expecting identifier`) + our `missing ';'` rule | **Mixed** | Theirs read nicer for a few constructs; ours are always accurate and cover every state automatically. |
| Missing `;` line | Reports the line of the previous token (`previousValidLine`) | Since this session: `missing ';' at end of line`, on the previous token's line, but **only** when a `;` would actually fit there | **Theirs (idea), improved** | Their version always blames the previous line. Ours checks that a `;` was expected and that the token before can end a statement, so `int a = 1;` followed by a stray `else` is not misreported. Our tests caught exactly that case. |
| Phase 1 vs Phase 2 | (unknown for Phase 1) | The brief lists the error handler under Phase 2. We still ship recovery in Phase 1 as polish | Ours | Shows more in the Phase 1 discussion; Phase 2 still adds the tree, symbol table, semantics and quads. |

---

## 3. Phase 2: symbol table, semantics, quadruples

### 3.1 Architecture: single pass vs syntax tree

| | Theirs | Ours |
|---|---|---|
| Design | Quads are emitted directly in the bison actions while parsing (syntax-directed translation, one pass) | Bison actions build a syntax tree (`ast.*`). Then `analyze()` checks it and fills the symbol table, and `generateQuads()` walks it ([ADR-004](../decisions/ADR-004-ast-for-phase2.md)) |
| Ordering | Code comes out in the order the parser **reduces**, not the order it must **run** | The generator decides the order (labels first, condition inside the loop) |
| With errors | Still writes `quadruples.txt` and `output.asm` | Stops after syntax/semantic errors; no quads for a broken program |

**Why ours is better:** a one-pass translator emits the `while` condition when it reduces the expression, which happens before the loop label is placed. That is the classic trap that backpatching or a tree solves. Section 3.2 shows it actually happens in their output.

### 3.2 Quadruple correctness (confirmed by running both)

| # | Program | Their quads | Bug | Our quads |
|---|---|---|---|---|
| 1 | `int y = 1; y = y + 2;` | `(=,1,,y)` `(+,y,2,t1)` | **The result is never stored**: an assignment statement emits no `=` quad at all. `x = 5;` and `x = y;` produce nothing either; only declarations with an initializer emit `=` | `ADD y 2 $t1` · `ASSIGN $t1 y` |
| 2 | `int x = 3; while (x > 0) { x = x - 1; }` | `(>,x,0,t1)` `(LABEL L1)` `(IF_FALSE t1 L2)` … `(GO_TO L1)` | **The condition is computed once, before `L1`**, so the loop re-tests a stale `t1` (infinite loop), and the body's store is missing too (bug 1) | `LABEL L1` · `GT x 0 $t1` · `JZ $t1 L2` · … · `JMP L1` |
| 3 | `function int sq(int a) { return a*a; } … y = sq(3) + y;` | `(*,a,a,t1)` `(RETURN t1)` first, then the main code; `CALL sq` | **The function body is inline in the main code** (no label or jump around it), so it runs at program start with an undefined `a`; `CALL sq` has no target | `FUNC sq` · `FPARAM int a` · … · `ENDFUNC`, after `HALT` |
| 4 | `float f = x + 2.5;` (x is int) | `(+,x,2.500000,t1)` | No `INT_TO_FLOAT` inside expressions (only on declarations); float spelling changed to `2.500000` | `ITOF x $t1` · `ADD $t1 2.5 $t2` |
| 5 | `int y; int z = y + 1;` | quads generated, no message | No used-before-initialized check (REQ-22) | `semantic error: 'y' is used before being initialized` |
| 6 | `int k = 2.7;` | `(FLOAT_TO_INT, 2.700000, , t2)` silently | Narrowing conversion accepted without even a warning | `type mismatch: cannot initialize 'k' (int) with a value of type float` |

"Correctness of your quadruples" is the **first** evaluation criterion. Our safety net is `tools/quadvm.py`, which executes the quads (tests in `tests/run/`), and `tools/difftest.py`, which runs 200 random programs through both our quads and g++ and requires identical output. This kind of bug cannot slip through unnoticed.

### 3.3 Symbol table

| Aspect | Theirs | Ours | Why ours |
|---|---|---|---|
| Structure | Hash table (211 buckets, chaining) per scope, scopes on a stack | Scoped table with parent links; classes hold their members ([symtab.hpp](../../src/symtab.hpp)) | Must hold classes, attributes, methods and objects (REQ-12). Their entry only knows variable vs function |
| Stored data | type, init, const, used, **current value**, parameters | kind, type, line, scope, init, reads/writes, access, class details | They partly *interpret* the program (a "current value" is meaningless inside loops). Reads/writes support the unused and uninitialized checks |
| Lifetime | Scopes are freed on exit; history dumped to `scopes_logs.txt` | Every scope kept and printed at the end, each row naming its scope | One table shows the whole program, as the brief asks ("display the symbol table") |
| Output | Files (`symbol_table.txt`, `scopes_logs.txt`) | stdout table (`--symbols`), also shown in the GUI | Simpler to demo; no stray files |

The hash table is a fair point for them (O(1) lookup), but at course-sized programs it doesn't matter, and the requirement is extensibility. Worth one sentence in the defense: "a hash map per scope would be a drop-in change inside `symtab.cpp`".

### 3.4 Semantic checks

| Check (brief) | Theirs | Ours |
|---|---|---|
| Redeclaration (REQ-20) | yes (variables, functions, parameters, for-init) | yes (also members, classes) |
| Improper type usage (REQ-21) | only "logical operators require int/float/bool"; otherwise converts silently | strict typing ([ADR-006](../decisions/ADR-006-semantic-rules.md)): no bool/number mixing, narrowing is an error |
| Used before initialized (REQ-22) | **no** | yes, path-sensitive: never assigned = error, maybe assigned = warning |
| Unused variables (REQ-22) | warning (variables, functions) | warning (variables, constants, objects, parameters) |
| Classes (REQ-23 … REQ-27) | n/a (no classes) | duplicate/undeclared class, undeclared attribute/method, attribute type, method argument count and types |
| Argument count/types | yes (functions) | yes (functions, methods, constructors, defaults) |
| Extras (bonus REQ-29) | const assignment, const without initializer, break/continue/return placement, void misuse, missing return | all of those, plus `case` duplicates and constant-ness, division by zero by a constant, `this` outside a class, access to private members, … |

### 3.5 Bonuses

| Bonus | Theirs | Ours |
|---|---|---|
| Type-conversion quads (REQ-28) | Partial: on declarations only, not in expressions (bug 4) | `ITOF` (and `ITOC`/`CTOI` for char) wherever an operator or assignment needs a widening; narrowing is a type error, so no `FTOI` |
| Extra semantic checks (REQ-29) | Several | Several, more |
| GUI (REQ-15) | Tkinter, about 600 lines | Tkinter, about 250 lines ([ADR-008](../decisions/ADR-008-gui.md)) |
| Constructors (REQ-09) | n/a | Yes |
| Pseudo-assembly (`output.asm`) | Yes | No: not in the brief, so it is not listed as a bonus. Optional idea only if time is left |

**Where they likely lost bonus marks (our guess, ask them):** conversion quads (partial), and possibly the GUI or extra checks being judged thin. The quad bugs in 3.2 apparently weren't caught at the discussion, or weren't weighted.

### 3.6 Tooling and documentation

| | Theirs | Ours |
|---|---|---|
| Build | `make build` (paths hard-coded, `exe/`) | `make`, `make test`, `make dist`; also builds with g++ only from `generated/` |
| Tests | none shipped (an empty `input.txt`) | 36 automated tests (valid, TA, invalid, semantic, run) |
| Extra verification | none | quad VM, g++ differential test, ASan/UBSan fuzzer |
| Document | 5 KB markdown: overview, tokens, quad list, an asm example | Report (md + docx) covering every REQ-32 item, plus LANGUAGE.md, ADRs, architecture diagram |

---

## 4. What we adopted this session (from the comparison)

| Adopted | Where | Phase |
|---|---|---|
| Token stream on demand (`--tokens`) | `parser.y` epilogue (`yylex` wrapper), `main.cpp` | 1 + 2 |
| Report the missing `;` on its own line (conditioned, see 2.3) | `yyreport_syntax_error` in `parser.y` | 1 + 2 |
| Specific char-literal errors, stop before `;` | `lexer.l` | 1 + 2 |
| Error recovery already in Phase 1 (they report all errors) | `parser.y` `error` rules, `diag.cpp` | 1 (backport) |

**Deliberately not adopted:** the `DATATYPE` token, `%left/%right` precedence, mandatory braces, `function` keyword, `**`, `.5`/`5.` floats, a hundred `error` rules, one-pass quad emission, value tracking in the symbol table, output files instead of stdout. Reasons are in the tables above.

## 5. Insights for Phase 2 (action items)

1. **Quad correctness is criterion #1 and the easiest place to lose marks silently.** Keep `make test` (VM runs) and `tools/difftest.py` green after every change. Rehearse explaining `while`/`for` label layout and why the condition sits *after* the loop label.
2. **Prepare a 1-minute "why a syntax tree" answer** using bug 2 above as the example.
3. **Decide the test6 question** (S003 open item): never-initialized `y` is an error for us; theirs doesn't check at all. Our path-sensitive rule (error vs warning) is defensible; keep it unless the TA objects.
4. **Bonus checklist** (each is visible in the GUI or in a test): conversion quads in expressions, constructors, extra checks list, GUI. Have one demo file per bonus ready.
5. **Ask the friend** (still unknown): exactly which bonuses lost marks, what the TA asked during the discussion, whether the TA ran his own files or theirs, and how the Phase 1 discussion went (did they show token output or error recovery?).
6. **Pseudo-assembly** is not worth doing: it's not in the brief, so it isn't a listed bonus.

---

## Appendix: how to reproduce

```sh
# build theirs (WSL), from an extracted copy of the zip
bison -d -v parser.y && flex lexer.l
gcc -w -IInclude parser.tab.c lex.yy.c Source/*.c -o exe/compiler -lm
./exe/compiler prog.txt      # writes exe/quadruples.txt, symbol_table.txt, output.asm

# ours
make && ./nova --quads prog.nv
```

Programs used for section 3.2 (their syntax / ours):

```c
int y = 1; y = y + 2;                                   // bug 1
int x; int y = 2; x = 5; x = y;                         // bug 1: no quads for either assignment
int x = 3; while (x > 0) { x = x - 1; }                 // bug 2
function int sq(int a) { return a * a; }                // bug 3 (ours: int sq(int a) {...})
int y = 1; y = sq(3) + y;
int x = 2; float f = x + 2.5;                           // bug 4
int y; int z = y + 1;                                   // 5
int k = 2.7;                                            // 6
```
