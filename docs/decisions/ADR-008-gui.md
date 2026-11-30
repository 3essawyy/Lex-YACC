# ADR-008: GUI in Python Tkinter, running the real compiler

- **Status:** Accepted (chosen by Claude while the user was away)
- **Date:** 2026-11-30
- **Related:** REQ-15, T-012

## Decision
`gui/nova_gui.py`, one file, standard library only. It runs the compiler as a process (source on stdin) and parses its text output into tables. On Windows it uses `nova.exe` if present, otherwise `./nova` through WSL.

## Consequences
No install step and no second implementation of the compiler. The GUI depends on the printed format of the symbol table and quadruples: change `symtab.cpp` / `quads.cpp` output and the GUI patterns together.

## Alternatives considered
Qt or a web page (extra dependencies to install on the grading machine).
