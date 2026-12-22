# Nova Compiler: Project Report

**CMP(N)403 Languages and Compilers, Cairo University, Fall 2026**

**Team** (all four share the pipeline, lexer and parsing basics; each member owns one language feature from grammar rule to quadruple):

| Name | ID | Feature (grammar, semantic checks, quadruples) |
|---|---|---|
| Yousef Mohamed Elessawy Elnaqieb | 1220300 | Control flow and constants: `if`, loops, `switch`, initialization paths, labels, constant folding; test runner, fuzzer |
| Ahmed Sameh Salah Moselhi | 4230138 | Declarations, scopes, functions: symbol table, lookup, calls, default arguments, unused warnings |
| Mohamed Reda Mohamed Osman | 1220142 | Expressions, types, assignment: type rules, conversions, expression quadruples; quad VM, g++ differential test |
| Mohamed Ashraf Mohamed Karamallah | 4230167 | Classes and syntax errors: inheritance, access control, `new`, error recovery and messages; GUI |

## 1. Project overview

Nova is a small C/C++-style language with classes. The compiler reads a source file and prints:

- lexical, syntax and semantic errors, and warnings, each with its line number
- the symbol table
- the quadruples (only when the program has no errors)

| Stage | File | What it does |
|---|---|---|
| Lexical analysis | `src/lexer.l` | Characters to tokens |
| Syntax analysis | `src/parser.y` | Tokens to a syntax tree; recovers from syntax errors |
| Semantic analysis | `src/semantic.cpp`, `src/symtab.cpp` | Symbol table and checks |
| Code generation | `src/quads.cpp` | Syntax tree to quadruples |
| Driver | `src/main.cpp` | Runs the stages and prints the results |
| GUI (bonus) | `gui/nova_gui.py` | Editor with tables for quadruples, symbols and errors |

![Compiler pipeline](../design/architecture.png)
![Build](../design/build.png)

## 2. Tools and technologies

| Tool | Version | Use |
|---|---|---|
| flex | 2.6.4 | Lexical analyzer generator (Lex) |
| bison | 3.8.2 | LALR(1) parser generator (YACC) |
| g++ (C++17) | 13.3 (Ubuntu), 14.2 (Windows) | Compiles the generated scanner, parser and our passes |
| GNU make | 4.3 | Build |
| Python 3, Tkinter | 3.12 / 3.13 | GUI and test scripts |

## 3. Language summary

- Types `int`, `float`, `bool`, `char`, `string`, `void` and class names; `const`.
- Statements: declaration, assignment, `if`/`else`, `while`, `do`-`while`, `repeat`-`until`, `for`, `switch`, `break`, `continue`, `return`, `print`, blocks.
- Functions with default parameters.
- Classes with attributes, methods, constructors, `this`, `public`/`private`, single inheritance.

A program is any mix of classes, functions and statements; the top-level statements are the program that runs.

### Typing and scoping rules

- Only widening is implicit: `char` to `int` to `float`. There are no casts.
- `bool` does not mix with numbers; conditions must be `bool`.
- `+` also joins strings; `%`, bitwise and shift operators need `int` or `char`.
- Classes and functions may be used before their definition; variables must be declared first.
- Each block opens a scope; inner names may shadow outer ones. There is no overloading.
- Default parameter values must be constants and come last.

## 4. Tokens

| Token | Lexeme | Description |
|---|---|---|
| `INT FLOAT BOOL CHAR STRING VOID` | `int float bool char string void` | Type names |
| `CONST` | `const` | Constant declaration |
| `CLASS` | `class` | Class declaration |
| `PUBLIC PRIVATE` | `public private` | Access modifiers |
| `THIS` | `this` | The current object |
| `NEW` | `new` | Object creation |
| `IF ELSE` | `if else` | Selection |
| `SWITCH CASE DEFAULT` | `switch case default` | Multi-way selection |
| `WHILE DO FOR` | `while do for` | Loops |
| `REPEAT UNTIL` | `repeat until` | Post-test loop |
| `BREAK CONTINUE RETURN` | `break continue return` | Jumps |
| `PRINT` | `print` | Output |
| `TRUE FALSE` | `true false` | Boolean literals |
| `ID` | `[A-Za-z_][A-Za-z0-9_]*` | Identifier |
| `INT_LIT` | `[0-9]+` | Integer literal (up to 2147483647) |
| `FLOAT_LIT` | `2.5`, `1.5e2`, `1e5` | Float literal |
| `CHAR_LIT` | `'a'`, `'\n'` | Character literal |
| `STRING_LIT` | `"text"` | String literal on one line |
| `INC DEC` | `++ --` | Increment, decrement |
| `EQ NE LE GE` | `== != <= >=` | Comparison |
| `<` `>` | `< >` | Comparison |
| `AND OR` `!` | `&& \|\| !` | Logical operators |
| `+ - * / %` | same | Arithmetic |
| `& \| ^ ~` `SHL SHR` | `& \| ^ ~ << >>` | Bitwise operators and shifts |
| `=` | `=` | Assignment |
| `ADD_ASSIGN SUB_ASSIGN MUL_ASSIGN DIV_ASSIGN MOD_ASSIGN` | `+= -= *= /= %=` | Compound arithmetic assignment |
| `AND_ASSIGN OR_ASSIGN XOR_ASSIGN SHL_ASSIGN SHR_ASSIGN` | `&= \|= ^= <<= >>=` | Compound bitwise assignment |
| `.` | `.` | Member access |
| `; , : ( ) { }` | same | Punctuation |

Comments (`// …` and `/* … */`) and whitespace are skipped.

## 5. Symbol table

The table is a **tree of scopes**: global, class, function and block. Each scope maps names to symbols and points to its parent, so lookup walks outward; inside a class it also searches the base classes. Closed scopes are kept so the whole table can be printed.

| Column | Meaning |
|---|---|
| Name | Identifier |
| Kind | variable, constant, parameter, object, attribute, method, constructor, function, class |
| Type | Variable type or return type |
| Line | Line of declaration |
| Scope | Scope number and kind |
| Init | Has a value at declaration |
| Reads, Writes | How often it is read and assigned |
| Details | Parameters and defaults, access, `const` value, name used in quadruples |

It is extensible: a new kind is one value in `SymKind`, and new information is one field in `Symbol`.

## 6. Quadruples

Format `Op, Arg1, Arg2, Result`; `-` means unused. `$tN` are temporaries; `x#2` is the second variable named `x`.

| Quadruple | Description |
|---|---|
| `DECL type - v` | Create variable `v` with the default value of `type` |
| `ASSIGN a - r` | `r = a` |
| `ADD / SUB / MUL / DIV / MOD a b r` | `r = a op b` |
| `NEG a - r` | `r = -a` |
| `CONCAT a b r` | `r` = string `a` followed by `b` |
| `BAND / BOR / BXOR / SHL / SHR a b r` | Bitwise operation |
| `BNOT a - r` | `r = ~a` |
| `NOT a - r` | `r = !a` |
| `LT / GT / LE / GE / EQ / NE a b r` | `r` = result of the comparison |
| `ITOF a - r` | Convert int to float |
| `CTOI a - r` | Convert char to int |
| `CTOF a - r` | Convert char to float |
| `ITOC a - r` | Convert int to char (after `++`, `--` on a char) |
| `LABEL L` | Define label `L` |
| `JMP - - L` | Jump to `L` (the label is in the Result column) |
| `JZ c - L` | Jump to `L` if `c` is false |
| `JNZ c - L` | Jump to `L` if `c` is true |
| `PRINT a` | Output a value |
| `PRINTLN` | End the output line |
| `FUNC f` / `ENDFUNC f` | Start and end of a function or method body |
| `FPARAM type - p` | Receive the next argument into parameter `p` |
| `PARAM a` | Pass an argument to the next call |
| `CALL f n r` | Call `f` with the last `n` arguments; result in `r` |
| `RET a` | Return (with value `a` if given) |
| `HALT` | End of the program |

### Control-flow shapes

| Construct | Quadruples |
|---|---|
| `if (c) A else B` | `c; JZ c L1; A; JMP L2; LABEL L1; B; LABEL L2` |
| `while (c) A` | `LABEL L1; c; JZ c L2; A; JMP L1; LABEL L2` |
| `do A while (c);` | `LABEL L1; A; LABEL L2; c; JNZ c L1; LABEL L3` |
| `repeat A until (c);` | `LABEL L1; A; LABEL L2; c; JZ c L1; LABEL L3` |
| `for (i; c; s) A` | `i; LABEL L1; c; JZ c L3; A; LABEL L2; s; JMP L1; LABEL L3` |
| `switch (v)` | one `EQ v label t; JNZ t Li` per case, `JMP` default or end, then the bodies in order (so cases fall through) |
| `a && b` | `ASSIGN a t; JZ t L; ASSIGN b t; LABEL L` |

## 7. Classes and objects

### Syntax

```cpp
class Shape {                       // class declaration
    string name;                    // attribute
    private int id = 7;             // private attribute with initial value
    Shape() { name = "shape"; }     // constructor
    float area() { return 0.0; }    // method
}

class Rect : Shape {                // single inheritance
private:                            // access section
    float w, h;
public:
    Rect(float a, float b = 1.0) { w = a; this.h = b; }
    float area() { return w * h; }  // overrides Shape.area
}

Rect r = new Rect(2.0, 3.0);        // declaration and instantiation
Shape s = r;                        // a subclass object as its base class
r.name = "box";                     // modify an attribute
float a = r.area();                 // call a method
print(s.area(), a, r.name);         // prints 6 6 box
```

### Rules

- Objects are references; `Point p;` is empty until assigned with `new`.
- Members are public by default. Private members are visible only inside their class.
- Attributes start with default values.
- Method calls use the object's real class (dynamic dispatch).
- On `new`, the base class is initialized first. A base constructor runs only if all its parameters have defaults.

### Class-related tokens

| Token | Lexeme | Role |
|---|---|---|
| `CLASS` | `class` | Declares a class |
| `PUBLIC`, `PRIVATE` | `public`, `private` | Member access |
| `THIS` | `this` | Current object |
| `NEW` | `new` | Instantiation |
| `.` | `.` | Attribute access and method call |
| `:` | `:` | Base class, access sections |
| `ID` | names | Class names used as types |

### Class and object quadruples

| Quadruple | Description |
|---|---|
| `CLASS C base` | Start the description of class `C` (base `-` if none) |
| `FIELD type - f` | Attribute `f` of the class |
| `ENDCLASS C` | End of the description |
| `NEW C - r` | Allocate an object of `C` into `r` |
| `INIT o C` | Run the attribute initializers of class `C` on object `o` |
| `CTOR o C/n` | Run the constructor of `C` on `o` with `n` arguments |
| `GETF o f r` | `r = o.f` |
| `SETF a f o` | `o.f = a` |
| `CALLM o m/n r` | Call method `m` of `o` with `n` arguments |

### Example

Source:

```cpp
class Account {
    private float balance;
    int id = 7;
    Account(float start) { balance = start; }
    void deposit(float amount) { balance += amount; }
}
Account acc = new Account(100);
acc.deposit(5);
acc.id++;
```

Quadruples:

```text
#     Op        Arg1             Arg2           Result
0     CLASS     Account          -              -
1     FIELD     float            -              balance
2     FIELD     int              -              id
3     ENDCLASS  Account          -              -
4     ITOF      100              -              $t1
5     NEW       Account          -              $t2
6     INIT      $t2              Account        -
7     PARAM     $t1              -              -
8     CTOR      $t2              Account/1      -
9     DECL      Account          -              acc
10    ASSIGN    $t2              -              acc
11    ITOF      5                -              $t3
12    PARAM     $t3              -              -
13    CALLM     acc              deposit/1      -
14    GETF      acc              id             $t4
15    ADD       $t4              1              $t5
16    SETF      $t5              id             acc
17    HALT      -                -              -
18    FUNC      Account.<init>   -              -
19    SETF      7                id             this
20    RET       -                -              -
21    ENDFUNC   Account.<init>   -              -
22    FUNC      Account.Account  -              -
23    FPARAM    float            -              start
24    SETF      start            balance        this
25    RET       -                -              -
26    ENDFUNC   Account.Account  -              -
27    FUNC      Account.deposit  -              -
28    FPARAM    float            -              amount
29    GETF      this             balance        $t6
30    ADD       $t6              amount         $t7
31    SETF      $t7              balance        this
32    RET       -                -              -
33    ENDFUNC   Account.deposit  -              -
```

## 8. Syntax error handling

The grammar has `error` productions so that parsing continues after a mistake and one run reports several errors.

| Where | Resynchronizes at |
|---|---|
| Statement | the next `;` |
| Block | the closing `}` |
| Class member | the next `;` |
| Class header | the class body |
| Class body | the closing `}` |
| `if`, `while`, `for`, `switch` header | the closing `)` |
| `switch` body (for example a bad `case`) | the closing `}` |

Messages name what was found and, where bison knows it, what was expected:

```text
line 3: syntax error: missing ';' at end of line (before 'x')
```

Bison notices a missing `;` only at the next token, usually on the next line. When a `;` would have fitted there and the token before could end a statement, the message says `missing ';'` and points at the line where the `;` belongs.

Lexical errors are just as specific:

- `empty char literal`, `unterminated char literal`, `char literal holds more than one character`
- `unterminated string`, `unterminated comment`
- `integer literal out of range`, `unexpected character`

`nova --tokens` prints the token stream, to show what the lexer produced.

## 9. Semantic checks

| Check | Severity |
|---|---|
| Redeclaration of a variable, parameter, function or member in the same scope | error |
| Duplicate class declaration | error |
| Undeclared variable, function, class, object, attribute or method | error |
| Type mismatch in assignment, initialization, return or operator (including attributes) | error |
| Condition that is not `bool` | error |
| Number and types of arguments of functions, methods and constructors | error |
| Variable used before it is initialized | error |
| Variable that may be uninitialized on some path | warning |
| Unused variable, constant, object or parameter; function never called (except `main`) | warning |

**Beyond the brief (bonus):**

- modifying a constant; constant without a value
- private member access
- `break`, `continue`, `return`, `this` in the wrong place; assignment to something that is not a variable
- `void` variables; wrong `return`; non-void function that can end without `return` (warning)
- unreachable code (warning); division by constant zero
- duplicate or non-constant `case` labels; two `default` labels; default parameter order and constancy
- undeclared or circular inheritance; override with a different signature; constructor name mismatch

**Type conversion (bonus):** only widening is implicit (`char → int → float`), and each conversion appears as a quadruple:

```text
float y = 2 + 1.5;      ITOF    2      -    $t1
                        ADD     $t1    1.5  $t2
                        DECL    float  -    y
                        ASSIGN  $t2    -    y
```

## 10. GUI (bonus)

`python gui/nova_gui.py [file]`: editor with line numbers and syntax highlighting, buttons to open, save and compile (F5), and tabs for quadruples, symbol table and errors. Error lines are highlighted, and selecting an error jumps to its line.

## 11. Testing

| Check | What it shows |
|---|---|
| `python3 tests/run_tests.py` (31 files) | Valid programs compile; each invalid file reports the expected line; each semantic file produces exactly its marked errors and warnings; executed quadruples print the expected output |
| `tools/difftest.py` | Random programs print the same when compiled by g++ and when their quadruples are executed |
| `tools/fuzz.py` | Thousands of damaged programs cause no crash or sanitizer report |

`tools/quadvm.py` is a small interpreter for our quadruples, written only for testing.

## 12. Limitations

- No arrays, pointers, casts, ternary operator, overloading or `super(...)`.
- With a syntax error, semantic analysis is not run.
- Initialization of attributes and of globals used inside functions is not tracked.
