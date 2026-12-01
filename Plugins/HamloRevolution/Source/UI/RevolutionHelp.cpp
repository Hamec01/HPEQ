#include "UI/RevolutionHelp.h"

#include <map>

namespace hpeq::ui
{
juce::String revolutionHelp(const juce::String& key)
{
    static const std::map<juce::String, juce::String> texts {
        // ---- SIMPLE
        { "connect", "CONNECT TO HPDG: links to a running HPDG. Click: the first one found (or disconnect); right click: pick one. "
                     "Linked, every new HPDG pattern rewrites the effects from its hits, genre, key and groove (unless LOCK)." },
        { "simpleGenre", "GENRE: which genre's rules write the events. AUTO follows HPDG when linked, else guesses from the tempo." },
        { "simpleIntent", "INTENT: what kind of events - SUBTLE touches, GROOVE moves, FILLS at phrase ends, BREAKDOWN (half-time, "
                          "sweeps), CHAOS bursts." },
        { "simpleAmount", "AMOUNT: how many events and how deep. Turning it up keeps every event you already had and adds more." },
        { "simpleVariation", "VARIATION: 0 = every bar the same. Up: weaker events play by chance, GLITCH gets a second bar, slow "
                             "sweeps over several bars." },
        { "simpleGroove", "GROOVE: 0 = the straight grid. 100 % = the steps move to the groove of HPDG's pattern (linked) or of the "
                          "input heard when you pressed GENERATE." },
        { "mix", "MIX: dry / wet of the whole plug-in." },
        { "simpleFill", "FILL EVERY: where the bigger events go - the last beat of every 1, 2, 4 or 8 bars. OFF: no fills." },
        { "simpleTarget", "TARGET: what is processed - HATS (high band), SNARE (mid), TOPS (everything above the kick), FULL. "
                          "The kick and 808 stay clean unless FULL." },
        { "simpleLock", "LOCK: keep the current pattern - knob moves and new HPDG patterns no longer rewrite it." },
        { "simpleGenerate", "GENERATE: a new pattern (a new seed). Unlinked, it also takes the hits and timing the plug-in heard "
                            "from the input." },
        { "advancedPage", "ADVANCED: the full editor. It shows exactly what SIMPLE wrote, to change by hand." },
        { "shaperPage", "HALF-TIME / SHAPER: host-synced half-time, and drawn shapes for volume, filter, pan, width, crush, stutter and tape speed." },
        { "simpleRise", "RISE: a riser for a transition, made from the last 1 / 2 / 4 bars this track played - preview it, then drag the WAV "
                        "into the DAW." },
        { "simpleFill2", "FILL: a fill (chops, a roll into the downbeat, a reverse or a tape stop) made from the last bars - preview, drag "
                         "the WAV into the DAW." },
        { "transitionBack", "BACK: to the SIMPLE page." },
        { "transitionUseInput", "USE INPUT: make the transition from the track's last bars again (after a sample was dropped on the page). "
                                "Drop any WAV / AIFF / FLAC / MP3 from the DAW or Explorer onto the page to use it instead." },
        { "transitionKind", "RISE builds up into the next downbeat (roll, pitch, reverse swell, filter); FILL re-cuts the last bar and rolls "
                            "into the downbeat." },
        { "transitionBars", "BARS: how many of the last bars are used (1, 2, 4, 8 or 16) - and how long the transition is. A dropped sample is repeated to fill the bars." },
        { "transitionRecipe", "STYLE (FILL): R17 FILL TYPES first. FILL AUTO picks one from the source and the length; BUILD accelerates snares 1/4 -> 1/32 into the downbeat; "
                              "AROUND THE KIT runs snare -> high -> middle -> floor tom (made from the snare when no toms are marked); BIG SNARE leads repeated snares into one huge, "
                              "reverbed snare; GROOVE BREAK keeps the groove and answers on the last beat; TRAP ROLL rolls the hats faster and higher; SAMPLE CHOP cuts any audio "
                              "(stutter, rearrange, half speed, tape stop) - a SAMPLE mark on the wave picks the material; it opens on EDIT / WHOLE SAMPLE (every bar re-cut, the last one into the downbeat). NEW VARIATION gives another variant. "
                              "The older recipes are in the submenus. RISE: AUTO COMPOSE builds independent kick, snare and hat parts. Eight families range from snare torrents and hat weaving "
                              "to triplet breaks and call/response. Composition favours different attacks from the input loop. NEW VARIATION keeps the source. "
                              "R13 SLICER and CLASSIC / R12 RECIPES retain the earlier renderers. RISE stays unchanged." },
        { "transitionRise0", "PITCH: how far the roll climbs - up to an octave at 100 %." },
        { "transitionRise1", "ROLL: the main motion - the last beat repeated at 1/4, 1/8, 1/16, 1/32 into the downbeat." },
        { "transitionRise2", "SWELL: the last bar reversed through a long reverb - a swell into the end." },
        { "transitionRise3", "SWEEP: a rising, resonant high pass, the level and the width opening towards the end." },
        { "transitionFill0", "CHOP: density of source-attack edits and ghost notes across the final bar. Classic uses its old block cuts." },
        { "transitionFill1", "ROLL: final-beat density and acceleration. New recipes vary the roll shape by seed; zero returns to sparse endings." },
        { "transitionFill2", "REVERSE: backward pickups and selected ghost fragments; Classic reverses the last eighth." },
        { "transitionFill3", "STOP: new slicer leaves a soft final rest before the drop. R12/Classic retain their tape-stop ending." },
        { "transitionR17Knob0", "ENERGY: how big the fill is - density, speed (1/16 .. 1/32 .. 1/64), the crescendo and the kick drive." },
        { "transitionR17Knob1", "SPACE: breath - how long the drums ring before the next stroke, the room on the fill and the landing's tail." },
        { "transitionR17Knob2", "PITCH: pitch movement - builds and rolls rise (up to +7 semitones), made toms spread wider, chops step up." },
        { "transitionR17Knob3", "DROP: silence before the downbeat (1/16 .. 1/4 beat); the room tail rings through it. Zero runs straight into the one." },
        { "transitionVariation", "NEW VARIATION: keep the captured audio, change the seed and rebuild timing, rests and source order. GENERATE captures the track again." },
        { "transitionKit", "KICK / SNARE / HAT: enable each extracted band/time role independently. Switch off two to audition the third. SLICES counts available source hits. Overlapping drums are filtered, not perfectly separated stems. The coloured rows show the newly composed rhythm." },
        { "transitionPhrase", "EDIT LAST: replace the final 1, 2 or 4 beats of the selected capture (R17 types: also 8 beats on 2 and 4 bar sources). Earlier audio stays intact except protection of an already hot source. The amber waveform region is the edited ending." },
        { "transitionFillFx", "FILTER + ROOM: rising high-pass and additive room on a selected body hit. Zero disables both. STOP can leave a final gap before the next downbeat. The result remains exactly the selected bar length." },
        { "transitionGenerate", "GENERATE: take the last bars again and make a new variation." },
        { "transitionPlay", "PLAY / STOP: hear the transition through the plug-in's output." },
        { "transitionShowFile", "SHOW FILE: the WAV in Explorer (Documents / HamloProd / HamloRevolution / Renders), if dragging does not work in your host." },
        { "transitionWave", "Drag the wave into your DAW: it drops the WAV (24-bit, the session rate) where you let go (PHRASE FILL: drag its top line with the file name, or alt + drag). Mouse wheel: zoom in / out around the mouse; shift + wheel moves along; double-click shows the whole wave. PHRASE FILL: left-click a hit (or left-drag a region) to select it, then right-click it and say what it is: KICK, SNARE, HAT, PERC, TOM or SAMPLE (not a drum: never chopped into the fill). A right-click on a mark or a hit asks at once. Marked roles use only your hits, the rest stays automatic. Mark several toms: the fill runs down them from the highest to the lowest." },
        { "transitionGrid", "GRID: lines on the wave at 1/4 .. 1/32 or triplets; a left-drag selection snaps to them. OFF: beat lines only, free selection." },
        { "transitionBpm", "BPM of a dropped sample: the host's tempo (as before), the number in the file name, the tempo that fits the sample into the chosen bars, or any value. A new BPM makes a new source (marks start again). The track's input always follows the host." },
        { "transitionClear", "CLEAR / START OVER: the same source, without dropping it again - marks, selection, zoom, style, knobs and options go back to their defaults (GRID stays)." },
        { "simplePage", "SIMPLE: back to the five-knob page (it rewrites the pattern when you turn something there)." },
        { "preview", "What the generator wrote: TIME / GLITCH actions and the levels of the other lanes, with each lane's band." },
        // ---- ADVANCED: global
        { "generate", "GENERATE: a new pattern for the unlocked TIME / GLITCH / MOTION steps from the seed and CHARACTER." },
        { "freeMs", "RATE: the step length in FREE mode (milliseconds)." },
        { "steps", "STEPS: the pattern length in steps (lanes on FOLLOW use it)." },
        { "swing", "SWING: delays every second step (50 % = straight)." },
        { "humanize", "HUMAN: small seeded timing shifts per step, the same on every playback." },
        { "fadeMs", "FADE: the crossfade at every splice and step edge - shorter is snappier, longer is softer." },
        { "order", "ORDER: the order TIME, GLITCH and MOTION run in. SHAPE and THROW lanes always come after them." },
        { "character", "CHARACTER: how GENERATE writes - MINIMAL, MUSICAL, EXPERIMENTAL, DESTRUCTION." },
        { "grid", "GRID: the step length (1/4 .. 1/32)." },
        { "triplet", "TRIPLET: the grid in triplets." },
        { "free", "FREE: steps in milliseconds (RATE) instead of the host's tempo." },
        { "listen", "LISTEN: GENERATE follows the input - repeats on its hits, gaps between them." },
        { "timeStretch", "STRETCH: how TIME's HALF and 2X sound - TAPE (pitch moves), RHYTHM or CLEAN (pitch kept)." },
        { "scene", "SCENE: which of the 8 patterns plays (automatable). Click the status screen to switch, copy or clear." },
        { "bandLowHz", "LOW / MID: the crossover every lane on a band splits at." },
        { "bandHighHz", "MID / HIGH: the upper crossover every lane on a band splits at." },
        { "lanePlate", "The lane's menu: LENGTH (polymeter), RATE, CONDITION, BAND, steps 17 - 32, CURVE (SHAPE)." },
        { "laneCells", "The steps. TIME / GLITCH: click for the next action, drag to paint it over more steps, right click for the "
                       "action and its probability. Level lanes: drag up / down and across to draw." },
        { "laneGenerate", "GEN: a target-aware recipe for this lane only. SHAPE: rhythmic envelopes. THROW: captures attacks, "
                          "enables the effect, sets visible mix/depth/tail/tone and clears old chance/condition restrictions. "
                          "Time, note and band stay yours. Sends use INPUT; repeated presses change the rhythm." },
        { "laneLock", "LOCK: lock every step of this lane (GENERATE keeps them)." },
        // ---- lanes
        { "timeOn", "TIME on / off: half speed, reverse, freeze, tape stop, double speed." },
        { "timeMix", "TIME MIX: dry / wet of TIME." },
        { "timeDepth", "TIME DEPTH: how strong TIME's actions are." },
        { "glitchOn", "GLITCH on / off: repeat, stutter, ratchet, reverse, gap, jump, scratch." },
        { "glitchMix", "GLITCH MIX: dry / wet of GLITCH." },
        { "glitchDepth", "GLITCH DEPTH: how strong GLITCH's actions are." },
        { "motionOn", "MOTION on / off: a level per step moves the TARGET." },
        { "motionMix", "MOTION MIX: dry / wet of MOTION." },
        { "motionDepth", "MOTION DEPTH: how far level 15 moves the target." },
        { "motionSmooth", "MOTION SMOOTH: glides between the step levels." },
        { "motionTarget", "MOTION TARGET: volume, low pass, high pass, width or crush." },
        { "shapeAOn", "SHAPE A on / off: a level per step drives its TARGET." },
        { "shapeBOn", "SHAPE B on / off: a level per step drives its TARGET." },
        { "shapeAMix", "SHAPE A MIX: dry / wet." },
        { "shapeBMix", "SHAPE B MIX: dry / wet." },
        { "shapeADepth", "SHAPE A DEPTH: how far level 15 goes." },
        { "shapeBDepth", "SHAPE B DEPTH: how far level 15 goes." },
        { "shapeASmooth", "SHAPE A SMOOTH: ramps into the next step's level." },
        { "shapeBSmooth", "SHAPE B SMOOTH: ramps into the next step's level." },
        { "shapeARes", "SHAPE A RES: the filters' resonance." },
        { "shapeBRes", "SHAPE B RES: the filters' resonance." },
        { "shapeATarget", "SHAPE A TARGET: volume (gate, pump), low / high / band pass, pan, width, drive, crush." },
        { "shapeBTarget", "SHAPE B TARGET: volume (gate, pump), low / high / band pass, pan, width, drive, crush." },
        { "shapeACurve", "SHAPE A CURVE: a smooth curve through the step levels instead of steps." },
        { "shapeBCurve", "SHAPE B CURVE: a smooth curve through the step levels instead of steps." },
        { "throwAOn", "THROW A on / off: per-step throws into an effect." },
        { "throwBOn", "THROW B on / off: per-step throws into an effect." },
        { "throwAMix", "THROW A MIX: how loud the effect comes back." },
        { "throwBMix", "THROW B MIX: how loud the effect comes back." },
        { "throwADepth", "THROW A DEPTH: scales every step's send / intensity." },
        { "throwBDepth", "THROW B DEPTH: scales every step's send / intensity." },
        { "throwATail", "THROW A TAIL: delay feedback, reverb decay, phaser / flanger feedback, or VINYL's brake." },
        { "throwBTail", "THROW B TAIL: delay feedback, reverb decay, phaser / flanger feedback, or VINYL's brake." },
        { "throwATone", "THROW A TONE: damping, the phaser's centre, the flanger's sweep, or VINYL's crackle." },
        { "throwBTone", "THROW B TONE: damping, the phaser's centre, the flanger's sweep, or VINYL's crackle." },
        { "throwATarget", "THROW A TARGET: DELAY, TONAL (a delay tuned to NOTE), REVERB - their tails ring on; PHASER, FLANGER, "
                          "VINYL, DOWNSAMPLE - on the step only. Right click: TIME, NOTE and INPUT / CHAIN send source." },
        { "throwBTarget", "THROW B TARGET: DELAY, TONAL (a delay tuned to NOTE), REVERB - their tails ring on; PHASER, FLANGER, "
                          "VINYL, DOWNSAMPLE - on the step only. Right click: TIME, NOTE and INPUT / CHAIN send source." },
        { "throwASource", "THROW A SOURCE: INPUT captures the original audio in this lane's band; CHAIN captures the previous lanes. Send targets only." },
        { "throwBSource", "THROW B SOURCE: INPUT captures the original audio in this lane's band; CHAIN captures the previous lanes. Send targets only." },
        { "throwATime", "THROW A TIME: the delay time, or the LFO period of PHASER / FLANGER / VINYL." },
        { "throwBTime", "THROW B TIME: the delay time, or the LFO period of PHASER / FLANGER / VINYL." },
        { "glitchEngine", "GLITCH ENGINE: LEGACY (HPEQ's actions, old projects) or BLOCK - the playing audio itself cut and repeated "
                            "in musical pieces: REPEAT, ROLL, RISE, CHOP, DROP, SHUFFLE, REVERSE, STOP, GAP (the lane's menu)." },
        { "throwANote", "THROW A NOTE: TONAL's pitch (follows HPDG's key when linked)." },
        { "throwBNote", "THROW B NOTE: TONAL's pitch (follows HPDG's key when linked)." },
    };
    const auto it = texts.find(key);
    return it != texts.end() ? it->second : juce::String();
}
} // namespace hpeq::ui
