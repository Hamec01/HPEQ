"""For every plug-in: program index -> material clips, from the group written next to the preset's name in its source."""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parents[2] / "Plugins"
HERE = pathlib.Path(__file__).parent
CLIPS = {  # group (as written in the preset sources) -> clips of out/rack-complete/material-v2 (local, not in git)
    "Kick": ["Kick-0.wav", "Kick-1.wav"], "Snare / Clap": ["Snare-0.wav", "Snare-1.wav"],
    "Hats / Cymbals": ["Hats-0.wav", "Hats-1.wav"], "Percussion": ["Percussion-0.wav", "Percussion-1.wav"],
    "Drum Bus": ["Drum_Bus-0.wav", "Drum_Bus-1.wav"], "Drums": ["Drum_Bus-0.wav", "Snare-0.wav"],
    "808 / Bass": ["Bass-0.wav", "Bass-1.wav"], "Vocals": ["Lead_Vocal-0.wav", "Backing_Vocal-0.wav"],
    "Vocal": ["Lead_Vocal-0.wav", "Backing_Vocal-0.wav"], "Keys / Piano": ["Keys-0.wav", "Keys-1.wav"],
    "Samples / Melody": ["Samples-0.wav", "Samples-1.wav"], "Samples / Keys": ["Samples-0.wav", "Keys-0.wav"],
    "Synth": ["Synth-0.wav", "Synth-1.wav"], "Atmosphere / FX": ["Synth-0.wav", "Samples-1.wav"],
    "Master": ["Master-0.wav", "Mix_Bus-0.wav"],
}
GROUPS = sorted(CLIPS, key=len, reverse=True)
MATERIAL = {  # material names written in the preset rows -> group
    "kick": "Kick", "snare": "Snare / Clap", "clap": "Snare / Clap", "hihat": "Hats / Cymbals", "hats": "Hats / Cymbals",
    "perc": "Percussion", "drumbus1": "Drum Bus", "drumbus": "Drum Bus", "drums": "Drum Bus", "bass1": "808 / Bass",
    "bass2": "808 / Bass", "bass": "808 / Bass", "808": "808 / Bass", "vocal_lead1": "Vocals", "vocal_lead2": "Vocals",
    "vocal_back1": "Vocals", "vocal": "Vocals", "keys": "Keys / Piano", "keys2": "Keys / Piano", "guitar": "Samples / Melody",
    "synth": "Synth", "mixdown_boom_bap_3": "Master", "mixdown_sad_trap": "Master", "mixdown_Ardnold": "Master",
    "mixdown": "Master", "master": "Master", "mix": "Master",
}

def material_group(line):
    import re as _re
    for token in _re.findall(r'"([A-Za-z0-9_]+)(?:\.wav)?"', line):
        if token in MATERIAL:
            return MATERIAL[token]
    return None

for plugin in sys.argv[1:]:
    names = [line.split("\t", 1) for line in (HERE / "lists" / f"{plugin}.txt").read_text(encoding="utf-8").splitlines() if "\t" in line]
    text = []
    for path in (ROOT / plugin / "Source").rglob("*"):
        if path.suffix in (".inc", ".cpp", ".h") and path.is_file():
            text += path.read_text(encoding="utf-8", errors="ignore").splitlines()
    rows, missing = [], 0
    for index, name in names:
        quoted = '"' + name + '"'
        group = next((g for g in GROUPS if " / " + g + " / " in " " + name + " "), None)
        short = '"' + name.split(" ", 1)[-1] + '"'
        for line in ([] if group else text):
            if quoted in line or (plugin == "HamloTochka" and short in line):
                group = next((g for g in GROUPS if '"' + g + '"' in line), None) or material_group(line)
                if group:
                    break
        if group is None:
            missing += 1
            continue
        for clip in CLIPS[group]:
            rows.append(f"{index}\t{clip}\t{group}")
    (HERE / "maps").mkdir(exist_ok=True)
    (HERE / "maps" / f"{plugin}.tsv").write_text("\n".join(rows) + "\n", encoding="utf-8")
    print(plugin, "mapped", len(rows) // 2, "unmapped", missing)
