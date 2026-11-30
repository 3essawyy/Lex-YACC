#!/usr/bin/env python3
"""Crash test: feed the compiler damaged programs. It may report any error it
likes, but it must never crash, hang or trip a sanitizer.

    python3 tools/fuzz.py [count]       (WSL / Linux)

Builds its own copy of the compiler with AddressSanitizer + UBSan.
"""
import os
import pathlib
import random
import re
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
TOKEN = re.compile(r'"[^"\n]*"|\'[^\'\n]*\'|\w+|//[^\n]*|\s+|\+\+|--|[-+*/%&|^<>=!]=|&&|\|\||<<|>>|.')
EXTRA = ["{", "}", "(", ")", ";", "class", "this", "new", "return", "break", "int", "void",
         "x", "Point", "=", ".", ",", ":", "else", "case", "switch", "const", "1", "2.5",
         "'c'", '"s"', "+", "@", "/*", '"', "public", "if", "for", "repeat", "until", "++"]


def mutate(source, r):
    tokens = TOKEN.findall(source)
    for _ in range(r.randint(1, 6)):
        if not tokens:
            break
        i = r.randrange(len(tokens))
        action = r.randrange(4)
        if action == 0:
            del tokens[i:i + r.randint(1, 4)]
        elif action == 1:
            tokens.insert(i, " " + r.choice(EXTRA) + " ")
        elif action == 2:
            tokens[i] = r.choice(tokens)
        else:
            j = r.randrange(len(tokens))
            tokens[i:i] = tokens[j:j + r.randint(1, 8)]
    return "".join(tokens)


def build(work):
    generated = [str(ROOT / "build" / "parser.tab.cpp"), str(ROOT / "build" / "lex.yy.cpp")]
    sources = [str(p) for p in sorted((ROOT / "src").glob("*.cpp"))]
    out = str(work / "nova-asan")
    subprocess.run(["g++", "-std=c++17", "-g", "-fsanitize=address,undefined",
                    "-fno-sanitize-recover=all", f"-I{ROOT / 'build'}", f"-I{ROOT / 'src'}",
                    "-o", out, *generated, *sources], check=True)
    return out


def main():
    count = int(sys.argv[1]) if len(sys.argv) > 1 else 2000
    seeds = [p.read_text(errors="replace")
             for p in sorted((ROOT / "tests").rglob("*")) if p.suffix in (".nv", ".txt")]
    env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0")
    with tempfile.TemporaryDirectory() as d:
        work = pathlib.Path(d)
        nova = build(work)
        for n in range(count):
            r = random.Random(n)
            # the first runs are the undamaged samples
            program = seeds[n] if n < len(seeds) else mutate(r.choice(seeds), r)
            (work / "in.nv").write_text(program)
            try:
                run = subprocess.run([nova, str(work / "in.nv")], capture_output=True,
                                     env=env, timeout=10)
                crashed = run.returncode not in (0, 1)
                detail = run.stderr.decode(errors="replace")[-3000:]
            except subprocess.TimeoutExpired:
                crashed, detail = True, "timeout"
            if crashed:
                keep = ROOT / "build" / f"fuzz-{n}.nv"
                keep.write_text(program)
                print(f"input {n} crashed the compiler, saved to {keep}\n{detail}")
                sys.exit(1)
    print(f"{count} inputs: no crash, hang or sanitizer report")


if __name__ == "__main__":
    main()
