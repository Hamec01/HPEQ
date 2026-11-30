# PresetAudit

A small VST3 host that plays every genre preset of a Hamlo plug-in over a material clip of its group
(Kick preset -> kick clips, Vocals -> vocal clips ...) and measures what a listener hears:

| column | meaning |
|---|---|
| `change_db` | latency-aligned output minus input, relative to the input. Below -26 dB is practically inaudible, -26..-18 subtle, -18..-8 clear, above -8 strong |
| `level_db` | output energy minus input energy. Loudness jumps make A/B misleading: louder sounds "better", quieter "worse" |
| `peak_dbfs` | output peak |
| `ring_db`, `ring_hz` | the largest narrow boost of the output/input spectrum above its own 1/3-octave median. Also counts harmonics a saturator adds and notes a long reverb tail holds, so read it with the preset type in mind |
| `tail_db` | output after the clip ends, relative to the clip's output (should be silence for EQ / dynamics / saturation) |

## Run

```powershell
cmake -S tools/PresetAudit -B tools/PresetAudit/build -G "Visual Studio 18 2026" -A x64
cmake --build tools/PresetAudit/build --config Release
cd tools/PresetAudit
# program names of a plug-in (lists/<Name>.txt), then program -> clip maps from the preset sources
build/PresetAudit_artefacts/Release/PresetAudit.exe "<path>/HamloVerb.vst3" x list lists/HamloVerb.txt
python -I make_maps.py HamloVerb
build/PresetAudit_artefacts/Release/PresetAudit.exe "<path>/HamloVerb.vst3" "<material-v2 dir>" maps/HamloVerb.tsv results/HamloVerb.tsv
python -I summarize.py HamloComp HamloEcho HamloFader HamloMag HamloRedWall HamloShirota HamloUdarnik HamloVerb HamloZastava HamloTochka
```

Material: `out/rack-complete/material-v2` (float WAV, peak -6 dBFS, two clips per group; local, not in git).
Copy it to the other PC or point the tool at any folder with the same file names.

## Results 2026-11-30

`results/<Name>.tsv` are the installed 2026-11-29 builds; `HamloVerb_after2.tsv` is after the shimmer fix and
`*_final.tsv` (when present) after this commit. `results/SUMMARY.md` is the table.

Findings: presets are rarely too weak; the usual problem is that they make the sound quieter or louder.
Verb (median -7.3 dB, worst -21 dB) and Echo (-5 dB) lowered the dry source because MIX crossfaded it away.
Fixed with KEEP DRY on for new instances (Echo got a new `scoreKeepDry` parameter). Verb shimmer presets sang a
tone 24..39 dB above its surroundings (Silver Cloud, Endless Sky, Octave Rain, Piano Octave): shimmer feedback
0.35 -> 0.12, amount 0.3/0.15 -> 0.1/0.08, Silver Cloud +24 -> +12 st. Remaining open items, not changed yet:
loudness jumps > 3 dB in 25..60 % of Comp / Mag / RedWall / Udarnik / Fader presets, 8 Shirota drum-bus presets
peaking +1..+4 dBFS, Mag 808 distortion presets leaving a -28 dB noise tail, small Verb rooms with a metallic
peak +13..16 dB around 6.7..7 kHz on drums, Zastava gates that never close on sustained material.
