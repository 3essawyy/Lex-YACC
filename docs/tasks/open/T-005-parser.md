# T-005: Parser (src/parser.y) + driver (src/main.cpp)

- **Status:** Todo
- **Phase:** P1
- **Requirements:** REQ-11
- **Depends on:** T-004
- **TCs / ADRs:** see below
- **Branch / PR:** `feat/T-005-parser` / —

## Goal
bison grammar for all of Nova with `%expect 0`; driver reads a file or stdin and prints success or `line N: syntax error near 'tok'`.

## Acceptance criteria
- [ ] zero conflicts
- [ ] all 6 TA tests parse
- [ ] class-heavy sample (`tests/valid/`) parses
- [ ] 2–3 broken files (`tests/invalid/`) report the right line

## Notes / log

## Explain it (defense prep)
- **What:**
- **Why this design:**
- **How it works (files/rules):**
- **Likely TA questions + answers:**
