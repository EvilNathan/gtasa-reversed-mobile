# Batch48 — ped frontier (ped_wave13 crash 184)

HEAD `ada8068`, verified 15.184/18.265. Basis: RESULTS.md
batch47 + jsonl `~/workspace/gtasa-results/2026-12-21-batch47/
ped_wave13.jsonl`: **390 pass / 34 fail / 184 crash /
0 timeout, 608 case**; 351 simbol terklaim, **103
never-pass** (94 ledger `reversed` + 9 `verified` di tempat
lain, 8 di antaranya grup allocator ped_w13_21), veto
in-group 0. Tidak ada klaim verified; verified hanya dari
rerun A/B integrator sesudah regen `cases.inc`. File
diubah hanya ped: `device-test/native/tests/test_wave13.cpp`,
`source/game/Peds/PedAttractor.cpp`, file ini. Tidak
commit/push/perangkat/file bersama. Catatan: lib lokal
untuk disasm hash `ab39a4ce...`, bukan target terkunci
`12527bfd...`; target tidak diubah dari slice ini.

## 1. Bug badan nyata (TERAMATI disasm + jsonl)

`CPedAttractor::SetTaskForPed` (0x59FB4C): pair baru rev
menulis `m_iSlot=-1, m_matchID=-1`. Orig disasm
0x59FC18: `mov w9,-1; str x9,[pair+0x10]` = qword
`0x00000000FFFFFFFF`, yaitu **slot=-1, matchID=0**.
Persis menjelaskan 3 fail-diff batch47 (aux pair+0x14
`orig=00 rev=ff`): `CPedAttractor::BroadcastDeparture`
(x247, pair di aux+0x3E60), manager `BroadcastArrival`
(x251/31_3) dan `RegisterPed` (x256/32_0, pair di
aux+0x3080). Fix: `pair.m_matchID = 0` + komentar
diperbarui. Pola sama sudah benar di
`PedGroupIntelligence.h:45` (slot=-1, matchID=0).

## 2. Fail `_y` aux @8 (17 case, akar compare)

Semua 17 `_y` fail identik: 4 failure (=1/iter), first
`[aux] @8 orig=a3 rev=29`, sisanya sama — termasuk
`DestroySkinArrays` (hanya `delete[]`) dan
`COctTree::operator new`, jadi diff di setup/compare,
bukan badan. Normalisasi head-lane batch47 tidak pernah
menyala: byte rendah a3/29 tidak 8-aligned sehingga
`ptrLike()` menolak lane sebelum aturan near-lib/fixture
jalan. Itu tanda lane pointer tak-aligned (string
rodata/name pointer di heap head atau di aux+8), bukan
skalar seeding fixture (aux+8 di-seed pointer aux
aligned-1024; lane head skalar tak bisa dibedakan dari
data ini saja — identitas lane BELUM TERBUKTI).

Fix `expectNorm`: (a) lane top-level tak-aligned dimask
hanya bila kedua nilai dekat alamat fungsi lib
masing-masing (pasangan skalar harus kebetulan masuk
kedua range lib); (b) loop head-lane tanpa gerbang
`ptrLike`, aturan same-arena kini wajib aligned+mapped
kedua sisi; (c) tag head terpisah `[head@off]` supaya
rerun membedakan head+8 vs aux+8 bila masih fail.
Bukan byte-mask: lane skalar tetap fail raw.

## 3. Fail geometry/popcycle (fixture degenerat, TERAMATI)

- Geometry `_x`: HitSide orig=2 rev=0, Route orig=2
  rev=0, LOS orig=false rev=true (return-only; `-1` di
  jsonl = `ptrClass(0)`). Fixture degenerat: vec/pos ped
  == pusat entity (matBuf bersama ped+entity), volume
  col-data sphere/box di origin lokal sehingga cross
  product 0 dan garis LOS mulai di dalam volume. Badan
  orig LOS cocok source rev (disasm 0x5A9AE0: negasi
  `TestLineOfSight(...,0,0)`); selisihnya di hilir
  `CCollision::TestLineOfSight` (di luar slice ped,
  kandidat bug hilir dicatat, tidak diubah) atau volume
  degenerat itu. Mode 5: matriks entity terpisah
  (30,40,3), slot vec digeser, volume col-data
  dikosongkan (count 0).
- `CPopCycle::PickARandomGroupOfOtherPeds` return
  8657 vs 8655: loop `PickGroup` overrun tabel pola
  persen (kumulatif 18 entri tak mencapai r pada indeks
  time/zone ter-seed) ke global tetangga yang layoutnya
  beda per lib. Mode 5: baris perc 25/25/25/25 di
  time/week/zone 0.

## 4. Mode-5 variant `_z` + pensiun varian superseded

`_z` (mode 5, superset mode 4) untuk **102 entry**:
94 never-pass `reversed` + 8 allocator. Seeding baru,
semua ter-gate mode>=5:

- Heap SArray data attractor/manager (dtor `free()` data
  fixture, `Add` realloc) — `CPedAttractor` dtor/
  BroadcastArrival, shelter BroadcastDeparture.
- Heap `ms_apPedTypes`/`ms_apPedStats` (Shutdown
  `delete[]` fixture; lane snapshot dikecualikan mode>=5
  karena dangling sesudah delete[]).
- Self berbentuk pair untuk `CPedTaskPair::Flush`
  (self generik: `m_pTask` int kecil → delete liar).
- IK: lane frame-data ped/obj (keyframe quat identitas,
  boneTag), frame parentless + out matrix terpisah untuk
  `GetWorldMatrix` (kinds `kk` = clump/clump, parent
  walk deref lane float + `RwMatrixTransform` engine
  null), view atomic/hierarchy/matrix-array.
- Slot dispatch engine kosong diisi stub `fakeRasterOk`
  (render-state/debug visualiser/clothes RW).
- `ms_offsets` allocator di-seed (glob baru di akhir
  kGlobs, seed/snapshot dilewati di bawah mode 5 supaya
  case lama tak berubah; kedua storage BSS writable,
  nm-verified). Glob total 0x11478 < globSnap 0x14000.
- Arg `ReducePaletteSize` colors=300 (target
  ReduceBranches tak tercapai dari arg kecil,
  `ReduceOnce` deref kandidat null kedua sisi).

Pensiun: **199 case** base/`_v`/`_x` single-symbol untuk
102 entry itu (182 crash + 17 fail batch47, 0 pass —
terverifikasi terhadap jsonl) + grup `ped_w13_21`
(8 simbol verified dari pass 2026-12-18, kini fail grup
@378 task-storage; split per-entry `_z` dengan
`ms_offsets` ter-seed adalah diskriminatornya).
`_y` dipertahankan sebagai diskriminator fix §2.
Case kini **511** (608-199+102). Risiko veto: bila `_z`
pass tapi `_y` masih fail untuk 17 entry clothes/RW,
simbolnya ter-veto ronde ini dan varian `_y` dipensiun
ronde berikut (pola batch43/47); tidak ada kehilangan
verified karena yang dipensiun tak pernah pass batch47.

Klaster crash yang mungkin tetap crash di `_z`
(diskriminator, bukan klaim): file/texture-database
(CClothes Init/Load/Rebuild, TryClothes, SetFat/Muscle,
LoadCdDirectory, RequestGeometry, GetClothesTexture,
ConstructTextures, WriteRaster, PedType Initialise/
LoadPedData, decision file loader), geometri/skin
plugin (BlendGeometry, CopyGeometry, StoreBoneArray,
CreateSkinnedClump, ConstructGeometry*), ctor/dtor/
ProcessControl subkelas ped (CPed ctor/SetModelIndex
hilir), IK hierarchy skin-clump (PointGun/PitchForSlope
membaca plugin offset hilir), group placer (spawn
hilir), DebugVisualiser render/text. Tidak ada state
palsu yang dikarang untuk file/DB/plugin itu.

## 5. Rerun + cek

- Regen `cases.inc`, run `ped_wave13` penuh (511 case).
  Fokus: 17 `_y` (apakah @8 hilang / tag `[head@...]`
  muncul), 102 `_z`, 3 attractor fail §1, geometry
  z141/z142/z148/z149/z152, popcycle z259, allocator
  z168-z175.
- Compile-check TERAMATI bersih:
  `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -fsyntax-only device-test/native/tests/test_wave13.cpp`
  dan `source/game/Peds/PedAttractor.cpp`
  (`-Isource -Isource/game`).
- Diff slice ini hanya 3 file ped di atas; perubahan
  worker lain di tree (hud/rw) tidak disentuh.
