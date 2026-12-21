# PED batch54 — mode 11 (`_w`) untuk 21 non-pass batch53

HEAD `65cd788`, verified 15.452/18.265. Frontier batch53
(TERAMATI `~/workspace/gtasa-results/2026-12-21-batch53/ped_wave13.jsonl`):
**472 pass / 20 crash / 1 timeout, 493 case**. Mode 10 membuka 8 case
(IK `u205–u208`, BlendGeometry `u317/u318`,
ConstructGeometryAndSkinArrays `u323`, RequestGeometry `u341`);
kedelapannya tetap mode 10. 21 non-pass `_u` → **`_w` mode 11**
(superset mode 10), nomor case sama, total tetap 493. Tidak ada klaim
verified dari slice ini; verified hanya rerun A/B integrator sesudah
regen `cases.inc` (file bersama, tidak disentuh).

File diubah slice ini: `device-test/native/tests/test_wave13.cpp`,
`source/game/Peds/PedDebugVisualiser.cpp` (bug nyata, di bawah), dan
proposal ini. Disasm dari lib lokal
`device-test/build/lib/arm64-v8a/libGTASA.so`
(sha256 `ab39a4ce…`), **bukan** target terkunci.

## Akar masalah dan perbaikan

### 1. Rebuild cluster + ctor ped — `ms_rwObjectInstances` nol (TERAMATI source)

Case: `w9` SetFatStat, `w10` SetMuscleStat, `w244` TryClothes,
`w313` CClothes::RebuildPlayer, ctor `w16/w17/w21/w22/w52/w53`.

CreateSkinnedClump early-return untuk cluster ini (INFERENSI kuat:
desc/oldDesc sama sesudah RefreshFatAndMuscle/SetModel default), jadi
jalur crash berikutnya `CPed::Dress` → `SetModelIndex` →
`CEntity::CreateRwObject` → `CStreaming::AddEntity`.
`ms_rwObjectInstances` belum pernah di-seed (BSS nol):
`GetFirstFreeLink()` mengembalikan null
(`m_firstFreeLink.m_pNext` 0 ≠ `&m_lastFreeLink`), lalu evict loop
deref `m_lastLink.m_pPrev == null` → signal 11. Ctor ped kena jalur
yang sama lewat SetModelIndex-nya.

Mode 11 seed (glob baru 81/83/84, hanya mode ≥11):

- `ms_rwObjectInstances` (0x68): bentuk Init2 lengkap — sentinel
  first/last + firstFree/lastFree terhubung, 8 link store bebas di
  `objBuf+0xF000` berantai prev/next, `m_pStore` menunjuk sana.
- `pCurrentRenderLink` = null per side/iter (TU static: orig
  base+0x972E98, rev `_ZL18pCurrentRenderLink`; disimpan/direstore
  di Guards).
- `ms_listMovingEntityPtrs` = null (head basi berisi node heap bocor
  dari case/iter sebelumnya).
- Head list peds repeat-sector 0x3B/0x3C/0xBB/0xBC di-nol-kan per
  side/iter (sektor 59–60 kedua sumbu, mencakup posisi fixture dan
  ctor di origin; node lama bocor, tidak di-free — ini setup fixture,
  bukan klaim perilaku game).
- `ms_numAnimBlocks` = 0 dan entri streaming 25574 di-Init per
  side/iter (RequestMotionGroupAnims → GetAnimationBlockIndex -1 →
  SetModelIsDeletable(25574)).

Hilir Dress/SetModelIndex/AddAnimation/GiveAssociations sesudah
AddEntity diperkirakan relatif aman dari pembacaan source (INFERENSI),
tetapi tetap diskriminator BELUM TERBUKTI sampai rerun. Audio/
intelligence ctor, GetDefaultCopModel, dan dtor
(`w18/w19/w26/w27`: ClearWeapons, intelligence dtor,
`~CPhysical`→DeleteRwObject/RpClumpDestroy plugin) serta
ProcessControl (`w271/w272`: audio service, intelligence
ProcessFirst, physics) juga BELUM TERBUKTI — mode 11 hanya membuka
gerbang AddEntity-nya.

### 2. ConstructTextures — list dict nol (TERAMATI disasm)

Case `w325` (+ material cutscene `w312`). Arg dict mode 10 adalah
`clumpBuf+0x300`, tetapi list `texturesInDict` di `dict+0x10/+0x18`
nol. `RwTexDictionaryAddTexture` orig `0x274120` membaca
`dict+0x10` lalu menulis lewat head list → crash saat
AddPlayerTexture pertama. Mode 11 seed list kosong self-linked
(`dict+0x10 = dict+0x18 = dict+0x10`) hanya untuk
ConstructTextures dan RebuildCutscenePlayer (lane itu di luar objek
clump fixture, tidak di-seed untuk case mode 11 lain).

### 3. RebuildCutscenePlayer timeout — freelist satu blok (INFERENSI kuat)

Case `w312` (timeout 10 dtk), `w297` CloneAtomicToFrameCB,
`w301` PreInstanceClump ikut terbantu. `fakeFreeListAlloc`
mengembalikan satu blok statik yang sama untuk setiap alokasi RW,
sehingga frame/atomic/clump/texture hasil create di
CreateSkinnedClump berbagi alamat yang sama
(RwFrameAddChild self-child/self-loop → walk tidak terminate).
Mode 11 memakai ring 256 blok berbeda × 0x400 (lane plugin clump di
+0x300), counter di-reset per side/iter tepat sebelum pemanggilan
fungsi supaya urutan alamat orig/rev sama; mode ≤10 tetap satu blok
lama. Bila jumlah/urutan alokasi orig vs rev berbeda, alamat bergeser
dan tercatat fail — diskriminator sah, tidak disembunyikan.
Stream write/destroy/read (PreInstanceClump) dan plugin-registry
copy (CloneAtomic) tetap BELUM TERBUKTI; tidak ada seed registry
yang diinvent.

### 4. SetRenderStates — bug nyata rev CRGBA (TERAMATI disasm) — DIFIX

Case `w344`. `source/game/Peds/PedDebugVisualiser.cpp` mendeklarasikan
`Font_SetColor(uint32)`/`Font_SetDropColor(uint32)` dengan klaim
"passed by value in a register". Disasm orig SetRenderStates
`0x5a5b98`: CRGBA di-ctor ke stack lalu `add x0, sp, #8` / `mov x0, sp`
sebelum call — CRGBA dilewatkan lewat pointer (invisible reference,
karena punya user-declared ctor); SetDropColor `0x6cf0f0` membaca byte
dari `[x0]`. Rev melewatkan nilai warna uint32 sebagai pointer →
deref alamat warna → crash. Fix: deklarasi `const void*`, call
`&colour`/`&dropColour`, komentar diperbaiki.
`PlayerPed.cpp` sudah benar (`void*`), tidak disentuh; grep pola sama
di `source/game/Peds/*.cpp` tidak menemukan yang lain.

## Varian dan regresi

- 21 `_w` mode 11: 9, 10, 16, 17, 18, 19, 21, 22, 26, 27, 52, 53,
  244, 271, 272, 297, 301, 312, 313, 325, 344.
- 8 `_u` pass tetap mode 10: 205–208, 317, 318, 323, 341.
- Glob: 160/160 entri, snapshot 0x139E0 < budget 0x14000 (cek
  mekanis). Glob seed ≥81 di-skip untuk mode <11.
- Fokus rerun integrator: 21 `_w` + regresi 8 `_u` mode 10 dan case
  mode ≤9 yang memakai fakeFreeListAlloc (ring hanya aktif mode ≥11,
  counter/enable di-set ulang tiap side/iter di runEntry).

## Verifikasi lokal (tanpa perangkat)

- `clang++ -O2 -std=c++17 -fPIC -fsyntax-only` lolos untuk
  `test_wave13.cpp` dan `PedDebugVisualiser.cpp` (2 warning
  offsetof lama di Placeable.h, bukan dari perubahan ini).
- Cek mekanis: 493 case, tidak ada nama duplikat, 21 `_w` semuanya
  mode 11, 8 `_u` mode 10, glob 160 entri / 0x139E0 byte.
- Tidak commit/push/perangkat/file bersama. Perubahan worker lain di
  tree tidak disentuh.
