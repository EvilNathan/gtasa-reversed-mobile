# Batch36 — World/Streaming/HUD/UI/FX/Animation + structural

Worker batch36, HEAD awal `17e5cb5`, verified 14.098/18.265.
ADB offline: semua kerja HOST. **Tidak ada verified naik dari
kerja ini** — fix di bawah membuka lapis setup berikutnya;
efektivitas di perangkat BELUM TERBUKTI sampai rerun ADB.
Label: TERAMATI / INFERENSI / BELUM TERBUKTI.

Hasil run `2026-12-19-58cd5be` slice ini (TERAMATI):
hud_wave15 778 pass/19 fail/1623 crash; hud3 59/5;
batchworld 6/10/1; batch2world 5/29/6; batch3world 0/33/6;
batch5world 2/6/1; world 9 pass; animation_wave15
276/281/79. batch4world sudah difix batch35, belum rerun —
tidak disentuh ulang. hud_fx/animation tidak ada JSONL di run
itu.

## 1. Structural failures=79 — hanya analisis

TERAMATI dari `structural.jsonl`: checks 18265, failures 79,
origFound 18220, revFound 18192, both 18186. Missing tepat:

- 46 `__cxx_global_array_dtor*` (duplikat nama: ×32 + .3/.10/.4)
- 27 fragmen `e843419@...`
- 6 jpeg nama duplikat

Angka lama 73 = 46+27 persis; kenaikan +6 adalah jpeg.
Distribusi: orig✗/rev✗ 39, orig✓/rev✗ 34, orig✗/rev✓ 6
(yang 6 = jpeg).

Akar jpeg TERAMATI (`loader.cpp` + `proposals/ZL-ALIAS.md`):
`OrigSym()` fail-closed mengembalikan nullptr untuk nama yang
memetakan ke >1 alamat ledger agar tidak A/B badan TU salah.
Structural resolusi by-name, jadi 6 baris jpeg
(`start_pass_coef` 0x5631E4/0x56ADC8, `compress_output`
0x5638E0/0x56AE54, `start_input_pass` 0x56BFAC/0x56DC7C)
dilaporkan orig-missing walau alamat ledger + badan rev ada.
Efek samping jujur yang sudah terdokumentasi, bukan regresi.

Rekomendasi integrator (worker ini tidak edit
generator/ledger/loader): structural per-baris memakai alamat
ledger untuk sisi orig (`OrigSymAt(addr)`) + alias rev
eksplisit untuk jpeg/cxx/@. Tanpa itu angka structural
mencampur missing sungguhan dengan ambiguitas nama. Jangan
naikkan verified dari structural.

## 2. batch2world — setup checks=1..4 (fix fixture)

Arti checks setup: 1 claim/callee, 2 global rev+overlap,
3 GOT global, 4 GOT sink. Audit ELF host terhadap
`libGTASA.so`/`libdtrev.so` build batch35.

- checks=1, 5 typo mangled TERAMATI: `FurnitureSubGroup_c`
  18→19; `ImmediateModeRenderStates{Store,Set,ReStore}`
  29/27/31→30/28/32; `IsCarModelNeededInCurrentZone` 22→29;
  CGlass `RenderHiLightPolys` 17→18, `RenderShatteredPolys`
  19→20, `RenderReflectionPolys` 20→21 + alamat
  0x6D0E28→0x6D0E44 (symtab).
- checks=4, nama sink pendek tidak cocok `shortName` kSinks
  TERAMATI: Matrix*→CMatrix*, VectorNormalise→
  CVectorNormalise, Enable/DisableAlphaModulate→emu_*,
  ResetAmbientColours→ReSetAmbientColours,
  GenerateNewOneWeapon→GenerateNewOneWeaponType,
  LoadSpecificDriverModels→…ForCar, PickRandomGroupOtherPeds
  →PickARandomGroupOfOtherPeds (sudah kSink 101),
  WorldRemove→CWorldRemove, TaskInteriorBeInOfficeCtor→
  CTask…, TaskOperatorNew→CTaskOpNew (sudah ada),
  MatrixMul→MatrixMulMatrix (source Marker3d.cpp:
  `ext_matrixMul(&result, mat, orient)`).
  Sink baru: `GetEntityHeld` =
  `CPed::GetEntityThatThisPedIsHolding` 0x59ED54, GOT
  orig+rev ada, Ret::I/Handler::ptr.
- checks=2/3 revName global TERAMATI: Streak/Mirror
  anon-namespace → `rev__ZL14StreakVertices`,
  `rev__ZL15StreakIndexList`, `rev__ZL12MirrorVertex`,
  `rev__ZL11MirrorIndex`; gfFogRadius/Angle →
  `rev__ZN12_GLOBAL__N_1…` + `staticLocal=true` (tanpa GOT
  kedua DSO); `CLightFxs::m_aLightFxArray` staticLocal
  (GOT orig tidak ada); static `LastLoadedTaxi` karangan →
  `lastHarvester` (source Streaming.cpp + ELF rev).
- TempBuffer/gpCloudTex bukan shared: rev punya storage
  sendiri (`rev_TempVertexBuffer` 0x20000 dll, GOT rev ada).
  Adapter menandai nullptr shared sehingga setup mewajibkan
  GOT rev nama polos yang tidak ada dan seed tidak masuk
  storage rev. Fix revName per sisi di batch2 + batch1
  (sun/bottom). Case terdampak: render_stuff, clouds_init,
  plane_trails, bright_lights, fog, sun_reflection,
  bottom_from_height.

## 3. Source rev: StreakVertices storage ganda (bug nyata)

TERAMATI symtab + `SpecialFxFree.h`: `SpecialFX.cpp`
mendefinisikan `StreakVertices[4]` di anon-namespace,
sedangkan `CRegisteredMotionBlurStreak::Render` membaca
storage `_ZL14StreakVertices` (0xCFE38C, 144 byte) lewat
extern asm. Init menulis salinannya sendiri; Render membaca
storage yang tidak pernah di-Init. Fix sejajar preseden
batch33 StreakIndexList: static di luar anon-namespace +
`__attribute__((used))`.

## 4. batch3world — 24 case checks=4 sink direct-bl

TERAMATI: 6 sink Interior tidak punya GOT rev (GOT orig ada,
simbol rev ada): SetTilesStatus, GetTileStatus,
GetNumEmptyTiles, Interior_c::Exit, GetRandomTile,
GetTileCentre. INFERENSI kuat: metode se-TU di rev dipanggil
direct-bl, orig lewat PLT/GOT. Sesuai preseden batch35
wave50: keluarkan dari recorder kedua sisi, badan asli jalan
dua sisi (orig GOT tak disentuh = badan orig; rev direct-bl
= badan rev), efek tile/interior dibandingkan dump
fab/global. want/mutSink diganti sink terekam yang tercapai
di jalur source: furnish/fixed/desk-quad → GetFurniture,
edge-fillers/edge-units → rand (RandScaled), group-exit →
ReturnInteriorToPool. Keenamnya ditambah ke daftar callee
closure. Pelemahan jujur: panggilan keenam sink itu sendiri
tidak lagi terlog; preset return lama (GetTileStatus=7 dll)
tidak berlaku — nilai asli dari tile fab (nol) kedua sisi.
Lapis berikutnya (crash/log-beda place/glass/stream) BELUM
TERBUKTI.

## 5. batch5world gd1 + batch1

TERAMATI audit gd1 (133 entri): 4 revName `_ZL…` tidak ada
(gGenerateCopsOnBikes, gTimeBeforeChangeVehicles,
gStreamingStream, pCurrentRenderLink — rev memakai nama
polos), ms_imageSizes/ms_interiorImageOffsets tanpa GOT
kedua DSO (staticLocal, pola batch4), dan ukuran deklarasi
= jarak alamat orig sehingga overlap storage rev yang lebih
rapat (ms_disableStreaming 4→1, ms_lastImageRead 8→4,
ms_streamingBufferSize 8→4, timeBeforeNextVehicleLoad 8→4,
gDisableCopsOnBikes 4→1, gGenerate 4→1, gTime 8→4,
gStreamingStream 0x40→8). Ukuran disamakan simbol rev;
seed code tidak mengakses di luar ukuran baru (dicek).
Sesudah fix audit gd1 bersih: 0 revMissing, 0 GOT hilang,
0 overlap. Sink/callee batch5 bersih sejak awal.
4 case CStreaming checks=2 diharapkan lolos setup; hasil
A/B BELUM TERBUKTI.

## 6. Animation _v — diagnostik, bukan masking

TERAMATI: base 276 pass/2 fail/40 crash; `_v` 0/279/39.
273 fail `_v` diff sama persis `@140 orig=f0 rev=b4`.
`expectVec` berlabel simbol saja sehingga buffer asal diff
tidak diketahui dari JSONL. Kandidat INFERENSI: snapshot
globals offset 140 = `g_ikChainMan+0x80` (pool IK next
pointer ternormalisasi f0 di orig; byte rev b4 belum
terjelaskan). Fix batch36 hanya label: `expectVec` kini
`simbol [buffer]`. Rerun akan menunjuk buffer persis;
jangan masking sebelum field diketahui.

## 7. HUD

- `hudui01_shared_global_writers` 106/152 fail,
  `IsCloudSlot orig=0 rev=1`. TERAMATI ELF: rev punya
  `rev_UseCloudSaves`/`rev_AllowMissionReplay`/
  `rev_gGameState`/`rev_maVertices` sendiri; adapter hanya
  seed orig. Fix seed+snapshot per sisi.
- `VectorInBox` edge fail: bug source nyata TERAMATI
  disasm. Orig 0x3531CC: tiga fcmp pertama `b.lt` (NaN →
  false), terakhir `cset le` (NaN max.y → true). Source rev
  polos terkompilasi `b.mi`/`cset ls` = kebalikan untuk
  NaN. Fix eksplisit `!(a>=b)` + `isnan(max.y)`; codegen
  -O2 terverifikasi host: b.lt/b.hi/cset vs, semantik sama
  orig.
- Fail lain (ItemData/AddItem tail, ctor list/shop,
  AssignImage, HelpText) INFERENSI artefak uninitialized
  orig; rev tidak dikembalikan ke uninit. Crash sisa HUD
  banyak yang jujur (GL/font/file/cloud/audio live) —
  tidak diklaim fixture murah.

## Kompilasi cek (host)

NDK clang++ aarch64-linux-android26, `-std=c++17
-fsyntax-only`: test_batch2_world, test_batch3_world,
test_batch5_world, test_batch_world, test_wave15_anim,
test_wave15_hud, source SpecialFX.cpp, MobileMenuFree.cpp
— semua exit 0. Satu error awal (Ret::P tidak ada) difix ke
Ret::I/Handler::ptr pola sink pointer lain.

## Untuk integrator

Regen cases.inc/ledger.inc, build APK, rerun slice ini
begitu ADB hidup. Prioritas rerun: batch3world (24 case
setup), batch5world CStreaming (4), batch2world checks1-4
(±15), hudui01 dua case, animation _v (label buffer).
Verified hanya naik dari A/B perangkat.
