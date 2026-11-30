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

## Second pass 2026-11-30 (material m2, method changes disclosed)

The open items above were re-checked on a second PC, where `material-v2` was not available. Substitute clips with
the same file names were built from the owner's sample packs (script outside the repo; 48 kHz float, 4.0 s, peak
-6 dBFS). Unlike the first material, one-shot groups are patterns whose last hit rings out before 4 s, loops end
with a 250 ms fade, and vocal / keys / samples / bass clips have phrase pauses with a room floor near -66 dBFS RMS.
Numbers are therefore not comparable with `results/<Name>.tsv`; `results/m2/*_before.tsv` and `*_after.tsv` are
both from this material and this tool.

Tool changes made before the m2 "before" run (first-pass runs used the earlier tool):
- a sidechain bus, when the plug-in has one, gets `Kick-0.wav` as the key (first pass fed nothing, so every
  external-key Duck preset of Zastava passed bit-exact);
- latency is read after the render (Shirota could change it with the program's engine);
- `ring_db` skips bins where the input lies more than 10 dB under its own 1/3-octave median: a reverb filling a
  dip of the source is not a resonance (first pass: Snare-0 had a dip near 7 kHz, which every diffusing plug-in
  "rang" at, Shirota included);
- new column `late_tail_dbfs`: absolute output level 0.5 .. 2 s after the clip (noise / hum left behind);
- `PRESET_AUDIT_DUMP=<dir>` writes every aligned output as a float WAV.

What the first-pass open items turned out to be:
| item | first pass | m2 | verdict |
|---|---|---|---|
| Comp / Mag / RedWall / Udarnik / Fader level jumps > 3 dB | 25..60 % | - | owner: level changes are fine while the output stays under the threshold; none of them goes over 0 dBFS |
| Shirota drum-bus overs | +1..+4 dBFS | +3.83 dBFS worst, 5 rows over 0 | real: fixed by the V2 output ceiling |
| Mag 808 noise tail | -28 dB | worst -56 dB right after the sound, -99 dBFS from 0.5 s on | the first clips were cut mid-note and the filters rang; no noise tail |
| Verb small rooms, metal at 6.7..7 kHz | +13..16 dB | Kick Room +6..7 dB at 2 kHz, Reverse Break +7..9 dB at 8..10 kHz; drum-clip median 2.3, p90 6.7 | the 7 kHz peak was the clip's dip; a mild narrow colour remains in the two shortest rooms |
| Zastava gates never close | 140 / 376 bit-exact | Duck 64 / 64 work with the key; Clean lowers vocal pauses by 6..8 (Gentle), 14..15 (Medium), 27..29 dB (Strong) with phrases at +0.00 dB | test artifacts: no key, no pauses in the clips |
