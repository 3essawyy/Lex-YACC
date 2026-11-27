# SG-002: Building the submission zip

## Build
Inside WSL, from the repo root:
```sh
make dist        # -> dist/Nova-Phase1.zip
```
On Windows the file is at `Lex-YACC\dist\Nova-Phase1.zip`.

## What goes in

| Path in zip | From | Why |
|---|---|---|
| `src/` | `src/` | the lex/yacc files and driver (the Phase 1 deliverable) |
| `generated/` | `build/` | bison/flex output, so the grader can build with only g++ |
| `Makefile`, `README.md` | repo root | build + run instructions, tool versions |
| `LANGUAGE.md` | `docs/architecture/HLD.md` | the language spec (README link rewritten to point here) |
| `tests/` | `tests/` | sample programs (valid, invalid, TA) |

`docs/` is not shipped: it's team documentation.

## Before handing in
1. Fill in the team names/IDs in `README.md` (the "Team:" line), commit and merge.
2. `make clean && make dist`.
3. Unzip somewhere new and check: `make && ./nova tests/valid/06_classes.nv`, and the g++-only command from the README.
4. Rename the zip if the course asks for a naming pattern (e.g. team number).
5. Tag the submitted commit: `git tag phase1 && git push origin phase1`.

## Phase 2
Change `DIST_NAME` in the Makefile to `Nova-Phase2` and add the report (`docs/reports/`) to the `dist` recipe.
