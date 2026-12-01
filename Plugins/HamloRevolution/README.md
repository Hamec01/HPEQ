# HamloRevolution 0.6.0

**0.6.0 (R19): HALF-TIME and SHAPER.** A new page (SIMPLE: **HALF-TIME / SHAPER**; ADVANCED: **SHAPER**) after the
sequencer:

* **HALF-TIME** - host-synced half speed of the incoming audio: SPEED 1/2, 1/4, 1/8 or 2X, LENGTH 1/4 .. 2 bars on the
  host's bar grid, TAPE (pitch down) or KEEP PITCH (grains), SMOOTH restarts, TAPE colour, MIX. Zero latency.
* **SHAPER** - seven drawn-shape modules, each with its own RATE (1/16 .. 4 bars, triplets), STEP / LINEAR / SMOOTH
  curve, DEPTH and a 64-point shape you draw (GRID 4 / 8 / 16 / 32 or FREE) or fill from SINE, TRIANGLE, SAW, SQUARE,
  PUMP, GATE, RANDOM, RAMP, STOP: VOLUME (trance gate, sidechain pump), FILTER (LP / HP / BP sweep), PAN, WIDTH, CRUSH
  (bits, sample rate, drive), STUTTER (slice repeats 1/4 .. 1/64, decay), TAPE (speed: tape stop, brake, drag).
* **51 new presets** (genre "Shaper": Half-Time, Gate / Pump, Filter, Stutter / Glitch, Tape / Speed, Lo-Fi / Crush,
  Space / Pan), after the 225 old programs, which are unchanged.

Everything new is off by default: old projects and all 225 old programs render bit-for-bit as before. Measured in
`Tests/ShaperTests.cpp`; details, numbers and limits in [docs/SHAPER_HALFTIME.md](docs/SHAPER_HALFTIME.md).

---

## Earlier: 0.4.0

DRUM FILL now has **AUTO COMPOSE**:filtered kick,snare and hat slices get independent
new rhythms. A formula informed by597owner-reference fills balances density,
accents,spacing,build-up and dissimilarity to the source. Eight families:SNARE
TORRENT,KICK / SNARE,HAT WEAVE,ROLL / ANSWER,TRIPLET BREAK,HALF-TIME CUT,CROSS RHYTHM,
FINAL BURST. Strong snare anchors,rising rolls,hat ratchets,pitch falls,reverse
pickups,room and actual gaps. Band/time extraction is not perfect stem separation.

Open FILL,choose1bar,AUTO COMPOSE,and set EDIT LAST to1/2/4beats. **NEW VARIATION**
keeps the source and changes the phrase;**GENERATE** captures again. KICK/SNARE/HAT
switches let you hear each part;coloured rows show their new rhythm. Four macros
remain:CHOP,ROLL,REVERSE,STOP. Load/capture,preview,WAV export and drag remain.
Match host BPM to the source;sample loading does not detect/stretch tempo.
R13 SLICER and CLASSIC / R12 RECIPES retain earlier styles. RISE,normal playback,
225programs and existing projects are unchanged.

5336native checks,444old exact renders,96new renders,225exact program/state
comparisons,pluginval5..10andSteinberg537pass. Auto64/64distinct role rhythm masks;
fixed families32/32. Independent rendered original-onset similarity median is
36.9%lower than R13;this measures rhythmic change,not musical quality. All4normal
loop sources improve;a ready-made fill stress source is effectively unchanged.
24private equal-RMS source/R13/R14comparisons prepared. No reference audio embedded.
[Report](docs/reports/r14/REPORT.md),[handoff](docs/R14_HANDOFF.md).
Delivery:dist/HamloRevolution-0.4.0-r14 and ZIP.
This is the clean feature/transition-v2 checkout of HamloRevolution,not a new
plugin. Original checkout:E:/HamloRevolution;its parked R11 draft is separate.

Windows x64 VST3 rhythmic multi-effect sequencer. SIMPLE generates genre-aware
patterns; ADVANCED edits TIME, GLITCH, MOTION, SHAPE and THROW lanes. RISE/FILL
creates transitions from captured audio or a dropped sample. Existing225programs
(Default,24Factory,200genre presets) remain in place.

**0.2.2: spatial generation.** Explicit SIMPLE **GENERATE** now creates a delay
and reverb pair. On ADVANCED, each SHAPE/THROW **GEN** builds a recipe for its
selected effect, clearing old condition/chance restrictions. Delay/reverb capture
strong attacks; repeated presses vary their capture rhythm. SHAPE creates musical
envelopes for the chosen filter, gate, pan, width, drive or crush target.

Right-click a THROW target to choose **INPUT / CHAIN**. INPUT captures the original
audio in the selected frequency band, so upstream gates/filters cannot starve
the echo. CHAIN takes the preceding effects' output. Time, note and band remain
yours when generating one lane. GEN changes that lane's visible mix/depth/tail/
tone settings. Existing project audio and all225 program loads retain their exact
old sound; press GENERATE/row GEN to opt into the new recipes.

For an obvious full-band effect, press **BOLD** on SIMPLE. It generates a strong
Chaos recipe, AMOUNT/MIX100%, FULL, fills everybar, and unlocks editing. Genre
is preserved. TOPS protects bass; fills every4bars and LOCK can make changes
less obvious. Existing projects/presets are not rewritten by this update.

The bottom toolbar is a direct sample workspace:

1. **LOAD SAMPLE** or drop mono/stereo WAV, AIFF, FLAC or supported MP3/OGG.
2. **PLAY** through current settings; **LOOP** keeps the sample running even with
   the host transport stopped. Adjust SIMPLE or ADVANCED while listening.
3. **RENDER WAV**, wait for ready, then drag **DRAG WAV** into the DAW.
   **EXPORT WAV** renders to a chosen filename instead.
4. **USE INPUT** stops auditioning and returns to processing the track.

Main samples are limited to60seconds at8..192kHz. Loading/rate conversion/rendering
run off audio. Exports keep the mono/stereo host layout, one source pass plus
0/2/4/8seconds tail,32-bit float, without automatic normalization/limiting.
The source waveform is shown. Changed settings/source/tail require a new render.
Workspace audio is temporary, not embedded in projects; reload it after reopening.

On RISE/FILL the toolbar loads, previews, saves and drags the generated transition;
it retains its24-bit transition format. Rerendering never overwrites a WAV already
dragged into the DAW. Main and transition sources remain separate.

4365native checks pass; all225 R9 program renders and old-state reloads remain
exact,16/16 new spatial probes pass. pluginval5–10 and Steinberg537/537pass.
[R10 report](docs/reports/r10/REPORT.md), [spatial contracts](docs/THROW_GENERATION.md),
[R9 workspace report](docs/reports/r9/REPORT.md),
[sample contracts](docs/SAMPLE_WORKBENCH.md), [handoff](docs/NEXT_STAGE.md).
Manual FL/Explorer cross-application drag/listening remains unclaimed.

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -DHAMLO_REVOLUTION_JUCE_DIR=E:/HPEQ/build/_deps/juce-src
cmake --build build --config Release --target HamloRevolution_VST3 HamloRevolution_Tests -- /m:2 /v:minimal
build/Release/HamloRevolution_Tests.exe
```

VST: `build/HamloRevolution_artefacts/Release/VST3/HamloRevolution.vst3`.
Delivery: `dist/HamloRevolution-0.4.0-r14-win64-vst3.zip`, SHA256 beside it.
The installed copy is untouched. No installer, push or subtree was produced.
