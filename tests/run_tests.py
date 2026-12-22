#!/usr/bin/env python3
"""Runs every test file against ./nova.   Usage: python3 tests/run_tests.py

tests/valid             compile with no errors
tests/ta                the same, except the ones listed in TA_ERRORS
tests/invalid           lexical / syntax errors at the line(s) on the first line
tests/semantic          exactly the errors and warnings marked in the comments
tests/run               the quadruples, executed, print what the .out file says
"""
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
TESTS = ROOT / "tests"
NOVA = ROOT / ("nova.exe" if sys.platform == "win32" else "nova")
QUADVM = ROOT / "tools" / "quadvm.py"


def compile_file(path, *options):
    return subprocess.run([str(NOVA), *options, str(path)], capture_output=True,
                          text=True, timeout=20)


def diagnostics(stderr, kinds):
    pattern = r"^line (\d+): (%s): (.*)$" % "|".join(kinds)
    return [(int(n), kind, msg) for n, kind, msg in re.findall(pattern, stderr, re.M)]


def check_clean(path):
    r = compile_file(path)
    if r.returncode or "== Quadruples ==" not in r.stdout:
        return "expected a clean compile:\n" + r.stderr
    return None


# ta-start: repo only
# course samples that contain a real semantic error: file -> (line, message)
TA_ERRORS = {"test6.txt": [(7, "'y' is used before being initialized")]}


def check_ta(path):
    expected = TA_ERRORS.get(path.name)
    if not expected:
        return check_clean(path)
    errors = diagnostics(compile_file(path).stderr,
                         ["lexical error", "syntax error", "semantic error"])
    got = [(n, msg) for n, _, msg in errors]
    return None if got == expected else f"expected {expected}, got {got}"


# ta-end
def check_invalid(path):
    header = path.read_text().splitlines()[0]
    r = compile_file(path)
    errors = diagnostics(r.stderr, ["lexical error", "syntax error"])
    lines = [n for n, _, _ in errors]
    if r.returncode != 1:
        return f"expected exit code 1, got {r.returncode}"
    if "end of input" in header:
        ok = "at end of input" in r.stderr
    elif "lines" in header:
        wanted = [int(x) for x in re.search(r"lines ([\d ]+)", header).group(1).split()]
        ok = lines == wanted
    else:
        ok = bool(lines) and lines[0] == int(re.search(r"line (\d+)", header).group(1))
    return None if ok else f"header: {header}\ngot:\n{r.stderr}"


def check_semantic(path):
    wanted = []
    for number, line in enumerate(path.read_text().splitlines(), 1):
        m = re.search(r"// expect-(error|warning): (.*)$", line)
        if m:
            kind = "semantic error" if m.group(1) == "error" else "warning"
            wanted.append((number, kind, m.group(2).strip()))
    r = compile_file(path)
    got = diagnostics(r.stderr, ["lexical error", "syntax error", "semantic error", "warning"])
    problems, unmatched = [], list(got)
    for line, kind, text in wanted:
        hit = next((g for g in unmatched if g[0] == line and g[1] == kind and text in g[2]), None)
        if hit:
            unmatched.remove(hit)
        else:
            problems.append(f"missing {kind} at line {line}: {text}")
    problems += [f"unexpected {k} at line {n}: {m}" for n, k, m in unmatched]
    if r.returncode != 1 or "== Quadruples ==" in r.stdout:
        problems.append("a program with errors must exit 1 and print no quadruples")
    return "\n".join(problems) or None


def check_run(path):
    r = compile_file(path, "--quads")
    if r.returncode:
        return r.stderr
    vm = subprocess.run([sys.executable, str(QUADVM)], input=r.stdout,
                        capture_output=True, text=True, timeout=60)
    expected = path.with_suffix(".out").read_text()
    if vm.returncode or vm.stdout != expected:
        return f"{vm.stderr}expected:\n{expected}got:\n{vm.stdout}"
    return None


def main():
    suites = [("valid", "*.nv", check_clean),
              ("ta", "*.txt", check_ta),
              ("invalid", "*.nv", check_invalid), ("semantic", "*.nv", check_semantic),
              ("run", "*.nv", check_run)]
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
