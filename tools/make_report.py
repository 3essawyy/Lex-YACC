#!/usr/bin/env python3
"""Builds docs/reports/Nova-Report.docx from the Markdown report.

    python tools/make_report.py          (needs: pip package python-docx)

Handles only what the report uses: headings, paragraphs, tables, code blocks,
bullet lists, one-line images, **bold** and `code`.
"""
import pathlib
import re

from docx import Document
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt, RGBColor

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = ROOT / "docs" / "reports" / "Nova-Report.md"
INLINE = re.compile(r"(\*\*.+?\*\*|`[^`]+`|\*\([^)]*\)\*)")
NAVY = RGBColor(0x1F, 0x38, 0x64)


def shade(properties, fill):
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:fill"), fill)
    properties.append(shd)


def add_inline(paragraph, text, size=None, bold=False):
    for part in INLINE.split(text.replace("\\|", "|")):
        if not part:
            continue
        if part.startswith("**"):
            run = paragraph.add_run(part[2:-2])
            run.bold = True
        elif part.startswith("`"):
            run = paragraph.add_run(part[1:-1])
            run.font.name = "Consolas"
        elif part.startswith("*("):
            run = paragraph.add_run(part[1:-1])
            run.italic = True
        else:
            run = paragraph.add_run(part)
            run.bold = bold
        if size:
            run.font.size = Pt(size)


def add_table(document, rows):
    cells = [[c.strip() for c in re.split(r"(?<!\\)\|", row.strip().strip("|"))] for row in rows]
    del cells[1]                                     # the |---| line
    table = document.add_table(rows=len(cells), cols=len(cells[0]))
    table.style = "Table Grid"
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    for i, row in enumerate(cells):
        for j, text in enumerate(row):
            cell = table.cell(i, j)
            paragraph = cell.paragraphs[0]
            paragraph.paragraph_format.space_after = Pt(0)
            add_inline(paragraph, text, size=9.5, bold=i == 0)
            if i == 0:
                shade(cell._tc.get_or_add_tcPr(), "D9E2F3")
    header = OxmlElement("w:tblHeader")              # repeat on each page
    table.rows[0]._tr.get_or_add_trPr().append(header)
    document.add_paragraph().paragraph_format.space_after = Pt(0)


def add_code(document, lines):
    paragraph = document.add_paragraph()
    paragraph.paragraph_format.space_after = Pt(8)
    paragraph.paragraph_format.line_spacing = 1.0
    shade(paragraph._p.get_or_add_pPr(), "F0F4F9")
    run = paragraph.add_run("\n".join(lines))
    run.font.name = "Consolas"
    run.font.size = Pt(8.5)


def build():
    document = Document()
    section = document.sections[0]
    section.page_width, section.page_height = Cm(21), Cm(29.7)
    section.left_margin = section.right_margin = Cm(2)
    section.top_margin = section.bottom_margin = Cm(2)
    normal = document.styles["Normal"]
    normal.font.name = "Calibri"
    normal.font.size = Pt(11)
    for name in ("Title", "Heading 1", "Heading 2"):
        document.styles[name].font.color.rgb = NAVY

    lines = SOURCE.read_text(encoding="utf-8").splitlines()
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("```"):
            end = next(k for k in range(i + 1, len(lines)) if lines[k].startswith("```"))
            add_code(document, lines[i + 1:end])
            i = end + 1
            continue
        if line.startswith("|"):
            end = i
            while end < len(lines) and lines[end].startswith("|"):
                end += 1
            add_table(document, lines[i:end])
            i = end
            continue
        image = re.match(r"!\[[^\]]*\]\(([^)]+)\)", line)
        heading = re.match(r"(#{1,3}) (.*)", line)
        if image:
            document.add_picture(str(SOURCE.parent / image.group(1)), width=Cm(17))
        elif heading:
            level = len(heading.group(1)) - 1        # "#" is the title
            document.add_heading(heading.group(2), level)
        elif line.startswith("- "):
            add_inline(document.add_paragraph(style="List Bullet"), line[2:])
        elif line.strip():
            add_inline(document.add_paragraph(), line)
        i += 1

    document.core_properties.title = "Nova Compiler: Project Report"
    document.core_properties.author = "Nova team"
    out = SOURCE.with_suffix(".docx")
    document.save(out)
    print("wrote", out.relative_to(ROOT))


if __name__ == "__main__":
    build()
