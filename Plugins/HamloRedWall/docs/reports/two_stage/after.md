# HamloRedWall lab: 0.4.0 TWO STAGE (drive-D material)

15 / 18 checks pass

| # | Check | Measured | Target | Pass |
|---|---|---|---|---|
| R1 | Sample peak, drums +18 dB, every style, true peak on / off, DRIVE / TUBE 0 and 100 % | -1.000 dBFS | <= -1 dBFS (LIMIT) | yes |
| R2 | True peak (8x), pushed 9 dB, mixes + drum bus, TRUE PEAK on | -0.975 dBTP | <= -0.9 dBTP (LIMIT + 0.1) | yes |
| R3 | 50 Hz sine at 6 dB GR (LOUDNESS -17.0), AUTO, GLASNOST: THD | 0.231 % | <= 0.3 % | yes |
| R4 | 60 Hz + 3 kHz at 6 dB GR: the largest sideband 3 kHz +- 60 / 120 Hz re 3 kHz | -57.8 dB | <= -40 dB | yes |
| R5 | 1 kHz tone under kicks, pushed 6 dB: deepest dip; time back within 1 dB | -7.6 dB; 65 ms | no worse than before | yes |
| R6 | The 3 mixes, LOUDNESS -6, LIMIT -1 dBTP: integrated loudness gain | 4.17 LU | >= +4.5 LU | **no** |
| R7 | DRIVE 25 / 50 / 100 %, 1 kHz at -12 dBFS: THD (at 100 %: H2 / H3) | 1.33 / 2.47 / 5.42 % (-224.3 / -25.3 dB) | rising, 2 .. 10 % at 100 %, H3 > H2 | yes |
| R8 | DRIVE 100 %, 9 kHz at -6 dBFS: the largest aliased harmonic re the fundamental | -109.4 dB | <= -80 dB | yes |
| R9 | TUBE 100 %, 1 kHz at -12 dBFS: THD; H2 / H3 | 2.28 %; -33.1 / -46.5 dB | H2 > H3, 0.5 .. 5 % | yes |
| R10 | TUBE 100 %, LOUDNESS 0, LIMIT 0: crest factor lowered (mixes / drum bus); peak not raised | 3.1 / 0.1 / -0.3 / 0.3 dB | >= 2 dB, peak <= input + 0.1 | **no** |
| T2 | TWO STAGE: sample peak, drums +18 dB, every style, TP on / off, ATTACK 1 / 20 / 200, TRANSIENTS 0 / 1 | -1.000 dBFS | <= -1 dBFS (LIMIT) | yes |
| T3 | TWO STAGE: true peak (8x), pushed 9 dB, mixes + drum bus | -0.976 dBTP | <= -0.9 dBTP | yes |
| T4 | LOUDNESS -6, LIMIT -1 dBTP, AUTO: loudness gain ONE -> TWO stage (per mix: 4.78 -> 5.09, 5.53 -> 5.61, 2.20 -> 2.72) | 4.17 -> 4.47 LU | >= 4.5 LU and >= ONE + 0.4 | **no** |
| T5 | TWO STAGE: 30 / 40 / 50 Hz sine at 6 dB GR: THD (0.000 / 0.000 / 0.000 %) | 0.000 % | <= 0.3 % | yes |
| T6 | TWO STAGE: 60 Hz + 3 kHz at 6 dB GR: the largest sideband | -125.7 dB | <= -40 dB | yes |
| T7 | Pumping (R5): dip; recovery, ONE -> TWO stage | -7.6 dB; 65 ms -> -7.2 dB; 50 ms | no deeper, no longer | yes |
| T8 | ATTACK 2 -> 200 ms, R5 signal pushed 9 dB: the tone's deepest dip | -12.2 -> -10.2 dB | >= 1 dB shallower at 200 ms | yes |
| T9 | Kick left only, LINK 100 %: the right channel's dip, TRANSIENTS 100 -> 0 % | -9.9 -> -1.9 dB | >= 3 dB shallower at 0 % | yes |
