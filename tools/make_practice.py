"""Build the tiny offline document embedded in Roda's hands-on tour.

Run with Python + reportlab (the same development dependency as make_corpus.py).
The PDF contains selectable text so the user's first PDF-to-Word task has a clear result.
"""
from pathlib import Path

from reportlab.lib.colors import HexColor
from reportlab.lib.pagesizes import A4
from reportlab.pdfgen import canvas

ROOT = Path(__file__).resolve().parents[1]
RES = ROOT / "res"
TITLE = "Community open day"
SECTIONS = [
    ("Meeting notes", ["A practice document for your first Roda conversion."]),
    ("The plan", [
        "Our community open day will bring neighbours together for an afternoon",
        "of food, games and music. Everyone is welcome to join.",
    ]),
    ("What to prepare", [
        "1. Confirm the venue and arrange tables and chairs.",
        "2. Invite local volunteers to help welcome visitors.",
        "3. Prepare a simple programme and share it with the team.",
    ]),
    ("Next step", [
        "After converting this file to DOCX, open the new Word document.",
        "You should be able to select and edit these notes.",
    ]),
]


def main():
    target = RES / "practice.pdf"
    pdf = canvas.Canvas(str(target), pagesize=A4, invariant=1, pageCompression=1)
    pdf.setTitle("Roda practice document")
    pdf.setAuthor("Roda")
    pdf.setSubject("A safe, text-based PDF for the hands-on tour")
    width, height = A4
    pdf.setFillColor(HexColor("#1f7a74"))
    pdf.setFont("Helvetica-Bold", 11)
    pdf.drawString(56, height - 58, "RODA / PRACTICE DOCUMENT")
    pdf.setFillColor(HexColor("#1d2430"))
    pdf.setFont("Helvetica-Bold", 27)
    pdf.drawString(56, height - 105, TITLE)
    y = height - 150
    for heading, lines in SECTIONS:
        pdf.setFont("Helvetica-Bold", 14)
        pdf.setFillColor(HexColor("#1f7a74"))
        pdf.drawString(56, y, heading)
        y -= 26
        pdf.setFont("Helvetica", 11)
        pdf.setFillColor(HexColor("#1d2430"))
        for line in lines:
            assert pdf.stringWidth(line, "Helvetica", 11) < width - 112
            pdf.drawString(56, y, line)
            y -= 18
        y -= 25
    pdf.setStrokeColor(HexColor("#dbe2e6"))
    pdf.line(56, 92, width - 56, 92)
    pdf.setFont("Helvetica", 10)
    pdf.setFillColor(HexColor("#626d79"))
    pdf.drawString(56, 72, "Sample content only. Roda keeps this original when making your DOCX.")
    pdf.showPage()
    pdf.save()
    text = TITLE + "\n\n" + "\n\n".join(heading + "\n" + "\n".join(lines) for heading, lines in SECTIONS) + "\n"
    (RES / "practice.txt").write_text(text, encoding="utf-8")
    print(target)


if __name__ == "__main__":
    main()
