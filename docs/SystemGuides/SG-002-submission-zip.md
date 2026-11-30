# SG-002: Building the submission zip

## Build
Inside WSL, from the repo root:
```sh
python tools/make_report.py   # on Windows, only if the report .md changed
make dist                     # -> dist/Nova-Phase2.zip
```
Phase 1 is the branch `phase1-submission` (from checkpoint commit `bf5417b`, finalized in S004; tagged `phase1-submitted`), checked out in the worktree `../Lex-YACC-phase1`. Build its zip there, never in the main folder: the Phase 1 Makefile deletes its whole `dist/` folder.
```sh
cd ../Lex-YACC-phase1            # recreate if missing: git worktree add ../Lex-YACC-phase1 phase1-submission
make dist                        # -> ../Lex-YACC-phase1/dist/Nova-Phase1.zip
# after handing it in:
git tag -a phase1-submitted -m "Phase 1 as handed in" && git push origin phase1-submitted
```
Never run `git checkout phase1` followed by `make dist` or `make clean` in the main folder.

## What goes in

| Path in zip | From | Why |
|---|---|---|
| `src/` | `src/` | compiler sources |
| `generated/` | `build/` | bison/flex output, so the grader can build with only g++ |
| `Nova-Report.docx` | `docs/reports/` | the required document |
| `gui/`, `tools/quadvm.py` | same | GUI; the test runner needs the VM |
| `Makefile`, `README.md`, `LANGUAGE.md`, `architecture.png` | root and `docs/` | build and run instructions, language spec. `make dist` removes the README's teammates section (between the `team-start`/`team-end` markers) |
| `tests/` | `tests/` | sample programs |

## Before handing in
1. Team names/IDs are in `README.md` and `docs/reports/Nova-Report.md` (done in S004). After editing the report .md, rebuild the docx and commit.
2. `make clean && make dist`.
3. Unzip somewhere new and check: `make && make test`, and the g++-only command from the README.
4. Rename the zip if the course asks for a naming pattern.
5. Tag the submitted commit: `git tag -a phase2 -m "Phase 2" && git push origin phase2`.
