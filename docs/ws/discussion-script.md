# Discussion script (Yousef)

About 7 minutes: overview, tests, my part, hand over. Quoted lines are spoken; the rest is what to do.
Study notes are in [study.md](study.md).

## Before you start

- Open PowerShell in the repo root, the GUI, and the report at Figure 1 (compiler pipeline).
- Open `src/parser.y`, `src/semantic.cpp` and `src/quads.cpp` in the editor.

## 1. Overview (1 min, report on screen)

> "Our language is called Nova. It's a small C++-style language with functions and classes. We built the compiler with flex and bison, and it has four stages."

Point at Figure 1.

> "The lexer turns characters into tokens. The parser checks the grammar and builds a syntax tree. The semantic pass fills the symbol table and checks the meaning, like types and scopes. The last stage walks the tree and generates the quadruples."

> "We build a tree instead of generating quadruples inside the parser because the parser's actions don't run in execution order. In a `for` loop, for example, the step is written before the body but runs after it."

> "We split the work by feature, not by stage. Each of us owns one feature from grammar to quadruples."

## 2. Tests (1.5 min): one command, then the GUI

**a) Terminal, once: the whole suite**

```powershell
python tests\run_tests.py
```

> "These are 31 programs: valid ones, ones with syntax errors, ones with semantic errors, and some where we run the quadruples and compare the output. All 31 pass."

**b) GUI, for everything else**

```powershell
python gui\nova_gui.py
```

Press **Ctrl+O** and pick a file. It compiles as soon as it opens.

| Open | Show | Say |
|---|---|---|
| `docs\ws\demo\1_tour.nv` | the **Quadruples** tab, then **Symbol table** | "This has a class, a loop, a switch and a type conversion. Here are the quadruples, and here is the symbol table." |
| `docs\ws\demo\4_semantic_errors.nv` | the **Errors** tab; click an error and its line is marked | "It reports all the errors in one run, each with its line. With errors, no quadruples are generated." |

If the TA has a new test: open the file with **Ctrl+O**, or paste it into the editor and press **F5** to compile or **F6** to run.
Only `print(...)` shows a value, and `main` doesn't run by itself: add `main();` at the end.
Don't press Ctrl+S after pasting, because it overwrites the file that is open.
If it uses arrays, casts or the ternary operator, say: "that's outside our language, and it's listed under Limitations in the report."

## 3. My part: control flow and constants (about 4 min)

In the GUI, open `docs\ws\demo\6_control_flow.nv`. It opens on **Quadruples**; the warning is in the **Errors** tab.
If time is short, say only the **bold** sentences.

### Opening

> "**I did control flow and constants: `if`, the four loops, `switch`, `break` and `continue`.** For each one I'll show the grammar, the check and the quadruples."

### Grammar (show `parser.y:109`, then `:251`)

> "Each statement is one rule, and each rule builds one tree node. An `if` node has three children: the condition, the `then` part and the `else` part, which can be empty."

> "**The classic problem here is the dangling else.** With two nested `if`s and one `else`, the parser could shift the `else` or reduce the inner `if`. We give `ELSE` a higher precedence, so it shifts, and **the `else` joins the nearest `if`**. The grammar has zero conflicts, and the build fails if one appears."

### The check: does a variable have a value on every path? (show the **Errors** tab, then `semantic.cpp:437`)

> "**The hardest part was knowing whether a variable has a value on every path.** Line 5 prints `r`, but only the `then` branch assigns it, so we warn."

> "I keep two sets: variables assigned on every path, and variables assigned on some path. **At an `if`, I save the state, check each branch from that same state, then merge.** The first set takes the intersection and the second takes the union."

> "When a variable is read: if it's in the first set, it's fine. If it's only in the second, it's a warning. If it's in neither, it's an error."

**Live edit 1:** on line 4, add an `else`, then press **F5**. The warning disappears.

```cpp
if (x > 3) { r = 1; } else { r = 2; }
```

> "Now both paths assign `r`, so the warning is gone."

> "Loops use the same idea. A `while` body may run zero times, so its assignments only count as 'some path'. A `do-while` body always runs once, so they count fully."

**Live edit 2:** on line 4, change `x > 3` to `x`, then press **F5**. It becomes an error.

> "**Conditions must be bool.** We don't treat an `int` as true or false."

Undo both edits with **Ctrl+Z**, or open the file again. Don't save.

### Quadruples (show the **Quadruples** tab)

| Point at | Say |
|---|---|
| rows 3 to 6, the `if` | "**Everything becomes labels and jumps.** `GT` computes the condition, and `JZ` jumps over the body when it's false." |
| rows 30 to 44, the `for` | "The loop has three labels: the top, where we test; the step, where `i++` runs; and the end. The last `JMP` goes back to the top." |
| row 35, the `continue` | "**`continue` jumps to the step, not the top.** If it went to the top, `i++` would be skipped and the loop would never end. `break` would jump to the end." |
| rows 12 to 16, the `switch` | "**In a `switch`, all the tests come first, then the bodies in order.** If nothing matches, `JMP` goes to the default." |
| rows 19 and 20 | "Case 1 has no `break`, so there's no jump here and it falls through into the next case." |

Code, if asked: `if` at `quads.cpp:154`, loops at `:175`, `break` and `continue` at `:135`, `switch` at `:207`.

### Constants (show row 14, `EQ x 2`)

> "**A `case` label must be a constant, so we compute it at compile time.** `TWO` is `1 + 1`, and the quadruple compares with 2. That also lets us catch duplicate labels and division by zero."

### Closing

> "To test all this, we run the quadruples and compare the output, and a fuzzer damages programs to check that the compiler never crashes."

## 4. Hand over

> "My checks use the symbol table to find each variable. **Ahmed** will explain that, with scopes and functions."

Then, if they need a link:

- To **Mohamed Reda**: "The values inside those statements are expressions, with their types and conversions."
- To **Mohamed Ashraf**: "Last is classes, how we recover from syntax errors, and the GUI."

## If the TA interrupts

| Question | Answer |
|---|---|
| Why a warning for `r` and not an error? | One path assigns it. If no path did, it would be an error. |
| Do you evaluate the condition? | No, I assume both paths can happen. Only a literal `true` in a loop is special. |
| Do you optimize constants? | No. `2 + 3` still emits an `ADD`. The value is used for checks, `case` labels and default arguments. |
| What is the last value of `x`? | Add `print(x);` and press F6. The compiler doesn't store run-time values; running the quadruples gives them. |
| Was Run in what you handed in? | No, we added the button afterwards. The interpreter it uses, `quadvm.py`, was in the hand-in. |
| What can you switch on? | `int`, `char`, `string`, `bool`. Not `float`. |
| `do-while` or `repeat-until`? | `do` repeats while true (`JNZ`); `repeat` repeats until true (`JZ`). |
| Something you don't know | "I'd need to check the code for that", then open the file. Don't guess. |
