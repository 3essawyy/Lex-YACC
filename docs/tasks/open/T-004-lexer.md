# T-004: Lexer (src/lexer.l)

- **Status:** Todo
- **Phase:** P1
- **Requirements:** REQ-10
- **Depends on:** T-002, T-003
- **TCs / ADRs:** see below
- **Branch / PR:** `feat/T-004-lexer` / —

## Goal
flex scanner producing every HLD token with values (int, float, char, string, identifier name), line numbers, comments, `\r` handling, and a clear message for unknown characters.

## Acceptance criteria
- [ ] all HLD tokens recognized
- [ ] `//` and `/* */` comments skipped, line count kept inside block comments
- [ ] CRLF/CR input works (TA tests)
- [ ] lexical error message: `line N: unexpected character 'x'`

## Notes / log

## Explain it (defense prep)
- **What:**
- **Why this design:**
- **How it works (files/rules):**
- **Likely TA questions + answers:**
