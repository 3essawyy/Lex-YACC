# Study guide (defense prep)

## Who owns what

The work is split into four **feature slices**. Each member owns one area of the language in **both** phases: the Phase 1 part (lexer or grammar) and the Phase 2 part (semantic checks and quadruples for the same area). Support items (tests, tools, GUI, report build) are assigned to even out the size, so the split is equal **in each phase**, and every member can explain their slice from token to quadruple at the discussion.

Proposed 2026-11-30 (S004). Swap freely if the team prefers, but keep the sizes level.

### Phase 1: lexer + parser (hand-in Wed 2026-12-02)

| Member | ID | Owns | Size* |
|---|---|---|---|
| Yousef Mohamed Elessawy Elnaqieb | 1220300 | `src/lexer.l` (all tokens, literals, lexical errors) · `--tokens` token wrapper (`parser.y` epilogue, `yylex`) · driver `src/main.cpp` · tests `invalid/03 04 05 12` | ≈ 210 |
| Ahmed Sameh Salah Moselhi | 4230138 | Grammar: `program`, `top_item`, types, declarations and constants, functions and default parameters, `block`/`stmt_list` (nested scopes), `for_init` · test runner `tests/run_tests.py` + `make test` · tests `valid/01 04 05 07` | ≈ 240 |
| Mohamed Reda Mohamed Osman | 1220142 | Grammar: statements and control flow (if/else with dangling else, while, do-while, repeat-until, for, switch, jumps, print), all expression precedence levels, `%expect 0` · tests `valid/02 03`, `invalid/01 02 10 13` | ≈ 210 |
| Mohamed Ashraf Mohamed Karamallah | 4230167 | Grammar: classes and objects (fields, methods, constructors, `public`/`private`, inheritance, `new`, `this`, `.`) · syntax error recovery rules · `yyreport_syntax_error` (messages, missing `;`) · error collector `src/diag.*` · tests `valid/06`, `invalid/06 07 08 09 11` | ≈ 220 |

### Phase 2: symbol table, semantics, quadruples (week 14)

| Member | Owns | Size* |
|---|---|---|
| Yousef | Syntax tree `src/ast.*` and the parser actions that build it · driver output (`--symbols`/`--quads`, exit codes) · GUI `gui/nova_gui.py` (bonus REQ-15) · g++ differential test `tools/difftest.py` | ≈ 690 |
| Ahmed | Symbol table `src/symtab.*`, `src/types.hpp` (REQ-12) · redeclaration, undeclared, used-before-initialized (path analysis), unused (REQ-20, REQ-22) · function parameter/return checks · quads for functions and calls · report build `tools/make_report.py` | ≈ 640 |
| Mohamed Reda | Type rules for expressions, conditions, assignment (REQ-21) · quad generator core (temps, labels, emit) · quads for statements and expressions · type-conversion quads (bonus REQ-28) · fuzzer `tools/fuzz.py` | ≈ 690 |
| Mohamed Ashraf | Class checks (REQ-23 … REQ-27): duplicate/undeclared classes, undeclared members, private access, attribute types, method arguments · quads for classes and objects (fields, methods, `new`, constructors, bonus REQ-09) · extra checks (bonus REQ-29): `switch`/`case` labels, constant folding, division by zero · quad VM `tools/quadvm.py` | ≈ 680 |

\* Non-blank lines of code and test programs each person owns, measured on 2026-11-30 (Phase 1 on branch `phase1-submission`, Phase 2 on `main`). A rough size guide, not a measure of difficulty.

**Shared by everyone:** Phase 2 tests for your slice (`tests/semantic/`, `tests/run/`), and your slice's sections of the report (`docs/ws/report/Nova-Report.md`).

### Where each slice lives in the code

| Slice | Phase 1 files and rules | Phase 2 functions |
|---|---|---|
| Yousef: front end and pipeline | `lexer.l`; `parser.y` epilogue `yylex`; `main.cpp` | `ast.*`; `parser.y` actions; `main.cpp`; `gui/` |
| Ahmed: declarations, scopes, functions | `parser.y` rules `program` … `param`, `block`, `stmt_list`, `for_init`; `tests/run_tests.py` | `symtab.*`; `semantic.cpp` `Flow`, `declareFunctions`, `checkParams`, `functionBody`, `declaration`, `returnStatement`, `lookup`, `useValue`, `identifier`, `unusedWarnings`; `quads.cpp` `function`, `call`, `arguments` |
| Mohamed Reda: statements and expressions | `parser.y` rules `stmt` (except the `error` rules), `expr_opt`, `case_list`, `case_clause`, `expr` … `arg_list` | `semantic.cpp` `statement`, loops, `condition`, `convertible`, `typeOf`, `binaryOp`, `unaryOp`, `target`, `assignment`, `incDec`; `quads.cpp` core, statements, expressions |
| Mohamed Ashraf: classes, objects, syntax errors | `parser.y` rules `class_decl` … `ctor_def`, every `error` rule, `yyreport_syntax_error`; `diag.*` | `semantic.cpp` `declareClasses` … `declareCtor`, `classBody`, `canAccess`, `objectType`, `member`, `creation`, `switchStatement`, `caseLabel`, `isZero`, constants; `quads.cpp` `describeClass`, `classCode`, `field`, `creation` |

The **Explain it** notes for each task are below.

## Explain it

### T-002: Toolchain (WSL flex/bison) + Makefile + build guide

- **What:** a Makefile that runs bison → flex → g++ and puts generated files in `build/`.
- **Why:** generated code stays out of `src/` and git; `-d` gives the lexer the token codes; compiling as C++ is for Phase 2 data structures (ADR-002).
- **Likely TA question:** "Why does the lexer depend on the parser?" The token numbers are defined by bison (`%token`) in `parser.tab.hpp`, so flex's `return INT_LIT;` needs that header first.

### T-003: Language spec: tokens and grammar (HLD)

- **What:** the full token list and grammar of Nova ([HLD.md](design/HLD.md)).
- **Why this design:** C-style syntax with one nonterminal per precedence level (lecture technique `E → E + T | T`), so precedence and associativity are visible in the grammar itself; only the dangling else uses bison precedence.
- **How it works:** HLD §3 tokens, §4 grammar, §5 conflict analysis, §6 what is deferred to semantic checks.
- **Likely TA questions + answers:**
  - *How does the parser tell `Point p;` from `p = 3;`?* One token of lookahead after the first ID: an ID means it was a type name.
  - *How is dangling else solved?* `%precedence IFX` below `ELSE`, so the parser shifts `else` onto the nearest `if`.
  - *Why is the assignment target a `unary_expr`, not an ID?* So `p.x = 1` and `this.x = 1` parse with one LALR(1) grammar (the ANSI C approach); whether the target is assignable is checked in Phase 2.
  - *Why allow declarations anywhere?* C++ style; superset of the brief's "beginning of blocks".

### T-004: Lexer (src/lexer.l)

- **What:** `src/lexer.l` turns characters into tokens for the parser and fills `yylval` with the token's value.
- **Why this design:**
  - Named definitions (`ID`, `FLOAT_LIT`, ...) keep the rules readable and match HLD §3.2.
  - Keyword rules come before `{ID}`: flex picks the longest match, and on a tie the rule listed first, so `int` is INT but `integer` is ID.
  - Single-char operators are returned as their own character (`return yytext[0]`), the bison convention, so the grammar can write `'+'`.
  - Block comments use an exclusive start condition (`%x COMMENT`), so nothing inside a comment can match a normal rule.
  - Lexical errors are counted, not fatal: the scanner skips the bad character and continues, so one run shows several problems. `main()` still fails if any occurred.
- **How it works:** definitions section (regex macros) → rules section (comments/whitespace, keywords, literals, operators, error catch-all `.`). `%option yylineno` keeps the line number for messages; `noyywrap` = one input file.
- **Likely TA questions + answers:**
  - *How does `<<=` not become `<<` then `=`?* Longest match: flex always takes the longest lexeme any rule can match.
  - *What does the lexer give the parser for `42`?* Token `INT_LIT` with `yylval.ival = 42`.
  - *Why is the token header `parser.tab.hpp` included?* Token numbers are defined by bison from the `%token` lines, so both sides agree on them.
  - *Why `\r` in whitespace?* Windows files end lines with `\r\n`; without it every line would raise an "unexpected character" error.
  - *What happens with `'\n'`?* `CHAR_LIT` allows one escape (`\\.`); Phase 1 keeps it raw, Phase 2 decodes it.

### T-005: Parser (src/parser.y) + driver (src/main.cpp)

- **What:** `src/parser.y` is the LALR(1) grammar of Nova (HLD §4); `src/main.cpp` opens the file, calls `yyparse()` and reports the result.
- **Why this design:** see HLD §5 (conflict analysis) and ADR-005. Phase 1 has no actions; `%union` already types the token values so Phase 2 only adds `%type <node>` and AST-building actions (ADR-004).
- **How it works:** `yyparse()` repeatedly calls `yylex()`. On each token it shifts (pushes) or reduces (replaces a rule's right side on the stack with its left side) using bison's LALR table. Success = reducing to `program` at end of input. On an impossible token it calls `yyerror()` and returns 1.
- **Likely TA questions + answers:**
  - *Bottom-up or top-down?* Bottom-up: bison builds LALR(1) shift-reduce parsers. That's why left recursion (`stmt_list : stmt_list stmt`) is fine and even preferred: it keeps the stack small.
  - *Why is a missing `;` reported on the next line?* The parser only knows something is wrong when it sees a token that can't continue any valid program, which is the first token of the next line.
  - *What does `%expect 0` do?* The build fails if bison finds any conflict, so the grammar never silently behaves differently from the spec.
  - *What is `%prec IFX`?* It gives the short `if` rule a precedence below `ELSE`, so on `else` the parser shifts instead of reducing: else goes to the nearest if.
  - *How do I see the automaton?* `bison -v` writes `parser.output` with every state.

### T-006: Phase 1 submission pack

- **What:** a `dist` target that copies the deliverables into `build/Nova-Phase1/` and zips them.
- **Why:** one command gives a repeatable hand-in; including `generated/` removes the risk that the grader can't run flex/bison (the course hints assume old GnuWin32 tools).
- **Likely TA question:** *Can I build it on Windows?* Yes: `g++ -std=c++17 -Igenerated -Isrc -o nova generated/parser.tab.cpp generated/lex.yy.cpp src/*.cpp`, or regenerate with flex/bison and the Makefile.

### T-007: Syntax tree and syntax error recovery

- **What:** `src/parser.y` actions build nodes (`src/ast.hpp`); `error` productions recover; `src/diag.cpp` collects messages.
- **Why this design:** One node type with a `kind` tag keeps the passes as two `switch` statements. A tree lets us check names used before their definition.
- **How it works:** `$$ = node(...)` in each rule; `@n` gives line numbers (`%locations`). On a bad token bison pops states until one accepts `error`, then discards tokens until the rule can continue (`;` or `}`); `yyerrok` re-enables messages.
- **Likely TA questions + answers:**
  - *What does `error` match?* A pseudo-token bison inserts on a syntax error; the rule says where to resynchronize.
  - *Why `yyerrok`?* Without it bison stays quiet until three tokens have been shifted.
  - *Why no semantic checks after a syntax error?* The tree has holes, so we would report false errors.

### T-008: Symbol table

- **What:** `src/symtab.*`: a tree of `Scope`s, each a map from name to `Symbol`; `ClassInfo` links a class to its base and member scope.
- **Why this design:** Scopes are kept after closing so the whole table can be printed. New kinds or columns are one enum value or field.
- **How it works:** `open`/`close` follow blocks. Lookup walks `parent` pointers; in a class scope it also searches base classes. A shadowing variable gets the quad name `x#2`.
- **Likely TA questions + answers:**
  - *How is shadowing handled?* The inner scope has its own entry; lookup finds the nearest one first.
  - *Why can't the same name appear twice?* `declare` fails if the current scope already has it.
  - *How are inherited members found?* `findMember` follows the base-class chain.

### T-009: Semantic analyzer

- **What:** `src/semantic.cpp`.
- **Why this design:** Two passes: classes and functions first (so order does not matter for them), then bodies in source order. An `<error>` type stops one mistake from causing many messages.
- **How it works:** `expression()` returns a type; `convertible()` allows widening and records `castTo` for the quads. Initialization is a flow analysis: a set of definitely and possibly assigned variables, intersected where paths join.
- **Likely TA questions + answers:**
  - *Definitely vs possibly assigned?* On every path vs on some path: error vs warning.
  - *How is `if/else` merged?* Definite = intersection of both branches, possible = union.
  - *How do you check method arguments?* Count between required and total parameters, then each type must be convertible.
  - *Why is `main` exempt from the unused-function warning?* Nothing in Nova calls it automatically, but the TA samples define it out of C habit. Methods are exempt too: they are the class's interface.
  - *What is name equivalence here?* Two class types are the same only if they have the same name; a subclass converts to its base.

### T-010: Quadruple generation

- **What:** `src/quads.cpp` walks the checked tree; `src/main.cpp` prints the sections.
- **Why this design:** Generating after checking means types are known and no backpatching is needed.
- **How it works:** Each expression returns the place of its value. Control flow uses labels. `value()` adds `ITOF`/`CTOI`/`CTOF` from `castTo`. `protect()` copies a variable to a temporary when later code could change it (`x + x++`).
- **Likely TA questions + answers:**
  - *How is `switch` translated?* All comparisons first, then the bodies in order, so fall-through works.
  - *How is `&&` short-circuited?* Assign the left value, jump over the right side if it is false.
  - *How are default arguments passed?* The caller emits the constant as an extra `PARAM`.
  - *How is a method call different?* `CALLM obj m/n`: the object supplies `this` and its class picks the body.

### T-011: Tests and verification tools

- **What:** `tests/run_tests.py`, `tools/quadvm.py`, `tools/difftest.py`, `tools/fuzz.py`.
- **Why this design:** Reading quadruples by eye misses bugs; executing them and comparing with g++ does not.
- **How it works:** The VM interprets the printed quadruples. The differential test writes each random program in Nova and C++ and compares output.
- **Likely TA questions + answers:**
  - *How do you know the quadruples are correct?* They are executed and compared against expected output and against g++.

### T-012: GUI

- **What:** `gui/nova_gui.py` (Tkinter).
- **Why this design:** Standard library only, and it runs the real compiler so there is one implementation.
- **How it works:** Sends the editor text to `nova` on stdin, parses stdout/stderr into three tables, and colours keywords, strings, numbers and comments with one regular expression.
- **Likely TA questions + answers:**
  - *Does the GUI compile by itself?* No, it runs the `nova` executable and shows its output.

### T-013: Phase 2 document and submission zip

- **What:** `docs/ws/report/Nova-Report.md` -> `docs/Report.docx` (`tools/make_report.py`); `make dist`.
- **Why this design:** Markdown is reviewable in git; the .docx is generated.
- **How it works:** See [guides.md](guides.md).
- **Likely TA questions + answers:**
  - *Where is the token list?* Report section 4.

## Nova vs the previous-semester implementation

> AI-written analysis (S004, 2026-11-30). The source is the friend's final submission, [`Compilers-Project.zip`](../source-of-truth/previous-semester/Compilers-Project.zip) (Spring 2026). Every behaviour claim below was checked by building both compilers in WSL and running the same programs through both. The commands are in the [appendix](#appendix-how-to-reproduce).

### TL;DR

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

**Main lesson** (assuming this zip is what they handed in): they got full marks even though their compiler rejects every TA test and has wrong quadruples for loops, assignments and functions. The TA grades your language against your own spec, plus the brief's evaluation criteria. That confirms our rule: *design from the brief, use the TA tests as a sanity check* ([TA-notes](../source-of-truth/TA-notes.md)).

---

### 1. Context and method

- **What we have from them:** the final zip only (Phase 2 level: `lexer.l`, `parser.y`, C sources for the symbol table, quads, an assembler, error/warning handlers, a Tkinter `gui.py`, a 5 KB `Documentation.md`). We do **not** have their Phase 1 hand-in.
- **Brief difference:** their language has no classes. Our brief adds classes and objects as required features with their own grading line ("correct implementation of classes and objects", "class-related semantic errors"). So their result says nothing about the class part of our grade.
- **Method:** built theirs with `bison -d -v`, `flex`, `gcc` in WSL (0 conflicts, builds cleanly). Ran both compilers on (a) the SP26 TA tests, (b) small programs written in each language's syntax that do the same thing, (c) error cases.

---

### 2. Phase 1: lexer and parser

#### 2.1 Lexer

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

#### 2.2 Grammar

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

#### 2.3 Syntax error handling

| Aspect | Theirs | Ours | Side we took | Why |
|---|---|---|---|---|
| Recovery | About 100 `error` productions, one per possible failure point (`PLUS error`, `IF LEFT_ROUND_BRACKET error`, …) | 8 targeted rules: statement (`error ';'`), block, class member, class header, `if`/`while`/`for`/`switch` headers | **Ours** | Few rules are easy to explain and keep `%expect 0` meaningful. One rule per operator multiplies states and risks cascades. |
| Messages | Hand-written per rule: `Expected ';'`, `Expected Expression After '+'` | Bison's expected-token list (`unexpected ')', expecting identifier`) + our `missing ';'` rule | **Mixed** | Theirs read nicer for a few constructs; ours are always accurate and cover every state automatically. |
| Missing `;` line | Reports the line of the previous token (`previousValidLine`) | Since this session: `missing ';' at end of line`, on the previous token's line, but **only** when a `;` would actually fit there | **Theirs (idea), improved** | Their version always blames the previous line. Ours checks that a `;` was expected and that the token before can end a statement, so `int a = 1;` followed by a stray `else` is not misreported. Our tests caught exactly that case. |
| Phase 1 vs Phase 2 | (unknown for Phase 1) | The brief lists the error handler under Phase 2. We still ship recovery in Phase 1 as polish | Ours | Shows more in the Phase 1 discussion; Phase 2 still adds the tree, symbol table, semantics and quads. |

---

### 3. Phase 2: symbol table, semantics, quadruples

#### 3.1 Architecture: single pass vs syntax tree

| | Theirs | Ours |
|---|---|---|
| Design | Quads are emitted directly in the bison actions while parsing (syntax-directed translation, one pass) | Bison actions build a syntax tree (`ast.*`). Then `analyze()` checks it and fills the symbol table, and `generateQuads()` walks it ([ADR-004](decisions.md)) |
| Ordering | Code comes out in the order the parser **reduces**, not the order it must **run** | The generator decides the order (labels first, condition inside the loop) |
| With errors | Still writes `quadruples.txt` and `output.asm` | Stops after syntax/semantic errors; no quads for a broken program |

**Why ours is better:** a one-pass translator emits the `while` condition when it reduces the expression, which happens before the loop label is placed. That is the classic trap that backpatching or a tree solves. Section 3.2 shows it actually happens in their output.

#### 3.2 Quadruple correctness (confirmed by running both)

| # | Program | Their quads | Bug | Our quads |
|---|---|---|---|---|
| 1 | `int y = 1; y = y + 2;` | `(=,1,,y)` `(+,y,2,t1)` | **The result is never stored**: an assignment statement emits no `=` quad at all. `x = 5;` and `x = y;` produce nothing either; only declarations with an initializer emit `=` | `ADD y 2 $t1` · `ASSIGN $t1 y` |
| 2 | `int x = 3; while (x > 0) { x = x - 1; }` | `(>,x,0,t1)` `(LABEL L1)` `(IF_FALSE t1 L2)` … `(GO_TO L1)` | **The condition is computed once, before `L1`**, so the loop re-tests a stale `t1` (infinite loop), and the body's store is missing too (bug 1) | `LABEL L1` · `GT x 0 $t1` · `JZ $t1 L2` · … · `JMP L1` |
| 3 | `function int sq(int a) { return a*a; } … y = sq(3) + y;` | `(*,a,a,t1)` `(RETURN t1)` first, then the main code; `CALL sq` | **The function body is inline in the main code** (no label or jump around it), so it runs at program start with an undefined `a`; `CALL sq` has no target | `FUNC sq` · `FPARAM int a` · … · `ENDFUNC`, after `HALT` |
| 4 | `float f = x + 2.5;` (x is int) | `(+,x,2.500000,t1)` | No `INT_TO_FLOAT` inside expressions (only on declarations); float spelling changed to `2.500000` | `ITOF x $t1` · `ADD $t1 2.5 $t2` |
| 5 | `int y; int z = y + 1;` | quads generated, no message | No used-before-initialized check (REQ-22) | `semantic error: 'y' is used before being initialized` |
| 6 | `int k = 2.7;` | `(FLOAT_TO_INT, 2.700000, , t2)` silently | Narrowing conversion accepted without even a warning | `type mismatch: cannot initialize 'k' (int) with a value of type float` |

"Correctness of your quadruples" is the **first** evaluation criterion. Our safety net is `tools/quadvm.py`, which executes the quads (tests in `tests/run/`), and `tools/difftest.py`, which runs 200 random programs through both our quads and g++ and requires identical output. This kind of bug cannot slip through unnoticed.

#### 3.3 Symbol table

| Aspect | Theirs | Ours | Why ours |
|---|---|---|---|
| Structure | Hash table (211 buckets, chaining) per scope, scopes on a stack | Scoped table with parent links; classes hold their members ([symtab.hpp](../../src/symtab.hpp)) | Must hold classes, attributes, methods and objects (REQ-12). Their entry only knows variable vs function |
| Stored data | type, init, const, used, **current value**, parameters | kind, type, line, scope, init, reads/writes, access, class details | They partly *interpret* the program (a "current value" is meaningless inside loops). Reads/writes support the unused and uninitialized checks |
| Lifetime | Scopes are freed on exit; history dumped to `scopes_logs.txt` | Every scope kept and printed at the end, each row naming its scope | One table shows the whole program, as the brief asks ("display the symbol table") |
| Output | Files (`symbol_table.txt`, `scopes_logs.txt`) | stdout table (`--symbols`), also shown in the GUI | Simpler to demo; no stray files |

The hash table is a fair point for them (O(1) lookup), but at course-sized programs it doesn't matter, and the requirement is extensibility. Worth one sentence in the defense: "a hash map per scope would be a drop-in change inside `symtab.cpp`".

#### 3.4 Semantic checks

| Check (brief) | Theirs | Ours |
|---|---|---|
| Redeclaration (REQ-20) | yes (variables, functions, parameters, for-init) | yes (also members, classes) |
| Improper type usage (REQ-21) | only "logical operators require int/float/bool"; otherwise converts silently | strict typing ([ADR-006](decisions.md)): no bool/number mixing, narrowing is an error |
| Used before initialized (REQ-22) | **no** | yes, path-sensitive: never assigned = error, maybe assigned = warning |
| Unused variables (REQ-22) | warning (variables, functions) | warning (variables, constants, objects, parameters, functions except `main`) |
| Classes (REQ-23 … REQ-27) | n/a (no classes) | duplicate/undeclared class, undeclared attribute/method, attribute type, method argument count and types |
| Argument count/types | yes (functions) | yes (functions, methods, constructors, defaults) |
| Extras (bonus REQ-29) | const assignment, const without initializer, break/continue/return placement, void misuse, missing return | all of those, plus `case` duplicates and constant-ness, division by zero by a constant, `this` outside a class, access to private members, … |

#### 3.5 Bonuses

| Bonus | Theirs | Ours |
|---|---|---|
| Type-conversion quads (REQ-28) | Partial: on declarations only, not in expressions (bug 4) | `ITOF` (and `ITOC`/`CTOI` for char) wherever an operator or assignment needs a widening; narrowing is a type error, so no `FTOI` |
| Extra semantic checks (REQ-29) | Several | Several, more |
| GUI (REQ-15) | Tkinter, about 600 lines | Tkinter with syntax highlighting, about 280 lines ([ADR-008](decisions.md)) |
| Constructors (REQ-09) | n/a | Yes |
| Pseudo-assembly (`output.asm`) | Yes | No: not in the brief, so it is not listed as a bonus. Optional idea only if time is left |

**Where they likely lost bonus marks (our guess, ask them):** conversion quads (partial), and possibly the GUI or extra checks being judged thin. The quad bugs in 3.2 apparently weren't caught at the discussion, or weren't weighted.

#### 3.6 Tooling and documentation

| | Theirs | Ours |
|---|---|---|
| Build | `make build` (paths hard-coded, `exe/`) | `make`, `make test`, `make dist`; also builds with g++ only from `generated/` |
| Tests | none shipped (an empty `input.txt`) | 36 automated tests (valid, TA, invalid, semantic, run) |
| Extra verification | none | quad VM, g++ differential test, ASan/UBSan fuzzer |
| Document | 5 KB markdown: overview, tokens, quad list, an asm example | Report (md + docx) covering every REQ-32 item, plus LANGUAGE.md, ADRs, architecture diagram |

---

### 4. What we adopted this session (from the comparison)

| Adopted | Where | Phase |
|---|---|---|
| Token stream on demand (`--tokens`) | `parser.y` epilogue (`yylex` wrapper), `main.cpp` | 1 + 2 |
| Report the missing `;` on its own line (conditioned, see 2.3) | `yyreport_syntax_error` in `parser.y` | 1 + 2 |
| Specific char-literal errors, stop before `;` | `lexer.l` | 1 + 2 |
| Error recovery already in Phase 1 (they report all errors) | `parser.y` `error` rules, `diag.cpp` | 1 (backport) |

**Deliberately not adopted:** the `DATATYPE` token, `%left/%right` precedence, mandatory braces, `function` keyword, `**`, `.5`/`5.` floats, a hundred `error` rules, one-pass quad emission, value tracking in the symbol table, output files instead of stdout. Reasons are in the tables above.

### 5. Insights for Phase 2 (action items)

1. **Quad correctness is criterion #1 and the easiest place to lose marks silently.** Keep `make test` (VM runs) and `tools/difftest.py` green after every change. Rehearse explaining `while`/`for` label layout and why the condition sits *after* the loop label.
2. **Prepare a 1-minute "why a syntax tree" answer** using bug 2 above as the example.
3. **Decide the test6 question** (S003 open item): never-initialized `y` is an error for us; theirs doesn't check at all. Our path-sensitive rule (error vs warning) is defensible; keep it unless the TA objects.
4. **Bonus checklist** (each is visible in the GUI or in a test): conversion quads in expressions, constructors, extra checks list, GUI. Have one demo file per bonus ready.
5. **Ask the friend** (still unknown): exactly which bonuses lost marks, what the TA asked during the discussion, whether the TA ran his own files or theirs, and how the Phase 1 discussion went (did they show token output or error recovery?).
6. **Pseudo-assembly** is not worth doing: it's not in the brief, so it isn't a listed bonus.

---

### Appendix: how to reproduce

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
