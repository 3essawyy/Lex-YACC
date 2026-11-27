# ADR-004: Phase 2 builds a syntax tree (AST); Phase 1 only types the tokens

- **Status:** Accepted
- **Date:** 2026-11-27
- **Related:** REQ-12, REQ-13, REQ-20 … REQ-27, T-005

## Context
Phase 2 needs a symbol table, semantic checks and quadruples. Some checks need the whole program (unused variables, methods called before their declaration in a class, functions defined after use as in test6).

## Decision
- Phase 2: parser actions build an AST; separate passes walk it for the symbol table + semantic checks and for quadruple generation.
- Phase 1 prep only: `%union` with token values (int, float, char, string/identifier name) and `%token <field>` types. **No `%type` on nonterminals and no AST classes yet** (bison would warn about unset `$$` on every rule).

## Consequences
Phase 1 stays small; Phase 2 adds `%type <node>` and actions without restructuring the grammar.

## Alternatives considered
One-pass quadruple generation in grammar actions (course style; backpatching and forward references get messy); deciding later (risk of rewriting actions).
