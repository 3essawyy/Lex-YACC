# Nova: a small C-style language with classes (flex + bison)

Course project for **CMP(N)403 Languages and Compilers** (Cairo University, Fall 2026).

Nova is a C/C++-style language: variables and constants, expressions, all C control flow plus `repeat … until`, nested scopes, functions with default parameters, and classes (fields, methods, `this`, `public`/`private`, single inheritance, `new`). Spec: [docs/architecture/HLD.md](docs/architecture/HLD.md).

| Phase | Due | Status |
|---|---|---|
| Phase 1: lexer (`.l`) + parser (`.y`) | Wed 2026-12-02 (week 11) | In progress |
| Phase 2: symbol table, quadruples, syntax error handler, semantic analyzer, document | Week 14 | Not started |

## Build and run (WSL Ubuntu)

```sh
sudo apt install -y flex bison g++ make   # once
make                                      # builds ./nova
./nova tests/ta/test1.txt                 # parse a file (or: ./nova < file)
```

## Layout

| Path | Holds |
|---|---|
| `src/` | `lexer.l`, `parser.y`, `main.cpp` |
| `tests/` | `ta/` (TA discussion tests), `valid/`, `invalid/` sample programs |
| `docs/` | Team documentation (not submitted). Start at [docs/README.md](docs/README.md) |
