# S002: architecture diagram (2026-11-28)

## Done
- `docs/architecture/architecture.drawio`: build pipeline (src -> bison/flex -> build/ -> g++ -> nova, Makefile, zip), runtime calls (main -> yyparse <-> yylex, yyerror, outputs, each tagged with its source file), dashed Phase 2 plan (AST -> symbol table + checks -> quads), legend. Low word count on purpose.
- `architecture.png` exported (draw.io CLI, scale 2), embedded in HLD §1, indexed in `docs/architecture/README.md`.
- `make dist` now ships `architecture.png` (the zip's LANGUAGE.md embeds it). Zip rebuilt and checked.
- Branch `docs/architecture-diagram`, committed locally. Push/PR/merge waits for the user's go-ahead (auto-mode blocked the push).

## Decisions
- Keep the `.drawio` as the source and commit the PNG beside it: GitHub can't preview `.drawio`.

## Open items (for the user)
- Approve push + PR + squash-merge of `docs/architecture-diagram`.
- Still open from S001: team names/IDs, module owners, hand-in format with the TA, then `make dist`, submit, tag `phase1`.

## Next steps
- Re-export the PNG whenever the `.drawio` changes (`draw.io.exe -x -f png --scale 2 --border 20 -o architecture.png architecture.drawio`).
- Phase 2 breakdown as listed in S001.
