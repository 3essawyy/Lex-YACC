#!/usr/bin/env python3
"""Nova compiler GUI (bonus): edit a program, compile it, and browse
the quadruples, symbol table and errors. Run executes the quadruples with the
test interpreter tools/quadvm.py. Uses only Python's standard library.

    python gui/nova_gui.py [source-file]

The GUI runs the real compiler: nova.exe (Windows build) or ./nova if present,
otherwise ./nova through WSL.
"""
import os
import pathlib
import re
import subprocess
import sys
import tempfile
import tkinter as tk
from tkinter import filedialog, messagebox, ttk

ROOT = pathlib.Path(__file__).resolve().parent.parent
TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])\'|\S+')
SYMBOL = re.compile(r"^(\S+)\s+(\S+)\s+(\S+)\s+(\d+)\s+(#\d+ .*?)\s+(yes|no|-)\s+"
                    r"(\d+|-)\s+(\d+|-)\s*(.*)$")
DIAGNOSTIC = re.compile(r"^line (\d+): (lexical error|syntax error|semantic error|warning): (.*)$")

# syntax highlighting; the keyword list matches src/lexer.l
KEYWORDS = ("int float bool char string void const class public private this new if else "
            "while do for repeat until switch case default break continue return print "
            "true false").split()
# one pass, leftmost match wins, so a keyword inside a comment or string stays plain
HIGHLIGHT = re.compile(
    r"(?P<comment>//[^\n]*|/\*.*?(?:\*/|\Z))"
    r"|(?P<string>\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*')"
    r"|(?P<keyword>\b(?:%s)\b)"
    r"|(?P<number>\b\d+(?:\.\d+)?(?:[eE][+-]?\d+)?\b)" % "|".join(KEYWORDS), re.S)
COLOURS = {"comment": "#6a737d", "string": "#0a7d28", "keyword": "#0033b3", "number": "#a34f00"}


def highlight_spans(source):
    """(kind, start, end) character offsets of everything to colour."""
    return [(m.lastgroup, m.start(), m.end()) for m in HIGHLIGHT.finditer(source)]


SAMPLE = """class Counter {
    int count;
    Counter(int start) { count = start; }
    void add(int n = 1) { count += n; }
}

Counter c = new Counter(5);
c.add();
float total = c.count * 2.5;
print(total);
"""


def compiler_command():
    """The command that runs the compiler, or None if there is no build."""
    if sys.platform == "win32":
        if (ROOT / "nova.exe").exists():
            return [str(ROOT / "nova.exe")]
        if (ROOT / "nova").exists():
            return ["wsl.exe", "--cd", str(ROOT), "./nova"]
    elif (ROOT / "nova").exists():
        return [str(ROOT / "nova")]
    return None


def compile_source(source):
    """Returns (exit code, quad rows, symbol rows, diagnostic rows, raw text)."""
    command = compiler_command()
    if command is None:
        raise RuntimeError("The compiler is not built yet. Run `make` (see the top of the Makefile).")
    flags = getattr(subprocess, "CREATE_NO_WINDOW", 0)
    # the source goes through stdin, so no path has to be translated for WSL
    with tempfile.TemporaryFile() as f:
        f.write(source.encode("utf-8"))
        f.seek(0)
        run = subprocess.run(command, stdin=f, capture_output=True, timeout=20,
                             creationflags=flags)
    out = run.stdout.decode("utf-8", errors="replace")
    err = run.stderr.decode("utf-8", errors="replace")
    quads, symbols, section = [], [], None
    for line in out.splitlines():
        if line.startswith("=="):
            section = "quads" if "Quadruples" in line else "symbols"
        elif section == "quads":
            parts = TOKEN.findall(line)
            if len(parts) == 5 and parts[0].isdigit():
                quads.append(parts)
        elif section == "symbols":
            m = SYMBOL.match(line)
            if m:
                symbols.append(list(m.groups()))
    diagnostics = [list(m.groups()) for m in map(DIAGNOSTIC.match, err.splitlines()) if m]
    return run.returncode, quads, symbols, diagnostics, out + err


def run_quads(listing):
    """Executes a quadruple listing. Returns (exit code, printed text or error)."""
    run = subprocess.run([sys.executable, str(ROOT / "tools" / "quadvm.py")],
                         input=listing.encode("utf-8"), capture_output=True, timeout=20,
                         env={**os.environ, "PYTHONIOENCODING": "utf-8"},
                         creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
    text = run.stdout if run.returncode == 0 else run.stderr
    return run.returncode, text.decode("utf-8", errors="replace").replace("\r\n", "\n")


class App:
    def __init__(self, root):
        self.root = root
        self.path = None
        root.title("Nova compiler")
        root.geometry("1280x720")

        bar = ttk.Frame(root, padding=4)
        bar.pack(fill="x")
        for text, command in (("Open (Ctrl+O)", self.open), ("Save (Ctrl+S)", self.save),
                              ("Compile (F5)", self.compile), ("Run (F6)", self.run)):
            ttk.Button(bar, text=text, command=command).pack(side="left", padx=2)
        self.status = ttk.Label(bar, text="Ready")
        self.status.pack(side="left", padx=12)

        panes = ttk.PanedWindow(root, orient="horizontal")
        panes.pack(fill="both", expand=True)

        left = ttk.Frame(panes)
        self.numbers = tk.Text(left, width=4, padx=4, state="disabled", takefocus=0,
                               background="#f0f0f0", foreground="#666666",
                               font=("Consolas", 11), borderwidth=0, wrap="none")
        self.numbers.pack(side="left", fill="y")
        scroll = ttk.Scrollbar(left, orient="vertical")
        scroll.pack(side="right", fill="y")
        self.editor = tk.Text(left, undo=True, wrap="none", font=("Consolas", 11), width=60)
        self.editor.pack(side="left", fill="both", expand=True)
        for kind, colour in COLOURS.items():
            self.editor.tag_configure(kind, foreground=colour)
        self.editor.tag_configure("error", background="#ffd6d6")
        self.editor.tag_configure("warning", background="#fff2c2")
        self.editor.tag_configure("jump", background="#cfe3ff")
        scroll.config(command=self.scroll_both)
        self.editor.config(yscrollcommand=lambda a, b: (scroll.set(a, b),
                                                        self.numbers.yview_moveto(a)))
        self.editor.bind("<<Modified>>", self.on_modified)
        panes.add(left, weight=2)

        self.tabs = ttk.Notebook(panes)
        self.quads = self.table("Quadruples", [("#", 50), ("Op", 90), ("Arg1", 130),
                                               ("Arg2", 130), ("Result", 130)])
        self.symbols = self.table("Symbol table", [
            ("Name", 90), ("Kind", 95), ("Type", 70), ("Line", 40), ("Scope", 150),
            ("Init", 40), ("Reads", 55), ("Writes", 55), ("Details", 260)])
        self.errors = self.table("Errors", [("Line", 50), ("Kind", 110), ("Message", 520)])
        self.errors.tag_configure("error", foreground="#a40000")
        self.errors.tag_configure("warning", foreground="#7a5c00")
        self.errors.bind("<<TreeviewSelect>>", self.goto_error)
        output = ttk.Frame(self.tabs)
        self.output = tk.Text(output, state="disabled", wrap="none", font=("Consolas", 11))
        self.output.pack(fill="both", expand=True)
        self.tabs.add(output, text="Output")
        panes.add(self.tabs, weight=3)

        root.bind("<F5>", lambda e: self.compile())
        root.bind("<F6>", lambda e: self.run())
        root.bind("<Control-o>", lambda e: self.open())
        root.bind("<Control-s>", lambda e: self.save())
        self.set_text(SAMPLE)

    # ---------- widgets ----------
    def table(self, title, columns):
        frame = ttk.Frame(self.tabs)
        tree = ttk.Treeview(frame, columns=[c for c, _ in columns], show="headings")
        for name, width in columns:
            tree.heading(name, text=name, anchor="w")
            tree.column(name, width=width, minwidth=30, stretch=False)
        vertical = ttk.Scrollbar(frame, orient="vertical", command=tree.yview)
        horizontal = ttk.Scrollbar(frame, orient="horizontal", command=tree.xview)
        tree.config(yscrollcommand=vertical.set, xscrollcommand=horizontal.set)
        tree.grid(row=0, column=0, sticky="nsew")
        vertical.grid(row=0, column=1, sticky="ns")
        horizontal.grid(row=1, column=0, sticky="ew")
        frame.rowconfigure(0, weight=1)
        frame.columnconfigure(0, weight=1)
        self.tabs.add(frame, text=title)
        return tree

    def scroll_both(self, *args):
        self.editor.yview(*args)
        self.numbers.yview(*args)

    def set_text(self, text):
        self.editor.delete("1.0", "end")
        self.editor.insert("1.0", text)
        self.editor.edit_reset()
        self.renumber()

    def on_modified(self, _event):
        if self.editor.edit_modified():
            self.renumber()
            self.editor.edit_modified(False)

    def renumber(self):
        count = int(self.editor.index("end-1c").split(".")[0])
        self.numbers.config(state="normal")
        self.numbers.delete("1.0", "end")
        self.numbers.insert("1.0", "\n".join(str(i) for i in range(1, count + 1)))
        self.numbers.config(state="disabled")
        self.numbers.yview_moveto(self.editor.yview()[0])
        self.highlight()

    def highlight(self):
        for kind in COLOURS:
            self.editor.tag_remove(kind, "1.0", "end")
        for kind, start, end in highlight_spans(self.editor.get("1.0", "end-1c")):
            self.editor.tag_add(kind, f"1.0+{start}c", f"1.0+{end}c")

    # ---------- actions ----------
    def open(self, path=None):
        path = path or filedialog.askopenfilename(
            filetypes=[("Nova programs", "*.nv *.txt"), ("All files", "*.*")])
        if not path:
            return
        try:
            text = pathlib.Path(path).read_text(encoding="utf-8", errors="replace")
        except OSError as e:
            messagebox.showerror("Cannot open file", str(e))
            return
        self.path = pathlib.Path(path)
        self.set_text(text)
        self.root.title(f"Nova compiler: {self.path.name}")
        self.compile()

    def save(self):
        path = self.path or filedialog.asksaveasfilename(defaultextension=".nv")
        if not path:
            return
        try:
            pathlib.Path(path).write_text(self.editor.get("1.0", "end-1c"), encoding="utf-8")
        except OSError as e:
            messagebox.showerror("Cannot save file", str(e))
            return
        self.path = pathlib.Path(path)
        self.status.config(text=f"Saved {self.path.name}")

    @staticmethod
    def fill(tree, rows, tag=lambda row: ()):
        tree.delete(*tree.get_children())
        for row in rows:
            tree.insert("", "end", values=[str(v) for v in row], tags=tag(row))

    def show_output(self, text):
        self.output.config(state="normal")
        self.output.delete("1.0", "end")
        self.output.insert("1.0", text)
        self.output.config(state="disabled")

    def run(self):
        """Compile, then execute the quadruples and show what the program prints."""
        listing = self.compile()
        if listing is None:
            return
        self.status.config(text="Running...")
        self.root.update_idletasks()
        try:
            code, text = run_quads(listing)
        except (OSError, subprocess.TimeoutExpired) as e:
            code, text = 1, str(e)
        self.show_output(text or "(the program printed nothing)")
        self.status.config(text="Program finished" if code == 0 else "Program stopped with an error")
        self.tabs.select(3)

    def compile(self):
        """Compile the editor's text. Returns the listing, or None if it has errors."""
        self.show_output("")
        self.status.config(text="Compiling...")
        self.root.update_idletasks()
        try:
            code, quads, symbols, diagnostics, listing = compile_source(
                self.editor.get("1.0", "end-1c"))
        except (RuntimeError, OSError, subprocess.TimeoutExpired) as e:
            self.status.config(text="Could not run the compiler")
            messagebox.showerror("Compiler", str(e))
            return None
        severity = lambda row: ("warning",) if row[1] == "warning" else ("error",)
        self.fill(self.quads, quads)
        self.fill(self.symbols, symbols)
        self.fill(self.errors, diagnostics, severity)
        for tag in ("error", "warning", "jump"):
            self.editor.tag_remove(tag, "1.0", "end")
        for row in diagnostics:
            self.editor.tag_add(severity(row)[0], f"{row[0]}.0", f"{row[0]}.0 lineend+1c")
        self.editor.tag_raise("error")
        warnings = sum(1 for d in diagnostics if d[1] == "warning")
        errors = len(diagnostics) - warnings
        self.tabs.tab(2, text=f"Errors ({errors} / {warnings} warnings)")
        if code == 0:
            self.status.config(text=f"Compiled OK: {len(quads)} quadruples, {warnings} warnings")
            self.tabs.select(0)
            return listing
        self.status.config(text=f"Failed: {errors} errors, {warnings} warnings")
        self.tabs.select(2)
        return None

    def goto_error(self, _event):
        selected = self.errors.selection()
        if not selected:
            return
        line = self.errors.item(selected[0], "values")[0]
        self.editor.tag_remove("jump", "1.0", "end")
        self.editor.tag_add("jump", f"{line}.0", f"{line}.0 lineend+1c")
        self.editor.tag_raise("jump")
        self.editor.see(f"{line}.0")


def main():
    root = tk.Tk()
    app = App(root)
    if len(sys.argv) > 1:
        root.after(100, lambda: app.open(sys.argv[1]))
    root.mainloop()


if __name__ == "__main__":
    main()
