# Nova: high-level design

> Draft. Filled in by T-003 (tokens + grammar). Decisions behind it: [ADR-003](../decisions/ADR-003-language-design.md), [ADR-004](../decisions/ADR-004-ast-for-phase2.md), [ADR-005](../decisions/ADR-005-zero-conflicts.md).

## 1. Pipeline
```mermaid
flowchart LR
  SRC[source .nv] --> LEX[lexer.l<br/>flex] --> PAR[parser.y<br/>bison] --> OUT[Phase 1: OK / syntax error]
  PAR -. Phase 2 .-> AST[AST] --> SEM[symbol table +<br/>semantic checks] --> Q[quadruples]
```

## 2. Tokens
TBD (T-003)

## 3. Grammar
TBD (T-003)
