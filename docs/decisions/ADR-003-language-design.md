# ADR-003: Language design: Nova, a C/C++-style language

- **Status:** Accepted
- **Date:** 2026-11-27
- **Related:** REQ-01 … REQ-09, T-003

## Context
The brief allows any language design and lists the required constructs (REQ-01 … REQ-09). C/C++ syntax is familiar to the team and the TA, and has a well-known LALR(1) grammar. The SP26 TA discussion tests ([TA-notes](../RefrenceDocs/TA-notes.md)) are C-style too; they are a sanity check, not the spec.

## Decision
Nova (`.nv`, any extension accepted) is C/C++-style:
- Types `int float bool char string void` + class names; `const` declarations; multi-declarators.
- Declarations allowed **anywhere** in a block (C++ style, a superset of REQ-05); top level is a free mix of globals, functions, classes and statements (script-like; no required `main`).
- if/else, while, do-while, for (decl init allowed), repeat-until, switch (case bodies braced or not), break, continue, return (with or without value), `print(...)`.
- Full C operator set incl. compound assignment, `++/--`, bitwise, shifts. **No** ternary `?:`, **no** arrays.
- Functions with default parameters.
- Classes: fields, methods, `this`, `public`/`private`, single inheritance `class B : A`, objects via `Point p;` or `Point p = new Point(args);` (constructor bonus), dot access and method calls.
- Comments `//` and `/* */`.

Full grammar: [HLD.md](../architecture/HLD.md).

## Consequences
Wide syntax surface, but C grammars are well known and LALR(1)-clean. `this`, access modifiers and inheritance give extra Phase 2 semantic checks (bonus, REQ-29).

## Alternatives considered
C-like with own keywords (`var`, `func`) or Pascal-like (TA tests would not run).
