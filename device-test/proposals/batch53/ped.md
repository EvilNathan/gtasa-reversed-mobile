# Batch53 — ped frontier (ped_wave13 crash 28 + timeout 1)

HEAD `5dafaf5`, verified 15.433/18.265. Basis jsonl
`~/workspace/gtasa-results/2026-12-21-batch52/ped_wave13.jsonl`:
**464 pass / 28 crash / 1 timeout, 493 case** (TERAMATI).
Mode 9 membuka 10 case loader/CreateSkinnedClump
(t39/t45/t46/t230/t231/t307/t310/t311/t328/t334);
29 non-pass sisanya dianalisis di bawah. File diubah
hanya ped: `device-test/native/tests/test_wave13.cpp`
dan file ini. Tidak ada fix source ped yang terbukti
perlu; tidak build APK/perangkat/commit/push/file
bersama/samptest/docs/TARGET.md. Disasm dari lib lokal
`device-test/build/lib/arm64-v8a/libGTASA.so`
(bukan target terkunci, target tidak diubah).
Tidak ada klaim verified; verified hanya dari rerun
A/B integrator sesudah regen `cases.inc`.

## Klaster TERAMATI (29 non-pass)

- RebuildPlayer 4: SetFat/Muscle (u9/u10),
  TryClothes (u244), RebuildPlayer (u313).
- Ped ctor/dtor 10 (u16–u19, u21/u22, u26/u27,
  u52/u53) + ProcessControl Cop/Emergency
  (u271/u272).
- IK 4 (u205–u208), BlendGeometry 2 (u317/u318),
  ConstructGeometryAndSkinArrays 1 (u323).
- ClothesBuilder sisa: ConstructTextures (u325),
  RequestGeometry (u341), RebuildCutscenePlayer
  timeout (u312), CloneAtomic (u297),
  PreInstanceClump (u301), SetRenderStates (u344).

## Akar difix mode 10 (TERAMATI kecuali ditandai)

1. **RebuildPlayer**: list asosiasi clump kosong, dan
   `RpAnimBlendClumpExtractAssociations` tidak punya
   cek kosong (mengembalikan -8 lalu menulis
   melaluinya; TERAMATI `RpAnimBlend.cpp`). SetFat/
   Muscle juga men-set stat sebelum
   `RefreshFatAndMuscle`, jadi desc fat/strength beda
   dari oldDesc nol dan `CreateSkinnedClump` masuk
   jalur konstruksi penuh; `CStats::StatTypesFloat`
   tidak pernah di-seed (stat basi dari case
   sebelumnya ikut Refresh TryClothes/RebuildPlayer).
   Mode 10 men-seed satu asosiasi di list clump,
   menolkan StatTypesFloat/TotalNumStatMessages/
   bShowUpdateStats per sisi/iter, dan men-seed
   oldDesc fat/strength dengan argumen SetFat/
   SetMuscle (rasio tidak berubah, early-return).
   Hilir Dress/SetModelIndex lihat poin 6.
2. **IK + BlendGeometry**: `RwV3dNormalize` (lewat
   `RtQuatRotate`) membaca tabel sqrt/invSqrt lewat
   `RwEngineInstance+vectorModule.globalsOffset`;
   kata engine palsu di +0 berisi 1 (gate render-
   state), jadi sqrtTable men-deref alamat 1
   (TERAMATI disasm 0x281F68 + `RwVector.cpp`).
   Mode 10 mengarahkan globalsOffset (orig
   base+0x89A970, rev `_ZL12vectorModule.0`) ke
   eng+0x300 berisi tabel 1024 entry nol + fungsi
   mult point/vector sungguhan; eng+0 = pointer
   tabel (gate tetap nonzero). `pMatrixArray`
   hierarchy (+0x08) juga null (mode 5/9 hanya
   men-seed lane unaligned +0x10); mode 10 men-seed
   keduanya. ConstructGeometryAndSkinArrays
   (CalcBoundingSphere) kena tabel yang sama.
3. **ConstructTextures**: mode 9 men-seed `registered`
   tapi `GetDatabase` mencari di `loaded`, jadi
   kembali null dan `GetTexture` men-deref DB null.
   Mode 10 men-seed `loaded` dengan DB palsu
   "player" yang sama, kini berisi entry
   (nama/hash via `HashString` orig + lookup
   clothesIDs, instance = tekstur fixture,
   numHashes 1) untuk nama torso/legs/face yang
   diminta ConstructTextures plus entry prefix feet
   untuk scan nama-null-nya, dan argumen dict =
   dict fixture (clump+0x300), bukan clump.
4. **RequestGeometry + timeout RebuildCutscenePlayer**:
   kepala list streaming (`ms_pStartRequestedList`
   dll), `ms_pArrayBase`, dan channel tidak
   ter-seed; `RequestModel` AddToList men-deref
   kepala null, `LoadAllRequestedModels` berjalan di
   state channel/list basi. Mode 10 men-seed
   sentinel/channel bentuk Init2 per sisi/iter
   (entry model 0/1/2/285–287/0x180–0x18F/25575 +
   sentinel 26312–26315, channel idle). Konstruksi
   force cutscene juga butuh atomic normal/fat/
   ripped (atomic tunggal "test" membuat
   GetAtomicWithName null) dan `currentAnim`
   hierarchy; keduanya di-seed khusus case itu.
   Hilir RpSkinCreate/hierarchy-create/stream-write
   tetap diskriminator BELUM TERBUKTI.
5. **PreInstanceClump**: `FlushChannels` men-deref
   `renderQueue` (null, tidak ter-seed) sebelum
   kamera. Mode 10 men-seed queue multiThread
   dengan buffer kosong. Stream write/destroy/read
   clump fixture tetap diskriminator.
6. **Ctor ped/SetModelIndex (juga Dress)**: vtable
   model fixture generic, jadi `CreateInstance`
   mengembalikan null dan `RpAnimBlendClumpInit
   (null)` menyusul; assoc group 0 tidak punya
   array asosiasi (`CopyAnimation(3)` men-deref
   hierarchy null). Mode 10: vtable model dengan
   CreateInstance -> clump fixture (slot 11/12,
   urutan TERAMATI BaseModelInfo.h),
   GetAnimFileIndex -1, assoc group 0–63 di-seed
   asosiasi statik + hierarchy nol + anim block
   loaded, lane hit-col non-null, clump weapon/
   goggles self di-null-kan (dtor ClearWeapons
   tidak menghancurkan fixture). Hilir ctor/dtor/
   ProcessControl (audio, intelligence, physics),
   copy plugin CloneAtomic, dan SetRenderStates
   (glob bahasa font dinolkan; akar belum terbukti)
   tetap diskriminator BELUM TERBUKTI.

## Varian mode 10 `_u` + pensiun veto

- 29 case non-pass `_t` → `_u` mode 10 (superset
  mode 9), nomor case sama. 10 `_t` pass tetap
  mode 9. Total tetap **493 case**: 29 `_u`, 10 `_t`,
  2 `_s`, 8 `_r`, 17 `_q`, 37 `_z`, 37 `_x`,
  sisanya base/`_v`.
- Diskriminator BELUM TERBUKTI (bukan klaim pass):
  RebuildCutscenePlayer (konstruksi penuh),
  PreInstanceClump (stream write/destroy/read),
  CloneAtomic, SetRenderStates, ctor/dtor/
  ProcessControl ped, Dress sesudah early-return.

## Rerun + cek

- Regen `cases.inc`, run `ped_wave13` penuh
  (493 case). Fokus: 29 `_u`; regresi 10 `_t` +
  2 `_s` + 8 `_r` + 17 `_q` harus tetap pass.
- Compile-check TERAMATI bersih (host clang++ 23
  `/usr/lib/llvm-23/bin/clang++`, `-O2 -std=c++17
  -fPIC -fsyntax-only` untuk `test_wave13.cpp`,
  exit 0; sysroot Android tidak ada di VM ini).
- Cek mekanis: 493 case, tanpa nama duplikat,
  29 `_u` semuanya mode 10, 10 `_t` mode 9,
  glob snapshot 0x13968 < budget 0x14000,
  157 glob < array 160.
- Risiko: offset vectorModule orig dari lib lokal
  (base+0x89A970) dan nama simbol rev
  `_ZL12vectorModule.0` belum terverifikasi di
  perangkat; bila rev tidak resolve, IK/Blend rev
  tetap crash di tabel sqrt. Tabel nol membuat
  aproksimasi sqrt kasar tapi deterministik dua
  sisi. Seed streaming menulis entry
  ms_aInfoForModel orig/rev terpisah dan pointer
  list dipulihkan di dtor Guards.
- Diff slice ini hanya 2 file ped di atas;
  perubahan worker lain di tree tidak disentuh.
