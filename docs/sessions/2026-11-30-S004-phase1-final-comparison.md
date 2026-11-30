# S004: Phase 1 finalized, compared with last semester (2026-11-30)

## Done
- **Audit against a friend's Spring 2026 submission** (full mark, lost some bonus marks; their brief had no classes). Built and ran both compilers on the same programs. Write-up with confirmed bugs in theirs and which side we took: [comparison-previous-semester.md](../reports/comparison-previous-semester.md). Their zip is now in the repo: `docs/RefrenceDocs/previous-semester/Compilers-Project.zip` (`.gitignore` exception).
- **Phase 1 hand-in finalized** on branch `phase1-submission` (worktree `../Lex-YACC-phase1`, from checkpoint `bf5417b`; the old `phase1` tag was later deleted at the user's request, leaving only `phase1-submitted`), user's choice "Phase 1 + error recovery":
  - backported from Phase 2: `error` recovery rules, readable token names, int-range check, `diag.cpp`; grammar otherwise unchanged, still 0 conflicts
  - new on both branches: `--tokens` (token stream), `parse.error custom` reporter with a `missing ';'` rule, exponent floats `1e5`, char literal errors (empty, unterminated, multi-char)
  - team names and IDs, `make test` + `tests/run_tests.py`, 3 new invalid tests, Windows `-static` note, redrawn architecture diagram
  - `dist/Nova-Phase1.zip` verified: extracted copy builds with g++ only (WSL and Windows `-static`), 26/26 tests
- **main (Phase 2) kept in lock-step:** same lexer, reporter, `--tokens`, tests, HLD; README and report have the team table; report docx regenerated; architecture diagram redrawn in the same style. 36/36 tests (WSL + Windows build), difftest 200/200 identical to g++, fuzzer 2000 inputs clean.
- **Work split** (user asked: equal, and equal in both phases): four feature slices, each member owns one language area in Phase 1 (lexer/grammar) and the same area in Phase 2 (checks + quads). [modules/README.md](../modules/README.md).

## Decisions
- Phase 1 ships error recovery even though the brief lists the handler under Phase 2 (polish; user's choice).
- The missing-`;` rule fires only when a `;` would fit, the previous token can end a statement (not `;` `{` `}` `:` `else` `do` `repeat`), and the bad token is on a later line or is end of input. The first version misfired on `int a = 1;` + `else` (empty statement makes `;` always fit); `tests/invalid/10` caught it.
- `tests/invalid/01` now expects line 3 (where the `;` is missing), not line 4. A better message, not a weaker test.

## Finalized later in S004
- **Teammates guide** in `README.md` ("Teammates: start here"): setup, branches, each member's slice with files, tests and "Explain it" tasks, a review checklist, and which comparison sections and friend files to read. `make dist` strips it from the hand-in zip (markers `team-start`/`team-end`).
- **test6 decision closed:** a never-initialized variable stays an **error** (ADR-006 already says so; the comparison shows theirs has no such check at all). Revisit only if the TA objects.
- Pushed `main` and `phase1-submission` (repo is private). `dist/Nova-Phase2.zip` rebuilt and verified from a clean extract (36/36).

## Open items (for the user)
- **Submission is the user's:** hand in `../Lex-YACC-phase1/dist/Nova-Phase1.zip` (due Wed 2026-12-02). Tag `phase1-submitted` is already pushed on `00790f9`; move it if anything changes before submitting.
- Share the repo with the team and point them to the README's "Teammates: start here" section; they confirm or swap the split.
- Ask the friend which bonuses lost marks (comparison section 5).

## Next session starts here
1. After the Phase 1 discussion: log what the TA asked and any issues teammates found in their review.
2. Phase 2 hand-in prep: comparison section 5 (bonus demo files, "why a syntax tree" answer).
