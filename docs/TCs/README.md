# Test cases

Each TC is a file in [`tests/`](../../tests/). Run them all with `make test`. Valid and TA files must compile; invalid files state the expected error lines on line 1; semantic files mark each expected error or warning on its line; run files have a `.out` file their executed quadruples must print.

Our own samples, organised by requirement, are the main suite. The TA discussion tests are an extra sanity check, not the spec.

## Own valid samples (`tests/valid/`)

| ID | File | Covers | Expected | Status |
|---|---|---|---|---|
| TC-001 | `01_declarations.nv` | REQ-01: all types, literals, multi-declarators, const | compiles | pass |
| TC-002 | `02_expressions.nv` | REQ-02/03: every operator, precedence, assignment chains, ++/-- | compiles | pass |
| TC-003 | `03_control_flow.nv` | REQ-04: if/else-if/dangling else, while, do-while, repeat, for variants, switch both styles | compiles | pass |
| TC-004 | `04_scopes.nv` | REQ-05: nested blocks, shadowing, late declarations | compiles | pass |
| TC-005 | `05_functions.nv` | REQ-06: return types, default params, recursion, print | compiles | pass |
| TC-006 | `06_classes.nv` | REQ-07/08/09: fields, methods, ctors, this, access sections + modifiers, inheritance, new, chained member access | compiles | pass |
| TC-007 | `07_full_program.nv` | everything together (inventory program) | compiles | pass |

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

| TC-030 | `11_many_errors.nv` | recovery: several syntax errors in one run | lines 3, 5, 7, 10 | pass |

## Semantic samples (`tests/semantic/`)

| ID | File | Covers | Status |
|---|---|---|---|
| TC-040 | `01_redeclaration.nv` | REQ-20 | pass |
| TC-041 | `02_types.nv` | REQ-21 | pass |
| TC-042 | `03_initialization.nv` | REQ-22 | pass |
| TC-043 | `04_classes.nv` | REQ-23 … REQ-26 | pass |
| TC-044 | `05_arguments.nv` | REQ-27 | pass |
| TC-045 | `06_extra_checks.nv` | REQ-29 | pass |

## Execution samples (`tests/run/`)

| ID | File | Covers | Status |
|---|---|---|---|
| TC-050 | `01_arithmetic.nv` | operators, conversions, ++/--, compound assignment | pass |
| TC-051 | `02_control_flow.nv` | loops, switch fall-through, short circuit | pass |
| TC-052 | `03_functions.nv` | recursion, defaults, evaluation order, shadowing | pass |
| TC-053 | `04_classes.nv` | constructors, inheritance, dynamic dispatch, object graphs | pass |

## TA discussion tests (`tests/ta/`, sanity check)

| ID | File | Covers | Expected | Status |
|---|---|---|---|---|
| TC-101 | `test1.txt` | loops, switch, all compound ops, ++/-- | compiles | pass |
| TC-102 | `test2.txt` | operators on all types, multi-declarators | compiles | pass |
| TC-103 | `test3.txt` | default params, nested scopes | compiles | pass |
| TC-104 | `test4.txt` | decl after statements, shadowing | compiles | pass |
| TC-105 | `test5.txt` | top-level statements, `x++ + 3` | compiles | pass |
| TC-106 | `test6.txt` | comment, func after top-level stmts | semantic error line 7 (`y` never initialized) | pass |

Last full run: 2026-11-30, 34/34 (WSL g++ 13.3 and Windows g++ 14.2). Also: `tools/difftest.py` (random programs vs g++) and `tools/fuzz.py` (damaged input, sanitizers).
