# HamloRack task presets did not load / 2026-11-30 evening

Owner report: the preset library shows "Could not load preset" for task presets (e.g. Studio Mix Dynamic Mud).

- Cause: `87116ff` and `8d761ca` pinned new plug-in trees in `native-contract.json`. That file is part of the DSP
  identity (`scripts/hamlorack/dsp_identity.py`), so `HPEQ_RACK_DSP_SOURCE_SHA256` moved 1c5f… -> e11c… -> 4bb4….
  `calibration.json` still named 1c5f…, and `rack::makeProject` refuses a stale calibration, so all 250 calibrated
  task presets failed in the 13:06 build. The 20 Rack Power presets were not affected.
- Check: `HPEQ_RackBank verify-external` (current DSP, `out/recal-20261130`) replayed the 250 calibration records
  against material-v4: **250 / 250 sample-exact** to the recorded outputs. The pinned plug-in changes do not reach
  any calibrated preset's audio, so no recalibration of values was needed.
- Fix: `finish_bank.py --embed` on those proofs. `calibration.json` entries are byte-equal to before; only
  `dsp_source_sha256` (4bb4…) and the verifier hash changed. `RACK_BANK_RECEIPT.json` updated. The old
  calibration, receipt and report are archived in `out/recal-20261130/archive` (local).
- Any later change to a hashed input (Source/DSP, Source/Rack, native-contract.json, ...) needs the same replay and
  embed before the rack ships, or the task presets stop loading again.

# Owner session / 2026-11-30, second PC: the five open items re-checked

Owner answers in this session: a level change of a preset is fine as long as the output does not go over the
threshold (distortion); a noise tail is fine when it is natural and quiet, otherwise it must fade with the sound,
never be cut like a gate; metallic / ringing rooms are bad; Zastava must do its job from minimal to extreme.

`material-v2` is not on this PC, so `tools/PresetAudit` ran on substitute clips built from the owner's sample packs
(same file names, `out/rack-complete/material-v2`, local). The tool got a sidechain key, a dip-aware ring and an
absolute late-tail column before the "before" run; all of it is disclosed in `tools/PresetAudit/README.md`
("Second pass"), results in `tools/PresetAudit/results/m2/`.

1. Level jumps (Comp / Mag / RedWall / Udarnik / Fader): no preset goes over 0 dBFS. Nothing changed (owner rule).
2. Shirota overs were real (5 drum-bus rows over 0 dBFS, worst +3.83). Fixed: the V2 output passes a -0.3 dBFS
   peak ceiling (`Source/DSP/V2Integrated.cpp`). No look-ahead, because the V2 path already uses the whole fixed
   2.5 ms PDC and a changing latency breaks the fixed-latency rule: the linked gain drops on the first sample over
   and recovers over 60 ms; below the ceiling the output is untouched. Latency unchanged, Legacy untouched
   (V2Compat 160 / 160 bit-exact against `E:/HPM/HamloShirota/out/s1/reference`), tests 2462 / 0 (one FIR test
   now uses a 0.25 impulse, disclosed in the test; a new ceiling test checks peak and 1 / 64 / 127 / 4096 blocks).
   PresetAudit before / after: 393 of 400 rows identical; the 7 that peaked over -0.3 dBFS now peak at -0.30, level
   down by 1.33 dB at most (Trap Memphis Break Panorama).
3. Mag noise tail: the first clips were cut mid-note; with clips that ring out, the worst preset is -56 dB right
   after the sound and -99 dBFS from 0.5 s on. Nothing changed.
4. Verb: the 7 kHz "metal" was a dip of the first Snare clip. Left: Kick Room +6..7 dB narrow at 2 kHz and Reverse
   Break +7..9 dB at 8..10 kHz on drums (Verb drum median 2.3 dB); impulse responses are flat within +-2 dB in
   1..8 kHz bands. Not changed: owner listening decides whether these two rooms need denser early reflections.
5. Zastava: Duck presets work once a key is fed (64 / 64); Clean lowers vocal pauses by 6..8 / 14..15 / 27..29 dB
   (Gentle / Medium / Strong) with the phrases at +0.00 dB. Nothing changed.

Open: owner listening of Shirota wide drum-bus presets (Break Panorama, Scatter Fill, Moving Break) for the ceiling;
HamloRack pins in `Assets/Presets/HamloRack/Design/native-contract.json` still name the previous Shirota tree, so the
rack needs a rebuild and new `source_tree` pins before it carries the ceiling. The installed VST3 was not replaced.

---

# Owner session / 2026-11-30 (continue on another PC)

Owner rules for every Hamlo mixing plug-in (FL Studio feedback): SIMPLE first (few big knobs, fast audible
result), ADVANCED = all controls of the SAME engine; Legacy engines only for old projects (the plug-ins are not
in anyone's projects yet, so old presets may be changed freely). Presets come from the in-editor library (click
the CRT). A preset must audibly improve its source: quieter or "ringing" output counts as worse.

Done (commit "Hamlo plug-ins: preset library, SIMPLE pages ..."): shared PresetScreen library, no corner bolts,
Mag without reels, Revolution ADVANCED GENERATE = SIMPLE's generator, Shirota and Verb SIMPLE pages, Echo
`scoreKeepDry` + Verb KEEP DRY on for new instances, Verb shimmer presets no longer sing. Rack pins in
`Assets/Presets/HamloRack/Design/native-contract.json` follow these trees.

Next, measured by `tools/PresetAudit` (README there; material `out/rack-complete/material-v2` is local):
1. Loudness: 25..60 % of Comp / Mag / RedWall / Udarnik / Fader genre presets move level > 3 dB
   (Comp down to -11, RedWall up to +13, Fader "Keys Level" down to -23). Owner did not choose this yet.
2. Shirota: 8 drum-bus presets peak +1..+4 dBFS (Break Panorama, Rear Room, Center Anchor).
3. Mag: 808 distortion presets leave a noise/hum tail about -28 dB after the sound.
4. Verb small rooms (Kick Room, Drum Warehouse, Reverse Break): metallic peak +13..16 dB at 6.7..7 kHz on drums.
5. Zastava: many gate presets never close on sustained material (bit-exact pass-through).
6. Owner listening in FL of everything above; HamloRack rebuild after any Plugins/ change needs a commit and
   new `source_tree` pins (git rev-parse HEAD:Plugins/<Name>).

---

# Current local rack integration / 2026-11-22

Read `../docs/hamlorack/RACK_COMPLETE.md` and the final bank receipt first.
The owner authorized finishing rack integration and correcting any standalone
source defect. HamloMag 0.2.2 now contains the shared mono oversampler fix;
`sync/2026-11-22-mag-mono.json` records its exact local prefix commit/tree and
upstream base. Other nine native payloads retain their pinned source identities,
including Revolution 0.5.1. No new push, installed VST replacement or dedicated
publication-branch update is part of this work. The owner will build the VSTs
and perform host/listening checks. Do not restart the historical publication plan.

---

# Historical Revolution0.4.0 publication / 2026-11-05

Owner requested all current plugins pushed to GitHub Hamec01/HPEQ. All10clean
standalone checkouts audited. Revolution advanced from8470eeb/R12/0.3.0to
4f8f7bb/R14/0.4.0;other9source heads and dedicated topics unchanged. Latest
R14receipt verifier passed before import. No DSP edit or new build/test claim
in this source-only publication.

Imported full R13/R14history into existing plugins/hamlorevolution,then merged
into feature/hamlo-plugins. All10aggregate/topic subtree treeIDs exactly match
committed standalones and retain source ancestry. Dedicated diffs touch only
own subtree/provenance;aggregate diff onlyPlugins/. Registry updated separately
from payload. Manifest:sync/2026-11-05-revolution-r14.json. Completion metadata
commit isgitlog-1. Atomic nonforcepushall11refs andremote-head readback required;
local audit/registry/preflight/push/readback proof inout/publish-20261105-revolution-r14.

R14includes kit composer,reference-informed formula,5336native,444old exact,
225program/states,48independent peaks,24private listening comparisons and
validators. ManualFLlistening remains for owner. VSTZIP/private WAVs stay local;
no GitHubbinary release. MainE:/HPEQ remains onfeature/hpeq-m0-m1. Original
E:/HamloRevolution R11draft is still parked/uncommitted;fingerprint it before/
after anddo not publish/mix it. Source headstreesunchanged after sync.

No active jobs/uncommitted publication edits after completion. Futurepushes
still require ownerrequest. No subagents/model switch;medium suits known git
operations. Next:ownerFLfeedback or explicitnexttask. Don't auto-merge into main.

# Historical Fader0.2.0 and Verb0.2.2 publication / 2026-11-04

Owner requested Fader completion and GitHub push. Fadersourceaef8c4d nowcomplete
UI+200recipes/208programs,17432native,224host,678exactLegacy,200/200compiled/
calibrated/independent8xchecked,validatorspass. Verbsource2ae0e1d includesWetLevel
andKeepDry,1634native/208unchangedprograms/390M0/validatorspass. Both current
receiptverifiers replayed before imports. No speculative DSP work in this sync.

Imported full standalone history into existing plugins/hamlofader and
plugins/hamloverb branches,merged intofeature/hamlo-plugins. All10 aggregate/topic
trees exactlyequalcommittedstandalones andretainancestry. Dedicateddiffs only
ownprefix/manifest;aggregatediff onlyPlugins/. Other8sources unchanged from
prior publication. Registry:sync/2026-11-04-fader-verb.json. FaderpendingF3list
is now historical;0.2.0 is the accepted VST-only release,not an installer.

Publicationmetadata commit follows thishandoff (gitlog-1). Pushaggregate+10topic
refs atomically withoutforce,thenreadbackall11heads. Localreceipt/tool/logdir:
out/publish-20261104-fader-verb. KeepmainE:/HPEQ onfeature/hpeq-m0-m1;parked
RevolutionR11dirtysourceuntouched. SourceR12 remainsTransitionscheckout8470eeb.
No raw privateaudio/VSTZIP/installerupload,installedoverwrite,manualFLclaim or
mainDSPrewiring. Those binaries remainlocaldist. No subagents/model switch.
Futurepushes neednewownerrequest. Mediumsufficesforgit;ownercontrolsmodel.

# Historical source refresh handoff - 2026-11-04

Owner requested all current sources pushed to GitHub Hamec01/HPEQ. Updated
dedicated plugins/hamloverb to HamloVerb0.2.1 source115db13 and
plugins/hamlorevolution to verified HamloRevolution0.3.0 source8470eeb, then
merged into feature/hamlo-plugins. Other8 dedicated branches already match.
Exact10/10 subtree trees and standalone ancestry checked on aggregate AND
dedicated branches. Dedicated diffs touch only own subtree/manifest; aggregate
diff touches only Plugins/. Source identity manifest:sync/2026-11-04.json.

Replay of original product acceptance receipts passed:
E:/HamloVerb:python -I -X utf8 Tools/verify_keepdry.py
E:/HamloRevolutionTransitions:python -I -X utf8 Tools/verify_r12.py
This is source synchronization; no DSP changes or fresh build/host-test claim.
Build/dist/out and private user audio stay excluded. No binary GitHub release.

Revolution original master retains parked R11 draft, unchanged/uncommitted.
Do not merge it into R12 or call it released. E:/HamloRevolutionTransitions is
the authoritative clean0.3.0 source. HPEQ main worktree stays on its original
feature/hpeq-m0-m1. Fader remains unfinished0.1.0 F3, UI/library pending.

Final metadata commit follows this handoff. Publish aggregate+10 topic refs in
one non-force atomic push; verify all11 remote hashes and clean/up-to-date
aggregate afterward. Local evidence:out/publish-20261104, including branch
trees, blob-size preflight and push/readback result. No subagents/model switch.
Future pushes still require a new owner request. Medium is sufficient for git;
Astra xhigh for DSP/compatibility diagnosis; no setting changed here.

# Historical publication handoff - 2026-11-03

Owner request: commit/push all standalone plug-ins into HPEQ, with individual
branches. All10sources were clean and committed already; no empty source commits.
WorktreeE:/HPEQ-hamlo-plugins stays onfeature/hamlo-plugins; mainE:/HPEQ remains
onfeature/hpeq-m0-m1 and untouched. No subagents/model switch/installed VST edit.

Tenplugins/*branches were created from28d237e. Everybranch imports only its own
changed subtree (if needed) plusPlugins/sync/<name>.json. Existing7trees already
matched; Zastava/Fader/Revolutionupdated. Fullsourcehistoryretained. All branches
merged intoaggregatefeature/hamlo-plugins. Registry/provenance updated separately
soeachPlugins/<name>tree remains byte-exact to its standaloneHEAD. Versions and
source/topicheads inPlugins/sync/2026-11-03.json. Publicationmetadata commit
follows this handoff; identify tip withgit log-1feature/hamlo-plugins.

Faderinternal0.1.0isF3integration only; UI/library stillpending. Others retain
individual reports/limits. EQstaysinHPEQ;HamloProd containsawebsite,notaudioplugin.
Build/dist/out caches are ignored; no forced artifact inclusion or GitHub release.

Checks for this source-only synchronization:10exactsubtreeGit treeIDs/source
ancestor checks; topicdiffscope restricted to ownprefix/manifest; aggregate
changes onlyPlugins/; cleanstandalonecheckouts/sourceheadsunchanged; GitHub
blob-size preflight; non-forceatomicpush of aggregate+10branches; remoteheads
readback vs localIDs. NoDSPcodechange/rebuildtestclaim. Preserveexistingplugin
acceptance. Details/localreceipts:out/publish-20261103/*.json/logs inthisworktree.

On successfulpush gitstatusmustbeclean andaggregateupstreamnotahead/behind.
Ifsourcechangeslater, subtreepullfromtheactualsourcebranch,verifyexacttreeand
recordnewprovenance; don'ttreatthissnapshotaspermissionforfuturepushes. Continue
onlytheowner'srequesteddevelopment. Mediumsufficesforroutinegit/buildwork;
AstraxhighforDSP/compatibilityinvestigation;noswitchperformed.
