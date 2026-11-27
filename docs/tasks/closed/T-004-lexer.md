# T-004: Lexer (src/lexer.l)

- **Status:** Done
- **Phase:** P1
- **Requirements:** REQ-10
- **Depends on:** T-002, T-003
- **TCs / ADRs:** TC-001…007, TC-020…029, TC-101…106 / ADR-002, ADR-003
- **Branch / PR:** `feat/T-004-T-005-lexer-parser` / PR #3 (shared with T-005: the lexer cannot be built without the parser's token header)

## Goal
flex scanner producing every HLD token with values (int, float, char, string, identifier name), line numbers, comments, `\r` handling, and a clear message for unknown characters.

## Acceptance criteria
- [x] all HLD §3 tokens recognized
- [x] `//` and `/* */` comments skipped, line count kept inside block comments
- [x] CRLF/CR input works (TA tests are CRLF)
- [x] lexical errors: `line N: unexpected character 'x'`, `unterminated comment` (line where it opened), `unterminated string`

## Notes / log
- 2026-11-27: built from the T-003 draft. Added the unterminated-string rule. Our own sample caught the draft's escaped-char bug (`'\n'`), fixed before this file was written.

## Explain it (defense prep)
- **What:** `src/lexer.l` turns characters into tokens for the parser and fills `yylval` with the token's value.
- **Why this design:**
  - Named definitions (`ID`, `FLOAT_LIT`, ...) keep the rules readable and match HLD §3.2.
  - Keyword rules come before `{ID}`: flex picks the longest match, and on a tie the rule listed first, so `int` is INT but `integer` is ID.
  - Single-char operators are returned as their own character (`return yytext[0]`), the bison convention, so the grammar can write `'+'`.
  - Block comments use an exclusive start condition (`%x COMMENT`), so nothing inside a comment can match a normal rule.
  - Lexical errors are counted, not fatal: the scanner skips the bad character and continues, so one run shows several problems. `main()` still fails if any occurred.
- **How it works:** definitions section (regex macros) → rules section (comments/whitespace, keywords, literals, operators, error catch-all `.`). `%option yylineno` keeps the line number for messages; `noyywrap` = one input file.
- **Likely TA questions + answers:**
  - *How does `<<=` not become `<<` then `=`?* Longest match: flex always takes the longest lexeme any rule can match.
  - *What does the lexer give the parser for `42`?* Token `INT_LIT` with `yylval.ival = 42`.
  - *Why is the token header `parser.tab.hpp` included?* Token numbers are defined by bison from the `%token` lines, so both sides agree on them.
  - *Why `\r` in whitespace?* Windows files end lines with `\r\n`; without it every line would raise an "unexpected character" error.
  - *What happens with `'\n'`?* `CHAR_LIT` allows one escape (`\\.`); Phase 1 keeps it raw, Phase 2 decodes it.
