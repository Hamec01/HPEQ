# HamloRack mastering bank (2026-12-01)

The owner could not hear the old bank (250 task presets + 20 Rack Power chains) work on a master, so it was removed
and replaced by 100 mastering presets. Source: `scripts/hamlorack/master_presets.py` ->
`Assets/Presets/HamloRack/master.json` (embedded as `master_json`), calibrated by `HPEQ_RackMaster`
([calibration report](MASTER_BANK_CALIBRATION.md)).

## How a preset is built

A mastering chain in serial layers, the order iZotope Ozone uses for its modules (tonal EQ / dynamic EQ -> dynamics ->
exciter -> imager -> maximizer), each stage a named layer you can open, solo, mute or switch off:

| stage | rack feature |
|---|---|
| Tone / Dynamic EQ | the layer's EQ points; DYNAMIC points cut or lift only when a band sticks out (Ozone Stabilizer / Dynamic EQ idea); DETECT VOICE = a master de-esser |
| Glue / Bands | HamloComp on the whole layer, or crossover regions with their own compressor (multiband) |
| Colour | HamloMag (tape, tube, iron, germanium, vinyl, sampler), per band in regions; the Lenin / Stalin tubes |
| Image | HamloShirota multiband width with mono bass; MID / SIDE layers |
| Ceiling | HamloRedWall last, true peak on; output gain and the tubes run before it (master route) |

Experimental presets use Revolution TIME actions (HALF, STOP, REVERSE, 2X) on the master or on a band, a drawn
Fader volume shape as a sidechain-style pump, a Zastava rhythm gate, Echo throws on the side channel and a shimmer
plate on the high band.

## Collections (10 x 10)

| collection | what for |
|---|---|
| Streaming -14 | full chains per genre at -14 LUFS / -1 dBTP (Boom Bap, Trap, Techno, DnB, Lo-fi -16, Vocal Pop, Live, Acoustic -16, Cinematic -16, R&B) |
| Loud and Club | -9 / -7.5 LUFS masters per genre (Trap, Techno, DnB, Boom Bap, Hard Techno, Jump-Up, Rage, Drill, House, Phonk) |
| Tonal Balance | dynamic EQ fixes: harsh top, low mud, air, vocal presence, dark mix, boomy room, de-ess, 808 resonance, cymbal wash, all-in-one |
| Low End | mono bass, sub tighten, kick / bass glue, 808 phone harmonics, low punch, sub safety limit, warm low tape, club focus, reese, thump |
| Width and Image | mono-safe width, side air, mid focus, narrow to wide, mono check, stereo repair, wide pads, lo-fi narrow, M/S balance, band widths |
| Colour and Exciter | tape, Lenin, Stalin, Lenin into Stalin, multiband exciter, vinyl, germanium edge, console glue, 12-bit sampler, soft clip |
| Dynamics and Glue | 2:1 glue, opto, 3- and 4-band, parallel NY, per-band transient impact, upward rider, punch preserve, leveller, M/S ride |
| Repair and Utility | rumble, harsh rescue, demo revive, click soften, DELTA and UNITY listening, phone check, vinyl prep, gain stage, ceiling only |
| Experimental Rack | half-time ending, tape stop, stutter fill, quarter pump, side echo throw, ambience glue, shimmer top, gate, reverse swell, 2X hats |
| Genre Finals | everything at once per genre (Boom Bap, Trap, Techno, DnB, Lo-fi, Drill, House, Phonk, Ambient, Pop Vocal) |

## Calibration

`HPEQ_RackMaster calibrate <master.json> <report.md> <premaster.wav>...` reads 20 s from the middle of each reference,
normalizes it to -18 LUFS integrated (a usual premaster level) and moves **only** the ceiling's LOUDNESS until the
mean integrated loudness over the references reaches the preset's target. Nothing else is fitted. Listening tools
(characters "check": DELTA / UNITY, mono check, phone check) keep their authored loudness.

The references were three full mixes from the owner's `D:\Downloads\mp3\Suno Sample`. They are finished masters
turned down to -18 LUFS, so they have less crest factor than a real premaster: on a dynamic premaster the same preset
reaches its target with a little more limiting. Loudness depends on the material; the ceiling's LOUDNESS is the one
knob to adjust.

Sources for the targets: streaming normalizes around -14 LUFS (Apple about -16), Spotify advises a -2 dBTP ceiling
for masters louder than -14 LUFS; club masters usually sit around -6 .. -9 LUFS
([Mastering The Mix](https://www.masteringthemix.com/pages/how-loud-should-you-master),
[iZotope: mastering for streaming](https://www.izotope.com/en/learn/mastering-for-streaming-platforms),
[Gearnews](https://www.gearnews.com/loudness-war-studio/)). Ozone's module set:
[iZotope Ozone](https://www.izotope.com/en/products/ozone), [Sound On Sound review of Ozone 12](https://www.soundonsound.com/reviews/izotope-ozone-12-advanced).

## Not done

No owner listening yet; no per-genre reference tracks were used (only three mixes). The old bank's scripts
(`build_bank.py`, `finish_bank.py`, `power_presets.py`, `recipes.py` helpers are still used) and its reports stay as history.
