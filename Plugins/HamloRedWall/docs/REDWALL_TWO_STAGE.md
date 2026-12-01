# HamloRedWall 0.4.0: the two-stage limiter (TWO STAGE, ATTACK, TRANSIENTS)

Owner (2026-12-01), after comparing with a well-known two-stage limiter: "our RedWall has neither attack nor
transients". The v2 report left R6 (loudness for the push) unmet at 3.95 LU against 4.5 LU; the cause is the
single stage: one look-ahead gain path must catch both the short peaks and the body of the music, so a release
short enough to be loud distorts the bass and a release long enough to be clean ducks. Targets written **before**
the baseline and the code.

## 1. Reference behaviour used

| Reference | Published behaviour used here |
|---|---|
| Two-stage look-ahead limiters (e.g. FabFilter Pro-L 2 manual: Attack / Release, "Channel linking: Transients / Release") | a fast look-ahead stage takes the short peaks; a slower stage with its own attack and release takes the sustained level; the attack sets how much of a hit the slow stage reacts to; channel linking can be set apart for the transients (fast stage) and the release (slow stage) [1] |
| Limiter design (Sound On Sound, limiter release) | a short release follows each cycle of a bass note and distorts it, a long one pumps; splitting the work keeps the bass clean and the level up [2] |

Nothing is copied: the names, the law and the defaults are RedWall's own.

## 2. New controls (all off / neutral by default)

- **TWO STAGE** (new `twoStage`, OFF / ON, default OFF): OFF = exactly today's RedWall (bit-identical).
- **ATTACK** (new `attackMs`, 1 .. 200 ms): the slow stage's attack. Short = the slow stage reacts to hits too
  (denser, more ducking); long = the hits pass to the fast stage (punchier, the body untouched).
- **TRANSIENTS** (new `transientLink`, 0 .. 100 %): channel link of the fast stage. LINK then sets the slow stage
  (the release). 100 % = both channels together.

The law (ON): per channel the required reduction r = max(0, -20 log10 t) dB (t = ceiling / level as today, after
LOUDNESS, OCTOBER and TRUE PEAK); LINK mixes r with the louder channel's; the slow envelope e follows r with ATTACK
(rising) and RELEASE / AUTO (falling); the slow gain s = 10^(-e / 20) multiplies the signal **before** the fast
stage; the fast stage is today's look-ahead core on that signal (its target t / s, TRANSIENTS as its link, its own
short release). The fast stage still sees every sample, so LIMIT holds exactly as before.

## 3. Measurements (`HamloRedWall_Lab`, the same run gives ONE stage and TWO stage) and targets

Material (drive D, converted to 48 kHz WAV, 25 s from the middle; `D:\HamloProd VST\_compare\redwall-2stage\material`):
mix1 boom bap ("Pain", -17.2 LUFS), mix2 trap ("NOIR", -16.5 LUFS), mix3 jungle / DnB ("Ruronin", -12.4 LUFS),
drumbus (a drum stem, -12.7 LUFS). The v2 clips (mixdown_* in a temporary folder) no longer exist, so R6 is measured
again for ONE stage on this material: the comparison is ONE vs TWO in the same run.

| # | Check | Target |
|---|---|---|
| T1 | TWO STAGE OFF: output vs today's RedWall, every style | bit-identical (unit test) |
| T2 | Sample peak, drums +18 dB, every style, TRUE PEAK on / off, TWO STAGE ON, ATTACK 1 / 20 / 200, TRANSIENTS 0 / 1 | <= LIMIT |
| T3 | True peak (8x), pushed 9 dB, mixes + drum bus, TRUE PEAK, TWO STAGE ON | <= LIMIT + 0.1 dB |
| T4 | Loudness for the push (R6 method: LOUDNESS -6, LIMIT -1, TRUE PEAK, AUTO), TWO STAGE at its defaults | >= +4.5 LU and >= ONE stage + 0.4 LU |
| T5 | Bass THD (R3 method: 50 Hz at 6 dB GR, AUTO, GLASNOST), TWO STAGE | <= 0.3 % |
| T6 | IMD (R4 method), TWO STAGE | <= -40 dB |
| T7 | Pumping (R5 method), TWO STAGE | dip no deeper and recovery no longer than ONE stage |
| T8 | ATTACK works: R5 signal pushed 9 dB, the tone's deepest dip after a kick, ATTACK 200 vs 2 ms | >= 1 dB shallower at 200 ms |
| T9 | TRANSIENTS works: kick in the left channel only, tone in both, pushed 9 dB, LINK 100 %: the right channel's dip, TRANSIENTS 0 vs 100 % | >= 3 dB shallower at 0 % |
| T10 | Block sizes 1 / 64 / 127 / 512 / 4096 after 256, TWO STAGE ON, every style | bit-identical (unit test) |
| T11 | A state without the new parameters loads with TWO STAGE OFF | yes (unit test) |

## Sources

1. [FabFilter Pro-L 2 help: advanced settings](https://www.fabfilter.com/help/pro-l/using/advancedsettings)
2. [Sound On Sound: limiter release settings](https://www.soundonsound.com/sound-advice/q-what-release-settings-should-use-limiter)

## 4. Tuning (every run, in order; HamloRedWall_Lab, the T rows only)

The law has three internal constants (`HamloRedWall.h`: kTwoStageFastReleaseMs, kTwoStageHoldMs,
kTwoStageSlowReleaseScale) and the ATTACK default. While tuning they were lab-settable (`RW_TS`, `RW_ATTACK`); the
hook was removed once they were fixed.

| Run | Fast release / hold / slow release scale, ATTACK | T4 (ONE 4.17 LU) | T5 | T7 (ONE -7.6 dB; 65 ms) | Note |
|---|---|---|---|---|---|
| 1 | 5 ms / 20 ms / 1.0, 20 ms | 3.86 | 0.000 % | -8.3; 85 | quieter than one stage |
| 2 | grid 1 .. 10 ms / 2 .. 20 ms / 0.3 .. 1.0, 20 / 60 | 3.86 .. 4.16 | 0 .. 1.2 % | | the fast release changed nothing: **bug** - with AUTO the core still took the one-stage AUTO release (15 .. 360 ms); fixed: with TWO STAGE, AUTO acts on the slow stage only |
| 3 | after the fix, grid | 3.60 .. 4.31 | 0.000 % at hold 20 | | |
| 4 | 1 / 10 / 0.25 .. 0.5, 60 .. 200 | 4.39 .. 4.51 | <= 0.002 % (50 Hz) | -7.2; 50 .. 65 | |
| 5 | 2 / 5 / 0.25 | 4.44 .. 4.47 | 6.8 .. 8.4 % | | hold 5 ms shorter than a 50 Hz half period |
| 6 | T5 extended to 30 / 40 / 50 Hz (see below); hold 10 / 15 / 20 / 25 | 4.46 .. 4.51 | hold 10: 13.1 % at 30 Hz; 15: 0.68 %; 20 / 25: 0.000 % | | hold 20 ms chosen (a half period down to 25 Hz) |
| 7 | slow stage taking 70 .. 90 % of the reduction | 4.42 .. 4.50 | 2.2 .. 7.5 % | | no louder, distorts: dropped |
| 8 | **shipped: 1 ms / 20 ms / 0.25, ATTACK 150 ms** | **4.47** | **0.000 %** | **-7.2; 50** | |
| 9 | fast release 3 ms (to calm the low end on dense drums, section 6) | 4.39 | 0.000 % | -7.4; 55 | quieter, the drum low end no calmer: back to 1 ms |

*First: T5 measured 50 Hz only (as R3). After run 5 showed that the slow stage's peak hold decides bass distortion, T5
reports the worst of 30 / 40 / 50 Hz - a stricter test, changed because the 50 Hz-only test could not see a hold too
short for lower bass (run 6: 10 ms passed at 50 Hz with 0.000 % and gave 13 % at 30 Hz).*

ATTACK range: first 1 .. 200 ms with a 20 ms default; the measured best default (150 ms) sat near the top, so the range
became 1 .. 1000 ms (the slow stage is a program stage; T2 / T8 still use 1 / 20 / 200 and 2 / 200 ms).

## 5. Results (`docs/reports/two_stage/after.md`, 0.4.0, drive-D material)

| # | Check | ONE stage | TWO stage | Target | Pass |
|---|---|---|---|---|---|
| T1 | TWO STAGE off = one stage (every style, engine, true peak) | - | bit-identical | bit-identical | yes |
| T2 | Sample peak, drums +18 dB, every style / TP / ATTACK / TRANSIENTS | -1.000 dBFS | -1.000 dBFS | <= -1 | yes |
| T3 | True peak 8x, pushed 9 dB | -0.975 dBTP | -0.976 dBTP | <= -0.9 | yes |
| T4 | Loudness for a 6 dB push (mix1 / mix2 / mix3) | 4.78 / 5.53 / 2.20; **4.17 LU** | 5.09 / 5.61 / 2.72; **4.47 LU** | >= 4.5 and >= ONE + 0.4 | **no** |
| T5 | Bass THD at 6 dB GR, 30 / 40 / 50 Hz | 0.231 % (50 Hz, R3) | 0.000 / 0.000 / 0.000 % | <= 0.3 % | yes |
| T6 | IMD 60 Hz + 3 kHz | -57.8 dB (R4) | -125.7 dB | <= -40 | yes |
| T7 | Pumping: dip; recovery | -7.6 dB; 65 ms | -7.2 dB; 50 ms | no worse | yes |
| T8 | ATTACK 2 -> 200 ms: tone dip | - | -12.2 -> -10.2 dB | >= 1 dB shallower | yes |
| T9 | TRANSIENTS 100 -> 0 %: the other channel's dip | - | -9.9 -> -1.9 dB | >= 3 dB shallower | yes |
| T10 | Blocks 1 / 64 / 127 / 512 / 4096 after 256 | - | bit-identical | bit-identical | yes |
| T11 | Older state loads TWO STAGE off | - | yes | yes | yes |

The one-stage rows of the same run (R3 0.231 %, R4 -57.8 dB, R5 -7.6 dB; 65 ms, R7 .. R9) equal the v2 report to
the last digit: the one-stage limiter is unchanged. R6 / R10 fail on this material as they did in v2 (R6 4.17 LU here,
3.95 on the v2 clips). Unit tests: 929 expectations, 0 failed.

**T4 not met, and why.** Two stages are louder on every mix (+0.31 / +0.08 / +0.52 LU) and the bass is far cleaner,
but the average is 4.47 LU against 4.5 and +0.30 against +0.4. Every route to more loudness either distorted the bass
(a hold under 20 ms, a slow stage taking only part of the reduction: 2 .. 13 % THD) or measured no louder (runs 2 .. 9).
What is left is the slow stage's reduction between hits, which is what keeps the bass clean - an honest limit of
this law at these constants.

## 6. The presets on the material (`docs/reports/two_stage/PRESET_RENDERS.md`)

`HamloRedWall_TwoStageRender` plays each TWO STAGE preset and its ONE-stage twin (same values, TWO STAGE off) on the
four files; WAVs in `D:\HamloProd VST\_compare\redwall-2stage\renders\<material>\<preset> one|two.wav`.

- Louder in 23 of 24 cases (+0.02 .. +1.32 LU; one equal: Clean Master on mix2, which it does not limit), the same peak.
- Low-end ripple (how much the gain moves the 20 .. 120 Hz band): **lower** on the boom bap and trap mixes
  (-0.1 .. -3.6 dB, i.e. cleaner; Clean Master on mix2 equal), **higher** on the dense jungle mix and the drum stem in
  11 of 12 cases (+0.2 .. +3.3 dB; Drum Bus on mix3 -0.4 dB). On dense
  drums the slow stage keeps moving between hits; the 3 ms fast release (run 9) did not change that. Dense Master
  (ATTACK 20 ms) is within 0.6 dB of one stage everywhere - it is the "glue" preset, not the clean one.
- Not done: no pluginval / Steinberg validator run (neither tool is on this machine); no listening in FL Studio yet.
