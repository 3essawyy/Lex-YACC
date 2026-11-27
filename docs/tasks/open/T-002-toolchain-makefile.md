# T-002: Toolchain (WSL flex/bison) + Makefile + build guide

- **Status:** Done (pending first real build in T-005)
- **Phase:** P1
- **Requirements:** REQ-10, REQ-11
- **Depends on:** T-001
- **TCs / ADRs:** see below
- **Branch / PR:** `chore/T-002-toolchain-makefile` / —

## Goal
flex + bison installed in WSL; `make` builds `./nova` from `src/`; SG-001 documents setup.

## Acceptance criteria
- [x] `flex --version`, `bison --version` recorded in SG-001
- [x] `make`, `make clean` work with relative paths only
- [x] scanner compiles under g++ without warnings-as-errors issues

## Notes / log

## Explain it (defense prep)
- **What:**
- **Why this design:**
- **How it works (files/rules):**
- **Likely TA questions + answers:**
- 2026-11-27: flex 2.6.4, bison 3.8.2, g++ 13.3, make 4.3 installed in WSL. Makefile smoke-tested with a stub grammar: g++ compiles the flex output cleanly, CRLF input OK, syntax error → exit 1, second `make` is a no-op.

## Explain it (filled)
- **What:** a Makefile that runs bison → flex → g++ and puts generated files in `build/`.
- **Why:** generated code stays out of `src/` and git; `-d` gives the lexer the token codes; compiling as C++ is for Phase 2 data structures (ADR-002).
- **Likely TA question:** "Why does the lexer depend on the parser?" The token numbers are defined by bison (`%token`) in `parser.tab.hpp`, so flex's `return INT_LIT;` needs that header first.
