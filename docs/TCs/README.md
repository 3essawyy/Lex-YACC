# Test cases

Each TC is a file in [`tests/`](../../tests/). Phase 1 expectation = **parses** (exit 0) or **error at line N** (exit 1); each invalid file states its expected error on line 1. Phase 2 adds expected quadruples / semantic errors.

Our own samples, organised by requirement, are the main suite. The TA discussion tests are an extra sanity check, not the spec.

## Own valid samples (`tests/valid/`)

| ID | File | Covers | Expected | Status |
|---|---|---|---|---|
| TC-001 | `01_declarations.nv` | REQ-01: all types, literals, multi-declarators, const | parses | pass |
| TC-002 | `02_expressions.nv` | REQ-02/03: every operator, precedence, assignment chains, ++/-- | parses | pass |
| TC-003 | `03_control_flow.nv` | REQ-04: if/else-if/dangling else, while, do-while, repeat, for variants, switch both styles | parses | pass |
| TC-004 | `04_scopes.nv` | REQ-05: nested blocks, shadowing, late declarations | parses | pass |
| TC-005 | `05_functions.nv` | REQ-06: return types, default params, recursion, print | parses | pass |
| TC-006 | `06_classes.nv` | REQ-07/08/09: fields, methods, ctors, this, access sections + modifiers, inheritance, new, chained member access | parses | pass |
| TC-007 | `07_full_program.nv` | everything together (inventory program) | parses | pass |

## Own invalid samples (`tests/invalid/`)

| ID | File | Error | Expected | Status |
|---|---|---|---|---|
| TC-020 | `01_missing_semicolon.nv` | missing ';' | line 4 | pass |
| TC-021 | `02_bad_expression.nv` | missing operand | line 3 | pass |
| TC-022 | `03_unknown_character.nv` | '@' lexical error | line 3 | pass |
| TC-023 | `04_unterminated_comment.nv` | unterminated /* | line 3 | pass |
| TC-024 | `05_unterminated_string.nv` | unterminated string | line 2 | pass |
| TC-025 | `06_missing_brace.nv` | unclosed function body | end of input | pass |
| TC-026 | `07_class_without_name.nv` | class without name | line 2 | pass |
| TC-027 | `08_bad_member_access.nv` | '.' without member | line 7 | pass |
| TC-028 | `09_new_without_parens.nv` | new P without () | line 3 | pass |
| TC-029 | `10_else_without_if.nv` | else without if | line 3 | pass |

## TA discussion tests (`tests/ta/`, sanity check)

| ID | File | Covers | Expected | Status |
|---|---|---|---|---|
| TC-101 | `test1.txt` | loops, switch, all compound ops, ++/-- | parses | pass |
| TC-102 | `test2.txt` | operators on all types, multi-declarators | parses | pass |
| TC-103 | `test3.txt` | default params, nested scopes | parses | pass |
| TC-104 | `test4.txt` | decl after statements, shadowing | parses | pass |
| TC-105 | `test5.txt` | top-level statements, `x++ + 3` | parses | pass |
| TC-106 | `test6.txt` | comment, func after top-level stmts | parses | pass |

Last full run: 2026-11-27, real `src/` build (flex 2.6.4, bison 3.8.2, g++ 13.3). Run by hand: `for f in tests/*/*; do ./nova $f; done`.
