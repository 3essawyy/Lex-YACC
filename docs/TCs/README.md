# Test cases

Each TC is a file in [`tests/`](../../tests/). Phase 1 expectation = **parses** (exit 0) or **syntax error at line N**. Phase 2 adds expected quadruples / semantic errors.

| ID | File | Covers | Phase 1 expected | Status |
|---|---|---|---|---|
| TC-001 | `tests/ta/test1.txt` | loops, switch, all compound ops, ++/-- | parses | — |
| TC-002 | `tests/ta/test2.txt` | operators on all types, multi-declarators | parses | — |
| TC-003 | `tests/ta/test3.txt` | default params, nested scopes | parses | — |
| TC-004 | `tests/ta/test4.txt` | decl after statements, shadowing | parses | — |
| TC-005 | `tests/ta/test5.txt` | top-level statements, `x++ + 3` | parses | — |
| TC-006 | `tests/ta/test6.txt` | comment, func after top-level stmts | parses | — |

Template for new rows: ID · file · what it covers · expected · status (pass/fail/—).
