# Batch49 — ped frontier (ped_wave13 crash 63 + fail 2)

HEAD `ae536c4`, verified 15.230/18.265. Basis jsonl
`~/workspace/gtasa-results/2026-12-21-batch48/ped_wave13.jsonl`:
**446 pass / 2 fail / 63 crash, 511 case**, 64 simbol unik
crash/fail. File diubah hanya ped:
`device-test/native/tests/test_wave13.cpp` + file ini.
Tidak commit/push/perangkat/file bersama. Disasm dari lib
lokal sha256 `98726dd7...` (offset simbol cocok ledger;
bukan target terkunci `12527bfd...`, target tidak diubah).
Tidak ada klaim verified; verified hanya dari rerun A/B
integrator sesudah regen `cases.inc`.

## Akar TERAMATI (source + disasm)

1. **Typo mangling Flush**: seeding pair-shaped self untuk
   `CPedTaskPair::Flush` memakai literal
   `_ZN11CPedTaskPair5FlushEv`, mangling aslinya
   `_ZN12...`. Seeding tak pernah jalan, self generik
   `m_pTask` int kecil di-delete (disasm 0x59F848
   `ldr x0,[x19,#8]`, vtable slot 1). Literal diperbaiki.
2. **BroadcastDeparture fail** `[self][head@64]` diff @26
   `orig=60 rev=00` = padding pair +0x1A dari salinan
   stack pair baru di `SetTaskForPed` (7 byte tak
   terinisialisasi, sudah dicatat di `PedAttractor.cpp`).
   Mode 6 men-seed pair kedua identik sehingga re-task
   update di tempat, tanpa salinan stack.
3. **CPedType::Shutdown sig6**: disasm 0x5C077C
   `sub x0,x8,#8; b operator delete[]`. Array heap mode 5
   hasil `calloc` tanpa cookie `new[]`, jadi `delete[]`
   membebaskan ptr-8. Mode 6 mengalokasi dengan slot
   cookie (ptr = base+8), juga untuk `ms_apPedStats`.
4. **IK + geometri clothes**: `GetAnimHierarchyFromSkinClump`
   berjalan di daftar atomic clump (head clump+0x10, node
   atomic+0x60; disasm 0x2BA020) yang kosong, hierarchy
   null masuk `RpHAnimIDGetIndex` (`ldr [x0,#4]`,
   0x255BE8). `BlendGeometry`/`CopyGeometry`/
   `StoreBoneArray` sama-sama dapat atomic null dari
   `GetAtomicWithName`, dan `GetFrameNodeName` mengembalikan
   null selama offset plugin node-name (orig .bss
   0xC885C0) 0, sehingga `strcasecmp` crash. Mode 6
   men-seed daftar atomic, offset plugin skin/hanim
   (`_rpSkinGlobals` +4/+8; disasm
   `RpSkinAtomicGetHAnimHierarchy` 0x25DE8C), `ClumpOffset`,
   offset node-name (orig di base+0xC885C0, rev by-name),
   nama frame (`test`/`normal`), lane geometry/skin/
   mesh-header/triangle/material, verts/normals/texcoords/
   bone indices/weights.
5. **Dispatch engine RW**: `RwRenderStateSet` butuh
   engine[0] != 0 dan slot +0x30 (disasm 0x27D668);
   keduanya kosong sehingga masuk jalur `_rwerror`.
   Slot malloc/free +0x248/+0x250 berisi `fakeRasterOk`
   yang mengembalikan 1 sebagai pointer. Mode 6 mengisi
   engine[0], +0x30, dan stub malloc/free asli.
6. **Jalur guard dangkal**: `CCivilianPed::ProcessControl`
   `CharCreatedBy==3` return dini; placer dengan semua
   `ms_activeGroups` terisi sehingga `AddGroup` gagal;
   `CPedGroups::Process` tanpa grup aktif +
   `OnAMissionFlag` 0; grup kosong untuk
   `CPedGroup::Process`; slot nonaktif untuk
   `Remove/UnloadDecisionMaker`; `GetGrpDMName` indeks 0
   (array 1 entri, arg int kecil overrun); `GetClothesTexture`
   key 0 (key tak dikenal membuat `idName` null lalu
   `strlen(null)`); `ConstructGeometryArray` semua model
   key 0; ped pool scanner diberi intelligence dan byte
   `ms_userLists[-1]` dinolkan (`CScripted2dEffects::GetIndex`
   mengembalikan -1 untuk effect non-scripted, disasm
   0x6C0C18); global direktori `CFileMgr` dinolkan agar
   loader decision yang file-nya hilang return false
   bersih; arg atomic asli untuk `CloneAtomicToFrameCB`/
   `FindAtomicFromNameCB` + `pNastyClump` menunjuk clump
   fixture; limb `RotateTorso` float yaw/pitch asli;
   slope/roll IK di dalam band no-op (crash-nya di baca
   hierarchy/clump-data di awal `PitchForSlope`, sebelum
   guard).
7. **CPopCycle::PickPedMIToStreamInForCurrentZone** hanya
   punya case base/`_v` (crash); fix baris persen mode 5
   tak pernah teruji untuknya. Kini dapat case mode 6.

## Varian `_q` mode 6

64 case `_q` (mode 6, superset mode 5) untuk 64 simbol
crash/fail, menggantikan 65 case base/`_v`/`_z` mereka
(0 pass di batch48): **510 case** (511-65+64). Glob baru
mode-6-only di akhir `kGlobs` (seed/snapshot dilewati di
bawah mode 6, pola `ms_offsets` batch48): `_rpSkinGlobals`
0x70, `ClumpOffset`, `ms_userLists` 0x900 +
`ms_effectSequenceTaskIDs` 0x100, direktori `CFileMgr`,
`_ZL13gPluginOffset`, `pNastyClump`, `OnAMissionFlag`.
Total glob 0x12010 < `globSnap` 0x14000; `globs[160]`.

Klaster yang mungkin tetap crash di `_q` (diskriminator,
bukan klaim): file/texture-DB/streaming (`CClothes`
Init/LoadClothesFile/Rebuild*, `TryClothes`,
`SetFatStat`/`SetMuscleStat`, `CPedType`
Initialise/LoadPedData, `LoadEventIndices`,
`LoadCdDirectory`, `CreateSkinnedClump`,
`ConstructPedModel`, `ConstructTextures`,
`RequestGeometry`, `WriteRaster`, `PreInstanceClump`),
ctor/dtor/`ProcessControl` subkelas ped (audio/weapon/
intelligence pool hilir), `BroadcastArrival` sig6
(akar BELUM TERBUKTI), `ConstructGeometryAndSkinArrays`
(`RpGeometryCreate` hilir). Tidak ada state palsu yang
dikarang untuk file/DB/plugin itu.

## Rerun + cek

- Regen `cases.inc`, run `ped_wave13` penuh (510 case).
  Fokus: 64 `_q`, terutama q229 Flush, q247/q258
  BroadcastDeparture, q232 Shutdown, q204-q208 IK,
  q317/q318/q326/q343 geometry, q260 PopCycle, q344
  SetRenderStates, q283/q289 group process, q285-q288
  placer, q15 scanner, q43/q45/q46/q48 decision.
- Compile-check TERAMATI bersih (host clang++ 23,
  `-O2 -std=c++17 -fPIC -fsyntax-only
  device-test/native/tests/test_wave13.cpp`, exit 0;
  sysroot Android tidak ada di VM ini sehingga target
  aarch64-android tidak bisa dicek lokal).
- Cek mekanis: 510 `DT_TEST`, 64 `_q`, tanpa nama case
  duplikat, simbol case cocok entri `kEntries`.
- Diff slice ini hanya 2 file ped di atas; perubahan
  worker lain di tree tidak disentuh.
