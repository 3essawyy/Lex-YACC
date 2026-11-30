# SG-002: Building the submission zip

## Build
Inside WSL, from the repo root:
```sh
python tools/make_report.py   # on Windows, only if the report .md changed
make dist                     # -> dist/Nova-Phase2.zip
```
Phase 1 is the git tag `phase1`. Build its zip in a **separate worktree**: the old Makefile there deletes its whole `dist/` folder, which must not be the one holding the Phase 2 zip.
```sh
git worktree add -b phase1-submission ../Lex-YACC-phase1 phase1
cd ../Lex-YACC-phase1
# fill in the "Team:" line of README.md, then:
git commit -am "Phase 1: team names"
make dist                       # -> ../Lex-YACC-phase1/dist/Nova-Phase1.zip
git tag -a phase1-submitted -m "Phase 1 as handed in"    # leave the phase1 tag where it is
```
Never run `git checkout phase1` followed by `make dist` or `make clean` in the main folder.

## What goes in

| Path in zip | From | Why |
|---|---|---|
| `src/` | `src/` | compiler sources |
| `generated/` | `build/` | bison/flex output, so the grader can build with only g++ |
| `Nova-Report.docx` | `docs/reports/` | the required document |
| `gui/`, `tools/quadvm.py` | same | GUI; the test runner needs the VM |
| `Makefile`, `README.md`, `LANGUAGE.md`, `architecture.png` | root and `docs/` | build and run instructions, language spec |
| `tests/` | `tests/` | sample programs |

## Before handing in
1. Fill in team names/IDs in `README.md` and `docs/reports/Nova-Report.md`, rebuild the report, commit.
2. `make clean && make dist`.
3. Unzip somewhere new and check: `make && make test`, and the g++-only command from the README.
4. Rename the zip if the course asks for a naming pattern.
5. Tag the submitted commit: `git tag -a phase2 -m "Phase 2" && git push origin phase2`.
