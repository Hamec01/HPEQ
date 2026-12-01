"""R19: summarise the SHAPER preset renders (HamloRevolution_ShaperRender .tsv outputs) into docs/reports/r19/RENDERS.md.

usage: python -I Tools/r19_renders_report.py <render dir with *.tsv> <output .md>
"""
import os
import sys


def read(path):
    rows = {}
    head = ""
    with open(path, encoding="utf-8") as f:
        lines = f.read().splitlines()
    head = lines[0] if lines else ""
    for line in lines[2:]:
        parts = line.split("\t")
        if len(parts) >= 7:
            rows[parts[0]] = parts[1:]
    return head, rows


def main():
    src, out = sys.argv[1], sys.argv[2]
    names = [("boombap.tsv", "Boom bap drums 84 BPM"), ("melody.tsv", "Melodic loop 140 BPM"), ("acapella.tsv", "A cappella 87 BPM")]
    tables = [(label,) + read(os.path.join(src, n)) for n, label in names if os.path.exists(os.path.join(src, n))]
    presets = list(tables[0][2].keys()) if tables else []
    lines = ["# R19 SHAPER presets rendered on owner material (drive D)", "",
             "Rendered by `HamloRevolution_ShaperRender` through the whole plug-in, host transport playing from bar 1 at the",
             "material's tempo, blocks of 512. Per preset and material: level change (dB, whole render), difference to the",
             "input (dB relative to the input), output peak (dBFS) and whether every sample is finite. WAVs:",
             "`D:\\HamloProd VST\\_compare\\shaper-r19\\renders\\<material>\\<preset>.wav`.", ""]
    for label, head, _ in tables:
        lines.append("* " + label + ": `" + head + "`")
    lines += ["", "| Preset | " + " | ".join(t[0] + " level / diff / peak" for t in tables) + " | finite |",
              "|---|" + "---|" * len(tables) + "---|"]
    allFinite = True
    for p in presets:
        cells = []
        finite = True
        for _, _, rows in tables:
            r = rows.get(p)
            if r is None:
                cells.append("-")
                continue
            cells.append(f"{r[0]} / {r[1]} / {r[2]}")
            finite = finite and r[5] == "yes"
        allFinite = allFinite and finite
        lines.append(f"| {p} | " + " | ".join(cells) + f" | {'yes' if finite else 'NO'} |")
    lines += ["", f"{len(presets)} presets x {len(tables)} materials; every sample finite: {'yes' if allFinite else 'NO'}.", ""]
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))


if __name__ == "__main__":
    main()
