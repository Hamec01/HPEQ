# R19 / 0.6.0 — HALF-TIME and SHAPER (2026-12-01)

Owner's request: Revolution should do what a host-synced half-time plug-in does (real-time half-speed playback of the
incoming audio, synced to the host tempo, 1/4 and double as well, smooth / tape options and a mix), and at least half
of what a drawn-shape modulation multi-effect does (tempo-synced drawable shapes for volume / trance gate / sidechain
pump, filter, pan, time / stutter, crush / distortion, width; curve shapes and a grid). Own code, own names, own page —
the published behaviour of such tools is the reference, not their names, art or presets.

Everything is new and **off by default**. Old projects and all 225 old programs sound bit-for-bit as before (tests).

## Where

| Part | File |
|---|---|
| DSP chain (HALF-TIME + 7 modules, shapes, makers) | `Source/DSP/RevolutionShaper.h/.cpp` |
| Parameters (44 new, appended after `bypass` / `throw*Source`) | `Source/Standalone/ModuleVariant.cpp` (`half*`, `shp*`) |
| Processor: settings, shapes as state (`SHAPER` element), page, programs | `Source/Standalone/ModulePluginProcessor.*` |
| The 51 SHAPER presets | `Source/Core/RevolutionShaperPresets.cpp` |
| The page | `Source/UI/HamloRevolutionShaperPage.*` (SIMPLE: **HALF-TIME / SHAPER** button; ADVANCED: **SHAPER** button) |
| Tests | `Tests/ShaperTests.cpp` ("Shaper R19") |
| Offline renderer | `Tests/ShaperRender.cpp` → `HamloRevolution_ShaperRender` (not built by ALL) |

## Signal flow

```
input -> sequencer (TIME / GLITCH / MOTION / SHAPE A-B / THROW A-B, unchanged)
      -> HALF-TIME -> TAPE -> STUTTER -> FILTER -> CRUSH -> VOLUME -> PAN -> WIDTH -> SHAPER MIX / OUTPUT
      -> ON / bypass ramp (as before)
```

The chain runs only when HALF-TIME or a module is on. Zero latency: every head reads audio already heard. The clock is
`q(n) = anchorQ + (n - anchorCount) · bpm / (60 fs)`, re-anchored only on a tempo change or a host jump, so the output does
not depend on the host's block size (test: blocks 1 / 64 / 127 / 512 / 4096 bit-identical). No audio-thread allocation
(histories sized in `prepare`: 13 s for HALF-TIME, 5 s for TAPE, 2.2 s of stutter loop).

## HALF-TIME

| Control | Values | What it does |
|---|---|---|
| ON | off / on | |
| SPEED | 1/2, 1/4, 1/8, 2X | 1/2: each cycle plays its first half over the whole cycle. 2X: the previous cycle, twice, at double speed |
| LENGTH | 1/4, 1/2, 1 BAR, 2 BARS | the cycle, on the host's bar grid (ppq) |
| MODE | TAPE / KEEP PITCH | TAPE = varispeed (an octave down at 1/2); KEEP PITCH = two 46 ms Hann grains, half a grain apart, each reading at the age the head had when it started |
| SMOOTH | 0..1 (default 0.15) | where a cycle restarts: a linear crossfade from the old head (carrying on) to the new cycle over 1 ms + SMOOTH × min(cycle/4, 120 ms); the gains sum to 1, so a restart never peaks above the louder head |
| TAPE | 0..1 | tape colour: low pass 18 kHz → 3.5 kHz, soft saturation, 0.55 Hz wow up to 1.2 ms |
| MIX | 0..1 | half-time against the original |

Age of the read head at `u` samples into a cycle of `L` samples: `(1 − s)·u` for speed `s < 1`; for 2X, `L − u` in the first
half and `1.5 L − u` in the second (both halves play the previous cycle at double speed).

## SHAPER modules

Each module: **ON**, **RATE** (1/16, 1/8, 1/4, 1/2, 1 bar, 2 bars, 4 bars, 1/8T, 1/4T — how long the shape lasts),
**CURVE** (STEP / LINEAR / SMOOTH between the 64 points), **DEPTH**, and a 64-point drawn shape (0 = bottom, 1 = top).
All module values pass a slew limit (full scale in 1.5 ms): a STEP gate closes to silence and opens to full level with
no click.

| Module | Shape → | Own controls |
|---|---|---|
| VOLUME | gain = 1 − DEPTH·(1 − v): trance gates, sidechain pumps, swells | |
| FILTER | cutoff = LOW·(HIGH/LOW)^v, TPT state-variable filter; DEPTH = filtered vs dry | TYPE LP / HP / BP, LOW, HIGH, RESO |
| PAN | pan = DEPTH·(2v − 1), constant-power balance | |
| WIDTH | width = 1 + DEPTH·(2v − 1): 0 mono .. 2 double width (mid / side) | |
| CRUSH | amount = v·DEPTH: sample hold 1..32 samples, 15 → 2.5 bits, drive | DRIVE |
| STUTTER | while v ≥ 0.5 the slice heard first repeats (pass 0 = the input itself, recorded; later passes crossfade 3 ms from the audio that followed the slice) | SLICE 1/4 .. 1/64, DECAY |
| TAPE | speed = 1 − DEPTH·(1 − v): the head falls behind by (1 − speed) per sample, fades out near a stop, catches up (12 ms crossfade) at the start of each RATE cycle | |

The page: module tabs with lamps (which modules are on), a CRT drawing screen (left button draws, right button erases;
GRID 4 / 8 / 16 / 32 fills whole cells, FREE draws point by point), shape makers (SINE, TRIANGLE, SAW UP, SAW DOWN,
SQUARE, PUMP, GATE (uses the GRID's cells), RANDOM, RAMP UP, RAMP DOWN, STOP, FLAT) and INVERT, the play head on the
screen, the HALF-TIME screen saying what is heard ("1 BAR CYCLE AT 1/2 — PLAYS ITS FIRST 2 BEATS, PITCH DOWN").

## State

* Parameters `halfOn .. halfMix`, `shpVolOn .. shpOutput` (44) — automatable, placed last in the host's list.
* Shapes: `<SHAPER Vol="128 hex digits" Flt=".." .../>` beside the `REVOLUTION` element; 0..255 per point.
* A state from before R19 has neither: the shapes load as defaults and every new parameter is reset to its default (off).
* The page is saved as `mode="shaper"`.

## Presets (51, genre "Shaper", programs 225 .. 275)

Programs 0 .. 224 (Default, HPEQ's 24, the 200 genre presets) are unchanged and come first. A SHAPER preset loads the
defaults, a clean sequencer (all seven lanes off, empty pattern — measured: output = input, −400 dB difference), turns
on only what its name says, draws its own shapes and opens the SHAPER page.

| Group | Presets |
|---|---|
| Half-Time (9) | Half-Time Bar Drop, Half-Time Clean, Half-Time Beat Flip, Tape Half-Time Warm, Quarter-Time Abyss, Eighth-Speed Drone, Double-Speed Rush, Half-Time Blend, Half-Time Dub Wobble |
| Gate / Pump (10) | Trance Gate 1/8, Trance Gate 1/16, Trance Gate Pattern, Dotted Gate 3/16, Gate Shuffle, Offbeat Chop, Sidechain Pump 1/4, Sidechain Pump Soft, Sidechain Pump 1/8, Bar Swell |
| Filter (7) | Filter Wobble 1/4, Filter Wobble 1/8, Filter Sweep Build, High-Pass Drain, Band-Pass Talk, Pumping Filter, Step Filter Sequence |
| Stutter / Glitch (8) | Stutter 1/16 End, Stutter 1/32 Roll, Glitch Repeat, Beat Repeat 1/8, Stutter Decay Tail, Machine Gun 1/64, Glitch Gate Combo, Stutter Roll Build |
| Tape / Speed (5) | Tape Stop 1 Bar, Tape Stop End of 4, Tape Brake Half Bar, Wow Flutter Beat, Record Drag |
| Lo-Fi / Crush (5) | Lo-Fi Crush, Crush Ramp, Bitcrush Gate 1/16, Lo-Fi Radio, Dirty Pump |
| Space / Pan (7) | Auto Pan 1/2, Auto Pan 1/16 Ping, Pan Swirl Triplet, Width Breath, Mono to Wide, Stereo Pump, Wide Gate Stereo |

## Measurements (ShaperTests, 48 kHz)

| Check | Result |
|---|---|
| New parameters moved while off | output bit-exact to before |
| HALF-TIME 1/2, 1 bar, 120 and 90 BPM | source beat 2 lands on beat 3 (peak > 0.4), nothing on beats 2 / 4 (< 0.02), cycles 2..4 |
| HALF-TIME on the host's bar | playing from ppq 6: the cycle restarts at ppq 8, beat 2 of that bar heard on its beat 3 |
| 1/4 of 2 bars / 2X of 1 bar | source beat 2 at beat 5 / 8 hits per bar on the 1/8 grid |
| Pitch | TAPE 1 kHz → 500.0 Hz; KEEP PITCH 1 kHz → 1001.0 Hz |
| Trance gate 1/16 | open −0.000 dB, closed −191 dB (4 ms clear of the edges) |
| Pump, depth 0.9 | −17.5 dB at the beat, −0.07 dB at the end of the beat |
| Stutter 1/16 and 1/64 | pass 0 bit-exact input; repeats equal the slice (error < 1e-6 outside the 3 ms fades); input back after the release |
| Clicks | largest sample step vs. a −6 dBFS 220 Hz sine's own: HALF-TIME 0.50×, VOLUME 0.90×, FILTER 2.39×, PAN 1.45×, WIDTH 1.00×, STUTTER 1.78×, TAPE 3.91× (limit 4×); CRUSH steps by design (sample hold) |
| NaN / inf in | never out |
| Blocks 1 / 64 / 127 / 512 / 4096 | bit-identical, every module |
| Every SHAPER preset (synthetic material) | 51 / 51 do what the name says — see the measure per group below |

Per-group measure (bars 2..4, 1/64-bar windows): Gate / Pump level swing ≥ 4.5 dB (weakest: Sidechain Pump Soft 5.8 dB);
Filter brightness or level swing ≥ 6 dB (weakest 15.1 dB); Space / Pan width or balance swing ≥ 6 dB (weakest 19.3 dB);
Lo-Fi / Crush added grit ≥ −30 dB (weakest −9.6 dB); Half-Time / Stutter / Tape difference to the input ≥ −10 dB with the
level within 14 dB.

*Changes after the first run (disclosed, rule 4):* the gate and pump tests first read past the end of a 2 s / 3 s signal
(test error: no audio was measured) and now use 4.5 s; the stutter test first assumed 3000 samples for a 1/16 at 120 BPM
(it is 6000; test error). The gate first closed only to −50.6 dB (one-pole 1.2 ms smoothing never reaches zero) — the
smoothing became a 1.5 ms slew limit (design fix). The Pump threshold is 4.5 dB, not 6 dB, because a 55 % pump is −6.9 dB
at the beat and −6 dB averaged over the first 1/64-bar window. Machine Gun 1/64 first covered only the last 1/8 of each
bar (−21 dB change on the synthetic loop: too subtle) and now buzzes the whole snare beats 2 and 4; Tape Brake Half Bar
first braked only the last 1/8 of each half bar (inaudible on decayed beats, −15 dB) and now brakes over beats 2 and 4.
After the first renders on owner material: the restart crossfade first brought the new head in within 1 ms while the
old one faded over SMOOTH — two downbeats summed and 2X peaked +3.1 dBFS from a −1.9 dBFS loop; now a linear crossfade.
PAN was constant-power with a √2 boost (+2.7 dB peaks); now a balance that never boosts. Band-Pass Talk / Lo-Fi Radio
get +2 / +5 dB output make-up. WIDTH presets do nothing on mono material (the boom bap loop and the a cappella are
mono: −26 .. −31 dB difference) — honest limit, they need stereo input.
Four preset names collided with old genre presets and were renamed (Half-Time Bar Drop, Double-Speed Rush, High-Pass Drain).

## Offline renders on owner material (drive D)

`HamloRevolution_ShaperRender <wav> <out dir> <bpm> <seconds>` renders every SHAPER preset through the whole plug-in
with a host transport playing from bar 1. Material and results: `D:\HamloProd VST\_compare\shaper-r19\` —
`material\` (a boom bap drum loop 84 BPM, a melodic loop 140 BPM, 24 s of an a cappella 87 BPM),
`renders\<material>\<preset>.wav`, and `boombap.tsv`, `melody.tsv`, `acapella.tsv` (level, difference, peak, largest
sample step, finite). See `docs/reports/r19/RENDERS.md` for the summary.

## Not done / limits

* No pluginval / Steinberg validator run in this pass (the owner tests through HUB in FL Studio).
* KEEP PITCH is a plain two-grain overlap-add (no transient handling): fine on vocals, keys and pads, smeared on drums —
  use TAPE for drums (that is also the classic half-time sound).
* No per-module phase offset, no swing on the shapes, no MIDI / audio-triggered envelopes, no per-point curve handles
  (curve is per module: STEP / LINEAR / SMOOTH); shapes are 64 points.
* Manual FL listening is the owner's.
