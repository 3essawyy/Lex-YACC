# T-009: Semantic analyzer

- **Status:** Done
- **Phase:** P2
- **Requirements:** REQ-20 … REQ-29
- **Depends on:** T-008
- **TCs / ADRs:** TC-040 … TC-045 / ADR-006

## Goal
All checks of the brief plus extras, with conversion annotations.

## Acceptance criteria
- [x] each REQ has a marked test line in `tests/semantic/`
- [x] no false errors on `tests/valid/`

## Explain it (defense prep)
- **What:** `src/semantic.cpp`.
- **Why this design:** Two passes: classes and functions first (so order does not matter for them), then bodies in source order. An `<error>` type stops one mistake from causing many messages.
- **How it works:** `expression()` returns a type; `convertible()` allows widening and records `castTo` for the quads. Initialization is a flow analysis: a set of definitely and possibly assigned variables, intersected where paths join.
- **Likely TA questions + answers:**
  - *Definitely vs possibly assigned?* On every path vs on some path: error vs warning.
  - *How is `if/else` merged?* Definite = intersection of both branches, possible = union.
  - *How do you check method arguments?* Count between required and total parameters, then each type must be convertible.
  - *What is name equivalence here?* Two class types are the same only if they have the same name; a subclass converts to its base.
