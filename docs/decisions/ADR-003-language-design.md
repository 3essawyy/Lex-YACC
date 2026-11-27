# ADR-003: Language design: Nova, a C/C++-style language

- **Status:** Accepted
- **Date:** 2026-11-27
- **Related:** REQ-01 … REQ-09, T-003

## Context
The brief allows any language design. The TA discussion tests (SP26) are all C-style; failing a basic test costs marks ([TA-notes](../RefrenceDocs/TA-notes.md)).

## Decision
Nova (`.nv`, any extension accepted) is C/C++-style so the TA tests parse unchanged:
- Types `int float bool char string void` + class names; `const` declarations; multi-declarators.
- Declarations allowed **anywhere** in a block (test4), not only at the start; top level is a free mix of globals, functions, classes and statements (test5/6).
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
