# Hamlo plug-ins — ТЗ и правила для агента

Этот файл — передача дел от агента, который сделал HamloComp, HamloUdarnik, HamloRedWall и HamloMag. Здесь всё, что
нужно, чтобы продолжать в том же качестве: что за продукт, как идёт работа, какие решения приняты и почему, где брать
информацию, какие ловушки уже найдены. Читать целиком перед первым действием.

---

## Current checkpoint: Revolution R19 / 0.6.0 HALF-TIME and SHAPER (2026-12-01)

Owner (via the session that started this one): Revolution should do what a host-synced half-time plug-in does and at
least half of what a drawn-shape modulation multi-effect does, with ~50 reference-quality presets; old presets kept.
New SHAPER page after the sequencer (docs/SHAPER_HALFTIME.md): HALF-TIME (1/2, 1/4, 1/8, 2X; 1/4 .. 2 bars on the
host's bar; TAPE / KEEP PITCH; SMOOTH, TAPE colour, MIX) and seven 64-point drawn-shape modules (VOLUME, FILTER, PAN,
WIDTH, CRUSH, STUTTER, TAPE speed) with RATE / CURVE / DEPTH. 44 appended parameters (half*, shp*, after bypass and the
throw sources), shapes in a SHAPER state element, page mode "shaper". 51 presets, genre "Shaper", programs 225 .. 275
after the unchanged 225. Everything off = old output bit-exact. Tests "Shaper R19" (Tests/ShaperTests.cpp); offline
renders on drive-D material in D:/HamloProd VST/_compare/shaper-r19 (HamloRevolution_ShaperRender). Build dir:
D:/HamloProd VST/_build/revolution. No pluginval / validator in this pass. Owner's FL listening next.

## Historical checkpoint: Revolution R18 / 0.5.1 whole-sample chop, BARS 8 / 16 (2026-11-20)

Owner in FL with 0.5.0: SAMPLE CHOP should re-cut the whole sample (no such choice), and BARS needs 1-2-4-8-16.
SAMPLE CHOP (41) now opens on EDIT / WHOLE SAMPLE (fillBeats kWholeLoop; every bar re-cut from its own audio, the last
bar plays the chosen pattern into the downbeat); 1 / 2 / 4 / 8 beats unchanged. `legalBars` allows 1, 2, 4, 8, 16 in
every engine; the capture ring is 66 s (16 bars down to 59 BPM). Test F10 + page test. docs/R17_FILL_ENGINE.md (R18).

## Historical checkpoint: Revolution R17 / 0.5.0 fill engine rebuilt (2026-11-19)

Owner: the drum fill always sounded weak (no breath, motion, rhythm); "re-make it completely, other knobs are fine,
and fill from samples too". docs/R17_FILL_ENGINE.md: recipes 35 FILL AUTO .. 41 SAMPLE CHOP (BUILD, AROUND THE KIT,
BIG SNARE, GROOVE BREAK, TRAP ROLL, SAMPLE CHOP), knobs ENERGY / SPACE / PITCH / DROP, 8-beat fills, FILL AUTO is the
page default. Recipes 0 .. 34 untouched. Tests F1 .. F8, full suite 8598/0. Lab listening set E:/HPM/R17_listen.
Work now lives in E:/HPM (all repos on main; HPEQ main mirrors Plugins/HamloRevolution). Owner's FL feedback next.

## Historical checkpoint: Revolution R14 /0.4.0 drum-kit composer (2026-11-05)

E:/HamloRevolutionTransitions,feature/transition-v2,parentfe46e5c. No subagents.
Read docs/R14_HANDOFF.md and docs/reports/r14/REPORT.md. Owner found R13 weak;
new Fill21AUTO COMPOSE/22..29eight families use separate band/time kick/snare/hat
streams,reference-informed counts/phase/build,32candidate scoring with20ms
input-similarity tolerance,strong snare-roll anchors and kit switches/rhythm rows.
597/790reference fills analyzed;aggregate grammar only,no embedded audio/patterns.
Old0..20andRise preserved;225normalprogram/state exact.5336native/0,444old exact,
96new,54variation probes,Auto64/64masks,fixed32/32,48independent8xpeaks,24private
equal-RMS source/R13/R14auditions,pluginval5..10/Steinberg537pass. Independent
onset-similarity median falls36.88%;ready-fill stress input is nearly unchanged.
No perfect-stem/musical-taste/manualFLclaim. First12.52%goal failure disclosed.
Delivery0.4.0VST3/ZIP/SHA/receipt verified;replayTools/verify_r14.py. Completion
commit:gitlog-1. Original R11 remains parked. No installer,installed overwrite,
HPEQ/subtree/push or model switch. Handoff records scope,commands and limitations.

## Historical checkpoint: Revolution R13 /0.3.1 drum-fill slicer (2026-11-05)

Work only E:/HamloRevolutionTransitions,feature/transition-v2,parent8470eeb.
No subagents;original E:/HamloRevolution R11 remains parked. Read
docs/R13_HANDOFF.md and docs/reports/r13/REPORT.md. New Fill8Auto/9..20twelve
families,low/body/air slice heuristics,1/2/4beat ending,FX,NEW VARIATION reuses
capture. Recipe0..7both kinds and Rise exact;225normalprogram/state unchanged.
4897native,288old exact,96new corpus,78variation probes,48independent8xpeaks,
24matched-level localA/B,pluginval5..10/Steinberg537. Five of six source-envelope
diversity comparisons improve;dense drums170 remains0.784xR12(disclosed).
Portable0.3.1VST3/ZIP/SHA and receipt verified. No installer,installed replacement,
HPEQ/subtree/push or manual FL/listening claim. ReplayTools/verify_r13.py.
Completion commit:gitlog-1. No model switch. See handoff for commands/limits.

## Historical checkpoint: Revolution R12 /0.3.0 transitions complete (2026-11-04)

This is a clean feature checkout E:/HamloRevolutionTransitions,branchfeature/transition-v2,
not a separate plugin. OriginalE:/HamloRevolution has a parked R11 draft. Follow
 efficient-staged-work,no subagents;only requested transition work here. See
 docs/R12_HANDOFF.md and docs/reports/r12/REPORT.md before historical R10 below.
New source-attack RISE/DRUM FILL,6families each,Auto/Classic STYLE selector,
1/2/4bars,fourmacros,source-end fades,bandlimited grains,8x/raw peak handling.
Oldnormalplayback/program/state unchanged;Classic exact.4769native,96Classic,
96modern corpus,225program/state comparisons,pluginval5-10/Steinberg537 pass.
28localreferences analyzed;12same-RMS privateA/Bs prepared. Delivery0.3.0 VST3/
ZIP/SHA256 in dist. No installer,installed replacement,HPEQ/subtree/push,manual
FL listening claim or model switch. All authoritative hashes inacceptance.json;
replayTools/verify_r12.py. Completion commit:gitlog-1. No active jobs after done.
## Historical checkpoint: Revolution R10 / 0.2.2 complete (2026-11-04)

Apply efficient-staged-work; no subagents. Work only E:/HamloRevolution.
Parent71545ff; completion commit is git log-1. R10 fixes weak spatial generation:
Advanced SHAPE/THROW GEN is target-aware, resets stale scheduling/chance,
preserves target/time/note/band/other lanes and varies structural gestures.
Sends capture the strongest attack plus varying extra regions. Explicit SIMPLE
GENERATE/control edits/BOLD add INPUT delay+reverb. HPDG pattern updates use this
same modern generation path. Old225 program loads use frozen R6 generation.

Two appended source parameters (after old bypass):throwASource/throwBSource,
0 CHAIN (old exact path),1 INPUT (original audio,selected band). Captions and
right-click target menu expose the choice. Inserts keep chain input. Missing
sources reset to CHAIN even on an already edited instance. Audio buffers/latency
unchanged; no audio allocation. Existing sample workspace retained.

4365 native pass;225 old program PCM+state reloads exact;16/16 spatial probes
pass,return/dry -10.71..-1.94dB,peak<0.470. Full/Tops,mono/stereo,blocks
1/64/127/512/4096 exact and zero measured C++audio allocations. pluginval5-10,
Steinberg537 and screenshots/receipt in docs/reports/r10. Methods/failed first
fixture and Techno quiet-hat recipe disclosed in docs/THROW_GENERATION.md/report.

Delivery:dist/HamloRevolution-0.2.2-r10/HamloRevolution.vst3 plus ZIP/SHA256,
controlled A/B clips. Replay Tools/verify_r10.py. Frozen out/r10 retains R9
sources/binary/states, immutable SpatialLab method and final artifacts. Report's
acceptance.json is authoritative for delivery binary/native/validator identities.
Old R9 receipt still belongs to its frozen source, not current R10. No installer,
installed-copy replacement,HPEQ/subtree/push. No active jobs after completion.
Next:owner FL listening feedback only. See docs/NEXT_STAGE.md. Model unchanged.

## 1. Продукт и владелец

- Владелец — продюсер (Boom Bap / Trap / Techno / DnB), автор HPDG (генератор барабанов, `C:\DRUMENGINE`) и HPEQ
  (комбайн-эквалайзер с модулями, `E:\HPEQ`). Линейка Hamlo: каждый модуль HPEQ — **отдельный продукт** (продаётся
  сам) и потом снова часть HPEQ («одна экосистема»).
- **Язык:** чат с владельцем — по-русски. Всё в продукте (тексты на панели, справка, README, установщик, release notes,
  комментарии в коде, docs) — **по-английски**.
- Владелец проверяет на слух в FL Studio. Он ценит: честные цифры, «реально хорошие» пресеты (не просто другие
  значения), характер звука, без изменений старых проектов.

## 2. Где что лежит

| Что | Путь |
|---|---|
| HamloComp (компрессор, 0.2.0) | `E:\HamloComp` (git, ветка `main`) |
| HamloUdarnik (транзиент-шейпер, 0.2.0) | `E:\HamloUdarnik` (`main`) |
| HamloRedWall (лимитер, 0.3.0) | `E:\HamloRedWall` (`main`) |
| HamloMag (сатуратор, 0.2.1, цели G2/G12 выполнены) | `E:\HamloMag` (`master`) |
| HPEQ (источник кода модулей) | `E:\HPEQ` (ветка `feature/hpeq-m0-m1`) — **исходники HPEQ не трогать** |
| Все четыре плагина в HPEQ (для пуша) | worktree `E:\HPEQ-hamlo-plugins`, ветка `feature/hamlo-plugins`, папки `Plugins/<name>` (git subtree) |
| HPDG (жанры, стили, темпы) | `C:\DRUMENGINE\Source\Engine\StyleDefaults.cpp`, `DnB\DnBStyleProfile.cpp`, `Techno\TechnoStyleProfile.cpp` |
| Материал владельца (клипы для замеров) | `C:\Users\Ham_h\AppData\Local\Temp\claude\C--DRUMENGINE\ec2c5161-f2c8-4110-8e0e-02c63cfee6b7\scratchpad\mat\wav` (kick, snare, hihat, perc, drumbus1, bass1/2, vocal_lead1-3, vocal_back1-3, keys, keys2, guitar, synth, mixdown_Ardnold, mixdown_boom_bap_3, mixdown_sad_trap). Папка временная: если её нет — спросить владельца, музыка есть на `E:\` |
| JUCE 8.0.12 (с патчем рендерера) | `E:\HPEQ\build\_deps\juce-src` |
| pluginval 1.0.4 | `E:\HamloComp\build\tools\pluginval\pluginval.exe` |
| Steinberg validator | `E:\HamloComp\build\tools\vst3sdk-build\bin\Release\validator.exe` |
| Inno Setup (ISCC) | `C:\DRUMENGINE\build\tools\InnoSetup\ISCC.exe` |

У каждого плагина одинаковое устройство: `Source/DSP` (код, скопированный из HPEQ, + новое), `Source/Plugin`
(Parameters.h, Processor, Editor, Presets, GenrePresets.inc), `Source/UI` (панель Black Steel, BlackSteel.*,
ModuleHelp.*, PresetScreen.*), `Tests` (TestMain, юнит-тесты, LabMain, PresetLabMain, SnapshotMain), `Tools/genre_presets.py`,
`Installer/`, `docs/` (дизайн-док v2, GENRE_PRESETS.md, SYNC_WITH_HPEQ.md, reports/).

## 3. Обязательные правила (нарушать нельзя)

1. **Сначала эталоны и цели, потом замер «до», потом код.** Цели с цифрами записываются в дизайн-док (`docs/<NAME>_V2.md`)
   до первого прогона.
2. **Один и тот же тест до и после.** Лабораторный инструмент (`<Name>_Lab`) не меняется между «до» и «после»; проверки
   несуществующих ещё параметров пишут «n/a».
3. **Цифры, а не впечатления.** Каждое утверждение о звуке — замер на материале владельца или на синтетическом сигнале.
4. **Любое изменение порога, метода или цели после прогона — раскрывается**: в комментарии в коде теста/лаборатории
   («first run used X: ...»), в дизайн-доке (курсивом «first: ...») и в отчёте `docs/reports/v2/V2_REPORT.md`.
   Менять цель можно только если тест был поставлен неверно (мерил не то) — и это объясняется.
5. **Невыполненная цель остаётся невыполненной.** Не подгонять. В отчёте — цифры и почему (пример: HamloMag G2 8x
   −77.8 дБ при цели −90; RedWall R6 громкость 3.95 LU при цели 4.5).
6. **Только добавлять.** Старый проект звучит так же: новые параметры по умолчанию выключены/нейтральны; состояние без
   нового параметра загружается в старом режиме (CLASSIC). Проверка — бит-в-бит.
7. **Идентичность с HPEQ:** ID параметров, диапазоны, state tag, PLUGIN_CODE (BBLB / HmCp / HmUd / HmRw / HmMg),
   bundle id — как у модульного VST3 HPEQ, чтобы его проекты открывались. Новые параметры — новые ID.
8. **Исходники HPEQ не трогать.** Код копируется в репозиторий плагина и развивается там; что откуда — в `docs/SYNC_WITH_HPEQ.md`.
9. **Сверку с HPEQ (Reference tool) сейчас не гонять** — владелец сказал тестировать сами плагины, HPEQ подключим позже.
10. **Коммит на этап, только свои файлы.** Никогда: stash, reset, переключение веток в чужих рабочих копиях, force-push.
    Коммиты заканчиваются строкой `Co-Authored-By: ...` агента. Пуш — только когда владелец попросил.
11. **Экран пресетов — всегда слева сверху, одно место во всех плагинах** (дизайн-прямоугольник 56, 20, 336×116 на
    сцене шириной 1180; `Source/UI/PresetScreen.*` — один и тот же файл во всех репозиториях, менять синхронно).
12. **Свои названия.** Не копировать фирменные имена чужих продуктов (Decapitator «Punish/Thump/Steep» → OVERLOAD /
    BUMP / 24 DB). Не воссоздавать конкретные чужие плагины — брать опубликованное поведение как ориентир.
13. **Аудиопоток без аллокаций**, результат не зависит от размера блока (тест: блоки 1 / 64 / 127 / 512 / 4096 после
    prepare(256) — бит-в-бит), латентность фиксированная и сообщается хосту.

## 4. Порядок работы над модулем (так сделаны все четыре)

### Этап M0 — вынос из HPEQ
1. Новый репозиторий `E:\Hamlo<Name>` по каркасу соседнего (CMake, CMakePresets, cmake/, Assets/, Installer/, UI/BlackSteel,
   PresetScreen, ModuleHelp.h, Tests/TestMain, TestSignals.h).
2. DSP и панель копируются из HPEQ почти дословно: меняются только namespace (`hpeq` → `hamlo`) и include настроек.
   Раскладка параметров — та же, что в HPEQ (`<X>Settings.h` с `slot::k...` теми же индексами), чтобы код читался как в HPEQ.
3. Parameters.h — из `E:\HPEQ\Source\Standalone\ModuleVariant.cpp` (`make<Name>()`), пресеты — из
   `E:\HPEQ\Source\Core\ModulePresets.cpp`, справка — из `E:\HPEQ\Source\UI\ModuleHelp.cpp`.
4. Процессор как модульный плагин HPEQ: фиксированная латентность F (максимум из `maximumLatencySamples` в ModuleVariant),
   dry выровнен по латентности слота, MIX с рампой 20 мс (точно на 0 и 1), ON-кроссфейд 20 мс.
5. Если элемент панели попадает под экран пресетов (слева сверху) — перенести его (пример: рычаг SPEED в HamloMag).
6. Тесты, pluginval 5–10 (+ validator на 10), Steinberg validator `-e` (537/537), установщик, `docs/reports/M0_EXTRACTION_REPORT.md`, коммит.

### Этап V2 — сделать конкурентным
1. **Исследование:** веб-поиск по эталонам (мануалы, обзоры SOS/MusicRadar/Attack, форумы Gearspace). Таблица
   «Reference → published behaviour used here» и список источников со ссылками в дизайн-доке. Владелец хочет «лучше
   аналогов» — найти, чего у лидеров нет для его жанров (пример: модель-сэмплер SP-1200/MPC60/S950 в сатураторе).
2. **Предложить владельцу набор функций** списком по силе эффекта, с рекомендацией; дождаться «да».
3. **Дизайн-док:** новые контролы (все по умолчанию выключены), таблица целей G1..Gn / R1..Rn с цифрами. Обязательные
   строки: «новое выключено = прежний выход бит-в-бит», «блоки бит-в-бит», «валидаторы».
4. **Лаборатория** (`Tests/LabMain.cpp`, цель `<Name>_Lab`): рендер через плагин с выравниванием по латентности, DFT-амплитуды
   (окно Ханна), BS.1770 LUFS, true peak 8x, загрузка клипов. Прогон «до» → `docs/reports/v2/before.md`.
5. **Код** новых стадий — отдельным классом вокруг ядра HPEQ (пример: `MagV2Processor` вокруг `SaturatorProcessor`):
   когда новое выключено — путь ровно старый (иначе не будет бит-в-бит).
6. **Прогон «после»**, разбор каждого провала: (а) ошибка теста? (б) ошибка дизайна? (в) честный предел? — и только потом
   правка. Записывать каждый шаг. Цикл до тех пор, пока оставшиеся провалы не станут честными пределами.
7. **Панель:** новые контролы — в нижнюю полосу (сцена растёт по высоте, 1180×820 → 940 и т.п.), стиль Black Steel,
   справка на каждый контрол (ModuleHelp.cpp), снимок `<Name>_Snapshot` и визуальная проверка PNG (ничего не перекрыто).
8. **Тесты** (`V2Tests.cpp`): выключено = старое бит-в-бит, каждое новое работает и конечно, миграция старого состояния,
   блоки бит-в-бит, DELTA/MIX/ON точно.
9. **200 жанровых пресетов** (раздел 6), калибровка и проверка на материале.
10. Версия +1 в `CMakeLists.txt`, README/THIRD-PARTY-NOTICES в `docs/release/`, pluginval 5–10, validator, установщик
    (`powershell -ExecutionPolicy Bypass -File Installer\Build-Installer.ps1 -SkipBuild -CompilerPath C:\DRUMENGINE\build\tools\InnoSetup\ISCC.exe`),
    `dist/` (setup.exe + .sha256, `<Name>-<ver>-win64-vst3.zip`, копия .vst3), отчёт `V2_REPORT.md`, коммит.
11. В ветку HPEQ: `cd E:\HPEQ-hamlo-plugins; git subtree pull --prefix=Plugins/<Name> E:/<Name> <branch> -m "..."`;
    пуш — по просьбе владельца.

## 5. Как принимаются решения (принципы, проверенные на этих модулях)

- **Новое — отдельными параметрами**, а не новыми пунктами старого choice: расширение choice сдвигает нормированные
  значения автоматизации. Исключение (8x в OVERSAMPLE) — только с записью в доке.
- **Каждый пресет-рецепт осмыслен:** у него назначение и строка-описание (note) на экране, которая говорит, что он
  делает (модель, атака/релиз и т.д.).
- **Жанр через физику, а не через случайные цифры:** релиз от темпа жанра (1/16 при 90 / 140 / 132 / 174 BPM), у быстрых
  жанров короче look-ahead / быстрее SPEED, у Boom Bap — плотнее тело и винтаж (SP-1200, ламповость), у Trap — 808,
  клик кика поверх 808, жёсткий вокал; Techno — склейка шины и «дыхание» на четверть; DnB — быстрые релизы, хлёсткий
  снейр, параллельная обработка брейков.
- **Отдельные удары** (кик/снейр/хэты/перкуссия) в лимитере — короткий релиз внутри удара (BB 30, Trap 22, Techno 20,
  DnB 15 мс), иначе лимитер просто приглушает весь удар.
- **Параллельная обработка** (MIX < 100 %) для smash/crush — чистый удар остаётся сверху.
- **Метрика должна мерить то, что задумано.** Каждый раз проверять, не обманывает ли метрика (см. раздел 7).

## 6. Жанровые пресеты (200 на плагин)

- 4 жанра × 50: Boom Bap, Trap, Techno, DnB. Группы и количество на жанр: Kick 6, Snare / Clap 6, Hats / Cymbals 5,
  Percussion 4, Drum Bus 7, 808 / Bass 5, Vocals 5, Keys / Piano 4, Samples / Melody 4, Master 4.
- Названия — из подстилей HPDG: BB Classic, Dusty, Jazzy, Gold, Underground, Lofi; Trap ATL, Dark, Cloud, Rage, Memphis,
  Luxury; Techno Peak, Hypnotic, Minimal, Detroit, Dub, Acid, Hard; DnB Modern, Roller, Liquid, Neuro, Jump-Up, Break.
- Рецепты пишутся вручную в `Tools/genre_presets.py` (таблица на жанр), генератор пишет `Source/Plugin/GenrePresets.inc`,
  который включается в `factoryPresets()` после старых пресетов. Поля пресета: genre, group, note, material, depth.
- **Калибровка** — главный регулятор «силы» подбирается бисекцией на материале группы (клипы, самые громкие 10–20 с,
  −18 dBFS RMS, пик не выше −3 dBFS; миксы −14), чтобы попасть в середину полосы глубины (Gentle / Medium / Heavy):
  - компрессор: THRESHOLD по среднему GR (1–3 / 3–6 / 6–12 дБ);
  - лимитер: LOUDNESS по «работе» = max(снижение крест-фактора, средний GR лимитера) (0.5–2 / 2–4 / 4–8 дБ);
  - транзиент-шейпер: не калибруется (V2 не зависит от уровня), проверяется направление контраста атака/тело;
  - сатуратор: DRIVE по доле насыщения N = y(x) − 2·y(x/2) относительно выхода (−36..−24 / −24..−14 / −14..−4 дБ).
- **Проверка** (`<Name>_PresetLab check`) → `docs/reports/presets/genre_presets_check.md`: в полосе, пик в норме,
  изменение уровня в пределах, уникальность **внутри группы** (одинаковые значения в одной группе у разных жанров —
  ошибка рецепта), конечность. Цель — 200 / 200; провалы чинятся рецептами (и раскрываются), не подгонкой полос.
- Пресеты без genre — «Factory» (пресеты HPEQ и прежние) — не меняются.

## 7. Найденные ловушки (уже стоили времени — не повторять)

- **Пики материала:** при −18 dBFS RMS хэты и перкуссия пикуют выше 0 dBFS → держать пик клипа ≤ −3 dBFS.
- **Крест-фактор и «защита пиков»:** режимы, держащие пик (UDARNIK, PROTECT), обманывают крест-фактор — мерить контраст
  атака/тело по ударам (0–10 мс против 25–100 мс), как `HamloUdarnik_Lab`.
- **Ограниченные гармоники:** у HamloLaw гармоники ограничены сверху — «больше драйва + вернуть уровень» работает
  наоборот. Нелинейную часть мерить через N = y(x) − 2·y(x/2), а не y − x (линейные фильтры модели забивают разницу).
- **Плотный луп** почти не даёт контраста атака/тело — для таких целей нужны чистые синтетические удары (лупу — в отчёт).
- **Стартовый фейд блока цвета** из сухого сигнала, который потом толкается на LOUDNESS, бил в потолок (RedWall) — включённая
  с начала стадия стартует сразу полностью.
- **DAC-образ ≠ алиасинг:** для тона ниже Найквиста устройства компонента «rate − f» — образ ЦАП, а не алиас входа.
- **LUFS с гейтом:** сравнение «вся мощность» и интегральной громкости расходится; сопоставлять с гейтом.
- **Совпадения рецептов** между жанрами у лимитера (мало параметров) — разводить по физике жанра (look-ahead, темп).
- **Инструменты Windows:** heredoc в bash ломает `\t`/`\n` внутри Python-строк — писать скрипты в файлы и запускать
  `python -I файл.py`. pluginval — GUI-приложение: запускать `Start-Process -Wait -PassThru -WindowStyle Hidden`, по одному уровню.
- **VST3 в хосте:** ID параметров — хеши; сопоставлять по имени и порядку вхождения (два параметра «Release» в RedWall).
- **Долгие прогоны** (калибровка 200 пресетов — до часа) — запускать в фоне, не опрашивать в цикле, потом проверить
  весь вывод; если процесс прервался — продолжить с недостающих (у `calibrate` есть фильтр по именам: третий аргумент
  `"Name1;Name2"`).

## 8. Команды

```
cmake -S E:\Hamlo<Name> -B E:\Hamlo<Name>\build -G "Visual Studio 18 2026" -A x64 -DHAMLO<NAME>_JUCE_DIR=E:/HPEQ/build/_deps/juce-src
cmake --build E:\Hamlo<Name>\build --config Release -- -m
E:\Hamlo<Name>\build\Release\Hamlo<Name>_Tests.exe
E:\Hamlo<Name>\build\Release\Hamlo<Name>_Lab.exe <material dir> [...] docs\reports\v2\after.md "label"
E:\Hamlo<Name>\build\Release\Hamlo<Name>_PresetLab.exe calibrate <material dir> > Tools\genre_presets_cal.tsv
python -I Tools\genre_presets.py Tools\genre_presets_cal.tsv
E:\Hamlo<Name>\build\Release\Hamlo<Name>_PresetLab.exe check <material dir> docs\reports\presets\genre_presets_check.md
E:\Hamlo<Name>\build\Release\Hamlo<Name>_Snapshot.exe panel.png [program]
```
VST3: `build\Hamlo<Name>_artefacts\Release\VST3\Hamlo<Name>.vst3`.

## 9. Текущее состояние — HamloMag 0.2.1 (2026-10-29)

Обе ранее проваленные цели выполнены без изменения лаборатории и порогов: G2 8x **−105.6 дБ** при цели −90;
G12 MATCH **0.49 LU** при цели 0.5. G13 ±0.08 дБ при допуске ±0.3. Лаборатория **15/15**.
8x TUBE использует ADAA первого порядка и усиленные FIR; MATCH — прежнее усреднение плюс обратную связь
по остаточной ошибке громкости. Подробности и неудачные эксперименты: `docs/reports/v2/TARGETS_FIX_REPORT.md`.

Тесты **711/711**, включая блоки TAPE и TUBE 8x; G1 **18/18 бит-в-бит**. Новая фиксированная латентность
**395 сэмплов при 48 кГц**. Все **200/200** пресетов повторно проверены без изменения рецептов и DRIVE.
pluginval 5–10 и Steinberg 537/537 пройдены. Установщик 0.2.1, ZIP, SHA-256 и VST3: `E:\HamloMag\dist`.
Отчёт 0.2.0 `V2_REPORT.md` сохранён как история; его два провала исправлены в 0.2.1.
Пуш только по просьбе владельца. Исходники HPEQ и старые Factory-пресеты не менялись.

Дальше по плану владельца (после HamloMag): HamloVerb, HamloEcho, затем HamloZastava, HamloShirota — тем же порядком
(M0 → эталоны и цели → замеры → код → 200 пресетов → валидаторы → отчёт).

### M0 остальных модулей (сделано 2026-10-29)

`E:\HamloEcho` (дилей, HmEc), `E:\HamloVerb` (реверб, HmVb), `E:\HamloZastava` (гейт, HmZa), `E:\HamloShirota`
(стерео, HmSh), `E:\HamloFader` (гейн-утилита, HmFd). Устроены иначе, чем первые четыре: `Source/` — это **весь стек
модульного плагина HPEQ без изменений** (исходники `HPEQ_ModuleShared` из `E:\HPEQ\CMakeLists.txt` и их заголовки,
namespace `hpeq`), собранный с `HPEQ_MODULE_KIND=<n>`; сверху добавлен только экран пресетов (`Source/UI/PresetScreen.*`,
namespace `hpeq::ui`) в `Source/Standalone/ModulePluginEditor.*`. HamloFader: у HPEQ нет модульного VST3 для слота Gain —
в копию добавлены `ModuleKind::Fader` (kind 8) и `makeFader()` с диапазонами из `LayerSnapshot.cpp`.
Генератор: `make_module_repo.py` (+ `make_fader.py`) — скрипты лежали в рабочей папке прошлого агента; повторять не нужно.
Тесты: процессор модуля HPEQ огромный (LayerEngine) — в тестах создавать **в куче** (`std::make_unique`), на стеке два
экземпляра переполняют стек (0xC00000FD).

Первый шаг V2 для каждого из них — **сузить `Source/`** до своего модуля (как HamloMag: свой `<X>Settings.h` с HPEQ-индексами,
свой процессор без LayerEngine, своя `Parameters.h`), доказать бит-в-бит против текущей M0-сборки, и только потом эталоны и цели.

### HamloRevolution — дизайн готов: `E:\HamloRevolution\docs\REVOLUTION_V2.md` и `docs\HPDG_LINK.md`

Владелец (2026-11-02): не «эффект-скринсейвер», а ритмический мульти-эффект-секвенсор (ориентиры ShaperBox,
Looperator, Effectrix — идеи, не копия). Нынешняя страница = режим ADVANCED; новый режим SIMPLE (GENRE, INTENT, AMOUNT,
VARIATION, GROOVE, FILL, TARGET) и кнопка CONNECT TO HPDG (HPDG отдаёт темп, жанр, грув и паттерн через общий
файл-слот с seqlock). Этапы R0 .. R6 — по одному на чат; цели V1 .. V14 зафиксированы до кода. Изменения в HPDG
(`C:\DRUMENGINE`, публикатор ссылки) — отдельный коммит там и только с согласия владельца.

#### R0 (M0) — техническая часть

У Revolution нет модульного VST3, и одной правкой его не добавить: панель (`UI/HamloRevolutionPanel.*`) кроме ручек
редактирует паттерн, «feel» и seed (`onPatternChange`, `onUpgrade`, `readStatus` — см. `E:\HPEQ\Source\UI\NodeInspector.cpp`,
`buildRevolutionPage`). HPEQ хранит их как именованные параметры слота (`revolution::writePattern / readPattern / writeFeel`,
`revSeed`, `mode` = 1) и переводит в `FxSlotParams` в `DSP/LayerSnapshot.cpp` (ветка MonstaFx: kRevMode .. kRevSmartJoin,
паттерны упакованы по 4 float, `revolution::packQuad`). План: репозиторий по образцу HamloFader (ModuleKind::Revolution,
код HmRv), в процессоре — `juce::NamedValueSet` с параметрами Revolution, который пишется в состояние; ручки/переключатели —
APVTS; `onPatternChange` пишет в этот набор; при сборке слота — перенос из LayerSnapshot.cpp; transport (BPM, позиция) —
уже есть в `ModulePluginProcessor::currentTransport()`; статус панели — `FxNodeProcessor::getRevolutionStep / Feel / Wave`.
Проверка: тот же паттерн и темп → тот же выход, что у слота Revolution в HPEQ (рендер HPEQ-проекта с одним слотом). Известное, не сделанное: в RedWall DRIVE
насыщает относительно LIMIT, при сильном DRIVE громкие места упираются в LIMIT/k (−9 дБ при 60 %) — кандидат на доработку,
если владелец попросит.

## 10. Готово, когда

- [ ] цели в дизайн-доке записаны до кода; «до» и «после» одним инструментом;
- [ ] новое выключено = старый выход бит-в-бит; старые состояния грузятся в старом режиме;
- [ ] юнит-тесты зелёные; блоки бит-в-бит; латентность фиксирована;
- [ ] 200 пресетов: 200 / 200 в проверке, уникальны в группе, у каждого note;
- [ ] экран пресетов слева сверху, ничего не перекрыто (снимок просмотрен);
- [ ] pluginval 5–10 и Steinberg validator 537 / 537;
- [ ] отчёт с цифрами, невыполненное — честно, все изменения методики раскрыты;
- [ ] версия, README, установщик, dist; коммит; владельцу — короткий отчёт по-русски с путями к файлам.
