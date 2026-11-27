# SG-001: Setup and build (WSL Ubuntu)

## Versions we use
| Tool | Version | Why it matters |
|---|---|---|
| flex | 2.6.4 | scanner generator |
| bison | 3.8.2 | parser generator (`%empty`, `-Wcounterexamples`) |
| g++ | 13.3.0 (Ubuntu 24.04) | compiles the generated C as C++17 |
| GNU make | 4.3 | needs ≥ 4.3 for the grouped target `&:` in the Makefile |

## One-time setup
From Windows (PowerShell, or `!` in the Claude prompt). `-u root` avoids needing your sudo password:
```sh
wsl -u root sh -c "apt-get update && apt-get install -y flex bison g++ make"
```
Forgot the WSL password? `wsl -u root passwd <user>` (`wsl whoami` shows the user).

## Build and run
Inside WSL, from the repo root (the Windows drive is under `/mnt/e/...`; quote the path, it has spaces):
```sh
cd "/mnt/e/3 Joe/2_Gam3a/Term 9/CMPS403 - Compilers and Languages/Project/Lex-YACC"
make                          # -> ./nova
./nova tests/ta/test1.txt     # or: ./nova < file, or: make run F=file
make clean
```
From Windows without entering WSL: `wsl make` / `wsl ./nova tests/ta/test1.txt` in the repo folder.

Output: `parsed OK` (exit 0) or `line N: syntax error ...` (exit 1).

## What the Makefile does
1. `bison -d` turns `src/parser.y` into `build/parser.tab.cpp` + `build/parser.tab.hpp` (token codes + `yylval` type).
2. `flex` turns `src/lexer.l` into `build/lex.yy.cpp` (it includes `parser.tab.hpp`).
3. `g++` compiles both generated files plus `src/*.cpp` into `./nova`.

## Debugging grammar conflicts
`%expect 0` makes any conflict fail the build. To see why:
```sh
bison -Wcounterexamples -o /tmp/p.cpp src/parser.y     # example input for each conflict
bison -v -o /tmp/p.cpp src/parser.y                     # full automaton in /tmp/p.output
```
