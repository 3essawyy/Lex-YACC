# Guides

## Setup and build (WSL Ubuntu)

### Versions we use
| Tool | Version | Why it matters |
|---|---|---|
| flex | 2.6.4 | scanner generator |
| bison | 3.8.2 | parser generator (`%empty`, `-Wcounterexamples`) |
| g++ | 13.3.0 (Ubuntu 24.04) | compiles the generated C as C++17 |
| GNU make | 4.3 | needs ≥ 4.3 for the grouped target `&:` in the Makefile |

### One-time setup
From Windows (PowerShell, or `!` in the Claude prompt). `-u root` avoids needing your sudo password:
```sh
wsl -u root sh -c "apt-get update && apt-get install -y flex bison g++ make"
```
Forgot the WSL password? `wsl -u root passwd <user>` (`wsl whoami` shows the user).

### Build and run
Inside WSL, from the repo root (the Windows drive is under `/mnt/e/...`; quote the path, it has spaces):
```sh
cd "/mnt/e/3 Joe/2_Gam3a/Term 9/CMPS403 - Compilers and Languages/Project/Lex-YACC"
make                          # -> ./nova
./nova tests/ta/test1.txt     # or: ./nova < file, or: make run F=file
make clean
```
From Windows without entering WSL: `wsl make` / `wsl ./nova tests/ta/test1.txt` in the repo folder.

Output: `parsed OK` (exit 0) or `line N: syntax error ...` (exit 1).

### What the Makefile does
1. `bison -d` turns `src/parser.y` into `build/parser.tab.cpp` + `build/parser.tab.hpp` (token codes + `yylval` type).
2. `flex` turns `src/lexer.l` into `build/lex.yy.cpp` (it includes `parser.tab.hpp`).
3. `g++` compiles both generated files plus `src/*.cpp` into `./nova`.

### Debugging grammar conflicts
`%expect 0` makes any conflict fail the build. To see why:
```sh
bison -Wcounterexamples -o /tmp/p.cpp src/parser.y     # example input for each conflict
bison -v -o /tmp/p.cpp src/parser.y                     # full automaton in /tmp/p.output
```

## Building the submission zip

### Build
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

### What goes in

| Path in zip | From | Why |
|---|---|---|
| `src/` | `src/` | compiler sources |
| `generated/` | `build/` | bison/flex output, so the grader can build with only g++ |
| `Nova-Report.docx` | `docs/Report.docx` | the required document |
| `gui/`, `tools/quadvm.py` | same | GUI; the test runner needs the VM |
| `Makefile`, `README.md`, `LANGUAGE.md`, `architecture.png` | root and `docs/ws/design/` | build and run instructions, language spec. `make dist` removes the README's teammates section (between the `team-start`/`team-end` markers) |
| `tests/` | `tests/` | sample programs |

### Before handing in
1. Team names/IDs are in `README.md` and `docs/ws/report/Nova-Report.md` (done in S004). After editing the report .md, rebuild the docx and commit.
2. `make clean && make dist`.
3. Unzip somewhere new and check: `make && make test`, and the g++-only command from the README.
4. Rename the zip if the course asks for a naming pattern.
5. Tag the submitted commit: `git tag -a phase2 -m "Phase 2" && git push origin phase2`.

## Test cases

Each TC is a file in [`tests/`](../../tests/). Run them all with `make test`. Valid and TA files must compile; invalid files state the expected error lines on line 1; semantic files mark each expected error or warning on its line; run files have a `.out` file their executed quadruples must print.

Our own samples, organised by requirement, are the main suite. The TA discussion tests are an extra sanity check, not the spec.

### Own valid samples (`tests/valid/`)

| ID | File | Covers | Expected | Status |
|---|---|---|---|---|
| TC-001 | `01_declarations.nv` | REQ-01: all types, literals, multi-declarators, const | compiles | pass |
| TC-002 | `02_expressions.nv` | REQ-02/03: every operator, precedence, assignment chains, ++/-- | compiles | pass |
| TC-003 | `03_control_flow.nv` | REQ-04: if/else-if/dangling else, while, do-while, repeat, for variants, switch both styles | compiles | pass |
| TC-004 | `04_scopes.nv` | REQ-05: nested blocks, shadowing, late declarations | compiles | pass |
| TC-005 | `05_functions.nv` | REQ-06: return types, default params, recursion, print | compiles | pass |
| TC-006 | `06_classes.nv` | REQ-07/08/09: fields, methods, ctors, this, access sections + modifiers, inheritance, new, chained member access | compiles | pass |
| TC-007 | `07_full_program.nv` | everything together (inventory program) | compiles | pass |

### Own invalid samples (`tests/invalid/`)

| ID | File | Error | Expected | Status |
|---|---|---|---|---|
| TC-020 | `01_missing_semicolon.nv` | missing ';' | line 4 | pass |
| TC-021 | `02_bad_expression.nv` | missing operand | line 3 | pass |
| TC-022 | `03_unknown_character.nv` | '@' lexical error | line 3 | pass |
| TC-023 | `04_unterminated_comment.nv` | unterminated /* | line 3 | pass |
| TC-024 | `05_unterminated_string.nv` | unterminated string | line 2 | pass |
| TC-025 | `06_missing_brace.nv` | unclosed function body | end of input | pass |
| TC-026 | `07_class_without_name.nv` | class without name | line 2 | pass |
| TC-027 | `08_bad_member_access.nv` | '.' without member | line 7 | pass |
| TC-028 | `09_new_without_parens.nv` | new P without () | line 3 | pass |
| TC-029 | `10_else_without_if.nv` | else without if | line 3 | pass |

| TC-030 | `11_many_errors.nv` | recovery: several syntax errors in one run | lines 3, 5, 7, 10 | pass |

### Semantic samples (`tests/semantic/`)

| ID | File | Covers | Status |
|---|---|---|---|
| TC-040 | `01_redeclaration.nv` | REQ-20 | pass |
| TC-041 | `02_types.nv` | REQ-21 | pass |
| TC-042 | `03_initialization.nv` | REQ-22 | pass |
| TC-043 | `04_classes.nv` | REQ-23 … REQ-26 | pass |
| TC-044 | `05_arguments.nv` | REQ-27 | pass |
| TC-045 | `06_extra_checks.nv` | REQ-29 | pass |

### Execution samples (`tests/run/`)

| ID | File | Covers | Status |
|---|---|---|---|
| TC-050 | `01_arithmetic.nv` | operators, conversions, ++/--, compound assignment | pass |
| TC-051 | `02_control_flow.nv` | loops, switch fall-through, short circuit | pass |
| TC-052 | `03_functions.nv` | recursion, defaults, evaluation order, shadowing | pass |
| TC-053 | `04_classes.nv` | constructors, inheritance, dynamic dispatch, object graphs | pass |

### TA discussion tests (`tests/ta/`, sanity check)

| ID | File | Covers | Expected | Status |
|---|---|---|---|---|
| TC-101 | `test1.txt` | loops, switch, all compound ops, ++/-- | compiles | pass |
| TC-102 | `test2.txt` | operators on all types, multi-declarators | compiles | pass |
| TC-103 | `test3.txt` | default params, nested scopes | compiles | pass |
| TC-104 | `test4.txt` | decl after statements, shadowing | compiles | pass |
| TC-105 | `test5.txt` | top-level statements, `x++ + 3` | compiles | pass |
| TC-106 | `test6.txt` | comment, func after top-level stmts | semantic error line 7 (`y` never initialized) | pass |

Last full run: 2026-12-21, 36/36 (WSL g++ 13.3 and Windows g++ 14.2). Also: `tools/difftest.py` (random programs vs g++) and `tools/fuzz.py` (damaged input, sanitizers).
