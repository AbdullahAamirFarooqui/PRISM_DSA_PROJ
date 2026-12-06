#!/usr/bin/env python3
"""
PRISM - document helpers
========================
One small document model, two outputs: a Word file (.docx) and a PDF file.
The report, the user manual, the scope outline and the technical
specification are all written with these helpers, so they look the same.

Supported blocks: cover page, headings (h1/h2/h3), paragraphs, bullet and
numbered lists, tables, images with captions, code blocks, note boxes,
page breaks and spacers.

Inline markup inside text:   **bold**   and   `code`
"""
import re

from docx import Document as DocxDocument
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Inches, Pt, RGBColor
from PIL import Image as PILImage
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER, TA_JUSTIFY
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import inch
from reportlab.platypus import (Image as RLImage, KeepTogether, PageBreak,
                                Paragraph, SimpleDocTemplate, Spacer, Table,
                                TableStyle)

ACCENT = "1F3864"       # dark blue
ACCENT2 = "2E5496"
HEADER_FILL = "D9E2F3"
NOTE_FILL = "FFF4CE"
CODE_FILL = "F2F2F2"
GREY = "666666"

_TOKEN = re.compile(r"(\*\*.+?\*\*|`.+?`)", re.S)


def split_inline(text):
    """Splits 'plain **bold** and `code`' into [('t', ..), ('b', ..), ('c', ..)]."""
    parts = []
    for piece in _TOKEN.split(str(text)):
        if not piece:
            continue
        if piece.startswith("**") and piece.endswith("**") and len(piece) > 4:
            parts.append(("b", piece[2:-2]))
        elif piece.startswith("`") and piece.endswith("`") and len(piece) > 2:
            parts.append(("c", piece[1:-1]))
        else:
            parts.append(("t", piece))
    return parts


class Doc:
    """A document: a title plus a list of blocks."""

    def __init__(self, title, subtitle=""):
        self.title = title
        self.subtitle = subtitle
        self.blocks = []

    # ---- block helpers ------------------------------------------------------
    def cover(self, lines, date_text=""):
        self.blocks.append(("cover", {"lines": lines, "date": date_text}))

    def h1(self, text):
        self.blocks.append(("h1", text))

    def h2(self, text):
        self.blocks.append(("h2", text))

    def h3(self, text):
        self.blocks.append(("h3", text))

    def p(self, text):
        self.blocks.append(("p", text))

    def bullets(self, items):
        self.blocks.append(("bullets", list(items)))

    def numbers(self, items):
        self.blocks.append(("numbers", list(items)))

    def table(self, header, rows, widths=None, font_size=9.0, caption=""):
        self.blocks.append(("table", {"header": list(header), "rows": [list(r) for r in rows],
                                      "widths": widths, "font_size": font_size,
                                      "caption": caption}))

    def image(self, path, caption="", width=6.2):
        self.blocks.append(("image", {"path": path, "caption": caption, "width": width}))

    def code(self, text):
        self.blocks.append(("code", text))

    def note(self, text):
        self.blocks.append(("note", text))

    def page_break(self):
        self.blocks.append(("pagebreak", None))

    def spacer(self, points=10):
        self.blocks.append(("spacer", points))


# =============================================================================
#  Word (.docx)
# =============================================================================
def _shade(cell, fill):
    tc_pr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), fill)
    tc_pr.append(shd)


def _repeat_header(row):
    tr_pr = row._tr.get_or_add_trPr()
    header = OxmlElement("w:tblHeader")
    header.set(qn("w:val"), "true")
    tr_pr.append(header)


def _field(paragraph, name):
    run = paragraph.add_run()
    begin = OxmlElement("w:fldChar")
    begin.set(qn("w:fldCharType"), "begin")
    instr = OxmlElement("w:instrText")
    instr.set(qn("xml:space"), "preserve")
    instr.text = name
    end = OxmlElement("w:fldChar")
    end.set(qn("w:fldCharType"), "end")
    run._r.append(begin)
    run._r.append(instr)
    run._r.append(end)
    return run


def _docx_runs(paragraph, text, size=None, color=None):
    for kind, piece in split_inline(text):
        run = paragraph.add_run(piece)
        if kind == "b":
            run.bold = True
        elif kind == "c":
            run.font.name = "Consolas"
            run.font.size = Pt((size or 11) - 0.5)
        if size and kind != "c":
            run.font.size = Pt(size)
        if color:
            run.font.color.rgb = RGBColor.from_string(color)


def render_docx(doc, path):
    d = DocxDocument()
    section = d.sections[0]
    section.top_margin = Inches(0.8)
    section.bottom_margin = Inches(0.8)
    section.left_margin = Inches(0.85)
    section.right_margin = Inches(0.85)

    styles = d.styles
    normal = styles["Normal"]
    normal.font.name = "Calibri"
    normal.font.size = Pt(11)
    normal.paragraph_format.space_after = Pt(6)
    normal.paragraph_format.line_spacing = 1.08
    for name, size, color in (("Heading 1", 17, ACCENT), ("Heading 2", 13.5, ACCENT2),
                               ("Heading 3", 11.5, ACCENT2)):
        st = styles[name]
        st.font.name = "Calibri"
        st.font.size = Pt(size)
        st.font.bold = True
        st.font.color.rgb = RGBColor.from_string(color)
        st.paragraph_format.space_before = Pt(12 if name == "Heading 1" else 9)
        st.paragraph_format.space_after = Pt(5)
        st.paragraph_format.keep_with_next = True
    styles["Heading 1"].paragraph_format.page_break_before = True

    # Header and footer (not on the cover page: the first page is plain).
    header = section.header.paragraphs[0]
    header.alignment = WD_ALIGN_PARAGRAPH.RIGHT
    run = header.add_run(doc.title)
    run.font.size = Pt(8.5)
    run.font.color.rgb = RGBColor.from_string(GREY)
    footer = section.footer.paragraphs[0]
    footer.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = footer.add_run("Page ")
    run.font.size = Pt(9)
    run.font.color.rgb = RGBColor.from_string(GREY)
    _field(footer, "PAGE").font.size = Pt(9)
    run = footer.add_run(" of ")
    run.font.size = Pt(9)
    run.font.color.rgb = RGBColor.from_string(GREY)
    _field(footer, "NUMPAGES").font.size = Pt(9)

    usable = section.page_width - section.left_margin - section.right_margin

    for kind, data in doc.blocks:
        if kind == "cover":
            for _ in range(3):
                d.add_paragraph()
            p = d.add_paragraph()
            p.alignment = WD_ALIGN_PARAGRAPH.CENTER
            run = p.add_run(doc.title)
            run.bold = True
            run.font.size = Pt(28)
            run.font.color.rgb = RGBColor.from_string(ACCENT)
            if doc.subtitle:
                p = d.add_paragraph()
                p.alignment = WD_ALIGN_PARAGRAPH.CENTER
                run = p.add_run(doc.subtitle)
                run.font.size = Pt(15)
                run.font.color.rgb = RGBColor.from_string(ACCENT2)
            p = d.add_paragraph()
            p.alignment = WD_ALIGN_PARAGRAPH.CENTER
            run = p.add_run("─" * 40)
            run.font.color.rgb = RGBColor.from_string(ACCENT2)
            d.add_paragraph()
            for label, value in data["lines"]:
                p = d.add_paragraph()
                p.alignment = WD_ALIGN_PARAGRAPH.CENTER
                p.paragraph_format.space_after = Pt(3)
                if label:
                    run = p.add_run(label + "  ")
                    run.bold = True
                    run.font.size = Pt(12)
                run = p.add_run(value)
                run.font.size = Pt(12)
            if data["date"]:
                d.add_paragraph()
                p = d.add_paragraph()
                p.alignment = WD_ALIGN_PARAGRAPH.CENTER
                run = p.add_run(data["date"])
                run.font.size = Pt(12)
                run.italic = True

        elif kind in ("h1", "h2", "h3"):
            d.add_heading(data, level={"h1": 1, "h2": 2, "h3": 3}[kind])

        elif kind == "p":
            p = d.add_paragraph()
            p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
            _docx_runs(p, data)

        elif kind == "bullets":
            for item in data:
                p = d.add_paragraph(style="List Bullet")
                p.paragraph_format.space_after = Pt(2)
                _docx_runs(p, item)

        elif kind == "numbers":
            for item in data:
                p = d.add_paragraph(style="List Number")
                p.paragraph_format.space_after = Pt(2)
                _docx_runs(p, item)

        elif kind == "table":
            header_row, rows = data["header"], data["rows"]
            table = d.add_table(rows=1, cols=len(header_row))
            table.style = "Table Grid"
            table.alignment = WD_TABLE_ALIGNMENT.CENTER
            table.autofit = True
            if data["widths"]:
                total = float(sum(data["widths"]))
                for i, w in enumerate(data["widths"]):
                    for row in table.rows:
                        row.cells[i].width = int(usable * w / total)
            size = data["font_size"]
            for i, text in enumerate(header_row):
                cell = table.rows[0].cells[i]
                cell.text = ""
                p = cell.paragraphs[0]
                p.paragraph_format.space_after = Pt(1)
                run = p.add_run(str(text))
                run.bold = True
                run.font.size = Pt(size)
                _shade(cell, HEADER_FILL)
            _repeat_header(table.rows[0])
            for row in rows:
                cells = table.add_row().cells
                for i, text in enumerate(row):
                    cells[i].text = ""
                    p = cells[i].paragraphs[0]
                    p.paragraph_format.space_after = Pt(1)
                    _docx_runs(p, text, size=size)
            if data["caption"]:
                p = d.add_paragraph()
                p.alignment = WD_ALIGN_PARAGRAPH.CENTER
                run = p.add_run(data["caption"])
                run.italic = True
                run.font.size = Pt(9)
                run.font.color.rgb = RGBColor.from_string(GREY)

        elif kind == "image":
            p = d.add_paragraph()
            p.alignment = WD_ALIGN_PARAGRAPH.CENTER
            p.paragraph_format.space_after = Pt(2)
            p.add_run().add_picture(data["path"], width=Inches(data["width"]))
            if data["caption"]:
                p = d.add_paragraph()
                p.alignment = WD_ALIGN_PARAGRAPH.CENTER
                run = p.add_run(data["caption"])
                run.italic = True
                run.font.size = Pt(9)
                run.font.color.rgb = RGBColor.from_string(GREY)

        elif kind == "code":
            table = d.add_table(rows=1, cols=1)
            table.style = "Table Grid"
            cell = table.rows[0].cells[0]
            cell.text = ""
            _shade(cell, CODE_FILL)
            for i, line in enumerate(str(data).split("\n")):
                p = cell.paragraphs[0] if i == 0 else cell.add_paragraph()
                p.paragraph_format.space_after = Pt(0)
                run = p.add_run(line)
                run.font.name = "Consolas"
                run.font.size = Pt(8.5)
            d.add_paragraph().paragraph_format.space_after = Pt(2)

        elif kind == "note":
            table = d.add_table(rows=1, cols=1)
            table.style = "Table Grid"
            cell = table.rows[0].cells[0]
            cell.text = ""
            _shade(cell, NOTE_FILL)
            p = cell.paragraphs[0]
            p.paragraph_format.space_after = Pt(0)
            _docx_runs(p, data, size=10.5)
            d.add_paragraph().paragraph_format.space_after = Pt(2)

        elif kind == "pagebreak":
            d.add_page_break()

        elif kind == "spacer":
            p = d.add_paragraph()
            p.paragraph_format.space_after = Pt(data)

    d.save(path)
    return path


# =============================================================================
#  PDF (ReportLab)
# =============================================================================
def _xml(text):
    return (str(text).replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;"))


def _pdf_markup(text):
    out = []
    for kind, piece in split_inline(text):
        if kind == "b":
            out.append("<b>%s</b>" % _xml(piece))
        elif kind == "c":
            out.append('<font face="Courier" size="9">%s</font>' % _xml(piece))
        else:
            out.append(_xml(piece))
    return "".join(out)


def _pdf_styles():
    body = ParagraphStyle("body", fontName="Helvetica", fontSize=10.5, leading=14,
                          alignment=TA_JUSTIFY, spaceAfter=6)
    styles = {
        "body": body,
        "bullet": ParagraphStyle("bullet", parent=body, leftIndent=14, bulletIndent=2,
                                 spaceAfter=2, alignment=0),
        "h1": ParagraphStyle("h1", fontName="Helvetica-Bold", fontSize=17, leading=21,
                             textColor=colors.HexColor("#" + ACCENT), spaceBefore=4, spaceAfter=8),
        "h2": ParagraphStyle("h2", fontName="Helvetica-Bold", fontSize=13, leading=16,
                             textColor=colors.HexColor("#" + ACCENT2), spaceBefore=10, spaceAfter=5),
        "h3": ParagraphStyle("h3", fontName="Helvetica-Bold", fontSize=11, leading=14,
                             textColor=colors.HexColor("#" + ACCENT2), spaceBefore=8, spaceAfter=4),
        "caption": ParagraphStyle("caption", fontName="Helvetica-Oblique", fontSize=8.5,
                                  leading=11, alignment=TA_CENTER, textColor=colors.HexColor("#" + GREY),
                                  spaceAfter=8),
        "cell": ParagraphStyle("cell", fontName="Helvetica", fontSize=8.5, leading=10.5, spaceAfter=0),
        "cellhead": ParagraphStyle("cellhead", fontName="Helvetica-Bold", fontSize=8.5, leading=10.5,
                                   spaceAfter=0),
        "code": ParagraphStyle("code", fontName="Courier", fontSize=8, leading=10, spaceAfter=0),
        "note": ParagraphStyle("note", fontName="Helvetica", fontSize=10, leading=13, spaceAfter=0),
        "title": ParagraphStyle("title", fontName="Helvetica-Bold", fontSize=27, leading=32,
                                alignment=TA_CENTER, textColor=colors.HexColor("#" + ACCENT)),
        "subtitle": ParagraphStyle("subtitle", fontName="Helvetica", fontSize=15, leading=19,
                                   alignment=TA_CENTER, textColor=colors.HexColor("#" + ACCENT2)),
        "cover": ParagraphStyle("cover", fontName="Helvetica", fontSize=12, leading=17,
                                alignment=TA_CENTER),
    }
    return styles


def render_pdf(doc, path):
    st = _pdf_styles()
    left = right = 54
    usable = A4[0] - left - right
    story = []

    for kind, data in doc.blocks:
        if kind == "cover":
            story.append(Spacer(1, 90))
            story.append(Paragraph(_xml(doc.title), st["title"]))
            if doc.subtitle:
                story.append(Spacer(1, 8))
                story.append(Paragraph(_xml(doc.subtitle), st["subtitle"]))
            story.append(Spacer(1, 22))
            story.append(Table([[""]], colWidths=[usable * 0.55], rowHeights=[2],
                               style=TableStyle([("BACKGROUND", (0, 0), (-1, -1),
                                                 colors.HexColor("#" + ACCENT2))])))
            story.append(Spacer(1, 30))
            for label, value in data["lines"]:
                text = ("<b>%s</b>  %s" % (_xml(label), _xml(value))) if label else _xml(value)
                story.append(Paragraph(text, st["cover"]))
            if data["date"]:
                story.append(Spacer(1, 18))
                story.append(Paragraph("<i>%s</i>" % _xml(data["date"]), st["cover"]))
            story.append(PageBreak())

        elif kind in ("h1", "h2", "h3"):
            style = st[kind]
            if kind == "h1" and story and not isinstance(story[-1], PageBreak):
                story.append(PageBreak())
            story.append(Paragraph(_pdf_markup(data), style))

        elif kind == "p":
            story.append(Paragraph(_pdf_markup(data), st["body"]))

        elif kind == "bullets":
            for item in data:
                story.append(Paragraph(_pdf_markup(item), st["bullet"], bulletText="•"))

        elif kind == "numbers":
            for i, item in enumerate(data, 1):
                story.append(Paragraph(_pdf_markup(item), st["bullet"], bulletText="%d." % i))

        elif kind == "table":
            header, rows = data["header"], data["rows"]
            widths = data["widths"] or [1.0] * len(header)
            total = float(sum(widths))
            col_widths = [usable * w / total for w in widths]
            size = data["font_size"]
            cell_style = ParagraphStyle("cell%d" % int(size * 10), parent=st["cell"],
                                        fontSize=size, leading=size + 2)
            head_style = ParagraphStyle("head%d" % int(size * 10), parent=st["cellhead"],
                                        fontSize=size, leading=size + 2)
            grid = [[Paragraph(_pdf_markup(h), head_style) for h in header]]
            for row in rows:
                grid.append([Paragraph(_pdf_markup(c), cell_style) for c in row])
            table = Table(grid, colWidths=col_widths, repeatRows=1, hAlign="CENTER")
            table.setStyle(TableStyle([
                ("BACKGROUND", (0, 0), (-1, 0), colors.HexColor("#" + HEADER_FILL)),
                ("GRID", (0, 0), (-1, -1), 0.5, colors.HexColor("#9AA5B1")),
                ("VALIGN", (0, 0), (-1, -1), "TOP"),
                ("LEFTPADDING", (0, 0), (-1, -1), 4),
                ("RIGHTPADDING", (0, 0), (-1, -1), 4),
                ("TOPPADDING", (0, 0), (-1, -1), 3),
                ("BOTTOMPADDING", (0, 0), (-1, -1), 3),
            ]))
            pieces = [Spacer(1, 4), table]
            if data["caption"]:
                pieces.append(Spacer(1, 3))
                pieces.append(Paragraph(_xml(data["caption"]), st["caption"]))
            else:
                pieces.append(Spacer(1, 8))
            # Short tables stay on one page instead of being split.
            story.append(KeepTogether(pieces) if len(rows) <= 12 else pieces[0])
            if len(rows) > 12:
                story.extend(pieces[1:])

        elif kind == "image":
            with PILImage.open(data["path"]) as im:
                w_px, h_px = im.size
            width = data["width"] * inch
            image = RLImage(data["path"], width=width, height=width * h_px / float(w_px))
            image.hAlign = "CENTER"
            story.append(image)
            if data["caption"]:
                story.append(Spacer(1, 3))
                story.append(Paragraph(_xml(data["caption"]), st["caption"]))
            else:
                story.append(Spacer(1, 8))

        elif kind == "code":
            lines = "<br/>".join(_xml(line).replace(" ", "&nbsp;") for line in str(data).split("\n"))
            table = Table([[Paragraph(lines, st["code"])]], colWidths=[usable], hAlign="CENTER")
            table.setStyle(TableStyle([
                ("BACKGROUND", (0, 0), (-1, -1), colors.HexColor("#" + CODE_FILL)),
                ("BOX", (0, 0), (-1, -1), 0.5, colors.HexColor("#B0B0B0")),
                ("LEFTPADDING", (0, 0), (-1, -1), 6),
                ("RIGHTPADDING", (0, 0), (-1, -1), 6),
                ("TOPPADDING", (0, 0), (-1, -1), 5),
                ("BOTTOMPADDING", (0, 0), (-1, -1), 5),
            ]))
            story.append(table)
            story.append(Spacer(1, 8))

        elif kind == "note":
            table = Table([[Paragraph(_pdf_markup(data), st["note"])]], colWidths=[usable],
                          hAlign="CENTER")
            table.setStyle(TableStyle([
                ("BACKGROUND", (0, 0), (-1, -1), colors.HexColor("#" + NOTE_FILL)),
                ("BOX", (0, 0), (-1, -1), 0.5, colors.HexColor("#D6B656")),
                ("LEFTPADDING", (0, 0), (-1, -1), 8),
                ("RIGHTPADDING", (0, 0), (-1, -1), 8),
                ("TOPPADDING", (0, 0), (-1, -1), 6),
                ("BOTTOMPADDING", (0, 0), (-1, -1), 6),
            ]))
            story.append(table)
            story.append(Spacer(1, 8))

        elif kind == "pagebreak":
            story.append(PageBreak())

        elif kind == "spacer":
            story.append(Spacer(1, data))

    def first_page(canvas, docobj):
        canvas.saveState()
        canvas.setFont("Helvetica", 8.5)
        canvas.setFillColor(colors.HexColor("#" + GREY))
        canvas.drawCentredString(A4[0] / 2.0, 28, "Page 1")
        canvas.restoreState()

    def later_pages(canvas, docobj):
        canvas.saveState()
        canvas.setFont("Helvetica", 8.5)
        canvas.setFillColor(colors.HexColor("#" + GREY))
        canvas.drawString(left, A4[1] - 38, doc.title)
        canvas.setStrokeColor(colors.HexColor("#C8C8C8"))
        canvas.line(left, A4[1] - 44, A4[0] - right, A4[1] - 44)
        canvas.drawCentredString(A4[0] / 2.0, 28, "Page %d" % canvas.getPageNumber())
        canvas.restoreState()

    SimpleDocTemplate(path, pagesize=A4, leftMargin=left, rightMargin=right,
                      topMargin=62, bottomMargin=48, title=doc.title,
                      author="PRISM project team").build(story, onFirstPage=first_page,
                                                         onLaterPages=later_pages)
    return path


def render(doc, docx_path=None, pdf_path=None):
    """Writes the document to the requested files."""
    if docx_path:
        render_docx(doc, docx_path)
    if pdf_path:
        render_pdf(doc, pdf_path)
