# Lex-YACC (Nova) documentation

Team-only home for everything needed to understand, continue and defend the project. **Not part of the submission** (that is built by `make dist`).

## Map

| Folder | Holds | Index |
|---|---|---|
| `architecture/` | Language spec: tokens, grammar, scoping (Phase 2: AST, symbol table, quadruples) | [HLD.md](architecture/HLD.md) |
| `modules/<name>/` | Per-component design (lexer, parser, later AST/symtab/semantic/quads) + owners | [modules/README.md](modules/README.md) |
| `decisions/` | Decision records (`ADR-NNN`) | [decisions/README.md](decisions/README.md) |
| `tasks/` | Task specs + status (`T-NNN`). **Source of truth for status** | [tasks/README.md](tasks/README.md) |
| `implementationPlans/` | Step plans for big tasks only (`PLAN-NNN`) | [implementationPlans/README.md](implementationPlans/README.md) |
| `TCs/` | Test case index (`TC-NNN`) mapping `tests/` files to requirements | [TCs/README.md](TCs/README.md) |
| `SystemGuides/` | How-to guides (`SG-NNN`): setup, build, submit | [SystemGuides/README.md](SystemGuides/README.md) |
| `RefrenceDocs/` | Project brief, requirements (`REQ-*`), TA notes, course examples | [RefrenceDocs/README.md](RefrenceDocs/README.md) |
| `reports/` | Submission documents (Phase 2 report) | [reports/README.md](reports/README.md) |
| `sessions/` | Session logs (`YYYY-MM-DD-SNNN-slug.md`) | [sessions/README.md](sessions/README.md) |

## How the pieces connect

```mermaid
flowchart LR
  REQ[REQ-*] --> T[T-NNN task]
  ADR[ADR-NNN] -. constrains .-> T
  T --> TC[TC-NNN]
  T --> S[session log]
  TC -. traces back .-> REQ
```

Conventions and the session protocol: [../CLAUDE.md](../CLAUDE.md).
