# T-012: GUI

- **Status:** Done
- **Phase:** P2
- **Requirements:** REQ-15
- **Depends on:** T-010
- **TCs / ADRs:** ADR-008

## Goal
Edit, compile and browse results in a window.

## Acceptance criteria
- [x] tables for quadruples, symbols and errors
- [x] selecting an error jumps to its line

## Explain it (defense prep)
- **What:** `gui/nova_gui.py` (Tkinter).
- **Why this design:** Standard library only, and it runs the real compiler so there is one implementation.
- **How it works:** Sends the editor text to `nova` on stdin, parses stdout/stderr into three tables.
- **Likely TA questions + answers:**
  - *Does the GUI compile by itself?* No, it runs the `nova` executable and shows its output.
