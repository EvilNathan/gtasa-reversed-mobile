#!/usr/bin/env python3
"""Generate docs/assets/progress.svg from docs/PROGRESS.md (generated ledger data)."""
import re, html, pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
text = (ROOT / "docs/PROGRESS.md").read_text()

def grab(label):
    m = re.search(rf"{label}: \*\*(\d+) / (\d+)\*\* \(([\d.]+)%\)", text)
    return int(m.group(1)), int(m.group(2)), float(m.group(3))

game = grab("Game reversed \\+ verified")
lib = grab("Library/CRT reversed \\+ verified")
total = grab("Total reversed \\+ verified")

def table(section):
    rows = []
    in_sec = False
    for line in text.splitlines():
        if line.startswith("## "):
            in_sec = section in line
            continue
        if in_sec and line.startswith("|") and "---" not in line and "Total" not in line:
            cells = [c.strip() for c in line.strip("|").split("|")]
            if len(cells) >= 4 and cells[1].isdigit():
                rows.append((cells[0], int(cells[1]), int(cells[3])))
    return rows

subs = table("By subsystem")
libs = table("By library")

W, PAD = 860, 28
ACCENT, BG, CARD, FG, MUTED, TRACK = "#00E676", "#0d1117", "#161b22", "#e6edf3", "#8b949e", "#21262d"

def bar(x, y, w, pct, h=10):
    fill = max(0.0, min(100.0, pct)) / 100 * w
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{h/2}" fill="{TRACK}"/>'
            f'<rect x="{x}" y="{y}" width="{fill:.1f}" height="{h}" rx="{h/2}" fill="{ACCENT}"/>')

parts, y = [], 0
# header
parts.append(f'<text x="{PAD}" y="42" font-size="22" font-weight="700" fill="{FG}">Reverse progress</text>')
parts.append(f'<text x="{W-PAD}" y="42" font-size="13" text-anchor="end" fill="{MUTED}">libGTASA.so · arm64-v8a</text>')
y = 62
# big total
parts.append(f'<rect x="{PAD}" y="{y}" width="{W-2*PAD}" height="104" rx="12" fill="{CARD}"/>')
parts.append(f'<text x="{PAD+20}" y="{y+44}" font-size="40" font-weight="800" fill="{ACCENT}">{total[2]:.2f}%</text>')
parts.append(f'<text x="{PAD+20}" y="{y+68}" font-size="13" fill="{MUTED}">{total[0]:,} / {total[1]:,} functions reversed</text>')
parts.append(bar(PAD+20, y+80, W-2*PAD-40, total[2], 12))
y += 124
# game + library cards
for i, (label, d) in enumerate([("Game", game), ("Library / CRT", lib)]):
    x = PAD + i * ((W - 2*PAD - 16)//2 + 16)
    w = (W - 2*PAD - 16)//2
    parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="84" rx="12" fill="{CARD}"/>')
    parts.append(f'<text x="{x+18}" y="{y+30}" font-size="14" font-weight="600" fill="{FG}">{label}</text>')
    parts.append(f'<text x="{x+w-18}" y="{y+30}" font-size="14" font-weight="700" text-anchor="end" fill="{ACCENT}">{d[2]:.2f}%</text>')
    parts.append(f'<text x="{x+18}" y="{y+50}" font-size="12" fill="{MUTED}">{d[0]:,} / {d[1]:,} functions</text>')
    parts.append(bar(x+18, y+60, w-36, d[2]))
y += 108

def section(title, rows):
    global y
    parts.append(f'<text x="{PAD}" y="{y+16}" font-size="15" font-weight="700" fill="{FG}">{title}</text>')
    y += 30
    col_w = (W - 2*PAD - 16)//2
    rows_per_col = (len(rows) + 1)//2
    for i, (name, tot, rev) in enumerate(rows):
        col, row = divmod(i, rows_per_col)
        x = PAD + col * (col_w + 16)
        yy = y + row * 34
        pct = rev / tot * 100 if tot else 0
        parts.append(f'<text x="{x}" y="{yy+12}" font-size="12" fill="{FG}">{html.escape(name)}</text>')
        parts.append(f'<text x="{x+col_w}" y="{yy+12}" font-size="11" text-anchor="end" fill="{MUTED}">{rev:,}/{tot:,} · {pct:.0f}%</text>')
        parts.append(bar(x, yy+18, col_w, pct, 6))
    y += rows_per_col * 34 + 14

section("Game subsystems", subs)
section("Libraries", libs)
parts.append(f'<text x="{PAD}" y="{y+14}" font-size="11" fill="{MUTED}">Reversed = rewritten from disassembly/DWARF, host-tested. Verified (on-device A/B) is tracked separately in docs/PROGRESS.md.</text>')
H = y + 34

svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
       f'font-family="-apple-system,Segoe UI,Roboto,Helvetica,Arial,sans-serif">'
       f'<rect width="{W}" height="{H}" rx="16" fill="{BG}"/>' + "".join(parts) + "</svg>\n")
out = ROOT / "docs/assets/progress.svg"
out.parent.mkdir(parents=True, exist_ok=True)
out.write_text(svg)
print(f"wrote {out} ({len(svg)} bytes, total {total[2]:.2f}%)")
