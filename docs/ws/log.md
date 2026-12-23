# Log: status, tasks and sessions

The source of truth for status. Add new sessions at the top.

## Status

- **Phase 1:** handed in as tag `phase1-submitted` (branch `phase1-submission`). The old `phase1` checkpoint tag was removed; that commit is `bf5417b`.
- **Phase 2:** built and verified. Submitting and tagging `phase2` are the user's.
- **Open for the team:** study the base and your part ([study.md](study.md)) and ADR-006 … ADR-008 ([decisions.md](decisions.md)); confirm the owners; log what the TA asked at the Phase 1 discussion.
- **Open for Phase 2 hand-in:**
  - Ask the friend which bonuses were credited, especially whether the pseudo-assembly counted.
  - Prepare one demo file per bonus and a 1-minute "why a syntax tree" answer (comparison in [study.md](study.md)).
  - Not yet tried: the GUI's highlighting by eye.
- `dist/Nova-Phase2.zip` and `nova.exe` were rebuilt on 2026-12-22 (S008). Phase 2 is due 2026-12-22, 11:59 pm.

## Tasks (all done)

| ID | Task | Phase |
|---|---|---|
| T-001 | Repo and docs scaffold, requirements, ADRs | 1 |
| T-002 | Toolchain (WSL flex/bison) and Makefile | 1 |
| T-003 | Language spec: tokens and grammar | 1 |
| T-004 | Lexer `src/lexer.l` | 1 |
| T-005 | Parser `src/parser.y` and driver | 1 |
| T-006 | Phase 1 submission pack (`make dist`) | 1 |
| T-007 | Syntax tree and syntax error recovery | 2 |
| T-008 | Symbol table | 2 |
| T-009 | Semantic analyzer | 2 |
| T-010 | Quadruple generation and driver output | 2 |
| T-011 | Tests and verification tools | 2 |
| T-012 | GUI (bonus) | 2 |
| T-013 | Report and submission zip | 2 |

The defense notes of each task are in [study.md](study.md).

## Sessions

### S010 (2026-12-23): discussion script, GUI Run button
- Added [discussion-script.md](discussion-script.md) and demo `6_control_flow.nv`.
- GUI: **Run (F6)** compiles, executes the quadruples with `tools/quadvm.py` and shows the result in a new Output tab. Checked on all demo and `tests/run` files. Added after the hand-in: the zip and the report don't have it.
- Removed `tests/ta/` (six course discussion programs) and its checks: 31 tests now.

### S009 (2026-12-22): discussion prep
- Zip checked: 31/31 tests, `difftest.py` and `fuzz.py` clean, g++-only build from `generated/` passes too.
- Added to [study.md](study.md): problem and solution table, demo script; demo files in `demo/`.

### S008 (2026-12-22): final sweep before hand-in
- Audited against the brief and last semester's project: every requirement is covered. The GUI's WSL fallback works.
- Syntax recovery fixed: a bad `case` hid every error up to the next `)`; `class A { int v }` swallowed its own `}`. Three `error` rules, `tests/invalid/14`. Known limit: after a missing `;`, an error in the very next statement stays hidden.
- Internal references (ADR, REQ, `docs/` paths) removed from everything that ships; `make dist` now checks for them. The README is no longer in the zip; its build commands are at the top of the `Makefile`. `LANGUAGE.md`, `architecture.png` and `tests/ta/` were not asked for and are out too (31 test files there, 37 here); `difftest.py` and `fuzz.py` are in, because the report describes them. The report lists names and IDs only, no work split (the brief does not ask for one).

### S007 (2026-12-22): report formatting
- `tools/make_report.py`: content-fitted table widths, rows and code blocks kept together, landscape figure page, page numbers. `docs/Report.docx` rebuilt; test count corrected to 36.
- The single architecture figure is now two: `architecture.drawio` (compiler pipeline) and `build.drawio` (build), one report page each, with a colour legend.
- `JMP` now puts its target in the Result column, as lecture 10's `goto` does (`quads.cpp`, `quadvm.py`, report). 36/36 tests, `difftest.py` and `fuzz.py` clean; `nova.exe` and the zip rebuilt.

### S006 (2026-12-21): new work split
- [study.md](study.md) rewritten: shared base + four parts by language feature (ADR-009). Examples and exercise answers were run.
- Team table updated in README and report; report and zip rebuilt.
- Fixed: a subclass method could use a base class's private member by its bare name. `identifier`, `target` and `call` now call `canAccess`; 5 lines added to `tests/semantic/04`. 36/36 tests, `difftest.py` clean, zip rebuilt.

### S005 (2026-12-21): last-semester features, docs compressed
- Added a warning for functions that are never called (`main` and methods exempt) and syntax highlighting in the GUI. 36/36 tests.
- Compared again with the friend's project: we lack only pseudo-assembly output (not in the brief), cosmetic GUI items and `**`.
- Docs reorganised to `source-of-truth/` + `ws/`, the layout of the NNP, GATP and Kairos projects. The old files are in git history before this commit.

### S004 (2026-11-30): Phase 1 finalized, compared with last semester
- Audited against a friend's Spring 2026 submission ([study.md](study.md)).
- Phase 1 finalized on `phase1-submission` (worktree `../Lex-YACC-phase1`): error recovery, `--tokens`, custom error reporter with a `missing ';'` rule, `1e5` floats, char literal errors. Ported to `main` too.
- The missing-`;` rule fires only when a `;` would fit, the previous token can end a statement, and the bad token is on a later line or is end of input. `tests/invalid/10` caught the first, looser version.
- A never-initialized variable stays an **error**. Work split into four equal slices.

### S003 (2026-11-30): Phase 2 built
- T-007 … T-013, all bonuses. Semantic rules, quadruple format and GUI (ADR-006 … 008) were chosen while the user was away.
- `tests/ta/test6.txt` is now rejected on purpose: it passes the never-initialized `y`.

### S002 (2026-11-28): architecture diagram
- `architecture.drawio` is the source; the PNG is committed beside it. Re-export after changes: `draw.io.exe -x -f png --scale 2 --border 20 -o architecture.png architecture.drawio`.

### S001 (2026-11-27): kickoff and Phase 1
- Design interview (ADR-001 … 005), scaffold, T-001 … T-006.
- Writing files through shell heredocs collapsed backslashes and broke a lexer regex: use the editor tools.
