# Batch52 — ped frontier (ped_wave13 fail 1 + crash 38)

HEAD `ded8bd3`, verified 15.395/18.265. Basis jsonl
`~/workspace/gtasa-results/2026-12-21-batch51/ped_wave13.jsonl`:
**454 pass / 1 fail / 38 crash, 493 case** (TERAMATI).
Mode 8 hanya menambah 2 pass dari batch50
(`s175` SitInLeaderCar, `s314` RebuildPlayerIfNeeded);
39 simbol non-pass sisanya crash/fail dengan pola sama.
File diubah hanya ped:
`device-test/native/tests/test_wave13.cpp` dan file ini.
Tidak ada fix source ped yang terbukti perlu;
tidak commit/push/perangkat/file bersama/samptest/
docs/TARGET.md. Disasm dari lib lokal
`device-test/build/lib/arm64-v8a/libGTASA.so`
(sha256 `ab39a4ce…`, offset simbol cocok ledger;
bukan target terkunci, target tidak diubah).
Tidak ada klaim verified; verified hanya dari rerun
A/B integrator sesudah regen `cases.inc`.

## Klaster TERAMATI (39 non-pass)

- File/clothes/streaming 18: SetFat/Muscle (s9/s10),
  TryClothes (s244), ConstructPedModel (s307),
  CClothes Init/Load/RebuildCutscene/RebuildPlayer
  (s310–s313), BlendGeometry x2 (s317/s318),
  ConstructGeometryAndSkinArrays (s323, satu-satunya
  fail), ConstructTextures (s325), CreateSkinnedClump
  (s328), LoadCdDirectory (s334), RequestGeometry
  (s341), CloneAtomic (s297), PreInstanceClump (s301).
- Ped ctor/dtor 10 (s16–s19, s21/s22, s26/s27,
  s52/s53) + ProcessControl Cop/Emergency (s271/s272).
- Decision/PedType loader 5 (s39, s45/s46, s230/s231).
- IK 4 (s205–s208), SetRenderStates 1 (s344).

## Akar difix mode 9 (TERAMATI kecuali ditandai)

1. **Layer file mode 8 tidak lengkap** vs pola hud45
   yang terbukti: tidak ada GOT-patch
   `AAssetManager_open` (`NvFOpen` 0x31BD10 men-deref
   `s_manager` null pada setiap fopen miss), tidak ada
   `AND_FileInitialize` (fileMutex),
   `StorageRootBuffer` dinolkan bukan sandbox,
   `ms_dirName`=sandbox bukan nol, dan file sandbox
   hanya varian slash (NvFOpen pertama memakai nama
   literal backslash). `CreateSkinnedClump` memanggil
   `LoadCdDirectory` **pertama** (TERAMATI
   `ClothesBuilder.cpp`), jadi early-return desc yang
   di-seed mode 8 tidak pernah tercapai — itu sebabnya
   SetFat/Muscle, TryClothes, ConstructPedModel,
   RebuildPlayer/Cutscene, CreateSkinnedClump,
   LoadCdDirectory tetap crash, sama seperti loader
   PedType/Clothes/decision. Mode 9 memasang layer
   hud45 penuh: GOT-patch kedua DSO,
   `AND_FileInitialize` per sisi/iter,
   `StorageRootBuffer`=sandbox/, `BasePath`="",
   `ms_dirName`/`ms_rootDirName` nol, file nyata
   ditulis ulang per sisi/iter dalam varian literal-
   backslash **dan** slash (`DATA\PED.DAT`,
   `DATA\CLOTHES.DAT`, `data\decision\PedEvent.txt`,
   `data\decision\allowed\test` kosong = parse EOF;
   `TEXDB\PLAYER.IMG` header 8 byte version+count 0,
   `ReadDirFile` 0x4CA174 membaca 4+4 lalu loop entry).
2. **Matriks IK mode 8 di aux+0x2000 menimpa**
   verts/normals/texcoords/bone-indices/weights mode 6
   dan piksel raster di sana. Mode 9 mengembalikan
   matrix array hierarchy ke aux+0x1B00 (8 matriks
   identitas; indeks PointGun 4 dan `matrices[2]` di
   dalamnya, 19 node id tetap) dan men-seed ulang
   8 verts/normals/texcoords/bones/weights;
   `numVertices` 8 agar alokasi indices
   `ConstructGeometryAndSkinArrays` (32 B) menutup
   heap-head compare 0x1C — fail s323 adalah
   `[aux][head@2512]` diff @16 melewati alokasi
   4 byte, residu heap, bukan output badan.
3. **PreInstanceClump**: `RwCameraBegin/EndUpdate`
   branch ke `[camera+0x30]`/`[+0x38]` (disasm
   0x26CF50/0x26CF48); kamera mode 8 nol = `br 0`.
   Mode 9 men-seed callback identitas.
   **SetRenderStates**: `CFont::Details`/`RenderState`/
   `Sprite`/`PS2Sprite` di-seed (nilai hud45) +
   `InitPerFrame` per sisi; mode 8 hanya menolkan
   Details.
4. **Dtor ped**: intelligence fixture (`intelBuf`)
   bukan slot pool ped-intelligence, jadi operator
   delete-nya menghitung indeks pool liar (mode 8
   hanya memperbaiki pool ped). Mode 9: storage pool
   intelligence bersama = `objBuf+0x2000` (stride
   0x440 TERAMATI disasm operator new 0x5BF164), self
   dtor `m_pPedIntelligence` menunjuk slot 0 di sana
   (isi intelBuf disalin). Alokasi intelligence/task
   ctor mendarat di storage pool yang sama, bukan
   menimpa `entBuf`.
5. **ConstructTextures**: `GetDatabase("player")`
   mengembalikan null (daftar registered kosong,
   disasm 0x287AF4), `Register(null)` lalu
   `db->m_numEntries` men-deref-nya. Mode 9
   mendaftarkan DB palsu kosong bernama "player"
   (0 entry) sehingga `GetClothesTexture` kembali
   null bersih; `CopyTexture(null)` di hilir tetap
   diskriminator BELUM TERBUKTI, sama seperti
   streaming `CClothes::Init`/`RequestGeometry`
   (`AddImageToList`→`CdStreamOpen`,
   `RequestFile` channel belum ter-seed),
   konstruksi penuh `RebuildCutscenePlayer`, hilir
   ctor/`ProcessControl` ped (`CPed` ctor/
   ProcessControl: audio, intelligence, physics),
   dan plugin-registry copy `CloneAtomic`. Tidak ada
   state tekstur/streaming palsu yang dikarang di
   luar DB kosong itu.

## Varian mode 9 `_t` + pensiun veto

- 39 case non-pass `_s` → `_t` mode 9 (superset
  mode 8), nomor case sama. `s175`/`s314` pass tetap
  mode 8. Total tetap **493 case**: 39 `_t`, 2 `_s`,
  8 `_r`, 17 `_q`, 37 `_z`, 37 `_x`, sisanya base/`_v`.
- Diskriminator BELUM TERBUKTI (bukan klaim pass):
  ConstructTextures, CClothes::Init, RequestGeometry,
  RebuildCutscenePlayer, ctor/ProcessControl ped,
  CloneAtomic, PreInstanceClump (stream write/destroy
  fixture di hilir kamera), BlendGeometry/IK
  (dispatch engine `RtQuatRotate`/`RwV3dNormalize`).

## Rerun + cek

- Regen `cases.inc`, run `ped_wave13` penuh (493 case).
  Fokus: 39 `_t`; regresi `s175`/`s314` + 8 `_r` +
  17 `_q` harus tetap pass.
- Compile-check TERAMATI bersih (host clang++ 23
  `/usr/lib/llvm-23/bin/clang++`, `-O2 -std=c++17
  -fPIC -fsyntax-only` untuk `test_wave13.cpp`,
  exit 0; sysroot Android tidak ada di VM ini).
- Cek mekanis: 493 case, tanpa nama duplikat,
  39 `_t` semuanya mode 9, 2 `_s` mode 8,
  glob snapshot 0x137C8 < budget 0x14000,
  146 glob < array 160.
- Diff slice ini hanya 2 file ped di atas; perubahan
  worker lain di tree tidak disentuh.
