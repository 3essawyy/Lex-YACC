# Guides

## Setup and build (WSL Ubuntu)

flex 2.6.4, bison 3.8.2, g++ 13.3, make 4.3 (the Makefile's `&:` needs ≥ 4.3). Install once:
```sh
wsl -u root sh -c "apt-get update && apt-get install -y flex bison g++ make"
```
Forgot the WSL password: `wsl -u root passwd <user>`.

From the repo root:
```sh
wsl make                          # -> ./nova ; also: make test, make clean, make run F=file
wsl ./nova tests/ta/test1.txt
```
`bison -d` and `flex` write to `build/`, then g++ compiles them with `src/*.cpp`. To debug a conflict: `bison -Wcounterexamples -o /tmp/p.cpp src/parser.y` (`-v` for the full automaton).

## Submission zip

```sh
python tools/make_report.py   # Windows; only if the report .md changed
make dist                     # WSL -> dist/Nova-Phase2.zip
```
It holds `src/`, `generated/` (for a g++-only build), `tests/` (without `ta/`, so 31 files), `gui/`, `tools/` (`quadvm.py`, `difftest.py`, `fuzz.py`), `Makefile` and `Nova-Report.docx` (from `docs/Report.docx`). No `README.md`: the build commands are at the top of the `Makefile`. `make dist` fails if an internal reference (ADR, `docs/` path, README) is left.

Before handing in:
1. Check team names and IDs in the report.
2. `make clean && make dist`.
3. Unzip elsewhere and run `make && make test` and the g++-only command at the top of the Makefile.
4. Rename the zip if the course asks.
5. `git tag -a phase2 -m "Phase 2" && git push origin phase2`.

**Phase 1** lives on branch `phase1-submission`, worktree `../Lex-YACC-phase1` (recreate: `git worktree add ../Lex-YACC-phase1 phase1-submission`). Run `make dist` only there: its Makefile wipes `dist/`. Never `git checkout phase1` in the main folder and build. After hand-in, tag `phase1-submitted` (done).

## Test cases

`make test` runs everything in `tests/`. The TA tests are a sanity check, not the spec.

| IDs | Folder | Passes when |
|---|---|---|
| TC-001…007 | `valid/` (by REQ group) | compiles |
| TC-020…033 | `invalid/` | errors on the lines named on line 1 |
| TC-040…045 | `semantic/` (REQ-20…29) | each marked error or warning appears on its line |
| TC-050…053 | `run/` | executed quads print the `.out` file |
| TC-101…106 | `ta/` | compiles; `test6` fails on line 7 |

Also `tools/difftest.py` (random programs vs g++) and `tools/fuzz.py` (damaged input, sanitizers). Last full run 2026-12-22: 37/37.
