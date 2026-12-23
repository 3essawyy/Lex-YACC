# Study guide (defense prep)

## Who owns what

Everyone learns the **base**. Then each member owns one language feature, from grammar rule to semantic check to quadruple, so nobody has to study another part first.

| Part | Feature | Owner (ID) | Hardest idea | Extra to demo |
|---|---|---|---|---|
| [Base](#base-all-four) | pipeline, lexer, parsing, shared data | everyone | shift/reduce | build and run |
| [1](#part-1-declarations-scopes-functions) | declarations, scopes, functions | Ahmed Sameh Salah Moselhi (4230138) | scope lookup, default arguments | |
| [2](#part-2-expressions-types-assignment) | expressions, types, assignment | Mohamed Reda Mohamed Osman (1220142) | conversions, `x + x++` | quad VM, g++ comparison |
| [3](#part-3-control-flow-and-constants) | `if`, loops, `switch`, constants | Yousef Mohamed Elessawy Elnaqieb (1220300) | "initialized on every path?" | tests, fuzzer |
| [4](#part-4-classes-and-syntax-errors) | classes, syntax errors | Mohamed Ashraf Mohamed Karamallah (4230167) | dispatch, `error` recovery | GUI |

**How to study (about 3 hours each):** base first, then your part with the code open. Run your example, predict the output before reading it, then do your "change this" exercise without looking at the answer.

## Base (all four)

### Pipeline ([main.cpp](../../src/main.cpp))

| Step | File | In → out |
|---|---|---|
| 1. Lexer | `lexer.l` | characters → tokens |
| 2. Parser | `parser.y` | tokens → syntax tree |
| 3. Semantic analysis | `semantic.cpp`, `symtab.cpp` | tree → checked tree + symbol table |
| 4. Code generation | `quads.cpp` | checked tree → quadruples |

A lexical or syntax error stops before step 3, because the tree has holes. A semantic error prints the symbol table but no quadruples.

### Build and run

```sh
make && make test                  # WSL; 31 tests
./nova --tokens program.nv         # tokens, symbol table, quadruples
```

`make` runs bison, then flex, then g++. The lexer is built after the parser because bison defines the token numbers in `parser.tab.hpp`.

### Lexer ([lexer.l](../../src/lexer.l))

- Longest match wins; on a tie the earlier rule wins. So keywords sit above `{ID}`: `int` is a keyword, `integer` is an identifier, and `<<=` is one token.
- A token with a value (literal, identifier) passes it to the parser in `yylval`. Single characters return their own code, so the grammar writes `'+'`.
- Block comments use a start condition (`%x COMMENT`).
- A bad character is reported and skipped, so one run shows every error.

### Parsing ([parser.y](../../src/parser.y))

- Bison builds an LALR(1) parser. **Shift** pushes a token; **reduce** replaces a rule's right side with its left side. Success is reducing to `program`.
- Precedence comes from one nonterminal per level (`add_expr → add_expr '+' mul_expr`). Left recursion means left associative; assignment recurses on the right.
- **No conflicts:** `%expect 0` fails the build on any. Dangling `else` is settled by `%precedence IFX` / `ELSE`: `else` joins the nearest `if`.
- Each action builds a tree node. A tree lets later passes use a class or function before its definition.

### Shared data

| Thing | What to know |
|---|---|
| `Node` ([ast.hpp](../../src/ast.hpp)) | `kind` + children. Semantic analysis adds `etype` (type), `castTo` (needed conversion), `constValue`, `sym`. Quads read them |
| `Symbol`, `Scope` ([symtab.hpp](../../src/symtab.hpp)) | scopes form a tree; each maps names to symbols and points to its parent |
| Quadruple | `Op, Arg1, Arg2, Result`; `$tN` is a temporary, `x#2` a second variable named `x` |
| Errors (`diag.cpp`) | `report(kind, line, message)`; duplicates dropped, printed in line order |

The generator itself is shared too: `emit` appends one quadruple, `temp()` and `label()` give a new `$tN` or `LN`, `place(l)` emits `LABEL l`. `run` emits class descriptions, top-level statements, `HALT`, then function bodies.

### What the shared functions give you

The parts call each other only through these. Know what each returns; its inside belongs to its owner.

| Function | Part | What it does |
|---|---|---|
| `lookup(name)` | 1 | the nearest symbol with that name, or none |
| `useValue`, `identifier` | 1 | counts a read, reports use before initialization; returns the type |
| `declaration`, `returnStatement`, `functionBody` | 1 | check a declaration, a `return`, a function |
| `call`, `arguments`, `checkParams` | 1 | check a call or a parameter list; emit `PARAM` / `CALL` |
| `checkDeclaredType`, `checkReturnType` | 1 | reject `void` or unknown class names |
| `function(node, name)`, `pass(args)` | 1 | emit `FUNC … ENDFUNC`; emit one `PARAM` per argument |
| `expression(e)` | 2 | returns `e`'s type and stores it in `e->etype`; `<error>` means already reported |
| `convertible`, `requireAssignable` | 2 | can this value go there? records `castTo` |
| `value(e)`, `values(list)` | 2 | emit the quads for an expression; return where the result is |
| `protect(place)`, `binary(op, a, b)` | 2 | copy a variable to a temporary; emit into a new temporary |
| `hasSideEffects(e)` | 2 | can evaluating `e` change a variable? |
| `statement`, `statements` | 3 | check or emit statements |
| `constantOf(e)`, `isZero(e)` | 3 | the compile-time value, or "" |
| `Flow` | 3 | which variables have a value here; parts 1 and 4 only save and reset it around bodies |
| `objectType`, `member`, `creation`, `canAccess`, `field` | 4 | `obj.x`, `new`, and the `private` check |

### One example, source to quadruples

```cpp
float total = 2;
total += 3 * 4;
```

```text
ITOF   2      -     $t1       int literal widened for the float declaration
DECL   float  -     total
ASSIGN $t1    -     total
MUL    3      4     $t2       * binds tighter than +=
ITOF   $t2    -     $t3       int result widened to float
ADD    total  $t3   $t4
ASSIGN $t4    -     total
HALT
```

### Likely questions for anyone

- *Why flex and bison, and why C++?* Required tools; compiled as C++ for `std::string`, `map`, `vector`.
- *Why a syntax tree instead of emitting quads in the parser?* Actions run in reduce order, not run order. A `while` condition would be emitted before its loop label.
- *What is in the symbol table?* Name, kind, type, line, scope, initialized, reads, writes.
- *What does your language not have?* Arrays, ternary, explicit casts, overloading.

## Part 1: declarations, scopes, functions

**Yours**
- Grammar: `program` … `param`, `for_init`, `args_opt`, `arg_list`, the call rule in `postfix_expr`.
- `semantic.cpp`: `declareFunctions`, `checkDeclaredType`, `checkReturnType`, `checkParams`, `functionBody`, `defaultValue`, `declaration`, `returnStatement`, `collectAssignedInFunctions`, `lookup`, `useValue`, `identifier`, `call`, `arguments`, `unusedWarnings`.
- `quads.cpp`: `function`, `arguments`, `pass`, `call`. All of `symtab.cpp`.
- Tests: `valid/01 04 05`, `semantic/01 03 05`, `run/03`.

**How it works**
1. Pass 1 declares every function, so a call may come before the definition. Variables have no such pass: declare before use.
2. `lookup` walks from the current scope through `parent` pointers. The first hit wins, which is shadowing. The shadowing variable is `x#2` in the quads.
3. `declare` refuses a name already in the *same* scope. A function body shares its parameters' scope.
4. Arguments: the count must lie between required and total; then each type must convert. Defaults must be constants and come last.
5. An omitted argument is filled at the **call site** with the stored default.
6. Unused: a symbol with 0 reads warns. `main`, methods and attributes are exempt.
7. A variable's initializer is checked before its name exists, so `int x = x;` is an error.

**Example**

```cpp
int scale(int v, int by = 10) { int r = v * by; return r; }
int x = 5;
print(scale(x));
```

```text
DECL int x · ASSIGN 5 x
PARAM x
PARAM 10              the default, added by the caller
CALL scale 2 $t1
PRINT $t1 · PRINTLN · HALT
FUNC scale            functions come after HALT
FPARAM int v · FPARAM int by
MUL v by $t2 · DECL int r · ASSIGN $t2 r
RET r
ENDFUNC scale
```

**Likely questions**
- *Where are functions in the output?* After `HALT`, so execution never falls into them.
- *Recursion?* Works: the name is declared before any body is checked.
- *Overloading?* No. A second function with the same name is a redeclaration.
- *Missing `return`?* A warning when the end of a non-`void` function is reachable.
- *Are scopes deleted when they close?* No. They are kept to print the whole table.
- *How would you hash the table?* Each scope already uses a `map`; swapping in `unordered_map` changes `symtab.hpp` only.

**Change this:** *warn when an inner variable hides an outer one.*

<details><summary>Answer</summary>

In `declaration`, before `table.declare`:

```cpp
Symbol *outer = lookup(d->name);
if (outer && outer->scope != table.current())
    warn(d->line, q(d->name) + " hides the one declared at line " + std::to_string(outer->line));
```

It builds and works. `make test` then fails on `semantic/01`, which shadows on purpose: add the expected warning there.
</details>

## Part 2: expressions, types, assignment

**Yours**
- Grammar: `expr` … `primary` (all precedence levels).
- `semantic.cpp`: `convertible`, `requireAssignable`, `expression`, `typeOf`, `badOperands`, `widen`, `unaryOp`, `binaryOp`, `target`, `assigned`, `assignment`, `incDec`.
- `quads.cpp`: `value`, `raw`, `binaryExpression`, `opcode`, `locate`, `load`, `store`, `assignment`, `incDec`, `hasSideEffects`, `protect`, `values`, `unary`, `binary`, `isVariable`.
- Tests: `valid/02`, `semantic/02`, `run/01`. Tools: `quadvm.py`, `difftest.py`.

**How it works**
1. Types go bottom-up: literals and names have one; an operator derives its own from its children.
2. Only widening is implicit: `char → int → float`. `bool` never mixes with numbers.
3. `widen` stores `castTo` on the child; `value()` then emits `ITOF`, `CTOI` or `CTOF`.
4. `+` also joins strings (`CONCAT`). `%`, bitwise and shifts need `int` or `char`.
5. `&&` and `||` short-circuit with a jump over the right side.
6. `protect` copies the left operand if the right side can change it.
7. Assignment targets must be a variable or attribute, and not `const`. The grammar accepts any `unary_expr`; this check rejects `-x = 1`.
8. `<error>` as a type stops one mistake from producing many messages.

**Example**

```cpp
int x = 3;
float f = x + 2.5;
int y = x + x++;
bool ok = x > 0 && y > 0;
```

```text
ITOF x $t1 · ADD $t1 2.5 $t2            x widened
ASSIGN x $t3                            protect: old left operand
ASSIGN x $t4 · ADD x 1 $t5 · ASSIGN $t5 x     x++ keeps the old value in $t4
ADD $t3 $t4 $t6
GT x 0 $t8 · ASSIGN $t8 $t7
JZ $t7 L1                               left false: skip the right side
GT y 0 $t9 · ASSIGN $t9 $t7
LABEL L1
```

**Likely questions**
- *Why is the assignment target a `unary_expr` in the grammar?* So `p.x = 1` parses with one token of lookahead; "is it assignable" is a semantic check.
- *Why is `char c = 'a'; c += 1;` an error but `c++` fine?* `1` is an `int`, and `int` does not narrow to `char`. `++` converts both ways itself (`CTOI`, `ADD`, `ITOC`).
- *Is `if (n)` allowed?* No. A condition must be `bool`; stricter than C.
- *How do you know the quadruples are right?* `quadvm.py` runs them against expected output, and `difftest.py` compares random programs with g++.
- *Operand order?* Left to right.

**Change this:** *allow `<` `>` `<=` `>=` on two strings.*

<details><summary>Answer</summary>

In `binaryOp`, before the `integerOnly` line:

```cpp
if (comparison && a == "string" && b == "string") return "bool";
```

(`==` and `!=` have already returned by then.) The generator needs no change: `print(a < b)` gives `LT a b $t1`. `make test` stays 31/31.
</details>

## Part 3: control flow and constants

**Yours**
- Grammar: the `if`, loop, `switch`, `break`, `continue`, `print` rules of `stmt`; `block`, `stmt_list`, `expr_opt`, `case_list`, `case_clause`.
- `semantic.cpp`: `Flow`, `merge`, `dead`, `statement`, `statements`, `body`, `condition`, `alwaysTrue`, `ifStatement`, `whileStatement`, `forStatement`, `postTestLoop`, `afterPreTestLoop`, `continueStatement`, `switchStatement`, `caseLabel`, `constantOf`, `rawConstant`, `spell`, `asInt`, `isZero`.
- `quads.cpp`: `statement`, `ifStatement`, `loopBody`, `whileStatement`, `postTestLoop`, `forStatement`, `switchStatement`.
- Tests: `valid/03`, `semantic/06`, `run/02`. Tools: `run_tests.py`, `fuzz.py`.

**Initialization (the hard one)**
- `Flow` holds two sets: **definite** (assigned on every path) and **possible** (on some path).
- Where paths join, definite = intersection, possible = union.
- Reading a variable not in *possible* is an error; in *possible* only is a warning.
- After `break`, `continue` or `return` the flow is dead; the next statement is "unreachable code".
- A `while` body may run zero times, so its assignments are only *possible*. A `do`-`while` or `repeat` body runs once, so they count.

**Label layouts**

| Statement | Quadruples |
|---|---|
| `if / else` | `JZ cond else` · then · `JMP end` · `LABEL else` · other · `LABEL end` |
| `while` | `LABEL top` · `JZ cond end` · body · `JMP top` · `LABEL end` |
| `do / while` | `LABEL top` · body · `LABEL test` · `JNZ cond top` |
| `repeat / until` | the same with `JZ`: loop until true |
| `for` | init · `LABEL top` · `JZ cond end` · body · `LABEL step` · step · `JMP top` · `LABEL end` |
| `switch` | all `EQ` + `JNZ` tests · `JMP default` · bodies in order (fall-through works) · `LABEL end` |

`continue` jumps to the test or step label; inside a `switch` it skips to the enclosing loop.

**Example**

```cpp
const int LIMIT = 1 + 1;
int sum = 0;
int i = 0;
while (i < 4) {
    i++;
    switch (i) {
        case LIMIT: continue;
        default:    sum += i;
    }
}
print(sum);          // 8
```

```text
LABEL L1 · LT i 4 $t2 · JZ $t2 L2
(i++)
EQ i 2 $t5 · JNZ $t5 L4      the label is the folded value 2, not LIMIT
JMP L5                       default
LABEL L4 · JMP L1            continue: back to the while
LABEL L5 · ADD sum i $t6 · ASSIGN $t6 sum
LABEL L3 · JMP L1 · LABEL L2
```

Second example: in `if (c) { a = 1; b = 1; } else { a = 2; }`, reading `a` is fine and reading `b` warns "may be used before being initialized".

**Likely questions**
- *Which `if` takes the `else`?* The nearest (`%precedence IFX` below `ELSE`).
- *What can you switch on?* `int`, `char`, `string`, `bool`. Labels must be constants, without duplicates (`'A'` and `65` clash).
- *What gets folded?* Arithmetic and bitwise operators on constants; not comparisons. Used for `case` labels, defaults, `const` and division by zero.
- *Does `while (true)` without `break` affect checks?* Yes: code after it is unreachable.

**Change this:** *add `unless (cond) stmt`.*

<details><summary>Answer</summary>

Lexer: `"unless"  return UNLESS;` above `{ID}`. Parser: add `UNLESS "unless"` to the keyword tokens and this rule, which builds an `if` on `!cond`:

```yacc
| UNLESS '(' expr ')' stmt
      { $$ = node(Kind::If, @1.first_line)
            ->add(unary(@1.first_line, Kind::Unary, "!", $3))->add($5)->add(nullptr); }
```

No semantic or quad changes: it emits `NOT` then `JZ`. No conflicts, 31/31 still pass. In a real change, update HLD.md too.
</details>

## Part 4: classes and syntax errors

**Yours**
- Grammar: `class_decl` … `ctor_def`, the `.` and `new` rules, every `error` rule, `yyreport_syntax_error`.
- `semantic.cpp`: `declareClasses`, `declareMembers`, `declareField`, `declareMethod`, `sameSignature`, `declareCtor`, `classBody`, `canAccess`, `objectType`, `member`, `creation`.
- `quads.cpp`: `describeClass`, `classCode`, `field`, `allDefaults`, `construct`, `creation`. Also `diag.cpp`.
- Tests: `valid/06`, `semantic/04`, `run/04`, `invalid/06 07 08 09 11 14`. GUI: `gui/nova_gui.py`.

**Classes**
1. Pass 1 adds all classes, checks base classes (unknown, circular), then declares members, base first.
2. Each class has its own scope. `findMember` searches the class, then its bases.
3. An override must keep the signature; an attribute cannot be redeclared.
4. Objects are references: `Point p;` is empty until `new`.
5. `new` emits `NEW`, then for each class from the base down: `INIT` (attribute initializers) and `CTOR`. A base constructor runs only if all its parameters have defaults; there is no `super`.
6. `CALLM obj name/n`: the object's real class picks the body at run time.
7. Name equivalence: a subclass object fits where its base is expected, not the reverse.

**Syntax errors**
- `error` is a special token. On a bad token bison pops states until one can shift `error`, then discards input until parsing can go on; `yyerrok` turns messages back on.
- Eleven rules resynchronize at `;`, `)`, `{` or `}`. The switch-body rule exists because otherwise a bad `case` pops back to `SWITCH '(' error ')'` and skips to the next `)`, hiding later errors; the class-body rules stop `class A { int v }` from swallowing its own `}`.
- "missing `;`" is used only if a `;` would fit, the previous token can end a statement, and the bad token is on a later line or is end of input.

**Example**

```cpp
class Shape {
    int sides = 0;
    int area() { return 0; }
}
class Square : Shape {
    private int s;
    Square(int side) { s = side; sides = 4; }
    int area() { return s * s; }
}
Shape a = new Square(3);
print(a.area());     // 9
```

```text
CLASS Shape · FIELD int sides · ENDCLASS
CLASS Square Shape · FIELD int s · ENDCLASS
NEW Square $t1 · INIT $t1 Shape · PARAM 3 · CTOR $t1 Square/1
DECL Shape a · ASSIGN $t1 a
CALLM a area/0 $t2       runs Square.area, though a is declared Shape
PRINT $t2 · PRINTLN · HALT
FUNC Shape.<init> · SETF 0 sides this · ...
```

Recovery: `int x = 1` / `x = 2;` / `int y = (3 + ;` reports line 1 "missing ';'" and line 3 "unexpected ';'" in one run.

**Likely questions**
- *Where is `private` checked?* `canAccess`: on `obj.x`, `obj.f()`, `new`, and on a bare name that resolves to a base class's member (`secret` inside a subclass).
- *Why is a missing `;` noticed late?* The first impossible token is on the next line; the message is moved back.
- *Why no semantic errors after a syntax error?* The tree is incomplete and would give false errors.
- *GUI?* Tkinter, standard library. It runs the real `nova` and parses its tables, so a change in the printed format must be matched there.

**Change this:** *make members private by default, as in C++.*

<details><summary>Answer</summary>

In `declareMembers`: `Access section = Access::Private;`. Then `p.x = 1` gives `'x' is private in class 'P'`. `make test` fails 4 tests that rely on public defaults, so they would need `public:`.
</details>

## Discussion: problem, how we solved it, where

Say it in this order: **the problem, our fix, where it lives**.

| Problem | How we solved it | Where |
|---|---|---|
| `int` matches both the keyword and the identifier pattern | longest match, then the earlier rule wins, so keywords come first | `lexer.l` |
| Dangling `else` | `%precedence IFX` below `ELSE`: the parser shifts, `else` joins the nearest `if` | `parser.y`, the two `IF` rules |
| Operator precedence and associativity | one nonterminal per level; left recursion is left associative, assignment recurses right | `parser.y`, expression rules |
| Hidden grammar conflicts | `%expect 0` fails the build on any | `parser.y` |
| `Point p;` and `p = 3;` both start with a name | the next token decides, so class names need no special lexer token | `parser.y` |
| Calls and classes used before their definition | build a tree first; a first pass records every class and function | `semantic.cpp`, `run` |
| Jumping to code not generated yet | quadruples use named labels, so no backpatching | `quads.cpp`, `label`, `place` |
| One syntax error hiding the rest | `error` rules resynchronize at `;` `)` `}` | `parser.y` |
| Missing `;` reported on the wrong line | if a `;` would fit and the bad token is on a later line, report the previous line | `parser.y`, `yyreport_syntax_error` |
| One semantic mistake causing many messages | a bad expression gets type `<error>`, which is not reported again | `semantic.cpp`, `expression` |
| Is a variable set on every path? | two sets, definite and possible, merged where paths join | `semantic.cpp`, `Flow`, `merge` |
| Mixing `int` and `float` | only widening; the check marks `castTo`, the generator emits `ITOF` | `semantic.cpp`, `quads.cpp` |
| `x + x++` reading the changed `x` | copy the left operand to a temporary first | `quads.cpp`, `protect` |
| `switch` fall-through | all tests first, then the bodies in order; `break` jumps to the end | `quads.cpp`, `switchStatement` |
| Which method runs for a subclass object | `CALLM` picks it from the object's real class at run time | `quads.cpp`, `call` |
| How do we know the quadruples are right? | we run them: `quadvm.py`, and `difftest.py` compares with g++ | `tools/` |

## Demo script (about 4 minutes)

Run from the repo root in PowerShell. The files are in `docs/ws/demo/` (not in the zip, so bring the repo).

| Step | Command | Point at |
|---|---|---|
| 1. A working program | `.\nova.exe docs\ws\demo\1_tour.nv` | symbol table, then quadruples: `ITOF`, `JZ`, `JMP`, `CALLM` |
| 2. It really runs | `.\nova.exe --quads docs\ws\demo\1_tour.nv \| python tools\quadvm.py` | prints `12 6` |
| 3. Dangling `else` | `.\nova.exe --quads docs\ws\demo\2_dangling_else.nv \| python tools\quadvm.py` | prints `2`, the inner `else` |
| 4. Syntax errors | `.\nova.exe docs\ws\demo\3_syntax_errors.nv` | three errors in one run |
| 5. Semantic errors | `.\nova.exe docs\ws\demo\4_semantic_errors.nv` | errors and warnings by line, no quadruples |
| 6. GUI | `python gui\nova_gui.py` | paste the tour program |

## Nova vs the previous-semester implementation

AI-written (2026-11-30), checked by running both compilers. Theirs: [`Compilers-Project.zip`](../source-of-truth/previous-semester/Compilers-Project.zip), Spring 2026, final version only, **no classes** in their brief. Reference only, never copy from it.

**Summary:** they reported full marks with some bonus marks lost, despite 0/6 TA tests parsing and three quadruple bugs. So the TA grades against your own spec and the brief: design from the brief, use the TA tests as a sanity check.

### 1. Context
Built theirs with `bison`, `flex`, `gcc` in WSL (0 conflicts). Their result says nothing about the class part of our grade.

### 2. Phase 1

#### 2.1 Lexer
| Aspect | Theirs | Ours, and why |
|---|---|---|
| Type keywords | one `DATATYPE` token | one per keyword: clearer grammar and messages with classes |
| Single-char tokens | named | char codes (`'+'`): reads like the language |
| Token trace | always printed | `--tokens`, off by default (**their idea**) |
| Floats | `5.`, `.5`, no exponent | `2.5`, `1e5`; no bare dot, which clashes with member access |
| Bad literals | stops before `;` | same trick adopted, plus empty and multi-char cases |
| Unclosed `/*` | silently lexed as `/` `*` | `unterminated comment` on its opening line |
| Integer overflow | silent | `integer literal out of range` |

#### 2.2 Grammar
| Aspect | Theirs | Ours, and why |
|---|---|---|
| Precedence | `%left`/`%right` | one nonterminal per level, as in lectures |
| `if`/loop bodies | must be blocks | any statement, as in C |
| Assignment | statement only | expression with compound ops and `p.x` targets (REQ-08) |
| `for` step | assignment only | any expression |
| Functions | `function` keyword | C style with defaults |
| `case` labels | literals, identifiers | any expression, constness checked in Phase 2 |
| Operators | `**` | bitwise and shifts (`**` is not in the brief) |
| Classes | none | required by our brief |

#### 2.3 Syntax errors
- Theirs has about 100 `error` rules with hand-written messages; ours has 11 targeted rules plus bison's expected-token list, which stays accurate and keeps `%expect 0` meaningful.
- Missing `;`: theirs always blames the previous line. Ours does so only when a `;` would fit and that token can end a statement (their idea, improved; a stray `else` proved the need).

### 3. Phase 2

#### 3.1 Single pass vs syntax tree
Theirs emits quads inside parser actions, in **reduce** order, not **run** order, and writes output even after errors. Ours builds a tree, checks it, then generates, and stops on errors (ADR-004). Bug 2 below is the "why a syntax tree" answer.

#### 3.2 Their quadruple bugs (confirmed)
| # | Program | What goes wrong | Ours |
|---|---|---|---|
| 1 | `y = y + 2;` | no `=` quad, the result is never stored | `ADD y 2 $t1` · `ASSIGN $t1 y` |
| 2 | `while (x > 0) …` | condition computed once, before the loop label: infinite loop | condition after `LABEL L1` |
| 3 | `function int sq(int a)` | body inline in main code, runs at start; `CALL` has no target | `FUNC sq` … `ENDFUNC` after `HALT` |
| 4 | `float f = x + 2.5;` | no int→float conversion inside expressions | `ITOF x $t1` |
| 5 | `int z = y + 1;` (y unset) | accepted | used-before-initialized error |
| 6 | `int k = 2.7;` | silently truncated | type mismatch error |

Quad correctness is the **first** grading criterion.

#### 3.3 Symbol table
Theirs: a hash table per scope, freed on exit and dumped to files, holding current values, knowing only variables and functions. Ours: scoped tree kept whole, with classes and members, read/write counts, printed to stdout. If asked about hashing: a hash map per scope is a drop-in change in `symtab.cpp`.

#### 3.4 Semantic checks
| Check | Theirs | Ours |
|---|---|---|
| Redeclaration | yes | also members and classes |
| Types | only logical operators; else converts | strict (ADR-006) |
| Used before initialized | no | path-sensitive error or warning |
| Unused | variables, functions | also constants, objects, parameters; `main` exempt |
| Classes (REQ-23 … 27) | none | all |
| Extras | const, jumps, void, missing return | those plus `case` labels, division by zero, `this`, private access |

#### 3.5 Bonuses
| Bonus | Theirs | Ours |
|---|---|---|
| Conversion quads | declarations only | wherever widening is needed |
| Extra checks | several | more |
| GUI | Tkinter, highlighting, assembly tab | Tkinter, highlighting |
| Constructors | none | yes |
| Pseudo-assembly | yes | no: not in the brief |

Our guess for their lost marks: partial conversion quads, or a thin GUI or checks.

#### 3.6 Tooling
They ship no tests and a 5 KB document. We have `make test`, the quad VM, the g++ differential test, an ASan/UBSan fuzzer and a full report.

### 4. Adopted from them
`--tokens`, the missing-`;` line, specific char-literal errors, recovery already in Phase 1. Not adopted: everything marked above as different.

### 5. Action items
1. Keep `make test` and `difftest.py` green; rehearse the loop label layout.
2. Prepare a 1-minute "why a syntax tree" answer (bug 2).
3. One demo file per bonus: conversions, constructors, extra checks, GUI.
4. Ask the friend which bonuses lost marks and what the TA asked and ran.

### Appendix: reproduce
```sh
bison -d -v parser.y && flex lexer.l        # theirs, from an extracted copy
gcc -w -IInclude parser.tab.c lex.yy.c Source/*.c -o exe/compiler -lm && ./exe/compiler prog.txt
make && ./nova --quads prog.nv              # ours
```
