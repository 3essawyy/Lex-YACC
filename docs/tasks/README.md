# Tasks: source of truth for status

Task files live in [open/](open/) (any status but Done) or [closed/](closed/). Template: [_TEMPLATE.md](_TEMPLATE.md).

Milestones: **M1 = Phase 1, Wed 2026-12-02 (week 11)** · **M2 = Phase 2, week 14**

## Phase 1

| ID | Title | Depends on | Target | Status |
|---|---|---|---|---|
| [T-001](closed/T-001-docs-scaffold.md) | Repo + docs scaffold, REQs, ADRs, task breakdown | — | 11-27 | Done |
| [T-002](closed/T-002-toolchain-makefile.md) | Toolchain (WSL flex/bison) + Makefile + build guide | T-001 | 11-28 | Done |
| [T-003](closed/T-003-language-spec.md) | Language spec: tokens and grammar (HLD) | T-001 | 11-28 | Done |
| [T-004](closed/T-004-lexer.md) | Lexer `src/lexer.l` | T-002, T-003 | 11-29 | Done |
| [T-005](closed/T-005-parser.md) | Parser `src/parser.y` + driver | T-004 | 11-30 | Done |
| [T-006](closed/T-006-phase1-pack.md) | Phase 1 submission pack (`make dist`) | T-005 | 12-01 | Done (user: team names, tag) |

Phase 1 as handed in: git tag `phase1-submitted` (branch `phase1-submission`). The old `phase1` checkpoint tag was removed in S004; that commit is `bf5417b`.

## Phase 2

| ID | Title | Depends on | Target | Status |
|---|---|---|---|---|
| [T-007](closed/T-007-ast-error-recovery.md) | Syntax tree + syntax error recovery | T-005 | week 14 | Done |
| [T-008](closed/T-008-symbol-table.md) | Symbol table | T-007 | week 14 | Done |
| [T-009](closed/T-009-semantic-analyzer.md) | Semantic analyzer | T-008 | week 14 | Done |
| [T-010](closed/T-010-quadruples.md) | Quadruple generation + driver output | T-009 | week 14 | Done |
| [T-011](closed/T-011-tests.md) | Tests and verification tools | T-010 | week 14 | Done |
| [T-012](closed/T-012-gui.md) | GUI (bonus) | T-010 | week 14 | Done |
| [T-013](closed/T-013-report-pack.md) | Document + submission zip | T-011, T-012 | week 14 | Done |

Phase 1 hand-in: branch `phase1-submission` (S004), zip built and verified; the user submits and tags `phase1-submitted`.

Open for the team: review your slice (README "Teammates: start here", [modules](../modules/README.md)), review ADR-006 … ADR-008. Tag `phase2` after submitting Phase 2.
