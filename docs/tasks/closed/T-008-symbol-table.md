# T-008: Symbol table

- **Status:** Done
- **Phase:** P2
- **Requirements:** REQ-12
- **Depends on:** T-007
- **TCs / ADRs:** TC-040, TC-043 / ADR-006

## Goal
An extensible table of every name with its scope.

## Acceptance criteria
- [x] variables, constants, parameters, objects, functions, classes, attributes, methods, constructors
- [x] printed with scope information

## Explain it (defense prep)
- **What:** `src/symtab.*`: a tree of `Scope`s, each a map from name to `Symbol`; `ClassInfo` links a class to its base and member scope.
- **Why this design:** Scopes are kept after closing so the whole table can be printed. New kinds or columns are one enum value or field.
- **How it works:** `open`/`close` follow blocks. Lookup walks `parent` pointers; in a class scope it also searches base classes. A shadowing variable gets the quad name `x#2`.
- **Likely TA questions + answers:**
  - *How is shadowing handled?* The inner scope has its own entry; lookup finds the nearest one first.
  - *Why can't the same name appear twice?* `declare` fails if the current scope already has it.
  - *How are inherited members found?* `findMember` follows the base-class chain.
