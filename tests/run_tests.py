#!/usr/bin/env python3
"""Runs every test file against ./nova.   Usage: python3 tests/run_tests.py

tests/valid, tests/ta   parse with no errors ("parsed OK", exit 0)
tests/invalid           lexical / syntax errors at the line(s) named on the first line
"""
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
TESTS = ROOT / "tests"
NOVA = ROOT / ("nova.exe" if sys.platform == "win32" else "nova")


def run(path):
    return subprocess.run([str(NOVA), str(path)], capture_output=True, text=True, timeout=20)


def check_valid(path):
    r = run(path)
    if r.returncode or r.stdout.strip() != "parsed OK":
        return "expected parsed OK:\n" + r.stderr
    return None


def check_invalid(path):
    header = path.read_text().splitlines()[0]
    r = run(path)
    lines = [int(n) for n in re.findall(r"^line (\d+): (?:lexical|syntax) error", r.stderr, re.M)]
    if r.returncode != 1:
        return f"expected exit code 1, got {r.returncode}"
    if "end of input" in header:
        ok = "end of input" in r.stderr
    elif "lines" in header:
        wanted = [int(x) for x in re.search(r"lines ([\d ]+)", header).group(1).split()]
        ok = lines == wanted
    else:
        ok = bool(lines) and lines[0] == int(re.search(r"line (\d+)", header).group(1))
    return None if ok else f"header: {header}\ngot:\n{r.stderr}"


def main():
    suites = [("valid", "*.nv", check_valid), ("ta", "*.txt", check_valid),
              ("invalid", "*.nv", check_invalid)]
    total = failed = 0
    for folder, pattern, check in suites:
        for path in sorted((TESTS / folder).glob(pattern)):
            total += 1
            problem = check(path)
            if problem:
                failed += 1
                print(f"FAIL {folder}/{path.name}\n{problem.rstrip()}\n")
    print(f"{total - failed}/{total} passed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
