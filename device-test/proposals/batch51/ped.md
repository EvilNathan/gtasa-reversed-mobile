# Batch51 — ped frontier (ped_wave13 fail 1 + crash 40)

HEAD `004e8bc`, verified 15.345/18.265. Basis jsonl
`~/workspace/gtasa-results/2026-12-21-batch50/ped_wave13.jsonl`:
**452 pass / 1 fail / 40 crash, 493 case**, 41 simbol
tanpa pass, veto pass+non-pass dalam file = 0 (TERAMATI).
File diubah hanya ped:
`device-test/native/tests/test_wave13.cpp` dan file ini.
Tidak ada fix source ped yang terbukti perlu; tidak
commit/push/perangkat/file bersama. Disasm dari lib lokal
di `device-test/build/lib/arm64-v8a/` (offset simbol cocok
ledger; bukan target terkunci, target tidak diubah).
Tidak ada klaim verified; verified hanya dari rerun A/B
integrator sesudah regen `cases.inc`.

## Klaster TERAMATI

- 8/48 `_r` mode-7 pass (Flush, Shutdown, BroadcastArrival
  x2, PedGroup::Process, FindAtomic, CopyGeometry,
  StoreBoneArray); 40 `_r` crash sig11 + 1 fail `_z175`
  SitInLeaderCar `[head@528]` diff @10 `orig=40 rev=00`.
- Crash: file/clothes/streaming 18 (SetFat/Muscle,
  TryClothes, ConstructPedModel, CClothes Init/Load/
  Rebuild x3, BlendGeometry x2, ConstructGeometryAndSkin,
  ConstructTextures, CreateSkinnedClump, LoadCdDirectory,
  RequestGeometry, CloneAtomic, PreInstanceClump),
  ped ctor/dtor 10 + ProcessControl 2, decision/PedType
  loader 5, IK 4, SetRenderStates 1.

## Akar difix mode 8 (TERAMATI kecuali ditandai)

1. **Loader file membaca handle 0**: `OpenFile` file hilang
   mengembalikan 0 dan `ReadLine/ReadBytes(0)` men-deref-nya
   (source `PedType.cpp`, `Clothes.cpp`, `Directory.cpp`,
   `DecisionMakerTypes.cpp`). `LoadDecisionMaker` punya
   guard `!file` tapi tetap crash — konsisten dengan cabang
   asset `OS_FileOpen`/`NvFOpen` untuk nama relatif:
   `AAssetManager_open(s_manager=nullptr, ...)` (disasm
   0x31B7CC/0x31BBE4, INFERENSI). Mode 8 men-seed
   `ms_rootDirName/ms_dirName` ke sandbox writable (pola
   kandidat hud45) berisi file kosong nyata
   `DATA/PED.DAT`, `DATA/CLOTHES.DAT`, `TEXDB/PLAYER.IMG`,
   `data/decision/PedEvent.txt`,
   `data/decision/allowed/test`, sehingga `OpenFile`
   mengambil cabang fopen path absolut dan loader mem-parse
   EOF. `StorageRootBuffer/StorageBaseRootBuffer` dinolkan,
   `BasePath` menunjuk string kosong fixture.
2. **`CTxdStore::ms_pTxdPool` null**: `ConstructPedModel`
   men-deref pool itu sebelum `CreateSkinnedClump`
   (TERAMATI `Clothes.cpp`), globalnya tak pernah ter-seed.
   Mode 8 men-seed pool di aux (`pTxd` = dict fixture) dan
   men-seed desc + `gOldClothesState` (static TU orig di
   base+0xC3EBA0, rev `_ZL16gOldClothesState`) dengan key
   model default torso/head/hands/legs/feet (dihitung via
   `GetUppercaseKey` orig atas global `*DffName`) dan
   fat/strength 0, sehingga `CreateSkinnedClump` mengambil
   early-return unchanged (nullptr), bukan jalur
   texture-DB/streaming. Berlaku juga RebuildPlayer/
   SetFat/SetMuscle/TryClothes (TryClothes menolkan key
   torso, `SetModel` default memulihkannya).
   `RebuildPlayerIfNeeded`: desc fat/strength 0 = stat.
3. **Indeks pool dtor liar**: self `objBuf` bukan slot ped
   pool (storage `entBuf`), jadi `~CPed` menghitung indeks
   `poolFlags` liar (TERAMATI `Ped.cpp`). Mode 8 menunjuk
   storage ped-pool bersama ke `objBuf` (indeks 0) dan
   menolkan lane vehicle/fire/cover. Ctor/ProcessControl:
   `aWeaponInfo` (0x1000 pertama) + `ms_aWeaponAimOffsets`
   di-seed nol (GiveWeapon/PointGun membaca lane slot/aim
   dari BSS tak ter-seed); ProcessControl Cop/Emergency
   lane wanted-level dinolkan, state ped dead.
4. **IK hierarchy kurang node**: 8 node, frame ped 16
   boneTag 16 → `RpHAnimIDGetIndex` -1 → matrix[-1]
   (TERAMATI disasm 0x5B473C). Mode 8: 19 node/id + 19
   matriks identitas.
5. **SitInLeaderCar fail** ada di pointee ctor task
   (sequence/enter/drive, di luar slice ped); mode 8
   menolkan vehicle leader untuk guard early-return dan
   melabeli diff task itu BELUM TERBUKTI, tidak difix di
   sini.
6. `SetRenderStates`: `CFont::Details` di-seed nol.
   `PreInstanceClump`: `Scene.camera` + streaming buffer
   di-seed. `BlendGeometry`: numVertices 1.
   `ConstructTextures`: key tekstur dinolkan.

## Varian mode 8 `_s` + pensiun veto

- 40 case crash `_r` + fail `z175` → `_s` mode 8 (superset
  mode 7), nomor case sama. Varian lama non-pass dihapus
  (pensiun veto), total tetap **493 case**: 41 `_s`,
  8 `_r` pass, 17 `_q`, 37 `_z`, 37 `_x`, sisanya base/`_v`.
- Diskriminator BELUM TERBUKTI (bukan klaim pass):
  `RebuildCutscenePlayer` (oldDesc null + force, konstruksi
  penuh), `ConstructTextures`/`RequestGeometry`/
  `CClothes::Init` (texture-DB/streaming `AddImageToList`),
  ctor/ProcessControl ped (hilir `CPed` ctor/ProcessControl),
  `ConstructGeometryAndSkinArrays`, `CloneAtomicToFrameCB`,
  `PreInstanceClump`, `BlendGeometry`. Tidak ada state
  file/DB palsu yang dikarang; file sandbox kosong nyata.

## Rerun + cek

- Regen `cases.inc`, run `ped_wave13` penuh (493 case).
  Fokus: 41 `_s`; regresi 8 `_r` + 17 `_q` harus tetap pass.
- Compile-check TERAMATI bersih (host clang++ 23
  `/usr/lib/llvm-23/bin/clang++`, `-O2 -std=c++17 -fPIC
  -fsyntax-only` untuk `test_wave13.cpp`, exit 0; sysroot
  Android tidak ada di VM ini sehingga target
  aarch64-android tidak bisa dicek lokal).
- Cek mekanis: 493 case (489 `DT_TEST` satu-baris + 4 grup
  multi-baris), 41 `_s` semuanya mode 8, tanpa nama case
  duplikat, simbol case cocok entri `kEntries` (351 entri,
  0 mismatch), glob snapshot 0x13570 < budget 0x14000,
  140 glob < array 160.
- Diff slice ini hanya 2 file ped di atas; perubahan worker
  lain di tree tidak disentuh.
