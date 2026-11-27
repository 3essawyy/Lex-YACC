# T-005: Parser (src/parser.y) + driver (src/main.cpp)

- **Status:** Done
- **Phase:** P1
- **Requirements:** REQ-11 (syntax of REQ-01…09)
- **Depends on:** T-004
- **TCs / ADRs:** TC-001…007, TC-020…029, TC-101…106 / ADR-003, ADR-004, ADR-005
- **Branch / PR:** `feat/T-004-T-005-lexer-parser` / PR #3

## Goal
bison grammar for all of Nova with `%expect 0`; driver reads a file or stdin and prints `parsed OK` or the error with its line.

## Acceptance criteria
- [x] zero conflicts (`%expect 0`, bison 3.8.2), zero g++ warnings with `-Wall`
- [x] all 6 TA tests parse
- [x] own samples `tests/valid/01…07` parse (one per REQ group, incl. a class-heavy file and a full program)
- [x] 10 broken files `tests/invalid/01…10` report the expected line, exit 1
- [x] generated sources also compile and run with Windows g++ 14 (no flex/bison needed)

## Notes / log
- 2026-11-27: grammar = the T-003 validated draft. Added `%define parse.error detailed`, so messages say what was unexpected and what was expected (e.g. `unexpected ID, expecting ';'`). It's a one-line option; full error recovery stays in Phase 2 (REQ-14).

## Explain it (defense prep)
- **What:** `src/parser.y` is the LALR(1) grammar of Nova (HLD §4); `src/main.cpp` opens the file, calls `yyparse()` and reports the result.
- **Why this design:** see HLD §5 (conflict analysis) and ADR-005. Phase 1 has no actions; `%union` already types the token values so Phase 2 only adds `%type <node>` and AST-building actions (ADR-004).
- **How it works:** `yyparse()` repeatedly calls `yylex()`. On each token it shifts (pushes) or reduces (replaces a rule's right side on the stack with its left side) using bison's LALR table. Success = reducing to `program` at end of input. On an impossible token it calls `yyerror()` and returns 1.
- **Likely TA questions + answers:**
  - *Bottom-up or top-down?* Bottom-up: bison builds LALR(1) shift-reduce parsers. That's why left recursion (`stmt_list : stmt_list stmt`) is fine and even preferred: it keeps the stack small.
  - *Why is a missing `;` reported on the next line?* The parser only knows something is wrong when it sees a token that can't continue any valid program, which is the first token of the next line.
  - *What does `%expect 0` do?* The build fails if bison finds any conflict, so the grammar never silently behaves differently from the spec.
  - *What is `%prec IFX`?* It gives the short `if` rule a precedence below `ELSE`, so on `else` the parser shifts instead of reducing: else goes to the nearest if.
  - *How do I see the automaton?* `bison -v` writes `parser.output` with every state.
