# Requirements (from the brief)

Source: [CMPN403 - Project Document.pdf](CMPN403%20-%20Project%20Document.pdf). Phase = when it is delivered.

## Language constructs (REQ-01 … REQ-09), Phase 1 (syntax) / Phase 2 (semantics, quads)
| ID | Requirement |
|---|---|
| REQ-01 | Variable and constant declarations |
| REQ-02 | Mathematical and logical expressions |
| REQ-03 | Assignment statements |
| REQ-04 | if-then-else, while, repeat-until, for, switch |
| REQ-05 | Block structure: nested scopes, variables declared at the beginning of blocks |
| REQ-06 | Functions |
| REQ-07 | Classes: declaration with a name, data members, member functions (methods) |
| REQ-08 | Objects: declaration + instantiation, attribute access/modify with `.`, method calls through objects |
| REQ-09 | [Optional, bonus] Constructors |

## Implementation
| ID | Requirement | Phase |
|---|---|---|
| REQ-10 | Lexical analyzer in Lex (flex) | 1 |
| REQ-11 | Parser in YACC (bison) | 1 |
| REQ-12 | Extensible symbol table: variables, constants, functions, classes, attributes, methods, objects + scope info | 2 |
| REQ-13 | Action rules producing quadruples | 2 |
| REQ-14 | Proper syntax error handler | 2 |
| REQ-15 | [Optional, bonus] Simple GUI | 2 |

## Semantic checks (Phase 2)
| ID | Check |
|---|---|
| REQ-20 | Multiple declarations of the same variable |
| REQ-21 | Improper usage of variables regarding their type |
| REQ-22 | Used before initialized; unused variables |
| REQ-23 | Duplicate class declarations in the same scope |
| REQ-24 | Undeclared classes and objects |
| REQ-25 | Undeclared attributes or methods |
| REQ-26 | Type compatibility when assigning to object attributes |
| REQ-27 | Number and types of arguments in method calls |
| REQ-28 | [Optional, bonus] Type-conversion quadruples (e.g. int → real) |
| REQ-29 | [Bonus] Any extra semantic checks |

## Program behaviour and deliverables
| ID | Requirement |
|---|---|
| REQ-30 | Takes a source file; outputs quadruples, syntax errors, semantic errors, symbol table |
| REQ-31 | Source code of the project |
| REQ-32 | Document: overview, tools, token list, quadruple list, class/object syntax, class tokens + class quadruples |

## Grading (brief "Evaluation Criteria")
Correct quadruples · syntax + semantic error handling · teamwork + documentation · classes/objects (attributes, methods, member access) · class-related semantic errors.
