# ADR-001: Team workflow and documentation

- **Status:** Accepted
- **Date:** 2026-11-27
- **Related:** S001

## Context
Team of 4. The user leads; Claude plans, implements and tests. ARCHP (CMPS301) proved the docs layout works, but this project is smaller (Phase 1 = two source files).

## Decision
- Same `docs/` layout and IDs as ARCHP, **lighter use**: PLANs only for big tasks; TCs = the files in `tests/` plus one index table.
- Commit on `main` directly (changed in S002; was one branch + PR per task). Pushing only with the user's go-ahead.
- `docs/` is team-only. The submission (source, build files, README, Phase 2 report) is produced by `make dist`.
- Component owners for the defense are recorded in `docs/modules/README.md` (TBD).

## Consequences
Clean history teammates can read; less paperwork than ARCHP. Every task still gets an **Explain it** section so owners can defend it.

## Alternatives considered
Full ARCHP process (too heavy for this size); minimal README-only docs (thin defense prep); committing straight to main (no review trail).
