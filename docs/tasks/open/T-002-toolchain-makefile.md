# T-002: Toolchain (WSL flex/bison) + Makefile + build guide

- **Status:** Todo
- **Phase:** P1
- **Requirements:** REQ-10, REQ-11
- **Depends on:** T-001
- **TCs / ADRs:** see below
- **Branch / PR:** `chore/T-002-toolchain-makefile` / —

## Goal
flex + bison installed in WSL; `make` builds `./nova` from `src/`; SG-001 documents setup.

## Acceptance criteria
- [ ] `flex --version`, `bison --version` recorded in SG-001
- [ ] `make`, `make clean` work with relative paths only
- [ ] scanner compiles under g++ without warnings-as-errors issues

## Notes / log

## Explain it (defense prep)
- **What:**
- **Why this design:**
- **How it works (files/rules):**
- **Likely TA questions + answers:**
