# Batch62 vehicle

Basis: HEAD `67acde9`, verified 15.821/18.265.
Batch61: `vehicle_wave14` 518 pass / 7 fail /
174 crash / 4 timeout (703 case). Tidak ada klaim
verified di sini; verified hanya dari rerun A/B di
perangkat oleh integrator sesudah regen `cases.inc`.
`libGTASA.so` lokal untuk disasm ber-hash
`ab39a4ce...`, bukan target terkunci `12527bfd...`;
target tidak diubah. Tanpa commit/push/perangkat/
file bersama/samptest (baca saja untuk disasm).

## Triase batch61 (TERAMATI dari jsonl)

- 405 entry: 394 all-pass, 6 pass-tapi-terveto,
  5 belum pernah pass.
- Mode 18 (`_am`, 11 case): 5 pass (AddUpgrade
  e221, AddVehicleUpgrade e222,
  CreateReplacementAtomic e241,
  CreateUpgradeAtomic e242, QuadBike PreRender
  e373 — akar batch61 terbukti), 6 crash
  (SearchLight e127, SkipStation e209,
  AddReplacementUpgrade e219, Bike PreRender
  e336, GenerateHeli e354, CreateMissionTrain
  e380). Bike PreRender `_ah` kini pass (fix
  Bike.cpp batch61 terbukti); QuadBike PreRender
  pass di 8 varian.
- Pensiun veto: 95 varian non-pass dari 6 simbol
  terveto (e221/e222/e241/e242 hanya `_am` pass,
  e336 hanya `_ah`, e373 8 varian pass)
  dipensiunkan (703-95=608). Varian pass
  dipertahankan.
- 5 belum pass dapat varian mode-19 `_an`:
  e127/e209/e219/e354/e380. Case 608 -> 613.

## Akar masalah (label jujur)

- TERAMATI (akar tunggal semua crash `_am`):
  lane seed-30 `renderQueue` batch61 salah level
  pointer. `renderQueue` adalah `RenderQueue*`
  (0x89A238; rev RenderQueue.h:171), bukan struct
  0x430. GlobDef size 0x430 membuat `seedGlobals`
  memset 0x430 byte di `&renderQueue`, menimpa
  global tetangga termasuk `RwEngineInstance` di
  +0x120 (0x89A358) yang sudah di-set seed 28,
  dan `*renderQueue` sendiri tetap null. Jalur
  crash per simbol: SearchLight
  `RwIm3DTransform` 0x275D54 deref engine null;
  AddReplacementUpgrade jalur uniknya
  `CreateReplacementAtomic(wheel=false)` ->
  `RwFrameDestroy` 0x26FD08 memanggil free fn di
  engine+0x270 (keluarga upgrade lain pass karena
  root sudah dirty, insert dirty-list engine
  dilewati); SkipStation `LoadScene` ->
  `FlushChannels` 0x396D1C deref
  `*renderQueue+0x420` null; GenerateHeli/
  CreateMissionTrain ctor RwMatrixCreate deref
  engine null; Bike PreRender `_am` crash padahal
  `_ah` pass (engine hanya tertimpa di mode>=18).
  5 `_am` yang pass tidak deref engine/queue.
- Fix (fixture saja, bukan source Vehicles):
  GlobDef `renderQueue` size 0x430 -> 8; struct
  queue 0x430 dibangun di `workBuf+0x400`
  (multiThread=1 di +0x3E8 melewati Process,
  useMutex=0 di +0x3E9 tanpa mutex,
  queueEnd/mainPointer/mainWorkPointer di atas
  cursor `workBuf+0x900`, queueEnd cursor+0x800
  agar FlushChannels tidak memanggil
  RenderQueue::Flush), `*renderQueue` = struct.
  Ini mengubah seeding mode 18 juga (lane crash
  `_am` + lane snapshot menyusut dari nol
  ter-clobber ke pointer); tidak ada klaim pass
  `_am` yang membaca renderQueue/BSS ter-clobber,
  jadi risiko regresi dinilai rendah — BELUM
  TERBUKTI sampai rerun integrator.
- INFERENSI lane mode-19: seed-31 global
  `currArea=1` (melewati ekor LoadScene
  zone-vehicle + StreamCopModels), `frameTKList`
  dinolkan (list deinit plugin RwFrameDestroy
  kosong dua sisi), `_rxExecCtxGlobal` dinolkan;
  `seedVariant19` SkipStation Players[0]=null
  (melewati FindPlayerCoors +
  ManageAllPopulation). Simbol lain tanpa lane
  tambahan: fix renderQueue adalah satu-satunya
  perubahan yang berdasar disasm.
- BELUM TERBUKTI: ekor sesudah akar beres —
  SkipStation ekor streaming/world/population
  (LoadIpls/AddModelsToRequestList/radar/
  path-nodes/InstanceLoadedModels), GenerateHeli/
  CreateMissionTrain ekor world/population,
  SearchLight ekor corona/LOS, AddReplacement
  deinit plugin frame. Mungkin crash berikutnya
  muncul di sana; tidak dikarang lane-nya.
- Tidak ada fix source `source/game/Vehicles/*`:
  akar terbukti di fixture test, bukan source.

## File diubah

- `device-test/native/tests/test_wave14.cpp`:
  header batch62, fix seed-30 renderQueue,
  seed-31 global mode>=19, `seedVariant19` +
  gerbang mode>=19 di runEntry, pensiun 95
  DT_TEST veto, 5 DT_TEST `_an`. Seeding/argumen
  mode<18 tidak berubah.
- `device-test/proposals/batch62/vehicle.md`
  (file ini).

Syntax-check: `aarch64-linux-android26-clang++
-std=c++17 -fsyntax-only -Isource
-Idevice-test/native` (NDK 26.2.11394342) exit 0.

## Delta case & plafon

- Case: 703 -> 613 (-95 pensiun veto, +5 `_an`).
- Plafon: 405/405 entry; potensi +11 verified
  (6 veto terbuka + 5 baru) bila semua pass di
  rerun A/B integrator. Bukan klaim verified
  dari worker ini.
