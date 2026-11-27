# T-003: Language spec: tokens and grammar (HLD)

- **Status:** Done
- **Phase:** P1
- **Requirements:** REQ-01 … REQ-09
- **Depends on:** T-001
- **TCs / ADRs:** see below
- **Branch / PR:** `docs/T-003-language-spec` / —

## Goal
Write the Nova token list and grammar in `architecture/HLD.md` before coding, matching ADR-003.

## Acceptance criteria
- [x] every token listed with its regex/description (reused in the Phase 2 document)
- [x] grammar in BNF covering every ADR-003 construct
- [x] each REQ construct mapped to a rule (HLD §9); TA tests used only as a sanity check

## Notes / log
- 2026-11-27: grammar drafted directly as a bison file and validated: **0 conflicts** (bison 3.8.2, `%expect 0`). With a draft lexer: all 6 TA tests, an own class-heavy sample, the HLD §2 example and an else-if/switch sample parse; 4 broken files report the right line. Draft lexer bug found by our own sample (escaped char literal `'\n'`), fixed. Drafts are the starting point for T-004/T-005.
- User guidance: don't overfit to the TA tests; design from the brief.

## Explain it (defense prep)
- **What:** the full token list and grammar of Nova ([HLD.md](../../architecture/HLD.md)).
- **Why this design:** C-style syntax with one nonterminal per precedence level (lecture technique `E → E + T | T`), so precedence and associativity are visible in the grammar itself; only the dangling else uses bison precedence.
- **How it works:** HLD §3 tokens, §4 grammar, §5 conflict analysis, §6 what is deferred to semantic checks.
- **Likely TA questions + answers:**
  - *How does the parser tell `Point p;` from `p = 3;`?* One token of lookahead after the first ID: an ID means it was a type name.
  - *How is dangling else solved?* `%precedence IFX` below `ELSE`, so the parser shifts `else` onto the nearest `if`.
  - *Why is the assignment target a `unary_expr`, not an ID?* So `p.x = 1` and `this.x = 1` parse with one LALR(1) grammar (the ANSI C approach); whether the target is assignable is checked in Phase 2.
  - *Why allow declarations anywhere?* C++ style; superset of the brief's "beginning of blocks".
