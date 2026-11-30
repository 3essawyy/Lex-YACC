#!/usr/bin/env python3
"""Differential test: random programs run two ways must print the same.

Each random program is written twice, as Nova and as C++. The C++ one is
compiled with g++; the Nova one goes through `nova --quads` and quadvm.py.

    python3 tools/difftest.py [count]       (WSL / Linux, after `make`)
"""
import pathlib
import random
import subprocess
import sys
import tempfile

import quadvm

ROOT = pathlib.Path(__file__).resolve().parent.parent
INTS = ["a", "b", "c", "d"]
FLOATS = ["x", "y"]
BOOLS = ["p", "q"]


class Gen:
    """Builds statements as (nova, cpp) pairs. Only constructs whose C++
    behaviour is fully defined are generated: no side effects inside larger
    expressions (C++ leaves their order open), no division by zero."""

    def __init__(self, seed):
        self.r = random.Random(seed)
        self.loop_id = 0

    def both(self, text):
        return text, text

    def int_expr(self, depth=0):
        r = self.r
        if depth > 2 or r.random() < 0.35:
            return self.both(r.choice(INTS + [str(r.randint(0, 50)), "(ch + 0)", "obj.n"]))
        kind = r.randrange(7)
        a = self.int_expr(depth + 1)
        if kind == 0:
            b = self.int_expr(depth + 1)
            op = r.choice(["+", "-", "*", "&", "|", "^"])
            return f"({a[0]} {op} {b[0]})", f"({a[1]} {op} {b[1]})"
        if kind == 1:
            op, n = r.choice(["/", "%"]), r.randint(1, 9)
            return f"({a[0]} {op} {n})", f"({a[1]} {op} {n})"
        if kind == 2:
            op, n = r.choice(["<<", ">>"]), r.randint(0, 5)
            return f"({a[0]} {op} {n})", f"({a[1]} {op} {n})"
        if kind == 3:
            op = r.choice(["-", "~", "+"])
            return f"({op} {a[0]})", f"({op} {a[1]})"
        if kind == 4:
            b = self.int_expr(depth + 1)
            return f"mix({a[0]}, {b[0]})", f"mix({a[1]}, {b[1]})"
        if kind == 5:
            return f"mix({a[0]})", f"mix({a[1]})"
        return f"obj.plus({a[0]})", f"obj->plus({a[1]})"

    def float_expr(self, depth=0):
        r = self.r
        if depth > 2 or r.random() < 0.4:
            return self.both(r.choice(FLOATS + ["1.5", "0.25", "3.0"]))
        a = self.float_expr(depth + 1)
        b = self.int_expr(2) if r.random() < 0.3 else self.float_expr(depth + 1)
        op = r.choice(["+", "-", "*"])
        return f"({a[0]} {op} {b[0]})", f"({a[1]} {op} {b[1]})"

    def bool_expr(self, depth=0):
        r = self.r
        if depth > 2 or r.random() < 0.25:
            return self.both(r.choice(BOOLS + ["true", "false"]))
        kind = r.randrange(4)
        if kind == 0:
            make = r.choice([self.int_expr, self.float_expr])
            a, b = make(depth + 1), make(depth + 1)
            op = r.choice(["<", ">", "<=", ">=", "==", "!="])
            return f"({a[0]} {op} {b[0]})", f"({a[1]} {op} {b[1]})"
        a = self.bool_expr(depth + 1)
        if kind == 1:
            return f"(!{a[0]})", f"(!{a[1]})"
        b = self.bool_expr(depth + 1)
        if r.random() < 0.3:               # a side effect that short circuit may skip
            v = r.choice(INTS)
            b = f"(++{v} > 3)", f"(++{v} > 3)"
        op = "&&" if kind == 2 else "||"
        return f"({a[0]} {op} {b[0]})", f"({a[1]} {op} {b[1]})"

    def simple(self):
        r = self.r
        kind = r.randrange(8)
        if kind == 0:
            v, e = r.choice(INTS + ["obj.n"]), self.int_expr()
            op = r.choice(["=", "+=", "-=", "*=", "&=", "|=", "^="])
            return (f"{v} {op} {e[0]};",
                    f"{v.replace('.', '->')} {op} {e[1]};")
        if kind == 1:
            v, e = r.choice(FLOATS), self.float_expr()
            op = r.choice(["=", "+=", "-="])
            return f"{v} {op} {e[0]};", f"{v} {op} {e[1]};"
        if kind == 2:
            v, e = r.choice(BOOLS), self.bool_expr()
            return f"{v} = {e[0]};", f"{v} = {e[1]};"
        if kind == 3:
            v, op = r.choice(INTS + FLOATS + ["obj.n"]), r.choice(["++", "--"])
            text = f"{v}{op};" if r.random() < 0.5 else f"{op}{v};"
            return text, text.replace(".", "->") if "obj" in v else text
        if kind == 4:
            v, w = r.sample(INTS, 2)
            op = r.choice(["++", "--"])
            text = f"{v} = {w}{op};" if r.random() < 0.5 else f"{v} = {op}{w};"
            return self.both(text)
        if kind == 5:
            return self.both(r.choice(["ch++;", "ch--;"]))
        if kind == 6:
            v, e = r.choice(INTS), self.int_expr()
            return f"obj.add({e[0]});", f"obj->add({e[1]});"
        e = self.int_expr()
        return f"print({e[0]});", f"print({e[1]});"

    def block(self, depth, in_loop):
        parts = [self.statement(depth, in_loop) for _ in range(self.r.randint(1, 3))]
        return ("{ " + " ".join(p[0] for p in parts) + " }",
                "{ " + " ".join(p[1] for p in parts) + " }")

    def statement(self, depth=0, in_loop=False):
        r = self.r
        if depth > 2 or r.random() < 0.55:
            return self.simple()
        kind = r.randrange(7 if in_loop else 6)
        if kind == 0:
            c, then = self.bool_expr(), self.block(depth + 1, in_loop)
            if r.random() < 0.5:
                other = self.block(depth + 1, in_loop)
                return (f"if ({c[0]}) {then[0]} else {other[0]}",
                        f"if ({c[1]}) {then[1]} else {other[1]}")
            return f"if ({c[0]}) {then[0]}", f"if ({c[1]}) {then[1]}"
        if kind in (1, 2, 3):
            self.loop_id += 1
            i, n, body = f"i{self.loop_id}", r.randint(1, 4), self.block(depth + 1, True)
            if kind == 1:
                head = f"for (int {i} = 0; {i} < {n}; {i}++) "
                return head + body[0], head + body[1]
            if kind == 2:        # the counter moves first, so continue is safe
                head = f"int {i} = 0; while ({i} < {n}) {{ {i}++; "
                return head + body[0] + " }", head + body[1] + " }"
            head = f"int {i} = 0; repeat {{ {i}++; "
            return (head + body[0] + f" }} until ({i} >= {n});",
                    f"int {i} = 0; do {{ {i}++; " + body[1] + f" }} while (!({i} >= {n}));")
        if kind == 4:
            e = self.int_expr()
            cases = []
            for label in r.sample(range(4), r.randint(1, 4)):
                s = self.statement(depth + 1, in_loop)
                end = " break;" if r.random() < 0.6 else ""
                cases.append((f"case {label}: {{ {s[0]}{end} }}", f"case {label}: {{ {s[1]}{end} }}"))
            s = self.simple()
            cases.append((f"default: {{ {s[0]} }}", f"default: {{ {s[1]} }}"))
            return (f"switch ({e[0]} & 3) {{ " + " ".join(c[0] for c in cases) + " }",
                    f"switch ({e[1]} & 3) {{ " + " ".join(c[1] for c in cases) + " }")
        if kind == 5:
            return self.block(depth + 1, in_loop)
        c = self.bool_expr()
        jump = r.choice(["break", "continue"])
        return f"if ({c[0]}) {jump};", f"if ({c[1]}) {jump};"

    def program(self):
        r = self.r
        init = [f"int {v} = {r.randint(-20, 20)};" for v in INTS]
        init += [f"float {v} = {r.randint(0, 9)}.5;" for v in FLOATS]
        init += [f"bool {v} = {r.choice(['true', 'false'])};" for v in BOOLS]
        init.append("char ch = 'm';")
        body = [self.statement() for _ in range(12)]
        report = "print(a, b, c, d); print(x, y); print(p, q, ch + 0, obj.n);"
        k = r.randint(1, 9)

        nova = ["class Box { int n; Box(int s) { n = s; }",
                "  void add(int v) { n += v & 255; }",
                "  int plus(int v) { return v + n; } }",
                f"int mix(int u, int w = {k}) {{ return (u ^ w) + w; }}",
                *init, f"Box obj = new Box({k});", *(s[0] for s in body), report]
        cpp = ["#include <iostream>",
               "void print() { std::cout << '\\n'; }",
               "template<class T> void show(const T &v) { std::cout << v; }",
               "void show(bool v) { std::cout << (v ? \"true\" : \"false\"); }",
               "template<class T, class... R> void print(T v, R... rest) {",
               "  show(v); if (sizeof...(rest)) std::cout << ' '; print(rest...); }",
               "struct Box { int n; Box(int s) { n = s; }",
               "  void add(int v) { n += v & 255; }",
               "  int plus(int v) { return v + n; } };",
               f"int mix(int u, int w = {k}) {{ return (u ^ w) + w; }}",
               "int main() {", *(s.replace("float", "double").replace("char ch", "unsigned char ch")
                 for s in init),
               f"Box *obj = new Box({k});", *(s[1] for s in body),
               report.replace("obj.n", "obj->n"), "return 0; }"]
        # objects are pointers in C++
        return "\n".join(nova) + "\n", "\n".join(cpp).replace("obj.", "obj->") + "\n"


def run_one(seed, work):
    nova_src, cpp_src = Gen(seed).program()
    (work / "p.nv").write_text(nova_src)
    (work / "p.cpp").write_text(cpp_src)
    # -fwrapv: signed overflow wraps, as it does in quadvm
    built = subprocess.run(["g++", "-std=c++17", "-fwrapv", "-w", "-o", str(work / "p"),
                            str(work / "p.cpp")], capture_output=True, text=True)
    if built.returncode:
        return "g++ failed (generator bug):\n" + built.stderr[:800]
    expected = subprocess.run([str(work / "p")], capture_output=True, text=True,
                              timeout=20).stdout.replace("-nan", "nan")  # NaN sign varies
    r = subprocess.run([str(ROOT / "nova"), "--quads", str(work / "p.nv")],
                       capture_output=True, text=True, timeout=20)
    if r.returncode:
        return "nova rejected the program:\n" + r.stderr[:800]
    try:
        actual = quadvm.execute(r.stdout)
    except quadvm.VMError as e:
        return f"quadvm: {e}"
    if actual != expected:
        return f"outputs differ\n--- g++\n{expected[:600]}--- quads\n{actual[:600]}"
    return None


def main():
    count = int(sys.argv[1]) if len(sys.argv) > 1 else 200
    with tempfile.TemporaryDirectory() as d:
        work = pathlib.Path(d)
        for seed in range(count):
            problem = run_one(seed, work)
            if problem:
                keep = ROOT / "build" / f"difftest-{seed}.nv"
                keep.write_text((work / "p.nv").read_text())
                print(f"seed {seed}: {problem}\nprogram saved to {keep}")
                sys.exit(1)
    print(f"{count} random programs: g++ and quadruple outputs identical")


if __name__ == "__main__":
    main()
