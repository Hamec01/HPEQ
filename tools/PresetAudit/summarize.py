"""Summary of results/*.tsv: how audible each plug-in's genre presets are, level jumps, overs and added resonances."""
import csv, pathlib, statistics, sys

HERE = pathlib.Path(__file__).parent
# change_db = residual vs dry. Rough audibility on a solo source:
#   < -26 dB  inaudible / placebo     -26..-18  subtle (needs A/B)     -18..-8  clear     > -8  strong
INAUDIBLE, SUBTLE = -26.0, -18.0
RING = 6.0  # narrow boost above its 1/3-octave surroundings, dB

def rows(plugin):
    with open(HERE / "results" / f"{plugin}.tsv", encoding="utf-8") as f:
        return list(csv.DictReader(f, delimiter="\t"))

out = ["| plug-in | presets | median change | inaudible | subtle | level jump >3 dB | over 0 dBFS | ring >6 dB |",
       "|---|---|---|---|---|---|---|---|"]
details = []
for plugin in sys.argv[1:]:
    try:
        data = rows(plugin)
    except FileNotFoundError:
        continue
    by = {}
    for r in data:
        by.setdefault(r["program"], []).append(r)
    change = {p: max(float(r["change_db"]) for r in rs) for p, rs in by.items()}  # the more audible of its two clips
    level = {p: max(abs(float(r["level_db"])) for r in rs) for p, rs in by.items()}
    peak = {p: max(float(r["peak_dbfs"]) for r in rs) for p, rs in by.items()}
    ring = {p: max(rs, key=lambda r: float(r["ring_db"])) for p, rs in by.items()}
    n = len(by)
    inaud = [p for p in by if change[p] < INAUDIBLE]
    subtle = [p for p in by if INAUDIBLE <= change[p] < SUBTLE]
    jumps = [p for p in by if level[p] > 3]
    overs = [p for p in by if peak[p] > 0]
    rings = [p for p in by if float(ring[p]["ring_db"]) > RING]
    pct = lambda xs: f"{len(xs)} ({100 * len(xs) // max(n, 1)} %)"
    out.append(f"| {plugin} | {n} | {statistics.median(change.values()):.1f} dB | {pct(inaud)} | {pct(subtle)} | {pct(jumps)} | {pct(overs)} | {pct(rings)} |")
    details.append(f"\n## {plugin}\n")
    groups = {}
    for p, rs in by.items():
        groups.setdefault(rs[0]["clip"].split("-")[0], []).append(change[p])
    details.append("Median change by clip group: " + ", ".join(f"{g} {statistics.median(v):.1f}" for g, v in sorted(groups.items())))
    worst = sorted(rings, key=lambda p: -float(ring[p]["ring_db"]))[:8]
    if worst:
        details.append("\nStrongest added resonances: " + "; ".join(f"{by[p][0]['name']} {float(ring[p]['ring_db']):.1f} dB @ {ring[p]['ring_hz']} Hz ({ring[p]['clip']})" for p in worst))
    quiet = sorted(inaud, key=lambda p: change[p])[:8]
    if quiet:
        details.append("\nLeast audible: " + "; ".join(f"{by[p][0]['name']} {change[p]:.1f}" for p in quiet))
    if overs:
        details.append("\nOver 0 dBFS: " + "; ".join(f"{by[p][0]['name']} {peak[p]:+.1f}" for p in sorted(overs, key=lambda p: -peak[p])[:8]))
text = "\n".join(out) + "\n" + "\n".join(details) + "\n"
(HERE / "results" / "SUMMARY.md").write_text(text, encoding="utf-8")
print(text)
