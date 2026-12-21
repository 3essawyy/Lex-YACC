# ADR-006: Nova's semantic rules

- **Status:** Accepted (chosen by Claude while the user was away; review)
- **Date:** 2026-11-30
- **Related:** REQ-12, REQ-20 … REQ-29, T-008, T-009

## Context
The brief lists what to check but not the language's typing or object rules. These choices decide which programs are accepted.

## Decision

**Types**
- Implicit conversion only widens: `char → int → float`. Narrowing is an error. There are no casts.
- `bool` never mixes with numbers; conditions (`if`, `while`, `until`, `for`) must be `bool`.
- `+` also joins two strings. `%`, bitwise and shift operators need `int`/`char`.
- Arithmetic on `char` is done as `int`, so `c += 1` is an error (int into char) while `c++` is allowed.
- `char` holds 0…255; `int` is 32-bit and wraps.
- A subclass object can be stored where the base class is expected, not the reverse.

**Names and scopes**
- Classes and functions may be used before their definition; variables must be declared first. A function sees only the globals declared above it.
- Shadowing in an inner scope is allowed; redeclaring in the same scope is not. A function body shares the parameters' scope.
- No overloading.

**Initialization**
- Variables are tracked along every path: never assigned → **error**, assigned on only some paths → **warning**.
- A global that some function assigns, and any global read inside a function, is not reported (call order is unknown).
- Attributes have default values (0, 0.0, false, `'\0'`, "", null), so they are not tracked.
- Unused variables, constants, objects and parameters are **warnings**. So is a function that is never called (added 2026-12-21), except `main` (nothing has to call it) and methods (a class's interface).

**Classes**
- Objects are references. `Point p;` declares an empty reference, so using `p.x` before `new` is "used before initialized".
- Members are public unless marked or placed under `private:`. Private members are visible only inside the declaring class.
- A method that overrides must keep the signature; dispatch is by the object's real class. Attributes cannot be redeclared in a subclass.
- On `new`, each class from the base down runs its attribute initializers, then its constructor. A base constructor is called only if all its parameters have defaults (Nova has no `super(...)`).

**Functions**
- Default values must be constants and must come last. `main` is not called automatically.

**Errors**
- All errors are collected and printed by line. With any lexical or syntax error, semantic analysis is skipped (the tree is incomplete). With any error, no quadruples are printed.

## Consequences
- The TA test `test6.txt` is rejected: it passes the never-assigned `y` to a function. That is the intended behaviour.
- Stricter than C: `int x = (a == 0);` and `if (n)` are errors.
- Not detected: calling a function before a global it reads has been declared; a null reference stored in an attribute.

## Alternatives considered
C-like implicit conversions (weaker checks, little to show for REQ-21); treating any uninitialized path as an error (rejects reasonable programs).
