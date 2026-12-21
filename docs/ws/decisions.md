# Decisions

Every ADR in one place. Never edit a decision away; mark it `Superseded by ADR-NNN`. A new one goes at the end.

## ADR-001: Team workflow and documentation

- **Status:** Accepted
- **Date:** 2026-11-27
- **Related:** S001

### Context
Team of 4. The user leads; Claude plans, implements and tests. ARCHP (CMPS301) proved the docs layout works, but this project is smaller (Phase 1 = two source files).

### Decision
- Same `docs/` layout and IDs as ARCHP, **lighter use**: PLANs only for big tasks; TCs = the files in `tests/` plus one index table.
- Commit on `main` directly (changed in S002; was one branch + PR per task). Pushing only with the user's go-ahead.
- `docs/` is team-only. The submission (source, build files, README, Phase 2 report) is produced by `make dist`.
- Component owners for the defense are recorded in `docs/modules/README.md` (TBD).

### Consequences
Clean history teammates can read; less paperwork than ARCHP. Every task still gets an **Explain it** section so owners can defend it.

### Alternatives considered
Full ARCHP process (too heavy for this size); minimal README-only docs (thin defense prep); committing straight to main (no review trail).

## ADR-002: Toolchain: WSL flex + bison, compiled as C++

- **Status:** Accepted
- **Date:** 2026-11-27
- **Related:** REQ-10, REQ-11, T-002

### Context
The course hints use GnuWin32 flex 2.5.4 / bison 2.4 + gcc on Windows (old versions, break on paths with spaces). The dev machine has Windows gcc 14 and WSL Ubuntu with gcc + make; no flex/bison. Phase 2 needs strings, lists and maps (symbol table, quadruples).

### Decision
- Build in **WSL Ubuntu** with GNU flex, bison (3.x), g++ and make.
- Classic yacc-style grammar (`bison -d -y` compatible, `%union`) and a **C scanner** (`%option noyywrap yylineno`), both **compiled with g++**, so Phase 2 code can use `std::string`, `std::vector`, `std::unordered_map`. No `%option c++` (different FlexLexer API) and no bison C++ skeleton.
- Makefile with **relative paths only** (project path contains spaces).

### Consequences
Teammates on Windows need WSL (or any Linux) to regenerate the scanner/parser. Fallback: the submission zip ships the generated sources in `generated/`, which build with plain g++ on Windows (checked with g++ 14.2, T-005/T-006). Minimum versions: bison ≥ 3.6 (`parse.error detailed`, `%empty`, `%precedence`); not buildable with the course's GnuWin32 bison 2.4. Bison 3.8 gives `-Wcounterexamples` for debugging conflicts. Grader instructions in the README must say which versions we used.

### Alternatives considered
GnuWin32 (old, path issues); WinFlexBison + PowerShell script (no make); plain C (Phase 2 would need hand-written hash tables).

## ADR-003: Language design: Nova, a C/C++-style language

- **Status:** Accepted
- **Date:** 2026-11-27
- **Related:** REQ-01 … REQ-09, T-003

### Context
The brief allows any language design and lists the required constructs (REQ-01 … REQ-09). C/C++ syntax is familiar to the team and the TA, and has a well-known LALR(1) grammar. The SP26 TA discussion tests ([TA-notes](../source-of-truth/TA-notes.md)) are C-style too; they are a sanity check, not the spec.

### Decision
Nova (`.nv`, any extension accepted) is C/C++-style:
- Types `int float bool char string void` + class names; `const` declarations; multi-declarators.
- Declarations allowed **anywhere** in a block (C++ style, a superset of REQ-05); top level is a free mix of globals, functions, classes and statements (script-like; no required `main`).
- if/else, while, do-while, for (decl init allowed), repeat-until, switch (case bodies braced or not), break, continue, return (with or without value), `print(...)`.
- Full C operator set incl. compound assignment, `++/--`, bitwise, shifts. **No** ternary `?:`, **no** arrays.
- Functions with default parameters.
- Classes: fields, methods, `this`, `public`/`private`, single inheritance `class B : A`, objects via `Point p;` or `Point p = new Point(args);` (constructor bonus), dot access and method calls.
- Comments `//` and `/* */`.

Full grammar: [HLD.md](design/HLD.md).

### Consequences
Wide syntax surface, but C grammars are well known and LALR(1)-clean. `this`, access modifiers and inheritance give extra Phase 2 semantic checks (bonus, REQ-29).

### Alternatives considered
C-like with own keywords (`var`, `func`) or Pascal-like (TA tests would not run).

## ADR-004: Phase 2 builds a syntax tree (AST); Phase 1 only types the tokens

- **Status:** Accepted
- **Date:** 2026-11-27
- **Related:** REQ-12, REQ-13, REQ-20 … REQ-27, T-005

### Context
Phase 2 needs a symbol table, semantic checks and quadruples. Some checks need the whole program (unused variables, methods called before their declaration in a class, functions defined after use as in test6).

### Decision
- Phase 2: parser actions build an AST; separate passes walk it for the symbol table + semantic checks and for quadruple generation.
- Phase 1 prep only: `%union` with token values (int, float, char, string/identifier name) and `%token <field>` types. **No `%type` on nonterminals and no AST classes yet** (bison would warn about unset `$$` on every rule).

### Consequences
Phase 1 stays small; Phase 2 adds `%type <node>` and actions without restructuring the grammar.

### Alternatives considered
One-pass quadruple generation in grammar actions (course style; backpatching and forward references get messy); deciding later (risk of rewriting actions).

## ADR-005: Grammar must have zero conflicts

- **Status:** Accepted
- **Date:** 2026-11-27
- **Related:** REQ-11, T-005

### Context
Silent shift/reduce conflicts make the parser behave differently from the spec and are hard to explain at the defense.

### Decision
`%expect 0` in `parser.y`, so any conflict fails the build. Dangling-else is resolved with precedence (`%nonassoc IFX` / `%nonassoc ELSE`, as in the course calc3 example); operators via `%left/%right` precedence. Class names are plain `ID` in the type rule (`ID ID ;` vs an ID-led expression is resolvable with one token of lookahead), so no lexer feedback hack is needed.

### Consequences
Every grammar change is checked at build time. Debug with `bison -Wcounterexamples`.

## ADR-006: Nova's semantic rules

- **Status:** Accepted (chosen by Claude while the user was away; review)
- **Date:** 2026-11-30
- **Related:** REQ-12, REQ-20 … REQ-29, T-008, T-009

### Context
The brief lists what to check but not the language's typing or object rules. These choices decide which programs are accepted.

### Decision

**Types**
- Implicit conversion only widens: `char → int → float`. Narrowing is an error. There are no casts.
- `bool` never mixes with numbers; conditions (`if`, `while`, `until`, `for`) must be `bool`.
- `+` also joins two strings. `%`, bitwise and shift operators need `int`/`char`.
- Arithmetic on `char` is done as `int`, so `c += 1` is an error (int into char) while `c++` is allowed.
- `char` holds 0…255; `int` is 32-bit and wraps.
- A subclass object can be stored where the base class is expected, not the reverse.

**Names and scopes**
- Classes and functions may be used before their definition; variables must be declared first. A function sees only the globals declared above it.
- Shadowing in an inner scope is allowed; redeclaring in the same scope is not. A function body shares the parameters' scope.
- No overloading.

**Initialization**
- Variables are tracked along every path: never assigned → **error**, assigned on only some paths → **warning**.
- A global that some function assigns, and any global read inside a function, is not reported (call order is unknown).
- Attributes have default values (0, 0.0, false, `'\0'`, "", null), so they are not tracked.
- Unused variables, constants, objects and parameters are **warnings**. So is a function that is never called (added 2026-12-21), except `main` (nothing has to call it) and methods (a class's interface).

**Classes**
- Objects are references. `Point p;` declares an empty reference, so using `p.x` before `new` is "used before initialized".
- Members are public unless marked or placed under `private:`. Private members are visible only inside the declaring class.
- A method that overrides must keep the signature; dispatch is by the object's real class. Attributes cannot be redeclared in a subclass.
- On `new`, each class from the base down runs its attribute initializers, then its constructor. A base constructor is called only if all its parameters have defaults (Nova has no `super(...)`).

**Functions**
- Default values must be constants and must come last. `main` is not called automatically.

**Errors**
- All errors are collected and printed by line. With any lexical or syntax error, semantic analysis is skipped (the tree is incomplete). With any error, no quadruples are printed.

### Consequences
- The TA test `test6.txt` is rejected: it passes the never-assigned `y` to a function. That is the intended behaviour.
- Stricter than C: `int x = (a == 0);` and `if (n)` are errors.
- Not detected: calling a function before a global it reads has been declared; a null reference stored in an attribute.

### Alternatives considered
C-like implicit conversions (weaker checks, little to show for REQ-21); treating any uninitialized path as an error (rejects reasonable programs).

## ADR-007: Quadruple format and how it is verified

- **Status:** Accepted (chosen by Claude while the user was away; check against the intermediate-code lecture when it is given)
- **Date:** 2026-11-30
- **Related:** REQ-13, REQ-28, REQ-30, T-010, T-011

### Context
The brief shows quadruples such as `JMP L` and `NEG V1, V2`. No intermediate-code lecture had been released (latest: Lec06).

### Decision
- Four fields `Op, Arg1, Arg2, Result`; `-` marks an unused field. The result is always last.
- Temporaries are `$t1, $t2, …`; `$` cannot occur in a Nova name. A second variable with the same name is `x#2`.
- Control flow uses `LABEL`, `JMP`, `JZ`, `JNZ`. `&&` and `||` short-circuit with jumps.
- Conversions are explicit: `ITOF`, `CTOI`, `CTOF`, `ITOC`.
- Calls: `PARAM` for each argument (after all arguments are evaluated), then `CALL`, `CALLM` or `CTOR`; omitted arguments are filled in from the defaults at the call site.
- Objects: `CLASS`/`FIELD`/`ENDCLASS` describe layouts; `NEW`, `INIT`, `CTOR`, `GETF`, `SETF`, `CALLM` operate on them.
- Order: class descriptions, top-level statements, `HALT`, then function and method bodies.
- Operands are evaluated left to right.

The full list is in the [report](report/Nova-Report.md).

**Verification:** `tools/quadvm.py` executes the quadruples. `tests/run/` compares printed output with expected files, and `tools/difftest.py` compares random programs against the same program compiled by g++.

### Consequences
Generation runs on the checked syntax tree (ADR-004), so there is no backpatching: labels are allocated before the code they mark.

### Alternatives considered
Generating inside grammar actions with backpatching (harder with forward references); jump targets as quad numbers instead of labels (less readable, brief uses labels).

## ADR-008: GUI in Python Tkinter, running the real compiler

- **Status:** Accepted (chosen by Claude while the user was away)
- **Date:** 2026-11-30
- **Related:** REQ-15, T-012

### Decision
`gui/nova_gui.py`, one file, standard library only. It runs the compiler as a process (source on stdin) and parses its text output into tables. On Windows it uses `nova.exe` if present, otherwise `./nova` through WSL.

### Consequences
No install step and no second implementation of the compiler. The GUI depends on the printed format of the symbol table and quadruples: change `symtab.cpp` / `quads.cpp` output and the GUI patterns together.

### Alternatives considered
Qt or a web page (extra dependencies to install on the grading machine).
