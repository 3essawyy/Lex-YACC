# ADR-005: Grammar must have zero conflicts

- **Status:** Accepted
- **Date:** 2026-11-27
- **Related:** REQ-11, T-005

## Context
Silent shift/reduce conflicts make the parser behave differently from the spec and are hard to explain at the defense.

## Decision
`%expect 0` in `parser.y`, so any conflict fails the build. Dangling-else is resolved with precedence (`%nonassoc IFX` / `%nonassoc ELSE`, as in the course calc3 example); operators via `%left/%right` precedence. Class names are plain `ID` in the type rule (`ID ID ;` vs an ID-led expression is resolvable with one token of lookahead), so no lexer feedback hack is needed.

## Consequences
Every grammar change is checked at build time. Debug with `bison -Wcounterexamples`.
