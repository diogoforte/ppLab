#!/usr/bin/env python3
"""Render docs/Relatorio.md to docs/Relatorio.pdf using reportlab.

A small, dependency-light Markdown subset renderer: headings, paragraphs,
bullet/numbered lists, fenced code blocks, tables, horizontal rules and inline
**bold** / `code`. Run after editing the report:

    python tools/make_report_pdf.py
"""
from __future__ import annotations

import html
import os
import re

from reportlab.lib import colors
from reportlab.lib.enums import TA_LEFT
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle, getSampleStyleSheet
from reportlab.lib.units import mm
from reportlab.platypus import (HRFlowable, ListFlowable, ListItem, Paragraph,
                                Preformatted, SimpleDocTemplate, Spacer, Table,
                                TableStyle)

ACCENT = colors.HexColor("#1E49A8")
CODE_BG = colors.HexColor("#F2F3F7")
GRID = colors.HexColor("#C7CDDA")


def styles():
    ss = getSampleStyleSheet()
    base = ss["BodyText"]
    base.fontName = "Helvetica"
    base.fontSize = 10.5
    base.leading = 15
    base.alignment = TA_LEFT
    base.spaceAfter = 6

    out = {
        "body": base,
        "h1": ParagraphStyle("h1", parent=base, fontName="Helvetica-Bold",
                             fontSize=19, leading=23, spaceBefore=10, spaceAfter=8,
                             textColor=ACCENT),
        "h2": ParagraphStyle("h2", parent=base, fontName="Helvetica-Bold",
                             fontSize=14, leading=18, spaceBefore=12, spaceAfter=5,
                             textColor=ACCENT),
        "h3": ParagraphStyle("h3", parent=base, fontName="Helvetica-Bold",
                             fontSize=11.5, leading=15, spaceBefore=8, spaceAfter=3),
        "quote": ParagraphStyle("quote", parent=base, fontName="Helvetica-Oblique",
                               leftIndent=10, textColor=colors.HexColor("#55606F")),
        "cell": ParagraphStyle("cell", parent=base, fontSize=9.5, leading=12,
                               spaceAfter=0),
        "code": ParagraphStyle("code", parent=base, fontName="Courier",
                               fontSize=8.8, leading=11.5),
    }
    return out


def inline(text: str) -> str:
    """Convert a small subset of inline Markdown to reportlab markup."""
    # Protect code spans first.
    spans = []

    def stash(m):
        spans.append(html.escape(m.group(1)))
        return f"\x00{len(spans) - 1}\x00"

    text = re.sub(r"`([^`]+)`", stash, text)
    text = html.escape(text)
    text = re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", text)
    text = re.sub(r"(?<!\w)\*(.+?)\*(?!\w)", r"<i>\1</i>", text)
    text = re.sub(r"\[(.+?)\]\((.+?)\)", r"\1", text)  # drop link URLs

    def restore(m):
        code = spans[int(m.group(1))]
        return f'<font face="Courier" backColor="#F2F3F7">{code}</font>'

    return re.sub(r"\x00(\d+)\x00", restore, text)


def make_table(rows, st):
    header = [Paragraph(inline(c), ParagraphStyle("hc", parent=st["cell"],
              fontName="Helvetica-Bold")) for c in rows[0]]
    body = [[Paragraph(inline(c), st["cell"]) for c in r] for r in rows[1:]]
    data = [header] + body
    t = Table(data, repeatRows=1, hAlign="LEFT")
    t.setStyle(TableStyle([
        ("GRID", (0, 0), (-1, -1), 0.5, GRID),
        ("BACKGROUND", (0, 0), (-1, 0), colors.HexColor("#E8ECF6")),
        ("VALIGN", (0, 0), (-1, -1), "TOP"),
        ("LEFTPADDING", (0, 0), (-1, -1), 5),
        ("RIGHTPADDING", (0, 0), (-1, -1), 5),
        ("TOPPADDING", (0, 0), (-1, -1), 3),
        ("BOTTOMPADDING", (0, 0), (-1, -1), 3),
    ]))
    return t


def parse(md: str, st):
    flow = []
    lines = md.splitlines()
    i = 0
    n = len(lines)

    def split_row(line):
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        return cells

    while i < n:
        line = lines[i]
        stripped = line.strip()

        if not stripped:
            i += 1
            continue

        # Fenced code block
        if stripped.startswith("```"):
            i += 1
            code = []
            while i < n and not lines[i].strip().startswith("```"):
                code.append(lines[i])
                i += 1
            i += 1  # closing fence
            box = Table([[Preformatted("\n".join(code), st["code"])]],
                        colWidths=[170 * mm])
            box.setStyle(TableStyle([
                ("BACKGROUND", (0, 0), (-1, -1), CODE_BG),
                ("BOX", (0, 0), (-1, -1), 0.5, GRID),
                ("LEFTPADDING", (0, 0), (-1, -1), 6),
                ("RIGHTPADDING", (0, 0), (-1, -1), 6),
                ("TOPPADDING", (0, 0), (-1, -1), 5),
                ("BOTTOMPADDING", (0, 0), (-1, -1), 5),
            ]))
            flow.append(box)
            flow.append(Spacer(1, 5))
            continue

        # Horizontal rule
        if re.fullmatch(r"-{3,}", stripped):
            flow.append(Spacer(1, 3))
            flow.append(HRFlowable(width="100%", thickness=0.6, color=GRID))
            flow.append(Spacer(1, 3))
            i += 1
            continue

        # Headings
        m = re.match(r"(#{1,3})\s+(.*)", stripped)
        if m:
            level = len(m.group(1))
            flow.append(Paragraph(inline(m.group(2)), st[f"h{level}"]))
            i += 1
            continue

        # Tables (block of pipe lines)
        if stripped.startswith("|") and i + 1 < n and re.search(r"-{2,}", lines[i + 1]):
            rows = [split_row(stripped)]
            i += 2  # skip header + separator
            while i < n and lines[i].strip().startswith("|"):
                rows.append(split_row(lines[i]))
                i += 1
            flow.append(make_table(rows, st))
            flow.append(Spacer(1, 6))
            continue

        # Block quote
        if stripped.startswith(">"):
            quote = []
            while i < n and lines[i].strip().startswith(">"):
                quote.append(lines[i].strip()[1:].strip())
                i += 1
            flow.append(Paragraph(inline(" ".join(quote)), st["quote"]))
            continue

        # Bullet list
        if re.match(r"[-*]\s+", stripped):
            items = []
            while i < n and re.match(r"[-*]\s+", lines[i].strip()):
                items.append(ListItem(Paragraph(inline(lines[i].strip()[2:]), st["body"]),
                                      leftIndent=12))
                i += 1
            flow.append(ListFlowable(items, bulletType="bullet", start="•",
                                     leftIndent=14))
            continue

        # Numbered list
        if re.match(r"\d+\.\s+", stripped):
            items = []
            while i < n and re.match(r"\d+\.\s+", lines[i].strip()):
                text = re.sub(r"^\d+\.\s+", "", lines[i].strip())
                items.append(ListItem(Paragraph(inline(text), st["body"]), leftIndent=12))
                i += 1
            flow.append(ListFlowable(items, bulletType="1", leftIndent=16))
            continue

        # Paragraph (join consecutive plain lines)
        para = [stripped]
        i += 1
        while i < n and lines[i].strip() and not re.match(
                r"(#{1,3}\s|[-*]\s|\d+\.\s|>|\|||```)", lines[i].strip()) \
                and not re.fullmatch(r"-{3,}", lines[i].strip()):
            para.append(lines[i].strip())
            i += 1
        flow.append(Paragraph(inline(" ".join(para)), st["body"]))

    return flow


def main():
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    md_path = os.path.join(here, "docs", "Relatorio.md")
    pdf_path = os.path.join(here, "docs", "Relatorio.pdf")

    with open(md_path, encoding="utf-8") as fh:
        md = fh.read()

    st = styles()
    doc = SimpleDocTemplate(pdf_path, pagesize=A4,
                            leftMargin=20 * mm, rightMargin=20 * mm,
                            topMargin=18 * mm, bottomMargin=18 * mm,
                            title="Relatorio Tecnico - Park Out")
    doc.build(parse(md, st))
    print(f"wrote {pdf_path}")


if __name__ == "__main__":
    main()
