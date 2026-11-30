# Modules and owners (work split)

The work is split into four **feature slices**. Each member owns one area of the language in **both** phases: the Phase 1 part (lexer or grammar) and the Phase 2 part (semantic checks and quadruples for the same area). So the split is equal in each phase, and every member can explain their slice from token to quadruple at the discussion.

Proposed 2026-11-30 (S004). Swap freely if the team prefers; keep one slice per person.

| Member | ID | Slice | Phase 1 (lexer + parser) | Phase 2 (symbol table, semantics, quads) | Bonus / support |
|---|---|---|---|---|---|
| Yousef Mohamed Elessawy Elnaqieb | 1220300 | **Front end and pipeline** | `src/lexer.l`: all tokens, literals, lexical errors · `--tokens` token wrapper · driver `src/main.cpp` · error collector `src/diag.*` | Syntax tree `src/ast.*` and the parser actions that build it · driver output (symbol table + quadruple printing, exit codes) | GUI `gui/nova_gui.py` (REQ-15) · report build `tools/make_report.py` · `make test` / `make dist` |
| Ahmed Sameh Salah Moselhi | 4230138 | **Declarations, scopes, functions** | Grammar HLD 4.1–4.2: program, types, variables and constants, blocks and nested scopes, functions with default parameters | Symbol table `src/symtab.*`, `src/types.hpp` (REQ-12) · redeclaration, undeclared, used-before-initialized, unused (REQ-20, REQ-22) · function parameters and `return` checks · quads for functions and calls | Quadruple VM `tools/quadvm.py` (runs `tests/run/`) |
| Mohamed Reda Mohamed Osman | 1220142 | **Statements and expressions** | Grammar HLD 4.4–4.5: if/else (dangling else), while, do-while, repeat-until, for, switch, break/continue/return/print · expression precedence levels · `%expect 0` | Type rules for expressions, conditions and assignment (REQ-21) · switch/case label checks, constant folding, division by zero (REQ-29) · quads for statements and expressions | Type-conversion quadruples (REQ-28) |
| Mohamed Ashraf Mohamed Karamallah | 4230167 | **Classes, objects, syntax errors** | Grammar HLD 4.3: classes, fields, methods, constructors, `public`/`private`, inheritance, `new`, `this`, `.` member access · syntax error recovery rules and messages (`yyreport_syntax_error`, missing `;`) | Class checks (REQ-23 … REQ-27): duplicate and undeclared classes, undeclared members, access, attribute types, method arguments · quads for classes and objects (fields, methods, `new`, constructors) | Constructors (REQ-09) · g++ differential test and fuzzer (`tools/difftest.py`, `tools/fuzz.py`) |

**Shared by everyone:** tests for your own slice in `tests/` (valid, invalid, semantic, run), and your slice's sections of the report (`docs/reports/Nova-Report.md`), which Yousef assembles.

## Where each slice lives in the code

| Slice | Files and sections |
|---|---|
| Front end and pipeline | `src/lexer.l`; `src/parser.y` epilogue (`yylex` wrapper); `src/main.cpp`; `src/diag.*`; `src/ast.*`; `gui/` |
| Declarations, scopes, functions | `src/parser.y` rules `program` … `param`; `src/symtab.*`; `src/semantic.cpp` pass 1 functions, `declaration`, `functionBody`, `returnStatement`, `useValue`, `unusedWarnings`; `src/quads.cpp` `function`, `call`, `arguments` |
| Statements and expressions | `src/parser.y` rules `stmt` … `primary`; `src/semantic.cpp` statements, `binaryOp`, `unaryOp`, `assignment`, constants; `src/quads.cpp` statements, `binaryExpression`, `assignment`, `incDec` |
| Classes, objects, syntax errors | `src/parser.y` rules `class_decl` … `ctor_def` and all `error` rules, `yyreport_syntax_error`; `src/semantic.cpp` `declareClasses` … `declareCtor`, `member`, `creation`, `canAccess`; `src/quads.cpp` `describeClass`, `classCode`, `field`, `creation` |

Each task file under [tasks/closed/](../tasks/closed/) has an **Explain it** section for the defense.
