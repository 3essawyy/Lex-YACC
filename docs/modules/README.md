# Modules and owners (work split)

The work is split into four **feature slices**. Each member owns one area of the language in **both** phases: the Phase 1 part (lexer or grammar) and the Phase 2 part (semantic checks and quadruples for the same area). Support items (tests, tools, GUI, report build) are assigned to even out the size, so the split is equal **in each phase**, and every member can explain their slice from token to quadruple at the discussion.

Proposed 2026-11-30 (S004). Swap freely if the team prefers, but keep the sizes level.

## Phase 1: lexer + parser (hand-in Wed 2026-12-02)

| Member | ID | Owns | Size* |
|---|---|---|---|
| Yousef Mohamed Elessawy Elnaqieb | 1220300 | `src/lexer.l` (all tokens, literals, lexical errors) · `--tokens` token wrapper (`parser.y` epilogue, `yylex`) · driver `src/main.cpp` · tests `invalid/03 04 05 12` | ≈ 210 |
| Ahmed Sameh Salah Moselhi | 4230138 | Grammar: `program`, `top_item`, types, declarations and constants, functions and default parameters, `block`/`stmt_list` (nested scopes), `for_init` · test runner `tests/run_tests.py` + `make test` · tests `valid/01 04 05 07` | ≈ 240 |
| Mohamed Reda Mohamed Osman | 1220142 | Grammar: statements and control flow (if/else with dangling else, while, do-while, repeat-until, for, switch, jumps, print), all expression precedence levels, `%expect 0` · tests `valid/02 03`, `invalid/01 02 10 13` | ≈ 210 |
| Mohamed Ashraf Mohamed Karamallah | 4230167 | Grammar: classes and objects (fields, methods, constructors, `public`/`private`, inheritance, `new`, `this`, `.`) · syntax error recovery rules · `yyreport_syntax_error` (messages, missing `;`) · error collector `src/diag.*` · tests `valid/06`, `invalid/06 07 08 09 11` | ≈ 220 |

## Phase 2: symbol table, semantics, quadruples (week 14)

| Member | Owns | Size* |
|---|---|---|
| Yousef | Syntax tree `src/ast.*` and the parser actions that build it · driver output (`--symbols`/`--quads`, exit codes) · GUI `gui/nova_gui.py` (bonus REQ-15) · g++ differential test `tools/difftest.py` | ≈ 690 |
| Ahmed | Symbol table `src/symtab.*`, `src/types.hpp` (REQ-12) · redeclaration, undeclared, used-before-initialized (path analysis), unused (REQ-20, REQ-22) · function parameter/return checks · quads for functions and calls · report build `tools/make_report.py` | ≈ 640 |
| Mohamed Reda | Type rules for expressions, conditions, assignment (REQ-21) · quad generator core (temps, labels, emit) · quads for statements and expressions · type-conversion quads (bonus REQ-28) · fuzzer `tools/fuzz.py` | ≈ 690 |
| Mohamed Ashraf | Class checks (REQ-23 … REQ-27): duplicate/undeclared classes, undeclared members, private access, attribute types, method arguments · quads for classes and objects (fields, methods, `new`, constructors, bonus REQ-09) · extra checks (bonus REQ-29): `switch`/`case` labels, constant folding, division by zero · quad VM `tools/quadvm.py` | ≈ 680 |

\* Non-blank lines of code and test programs each person owns, measured on 2026-11-30 (Phase 1 on branch `phase1-submission`, Phase 2 on `main`). A rough size guide, not a measure of difficulty.

**Shared by everyone:** Phase 2 tests for your slice (`tests/semantic/`, `tests/run/`), and your slice's sections of the report (`docs/reports/Nova-Report.md`).

## Where each slice lives in the code

| Slice | Phase 1 files and rules | Phase 2 functions |
|---|---|---|
| Yousef: front end and pipeline | `lexer.l`; `parser.y` epilogue `yylex`; `main.cpp` | `ast.*`; `parser.y` actions; `main.cpp`; `gui/` |
| Ahmed: declarations, scopes, functions | `parser.y` rules `program` … `param`, `block`, `stmt_list`, `for_init`; `tests/run_tests.py` | `symtab.*`; `semantic.cpp` `Flow`, `declareFunctions`, `checkParams`, `functionBody`, `declaration`, `returnStatement`, `lookup`, `useValue`, `identifier`, `unusedWarnings`; `quads.cpp` `function`, `call`, `arguments` |
| Mohamed Reda: statements and expressions | `parser.y` rules `stmt` (except the `error` rules), `expr_opt`, `case_list`, `case_clause`, `expr` … `arg_list` | `semantic.cpp` `statement`, loops, `condition`, `convertible`, `typeOf`, `binaryOp`, `unaryOp`, `target`, `assignment`, `incDec`; `quads.cpp` core, statements, expressions |
| Mohamed Ashraf: classes, objects, syntax errors | `parser.y` rules `class_decl` … `ctor_def`, every `error` rule, `yyreport_syntax_error`; `diag.*` | `semantic.cpp` `declareClasses` … `declareCtor`, `classBody`, `canAccess`, `objectType`, `member`, `creation`, `switchStatement`, `caseLabel`, `isZero`, constants; `quads.cpp` `describeClass`, `classCode`, `field`, `creation` |

Each task file under [tasks/closed/](../tasks/closed/) has an **Explain it** section for the defense.
