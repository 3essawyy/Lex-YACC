# Test cases

Each TC is a file in [`tests/`](../../tests/). Phase 1 expectation = **parses** (exit 0) or **error at line N** (exit 1). Phase 2 adds expected quadruples / semantic errors.

Our own samples, organised by requirement, are the main suite (written in T-005). The TA discussion tests are an extra sanity check, not the spec.

## Own samples (by requirement)

| ID | File | Covers | Phase 1 expected | Status |
|---|---|---|---|---|
| TC-001 … | `tests/valid/*.nv` | one file per REQ group (decls/consts, expressions, control flow, scopes, functions, classes/objects) | parses | T-005 |
| TC-020 … | `tests/invalid/*.nv` | missing `;`, bad expression, unknown character, unterminated comment | error at the stated line | T-005 |

## TA discussion tests (sanity check)

| ID | File | Covers | Phase 1 expected | Status |
|---|---|---|---|---|
| TC-101 | `tests/ta/test1.txt` | loops, switch, all compound ops, ++/-- | parses | draft ✓ |
| TC-102 | `tests/ta/test2.txt` | operators on all types, multi-declarators | parses | draft ✓ |
| TC-103 | `tests/ta/test3.txt` | default params, nested scopes | parses | draft ✓ |
| TC-104 | `tests/ta/test4.txt` | decl after statements, shadowing | parses | draft ✓ |
| TC-105 | `tests/ta/test5.txt` | top-level statements, `x++ + 3` | parses | draft ✓ |
| TC-106 | `tests/ta/test6.txt` | comment, func after top-level stmts | parses | draft ✓ |

"draft ✓" = passed with the T-003 validation draft; re-run on the real `src/` in T-005.
