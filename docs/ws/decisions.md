# Decisions

Never edit a decision away; mark it `Superseded by ADR-NNN`. New ones go at the end. ADR-006 … 008 were chosen by Claude while the user was away: **please review**.

## ADR-001: Team workflow and documentation (2026-11-27)
- Team of 4; the user leads, Claude plans, implements and tests.
- Commit on `main` directly (was a branch and PR per task until S002); push only on the user's go-ahead.
- `docs/` is team-only; `make dist` builds the submission. Plans only for big tasks; test cases are the files in `tests/`.
- Every task gets **Explain it** notes so its owner can defend it. *(This bullet: superseded by ADR-009.)*
- Rejected: the full ARCHP process (too heavy), README-only (weak defense prep).

## ADR-002: WSL flex + bison, compiled as C++ (2026-11-27)
- Build in WSL Ubuntu with flex, bison, g++, make; relative paths only (the path has spaces).
- Classic `%union` grammar and a C scanner, both compiled with g++ for `std::` containers; no flex C++ mode or bison C++ skeleton.
- Needs bison ≥ 3.6, so not the course's GnuWin32 2.4. The zip ships `generated/` for a g++-only build.

## ADR-003: Nova, a C/C++-style language (2026-11-27)
- Familiar to team and TA, with a well-known LALR(1) grammar. Full grammar: [HLD.md](design/HLD.md).
- `int float bool char string void` and class names; `const`; declarations anywhere; top level mixes globals, functions, classes and statements (no required `main`).
- if/else, while, do-while, for, repeat-until, switch, break, continue, return, `print`; full C operators; default parameters.
- Classes with fields, methods, `this`, `public`/`private`, single inheritance, `new`.
- **No** ternary, **no** arrays.
- Rejected: own keywords or Pascal style (TA tests would not run).

## ADR-004: Phase 2 builds a syntax tree (2026-11-27)
- Actions build an AST; separate passes check it and generate quads. Some checks need the whole program.
- Phase 1 only typed the tokens.
- Rejected: one-pass generation in actions (backpatching and forward references get messy).

## ADR-005: Zero grammar conflicts (2026-11-27)
- `%expect 0` fails the build on any conflict; dangling else and operators use precedence.
- Class names are plain `ID`: one token of lookahead is enough, no lexer feedback.

## ADR-006: Semantic rules (2026-11-30)

**Types**
- Only widening is implicit (`char → int → float`); no casts.
- `bool` never mixes with numbers; conditions must be `bool`.
- `+` also joins strings; `%`, bitwise and shifts need `int`/`char`.
- `char` arithmetic is `int`, so `c += 1` is an error but `c++` is fine. `char` is 0…255; `int` is 32-bit and wraps.
- A subclass object fits where the base is expected, not the reverse.

**Names**
- Classes and functions may be used before definition, variables may not; a function sees only globals declared above it.
- Shadowing allowed, redeclaring in one scope is not; a body shares the parameters' scope. No overloading.

**Initialization and unused**
- Never assigned is an **error**, assigned on some paths a **warning**.
- Not reported: globals assigned by some function or read inside one. Attributes have defaults.
- Unused variables, constants, objects, parameters and functions are warnings; `main` and methods are exempt (functions added 2026-12-21).

**Classes and functions**
- Objects are references: `Point p;` is empty, so `p.x` before `new` is an error.
- Members public unless marked; private is visible only in the declaring class.
- Overrides keep the signature and dispatch on the real class; attributes cannot be redeclared.
- `new` runs initializers then constructor from the base down; a base constructor runs only if all its parameters have defaults (no `super`).
- Default values are constants and come last.

**Errors**
- All are collected and printed by line. Lexical or syntax errors skip semantic analysis; any error suppresses quads.

**Consequences:** `test6.txt` is rejected (passes never-assigned `y`), intentionally. Stricter than C (`if (n)` is an error). Not detected: calling a function before a global it reads is declared; a null reference in an attribute. Rejected: C-like conversions; making every uninitialized path an error.

## ADR-007: Quadruples (2026-11-30)
Check against the intermediate-code lecture once given. Full list in the [report](report/Nova-Report.md).
- `Op, Arg1, Arg2, Result`, `-` for unused. Temporaries `$tN`; a second `x` is `x#2`.
- Flow: `LABEL JMP JZ JNZ`, short-circuit `&&`/`||`. Conversions: `ITOF CTOI CTOF ITOC`.
- Calls: `PARAM`s after all arguments are evaluated, then `CALL`, `CALLM` or `CTOR`; defaults filled at the call site.
- Objects: `CLASS FIELD ENDCLASS NEW INIT GETF SETF`.
- Order: classes, top-level statements, `HALT`, function bodies. Operands left to right.
- Verified by `tools/quadvm.py`, `tests/run/` and `tools/difftest.py` (against g++).
- Rejected: backpatching in actions; numeric jump targets.

## ADR-008: Tkinter GUI running the real compiler (2026-11-30)
- `gui/nova_gui.py`, standard library only; sends source on stdin and parses the output. Uses `nova.exe` on Windows, else `./nova` through WSL.
- The GUI depends on the printed table formats: change `symtab.cpp` / `quads.cpp` and its patterns together.
- Rejected: Qt or web (extra installs on the grading machine).

## ADR-009: Study split by language feature (2026-12-21)
- A shared base, then four parts: declarations and functions; expressions; control flow; classes and syntax errors. Each runs from grammar rule to quadruple ([study.md](study.md)).
- Parts meet only through the shared functions listed in the base. No separate Phase 1 split: Phase 1 was submission only.
- Replaces the split of 2026-11-30.
- Rejected: splitting by compiler stage (each stage needs the one before it).
