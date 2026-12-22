#!/usr/bin/env python3
"""Builds docs/Report.docx from the Markdown report.

    python tools/make_report.py [out.docx]     (needs: pip package python-docx)

Handles only what the report uses: headings, paragraphs, tables, code blocks,
bullet lists, one-line images (each gets a landscape page and a caption taken
from the alt text), **bold** and `code`. Table column widths are worked out
from the cell contents.
"""
import pathlib
import re
import sys

from docx import Document
from docx.enum.section import WD_ORIENT, WD_SECTION
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_LINE_SPACING
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt, RGBColor

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = ROOT / "docs" / "ws" / "report" / "Nova-Report.md"
INLINE = re.compile(r"(\*\*.+?\*\*|`[^`]+`|\*\([^)]*\)\*)")
NAVY = RGBColor(0x1F, 0x38, 0x64)
TEXT_WIDTH = 17.0           # cm: A4 portrait minus the margins
KEEP_TOGETHER_ROWS = 14     # tables up to this long are not split over pages


def shade(properties, fill):
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:fill"), fill)
    properties.append(shd)


def add_inline(paragraph, text, size=None, bold=False, code_size=10):
    for part in INLINE.split(text.replace("\\|", "|")):
        if not part:
            continue
        run_size = size
        if part.startswith("**"):
            run = paragraph.add_run(part[2:-2])
            run.bold = True
        elif part.startswith("`"):
            run = paragraph.add_run(part[1:-1])
            run.font.name = "Consolas"
            run.bold = bold
            run_size = code_size        # Consolas looks larger than Calibri
        elif part.startswith("*("):
            run = paragraph.add_run(part[1:-1])
            run.italic = True
        else:
            run = paragraph.add_run(part)
            run.bold = bold
        if run_size:
            run.font.size = Pt(run_size)


def column_widths(cells):
    """Widths in cm: every column fits its longest word, the rest is shared by
    how much text each column holds."""
    least, wanted = [], []
    for column in zip(*cells):
        plain = [re.sub(r"\*\*|`", "", text).replace("\\|", "|") for text in column]
        word = max((len(w) for text in plain for w in text.split()), default=1)
        least.append(min(word * 0.19 + 0.5, 6.0))
        wanted.append(max(least[-1], min(max(map(len, plain)), 75) * 0.17 + 0.5))
    if sum(wanted) <= TEXT_WIDTH:
        return [w * TEXT_WIDTH / sum(wanted) for w in wanted]
    spare = TEXT_WIDTH - sum(least)
    extra = [w - m for w, m in zip(wanted, least)]
    return [m + spare * e / sum(extra) for m, e in zip(least, extra)]


def add_table(document, rows):
    cells = [[c.strip() for c in re.split(r"(?<!\\)\|", row.strip().strip("|"))] for row in rows]
    del cells[1]                                     # the |---| line
    table = document.add_table(rows=len(cells), cols=len(cells[0]))
    table.style = "Table Grid"
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = False
    margins = OxmlElement("w:tblCellMar")
    for side, twips in (("top", 30), ("left", 100), ("bottom", 30), ("right", 100)):
        edge = OxmlElement("w:" + side)
        edge.set(qn("w:w"), str(twips))
        edge.set(qn("w:type"), "dxa")
        margins.append(edge)
    table._tbl.tblPr.find(qn("w:tblLook")).addprevious(margins)
    widths = column_widths(cells)
    for column, width in zip(table.columns, widths):
        column.width = Cm(width)
    for i, row in enumerate(cells):
        properties = table.rows[i]._tr.get_or_add_trPr()
        properties.append(OxmlElement("w:cantSplit"))
        if i == 0:
            properties.append(OxmlElement("w:tblHeader"))   # repeat on each page
        keep = i < len(cells) - 1 and (i == 0 or len(cells) <= KEEP_TOGETHER_ROWS)
        for j, text in enumerate(row):
            cell = table.cell(i, j)
            cell.width = Cm(widths[j])                      # Word reads cell widths
            paragraph = cell.paragraphs[0]
            paragraph.paragraph_format.space_after = Pt(0)
            paragraph.paragraph_format.line_spacing = 1.0
            paragraph.paragraph_format.keep_with_next = keep
            add_inline(paragraph, text, size=9.5, bold=i == 0, code_size=9)
            if i == 0:
                shade(cell._tc.get_or_add_tcPr(), "D9E2F3")
            elif i % 2 == 0:
                shade(cell._tc.get_or_add_tcPr(), "F5F7FB")
    gap = document.add_paragraph().paragraph_format
    gap.space_after = Pt(0)
    gap.line_spacing_rule = WD_LINE_SPACING.EXACTLY
    gap.line_spacing = Pt(6)


def add_code(document, lines):
    paragraph = document.add_paragraph()
    properties = paragraph._p.get_or_add_pPr()
    border = OxmlElement("w:pBdr")
    left = OxmlElement("w:left")
    for key, value in (("val", "single"), ("sz", "18"), ("space", "8"), ("color", "8EA9DB")):
        left.set(qn("w:" + key), value)
    border.append(left)
    properties.append(border)
    shade(properties, "F0F4F9")
    layout = paragraph.paragraph_format
    layout.left_indent = Cm(0.4)
    layout.space_before = Pt(2)
    layout.space_after = Pt(10)
    layout.line_spacing = 1.0
    layout.keep_together = True
    run = paragraph.add_run("\n".join(lines))
    run.font.name = "Consolas"
    run.font.size = Pt(8.5)


def set_page(section, landscape):
    short, long = Cm(21), Cm(29.7)
    section.orientation = WD_ORIENT.LANDSCAPE if landscape else WD_ORIENT.PORTRAIT
    section.page_width, section.page_height = (long, short) if landscape else (short, long)
    margin = Cm(1.5) if landscape else Cm(2)
    vertical = Cm(1.5) if landscape else Cm(1.7)
    section.left_margin = section.right_margin = margin
    section.top_margin = section.bottom_margin = vertical
    section.footer_distance = Cm(0.8)


def add_figures(document, figures, number):
    """Figures on consecutive lines share one landscape section, a page each."""
    set_page(document.add_section(WD_SECTION.NEW_PAGE), landscape=True)
    for offset, (path, caption) in enumerate(figures):
        picture = document.add_paragraph()
        picture.alignment = WD_ALIGN_PARAGRAPH.CENTER
        picture.paragraph_format.keep_with_next = True
        picture.paragraph_format.page_break_before = offset > 0
        picture.add_run().add_picture(str(path), width=Cm(26.5))
        label = document.add_paragraph(f"Figure {number + offset}. {caption}", style="Caption")
        label.alignment = WD_ALIGN_PARAGRAPH.CENTER
    set_page(document.add_section(WD_SECTION.NEW_PAGE), landscape=False)


def add_page_number(section):
    paragraph = section.footer.paragraphs[0]
    paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    field = OxmlElement("w:fldSimple")
    field.set(qn("w:instr"), "PAGE")
    run = OxmlElement("w:r")
    text = OxmlElement("w:t")
    text.text = "1"
    run.append(text)
    field.append(run)
    paragraph._p.append(field)


def build(out):
    document = Document()
    set_page(document.sections[0], landscape=False)
    add_page_number(document.sections[0])            # later sections inherit it
    normal = document.styles["Normal"]
    normal.font.name = "Calibri"
    normal.font.size = Pt(11)
    normal.paragraph_format.space_after = Pt(6)
    normal.paragraph_format.line_spacing = 1.05
    document.styles["List Bullet"].paragraph_format.space_after = Pt(2)
    for name, before, after in (("Title", 0, 12), ("Heading 1", 16, 6), ("Heading 2", 10, 4)):
        style = document.styles[name]
        style.font.color.rgb = NAVY
        style.paragraph_format.space_before = Pt(before)
        style.paragraph_format.space_after = Pt(after)
    document.styles["Caption"].font.color.rgb = NAVY

    lines = SOURCE.read_text(encoding="utf-8").splitlines()
    i = figures = 0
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
        image = re.match(r"!\[([^\]]*)\]\(([^)]+)\)", line)
        heading = re.match(r"(#{1,3}) (.*)", line)
        if image:
            group = []
            while image:
                group.append((SOURCE.parent / image.group(2), image.group(1)))
                i += 1
                image = re.match(r"!\[([^\]]*)\]\(([^)]+)\)", lines[i]) if i < len(lines) else None
            add_figures(document, group, figures + 1)
            figures += len(group)
            continue
        elif heading:
            level = len(heading.group(1)) - 1        # "#" is the title
            document.add_heading(heading.group(2), level)
        elif line.startswith("- "):
            bullet = document.add_paragraph(style="List Bullet")
            add_inline(bullet, line[2:])
            if i + 1 == len(lines) or not lines[i + 1].startswith("- "):
                bullet.paragraph_format.space_after = Pt(8)     # end of the list
        elif line.strip():
            paragraph = document.add_paragraph()
            add_inline(paragraph, line)
            if line.rstrip().endswith(":"):          # keep a lead-in with its block
                paragraph.paragraph_format.keep_with_next = True
        i += 1

    document.core_properties.title = "Nova Compiler: Project Report"
    document.core_properties.author = "Nova team"
    document.save(out)
    print("wrote", out)


if __name__ == "__main__":
    build(pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "docs" / "Report.docx")
