# ADR-007: Quadruple format and how it is verified

- **Status:** Accepted (chosen by Claude while the user was away; check against the intermediate-code lecture when it is given)
- **Date:** 2026-11-30
- **Related:** REQ-13, REQ-28, REQ-30, T-010, T-011

## Context
The brief shows quadruples such as `JMP L` and `NEG V1, V2`. No intermediate-code lecture had been released (latest: Lec06).

## Decision
- Four fields `Op, Arg1, Arg2, Result`; `-` marks an unused field. The result is always last.
- Temporaries are `$t1, $t2, …`; `$` cannot occur in a Nova name. A second variable with the same name is `x#2`.
- Control flow uses `LABEL`, `JMP`, `JZ`, `JNZ`. `&&` and `||` short-circuit with jumps.
- Conversions are explicit: `ITOF`, `CTOI`, `CTOF`, `ITOC`.
- Calls: `PARAM` for each argument (after all arguments are evaluated), then `CALL`, `CALLM` or `CTOR`; omitted arguments are filled in from the defaults at the call site.
- Objects: `CLASS`/`FIELD`/`ENDCLASS` describe layouts; `NEW`, `INIT`, `CTOR`, `GETF`, `SETF`, `CALLM` operate on them.
- Order: class descriptions, top-level statements, `HALT`, then function and method bodies.
- Operands are evaluated left to right.

The full list is in the [report](../reports/Nova-Report.md).

**Verification:** `tools/quadvm.py` executes the quadruples. `tests/run/` compares printed output with expected files, and `tools/difftest.py` compares random programs against the same program compiled by g++.

## Consequences
Generation runs on the checked syntax tree (ADR-004), so there is no backpatching: labels are allocated before the code they mark.

## Alternatives considered
Generating inside grammar actions with backpatching (harder with forward references); jump targets as quad numbers instead of labels (less readable, brief uses labels).
