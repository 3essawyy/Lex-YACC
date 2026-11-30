# T-006: Phase 1 submission pack

- **Status:** Done (hand-in steps left to the user: team names, tag)
- **Phase:** P1
- **Requirements:** REQ-10, REQ-11, REQ-31
- **Depends on:** T-005
- **TCs / ADRs:** all TCs / ADR-001, ADR-002
- **Branch / PR:** `chore/T-006-phase1-pack` / PR #4

## Goal
`make dist` builds the hand-in zip: src, Makefile, README (build steps + tool versions), language spec, sample programs, and the generated sources for a g++-only build. Fresh-clone build check.

## Acceptance criteria
- [x] fresh clone + `make` in WSL works; all valid/TA files parse, all invalid files fail
- [x] zip contents checked; unzipped copy builds with `make` and with the g++-only command
- [ ] team names in README *(user)*
- [x] tagged at submission: `phase1-submitted` on branch `phase1-submission` (S004)

## Notes / log
- 2026-11-27: WSL has no `zip`, so the recipe uses `python3 -m zipfile`. Generated sources compile with Windows g++ 14 too (checked in T-005), so the README offers a g++-only build. Guide: [SG-002](../../SystemGuides/SG-002-submission-zip.md).

## Explain it (defense prep)
- **What:** a `dist` target that copies the deliverables into `build/Nova-Phase1/` and zips them.
- **Why:** one command gives a repeatable hand-in; including `generated/` removes the risk that the grader can't run flex/bison (the course hints assume old GnuWin32 tools).
- **Likely TA question:** *Can I build it on Windows?* Yes: `g++ -std=c++17 -Igenerated -Isrc -o nova generated/parser.tab.cpp generated/lex.yy.cpp src/main.cpp`, or regenerate with flex/bison and the Makefile.
