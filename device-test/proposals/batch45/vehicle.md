# Batch45 vehicle — akar hilir crash mode-4 `_y` (43 case ctor/dtor)

HEAD mulai `3d981ae`, verified 14.952/18.265. Batch44 `vehicle_wave14`:
282 pass / 49 fail / 599 crash; tepat 43 case `_y` semuanya crash
(signal 11). Slice ini membuka tiga akar hilir, semuanya di fixture
`test_wave14.cpp` — tidak ada badan reversed yang terbukti salah, jadi
tidak ada source yang diubah. Semua fix digerbangi mode ≥4; perilaku
case lama (base/`_v`/`_w`/`_x`) tidak berubah.

## Akar 1 — trigger `runEntry` men-null-kan lane yang baru di-arm (23 case)

**TERAMATI.** `runEntry` memanggil `seedVariant4` (mode ≥4) yang untuk
dtor/DeleteRwObject meng-arm empty-clump lane (`self+0x20 = clumpBuf`,
atomic list self-linked, type byte 0). Sesudah itu blok targeted trigger
tanpa syarat mode men-null-kan `self+0x18` **dan** `self+0x20` untuk
ctor, dtor D1/D2, dan DeleteRwObject. Jadi lane batch44 tidak pernah
sampai ke badan fungsi:

- `CVehicle::DeleteRwObject` orig `0x6A569C`: `ldr x0,[x19,#0x20]`
  tanpa `cbz`, langsung `RpClumpForAllAtomics(nullptr)`.
- `CVehicle::~CVehicle` orig `0x6A5420` meng-inline jalur yang sama
  (`RpClumpForAllAtomics` di `0x6A5468`).

Ini menjelaskan persis 22 dtor + `CVehicle::DeleteRwObject` tetap crash
di batch44 meski lane-nya sudah dibuat.

**Fix:** mode ≥4 dtor/DeleteRwObject tidak lagi men-null-kan
`self+0x20`. `self+0x18` (`m_pMat`) tetap null (matBuf bukan
`CMatrixLink`). Ctor tetap men-null-kan `m_pRwObject`
(`CreateRwObject` yang mengisinya). Mode <4 tidak berubah.

Ekor dtor sesudah fix dianalisis aman dari disasm orig + lane fixture
(empty clump, type byte 0 sehingga tidak ada `RpClumpDestroy` memori
fixture, fake CTxdStore pool untuk `RemoveRef`, driver/passenger/fire
null, audio Terminate tergerbang byte yang di-zero seed) — **BELUM
TERBUKTI** sampai rerun perangkat.

## Akar 2 — `m_pAudioEventVolumes` null di audio Initialise (20 ctor)

**TERAMATI.** Semua 10 subclass ctor mencapai
`CAEVehicleAudioEntity::Initialise` (langsung atau lewat
`CAutomobile`/`CBike`). Orig `0x48928C` di `0x489444` membaca
`m_pAudioEventVolumes[0x4D]` (signed byte) tanpa null-check; relokasi
GOT `0x84A128` → `_ZN14CAEAudioEntity20m_pAudioEventVolumesE` di BSS
`0xC55B70`, jadi null di proses test. Global ini tidak ada di `kGlobs`,
tidak pernah di-seed. Source reversed sama persis
(`AEVehicleAudioEntity.cpp`: `m_fEventVolume = (float)m_pAudioEventVolumes[0x4D]`,
definisi `= nullptr` di `AEAudioEntity.cpp`) — perilaku asli, bukan bug
reversed; runner fork-per-case jadi tidak bisa mengandalkan case lain
mengisinya.

**Fix:** seed global baru 27, mode ≥4 saja: pointer ke lane
`auxBuf+0x3E00` (0x100 byte, di-zero-kan). Nilai byte deterministik dan
sama di kedua sisi; ini bukan klaim nilai tabel asli. Snapshot compare
aman: pointer kedua sisi terklasifikasi ke offset aux yang sama oleh
`expectNorm`.

## Akar 3 — `RwEngineInstance` null di RwMatrixCreate/Destroy/Transform

**TERAMATI.** `RwEngineInstance` (orig `0x89A358`, BSS) juga null di
proses test, tetapi:

- `RwMatrixCreate` orig `0x27F260`: fn pointer di `engine+0x268`,
  argumen `*(engine+globalsOffset)`; `RwMatrixDestroy` `0x27F220`:
  fn di `engine+0x270`. Dipakai `CVehicleModelInfo::GetWheelPosn`
  untuk plane (`m_vehicleType==4`, arg false) — jalur ctor `CPlane`
  dan base `CAutomobile(...,1)` untuk heli/plane.
- `RwMatrixTransform` orig `0x27EDE0` combine ≠0: mult fn di
  `engine+globalsOffset+0x10`. Dipakai `FrameMatrixTo` bike/bmx
  (ctor bike menyetel line0 z sentinel lalu `SetupSuspensionLines`),
  support-frame walk trailer, dan plane `GetWheelPosn`.
  `globalsOffset` = 0 di kedua lib (orig matrixModule BSS, rev static).

**Fix:** seed global baru 28, mode ≥4 saja: fake engine block 0x300
byte per sisi (`g_engineBuf[2]`, isi identik) dengan mult fn di `+0x10`,
alloc fn di `+0x268`, free fn di `+0x270`. Alloc mengembalikan satu
buffer matriks fixture bersama (pasangan Create/Destroy selalu nested
di dalam satu call), free no-op, mult fn adalah rumus RenderWare
MatrixMultiply yang sama dengan rev `RwMatrix.cpp` plus pad lane
di-zero-kan agar salinan temp transform deterministik. Fn yang sama
dipakai kedua sisi — ini lane plugin engine, setara menyemai global
yang sama. Snapshot compare: pointer engine kedua sisi lolos jalur
`mapped()` head-compare `expectNorm` (isi head identik).

## Yang belum terbuka — BELUM TERBUKTI

Entry `SetupSuspensionLines` sendiri (automobile/bike/monster/quad/
trailer) crash di semua varian lama. Sebagian terjelaskan: trailer
(transform support-frame → akar 3), monster base–`_x`
(`CMemoryMgr::Free` array fixture; lane disk batch44 hanya mode ≥4),
bike ctor (transform → akar 3). Tetapi entry automobile/quad/bike
biasa belum ketemu akar pastinya dari disasm/source: lane frame
hierarchy, col model/line, dan pHandling tampak valid, dan
`SetupModelNodes`/`GetComponentWorldPosition` pass membuktikan sebagian
jalur frame bekerja. Konsekuensi untuk ctor `_y`:

- Keyakinan tertinggi: 23 dtor/DeleteRwObject (akar 1) + ctor
  `CAutomobile`/`CBoat`/`CTrain` C1/C2 (akar 2; automobile mode ≥3
  argumen setup-suspension = 0, boat/train tidak memanggil
  SetupSuspensionLines) = **29 simbol**.
- 14 ctor sisanya (bike, bmx, heli, monster, plane, quad, trailer
  C1/C2) bergantung lane `SetupSuspensionLines`/`GetWheelPosn` di
  fixture `_y`; akar 2+3 menutup crash yang terbukti di jalur itu,
  tetapi pass penuh belum terbukti.
- Pass juga bergantung diff state retained-seed sesudah crash hilang;
  crash→fail-diff tetap kemajuan, bukan verified.

## File diubah

- `device-test/native/tests/test_wave14.cpp` saja:
  - komentar header batch45;
  - helper fake engine (`g_engineBuf`, `g_fakeMatrix`,
    `fakeMatrixAlloc/Free/Mult`);
  - `kGlobs` +2 entri seed 27/28, gate mode ≥4 di `seedGlobals` dan
    `snapshotGlobals` (pola seed 25/26);
  - trigger `runEntry`: mode ≥4 dtor/DeleteRwObject mempertahankan
    `m_pRwObject`.
- Laporan ini: `device-test/proposals/batch45/vehicle.md`.
- Tidak menyentuh CMakeLists, ledger/*, docs/PROGRESS.md, README,
  docs/TARGET.md, samptest. Tidak commit/push.

Compile-check: `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
-fsyntax-only device-test/native/tests/test_wave14.cpp` (NDK
26.2.11394342, `PATH=$HOME/toolchain/jdk17/bin:$PATH`) — **lolos**.

Catatan target: lib samptest yang dibaca untuk disasm berhash
`ab39a4ce…`, berbeda dari hash terkunci di `docs/TARGET.md`
(`12527bfd…`); sesuai catatan batch42 di RESULTS.md, target tidak
diubah dari slice ini.

## Case yang wajib rerun

Regen `cases.inc` oleh integrator bila diperlukan, lalu
`vehicle_wave14` penuh. Fokus 43 case `_y`:

- Ctor: `veh_w14_e4_y e5_y` (Automobile), `e72_y e73_y` (Bike),
  `e96_y e97_y` (Bmx), `e105_y e106_y` (Boat), `e120_y e121_y` (Heli),
  `e133_y e134_y` (MonsterTruck), `e144_y e145_y` (Plane),
  `e158_y e159_y` (QuadBike), `e169_y e170_y` (Trailer),
  `e182_y e183_y` (Train).
- Dtor: `e69_y e70_y`, `e94_y e95_y`, `e102_y e103_y`, `e117_y e118_y`,
  `e131_y e132_y`, `e140_y e141_y`, `e156_y e157_y`, `e166_y e167_y`,
  `e179_y e180_y`, `e210_y e211_y`, `e320_y e321_y` (CVehicle).
- `e245_y` (`CVehicle::DeleteRwObject`).

Juga perhatikan case lama tidak berubah status (fix digerbangi
mode ≥4), terutama `SetupSuspensionLines` (e58/e92/e139/e165/e178
semua varian) dan `SetModelIndex` — bila entry SetupSuspensionLines
tetap crash, itu akar terpisah di luar 43 case ini.

## Klaim yang mungkin naik

Maksimum **43 simbol** (20 ctor + 22 dtor + DeleteRwObject), dengan
29 di antaranya berkeyakinan tertinggi seperti di atas. Verified hanya
naik dari A/B perangkat oleh koordinator; syntax-check dan analisis
ini bukan bukti verified.
