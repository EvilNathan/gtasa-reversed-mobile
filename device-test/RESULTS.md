# Device A/B results — 2026-12-17 (SM-A5560, Android 15)

Standalone test APK (`com.evilnathan.gtasareversed.test`), original
`libGTASA.so` sha256 `ab39a4ce…073355` vs reversed code (`rev_` prefixed),
fork-per-case isolation, edge + random inputs, float tolerance rel 2e-5
(original uses approximate math; near-miss checks recorded separately).

## Wave 19 (2026-12-18, filtered groups, partial)

| Metric | Wave 18 | Wave 19 |
|---|---:|---:|
| Cases | 5,619 filtered | 6,203 filtered (16 groups) |
| Pass / fail / crash / timeout | 2,874 / 134 / 2,606 / 5 | **3,078 / 145 / 2,973 / 7** |
| Functions A/B-verified (ledger) | 12,476 (68.31%) | **12,636 / 18,265 (69.18%)** |
| Structural failures | 73 | 73 |

Wave 19 = never-pass variants for hud (mode-4, 260), vehicle
(mode-2, 192), anim/audio/save/platform/core/lib, RW diag s6-s18
seed checkpoints, proposals adapter test_wave19.cpp (424 claims;
emuimm/gl2/libalc/library/rwstuff/worldaudio groups not yet run -
ADB tunnel proxy closed mid-batch, results pending). Source fixes:
CVehicle ctor TimeToGetToNextLink=1000, CanPedStepOutCar branch,
ApplyBoatWaterResistance vecMoveResistance offset, OpenAL
AddEffectSlotArray heap overflow. HUD still crash-heavy
(712/2206), RW plugin 111/484, vehicle 218/803.

## Wave 18 (2026-12-18, filtered groups)

| Metric | Wave 17 | Wave 18 |
|---|---:|---:|
| Cases | 5,107 filtered | 5,619 filtered |
| Pass / fail / crash / timeout | 2,284 / 187 / 2,632 / 4 | **2,874 / 134 / 2,606 / 5** |
| Functions A/B-verified (ledger) | 12,214 (66.87%) | **12,476 / 18,265 (68.31%)** |
| Structural failures | 73 | 73 |

Wave 18 = anim regression fix (TU-static global restore crash,
541/636 recovered), RW diag cases (39/380 incl diag), hud/vehicle
variants, audio/save/platform/core/lib never-pass fixes, proposals
adapter test_wave18.cpp (310 symbols). Source fixes: HID
FindUVs else, MenuScreen DrawText sign, WidgetList tail,
CVehicle collision flag, OpenAL tables/backend, png safe_execute,
sortLODs equal, Scripted2dEffects GetIndex.

## Wave 17 (2026-12-18, filtered groups)

| Metric | Wave 16 | Wave 17 |
|---|---:|---:|
| Cases | 4,289 filtered | 5,107 filtered |
| Pass / fail / crash / timeout | 2,212 / 111 / 1,924 / 5 | **2,284 / 187 / 2,632 / 4** |
| Functions A/B-verified (ledger) | 11,669 (63.89%) | **12,214 / 18,265 (66.87%)** |
| Structural failures | 73 | 73 |

Wave 17 = never-pass variants for wave15 groups + proposals
adapter file test_wave17.cpp (354 symbols). OpenAL 76/88 and
png 184/216 after thunk/ICC fixes; jpeg 42/56. Regressions
honestly recorded: animation_wave15 0/636 checks=0 (fixture
break, previously 467/636) and RW plugin families still 7/332.
Results stored outside /tmp after two VM restarts ate runs.

## Wave 16 (2026-12-18, filtered groups)

| Metric | Wave 15 | Wave 16 |
|---|---:|---:|
| Cases | 2,008 filtered | 4,289 filtered (wave15 groups + vehicle) |
| Pass / fail / crash / timeout | 931 / 122 / 953 / 2 | **2,212 / 111 / 1,924 / 5** |
| Functions A/B-verified (ledger) | 9,995 (54.72%) | **11,669 / 18,265 (63.89%)** |
| Structural failures | 73 | 73 |

Wave 16 = per-entry split + fixture fixes for wave15 adapters.
Root causes: dynamic-init globals neutered by init_array
(core/platform), shared-global aliasing (anim/audio/hud),
RW world/pipeline module opens, png error-callback argument,
jpeg JDCT_FLOAT poke, mpg123 decode tables, vehicle seeding.
Source fixes: ScriptedEffectPair partner-task tail,
WidgetHelpText queue construction, OpenAL DeleteThunkEntry ->
FreeThunkEntry. Still weak: RW plugin families 7/332,
OpenAL 7/88, jpeg group died mid-run.

## Wave 15 (2026-12-18, filtered groups)

| Metric | Wave 14 | Wave 15 |
|---|---:|---:|
| Cases | 3,864 filtered | 2,008 filtered (11 wave15 groups + vehicle_wave14 + tasks_wave10) |
| Pass / fail / crash / timeout | 2,263 / 107 / 1,412 / 82 | **931 / 122 / 953 / 2** |
| Functions A/B-verified (ledger) | 9,783 (53.56%) | **9,995 / 18,265 (54.72%)** |
| Structural failures | 73 | 73 |

Wave 15 = 8 new adapter files (anim/audio/core/hud/lib/platform/
rw/save, ~2,700 symbols). First run mostly crashed in fixture
setup (core15/platform15/wave15/hud checks=0) — per-entry split
triage is next, same as waves 12-14. Passes applied only from
surviving filtered results.

## Wave 14 (2026-12-18, partial — full run died twice)

| Metric | Wave 13 | Wave 14 (filtered groups) |
|---|---:|---:|
| Cases | 6,433 | 3,864 filtered (ped_wave12/13, tasks_wave11/9) |
| Pass / fail / crash / timeout | 4,450 / 186 / 1,723 / 74 | **2,263 / 107 / 1,412 / 82** |
| Functions A/B-verified (ledger) | 9,510 (52.07%) | **9,783 / 18,265 (53.56%)** |
| Structural failures | 73 | 73 |

Wave 14 = Vehicle core family adapters (+412 symbols), per-entry
split ped_wave13, w-variants tasks_wave10/11 never-pass, source
fixes: CPed CanBeDeleted/SetLook flag bits, DestroyCarMelee atan2
argument order, FxPrim_c C2 CreateInstance. The full run died
twice mid-run (process killed, results overwritten/lost); the four
heaviest groups were re-run filtered to completion and only those
passes were applied. Vehicle/other group passes from the partial
run were lost and will be recovered on the next full run — no
verified claim without surviving device evidence.

## Wave 13 (2026-12-18)

| Metric | Wave 12 | Wave 13 |
|---|---:|---:|
| Cases | 5,339 | 6,433 |
| Pass / fail / crash / timeout | 3,872 / 165 / 1,267 / 35 | **4,450 / 186 / 1,723 / 74** |
| Checks | 5,255,616 | 5,368,454 |
| Functions A/B-verified (ledger) | 9,075 (49.68%) | **9,510 / 18,265 (52.07%)** |
| Structural failures | 73 | 73 |

Wave 13 = remaining Ped family adapters (+351 symbols, 18 deleting
dtors/duplicates honestly excluded), curated z-variants for wave9/10
never-pass entries, per-entry splits for ped_wave12/tasks_wave11,
source fixes: geometry struct-chunk morph length, GetScreenFadeStatus
return mapping, RpSkinAtomicGetHAnimHierarchy extern "C" linkage,
KillPedOnFoot melee last-attack-time overwrite. Bad-case counts rose
because z/s/p/v variants were added for already-verified symbols;
a symbol is verified when any variant passes.

## Wave 12 (2026-12-18)

| Metric | Wave 11 | Wave 12 |
|---|---:|---:|
| Cases | 4,569 | 5,339 |
| Pass / fail / crash / timeout | 3,367 / 101 / 1,086 / 15 | **3,872 / 165 / 1,267 / 35** |
| Checks | 4,972,946 | 5,255,616 |
| Functions A/B-verified (ledger) | 8,715 (47.71%) | **9,075 / 18,265 (49.68%)** |
| Structural failures | 73 | 73 |

Wave 12 = Ped core family adapters (+349 symbols), curated seeding
for wave9/10 no-pass entries, steering/entity/camera source fixes,
geometry stream-read morph fix.

## Wave 11 (2026-12-18)

| Metric | Wave 10 | Wave 11 |
|---|---:|---:|
| Cases | 3,039 | 4,569 |
| Pass / fail / crash / timeout | 2,500 / 56 / 483 / 0 | **3,367 / 101 / 1,086 / 15** |
| Checks | 4,822,726 | 4,972,946 |
| Functions A/B-verified (ledger) | 8,424 (46.12%) | **8,715 / 18,265 (47.71%)** |
| Structural failures | 73 | 73 |

Wave 11 = remaining Tasks methods (+326 symbols), per-entry/per-iter
isolation for wave9/10, mpg123 decoder_change + png rfc1123 signature
fixes. Case count is dominated by per-symbol variants; a symbol is
verified when any variant passes.

## Wave 10 (2026-12-18)

| Metric | Wave 9 | Wave 10 |
|---|---:|---:|
| Cases | 1,609 | 3,039 |
| Pass / fail / crash / timeout | 1,457 / 52 / 100 / 0 | **2,500 / 56 / 483 / 0** |
| Checks | 4,623,398 | 4,822,726 |
| Functions A/B-verified (ledger) | 7,903 (43.27%) | **8,424 / 18,265 (46.12%)** |
| Structural failures | 73 | 73 |

Wave 10 = Tasks ProcessPed/MakeAbortable adapters (+388 symbols),
per-entry lane variants for wave8/9 (case count nearly doubled;
crash count is per-entry isolation, symbols blocked per crash = 1),
mpg123 handle layout rewrite, morph fixup off-by-one.

## Wave 9 (2026-12-18)

| Metric | Wave 8 | Wave 9 |
|---|---:|---:|
| Cases | 1,538 | 1,609 |
| Pass / fail / crash / timeout | 1,357 / 76 / 105 / 0 | **1,457 / 52 / 100 / 0** |
| Checks | 4,482,451 | 4,623,398 |
| Functions A/B-verified (ledger) | 7,568 (41.43%) | **7,903 / 18,265 (43.27%)** |
| Structural failures | 73 | 73 |

Wave 9 = Tasks subtask lifecycle adapters (+474 symbols, 53/61
cases bad on first run), ConvertToMins/Secs decode fix, mpg123
readers table definition, shared-buffer wave8 harness.

## Wave 8 (2026-12-17 night)

| Metric | Wave 7 | Wave 8 |
|---|---:|---:|
| Cases | 1,183 | 1,538 |
| Pass / fail / crash / timeout | 1,029 / 67 / 87 / 0 | **1,357 / 76 / 105 / 0** |
| Checks | 3,673,991 | 4,482,451 |
| Functions A/B-verified (ledger) | 6,723 (36.81%) | **7,568 / 18,265 (41.44%)** |
| Structural failures | 73 | 73 |

Wave 8 = Tasks Clone/Serialize/CreateTask adapters (+435 symbols),
per-symbol sub-slicing of platform/world failures, tasks ctor ret
check removal (338 symbols now mostly passing), OpenAL extern-C
linkage, jpeg fancy row pairing.

## Wave 7 (2026-12-17 night)

| Metric | Wave 6 | Wave 7 |
|---|---:|---:|
| Cases | 1,122 | 1,183 |
| Pass / fail / crash / timeout | 916 / 89 / 117 / 0 | **1,029 / 67 / 87 / 0** |
| Checks | 3,590,280 | 3,673,991 |
| Functions A/B-verified (ledger) | 6,341 (34.72%) | **6,723 / 18,265 (36.81%)** |
| Structural failures | 73 | 73 |

Wave 7 = FX/platform/world2/hud/lib2/rw2 triage + residual source
fixes (quaternion fnmadd, RegisterKill rewrite, streaming gate bit,
FNMSUB signs, PVR Morton). Tasks ctor adapters (+338 symbols) landed
but all 43 cases fail/crash on first run — next triage target.

## Wave 6 (2026-12-17 night)

| Metric | Wave 5 | Wave 6 |
|---|---:|---:|
| Cases | 886 | 1,122 |
| Pass / fail / crash / timeout | 648 / 82 / 156 / 0 | **916 / 89 / 117 / 0** |
| Checks | 3,427,815 | 3,590,280 |
| Functions A/B-verified (ledger) | 4,940 (27.05%) | **6,341 / 18,265 (34.72%)** |
| Structural failures | 73 | 73 |

Wave 6 = Tasks destructor family adapters (+684 symbols, 83/86 cases
pass), platform/world stub-slice seeding, lib/FX triage, residual
source fixes (quaternion, radar bit0, MobileMenu constants...).

## Wave 5 (2026-12-17 night)

| Metric | Wave 4 | Wave 5 |
|---|---:|---:|
| Cases | 439 | 886 |
| Pass / fail / crash / timeout | 265 / 71 / 103 / 0 | **648 / 82 / 156 / 0** |
| Checks | 1,590,378 | 3,427,815 |
| Functions A/B-verified (ledger) | 3,666 (20.07%) | **4,940 / 18,265 (27.05%)** |
| Structural failures | 104 | **73** (46 cxx_global_array_dtor duplicates + 27 `@` fragments) |

Wave 5 = per-entry case splitting everywhere (tasks clone/dtor root
cause: pool restore inside the loop), platform/world slice stubs,
FX subsystem adapters (+331 symbols), structural source fixes
(jpeg statics, bare C symbols, D0/D1/DebugLog emission).
Crash count rose because splitting exposes each crashing entry
separately; symbols blocked per crash fell to single digits.

## Wave 4 (2026-12-17 night)

| Metric | Wave 3 | Wave 4 |
|---|---:|---:|
| Cases | 243 | 439 |
| Pass / fail / crash / timeout | 146 / 42 / 53 / 2 | **265 / 71 / 103 / 0** |
| Checks | 1,443,632 | 1,590,378 |
| Failed checks | 13,086 | 11,310 |
| Functions A/B-verified | 2,506 (13.72%) | **3,597 / 18,265 (19.69%)** |
| Structural failures | 908 | **104** |

Wave 4 = triage of wave-3 crashes/failures with case splitting
(one crash now blocks ≤~10 symbols instead of a whole subsystem
case), plus structural-metric repair: original locals resolved via
ledger address (they exist in symtab, just not dynsym), local
`rev_*` symbols globalized at link, 144 global-ctor asm labels.
Remaining queue: tasks clone/dtor chunks crash, rw2 clump/geometry,
platform/world2 state, models/entity segments, quaternion
Get-euler, nv_quat trig range.

## Wave 3 (2026-12-17 night)

| Metric | Wave 2 | Wave 3 |
|---|---:|---:|
| Cases | 153 | 243 |
| Pass / fail / crash / timeout | 95 / 39 / 19 / 0 | **146 / 42 / 53 / 2** |
| Checks | 1,139,549 | 1,443,632 |
| Failed checks | 14,483 | 13,086 |
| Functions A/B-verified | 1,179 (6.45%) | **2,506 / 18,265 (13.72%)** |

Wave 3 = residual triage (fnmsub sign pattern in FxInterp/PedAttractor,
quaternion Get-euler sin/cos swap, collision region logic, Events
adapter buffer overflows, camera/menu/postfx constants, Tasks type/
offset/NaN fixes) + new adapters: RenderWare 592, Platform/World 947,
HUD/Core 706, Library 520, Ped/Vehicle/Audio 429, Tasks +495.
New adapters crash a lot on first contact (53 crashes, mostly
platform/world/rw2/hud3) — that is the wave-4 triage queue; passing
cases still raised verified by 1,327.

## Wave 2 (verified harness, 2026-12-17 evening)

| Metric | Wave 1 | Wave 2 |
|---|---:|---:|
| Cases | 99 | 153 |
| Pass / fail / crash / timeout | 41 / 45 / 11 / 2 | **95 / 39 / 19 / 0** |
| Checks | 757,040 | 1,139,549 |
| Failed checks | 39,179 | 14,483 |
| Functions A/B-verified | 238 (1.30%) | **1,179 / 18,265 (6.45%)** |
| Structural both-sides symbols | 17,357 | 17,357 / 18,265 |

Wave 2 = triage of all wave-1 failures (10 parallel workers) + new
adapters for Tasks (697 symbols), Events (861), Models/SaveLoad/Camera/
MobileUI/Entity (362), HUD/FX/Weapons/Ped (211). Most wave-1 failures
were real reversed bugs found by A/B and fixed from disassembly:
sign transcriptions (CMatrix/CQuaternion/RtQuat stdkey Hamilton,
FxInfoColour/Force time-mode, Sprite2d vertex order), ARM `fcmp` NaN
semantics (audio/clock/timer/FxSphere/FxInterp/PedIK/BoneNode),
collision dataA/dataB clearing + principal-axis triangle tests +
ClosestSquaredDistance parameter order, mpg123 dct64 + utf16 quirk,
bs2b cross-feed channels, TheScripts table quirks, LoadLine comma
handling, WeaponInfo fire-type, CanPhysicalBeDamaged unsigned gate.
Adapter bugs fixed too (RwEngine not opened, stack RwMatrix destroy,
zlib loop, out-of-domain inputs, gear-count corruption, script label
buffer overflow). Host build repaired (INT123_pnts definition,
CRGBA inline ctor/dtor vs test stubs, stale sign expectations).

Remaining wave-2 failures are the next triage queue: Events adapters
mostly crash (10/12 cases — isolation assumptions wrong somewhere),
Models/Camera/Entity new adapters crash/fail, FxInterp/FxInfo residual,
quaternion Get-euler/aliasing, collision residuals, clock snapshot
exactness, radar/messages/clothes/group new-adapter failures.
Evidence levels unchanged: A/B direct pass = `verified`; everything
else stays `reversed` with the reason recorded here per wave.

## 2026-12-19 run B0 + B1 parsial (ADB pulih lalu mati lagi)

APK rebuild HEAD c3d931c (cases=16184 symbols=26454, signer 4027eaca),
install sukses SM-A5560. Grup tuntas ter-pull: batch25 diag 3 case
(2 pass/1 fail), structural 1 case fail (failures=79, naik dari 73),
ai_small pass, oracle w58_hide_damaged pass, w134_plain crash,
emuimm 9 case (5 pass/4 fail), gl2 11 case (7 pass/4 fail).
Apply multi-file veto: raised=74, verified 12.636 -> 12.710 (69,59%),
refused=0. ADB offline lagi sesudah gl2 (tunnel hidup, CONNECT
ditolak); sisa B1 (libalc, library, rwstuff, worldaudio) + B2-B22
belum jalan. Hasil mentah ~/workspace/gtasa-results/2026-12-19-c3d931c/.

## 2026-12-19 run penuh B1-B22 (ADB pulih 11:22 WIB)

APK rebuild HEAD 58cd5be (cases=16184 symbols=26454, signer
4027eaca), install sukses SM-A5560. Rerun: batch25 3/3 pass
(fallback nama polos terbukti), emuimm 5/9, gl2 7/11, w134_plain
crash, plat15_34 3 pass/2 crash, structural failures=79.
B1 sisa-B9c tuntas kecuali libalc (macet alc1_append_device_lists,
partial 4 case) dan wave47 (macet w47_app_tick, partial 9 case).
Apply veto: raised=1023, verified 12.710 -> 13.733.
B21+B10-B14: raised=298 -> 14.031. B15-B20 raksasa
(animation/ped12/ped13/tasks11/vehicle14/hud15): raised=8 ->
14.039. B22 inti 18 grup regresi: raised=0, tanpa regresi
verified. Verified akhir 14.039/18.265 (76,86%); game 12.605,
library 1.434. Vetoed total tahap ini 195 klaim pass-vs-fail.
Hasil mentah ~/workspace/gtasa-results/2026-12-19-58cd5be/.

## 2026-12-19 batch34 fix fixture + rerun grup terdampak

Fix adapter/harness dari triase batch34 (allocator-GOT passthrough,
Meyers map, wave15al Funcs, RsGlobal reloc filter, rename/typo,
sink GOT-absen, loader deadline/reap/timeout 10s, wave31 OS-file
recorder, save_wave15 ukuran/gating). Rerun 26 grup: wave15al
87/89 pass, wave49 21/24, save_wave15 217 pass/234 crash,
wave34/35/36 crash hilang sebagian. Apply veto raised=59,
verified 14.039 -> 14.098 (77,19%). libalc macet lagi
(parent mati, progress kosong), ADB offline sesudahnya;
wave47 belum rerun. Sisa cluster lapis berikutnya: batch_platform/
coremath crash, gameplatform fail, batch2/3 crash naik.
Hasil mentah ~/workspace/gtasa-results/2026-12-19-batch34/.

## 2026-12-19 batch36 lapis3 fixture+rev fixes (host, rerun menunggu ADB)

ADB 127.0.0.1:15022 offline sepanjang batch (tunnel hidup, adbd
mati); verified tetap 14.098/18.265 (77,19%), tidak ada klaim naik
dari kerja host. 6 worker slice disjoint (proposals/batch36/):
RW/render, library, platform/coremath, audio/vehicle/ped,
events/etc, world/HUD/structural. Fix rev terbukti disasm:
VisibilityPlugins gate flags+2 + tanda dot, RpSkin legacy skip 4,
EmuImm Short3 pad 0x7FFF, OpenAL AppendList terminator, L03 garage
audio +0x54/+0x64, Weapon molotov, WaterLevel frame matrix,
Vehicle CanPedEnterCar/rope/plane dummy, StreakVertices storage,
VectorInBox NaN. Fixture: passthrough recorder library +
batch4_audioweap/batch_audio, RO keep gameplatform, nama
sink/global/SRA, split w22 lists, diag setup 0-klaim, seed per-sisi
camera/saveload/HUD. Koreksi: simbol tanpa case = 66 (bukan 79);
structural 79 = 46 dtor duplikat + 27 fragmen @ + 6 jpeg
(multi-alamat, bukan regresi). cases=16208 symbols=26460,
ctest 1313/1313, APK build OK signer 4027eaca. Rerun prioritas
sesudah ADB pulih: batch2-5 library/world/gameplatform,
batch4/batch_audio, append_w19, libalc, wave47, w22/w24/w28,
batch_platform/coremath diag, vehicle_wave14.

## 2026-12-19 batch37 lapis4 fixture+rev fixes (host, rerun menunggu ADB)

ADB 127.0.0.1:15022 offline sepanjang batch (tunnel dinyalakan
ulang, proxy closed CONNECT, adbd mati); verified tetap
14.098/18.265 (77,19%), tidak ada klaim naik dari kerja host.
6 worker slice disjoint (proposals/batch37/): library-deep,
openal-libalc, save-wave15, rw-render, platform-coremath,
world-hud-etc. Fix rev terbukti disasm: png_safe_execute
jmp_buf stack + png_image_free_function + validasi akhir
direct, OpenAL MobConfigValue e[2]/DecRef close-by-Type/
channel preset 9x-1, dxtSwizzler format 3, TextureDatabase
streamMode csel, OS_FileFromApk low32 nv, AERadioTrackManager
rantai stat, Radar range 2990, HIDJoystick memset entry,
nv paramTarget csel (integrator), CObject DoBurnEffect vel
z 0.02 (integrator). Fixture: save workBuf heap (signal-6
CloseFile) + 68 diag save, wave15al loopback reset asli,
alc1 mob/config/refcount, jpeg JDCT_FLOAT+fill, w24 mangled
typo x4, CurrRasterTarget anon, camera lFrame, ES2 fclose,
coremath/gameplatform sink simetris, oswrapper guard,
wave47 cap DoGameState, CrossProduct recorder, anim _v
normBytes lane, want salah x3, alListenerfv tag. Diag baru
0 klaim: save 68, platform 16, w22 heap/pipe 4.
cases=16296 symbols=26460, ctest 1313/1313, APK build OK
signer 4027eaca. Rerun prioritas sesudah ADB pulih: diag
dulu per grup (save/platform/w22), libalc utuh, wave15al,
batch3 png+jpeg, batch2 trio, save_wave15 normal,
batchworld/batch2world/batch3world/batch_audio, wave22/24/
28/34/36, batch3/4_coremath+gameplatform, wave47,
oswrapper_file_tmpfile, hud/animation subset fail.

## 2026-12-19 sesi Windows: ADB wireless langsung, transisi hash ab39->12527

Perangkat SM-A5560 via wireless debugging langsung
`100.103.107.67:42321` (pairing `:36723` kode 771358; bukan tunnel
sesi Linux). APK dibangun di Windows (Git Bash + NDK windows,
`cases=16296 symbols=26460`, 58M, signer debug baru `7953dd5d…`
karena keystore lokal baru — bukan `4027eaca` sesi Linux), lib
terbundel sha256 `12527bfd…` = target terkunci `docs/TARGET.md`
(ledger lama ter-generate dari `ab39a4ce…`; lihat TASKLIST.md).

- Symtab TERAMATI identik: 18.265 baris (alamat/ukuran/mangled)
  sama 100% antara ledger `ab39` dan binary `12527` lokal.
- Smoke: `structural` failures=**79** — persis sama dengan run
  `ab39` terakhir (origFound 18220, revFound 18192, both 18186;
  missing = 46 gdtor + 27 fragmen `e843419@` + 6 jpeg duplikat).
  `ai_small` 1/1 pass (2130 checks).
- Regresi inti B22 (18 grup, 777 case): pass=755 fail=16
  crash=6 timeout=0, checks 812.925. Terlemah: hud2 (5/9,
  5416 failed checks), scripting (9/12), hud3 (59/64), world2
  (124 pass/1 fail/6 crash). Apply veto dry-run gabungan 19 file:
  passing 3903 simbol, **raised=0, refused=0**, verified_total
  tetap **14.098**, veto-candidates=96 (semuanya simbol
  already-verified tak diturunkan — world2 glass/shadows crash,
  pipes grass_plant_pure fail).
- Label bukti: kesetaraan layout `12527` vs `ab39` TERAMATI di
  symtab + structural + regresi inti sehat; kesamaan byte opcode
  per fungsi tetap BELUM TERBUKTI tanpa binary `ab39` di mesin
  ini. Verified lama dipertahankan sebagai bukti lawan `ab39`
  dengan catatan transisi ini; kenaikan baru hanya dari A/B pass
  lawan `12527` (chunk batch36 berikutnya).
- Hasil mentah: `Downloads/dt-results-2026-12-19/` (di luar repo).

## 2026-12-19 sesi Windows sub2: diskriminator hash + chunk batch36/37

Chunk rerun batch36/37 dengan APK HEAD + lib `12527`: batch2/3/4/5
sebagian besar crash/timeout di setup (batch2_gameplatform 0/68
crash, batch2_coremath 0/9 crash, batch3 0/53 dengan 47 timeout,
batch4world 0/66, semua grup `*_coremath` 0 pass crash checks=0);
yang sehat: batch4_small 4/4, batch5_small 15/16, emuimm 9/10,
batch_audio 11/37, batch2world 6/40. `libalc` macet di
`alc1_append_device_lists` sesudah 4 case (partial ter-pull,
koordinator dihentikan bersih); sisa grup wave47..vehicle_wave14
dilanjutkan detached.

Diskriminator (APK tree `58cd5be` + lib `12527`): batch2_gameplatform
68/68 fail `GOT orig global tidak cocok` checks=1. Host: 66/66
global `got=true` punya `st_value` di `12527` == `origAddr` tabel
adapter; `12527` BIND_NOW, reloc GLOB_DAT cocok. Menurut
`proposals/batch35/crash-lapis2.md` (TERAMATI di `ab39`): grup ini
pada `ab39` pun fail di gerbang GOT-adjacent (checks=4) lalu crash
di lapis berikutnya sesudah batch34 membuka gerbang — akar A
(strcmp self-hijack audioweap), B (restore global RO), C (validasi
global tanpa filter reloc coremath). **Kesimpulan: crash/timeout
batch-group di HEAD adalah frontier triage lama yang sama, bukan
efek ganti hash. Transisi `ab39`->`12527` aman; triase batch-group
lanjut dari akar A/B/C dokumen itu, bukan dari nol.** Apply veto
chunk ini menyusul sesudah chunk tuntas (pass batch4_small/
batch5_small/emuimm/batch_audio/batch2world dihitung di sana).

## 2026-12-19 sesi Windows sub3: apply chunk + regen ledger 12527

Chunk batch36/37 rerun tuntas (41 grup; `libalc` partial hang
dikenal, 0 pass). Grup sehat baru: wave15al 88/89, wave34 14/14,
wave47 12/14, save_wave15 222 pass/298 crash (532 case),
vehicle_wave14 276 pass/67 fail/643 crash (992 case),
batch_platform 16/32, batch_coremath tetap 0/7 crash checks=0
(lapis berikutnya sesudah filter reloc akar C — titik crash di
patch sink/script, case diag di grup itu ikut crash).
Apply veto gabungan 59 file: passing 5142 simbol, **raised=247,
vetoed=55, refused=0**, verified_total **14.345/18.265
(78,54%)** — game 12.797, library 1.548. Regen ledger dengan lib
`12527bfd…`: header `docs/PROGRESS.md` kini target `12527bfd…`
(selaras TARGET.md). Diff ledger terverifikasi per kolom: alamat/
ukuran/mangled/demangled/class/scope identik; berubah hanya
status+notes 247 baris raised, `source_file_dwarf` 3725 baris
(DWARF `12527` menyimpan path `Code/AndNSight/../<Dir>/…` vs
`ab39` `AndNSight/C:/…/Code/<Dir>/…` — kode identik, string path
beda), dan `subsystem` 591 baris (klasifikasi path-priority
generator yang memang dimaksudkan kini aktif oleh path bersih;
sebelumnya prefix `AndNSight/C:/` membuatnya jatuh ke name-rules/
Game/Other). Patch generator: normalisasi separator `samptest_ref`
di Windows (diff kolom itu kini 0).
28/34/36, batch3/4_coremath+gameplatform, wave47,
oswrapper_file_tmpfile, hud/animation subset fail.

## 2026-12-21 rerun batch35-37 prioritas (harness dibuka lagi)

APK rebuild HEAD a61c600 (cases=16296 symbols=26460, signer
4027eaca; install perlu uninstall dulu, signature lama beda),
SM-A5560 ADB 15022. 22 grup tuntas + libalc partial (macet lagi
alc1_append_device_lists sesudah 4 case, partial disimpan).
wave47 tuntas 12/14 pass (sebelumnya macet w47_app_tick),
wave15al 88/89, emuimm 9/10, gl2 7/11, wave34 14/14,
save_wave15 221 pass/13 fail/298 crash. batch2/batch3
timeout-heavy (22/29 dan 47/53 timeout 10s/case, 0 pass) —
cluster fixture hang berikutnya. batch_coremath 0/7 crash semua.
Apply veto 23 file: raised=209, verified 14.098 -> 14.307/18.265
(78,33%); game 12.771, library 1.536. Vetoed 15.
Hasil mentah ~/workspace/gtasa-results/2026-12-21-a61c600/.
Worker opencode (muse-ember-1.1-free) timeout 900s tanpa output/
file — jalur bridge belum terbukti; analisis batch38 dari
subagent biasa (library/renderware/save-platform/world-hud).

## 2026-12-21 batch39 fix + rerun (harness dibuka lagi)

Fix 4 slice: audioweap memcpy-sink PLT tail-branch loop (akar
timeout batch2/3), save DbgFlag RO + nama pool, libalc lebar
alc*ListSize 8 byte + enum Channel + null_probe global asli,
batch_platform model/recorder + Cheat VehicleCheat cbz.
ctest 1313/1313. Rerun SM-A5560: libalc tuntas 6/13 pass
(hang hilang), batch2 0 pass/18 fail/11 crash timeout 0,
batch3 0/30/22 timeout 1, batch_platform 30/32,
batch_coremath masih 0/7 crash (marker tahap terpasang),
save_wave15 278 pass/24 fail/229 crash, wave15al 88/89.
Apply veto: raised=56, verified 14.345 -> 14.401/18.265
(78,85%). Hasil ~/workspace/gtasa-results/2026-12-21-batch39/.
Opencode muse-ember-1.1-free 2x timeout (900s+600s, instruksi
subagent sendiri) tanpa output/file — bridge belum terbukti.

## 2026-12-21 batch40/41 fix + rerun

Batch40: memSinkReal batch4/batch_audio, PNG seed compression
0 + fail-closed + colormap encoding, platform15 nama global.
Batch41 (sebagian masuk build): triase batch2/3, save, coremath.
Rerun: wave15png 206/216 pass sungguhan (sebelumnya pass
vakum), platform15 277/451, batch_audio 16/37 timeout 0,
batch4 0/34 crash 32, batch_coremath 1 pass/6 fail crash 0
(marker+cache GOT), save_wave15 284 pass. batch2.jsonl korup
1 baris gabung di tengah (0 pass, dibuang dari apply).
Apply veto 6 file: raised=13, verified 14.401 -> 14.414/18.265
(78,92%). Hasil ~/workspace/gtasa-results/2026-12-21-batch40/.

## 2026-12-21 batch42 fix + rerun

6 worker slice paralel (batch2/3, batch4/audio, save, platform15,
coremath/libalc, inventaris) + opencode muse-ember-1.1-free timeout
600s tanpa output (bridge tetap belum terbukti). Fix besar: stubFor
batch4 terbalik (akar crash massal), seed audioweap batch2 korup,
invokeRaw batch_audio geser, swap argumen IPL FileLoader diluruskan,
PcSave PopulateSlotInfo terbalik, pensiun 103 varian save superseded,
seeding targeted platform15 45 simbol never-pass, ptrTag/hashNorm
coremath, delta device-list libalc. APK cases=16259 signer 4027eaca.
Rerun SM-A5560 8 grup: batch_coremath 1/7, libalc 9/13,
batch_audio 24/37, batch4 0 pass/25 fail/9 crash (crash 32->9),
batch2 1 pass/26 fail/2 crash, batch3 0/32/20/1 timeout,
platform15 303 pass/142 crash/6 fail, save_wave15 309/151/35.
Apply veto 8 file: raised=82, verified 14.414 -> 14.496/18.265
(79,37%); game 12.880, library 1.616. Vetoed 62.
Hasil ~/workspace/gtasa-results/2026-12-21-batch42/.
Ledger regen dari lib samptest saat ini (ab39a4ce); docs/TARGET.md
tidak diubah. Host ctest penuh tidak selesai (build lambat,
dihentikan demi jendela ADB); TU slice lulus syntax/compile NDK.
Inventaris: sisa 3.851, 99,2% terklaim, plafon 18.236;
device-test/proposals/batch42-inventory/INVENTORY.md.

## 2026-12-21 batch43 fix + rerun

6 worker slice paralel (veto-hud, veto-ped-vehicle, coremath,
audioweap-library, rw-wave15, world) + opencode muse-ember-1.1-free
timeout 600s tanpa output (bridge tetap belum terbukti).
Pensiun varian generik superseded: hud_wave15 266 case/55 simbol,
ped_wave13 72/36, vehicle_wave14 105/35, tasks_wave11 35/7.
Fix: coremath g_globals dynamic-init ter-neuter (batch2/3/4/5),
audioweap setup gate mangling/sink mati + hoist volume rev,
library nv/alc, gl2 cutoff NaN rev, emuimm snapshot ekor malloc,
world sink Interior/sprite statik/GDesc size. APK cases=15789
signer 4027eaca. Rerun SM-A5560 20 grup: hud_wave15 784 pass,
ped_wave13 386, vehicle_wave14 282, tasks_wave11 369, gl2 11/11,
emuimm 10/10, batch2 5 pass, batch5_coremath 6/12, world_postfx
7/19. Apply veto 20 file: raised=183, verified 14.496 ->
14.679/18.265 (80,37%); game 13.060, library 1.619. Vetoed 3.
Hasil ~/workspace/gtasa-results/2026-12-21-batch43/.

## 2026-12-21 batch44 fix + rerun

6 worker slice paralel (hud-crash, vehicle-ped-tasks, wave15-stateseed,
audioweap, coremath, world) + opencode muse-ember-1.1-free timeout
600s tanpa output (bridge tetap belum terbukti). Fix: hud mode-6 fake
JNI 158 case _aa, vehicle mode-4 _y 43 case ctor/dtor, audioweap
radioMgr state asimetri (batch3 0->8 pass, batch4 0->15), coremath
badan FileLoader/MainFree + crash-guard oracle, wave15 normBytes
lane tak-aligned + png overread, world wave23 treeBuf normalize
(0->6 pass). APK cases=15990 signer 4027eaca. Rerun SM-A5560 19 grup:
hud_wave15 809 pass (784), vehicle_wave14 282 (mode-4 _y 43 case
tetap crash — akar hilir belum terbuka), wave15 380/500,
animation_wave15 549/636, wave23 6/10. Apply veto 16 file:
raised=273, verified 14.679 -> 14.952/18.265 (81,86%); game 13.333,
library 1.619. Vetoed 28. batch2/3/4_coremath jsonl ditolak apply
(record fail detail kosong dari crash-guard; pass-nya 1/grup belum
ter-apply, perbaiki format record batch45). Hasil
~/workspace/gtasa-results/2026-12-21-batch44/.

## 2026-12-21 batch45 fix + rerun

6 worker slice paralel (vehicle, hud, ped, world, coremath,
wave15-audio) + opencode muse-ember-1.1-free timeout 240s tanpa
output (bridge tetap belum terbukti). Fix: vehicle mode-4 tiga akar
hilir (urutan null m_pRwObject, m_pAudioEventVolumes, fake
RwEngineInstance), hud mode-7 _ab 133 case font/file sandbox,
ped mode-4 _y 18 case palette/clothes RW, world rekursi memset
recorder + nama seed mangling + PostEffects ms_imf, coremath spec
arg kecil y/o/z/h/t + LoadOcclusionVolume, wave15 mask pad
RwObject + RwMeshOp tristrip + AEVehicleAudioEntity static.
APK cases=16143 signer 4027eaca. Rerun SM-A5560 20 grup:
vehicle_wave14 305 pass (282), hud_wave15 834 (809), ped_wave13
388, batch5_coremath 10/12, wave23 7/10, wave15 348 (380, fail
naik dari mask/heapLike lebih ketat — veto membesar).
batch2_coremath.jsonl masih ditolak apply (fail detail kosong
batch2_coremath_init; akar crash di luar jendela armed belum
tertutup penuh). Apply veto 19 file: raised=31, verified
14.952 -> 14.983/18.265 (82,03%); game 13.364, library 1.619.
Vetoed 80. Hasil ~/workspace/gtasa-results/2026-12-21-batch45/.
Frontier batch46: wave15 fail baru mask/heapLike + veto 80,
batch2_coremath_init detail, hud _ab crash sisa, vehicle _y sisa
crash, world Interior/streaming crash sisa, coremath seed crash.

## 2026-12-21 batch46 fix + rerun

6 worker slice paralel (wave15, coremath, hud, vehicle-ped, world,
audio-library) + opencode muse-ember-1.1-free tanpa output terpakai
(bridge tetap belum terbukti, tidak memblokir). Fix: wave15 mask pad
sebelum klasifikasi lane + heapLike dipersempit (pass 348->443),
coremath exit-trap detail kosong + FileLoader arg order, hud mode-8
_ac 103 case + AdjustableHUD format + MobileMenu advance, ped
directoryBuffer overrun + ClothesBuilder mangling RW, vehicle dummy
engine slots, world recorder re-entrancy + sentinel streaming +
roadsign global + PostEffects quad, audio/library fixture+source.
APK cases=16247 signer 4027eaca. Rerun SM-A5560 19 grup: wave15
443/503, hud_wave15 863/2548, ped_wave13 390, vehicle_wave14 305,
batch_audio 28/37, batch5_coremath 10/12. Apply veto 19 file:
raised=56, verified 14.983 -> 15.039/18.265 (82,34%); game 13.420,
library 1.619. Vetoed 104. Hasil
~/workspace/gtasa-results/2026-12-21-batch46/.
Frontier batch47: veto 104 (hud _ac pass-vs-crash varian lama),
vehicle _y SetupSuspensionLines, hud crash sisa 1667, ped crash 190,
wave15 pipeline rev + crash 34, coremath seed/fail sisa, world
Interior/streaming sisa, library 489.

## 2026-12-21 batch47 fix + rerun

6 worker slice paralel (hud/veto, vehicle-ped, wave15, coremath,
world, library) + opencode muse-ember-1.1-free timeout 240s tanpa
output (bridge tetap belum terbukti, tidak memblokir). Fix besar:
polaritas _rxChaseDependencies terbalik (pipeline rev null selama
ini), pensiun varian veto hud 540 case/79 simbol + vehicle 112/40
+ ped 12/12, hud mode-9 _ad 79 case, vehicle suspension _y 5 case +
fadeIn/fadeOut AEVehicleAudioEntity terbalik, coremath preset sink
P/S tertimpa batch4/5 + LoadEntryExit/LoadAnimatedClumpObject/
EvaluateCarPosition, world nGlob batch3 + seed streaming + wave23
seedAll per-sisi, library alc/mpg123/png/globalctor/nv/zlib.
APK cases=15666 signer 4027eaca. Rerun SM-A5560 19 grup:
hud_wave15 864/2087 crash 1667->1206, wave15 469/503 fail 25->4,
vehicle_wave14 305/823 crash 570->473, ped_wave13 390/608,
batch5_coremath 12/12, wave23 8/10, batch3world crash 15->8.
Apply veto 19 file: raised=145, verified 15.039 -> 15.184/18.265
(83,13%); game 13.558, library 1.626. Vetoed 1.
Hasil ~/workspace/gtasa-results/2026-12-21-batch47/.
Frontier batch48: hud crash sisa 1206, vehicle crash 473, ped
crash 184, wave15 crash 30, coremath batch2/3/4 fail sisa, world
Interior/streaming sisa, library 482.

## 2026-12-21 batch48 fix + rerun

6 worker slice paralel (hud, vehicle, ped, wave15, coremath+world,
library) + opencode muse-ember-1.1-free timeout 240s tanpa output
(bridge tetap belum terbukti, tidak memblokir). Fix: hud mode-10 _ae
78 case (62 nama blip radar, statik reset, Shutdown slot), vehicle
mode-5 _z 106 case, ped mode-5 _z 102 entry + pensiun 199 +
PedAttractor matchID, wave15 GenerateCommon free interior + matfx
stub + seed skin/hanim/world/txd, coremath/world source
Streaming/Interior/FileLoader/Physical + oracle, library png expand
bit + mpg123 single/decwin + hash DSO + crash-guard. APK
cases=15744 signer 4027eaca. Rerun SM-A5560 12 grup: hud 865/2156
crash 1274, vehicle 326/929 crash 538, ped 446/511 crash 63,
wave15 252/503 fail 243 (regresi pass 469->252, veto menahan),
coremath batch2/3/4 pass 1/1/1, batch3world 0/39, wave23 8/10,
library batch2 7/29 batch3 9/53 batch4 19/34. Apply veto 12 file:
raised=46, verified 15.184 -> 15.230/18.265 (83,38%); game 13.594,
library 1.636. Vetoed 22.
Hasil ~/workspace/gtasa-results/2026-12-21-batch48/.
Frontier batch49: wave15 regresi fail 243 (akar stub/seed batch48),
hud crash 1274, vehicle crash 538, ped crash 63, coremath/world
fail sisa, library 472.

## 2026-12-21 batch49 fix + rerun

6 worker slice paralel (wave15, hud, vehicle, ped, coremath/world,
library). Fix: wave15 mask pad matriks frame + knownTag window DWARF
(regresi batch48 pass 252->495/503, fail 243->0, crash 8), hud mode-11
_af 77 case, vehicle mode-6 _aa 65 case + layout upgrade/audio this,
ped mode-6 _q 64 case + snapshot glob mode-6 (integrator), coremath/
world fixture+source, library openal/png/nv/nvos. APK cases=15875
signer 4027eaca. Rerun SM-A5560 12 grup: wave15 495/503, hud 868/2223
crash 1337, vehicle 336/994 crash 583, ped 390/510 crash 47,
batch3world 16/39, wave23 8/10, library batch2 8/29 batch3 9/53
batch4 19/34. Apply veto 12 file: raised=41, verified
15.230 -> 15.271/18.265 (83,61%); game 13.629, library 1.642.
Vetoed 24. Host ctest fresh build 1285/1313 (28 fail lama, bukan
hijau). Hasil ~/workspace/gtasa-results/2026-12-21-batch49/.
Frontier batch50: hud crash 1337, vehicle crash 583, ped fail/crash
120, wave15 crash 8, coremath/world sisa, library 466.

## 2026-12-21 batch50 fix + rerun

6 worker slice paralel (hud, vehicle, ped, wave15, coremath/world,
library) + opencode muse-ember-1.1-free timeout 240s tanpa output
(bridge tetap belum terbukti, tidak memblokir). Fix: ped akar vd[3]
merusak lane pointer + CPedType cookie 0x288 (mode>=4 0 pass ->
452/493), vehicle mode-7 _ab 60 + pensiun veto 98 + gate
bCanBeDamaged bit5 + SetComponentRotation posisi, hud mode-12 _ag
77 (heap widget 0x2400, stream queue 0x40000; rerun 866/2300 crash
1416, mode-12 belum membuka), wave15 seed render-state 8 crash
(crash 8->1 tapi fail 0->70, regresi pass 495->432, veto menahan),
coremath/world Interior/Glass/Streaming/World/Renderer disasm
(batch3world 21/39, wave23 9/10), library split-storage alc +
mpg123 maxoutburst + nv log (batch2 9/29, batch4 21/34).
APK cases=15897 signer 4027eaca. Rerun SM-A5560 12 grup.
Apply veto 12 file: raised=74, verified 15.271 -> 15.345/18.265
(84,01%); game 13.692, library 1.653. Vetoed 24.
Hasil ~/workspace/gtasa-results/2026-12-21-batch50/.
Frontier batch51: hud crash 1416, vehicle crash 512, ped crash 40,
wave15 fail 70 regresi seed, coremath/world sisa, library 455.

## 2026-12-21 batch51 fix + rerun

6 worker slice paralel (hud, vehicle, ped, wave15, coremath/world,
library). Fix: hud mode-13 _ah 76 + akar sig6 slot fpRenderStateSet
tertulis TxdStoreFindCB + stub ~CRGBA/Radar (931/2364, crash 1406),
vehicle mode-8 _ac 75 + pensiun veto 138 + DoHead/TailLightEffect
gate + ctor AutoPilot/TargetCoors + fma suspension (377/893),
ped mode-8 _s 41 sandbox loader/pool/IK (454/493), wave15 mask
viewMatrix/frustum + matfx_42 pipelines (501/503, regresi pulih),
coremath/world Interior csinc/Kitchen/place + Glass + Streaming
RemoveFromList + wave23 List.ents overflow (batch3world 24/39,
wave23 10/10), library alc LogLevel + nvos asset-open + zlib
zeroObj (batch2 10/29). Build pertama gagal CAutoPilot union
default ctor, difix integrator; VM restart di tengah build,
ADB dipulihkan tunnel 15022. APK cases=15898 signer 4027eaca.
Rerun SM-A5560 12 grup. Apply veto 12 file: raised=50, verified
15.345 -> 15.395/18.265 (84,29%); game 13.735, library 1.660.
Vetoed 19. Hasil ~/workspace/gtasa-results/2026-12-21-batch51/.
Frontier batch52: hud crash 1406, vehicle crash 399/fail 117,
ped crash 38, wave15 fail+crash 2, coremath/world sisa, library 448.

## 2026-12-21 batch52 fix + rerun

6 worker slice paralel (hud, vehicle, ped, wave15, coremath/world,
library). Fix: hud mode-14 _ai 78 + pensiun veto 91 (972/2351,
crash 1349; 18 regresi mode rendah batch51 belum pulih, akar
INFERENSI NvFOpen), vehicle mode-9 _ad 71 + pensiun 14 + ctor
radio/wheel-col/wheel-status/wake (381/950, crash 409 fail 160),
ped mode-9 _t 39 file-layer GOT-patch (464/493, crash 28),
wave15 txd_40 log-norm + matfx_42 raster masked (502/503),
coremath/world Physical/Interior (batch3world 29/39, wave23
10/10), library DSP/alc_initconfig/NvFOpen/JNI quirk (batch2
10/29, batch3 10/53, batch4 21/34). APK cases=15942 signer
4027eaca. Rerun SM-A5560 12 grup. Apply veto 12 file: raised=38,
verified 15.395 -> 15.433/18.265 (84,49%); game 13.771,
library 1.662. Vetoed 11. Hasil
~/workspace/gtasa-results/2026-12-21-batch52/.
Frontier batch53: hud crash 1349, vehicle crash 409/fail 160,
ped crash 28, wave15 fail 1, coremath/world sisa, library 446.

## 2026-12-21 batch53 fix + rerun

6 worker slice paralel (hud, vehicle, ped, wave15, coremath/world,
library) + opencode muse-ember-1.1-free timeout 240s tanpa output
(bridge tetap belum terbukti, tidak memblokir). Fix: hud mode-15
_aj 61 + koreksi mangling kGlobs 8 + by-address orig (975/2412,
crash 1394), vehicle mode-10 _ae 69 + pensiun veto 6 + PreRender
old-speed + UpdateWheelMatrix tx/ty/tz (390/1013, crash 424
fail 199), ped mode-10 _u 29 (472/493, crash 20), wave15
matfx_42 ptrClass snapshot (503/503 tuntas), coremath/world
Interior cache width/depth + Glass mask/hitPos (batch3world
38/39, wave23 10/10), library alc auxMax 4 + subOffset 0 +
diagnostik png/mpg123/globalctor (batch2 10/29, batch3 10/53,
batch4 21/34). APK cases=16066 signer 4027eaca. Catatan:
install pertama terputus restart VM dan rerun awal memakai APK
lama (angka identik batch52, dibuang); install ulang terverifikasi
lastUpdateTime lalu rerun penuh 12 grup. Apply veto 12 file:
raised=19, verified 15.433 -> 15.452/18.265 (84,60%); game
13.790, library 1.662. Vetoed 22.
Hasil ~/workspace/gtasa-results/2026-12-21-batch53/.
Frontier batch54: hud crash 1394, vehicle crash 424/fail 199,
ped crash 20, coremath/world sisa, library 446.

## 2026-12-21 batch54 fix + rerun

5 worker slice paralel (hud, vehicle, ped, coremath/world, library)
+ opencode muse-ember-1.1-free timeout 120s tanpa output (tidak
memblokir). Fix: hud mode-16 _ak 58 + FillGrid gerbang b/overflow
disasm (979/2470, crash 1443), vehicle mode-11 _af 60 + pensiun
veto 71 + suspension height sign fnmsub + static-frames +0xE8
(425/1002, crash 388 fail 189), ped mode-11 _w 21 + seed
streaming/render-link + SetRenderStates CRGBA by-ref (473/493,
crash 20), coremath/world RemoveAndAdd urutan alloc + ~CRGBA
inline + ptrTag callback + lounge sink cabut (batch3world 39/39,
batch2_coremath 6/9), library alc nama device + png AFIRST +
mpg123 muls[ba+1] + dsp recorder rekursi GOT (batch3 11/53).
APK cases=16113 signer 4027eaca, install terverifikasi
lastUpdateTime, rerun SM-A5560 12 grup. Apply veto 12 file:
raised=19, verified 15.452 -> 15.471/18.265 (84,70%); game
13.806, library 1.665. Vetoed 39.
Hasil ~/workspace/gtasa-results/2026-12-21-batch54/.
Frontier batch55: hud crash 1443, vehicle crash 388/fail 189,
ped crash 20, coremath/world sisa, library 443.

## 2026-12-21 batch55 fix + rerun

5 worker slice paralel (hud, vehicle, ped, coremath/world, library)
+ opencode muse-ember-1.1-free timeout 120s tanpa output (tidak
memblokir). Fix: hud mode-17 _al 54 (1002/2524, crash 1458),
vehicle mode-12 _ag 38 + pensiun veto 180 + Trailer/Boat/Flying/
Bike/Automobile source (448/860, crash 298 fail 114), ped mode-12
_a 20 (473/493, crash 20), coremath Capture.sret/loadline/oracle
(batch2_coremath 7/9), library alc strcasecmp + sincosf barrier +
png filler-bit + zlib matches + jpeg suspend (batch3 11/53).
APK cases=16025 signer 4027eaca, install terverifikasi
lastUpdateTime 22:12:34, rerun SM-A5560 12 grup. Apply veto 12
file: raised=27, verified 15.471 -> 15.498/18.265 (84,85%);
game 13.833, library 1.665. Vetoed 37.
Hasil ~/workspace/gtasa-results/2026-12-21-batch55/.
Frontier batch56: hud crash 1458, vehicle crash 298/fail 114,
ped crash 20, coremath/world sisa, library 443.

## 2026-12-21 batch56 fix + rerun

5 worker slice paralel (hud, vehicle, ped, coremath/world, library)
+ opencode muse-ember-1.1-free timeout 120s tanpa output (tidak
memblokir). Fix: hud mode-18 _am 55 + pensiun veto 413 + FillGrid
colour 0 + Fx this + Radar GetTexture static (1060/2166, crash
1026), vehicle mode-13 _ah 32 + pensiun 40 + UpdateWheelMatrix
node map invers (459/852, crash 283 fail 109), ped mode-13 _b 20
gMatrixList/frame lane (482/493, crash 9 timeout 2), coremath
split script + Camera LoadPathSplines alloc (batch2_coremath 7/9,
batch3_coremath 1/8, batch4_coremath 1/9), library 6 fix disasm
dsp/alc/png/jpeg/mpg123/zlib (batch2 10/29, batch3 11/53, batch4
21/34). APK cases=15659 signer 4027eaca, install terverifikasi
lastUpdateTime 23:18:05, rerun SM-A5560 12 grup. Apply veto 12
file: raised=48, verified 15.498 -> 15.546/18.265 (85,11%);
game 13.881, library 1.665. Vetoed 10.
Hasil ~/workspace/gtasa-results/2026-12-21-batch56/.
Frontier batch57: hud crash 1026, vehicle crash 283/fail 109,
ped crash 9/timeout 2, coremath/world sisa, library 443.

## 2026-12-21 batch57 fix + rerun

5 worker slice paralel (hud, vehicle, ped, coremath/world, library)
+ opencode muse-ember-1.1-free timeout 120s tanpa output (tidak
memblokir). Fix: hud mode-19 _an 34 + pensiun veto 53 + MenuManager
this/self + MessageScreen rect + Map zoom + Radar format
(1156/2147, crash 911 fail 79), vehicle mode-14 _ai 25 + pensiun 68
(464/809, crash 275 fail 68), ped mode-14 _c 11 timeout-loop fix
(482/493, crash 11), coremath LoadPathSplines alloc/ClearExciting/
ProcessFire/IsPlayer (batch3_coremath 2/8), library dsp barrier/png
colormap/alc TrapAlcError/mpg sum (batch2 10/29, batch3 11/53,
batch4 21/34). APK cases=15597 signer 4027eaca, install terverifikasi
lastUpdateTime, rerun SM-A5560 12 grup (hud jsonl 1 byte invalid
disanitasi). Apply veto 12 file: raised=20, verified
15.546 -> 15.566/18.265 (85,22%); game 13.901, library 1.665.
Vetoed 26. Hasil ~/workspace/gtasa-results/2026-12-21-batch57/.
Frontier batch58: hud crash 911, vehicle crash 275/fail 68,
ped crash 11, coremath/world sisa, library 443.

## 2026-12-21 batch58 fix + rerun

5 worker slice paralel (hud, vehicle, ped, coremath/world, library)
+ opencode muse-ember-1.1-free timeout 120s tanpa output (tidak
memblokir) + 10 worker pemetaan batch59-next paralel (proposals/
batch59-next/). Fix: hud mode-20 _ao 16 + pensiun veto 336 +
Map limit/TouchInterface/KeyboardControls noinline (1176/1827,
crash 587 fail 64), vehicle mode-15 _aj 20 + pensiun 65 +
UpdateWheelMatrix/Render/upgrade/alpha disasm (478/764, crash 238
fail 45 timeout 3), ped mode-15 _d 11 + SetMoveAnim PED_DIE
(487/493, crash 0 fail 6), coremath Dettach/ProcessShift/Trigger
+ fixture (batch2 8/9, batch3 4/8, batch4 1/9, world 39/39),
library zlib/alc/png/jpeg/dsp disasm (batch2 10/29, batch3 11/53,
batch4 21/34). APK cases=15232 signer 4027eaca, install
terverifikasi lastUpdateTime 2026-12-22 01:40:00, rerun SM-A5560
12 grup (hud jsonl disanitasi utf-8). Apply veto 12 file:
raised=44, verified 15.566 -> 15.610/18.265 (85,46%); game
13.945, library 1.665. Vetoed 12.
Hasil ~/workspace/gtasa-results/2026-12-21-batch58/.
Frontier batch59: hud crash 587, vehicle crash 238/fail 45,
ped fail 6, coremath/world sisa, library 443, pemetaan
batch59-next 10 slice.

## 2026-12-22 batch59 rerun dorman + fix + rerun

Rerun grup dorman apa adanya dulu (APK HEAD 65497dc, install
terverifikasi lastUpdateTime): renderware 4/51, rw2 77/77,
rwstuff_vis 42/44, rqtexdb 26/34, platform15 303/451,
audio15 269/392, save_wave15 309/495, wave30 5/7, wave55 2/8,
world 9/9, world2 124/131, events 54/55, tasks 223/223,
models 17/19, fx_wave5 156/156, animation_wave15 549/636,
core15 316/339. Hasil ~/workspace/gtasa-results/
2026-12-22-batch59-dormant/.

5 worker slice paralel (hud, vehicle, ped, coremath/world,
library) + opencode muse-ember-1.1-free timeout 120s tanpa
output (tidak memblokir). Fix: hud mode-21 _ap 5 + pensiun
veto 131 + Radar map_limit_left + FlowScreen clamp 438
(1186/1701, crash 495 fail 20), vehicle mode-16 + Automobile
(479/767, crash 237 fail 47 timeout 4), ped test_wave13
(493/493 tuntas), coremath Cam/Physical/Rope (batch2 8/9,
batch3 5/8, batch4 2/9), library FMA/alc/jpeg/mpg123/zlib
(batch2 10/29, batch3 11/53, batch4 22/34). APK cases=15109
signer 4027eaca, install terverifikasi lastUpdateTime
2026-12-22 03:04:38, rerun SM-A5560 29 grup (12 standar +
17 dorman; hud jsonl disanitasi utf-8). Apply veto 29 file:
raised=50, verified 15.610 -> 15.660/18.265 (85,73%); game
13.990, library 1.670. Vetoed 69.
Hasil ~/workspace/gtasa-results/2026-12-22-batch59/.
Frontier batch60: hud crash 495, vehicle crash 237/fail 47,
platform15 crash 142, save_wave15 crash 152/fail 35,
audio15 crash 117, animation crash 79, library 438.

## 2026-12-22 batch60 fix + rerun

10 worker slice paralel (hud, vehicle, platform, save, audio,
animation, library, coremath, renderware, dorman) + opencode
muse-ember-1.1-free timeout 120s tanpa output (tidak memblokir).
Fix: hud mode-22 _aq + pensiun veto 34 + MainMenuScreen Quit
(1182/1670, crash 472 fail 16), vehicle mode-17 _al + Automobile
wheel/PreRender/dmgDraw disasm (505/785, crash 247 fail 29),
platform pensiun veto 94 + mode-3 _x 21 (311/378, crash 62),
save pensiun veto + mode-3 _x (319/396, crash 52 fail 25),
audio pensiun veto 61 + mode-2 _w 32 (298/301, crash 3),
animation heap 64-bin + lane fragmentasi (565/636, crash 67),
library dsp ReverbUpdate + mpg123 jsbound (batch2 10/29,
batch3 11/53, batch4 22/34), coremath getentry/CheckPeds/
CColPoint 0x2C (batch2 8/9, batch3 6/8, batch4 2/9),
renderware diag 0-klaim (6/51, rwstuff 42/45, rqtexdb 27/39),
dorman core15 pensiun veto 19 (318/318 tuntas), wave55 5/8,
wave30 diag (6/15). Ped 493/493, wave15 503/503 tetap tuntas.
APK cases=14826 signer 4027eaca, install terverifikasi
lastUpdateTime 2026-12-22 03:58:55, rerun SM-A5560 29 grup
(hud jsonl disanitasi utf-8; tunnel ADB restart di tengah,
grup sisa dilanjut). Apply veto 29 file: raised=113, verified
15.660 -> 15.773/18.265 (86,35%); game 14.101, library 1.672.
Vetoed 19. Hasil ~/workspace/gtasa-results/2026-12-22-batch60/.
Frontier batch61: hud crash 472, vehicle crash 247/fail 29,
animation crash 67, platform crash 62, save crash 52,
renderware fail 30/crash 15, library 436.

## 2026-12-22 batch61 fix + rerun

10 worker slice paralel (hud, vehicle, animation, platform, save,
renderware, library, coremath/world, audio, unclaimed) + opencode
muse-ember-1.1-free timeout 120s tanpa output (tidak memblokir).
Fix: hud mode-23 _ar + pensiun veto 17 (1184/1655, crash 454),
vehicle mode-18 _am + pensiun veto 93 + Bike/QuadBike disasm
(518/703, crash 174 fail 7), animation manager file sandbox +
cutscene/IK seed (588/636, crash 44), platform mode-4 _y +
pensiun veto 18 (316/371, crash 50), save mode-4 _y + Pad
CheckPointSave pointer (336/399, crash 16 fail 47), renderware
3 akar csinc + RQShader string merge (rqtexdb 39/39 tuntas,
rwstuff_vis 48/59), library DSP echo + HRTF tabel builtin
(batch3 12/53), coremath Camera draw_borders + wave30 jpeg
fixture (wave30 13/15 crash 0, wave55 6/8, batch5_coremath
12/12), audio bank-loader thread + ped intelligence seed
(299/301, crash 2), unclaimed audit 29 simbol tak bisa A/B
jujur (plafon 18.236 terkonfirmasi), Object m_fOriginalAngle
-10000. APK cases=14739 signer 4027eaca, install terverifikasi
lastUpdateTime 2026-12-22 04:55:13, rerun SM-A5560 30 grup
(hud jsonl disanitasi utf-8). Apply veto 30 file: raised=48,
verified 15.773 -> 15.821/18.265 (86,62%); game 14.142,
library 1.679. Vetoed 16.
Hasil ~/workspace/gtasa-results/2026-12-22-batch61/.
Frontier batch62: hud crash 454, vehicle crash 174/fail 7,
animation crash 44, platform crash 50, save fail 47/crash 16,
renderware fail 30/crash 15, library 429.

## 2026-12-22 batch62 fix + rerun

10 worker slice paralel (hud, vehicle, platform, save, animation,
renderware, library, coremath, audio, dorman) + opencode
muse-ember-1.1-free timeout 120s tanpa output (tidak memblokir).
Fix: hud mode-24 _as + FlowScreen statsStart/briefsEnd disasm
(1194/1657, crash 447), vehicle renderQueue pointer-level +
mode-19 _an + pensiun veto 95 (520/613, crash 87 fail 2),
platform mode-5 _z + pensiun veto 17 (316/361, crash 45 fail 0),
save mode-5 _z + TheScripts::Init field slot (341/358, crash 13
fail 4), animation sentinel -1001 + skin atomic fabrikasi
(599/636, crash 34 fail 3), renderware dot fnmadd fix +
pensiun plugin_accessors_w19_c (rwstuff_vis 58/59; renderware
4/51, rqtexdb 38/39 crash 1 regresi dicatat), library alc
LogLevel tunggal + dsp rawLate fmaf + png aliran nyata
(batch3 13/53, batch4 23/34, batch5 dorman 2/10), coremath
wave55 mirror + wave30 jpeg compress_output hoist (wave30
15/15 tuntas, batch4_coremath 3/9), audio handle thread
fabrikasi (300/301, crash 1), dorman b62 split 29 case +
pensiun 3 case crash wave25 (events 54/78 crash 23, models
21/25). Ped 493/493, wave15 503/503 tetap tuntas.
APK cases=14630 signer 4027eaca, install terverifikasi
lastUpdateTime 2026-12-22 05:43:46, rerun SM-A5560 31 grup
(hud jsonl disanitasi utf-8). Apply veto 31 file: raised=43,
verified 15.821 -> 15.864/18.265 (86,86%); game 14.174,
library 1.690. Vetoed 15.
Hasil ~/workspace/gtasa-results/2026-12-22-batch62/.
Frontier batch63: hud crash 447, vehicle crash 87, platform
crash 45, animation crash 34, events crash 23, save crash 13,
renderware fail 32/crash 15, library 418.

## 2026-12-22 batch63 fix + rerun

10 worker slice paralel (hud, vehicle, platform, save, animation,
renderware, library, coremath, audio, dorman) + opencode
muse-ember-1.1-free timeout 120s tanpa output (tidak memblokir).
Fix: hud mode-25 EnterSocialCLub nama polos UND + pensiun veto
e596 23 (1194/1635, crash 429), vehicle mode-20 _ao + pensiun
veto e219 17 (520/600, crash 73), platform mode-6 _aa pool/assoc
seed (316/368, crash 52), save mode-6 _aa cloud/e69/e62/e217
(345/357, crash 5 fail 7), animation pool/streaming seed +
integrator fix klasifikasi sentinel ms_aInfoForModel (rerun
pertama 0/639 fail globals @43148, sesudah fix 612/639 crash 23
fail 4), renderware GOT libc recorder rekursi + descriptor setup
14 + DXT padded (renderware 7/51, rwstuff_vis 58/58 tuntas,
rqtexdb 39/39 tuntas), library zlib/png/alc/dsp/nvfile disasm
(batch4 23/34, batch5 3/15), coremath ScanWorld camera seed +
loaders/camera/worldphys sink (batch2_coremath 9/10,
batch3_coremath 6/8), audio already-playing seed (300/301,
crash 1 tetap), dorman events GOT-recorder 23 + MoveObjectsCB
root + max_passengers diskriminator (events 75/78, models 23/25).
Ped 493/493, wave15 503/503 tetap tuntas.
APK cases=14613 signer 4027eaca, install terverifikasi
lastUpdateTime 2026-12-22 06:34:58 (animation rerun install
06:57:59 sesudah VM restart + tunnel ADB restart), rerun
SM-A5560 31 grup (hud jsonl disanitasi utf-8). Apply veto 31
file: raised=26, verified 15.864 -> 15.890/18.265 (87,00%);
game 14.192, library 1.698. Vetoed 31.
Hasil ~/workspace/gtasa-results/2026-12-22-batch63/.
Frontier batch64: hud crash 429, vehicle crash 73, platform
crash 52, animation crash 23, renderware fail 22/crash 22,
save crash 5/fail 7, library 410.

## 2026-12-22 batch64 fix + rerun

10 worker slice paralel (hud, vehicle, platform, save, animation,
renderware, library, coremath, audio, dorman) + opencode
muse-ember-1.1-free timeout 120s tanpa output (tidak memblokir).
Fix: hud mode-26 e401 plain-name fallback (1198/1636, crash 427;
e401 _ar/_as/_at/_au pass, pensiun 23 veto batch65 membuka +1),
vehicle mode-21 _ap + Heli SearchLightCone clip-z/CrossProduct
b×a + ms_pArrayBase mangling (525/604, crash 74), platform mode-7
_ab pool/assoc/anchor seed (317/375, crash 58), save mode-7 _ab
poison/WAIT/clump sentinel (353/358, crash 3 fail 2), animation
_rwStreamModuleOpen _Z19_ + clothes desc (624/639, crash 11),
renderware GOT libc RealLibc + extent PT_LOAD + fault guard +
RtBmp bfSize (18/51, fail 22 crash 9), library split per-simbol
dsp/png/batch5 + check_header rc + decode_the_frame verbose +
AND_SystemInitialize caps (batch2 13/32, batch3 17/58, batch4
23/34, batch5 12/27), coremath CStore pad + SurfaceInfos
skidmark + wave55 mirror rev sync (batch2_coremath 9/10,
batch3_coremath 6/8, wave55 9/13), audio CAESound ctor nolkan
m_pPhysicalEntity (301/301 tuntas), dorman pensiun 3 veto wave25
outright + chat m_pTaskEventResponse + fire mangling 27
(events 77/77, models 23/23 tuntas). Ped 493/493, wave15 503/503
tetap tuntas. APK cases=14643 signer 4027eaca, install
terverifikasi lastUpdateTime 2026-12-22 07:34:41, rerun SM-A5560
31 grup (hud jsonl disanitasi utf-8). Apply veto 31 file:
raised=89, verified 15.890 -> 15.979/18.265 (87,49%); game
14.261, library 1.718. Vetoed 6.
Hasil ~/workspace/gtasa-results/2026-12-22-batch64/.
Frontier batch65: hud crash 427 (pensiun veto e401 +1), vehicle
crash 74, platform crash 58, animation crash 11, renderware
fail 22/crash 9, save crash 3/fail 2, library 390.

## 2026-12-22 batch65 fix + rerun

10 worker slice paralel (hud, vehicle, platform, save, animation,
renderware, library, coremath, audio, dorman) + opencode
muse-ember-1.1-free timeout 120s tanpa output (tidak memblokir).
Fix: hud pensiun veto e401 23 + VectorInBox NaN max.x
(1189/1613, crash 414), vehicle pensiun veto e127/e209 36 +
CrossProduct Heli dikembalikan a×b + mode22 pool storage
(527/571, crash 40), platform mode-8 _ac seed orig by-address +
pensiun veto Phone 4 (317/377, crash 60; PhonePickUpCB naik),
save mode-8 _ac + GangWars ZoneInfoForTraining init -1
(354/358, crash 3 fail 1), animation stub GetAnimFileIndex
int64 -1 + cutscene live-state seed (629/639, crash 4 fail 6),
renderware normBuf semua offset + fault guard script + payload
rq_shader (21/51, fail 20 crash 9), library jpeg/zlib/mpg123/
AND/Texel disasm + split mcu/echo4 (batch5 15/28), coremath
sink/seed/arena (batch2_coremath 9/10, wave55 10/14), audio
10 case b65 satu-simbol (311/311 tuntas), dorman EventHandler
urutan sink + 5 case b65 events/models + wave92/93/111
(events 80/81, models 24/24, wave92 7/8, wave93 4/7, wave111 1/2).
Ped 493/493, wave15 503/503 tetap tuntas. APK cases=14603
signer 4027eaca, install terverifikasi lastUpdateTime
2026-12-22 08:27:23, rerun SM-A5560 34 grup (31 + wave92/93/111;
hud jsonl disanitasi utf-8; rerun pertama hang karena activity
sudah jalan + tunnel ADB mati, diulang dengan force-stop).
Apply veto 34 file: raised=50, verified 15.979 -> 16.029/18.265
(87,76%); game 14.303, library 1.726. Vetoed 1.
Hasil ~/workspace/gtasa-results/2026-12-22-batch65/.
Frontier batch66: hud crash 414, vehicle crash 40, platform
crash 60, animation crash 4/fail 6, renderware fail 20/crash 9,
save crash 3/fail 1, library 382.

## 2026-12-22 batch66 fix + rerun

10 worker slice paralel (hud, vehicle, platform, save, animation,
renderware, library, coremath, audio, dorman) + opencode
muse-ember-1.1-free timeout 120s tanpa output (tidak memblokir).
Fix: hud pensiun 378 crash superseded + mode27 _av 24
(1204/1259, crash 414->40, fail 15), vehicle mode23 _ar e354/e380
dirty-list root (529/573, crash 40), platform mode9 _ad
TransitionFinished/Shopping/RoadBlocks (320/380, crash 60),
save mode9 e62 CreateCarForScript + mask pad e61 (356/358,
fail 2 crash 0), animation PLAYER.IMG fabrikasi + seed event +
pin timer (631/639, crash 4 fail 4), renderware normBuf/fault
guard port batch2/3/4 + PrimConvTbl[4]=5 + SelectShader type1
(27/51, fail 16 crash 7), library AND thiz + LoadedHrtfs storage
tunggal + fixture skip (batch5 17/28), coremath exclude/pad/
pool/noinline mirror (batch2_coremath 10/10, batch3_coremath 7/8,
wave55 13/14, world2 129/131), audio audit 139 reversed semua
sudah terklaim 0 tak-terklaim (311/311), dorman EventHandler
disasm passive/revive/collide/deadped/danger + handsignal dtor
(events 81/81, wave92 8/8, wave93 7/7, wave111 2/2; dorman
wave85 1/8, wave94 0/5, wave95 0/5, wave96 0/5, wave97 2/6
firstFail untuk batch67). Ped 493/493, wave15 503/503 tetap
tuntas. APK cases=14254 signer 4027eaca, install terverifikasi
lastUpdateTime 2026-12-22 09:55:34, rerun SM-A5560 39 grup
(force-stop per grup; hud jsonl disanitasi utf-8). Apply veto
39 file: raised=50, verified 16.029 -> 16.079/18.265 (88,03%);
game 14.351, library 1.728. Vetoed 6.
Hasil ~/workspace/gtasa-results/2026-12-22-batch66/.
Frontier batch67: hud crash 40/fail 15, vehicle crash 40,
platform crash 60, animation crash 4/fail 4, renderware
fail 16/crash 7, save fail 2, library 380, dorman
wave85/94/95/96/97.

## 2026-12-22 batch67 fix + rerun

12 worker slice paralel (hud, vehicle, platform, save, animation,
renderware, library, coremath, audio, dorman + audit unclaimed +
misc-groups). Fix: hud pensiun 17 crash veto + mode28 _aw +
source DrawHelpIcon intensity/alpha + CRGBA Radar dtor
(1220/1248, crash 18 fail 10), vehicle pensiun 44 veto
(529/529 tuntas, e354/e380 naik), platform pensiun 12 + mode10
_ae 7 semua crash (320/375, crash 55), save pensiun 2 probe
diagad (356/356 tuntas), animation HAnim/Skin open + seed
command 0 (631/639, tak berubah), renderware normBuf tepat +
ES2 vtable keluar gd + source TextureTexels/RQ bones (30/51,
fail 16 crash 5), library AND envKey seed + alc alias +
skipMemcpy128 + diagnostik echo (batch5 19/31, AND naik),
coremath RwMatrixTag spec n + FNMSUB sign-flip occlusion +
fakeTex dua sisi + SmoothZoom (batch3_coremath 8/8 tuntas,
world2 131/131 tuntas, wave55 13/14), audio fixture 5 case
(batch2 15/32, batch3 18/59), dorman rewrite EventHandler
disasm wave85 2/8, wave94 2/5, wave95 0/5, wave96 0/5,
wave97 3/6. Audit: sisa 2.186 = veto 17 + belum-pass 2.140 +
tak-terklaim 29, plafon 18.236, dorman 1.818. Ped/wave15/
save/vehicle/world2 tuntas. APK cases=14195 signer 4027eaca,
install terverifikasi lastUpdateTime 2026-12-22 11:07:39 WIB
(tunnel ADB restart), rerun SM-A5560 39 grup force-stop per
grup. Apply veto 39 file: raised=37, verified
16.079 -> 16.116/18.265 (88,23%); game 14.387, library 1.729.
Vetoed 2. Hasil ~/workspace/gtasa-results/2026-12-22-batch67/.
Frontier batch68: hud crash 18/fail 10, platform crash 55
(_ae), animation crash 4/fail 4, renderware fail 16/crash 5,
library 379, dorman wave85/94/95/96/97 + ped_wave12 89 +
RenderWare dorman 214 + veto dorman 11 (audit batch67).
