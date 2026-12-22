#!/usr/bin/env python3
"""Executes the quadruples printed by `nova --quads`.

Team test tool, not part of the compiler: running the quadruples and comparing
what the program prints is how we check that they are correct (ADR-007).

    ./nova --quads prog.nv | python3 tools/quadvm.py
"""
import math
import re
import sys

TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])\'|\S+')
ESCAPES = {"n": "\n", "t": "\t", "r": "\r", "0": "\0"}
DEFAULTS = {"int": 0, "float": 0.0, "bool": False, "char": "\0", "string": ""}


class VMError(Exception):
    pass


def wrap(n):
    """Wrap to a signed 32-bit int."""
    return (n + 2**31) % 2**32 - 2**31


def unescape(body):
    return re.sub(r"\\(.)", lambda m: ESCAPES.get(m.group(1), m.group(1)), body)


def parse(text):
    quads, started = [], False
    for line in text.splitlines():
        if line.startswith("== Quadruples"):
            started = True
            continue
        if not started:
            continue
        parts = TOKEN.findall(line)
        if len(parts) == 5 and parts[0].isdigit():
            quads.append(tuple("" if p == "-" else p for p in parts[1:]))
    if not quads:
        raise VMError("no quadruples found")
    return quads


class Object:
    def __init__(self, cls):
        self.cls = cls
        self.fields = {}


class VM:
    def __init__(self, quads, limit=2_000_000):
        self.quads = quads
        self.limit = limit
        self.labels, self.functions, self.classes = {}, {}, {}
        current = None
        for i, (op, a, b, r) in enumerate(quads):
            if op == "LABEL":
                self.labels[a] = i
            elif op == "FUNC":
                self.functions[a] = i
            elif op == "CLASS":
                current = self.classes[a] = {"base": b, "fields": []}
            elif op == "FIELD":
                current["fields"].append((a, r))
        self.globals = {}
        self.params = []
        self.output = []
        self.steps = 0

    # ---------- values ----------
    def value(self, operand, frame):
        c = operand[0]
        if c == '"':
            return unescape(operand[1:-1])
        if c == "'":
            return unescape(operand[1:-1])
        if c.isdigit() or (c == "-" and len(operand) > 1):
            return float(operand) if re.search(r"[.eEn]", operand) else int(operand)
        if operand in ("true", "false"):
            return operand == "true"
        if operand in frame:
            return frame[operand]
        if operand in self.globals:
            return self.globals[operand]
        raise VMError(f"read of unknown name {operand}")

    def assign(self, name, value, frame):
        if name not in frame and name in self.globals:
            self.globals[name] = value
        else:
            frame[name] = value

    @staticmethod
    def default(type_name):
        return DEFAULTS.get(type_name)

    @staticmethod
    def show(v):
        if isinstance(v, bool):
            return "true" if v else "false"
        if isinstance(v, float):
            return "%g" % v
        return str(v)

    def allocate(self, cls):
        obj, k = Object(cls), cls
        while k:
            for type_name, name in self.classes[k]["fields"]:
                obj.fields[name] = self.default(type_name)
            k = self.classes[k]["base"]
        return obj

    def method(self, cls, name):
        k = cls
        while k:
            if f"{k}.{name}" in self.functions:
                return f"{k}.{name}"
            k = self.classes[k]["base"]
        raise VMError(f"no method {cls}.{name}")

    @staticmethod
    def need_object(obj):
        if not isinstance(obj, Object):
            raise VMError("null object reference")
        return obj

    def arithmetic(self, op, x, y):
        is_float = isinstance(x, float)
        if op in ("DIV", "MOD") and y == 0:
            if not is_float:
                raise VMError("integer division by zero")
            return math.copysign(math.inf, x) if x else math.nan
        if op == "ADD":
            r = x + y
        elif op == "SUB":
            r = x - y
        elif op == "MUL":
            r = x * y
        elif op == "DIV":
            r = x / y if is_float else int(x / y)
        elif op == "MOD":
            r = x - y * int(x / y)
        elif op == "BAND":
            r = x & y
        elif op == "BOR":
            r = x | y
        elif op == "BXOR":
            r = x ^ y
        elif op == "SHL":
            r = x << (y & 31)
        else:
            r = x >> (y & 31)
        return r if is_float else wrap(r)

    COMPARE = {"LT": lambda x, y: x < y, "GT": lambda x, y: x > y,
               "LE": lambda x, y: x <= y, "GE": lambda x, y: x >= y,
               "EQ": lambda x, y: x == y, "NE": lambda x, y: x != y}
    ARITHMETIC = {"ADD", "SUB", "MUL", "DIV", "MOD", "BAND", "BOR", "BXOR", "SHL", "SHR"}

    # ---------- execution ----------
    def call(self, name, args, this=None, depth=0):
        if depth > 200:
            raise VMError("call depth limit")
        frame = {}
        if this is not None:
            frame["this"] = this
        return self.run(self.functions[name] + 1, frame, args, depth)

    def take(self, count):
        args = self.params[len(self.params) - count:]
        del self.params[len(self.params) - count:]
        return args

    def run(self, pc=0, frame=None, args=(), depth=0):
        frame = self.globals if frame is None else frame
        args = list(args)
        while pc < len(self.quads):
            op, a, b, r = self.quads[pc]
            pc += 1
            self.steps += 1
            if self.steps > self.limit:
                raise VMError("step limit (endless loop?)")
            val = lambda x: self.value(x, frame)
            if op in ("LABEL", "FIELD", "ENDCLASS", "CLASS"):
                continue
            elif op == "HALT" or op == "ENDFUNC":
                return None
            elif op == "DECL":
                frame[r] = self.default(a)
            elif op == "FPARAM":
                frame[r] = args.pop(0)
            elif op == "ASSIGN":
                self.assign(r, val(a), frame)
            elif op in self.ARITHMETIC:
                self.assign(r, self.arithmetic(op, val(a), val(b)), frame)
            elif op in self.COMPARE:
                x, y = val(a), val(b)
                if isinstance(x, Object) or isinstance(y, Object) or x is None or y is None:
                    same = x is y
                    self.assign(r, same if op == "EQ" else not same, frame)
                else:
                    self.assign(r, self.COMPARE[op](x, y), frame)
            elif op == "CONCAT":
                self.assign(r, val(a) + val(b), frame)
            elif op == "NEG":
                x = val(a)
                self.assign(r, -x if isinstance(x, float) else wrap(-x), frame)
            elif op == "NOT":
                self.assign(r, not val(a), frame)
            elif op == "BNOT":
                self.assign(r, wrap(~val(a)), frame)
            elif op == "ITOF":
                self.assign(r, float(val(a)), frame)
            elif op == "CTOI":
                self.assign(r, ord(val(a)), frame)
            elif op == "CTOF":
                self.assign(r, float(ord(val(a))), frame)
            elif op == "ITOC":
                self.assign(r, chr(val(a) & 255), frame)
            elif op == "JMP":
                pc = self.labels[r]
            elif op == "JZ":
                if not val(a):
                    pc = self.labels[r]
            elif op == "JNZ":
                if val(a):
                    pc = self.labels[r]
            elif op == "PRINT":
                self.output.append(self.show(val(a)))
            elif op == "PRINTLN":
                self.output.append("\n")
            elif op == "PARAM":
                self.params.append(val(a))
            elif op == "CALL":
                result = self.call(a, self.take(int(b)), depth=depth + 1)
                if r:
                    self.assign(r, result, frame)
            elif op == "CALLM":
                obj = self.need_object(val(a))
                name, count = b.split("/")
                result = self.call(self.method(obj.cls, name), self.take(int(count)),
                                   obj, depth + 1)
                if r:
                    self.assign(r, result, frame)
            elif op == "RET":
                return val(a) if a else None
            elif op == "NEW":
                self.assign(r, self.allocate(a), frame)
            elif op == "INIT":
                self.call(f"{b}.<init>", [], self.need_object(val(a)), depth + 1)
            elif op == "CTOR":
                cls, count = b.split("/")
                self.call(f"{cls}.{cls}", self.take(int(count)),
                          self.need_object(val(a)), depth + 1)
            elif op == "GETF":
                self.assign(r, self.need_object(val(a)).fields[b], frame)
            elif op == "SETF":
                self.need_object(val(r)).fields[b] = val(a)
            else:
                raise VMError(f"unknown quadruple {op}")
        return None

    def text(self):
        """Printed output: values on one line are separated by a space."""
        lines, current = [], []
        for item in self.output:
            if item == "\n":
                lines.append(" ".join(current))
                current = []
            else:
                current.append(item)
        return "".join(line + "\n" for line in lines)


def execute(listing):
    vm = VM(parse(listing))
    vm.run()
    return vm.text()


def main():
    try:
        sys.stdout.write(execute(sys.stdin.read()))
    except VMError as e:
        sys.exit(f"quadvm: {e}")


if __name__ == "__main__":
    main()
