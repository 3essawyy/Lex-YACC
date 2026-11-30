# T-011: Tests and verification tools

- **Status:** Done
- **Phase:** P2
- **Requirements:** REQ-30
- **Depends on:** T-010
- **TCs / ADRs:** TC-030 … TC-053

## Goal
Evidence that errors and quadruples are right.

## Acceptance criteria
- [x] `run_tests.py` 34/34 (WSL and Windows builds)
- [x] differential test and fuzzer pass

## Explain it (defense prep)
- **What:** `tests/run_tests.py`, `tools/quadvm.py`, `tools/difftest.py`, `tools/fuzz.py`.
- **Why this design:** Reading quadruples by eye misses bugs; executing them and comparing with g++ does not.
- **How it works:** The VM interprets the printed quadruples. The differential test writes each random program in Nova and C++ and compares output.
- **Likely TA questions + answers:**
  - *How do you know the quadruples are correct?* They are executed and compared against expected output and against g++.
