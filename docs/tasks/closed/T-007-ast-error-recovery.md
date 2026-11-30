# T-007: Syntax tree and syntax error recovery

- **Status:** Done
- **Phase:** P2
- **Requirements:** REQ-14
- **Depends on:** T-005
- **TCs / ADRs:** TC-030 / ADR-004

## Goal
The parser builds a tree and reports several syntax errors in one run.

## Acceptance criteria
- [x] `%expect 0` still holds with the `error` rules
- [x] `11_many_errors.nv` reports lines 3, 5, 7, 10
- [x] no crash or sanitizer report on damaged input

## Explain it (defense prep)
- **What:** `src/parser.y` actions build nodes (`src/ast.hpp`); `error` productions recover; `src/diag.cpp` collects messages.
- **Why this design:** One node type with a `kind` tag keeps the passes as two `switch` statements. A tree lets us check names used before their definition.
- **How it works:** `$$ = node(...)` in each rule; `@n` gives line numbers (`%locations`). On a bad token bison pops states until one accepts `error`, then discards tokens until the rule can continue (`;` or `}`); `yyerrok` re-enables messages.
- **Likely TA questions + answers:**
  - *What does `error` match?* A pseudo-token bison inserts on a syntax error; the rule says where to resynchronize.
  - *Why `yyerrok`?* Without it bison stays quiet until three tokens have been shifted.
  - *Why no semantic checks after a syntax error?* The tree has holes, so we would report false errors.
