# HamloRedWall

HamloProd's limiter as its own VST3 plug-in (Windows x64), extracted from [HPEQ](../HPEQ) on 2026-10-28 like
HamloComp and HamloUdarnik; developed separately from here, improvements carried back
([docs/SYNC_WITH_HPEQ.md](docs/SYNC_WITH_HPEQ.md)).

- **DSP**: the M6 look-ahead limiter and the RedWall core: LOUDNESS push, GLASNOST / STAKHANOV / OCTOBER, TRUE PEAK
  (4x polyphase), AUTO release, LINK, MONITOR unity / delta, OUTPUT (`Source/DSP/`, every law in `HamloRedWall.h`).
- **Page**: Black Steel (1180 x 700, resizable 0.5 .. 2 x) (`Source/UI/`).
- **Plug-in**: the IDs and identity of HPEQ's HamloRedWall module VST3 (HamloProd / BBLB / HmRw), so its projects open
  here; MIX, ON, 6 presets, mono and stereo, a fixed latency of 488 samples at 48 kHz (`Source/Plugin/`).

## 0.4.0: two-stage limiting (2026-12-01)

TWO STAGE (off by default; older projects open with it off) adds a slow stage with its own **ATTACK** before the
look-ahead core, which then takes only the short peaks with a 1 ms release; **TRANSIENTS** links the fast stage apart
from LINK. Measured on drive-D material against the one-stage limiter in the same run: bass THD 0.23 % -> 0.000 %
(30 / 40 / 50 Hz), IMD -57.8 -> -125.7 dB, pumping -7.6 dB / 65 ms -> -7.2 dB / 50 ms, loudness for a 6 dB push
4.17 -> 4.47 LU (target 4.5 and +0.4 LU: not met). Six TWO STAGE presets appended after the genre presets. Design,
targets and every tuning step: [docs/REDWALL_TWO_STAGE.md](docs/REDWALL_TWO_STAGE.md).

## Build

```
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 [-DHAMLOREDWALL_JUCE_DIR=<JUCE 8.0.12 checkout>]
cmake --build build --config Release --target HamloRedWall_VST3 HamloRedWall_Tests HamloRedWall_Reference
build\Release\HamloRedWall_Tests.exe
```

Installer: `powershell -ExecutionPolicy Bypass -File Installer\Build-Installer.ps1`.

Status: [docs/reports/M0_EXTRACTION_REPORT.md](docs/reports/M0_EXTRACTION_REPORT.md).
