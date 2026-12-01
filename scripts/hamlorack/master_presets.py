"""HamloRack mastering bank (owner 2026-12-01): 100 presets that replace the 250 task presets and 20 Rack Power chains.

The owner could not hear the old bank work on a master. This bank is built like a mastering chain (iZotope Ozone's
module order is the reference for the stages: tonal EQ / dynamic EQ -> dynamics -> exciter -> imager -> maximizer)
and uses what only the rack can do: serial layers as stages, crossover regions, mid / side layers, dynamic EQ points,
the Lenin / Stalin tubes, parallel module amounts, Revolution time actions and Echo / Verb throws.

Every preset ends in a "Ceiling" layer with HamloRedWall. tools: `HPEQ_RackMaster calibrate` moves only that
limiter's LOUDNESS so a reference premaster lands on the preset's target loudness; nothing else is fitted.

python -I scripts/hamlorack/master_presets.py --write   (writes Assets/Presets/HamloRack/master.json, uncalibrated)
"""
from pathlib import Path
import argparse
import json
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from recipes import C, U, M, V, W, E, F, Z, L, R, motion, rhythm, hp, lp, bell, lo, hi, band, eq

ROOT = Path(__file__).resolve().parents[2]

STREAM = dict(target_lufs=-14.0, ceiling=-1.0)
LOUD = dict(target_lufs=-9.0, ceiling=-1.0)
CLUB = dict(target_lufs=-7.5, ceiling=-0.5)
SOFT = dict(target_lufs=-16.0, ceiling=-1.0)


def dyn(hz, rng, q=1.0, threshold=-30, ratio=3, attack=5, release=120, shape="Bell", detect="Band"):
    """A dynamic EQ point: rng < 0 cuts only when the band is loud (Ozone Dynamic EQ / Stabilizer idea)."""
    v = eq(shape, hz, 0, q)
    v["dynamic"] = dict(range_db=rng, threshold_db=threshold, ratio=ratio, attack_ms=attack, release_ms=release, detect=detect)
    return v


def comp(t, ratio, attack, release, model=1, knee=8, amount=1, **extra):
    m = C(t, ratio, attack, release, model, 0, amount, knee)  # SOURCE All: a master, not a drum bus
    m["parameters"].update(extra)
    return m


def ceiling(release=80, style=0, ceiling_db=-1.0, drive=0.0, tube=0.0, lookahead=2.0, auto=1):
    return L(-4, release, style, ceilingDb=ceiling_db, drive=drive, tube=tube, lookaheadMs=lookahead, autoRelease=auto)


def layer(name, chain=(), regions=(), eqs=(), mix=1, channel=None):
    v = dict(name=name, chain=list(chain), regions=list(regions), eq=list(eqs), mix=mix)
    if channel:
        v["channel"] = channel
    return v


def region(lo_hz, hi_hz, *chain, mix=1.0, channel=None):
    v = band(lo_hz, hi_hz, *chain)
    if mix != 1.0:
        v["mix"] = mix
    if channel:
        v["channel"] = channel
    return v


BANK = []


def add(collection, genre, name, intent, listen, stages, target, bpm=120, characters=(), tubes=None, release=80,
        style=0, drive=0.0, tube=0.0, lookahead=2.0):
    layers = list(stages) + [layer("Ceiling", [ceiling(release, style, target["ceiling"], drive, tube, lookahead)])]
    if len(layers) > 10:
        raise ValueError(name + ": more than ten layers")
    p = dict(id=f"MS{len(BANK) + 1:03d}", bank="Mastering / " + collection, category="Master", collection=collection,
             genre=genre, name=name, bpm=bpm, intent=intent, reject_if=listen, characters=list(characters),
             routing="Serial", output_mode="insert", output_trim_db=0.0, layers=layers,
             target_lufs=target["target_lufs"], ceiling_dbtp=target["ceiling"])
    if tubes:
        p["tubes"] = tubes
    BANK.append(p)


def tubes(lenin=0.0, stalin=0.0):
    return dict(lenin=lenin > 0, stalin=stalin > 0, lenin_mix=lenin or 1.0, stalin_mix=stalin or 1.0)


# --- 1. Streaming masters: -14 LUFS, -1 dBTP, the full chain at moderate depth -----------------------------------
def streaming():
    c = "Streaming -14"
    add(c, "Boom Bap", "Boom Bap Dusty Streaming",
        "Warm low mids, round kick, tape glue and a soft top for a sampled boom bap beat at streaming loudness.",
        "The snare loses its crack or the vinyl noise floor rises.",
        [layer("Tone", eqs=[hp(25), lo(90, 1.0), dyn(3200, -2.5, 1.2, -32), hi(12000, -0.8)]),
         layer("Glue", [comp(-20, 2, 30, 180, 4, amount=.85)]),
         layer("Tape", [M(1, 5, .6, tapeBias=.6)]),
         layer("Image", [W(1, 1.05, 1.15, 110)])],
        STREAM, 90, ["warm", "tape", "glue"], tubes(lenin=.35))
    add(c, "Trap", "Trap 808 Streaming",
        "A centred 808, clear hats and a vocal pocket: low band controlled on its own, top opened gently.",
        "The 808 note pumps against the limiter or the hats turn brittle.",
        [layer("Tone", eqs=[hp(22), dyn(240, -2, .9, -26), hi(11000, 1.2)]),
         layer("Bands", regions=[region(20, 120, comp(-22, 3, 25, 120, 1)), region(120, 4000, comp(-24, 1.8, 20, 160, 3)),
                                  region(4000, 20000, comp(-28, 2, 6, 80, 1))]),
         layer("Image", [W(1, 1.08, 1.25, 120)])],
        STREAM, 140, ["clean", "808", "multiband"])
    add(c, "Techno", "Techno Groove Streaming",
        "Steady kick and rumble with a gentle bus compressor that breathes on the quarter note.",
        "The rumble swells between kicks or the hats lose their space.",
        [layer("Tone", eqs=[hp(24), bell(300, -1.2, .8), hi(10000, .8)]),
         layer("Glue", [comp(-22, 2, 30, 125, 1, amount=.9)]),
         layer("Low end", regions=[region(20, 150, W(1, 1, 1, 150))]),
         layer("Image", [W(1, 1.05, 1.2, 150)])],
        STREAM, 132, ["groove", "glue"])
    add(c, "DnB", "DnB Liquid Streaming",
        "Fast release glue, a clean sub and wide liquid pads with the break still snapping through.",
        "The break smears or the sub moves off centre.",
        [layer("Tone", eqs=[hp(25), dyn(2800, -2, 1.1, -30), hi(12500, 1.0)]),
         layer("Glue", [comp(-21, 2.2, 15, 70, 1, amount=.85)]),
         layer("Punch", [U(2, -1, .8, 0, .6)]),
         layer("Image", [W(1, 1.1, 1.3, 120)])],
        STREAM, 174, ["fast", "wide", "clean"])
    add(c, "Lo-fi", "Lo-fi Chill Streaming",
        "Soft, dark and wide: vinyl colour, slow opto glue and rolled-off air for chill beats.",
        "It sounds muffled on headphones or the crackle is louder than the keys.",
        [layer("Tone", eqs=[hp(30), lp(15000), bell(2500, -1.0, .7)]),
         layer("Glue", [comp(-20, 2, 40, 300, 3)]),
         layer("Vinyl", [M(5, 4, .5, crackle=.08, wow=.05)]),
         layer("Image", [W(.9, 1.1, 1.25, 140)])],
        SOFT, 80, ["dark", "vinyl", "soft"])
    add(c, "Vocal Pop", "Vocal Forward Streaming",
        "Puts the lead vocal on top: presence lift that backs off on loud syllables, de-essed top, gentle glue.",
        "Sibilance jumps out or the low end thins.",
        [layer("Tone", eqs=[hp(28), dyn(3000, 1.5, .9, -34), dyn(7000, -3, 2, -30), hi(12000, .8)]),
         layer("Glue", [comp(-21, 1.8, 25, 150, 3)]),
         layer("Mid focus", [comp(-24, 1.6, 20, 140, 1)], channel="Mid"),
         layer("Image", [W(1, 1.05, 1.2, 100)])],
        STREAM, 100, ["vocal", "clear"])
    add(c, "Live", "Live Band Streaming",
        "Natural drums and guitars: wide-band glue, a little tube, room kept intact.",
        "Cymbals splash louder after the limiter or the room disappears.",
        [layer("Tone", eqs=[hp(30), bell(450, -1, .8), hi(9000, .7)]),
         layer("Glue", [comp(-19, 1.6, 35, 220, 4)]),
         layer("Image", [W(1, 1.02, 1.1, 90)])],
        STREAM, 110, ["natural", "tube"], tubes(lenin=.4))
    add(c, "Acoustic", "Acoustic Gentle Streaming",
        "Almost transparent: soft knee opto, air shelf and a light ceiling for acoustic and singer-songwriter mixes.",
        "Any pumping is audible or the guitar body thins.",
        [layer("Tone", eqs=[hp(32), dyn(220, -1.5, .9, -30), hi(11000, 1.0)]),
         layer("Glue", [comp(-18, 1.4, 40, 260, 3, knee=12)])],
        SOFT, 90, ["transparent", "gentle"])
    add(c, "Cinematic", "Cinematic Wide Streaming",
        "Big dynamics stay big: slow glue only on peaks, wide highs, no squash.",
        "Quiet passages come up or loud hits flatten.",
        [layer("Tone", eqs=[hp(25), hi(10000, 1.0)]),
         layer("Peaks", [comp(-14, 2, 30, 300, 3)]),
         layer("Image", [W(1, 1.1, 1.35, 100)])],
        SOFT, 100, ["dynamic", "wide"])
    add(c, "R&B", "R&B Silk Streaming",
        "Smooth top, warm 808 and silky vocals: tube colour, de-harsh dynamic EQ and slow glue.",
        "The top end sounds dull or the kick loses attack.",
        [layer("Tone", eqs=[hp(24), lo(80, .8), dyn(3500, -2.5, 1, -32), hi(13000, 1.0)]),
         layer("Glue", [comp(-21, 1.8, 30, 200, 4)]),
         layer("Image", [W(1, 1.08, 1.2, 110)])],
        STREAM, 92, ["smooth", "tube"], tubes(stalin=.3))


# --- 2. Loud and club masters: -9 / -7.5 LUFS ---------------------------------------------------------------------
def loud():
    c = "Loud and Club"
    add(c, "Trap", "Trap Loud 808",
        "Competitive trap loudness: the 808 band limited on its own, mids clipped softly, hats kept crisp.",
        "The 808 distorts on long notes or the vocal folds into the beat.",
        [layer("Tone", eqs=[hp(24), dyn(230, -2.5, 1, -24), hi(11500, 1.0)]),
         layer("Bands", regions=[region(20, 110, comp(-24, 4, 20, 90, 1)), region(110, 5000, comp(-26, 2.2, 15, 120, 2)),
                                  region(5000, 20000, comp(-30, 2, 5, 60, 1))]),
         layer("Front", [M(0, 6, .35)]),
         layer("Image", [W(1, 1.08, 1.25, 120)])],
        LOUD, 140, ["loud", "808", "multiband"], drive=.25)
    add(c, "Techno", "Techno Peak Club",
        "Peak-time club master: kick and rumble locked in mono, hard glue, soft clip before the ceiling.",
        "The kick tail pumps the hats or the rumble goes out of phase.",
        [layer("Tone", eqs=[hp(26), bell(260, -1.5, .8), hi(10000, .8)]),
         layer("Glue", [comp(-24, 3, 25, 100, 1)]),
         layer("Mono low", regions=[region(20, 160, W(1, 1, 1, 160))]),
         layer("Image", [W(1, 1.05, 1.2, 160)])],
        CLUB, 132, ["club", "loud", "mono bass"], drive=.35, style=1)
    add(c, "DnB", "DnB Neuro Loud",
        "Dense neuro master: mid-bass reese controlled in its band, fast limiter, bright snare edge.",
        "The reese smears the snare or the sub collapses in mono.",
        [layer("Tone", eqs=[hp(26), dyn(400, -2, 1.2, -24), hi(11000, 1.0)]),
         layer("Reese", regions=[region(150, 1500, comp(-26, 3, 10, 60, 2))]),
         layer("Punch", [U(3, -1.5, .9, 1, .6)]),
         layer("Image", [W(1, 1.1, 1.25, 120)])],
        CLUB, 174, ["loud", "dense", "fast"], release=40, drive=.3)
    add(c, "Boom Bap", "Boom Bap Vinyl Loud",
        "Loud but breathing: iron colour and an opto bus keep the swing; ceiling eats only the snare peaks.",
        "The groove flattens or the samples crackle louder.",
        [layer("Tone", eqs=[hp(28), lo(100, 1.0), hi(11000, -.5)]),
         layer("Glue", [comp(-22, 2.5, 30, 160, 3)]),
         layer("Iron", [M(3, 8, .5)]),
         layer("Image", [W(1, 1.05, 1.1, 110)])],
        LOUD, 90, ["loud", "iron", "vintage"], drive=.2)
    add(c, "Hard Techno", "Hard Techno Wall",
        "Hard techno at -7.5 LUFS: distorted kick body allowed, top limited, stereo kept focused.",
        "The kick turns into noise or the hats vanish under it.",
        [layer("Tone", eqs=[hp(30), bell(180, 1.0, 1.0), hi(9500, .5)]),
         layer("Glue", [comp(-26, 4, 20, 80, 2)]),
         layer("Drive", [M(4, 7, .4)]),
         layer("Image", [W(1, 1, 1.15, 180)])],
        CLUB, 150, ["hard", "distorted", "club"], release=30, style=1, drive=.45)
    add(c, "DnB", "Jump-Up Wobble Loud",
        "Mid-bass wobble pushed forward, sub mono and controlled, snare clipped softly.",
        "The wobble pumps the whole mix or the sub thins.",
        [layer("Tone", eqs=[hp(25), dyn(600, -2.5, 1, -24), hi(10500, .8)]),
         layer("Bands", regions=[region(20, 100, comp(-22, 4, 15, 70, 1), W(1, 1, 1, 100)), region(100, 2500, comp(-25, 2.5, 8, 60, 2))]),
         layer("Front", [M(0, 5, .3)])],
        CLUB, 174, ["loud", "bass"], release=35, drive=.3)
    add(c, "Rage", "Rage Distorted Loud",
        "Rage / hyperpop loudness: saturated master bus, hard clip feel, wide distorted synths.",
        "Vocals break up harshly or the 808 farts.",
        [layer("Tone", eqs=[hp(28), dyn(3000, -3, 1.2, -26), hi(12000, .5)]),
         layer("Distort", [M(4, 9, .45)]),
         layer("Glue", [comp(-24, 3, 10, 80, 2)]),
         layer("Image", [W(1, 1.15, 1.35, 130)])],
        CLUB, 160, ["distorted", "loud", "wide"], drive=.5, style=1)
    add(c, "Drill", "Drill Slide Loud",
        "UK / NY drill: sliding 808s stay in tune and centred, hats and percs tight, master loud.",
        "The 808 slides wobble in level or the snare is buried.",
        [layer("Tone", eqs=[hp(24), dyn(180, -2, .8, -24), hi(11000, 1.0)]),
         layer("Low", regions=[region(20, 140, comp(-22, 3, 20, 120, 1), W(1, 1, 1, 140))]),
         layer("Glue", [comp(-23, 2, 15, 100, 1)]),
         layer("Image", [W(1, 1.08, 1.2, 140)])],
        LOUD, 142, ["loud", "808", "dark"], drive=.2)
    add(c, "House", "House Club Pump",
        "House club master: the bus compressor pumps lightly on the kick, wide top, soft clip.",
        "The pump is audible on vocals or the bass loses weight.",
        [layer("Tone", eqs=[hp(25), lo(70, .8), hi(10500, 1.0)]),
         layer("Pump", [comp(-24, 3, 10, 150, 1)]),
         layer("Image", [W(1, 1.08, 1.3, 130)])],
        CLUB, 124, ["club", "pump", "wide"], drive=.3)
    add(c, "Phonk", "Phonk Cowbell Loud",
        "Phonk loudness: driven 808, Memphis grit on the mids, cowbells kept in front.",
        "The cowbell turns piercing or the 808 smears.",
        [layer("Tone", eqs=[hp(26), dyn(1800, -2.5, 1.5, -26), hi(11000, .5)]),
         layer("Grit", regions=[region(300, 6000, M(4, 8, .45))]),
         layer("Glue", [comp(-24, 3, 15, 90, 2)])],
        CLUB, 140, ["distorted", "loud"], drive=.4)


# --- 3. Tonal balance: dynamic EQ that only acts when a band sticks out (Ozone Stabilizer / Dynamic EQ idea) -------
def tonal():
    c = "Tonal Balance"
    T = STREAM
    rows = [
        ("Smooth Harsh Top", "Cuts 2.5-5 kHz only when it gets harsh; quiet passages stay open.", "The mix sounds dull everywhere.",
         [dyn(3200, -4, 1.2, -32), dyn(5000, -3, 1.5, -34)], ["de-harsh"]),
        ("Tame Low Mud", "Pulls 200-350 Hz down only when the low mids pile up.", "The kick and bass lose body.",
         [dyn(260, -3.5, .9, -24), dyn(380, -2, 1.2, -26)], ["de-mud"]),
        ("Dynamic Air Lift", "Adds air at 12 kHz when the top is quiet, backs off when cymbals hit.", "Cymbals hiss.",
         [dyn(12000, 3, .7, -42, shape="HighShelf")], ["air", "bright"]),
        ("Vocal Presence Rescue", "Lifts 2-3 kHz when the vocal sinks, only on the mid channel.", "The vocal gets nasal.",
         [dyn(2500, 2.5, 1, -36)], ["vocal"]),
        ("Dark Mix Opener", "A dark mix gets a tilt up plus a dynamic 3 kHz guard so it opens without harshness.", "Sibilants spit.",
         [eq("Tilt", 1000, 1.5, .7), dyn(3500, -2.5, 1.2, -30)], ["bright"]),
        ("Boomy Room Fix", "Catches a boomy 120-180 Hz room resonance only when it rings.", "The low end thins out.",
         [dyn(150, -4, 2, -24)], ["de-boom"]),
        ("Master De-Ess", "A master de-esser: 6-9 kHz cut keyed by the voice band, the cymbals stay.", "Lisping vocals.",
         [dyn(7500, -5, 2, -30, detect="Voice")], ["de-ess", "vocal"]),
        ("808 Resonance Rider", "Rides the 50-80 Hz build-up of long 808 notes.", "Short kicks lose weight.",
         [dyn(60, -3, 1.5, -20), dyn(90, -2, 1.5, -22)], ["808", "low end"]),
        ("Cymbal Wash Control", "Keeps a washy crash/ride layer down above 8 kHz, only during the wash.", "Hats dull.",
         [dyn(9000, -4, .8, -34, shape="HighShelf")], ["de-harsh"]),
        ("Tonal Balance All-in-One", "Mud, harshness and air in one: three dynamic points like an adaptive mastering EQ.", "It changes tone audibly on every note.",
         [dyn(280, -2.5, .9, -24), dyn(3300, -2.5, 1.2, -32), dyn(12000, 2, .7, -42, shape="HighShelf")], ["adaptive", "stabilizer"]),
    ]
    for name, intent, listen, eqs, chars in rows:
        stages = [layer("Dynamic EQ", eqs=[hp(25)] + eqs, channel="Mid" if name == "Vocal Presence Rescue" else None),
                  layer("Glue", [comp(-19, 1.6, 30, 180, 3)])]
        add(c, "Any", name, intent, listen, stages, T, 120, ["dynamic eq"] + chars)


# --- 4. Low end (Ozone Low End Focus / Bass Control idea) ---------------------------------------------------------
def low_end():
    c = "Low End"
    T = STREAM
    add(c, "Any", "Mono Bass Below 120", "Everything below 120 Hz in mono, the rest untouched: club and vinyl safe.",
        "The stereo bass synth loses its character above 120 Hz.",
        [layer("Mono low", [W(1, 1, 1, 120)])], T, 120, ["mono bass", "utility"])
    add(c, "Any", "Sub Tighten", "A fast compressor on the 20-80 Hz band evens long sub notes.",
        "The kick's sub thump disappears.",
        [layer("Sub", regions=[region(20, 80, comp(-24, 4, 10, 60, 1))])], T, 120, ["low end", "tight"])
    add(c, "Hip-Hop", "Kick Bass Glue", "Kick and bass band (40-200 Hz) glued with an opto compressor so they move as one.",
        "The kick ducks the bass audibly.",
        [layer("Low band", regions=[region(40, 200, comp(-22, 2.5, 25, 150, 3))])], T, 92, ["glue", "low end"])
    add(c, "Trap", "808 Phone Speaker Harmonics", "Adds 808 harmonics in the 120-400 Hz band so the bass is heard on phones and laptops.",
        "The 808 sounds distorted on big speakers.",
        [layer("Harmonics", regions=[region(40, 250, M(2, 10, .35, phoneBass=.6, subProtectHz=60))])], T, 140, ["808", "harmonics"])
    add(c, "Any", "Low End Punch", "A transient shaper only on the low band: the kick hits harder, the bass tail stays.",
        "The bass clicks.",
        [layer("Low punch", regions=[region(30, 180, U(4, -2, .7, 1))])], T, 120, ["punch", "low end"])
    add(c, "Any", "Sub Limit Safety", "Limits the 20-60 Hz band on its own so the master limiter is not driven by sub.",
        "The sub sounds squashed.",
        [layer("Sub safety", regions=[region(20, 60, ceiling(60, 0, -12, 0, 0, 3, 0))])], T, 120, ["sub", "utility"])
    add(c, "Boom Bap", "Warm Low Tape", "Tape saturation on the bass band only: round, warm low end without fuzzing the top.",
        "The bass muddies the kick.",
        [layer("Tape low", regions=[region(30, 300, M(1, 9, .55, tapeBias=.7))])], T, 90, ["warm", "tape"])
    add(c, "Techno", "Club Sub Focus", "Mono below 150 Hz, rumble compressed, a slight 50 Hz lift for big systems.",
        "Small speakers lose the kick.",
        [layer("Focus", regions=[region(20, 150, comp(-24, 3, 20, 100, 1), W(1, 1, 1, 150))], eqs=[bell(50, 1, .9)])],
        T, 132, ["club", "mono bass"])
    add(c, "DnB", "Reese Control", "The 100-800 Hz reese band compressed and slightly narrowed, the sub kept mono.",
        "The reese loses its movement.",
        [layer("Reese", regions=[region(100, 800, comp(-25, 3, 10, 70, 2), W(1, .85, 1, 100))])], T, 174, ["bass", "control"])
    add(c, "Boom Bap", "Boom Bap Thump", "Low-mid thump at 90-120 Hz, opto glue on the low band, dusty top unchanged.",
        "The low end booms on headphones.",
        [layer("Thump", regions=[region(40, 220, comp(-22, 2.5, 30, 160, 3))], eqs=[bell(100, 1.5, 1.0)])], T, 90, ["warm", "punch"])


# --- 5. Width and imaging (Ozone Imager idea) ---------------------------------------------------------------------
def width():
    c = "Width and Image"
    T = STREAM
    add(c, "Any", "Wide but Mono Safe", "Mono bass, untouched mids, wider highs: a bigger image that still folds to mono.",
        "Mono playback loses the hats.", [layer("Image", [W(1, 1, 1.35, 120)])], T, 120, ["wide", "mono safe"])
    add(c, "Any", "Side Air", "Air shelf only on the side channel: the edges open, the centre stays.", "The reverb tails hiss.",
        [layer("Side air", eqs=[hi(9000, 2.5)], channel="Side")], T, 120, ["wide", "air", "mid/side"])
    add(c, "Vocal Pop", "Mid Focus Vocal", "Mid channel compressed and lifted at 2.5 kHz: the vocal and snare come forward.",
        "The stereo image narrows.", [layer("Mid", [comp(-24, 1.8, 20, 140, 3)], eqs=[bell(2500, 1.2, .8)], channel="Mid")],
        T, 100, ["vocal", "mid/side"])
    add(c, "Any", "Narrow to Wide", "A narrow mix gets width only in the upper mids and highs, protected by the guard.",
        "Phasey swirl on the hats.", [layer("Image", [W(1, 1.2, 1.5, 150, v2Guard=1)])], T, 120, ["wide"])
    add(c, "Any", "Mono Compatibility Check", "Folds the master to mono for checking (switch the preset off to return).",
        "-", [layer("Mono", [W(1, 1, 1, 120, v2Mono=1)])], T, 120, ["utility", "check"])
    add(c, "Any", "Stereo Repair", "Pulls a lopsided or overly wide mix back towards the centre below 300 Hz and tames the sides.",
        "The mix loses its space.", [layer("Repair", [W(.6, .95, 1, 200)]), layer("Side control", [comp(-28, 2, 20, 150, 1)], channel="Side")],
        T, 120, ["repair", "mid/side"])
    add(c, "Ambient", "Wide Pads Master", "Pads and reverbs spread; low band mono; side channel glued separately.", "The centre goes hollow.",
        [layer("Image", [W(1, 1.25, 1.45, 140)]), layer("Side glue", [comp(-26, 1.8, 30, 250, 3)], channel="Side")],
        SOFT, 90, ["wide", "ambient"])
    add(c, "Lo-fi", "Lo-fi Narrow", "Narrowed, slightly dark, mono low end: an old-tape stereo image.", "It sounds mono.",
        [layer("Image", [W(.8, .85, .9, 200)], eqs=[lp(14000)])], SOFT, 80, ["narrow", "vintage"])
    add(c, "Any", "Mid Side Balance", "Mid gets glue, side gets air: the classic M/S master split in two layers.",
        "The vocal and the reverbs swap places.",
        [layer("Mid glue", [comp(-22, 1.8, 25, 160, 3)], channel="Mid"),
         layer("Side air", eqs=[hp(150), hi(10000, 1.5)], channel="Side")], T, 120, ["mid/side"])
    add(c, "Any", "Spectral Width Bands", "Four bands, four widths: mono sub, natural low mids, wider mids, widest air.",
        "Instruments jump between left and right.", [layer("Image", [W(1, 1.15, 1.4, 100, v2LowSplit=250, v2HighSplit=4000)])],
        T, 120, ["wide", "multiband"])


# --- 6. Colour and exciter (Ozone Exciter / Vintage modules idea) -------------------------------------------------
def colour():
    c = "Colour and Exciter"
    T = STREAM
    add(c, "Any", "Tape Master", "Tape saturation on the whole mix, a gentle wow and head bump.", "The transients soften too much.",
        [layer("Tape", [M(1, 7, .6, tapeBias=.6, wow=.02)])], T, 120, ["tape", "warm"])
    add(c, "Any", "Lenin Tube Master", "The Lenin tube (LOMO UP-25) on the output: thick, rounded mids.", "The mix gets cloudy.",
        [layer("Glue", [comp(-19, 1.6, 30, 200, 4)])], T, 120, ["tube", "warm"], tubes(lenin=.7))
    add(c, "Any", "Stalin Iron Master", "The Stalin tube (LOMO UP-27): forward, hard-edged colour for aggressive mixes.", "The top turns grainy.",
        [layer("Glue", [comp(-20, 2, 20, 150, 2)])], T, 120, ["tube", "aggressive"], tubes(stalin=.6))
    add(c, "Any", "Lenin into Stalin", "Both tubes in series: maximum Soviet valve colour, use with care.", "Distortion on vocals.",
        [layer("Glue", [comp(-20, 1.8, 30, 180, 4)])], T, 120, ["tube", "experimental"], tubes(lenin=.5, stalin=.4))
    add(c, "Any", "Multiband Exciter", "Different saturation per band: tube on the lows, tape on the mids, germanium sparkle on top.",
        "The highs sizzle.", [layer("Exciter", regions=[region(20, 200, M(2, 6, .3)), region(200, 4000, M(1, 5, .3)),
                                                         region(4000, 20000, M(4, 4, .25))])], T, 120, ["exciter", "multiband"])
    add(c, "Boom Bap", "Vinyl Master", "Vinyl character with light crackle, rolled top and mono-ish low end.", "The crackle masks quiet parts.",
        [layer("Vinyl", [M(5, 5, .55, crackle=.06)], eqs=[lp(15000)]), layer("Low", [W(1, 1, 1, 150)])], SOFT, 90, ["vinyl", "vintage"])
    add(c, "Any", "Germanium Edge", "Germanium bite only above 2 kHz: guitars and synths get edge, the low end stays clean.",
        "Harsh on cymbals.", [layer("Edge", regions=[region(2000, 20000, M(4, 6, .3))])], T, 120, ["exciter", "bright"])
    add(c, "Any", "Analog Console Glue", "Iron transformer colour plus a slow VCA bus compressor: the classic console finish.",
        "Pumping on the kick.", [layer("Console", [M(3, 5, .4), comp(-20, 2, 30, 300, 1)])], T, 120, ["glue", "iron"])
    add(c, "Boom Bap", "Sampler 12-bit Master", "The whole beat through a 12-bit sampler character, mixed in parallel.",
        "Aliasing on the hats.", [layer("Sampler", [M(5, 6, .35, sampler=1)])], T, 90, ["sampler", "lo-fi", "experimental"])
    add(c, "Any", "Soft Clip Front", "A soft clip stage before the ceiling shaves peaks so the limiter works less.", "Crunchy snare.",
        [layer("Glue", [comp(-20, 1.8, 20, 150, 1)])], LOUD, 120, ["soft clip", "loud"], drive=.6, tube=.3)


# --- 7. Dynamics and glue (Ozone Dynamics / Impact idea) ----------------------------------------------------------
def dynamics():
    c = "Dynamics and Glue"
    T = STREAM
    add(c, "Any", "Bus Glue 2 to 1", "The classic 2:1 bus compressor, 30 ms attack, auto-like release: just glue.", "Pumping.",
        [layer("Glue", [comp(-20, 2, 30, 200, 1)])], T, 120, ["glue"])
    add(c, "Any", "Opto Smooth", "An opto leveller rides the whole mix slowly; no transient loss.", "Swells in level.",
        [layer("Opto", [comp(-18, 2.5, 50, 400, 3, knee=12)])], T, 120, ["smooth", "glue"])
    add(c, "Any", "Multiband Three Band", "Three-band mastering compression: lows tight, mids gentle, highs fast.", "Tone changes on loud parts.",
        [layer("Bands", regions=[region(20, 200, comp(-22, 3, 25, 120, 1)), region(200, 4000, comp(-22, 1.8, 30, 180, 3)),
                                  region(4000, 20000, comp(-26, 2.2, 6, 80, 1))])], T, 120, ["multiband"])
    add(c, "Any", "Multiband Four Band", "Four-band control with a separate low-mid band for mud.", "Hollow mids.",
        [layer("Bands", regions=[region(20, 120, comp(-22, 3, 25, 120, 1)), region(120, 600, comp(-22, 2.2, 20, 150, 1)),
                                  region(600, 5000, comp(-22, 1.6, 25, 180, 3)), region(5000, 20000, comp(-26, 2, 5, 80, 1))])],
        T, 120, ["multiband"])
    add(c, "Any", "Parallel NY Master", "A heavily compressed copy mixed in at 35 %: density without losing the peaks.", "Pumping.",
        [layer("Parallel", [comp(-32, 8, 5, 120, 2, amount=.35)])], T, 120, ["parallel", "dense"])
    add(c, "Any", "Transient Impact", "A transient shaper per band, like a micro-dynamics impact module: snap on drums, calm sub.",
        "Clicky kicks.", [layer("Impact", regions=[region(20, 150, U(-1, 0, .6)), region(150, 5000, U(3, -1, .7, 1)),
                                                    region(5000, 20000, U(2, -1, .9))])], T, 120, ["punch", "impact"])
    add(c, "Any", "Upward Quiet Lift", "A rider brings quiet passages up by up to 3 dB and pulls loud ones down: an upward feel.",
        "Breaths and noise come up.", [layer("Rider", [F(2, strength=.6, maxBoost=3, maxCut=3)])], T, 120, ["upward", "rider"])
    add(c, "Hip-Hop", "Punch Preserve", "Slow attack glue plus extra snap so the limiter does not flatten the drums.", "Harsh snare.",
        [layer("Glue", [comp(-21, 2, 40, 150, 1)]), layer("Snap", [U(3, 0, .7, 0, .7)])], T, 92, ["punch"])
    add(c, "Any", "Gentle Leveller", "Fader RIDE keeps the master near -18 dB RMS before the ceiling, gently (up to +4 / -6 dB).",
        "The level moves on breakdowns.", [layer("Leveller", [F(2, target=-18, strength=.5, maxBoost=4, maxCut=6, holdMs=300, riseMs=600, fallMs=400)])], T, 120, ["utility", "level"])
    add(c, "Any", "Dynamic Ride Wide", "Mid compressed harder than side: loud parts get wider instead of louder.", "The vocal drops on choruses.",
        [layer("Mid ride", [comp(-24, 2.5, 20, 150, 1)], channel="Mid")], T, 120, ["mid/side", "dynamic"])


# --- 8. Repair and utility ----------------------------------------------------------------------------------------
def utility():
    c = "Repair and Utility"
    T = STREAM
    add(c, "Any", "Rumble Removal", "A steep 30 Hz cut and a 10 Hz DC guard: removes sub rumble only.", "The kick loses its lowest octave.",
        [layer("Clean", eqs=[hp(30), hp(12)])], T, 120, ["repair"])
    add(c, "Any", "Harsh Mix Rescue", "Strong dynamic cuts at 2.5, 4 and 6 kHz plus a dark tape stage for an over-bright mix.", "Dull vocals.",
        [layer("Rescue", eqs=[dyn(2500, -4, 1.2, -32), dyn(4000, -4, 1.5, -34), dyn(6000, -3, 1.5, -34)]),
         layer("Tape", [M(1, 4, .4)])], T, 120, ["repair", "de-harsh"])
    add(c, "Any", "Old Demo Revive", "A dull, narrow demo: tilt up, mid/side widening, tube glue and air.", "Hiss rises.",
        [layer("Tone", eqs=[hp(35), eq("Tilt", 1000, 2, .7), hi(11000, 1.5)]), layer("Glue", [comp(-20, 2, 30, 180, 4)]),
         layer("Image", [W(1, 1.15, 1.35, 140)])], T, 120, ["repair", "bright"])
    add(c, "Any", "Clicky Transient Soften", "Softens hard digital clicks: fast transient taming above 3 kHz.", "Dull hats.",
        [layer("Soften", regions=[region(3000, 20000, U(-4, 0, .9))])], T, 120, ["repair", "soft"])
    add(c, "Any", "Delta Listen Limiter", "The ceiling in DELTA monitor: you hear only what the limiter removes.", "-",
        [], T, 120, ["utility", "check"])
    add(c, "Any", "Gain Match A/B", "The ceiling in UNITY monitor: same chain, loudness-matched, to judge tone without volume bias.", "-",
        [layer("Glue", [comp(-20, 2, 30, 200, 1)])], T, 120, ["utility", "check"])
    add(c, "Any", "Small Speaker Check", "Band-limits to a phone speaker (300 Hz - 5 kHz) to check the mix translation.", "-",
        [layer("Phone", eqs=[hp(300), lp(5000)])], T, 120, ["utility", "check"])
    add(c, "Any", "Vinyl Cut Prep", "Mono below 150 Hz, sibilance and 10 kHz+ peaks controlled for cutting to vinyl.", "Dull top.",
        [layer("Prep", [W(1, 1, 1, 150)], eqs=[dyn(7000, -4, 2, -32, detect="Voice"), dyn(11000, -3, .8, -36, shape="HighShelf")])],
        SOFT, 120, ["vinyl", "utility"])
    add(c, "Any", "Gain Stage Minus 18", "Brings the input to about -18 dB RMS for the chain after it (a utility first stage).",
        "-", [layer("Stage", [F(2, target=-18, strength=.9, maxBoost=12, maxCut=12, holdMs=400, riseMs=900, fallMs=700)])], T, 120, ["utility", "level"])
    add(c, "Any", "Transparent Ceiling Only", "Nothing but the true-peak ceiling: for already finished mixes.", "Pumping.",
        [], T, 120, ["transparent", "utility"])

    # the two monitor presets: set the RedWall monitor on the ceiling
    for p in BANK:
        if p["name"] == "Delta Listen Limiter":
            p["layers"][-1]["chain"][0]["parameters"]["monitor"] = 2
        if p["name"] == "Gain Match A/B":
            p["layers"][-1]["chain"][0]["parameters"]["monitor"] = 1


# --- 9. Experimental rack ------------------------------------------------------------------------------------------
def experimental():
    c = "Experimental Rack"
    T = STREAM
    add(c, "Trap", "Half-Time Drop Ending", "The last beat of every bar drops to half time on the master (Revolution TIME HALF).",
        "The downbeat is late.", [layer("Half", [R(1, time={12: 1, 13: 1, 14: 1, 15: 1})])], T, 140, ["experimental", "half-time"])
    add(c, "Any", "Tape Stop Bar End", "A tape stop on the last sixteenth of each bar, the master resumes on the downbeat.",
        "The next bar starts pitched.", [layer("Stop", [R(1, time={15: 4}, timeStretch=0)])], T, 120, ["experimental", "tape stop"])
    add(c, "Techno", "Stutter Breakdown", "Block repeats on the top band in the last beat: a built-in fill for breakdowns.",
        "The kick stutters.", [layer("Fill", regions=[region(800, 20000, R(1, glitch={12: 1, 13: 2, 14: 3, 15: 2}, glitchDepth=.6))])],
        T, 132, ["experimental", "stutter"])
    add(c, "House", "Sidechain Pump Quarter", "A drawn volume shape ducks the master on every quarter, like a kick sidechain.",
        "Pumping on vocals (that is the point).", [layer("Pump", [motion(6, 1, [0, .55, .85, 1, 1, 1, 1, 1])])], T, 124, ["pump", "experimental"])
    add(c, "Any", "Echo Throw Master", "Quarter-note echo on the side channel, ducked under the music, only the tails show.",
        "Mush on dense parts.", [layer("Throw", [E(8, .3, .15, color=1, hp=400, lp=6000, scoreDuck=.8)], channel="Side")],
        T, 120, ["echo", "experimental", "mid/side"])
    add(c, "Any", "Ambience Glue", "A short dark room under the master at 8 %: glues dry, bitty mixes.", "Washy.",
        [layer("Room", [V(1, .6, 5, .08, 2, hp=300, lp=6000)])], T, 120, ["ambience", "glue"])
    add(c, "Ambient", "Shimmer Lift", "A shimmer plate on the high band only, mixed low: an ethereal top for ambient masters.",
        "Pitchy halo on vocals.", [layer("Shimmer", regions=[region(2000, 20000, V(4, 3, 30, .12, 2, hp=1000, lp=12000, shimmerAmount=.3))])],
        SOFT, 90, ["shimmer", "experimental"])
    add(c, "Techno", "Gated Rhythm Master", "A sixteenth-note gate pattern on the whole mix, partly mixed: a trance-gate master.",
        "The groove fights the gate.", [layer("Gate", [rhythm([1, .3, 1, .3, 1, 1, .3, 1, 1, .3, 1, .3, 1, 1, .3, .6], .25, .6)])],
        T, 132, ["gate", "experimental"])
    add(c, "Any", "Reverse Swell Bar End", "The last eighth of each bar reverses on the top band: a built-in reverse swell transition.",
        "Low end reverses.", [layer("Reverse", regions=[region(500, 20000, R(1, time={14: 2, 15: 2}))])], T, 120, ["reverse", "experimental"])
    add(c, "Trap", "Double Time Hats Bar End", "The top band plays the last beat at double speed: hat-roll style ending.",
        "The vocal chipmunks.", [layer("2X", regions=[region(6000, 20000, R(1, time={14: 5, 15: 5}))])], T, 140, ["experimental", "2x"])


# --- 10. Genre finals: full chains with everything the rack does, per genre --------------------------------------
def finals():
    c = "Genre Finals"
    add(c, "Boom Bap", "Boom Bap Gold Final", "Dynamic EQ, opto glue, multiband tape, Lenin tube, mono low and a vinyl-safe ceiling.",
        "The swing flattens.", [layer("Tone", eqs=[hp(25), dyn(260, -2, .9, -24), dyn(3200, -2, 1.2, -32), hi(12000, -.5)]),
                                 layer("Glue", [comp(-20, 2, 35, 200, 3)]),
                                 layer("Colour", regions=[region(20, 250, M(1, 6, .4)), region(250, 20000, M(3, 4, .3))]),
                                 layer("Image", [W(1, 1.05, 1.15, 120)])], LOUD, 90, ["final", "warm"], tubes(lenin=.4), drive=.2)
    add(c, "Trap", "Trap Luxury Final", "Clean 808, silky top, mid-forward vocal, wide hats, loud and clean.",
        "The 808 pumps.", [layer("Tone", eqs=[hp(22), dyn(230, -2, 1, -24), dyn(7000, -3, 2, -30, detect="Voice"), hi(12500, 1.2)]),
                           layer("Bands", regions=[region(20, 120, comp(-22, 3, 25, 120, 1), W(1, 1, 1, 120)), region(120, 20000, comp(-23, 1.8, 20, 150, 3))]),
                           layer("Mid", [comp(-25, 1.5, 20, 140, 3)], channel="Mid"),
                           layer("Image", [W(1, 1.1, 1.3, 120)])], LOUD, 140, ["final", "clean", "808"], drive=.2)
    add(c, "Techno", "Techno Hypnotic Final", "Rumble in mono and compressed, VCA glue, tape on the mids, club ceiling.",
        "The kick tail pumps the hats.", [layer("Tone", eqs=[hp(26), bell(300, -1.2, .8), hi(10000, .8)]),
                                           layer("Rumble", regions=[region(20, 160, comp(-24, 3, 20, 100, 1), W(1, 1, 1, 160))]),
                                           layer("Glue", [comp(-22, 2, 30, 125, 1)]),
                                           layer("Tape", regions=[region(200, 5000, M(1, 4, .3))])], CLUB, 132, ["final", "club"], drive=.3)
    add(c, "DnB", "DnB Roller Final", "Fast glue, break punch, reese band control, sub mono, wide pads, fast ceiling.",
        "The break smears.", [layer("Tone", eqs=[hp(25), dyn(450, -2, 1.2, -24), hi(11500, 1.0)]),
                              layer("Bands", regions=[region(20, 100, W(1, 1, 1, 100), comp(-22, 3, 15, 70, 1)), region(100, 900, comp(-24, 2.5, 10, 60, 2))]),
                              layer("Punch", [U(2.5, -1, .9, 1, .6)]),
                              layer("Image", [W(1, 1.1, 1.3, 100)])], CLUB, 174, ["final", "fast"], release=40, drive=.3)
    add(c, "Lo-fi", "Lo-fi Tape Final", "Dark tilt, vinyl and tape, slow opto, narrow lows, soft ceiling.", "Muffled.",
        [layer("Tone", eqs=[hp(30), eq("Tilt", 1000, -1, .7), lp(15500)]), layer("Glue", [comp(-19, 2, 40, 300, 3)]),
         layer("Tape", [M(1, 5, .5, wow=.04), M(5, 3, .3, crackle=.05)]), layer("Image", [W(.9, 1.05, 1.2, 150)])],
        SOFT, 80, ["final", "vintage"])
    add(c, "Drill", "Drill Dark Final", "Sliding 808 kept centred and steady, dark top, punchy percs, loud.", "Muddy slides.",
        [layer("Tone", eqs=[hp(24), dyn(180, -2, .8, -24), hi(10500, .5)]),
         layer("Low", regions=[region(20, 140, comp(-22, 3, 20, 120, 1), W(1, 1, 1, 140))]),
         layer("Punch", [U(2, -1, .8, 1, .5)]), layer("Glue", [comp(-22, 2, 20, 120, 1)])], LOUD, 142, ["final", "dark"], drive=.25)
    add(c, "House", "House Groove Final", "Wide top, warm low, light pump, tube colour and a club ceiling.", "Pumping vocals.",
        [layer("Tone", eqs=[hp(25), lo(70, .8), hi(11000, 1.0)]), layer("Glue", [comp(-23, 2.5, 15, 150, 1)]),
         layer("Image", [W(1, 1.08, 1.3, 130)])], CLUB, 124, ["final", "club"], tubes(lenin=.3), drive=.3)
    add(c, "Phonk", "Phonk Drift Final", "Driven 808 band, gritty mids, cowbell guard, hard ceiling.", "Piercing cowbell.",
        [layer("Tone", eqs=[hp(26), dyn(1800, -2.5, 1.5, -26)]), layer("Grit", regions=[region(40, 200, M(2, 8, .4)), region(200, 6000, M(4, 6, .35))]),
         layer("Glue", [comp(-23, 3, 15, 90, 2)])], CLUB, 140, ["final", "distorted"], drive=.4)
    add(c, "Ambient", "Ambient Space Final", "Dynamic, wide and soft: peak-only compression, side air, a touch of room.", "Washy.",
        [layer("Tone", eqs=[hp(25), hi(11000, 1.0)]), layer("Peaks", [comp(-14, 2, 30, 300, 3)]),
         layer("Side air", eqs=[hi(9000, 2)], channel="Side"), layer("Room", [V(2, 1.2, 15, .06, 2, hp=300, lp=7000)])],
        SOFT, 90, ["final", "wide"])
    add(c, "Vocal Pop", "Pop Vocal Final", "Vocal-first master: presence lift, de-ess, mid glue, wide top, streaming loud.", "Sibilance.",
        [layer("Tone", eqs=[hp(28), dyn(3000, 1.5, .9, -34), dyn(7200, -4, 2, -30, detect="Voice"), hi(12500, 1.0)]),
         layer("Glue", [comp(-21, 1.8, 25, 160, 3)]), layer("Mid", [comp(-24, 1.5, 20, 140, 3)], channel="Mid"),
         layer("Image", [W(1, 1.08, 1.3, 110)])], STREAM, 100, ["final", "vocal"])


def build():
    BANK.clear()
    for part in (streaming, loud, tonal, low_end, width, colour, dynamics, utility, experimental, finals):
        part()
    names = [p["name"] for p in BANK]
    if len(set(names)) != len(names):
        raise ValueError("duplicate preset names")
    return dict(format="HamloRackMaster", version=1, calibrated=False, presets=BANK)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--write", action="store_true")
    args = ap.parse_args()
    bank = build()
    print(len(bank["presets"]), "presets")
    if args.write:
        out = ROOT / "Assets/Presets/HamloRack/master.json"
        out.write_text(json.dumps(bank, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
        print("wrote", out)


if __name__ == "__main__":
    main()
