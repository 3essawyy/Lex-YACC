# T-013: Phase 2 document and submission zip

- **Status:** Done
- **Phase:** P2
- **Requirements:** REQ-31, REQ-32
- **Depends on:** T-011, T-012
- **TCs / ADRs:** SG-002

## Goal
The document the brief lists, and `Nova-Phase2.zip`.

## Acceptance criteria
- [x] every item of the brief's document list is a section
- [x] zip builds and tests pass after unzipping

## Explain it (defense prep)
- **What:** `docs/reports/Nova-Report.md` -> `.docx` (`tools/make_report.py`); `make dist`.
- **Why this design:** Markdown is reviewable in git; the .docx is generated.
- **How it works:** See [SG-002](../../SystemGuides/SG-002-submission-zip.md).
- **Likely TA questions + answers:**
  - *Where is the token list?* Report section 4.
