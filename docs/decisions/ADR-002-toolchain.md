# ADR-002: Toolchain: WSL flex + bison, compiled as C++

- **Status:** Accepted
- **Date:** 2026-11-27
- **Related:** REQ-10, REQ-11, T-002

## Context
The course hints use GnuWin32 flex 2.5.4 / bison 2.4 + gcc on Windows (old versions, break on paths with spaces). The dev machine has Windows gcc 14 and WSL Ubuntu with gcc + make; no flex/bison. Phase 2 needs strings, lists and maps (symbol table, quadruples).

## Decision
- Build in **WSL Ubuntu** with GNU flex, bison (3.x), g++ and make.
- Classic yacc-style grammar (`bison -d -y` compatible, `%union`) and a **C scanner** (`%option noyywrap yylineno`), both **compiled with g++**, so Phase 2 code can use `std::string`, `std::vector`, `std::unordered_map`. No `%option c++` (different FlexLexer API) and no bison C++ skeleton.
- Makefile with **relative paths only** (project path contains spaces).

## Consequences
Teammates on Windows need WSL (or any Linux) to regenerate the scanner/parser. Fallback: the submission zip ships the generated sources in `generated/`, which build with plain g++ on Windows (checked with g++ 14.2, T-005/T-006). Minimum versions: bison ≥ 3.6 (`parse.error detailed`, `%empty`, `%precedence`); not buildable with the course's GnuWin32 bison 2.4. Bison 3.8 gives `-Wcounterexamples` for debugging conflicts. Grader instructions in the README must say which versions we used.

## Alternatives considered
GnuWin32 (old, path issues); WinFlexBison + PowerShell script (no make); plain C (Phase 2 would need hand-written hash tables).
