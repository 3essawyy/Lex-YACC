# Nova: high-level design

The language specification: what the lexer and parser accept. Decisions behind it: [ADR-003](../decisions/ADR-003-language-design.md) (language), [ADR-004](../decisions/ADR-004-ast-for-phase2.md) (AST), [ADR-006](../decisions/ADR-006-semantic-rules.md) (semantic rules), [ADR-007](../decisions/ADR-007-quadruples.md) (quadruples), [ADR-005](../decisions/ADR-005-zero-conflicts.md) (zero conflicts). Requirements: [REQ-requirements.md](../RefrenceDocs/REQ-requirements.md).

> Status: implemented (Phase 1 and 2, 0 conflicts). Change this file and `src/` together.

## 1. Pipeline

![Nova architecture](architecture.png)

Source: [architecture.drawio](architecture.drawio). Simplified view:

```mermaid
flowchart LR
  SRC[source file] --> LEX[lexer.l] -- tokens --> PAR[parser.y] -- AST --> SEM[semantic.cpp<br/>+ symtab.cpp] -- checked AST --> Q[quads.cpp] --> OUT[quadruples]
  SEM --> TAB[symbol table]
  LEX & PAR & SEM -.-> ERR[diag.cpp: errors by line]
```

## 2. The language at a glance

```cpp
class Shape {                      // class with fields, constructor, methods
public:
    string name;
    Shape(string n) { this.name = n; }
    float area() { return 0.0; }
}

class Rect : Shape {               // single inheritance
    private float w, h;            // per-member access modifier
    public const int SIDES = 4;
    public Rect(float a, float b) { w = a; h = b; }
    public float area() { return w * h; }
    void scale(float k = 2.0) { this.w *= k; }   // default parameter
}

int count = 0;                     // top level: declarations, functions,
Rect r = new Rect(2.5, 4.0);       // classes and statements in any order
r.scale();
for (int i = 0; i < 3; i++) {
    if (r.area() > 10.0) break; else count += i;
}
repeat { count--; } until (count == 0);
print("area:", r.area());
```

**Program structure.** A program is a sequence of top-level items in any order: class declarations, function definitions, and statements (which include variable declarations). There is no required `main`.

**Scopes.** Every `{ … }` block opens a nested scope. Declarations may appear anywhere in a block (C++ style); this is a superset of the brief's "declared at the beginning of blocks" (REQ-05). Scope rules (shadowing, lookup) are enforced in Phase 2.

## 3. Tokens

The lexer returns one token per lexeme. Tokens with a value carry it in `yylval` (`%union`).

### 3.1 Keywords

| Group | Lexeme → token |
|---|---|
| Types | `int` INT · `float` FLOAT · `bool` BOOL · `char` CHAR · `string` STRING · `void` VOID |
| Declarations | `const` CONST |
| Classes | `class` CLASS · `public` PUBLIC · `private` PRIVATE · `this` THIS · `new` NEW |
| Selection | `if` IF · `else` ELSE · `switch` SWITCH · `case` CASE · `default` DEFAULT |
| Loops | `while` WHILE · `do` DO · `for` FOR · `repeat` REPEAT · `until` UNTIL |
| Jumps | `break` BREAK · `continue` CONTINUE · `return` RETURN |
| Other | `print` PRINT · `true` TRUE · `false` FALSE |

Keywords are reserved: they cannot be used as identifiers.

### 3.2 Identifiers and literals

| Token | Pattern | Value (`yylval`) | Examples |
|---|---|---|---|
| ID | `[A-Za-z_][A-Za-z0-9_]*` | `sval`: the name | `x`, `_tmp1`, `Point` |
| INT_LIT | `[0-9]+`, at most 2147483647 | `sval`: the digits | `0`, `42` |
| FLOAT_LIT | `[0-9]+\.[0-9]+([eE][+-]?[0-9]+)?` or `[0-9]+[eE][+-]?[0-9]+` | `sval`: the spelling | `2.5`, `1.5e2`, `1e5` |
| CHAR_LIT | `'` one char or one escape `\x` `'` | `sval`: raw text incl. quotes | `'A'`, `'\n'`, `'\''` |
| STRING_LIT | `"` chars or escapes `"`, on one line | `sval`: raw text incl. quotes | `"foo"`, `"a\"b"` |
| TRUE / FALSE | keywords | (none) | `true` |

Not supported (by choice): hex/octal literals, `.5` or `5.` floats, multi-line strings. Literals keep their source spelling all the way into the quadruples.

### 3.3 Operators and punctuation

Single-character tokens are returned as their own character code (bison style, e.g. `'+'`); multi-character ones have names.

| Category | Lexemes (token) |
|---|---|
| Arithmetic | `+` `-` `*` `/` `%` |
| Increment / decrement | `++` INC · `--` DEC (prefix and postfix) |
| Relational | `<` `>` · `<=` LE · `>=` GE · `==` EQ · `!=` NE |
| Logical | `&&` AND · `\|\|` OR · `!` |
| Bitwise | `&` `\|` `^` `~` · `<<` SHL · `>>` SHR |
| Assignment | `=` · `+=` ADD_ASSIGN · `-=` SUB_ASSIGN · `*=` MUL_ASSIGN · `/=` DIV_ASSIGN · `%=` MOD_ASSIGN · `&=` AND_ASSIGN · `\|=` OR_ASSIGN · `^=` XOR_ASSIGN · `<<=` SHL_ASSIGN · `>>=` SHR_ASSIGN |
| Member access | `.` |
| Punctuation | `;` `,` `:` `(` `)` `{` `}` |

`:` is used by `case x:`, `default:`, `public:`/`private:` sections and inheritance `class B : A`.

### 3.4 Skipped input and lexical errors

| Input | Handling |
|---|---|
| Whitespace `[ \t\r\n]` | skipped. `\r` is included so Windows (CRLF) files work |
| `// …` to end of line | skipped |
| `/* … */` | skipped, may span lines (line counter keeps counting) |
| Unterminated `/*` | `unterminated comment` (reported on the line where it opened) |
| Unterminated `"…` | `unterminated string`; the rest of the line is skipped |
| Bad char literal: `''`, `'a` (no closing quote), `'ab'` | `empty char literal` / `unterminated char literal` (stops before `;`) / `char literal holds more than one character`; passed on as a char literal so the parser adds no second error |
| Integer above 2147483647 | `integer literal out of range` |
| Any other character | `unexpected character 'c'`; the character is skipped and scanning continues |

Longest match wins (`<<=` before `<<` before `<`), and keyword rules come before the ID rule, so `int` is INT but `integer` is ID.

## 4. Grammar

Notation is bison's: `%empty` = ε, quoted chars are single-char tokens. Start symbol: `program`.

The listings below omit the `error` productions used for recovery; those are listed in section 8.

### 4.1 Program, types, declarations

```yacc
program     : %empty | program top_item ;
top_item    : class_decl | func_def | stmt ;

type_spec   : INT | FLOAT | BOOL | CHAR | STRING | VOID | ID ;      /* ID = class name */
decl_core   : type_spec declarator_list
            | CONST type_spec declarator_list ;
var_decl    : decl_core ';' ;
declarator_list : declarator | declarator_list ',' declarator ;
declarator  : ID | ID '=' assign_expr ;
```

### 4.2 Functions

```yacc
func_def    : type_spec ID '(' params_opt ')' block ;
params_opt  : %empty | param_list ;
param_list  : param | param_list ',' param ;
param       : type_spec ID
            | type_spec ID '=' assign_expr ;                         /* default value */
```

### 4.3 Classes and objects

```yacc
class_decl  : CLASS ID '{' member_list '}'
            | CLASS ID ':' ID '{' member_list '}' ;                 /* single inheritance */
member_list : %empty | member_list member ;
member      : access ':'                                            /* C++ section: public: */
            | access_opt var_decl                                   /* field(s) */
            | access_opt func_def                                   /* method */
            | access_opt ctor_def ;                                 /* constructor */
access      : PUBLIC | PRIVATE ;
access_opt  : %empty | access ;
ctor_def    : ID '(' params_opt ')' block ;
```

Objects are ordinary declarations whose type is a class name: `Point p;` or `Point p = new Point(1, 2);`. Member access and method calls are postfix expressions (`p.x`, `p.move(1)`, `this.x`); see 4.5.

### 4.4 Statements

```yacc
stmt        : var_decl
            | expr ';'
            | ';'                                                   /* empty statement */
            | block
            | IF '(' expr ')' stmt %prec IFX
            | IF '(' expr ')' stmt ELSE stmt
            | WHILE '(' expr ')' stmt
            | DO stmt WHILE '(' expr ')' ';'
            | REPEAT stmt UNTIL '(' expr ')' ';'
            | FOR '(' for_init ';' expr_opt ';' expr_opt ')' stmt
            | SWITCH '(' expr ')' '{' case_list '}'
            | BREAK ';' | CONTINUE ';'
            | RETURN ';' | RETURN expr ';'
            | PRINT '(' args_opt ')' ';' ;
block       : '{' stmt_list '}' ;
stmt_list   : %empty | stmt_list stmt ;
for_init    : %empty | expr | decl_core ;                           /* for (int i = 0; ...) */
expr_opt    : %empty | expr ;
case_list   : %empty | case_list case_clause ;
case_clause : CASE expr ':' stmt_list
            | DEFAULT ':' stmt_list ;
```

A case body is a statement list, so both `case 1: x++; break;` and `case 1: { x++; break; }` work.

### 4.5 Expressions

One nonterminal per precedence level, lowest first (the `E → E + T | T` technique from the lectures). Left recursion gives left associativity; assignment recurses on the right, so it is right-associative.

```yacc
expr        : assign_expr ;
assign_expr : or_expr
            | unary_expr assign_op assign_expr ;
assign_op   : '=' | ADD_ASSIGN | SUB_ASSIGN | MUL_ASSIGN | DIV_ASSIGN | MOD_ASSIGN
            | AND_ASSIGN | OR_ASSIGN | XOR_ASSIGN | SHL_ASSIGN | SHR_ASSIGN ;
or_expr     : and_expr   | or_expr OR and_expr ;
and_expr    : bor_expr   | and_expr AND bor_expr ;
bor_expr    : xor_expr   | bor_expr '|' xor_expr ;
xor_expr    : band_expr  | xor_expr '^' band_expr ;
band_expr   : eq_expr    | band_expr '&' eq_expr ;
eq_expr     : rel_expr   | eq_expr EQ rel_expr | eq_expr NE rel_expr ;
rel_expr    : shift_expr | rel_expr '<' shift_expr | rel_expr '>' shift_expr
                         | rel_expr LE shift_expr  | rel_expr GE shift_expr ;
shift_expr  : add_expr   | shift_expr SHL add_expr | shift_expr SHR add_expr ;
add_expr    : mul_expr   | add_expr '+' mul_expr   | add_expr '-' mul_expr ;
mul_expr    : unary_expr | mul_expr '*' unary_expr | mul_expr '/' unary_expr
                         | mul_expr '%' unary_expr ;
unary_expr  : postfix_expr
            | INC unary_expr | DEC unary_expr
            | '-' unary_expr | '+' unary_expr | '!' unary_expr | '~' unary_expr ;
postfix_expr: primary
            | postfix_expr INC | postfix_expr DEC
            | postfix_expr '.' ID                                    /* member access */
            | postfix_expr '(' args_opt ')' ;                        /* call */
primary     : ID | THIS | INT_LIT | FLOAT_LIT | CHAR_LIT | STRING_LIT | TRUE | FALSE
            | '(' expr ')'
            | NEW ID '(' args_opt ')' ;                              /* object creation */
args_opt    : %empty | arg_list ;
arg_list    : assign_expr | arg_list ',' assign_expr ;
```

| Level (low → high) | Operators | Assoc. |
|---|---|---|
| 1 | `=` and all compound assignments | right |
| 2 | `\|\|` | left |
| 3 | `&&` | left |
| 4 | `\|` | left |
| 5 | `^` | left |
| 6 | `&` | left |
| 7 | `==` `!=` | left |
| 8 | `<` `>` `<=` `>=` | left |
| 9 | `<<` `>>` | left |
| 10 | `+` `-` | left |
| 11 | `*` `/` `%` | left |
| 12 | prefix `++ -- - + ! ~` | right |
| 13 | postfix `++ --`, `.member`, call `( )` | left |

Same order as C, so `(i & 1) == 0` needs its parentheses exactly as in C.

## 5. Why the grammar has no conflicts

| Spot | Potential conflict | How it is resolved |
|---|---|---|
| Dangling else | `if (a) if (b) s1 else s2` | `%precedence IFX` < `%precedence ELSE`: `else` binds to the nearest `if` (same as calc3) |
| Declaration vs expression | `Point p;` vs `p = 3;` both start with ID | After the first ID, the next token decides: another ID means a type (declaration); anything else means an expression. One token of lookahead is enough, so class names need no special lexer token |
| Variable vs function | `int x = 1;` vs `int f() {…}` | Both start `type_spec ID`; `(` means function |
| Field vs constructor | `Point p;` vs `Point(int a) {…}` in a class | ID followed by `(` is a constructor; ID followed by ID is a type |
| Section vs modifier | `public:` vs `public int x;` | `:` after the keyword means a section |
| Assignment target | `a = b` vs `a + b` | Left side is a `unary_expr` (ANSI C technique); checking that it really is assignable (a variable or `obj.field`) is a Phase 2 semantic check |
| `class A {…};` | trailing `;` | Parsed as an empty statement, so both `}` and `};` work |

`%expect 0` in `parser.y` makes any new conflict fail the build.

## 6. Accepted by the parser, rejected by the semantic pass

The grammar is deliberately permissive where a context-free rule cannot decide. The semantic pass rejects:

- `void` variables or parameters; a constructor whose name differs from its class.
- Assignment or `++`/`--` on something that is not assignable (`3 = x`, `f() = 1`).
- `break`/`continue` outside a loop/switch; a `return` that does not match the function; `this` outside a class.
- Default parameters followed by non-default ones; `const` without an initializer.
- Non-constant or duplicate `case` labels.
- All REQ-20…REQ-27 checks (types, declarations, initialization, classes, members, arguments).

Typing, scoping and object rules: [ADR-006](../decisions/ADR-006-semantic-rules.md) (summarized in the report).

## 7. Not supported (by choice)

Arrays, pointers, ternary `?:`, casts, the comma operator, nested functions or classes, multiple inheritance, function prototypes, `Point p(1,2);` constructor syntax (use `new`), `new Point` without parentheses, `else if` as one keyword (`else if (…)` works as `else` + `if` statement).

## 8. Output and errors

`nova [--symbols] [--quads] [--tokens] [file]` prints errors and warnings on stderr, ordered by line, and the symbol table and quadruples on stdout. `--tokens` first prints the token stream (line, token name, source text). Exit code 0 = compiled, 1 = errors, 2 = usage or file problem.

**Syntax error messages.** `unexpected X, expecting Y (near 'tok')`; the expected list is shown only when it has at most 4 tokens. Bison notices an error only at the next token, often on the next line. When a `;` would have been accepted there, the token before can end a statement (not `;` `{` `}` `:` `else` `do` `repeat`), and the bad token is on a later line or is the end of input, the message is `missing ';' at end of line (before 'tok')`, on the previous token's line (`yyreport_syntax_error`, `parse.error custom`).

**Syntax error recovery (REQ-14).** `error` productions let parsing continue:

| Rule | Resynchronizes at |
|---|---|
| `stmt : error ';'` | next `;` |
| `block : '{' stmt_list error '}'` | closing `}` |
| `member : error ';'` | next `;` |
| `class_decl : CLASS error '{' member_list '}'` | class body |
| `IF / WHILE / FOR / SWITCH '(' error ')'` | closing `)` |

With any lexical or syntax error the semantic pass is skipped.

## 9. Requirement coverage

| Requirement | Construct (section) | Own sample |
|---|---|---|
| REQ-01 variables, constants | `var_decl`, `CONST` (4.1) | `tests/valid/01_declarations.nv` |
| REQ-02 expressions | 4.5 | `tests/valid/02_expressions.nv` |
| REQ-03 assignment | `assign_expr` (4.5) | `tests/valid/02_expressions.nv` |
| REQ-04 if/while/repeat/for/switch | 4.4 (+ do-while) | `tests/valid/03_control_flow.nv` |
| REQ-05 nested scopes | `block` (4.4) | `tests/valid/04_scopes.nv` |
| REQ-06 functions | `func_def`, default params (4.2) | `tests/valid/05_functions.nv` |
| REQ-07 classes, fields, methods | `class_decl` (4.3) | `tests/valid/06_classes.nv` |
| REQ-08 objects, `.`, method calls | declarations + `postfix_expr` (4.3, 4.5) | `tests/valid/06_classes.nv` |
| REQ-09 constructors (bonus) | `ctor_def`, `NEW` (4.3, 4.5) | `tests/valid/06_classes.nv` |
| REQ-13, REQ-28 quadruples, conversions | [ADR-007](../decisions/ADR-007-quadruples.md) | `tests/run/` |
| REQ-14 syntax error handler | 8 | `tests/invalid/11_many_errors.nv`, `13_missing_semicolon_at_end.nv` |
| REQ-10 lexical errors | 3.4 | `tests/invalid/03`, `04`, `05`, `12_char_literals.nv` |
| REQ-12, REQ-20…27, REQ-29 symbol table and checks | [ADR-006](../decisions/ADR-006-semantic-rules.md) | `tests/semantic/` |

The TA discussion tests in `tests/ta/` are an extra sanity check (all 6 parse with the validated draft), not the spec.
