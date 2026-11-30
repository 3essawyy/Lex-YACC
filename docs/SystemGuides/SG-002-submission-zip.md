# SG-002: Building the submission zip

## Build
Inside WSL, from the repo root:
```sh
python tools/make_report.py   # on Windows, only if the report .md changed
make dist                     # -> dist/Nova-Phase2.zip
```
Phase 1 is the git tag `phase1`; to rebuild its zip: `git checkout phase1 && make dist && git checkout main`.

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
