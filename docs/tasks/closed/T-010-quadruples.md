# T-010: Quadruple generation

- **Status:** Done
- **Phase:** P2
- **Requirements:** REQ-13, REQ-28, REQ-30
- **Depends on:** T-009
- **TCs / ADRs:** TC-050 … TC-053 / ADR-007

## Goal
Quadruples for the whole language, including objects.

## Acceptance criteria
- [x] executed quadruples print the expected output
- [x] same output as g++ on random programs

## Explain it (defense prep)
- **What:** `src/quads.cpp` walks the checked tree; `src/main.cpp` prints the sections.
- **Why this design:** Generating after checking means types are known and no backpatching is needed.
- **How it works:** Each expression returns the place of its value. Control flow uses labels. `value()` adds `ITOF`/`CTOI`/`CTOF` from `castTo`. `protect()` copies a variable to a temporary when later code could change it (`x + x++`).
- **Likely TA questions + answers:**
  - *How is `switch` translated?* All comparisons first, then the bodies in order, so fall-through works.
  - *How is `&&` short-circuited?* Assign the left value, jump over the right side if it is false.
  - *How are default arguments passed?* The caller emits the constant as an extra `PARAM`.
  - *How is a method call different?* `CALLM obj m/n`: the object supplies `this` and its class picks the body.
