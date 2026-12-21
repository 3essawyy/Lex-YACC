# TA discussion notes (Spring 2026, from students of last semester)

Source: `Discussion Test Cases - SP26.zip` → `Discussion Notes.docx` + `test1..6.txt` (now in [`tests/ta/`](../../tests/ta/)). These came from students, not directly from our TA.

## The note (verbatim, lightly cleaned)
> It's completely normal for not all test cases to pass, since there isn't a single fixed specification for the compiler. You might only be handling certain cases in the test file or only specific lines while leaving others unimplemented. Just be transparent with the TA about what your language supports, which cases you handle, and which ones you don't. If a test case fails during the discussion, whether because it's an edge case you didn't implement or because your language doesn't handle it, let the TA know, and if it was an edge case tell him why it happened and how you can adjust it in your code so that it is fixed. However, you will only lose marks if the failing test is a basic requirement that should have been handled.

## What the test files imply for our grammar
| Test | Exercises | Grammar consequence |
|---|---|---|
| test1 | All loops, switch with braced cases incl. empty `case 0:{}`, every compound op, `++/--` prefix/postfix, `!`, `~`, `&&`, `\|\|`, `char`/`string`, `return ;` | Full C operator set; `if(...)break;` unbraced; empty blocks |
| test2 | Arithmetic/bitwise ops on all types, `int ua=-1, ub=2;` | Multi-declarators, unary minus |
| test3 | Default params `int b=10`, calls with fewer args, nested scopes | Param with `= expr`; arg list may be empty |
| test4 | Declaration **after** a statement in a block, shadowing | Declarations allowed anywhere in a block (the brief only demands "beginning") |
| test5 | Statements at file level, `x++ + 3`, `++x + 3` | Top-level statements |
| test6 | `//` comment, uninitialized `int y;`, function defined **after** top-level statements, then called | Top-level items in any order |

All files use CRLF (some bare CR) line endings, so the lexer must treat `\r` as whitespace.
