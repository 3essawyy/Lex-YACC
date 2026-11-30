# Working agreement for Claude on Lex-YACC (Nova compiler)

Read this first in every session. It is the operating manual for whoever (Claude or a human) continues the work.

Lex-YACC is the CMP(N)403 Languages and Compilers project (Cairo University, Fall 2026): a compiler front end for **Nova**, a small C/C++-style language with classes, built with flex + bison and compiled as C++. Brief: [docs/RefrenceDocs/CMPN403 - Project Document.pdf](docs/RefrenceDocs/CMPN403%20-%20Project%20Document.pdf). Requirements: [REQ-requirements.md](docs/RefrenceDocs/REQ-requirements.md).

## Roles
- Team of 4. Claude plans, implements and tests; the user leads and decides ([ADR-001](docs/decisions/ADR-001-team-workflow-and-docs.md)).
- Component owners (for the discussion/defense) are recorded in [docs/modules/README.md](docs/modules/README.md) (TBD).

## Session protocol
**Start:** read the latest `docs/sessions/` log, then `docs/tasks/README.md` (status = source of truth), then the task file and the docs it touches.

**During:**
- Commit on `main` directly (no task branches or PRs; ADR-001, S002). Commit messages: `T-NNN: imperative summary` (or `docs: ...` when no task).
- PLANs only for big tasks (lighter process, ADR-001). Record decisions as ADRs.
- Keep the language spec ([HLD.md](docs/architecture/HLD.md)) and `src/` in lock-step: a syntax change touches both in the same commit.

**End:** update the task table + task file, write `docs/sessions/YYYY-MM-DD-SNNN-slug.md`, commit on `main`. **Never push without the user's go-ahead.**

## Definition of Done (lighter)
- [ ] Code builds with `make` in WSL with **zero bison conflicts** (`%expect 0`)
- [ ] `make test` passes (see [TCs](docs/TCs/README.md)); after codegen changes also `python3 tools/difftest.py`
- [ ] HLD / module doc updated if behaviour changed; ADR if a decision was made
- [ ] Task file has its **Explain it** section (defense prep)
- [ ] Session log written; task moved to `closed/`; committed on `main`

## Conventions
- IDs: `T-NNN` task, `PLAN-NNN` plan, `ADR-NNN` decision, `TC-NNN` test case, `REQ-NN` requirement, `SG-NNN` guide, `SNNN` session.
- Every docs folder has a `README.md` index; add a row when you add a file. Link, don't duplicate.

## Non-negotiable rules
- Build environment is **WSL Ubuntu**: flex + bison + g++ + make ([ADR-002](docs/decisions/ADR-002-toolchain.md)).
- The flex scanner is generated as C and compiled with **g++** (no `%option c++`). `yyerror` takes `const char*`.
- Makefile uses **relative paths only** (the project path has spaces).
- Line endings: LF in the repo (`.gitattributes`); the lexer must accept `\r` in input (TA tests are CRLF).
- `docs/` is for us. The **submission** is source + build files + README (+ the report in Phase 2), built by `make dist`.
- Never weaken a test to make it pass; fix the grammar and say why.
- Design from the brief (REQs), not from the TA discussion tests; those are a sanity check only.
- Claude: write files containing backslashes (`.l`, `.y`, C++, regex-heavy docs) with the Write/Edit tools, never via shell heredocs. The shell path collapsed `\\` to `\` and broke a lexer rule (S001).

## Deadlines
- Phase 1 (lexer + parser): **Wed 2026-12-02** (week 11).
- Phase 2 (symbol table, quadruples, error handling, semantic checks, document): week 14.
