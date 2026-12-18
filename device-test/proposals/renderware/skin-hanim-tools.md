# Proposal A/B device-test — RenderWare skin-hanim-tools (worker 6/10)

Status: **DRAFT proposal saja.** Belum diintegrasikan, belum dikompilasi,
belum dijalankan di perangkat. Tidak ada file bersama yang diubah.

## 1. Cakupan persis (dihitung dari ledger)

Kriteria: `subsystem=RenderWare`, `status!=verified`,
`source_file_dwarf` diawali `RWMBR/SDK/plugin/skin2/`,
`RWMBR/SDK/plugin/hanim/`, atau `RWMBR/SDK/tool/`
(`ledger/functions-arm64.csv`, dihitung via python `csv`).

**Total = 150 fungsi, semuanya `reversed`** — bukan ±126. Selisihnya:
prefix `tool/` ikut menarik `bmp/` (3), `quat/` (3), `slerp/` (3),
`tilerd/` (2) di luar rtanim/rtcharse/rtpng yang disebut tugas.
Tidak satu pun dari 150 ini ada di `device-test/native/cases.inc`
(mangled dicocokkan persis: 0). Satu nama (`RpSkinAtomicGetHAnimHierarchy`)
muncul hanya sebagai komentar di `test_wave5.cpp`, bukan klaim.

| source_file_dwarf | n | A | P |
|---|---:|---:|---:|
| plugin/hanim/rphanim.cpp | 27 | 17 | 10 |
| plugin/hanim/stdkey_hanim.cpp | 3 | 3 | 0 |
| plugin/skin2/bsplit.cpp | 8 | 8 | 0 |
| plugin/skin2/mbr/skinmbr.cpp | 13 | 8 | 5 |
| plugin/skin2/mbr/skinmbrmatfx.cpp | 2 | 1 | 1 |
| plugin/skin2/mbr/skinplatform.cpp | 1 | 1 | 0 |
| plugin/skin2/mbr/x86matbl.cpp | 3 | 3 | 0 |
| plugin/skin2/rpskin.cpp | 33 | 16 | 17 |
| tool/anim/rtanim.cpp | 31 | 27 | 4 |
| tool/bmp/rtbmp.cpp | 3 | 0 | 3 |
| tool/charse/chrprint.cpp | 4 | 0 | 4 |
| tool/charse/rtcharse.cpp | 7 | 5 | 2 |
| tool/png/rtpng.cpp | 7 | 0 | 7 |
| tool/quat/rtquat.cpp | 3 | 0 | 3 |
| tool/slerp/rtslerp.cpp | 3 | 3 | 0 |
| tool/tilerd/rttilerd.cpp | 2 | 0 | 2 |
| **Total** | **150** | **92** | **58** |

## 2. Definisi kategori

- **A — bisa A/B langsung**: simbol non-static, bisa dipanggil adapter
  dengan engine fabrikasi per sisi (pola `openEngine` di `test_rw2.cpp`,
  turunan `setupRwEngine` di `test_animation.cpp`) + struktur/stream
  sintetis, hasil dinormalisasi (pointer → null/non-null/offset,
  callback order, refcount) lalu dibandingkan. Layak masuk daftar
  mangled `DT_TEST` → kandidat naik `verified` bila lulus di perangkat.
- **P — parsial**: hanya bisa diuji tidak langsung (callback plugin /
  caller publik), hanya subset jalur, atau dispatch GL/render/file
  harus di-stub sehingga yang terbukti hanya argumen/urutan panggilan.
  **Tidak bisa di-claim `verified` dengan harness sekarang.**
- **X — tidak bisa sama sekali: 0.** Tidak ada fungsi yang mustahil
  disentuh; yang ada adalah 58 P yang buktinya tidak cukup untuk klaim.
  Alasan P terberat, berurutan:
  1. **42 dari 150 adalah static `_ZL`** (10 hanim, 17 rpskin termasuk
     `SkinCreate`, 3 skinmbr, 2 rtanim, 1 bmp, 1 chrprint, 5 png,
     3 quat). Header `test_rw2.cpp` melarang klaim `_ZL`: libdtrev
     di-link `--allow-multiple-definition`, `rev_` static bisa
     ter-resolve ke badan TU lain. Semua `_ZL` di sini otomatis P
     walau logikanya murni (mis. `QuatFrom*DiagDomMatrix`,
     `SetBones`, `BMPImageSetSpan`).
  2. **Filename IO** (`RtAnimAnimationRead/Write`, BMP/PNG read/write,
     `RtTileDefaultArchive`): adapter tidak tahu direktori writable
     (loader hanya memberi `outDir` ke JNI, tidak ke `dt::Ctx`; cwd
     aplikasi tidak dijamin writable). Jalur null/missing-file bisa
     langsung, jalur sukses butuh injeksi path dari integrator
     (file bersama — di luar proposal ini).
  3. **GL/pipeline/emu** (`_rpSkinOpenGLPipelineCreate`,
     `_rpSkinPipelinesCreate/Destroy`, instance/reinstance CB,
     `SkinOpen/Close` yang memanggil pipelines-create, charset print,
     tile render): tanpa konteks GL nyata, dispatch di-stub seperti
     pola stdFunc `test_rw2.cpp`; itu membuktikan argumen, bukan hasil
     render/upload.

## 3. Pola adapter yang dipakai ulang (sudah terbukti di repo)

- Engine fabrikasi per sisi + modul dibuka di offset tetap
  (`test_rw2.cpp: openEngine`, `ModOff`); fileFuncs diganti libc,
  stdFunc/fpSystem/render-state = recording stub, `rasterCreateStub`
  mengisi stride/cType/cFormat agar tidak membandingkan sampah freelist.
- Registrasi plugin **sebelum** module-open yang bersangkutan
  (frame di `rw2_frame`, clump/geometry/atomic di `rw2_clump`) —
  urutan yang sama wajib untuk `RpHAnimPluginAttach` (plugin frame
  0x11E) dan `RpSkinPluginAttach` (0x116, atomic+geometry).
- Memory stream `RwStreamOpen(3, 1|2, &RwMemoryA)` + `closeStreamBytes`
  untuk semua stream read/write/size; bandingkan byte persis
  (`cmpBytes`/`cmpAll`), mask kata tak terinisialisasi yang diketahui.
- Sentinel pad besar-magnitudo di `RwMatrixTag` (pelajaran
  `test_rwcore.cpp`: pola bit kecil lolos toleransi float `expectMem`).
- Float: `expectMem`/`expectF32` toleransi near-miss framework;
  jalur acos/sinf inline-vs-libm memang tidak bitwise (lihat §6).
- Satu case = satu fork: state global yang diubah case tidak bocor ke
  case lain, **tetapi** orig dan rev dalam satu case berbagi proses —
  global per sisi harus di-set/restore eksplisit di kedua library.

## 4. Rencana per kelompok

### 4.1 HAnim hierarchy (rphanim 17A/10P + stdkey stream 3A)

Inti komputasi murni dan paling bernilai: `RpHAnimHierarchyUpdateMatrices`
(2080 byte, terbesar di slice). Fixture sintetis penuh, tanpa clump:

- Hierarchy dibuat via `RpHAnimHierarchyCreate` per sisi (butuh
  `RpHAnimAtomicGlobals.hierarchyFreeList`: isi lewat jalur
  `RpHAnimPluginAttach` + engine-plugin-open, atau poke global
  `RpHAnimAtomicGlobals` — simbol unmangled, bisa di-resolve
  `origFn/revFn` — dengan freelist buatan
  `RwFreeListCreateAndPreallocateSpace(0x40, …)` per sisi).
  `nodeFlags/nodeIDs` selalu diberikan (null = nodeID/flags sampah
  freelist, quirk TERAMATI — jangan dibandingkan).
- Pohon `RwFrame` sintetis (`RwFrameCreate`, parent/child, modelling
  matrix beda-beda), ID dipasang via `RpHAnimFrameSetID`, lalu
  `Attach`/`AttachFrameIndex`/`Detach*`/`IDGetIndex`/`GetMatrixArray`
  dibandingkan (pointer dinormalisasi ke indeks node).
- `UpdateMatrices`: interp frame diisi quat/translation sintetis
  (unit quat acak + edge: identitas, 180°, nol), flag divariasikan
  `NOMATRICES 0x2 / UPDATEMODELLING 0x1000 / UPDATEFRAME 0x2000 /
  LOCALSPACE 0x4000`, node flags push/pop 0/1/3 (3 = quirk
  pertahankan parent). Bandingkan `pMatrixArray` (defined fields
  saja), modelling/LTM frame, dirty flags. Butuh modul matrix+vector
  dibuka (multFn, sqrt table) seperti `setupRwEngine`.
- `CreateSubHierarchy/CreateFromHierarchy`: bandingkan numNodes,
  nodeInfo (id/index/flags), rootParentOffset, parentHierarchy
  ternormalisasi; sub-hierarchy tidak boleh di-`Destroy` dua kali.
- 10 P adalah callback plugin (`HAnimOpen/Close/Constructor/
  Destructor/Copy/Read/Write/Size` + 2 link helper `_ZL`): diuji
  **tidak langsung** — constructor/destructor lewat
  `RwFrameCreate/Destroy` sesudah attach, copy lewat clone frame,
  read/write/size lewat chunk plugin frame di memory stream
  (pola `rw2_frame` plugin stream), open/close lewat dispatch
  engine-plugin (freelist terisi + skema interpolasi typeID 1
  terdaftar; verifikasi via `RtAnimGetInterpolatorInfo(1)`).
  Bukti perilaku ada, klaim per-fungsi tidak.
- Stdkey stream (3A): `RpHAnimKeyFrameStreamRead/Write/GetSize`
  dengan `RtAnimAnimation` sintetis (numFrames 0/1/N, keyframe
  prev-chain + time + quat/t acak) di memory stream; byte hasil
  write dibandingkan persis, read-back dibandingkan field.
  (Apply/Interpolate/Blend/Add/MulRecip stdkey sudah verified di
  luar slice, `test_animation.cpp: stdkey_keyframe`.)

### 4.2 RtAnim interpolator (rtanim 27A/4P) — interpolasi murni

Seluruh mesin waktu/blend bisa A/B tanpa geometry/clump:

- Daftarkan **skema sintetis** per sisi via
  `RtAnimRegisterInterpolationScheme` dengan callback adapter yang
  sama untuk kedua sisi (recording + matematika deterministik
  sederhana): yang di-A/B adalah logika rtanim (pencarian keyframe,
  loop, callback waktu, sub-interpolator), bukan callback-nya.
  Ulangi sekali dengan skema stdkey asli per sisi
  (`RpHAnimKeyFrame*` orig vs rev) untuk jalur end-to-end;
  batasi quat ke domain lerp (dot ≥ 0.999) atau terima near-miss
  toleransi di jalur slerp umum (acos/sinf, §6).
- `AnimationCreate/Destroy`, `InterpolatorCreate/Destroy`,
  `SetCurrentAnim`, `SetKeyFrameCallBacks`, callback setters,
  `Copy`, `AddAnimTime/SubAnimTime/SetCurrentTime` (delta negatif,
  melewati durasi/loop, tepat di keyframe, durasi 0),
  `MakeDelta`, `Blend/AddTogether`, `CreateSubInterpolator` +
  `Blend/AddSubInterpolator` (offset di tengah, numNodes parsial).
  Bandingkan currentTime, prev/next pointer ternormalisasi ke
  indeks frame, isi interp frame trailing (+0x80), urutan dan
  argumen anim/loop callback.
- Stream: `AnimationStreamRead/Write/StreamGetSize/GetNumNodes`
  via memory stream (chunk 0x1B, versi 0x100; payload rusak/terpotong
  untuk jalur gagal). `AnimationRead/Write` (filename) = P (§2.2);
  hanya null/missing yang langsung.
- `Set360UVAnimHack` A: baca-balik global `RunUVAnim` per sisi,
  restore sesudahnya. `RtAnimInitialize` A sebatas registrasi plugin
  0x1B7; `AnimOpen/Close` `_ZL` = P (freelist animasi terisi saat
  engine-plugin-open). `FreeListCreateParams` A + restore default
  128/1. Registry skema global (`RtAnimInterpolatorInfoBlock[16]`,
  count): snapshot/restore count per sisi agar case lain tidak
  melihat skema sintetis; uji duplikat typeID dan penuh 16.

### 4.3 Skin data + CPU skinning (bsplit 8A, rpskin 16A/17P, x86matbl 3A)

- **Bintang slice: `_rpSkinGenericMatrixBlend`** — murni, tanpa
  engine/global sama sekali. Vertex sintetis: 1–4 influence, bobot
  edge persis quirk-nya (w0 ≤ +0 / negatif / -0.0 / NaN positif /
  denormal terkecil bits=1; w1=0 membuang w2/w3 positif; dst tak
  tersentuh bila w0 buruk), indeks bone byte LE, stride ganjil,
  normals null vs ada, numVertices ≤ 0. Bandingkan dst/dstNormals
  byte-per-byte (toleransi float framework). Draft di
  `skin-hanim-tools.cpp`.
- `PrepareAtomicMatrix(/WorldSpace)` + `_rpSkinOpenGLPrepareAtomicMatrix`:
  atomic/skin/hierarchy sintetis (frame atomic dengan LTM diketahui,
  pMatrixArray isi matriks acak ortonormal, invBone acak), flag
  hierarchy NOMATRICES/LOCALSPACE/default, hierarchy null,
  numNodes < 1. Syarat: `_rpSkinGlobals.matrixCache.aligned` di-poke
  ke buffer adapter per sisi (jangan jalankan `SkinOpen` asli —
  ia membuat pipeline GL), `lastHierarchyUsed/lastRenderFrame`
  di-reset per sisi (cache OpenGLPrepare: panggilan kedua dengan
  frame sama harus no-op — uji eksplisit). Bandingkan isi cache.
- `RpSkinCreate/Destroy` + getter (`GetNumBones`, weights, indices,
  skinToBone, `IsSplit`, `GetMaxWeights` platform): freelist skin
  di-poke per sisi seperti hierarchy; weights/indices/invMatrices
  sintetis termasuk bone tak terpakai, maxWeights 1–4, vertex 0.
  Bandingkan field `RpSkin` (0x68) ternormalisasi offset alokasi
  tunggal `unaligned`, usedBoneList, numUsedBones. `SkinCreate`
  static = P (tercapai lewat `RpSkinCreate`/stream read; argumen
  numBonesUsed/maxWeights eksplisitnya tidak terjangkau publik).
- `GeometryGet/SetSkin`, `AtomicGet/SetHAnimHierarchy`,
  `AtomicSet/GetType`, `_rpSkinPipelinesAttach`,
  `RpSkinGetOpenGLPipeline`: slot plugin di-poke offset
  (`_rpSkinGlobals.atomicOffset/geometryOffset`), pipeline slot diisi
  sentinel non-null yang **tidak** di-dereference; SetType/Attach
  dibandingkan dari sentinel terpilih + fallback MatFX/Toon saat
  plugin 0x120/0x12E tidak terdaftar (dan terdaftar palsu sebelum
  clump-open untuk cabang query-effects). Geometry/atomic cukup
  buffer sintetis seukuran struct (0xA8) — tidak perlu geometry
  nyata, kecuali `SetSkin` memanggil Initialize/Deinitialize
  (weights harus valid) dan native flag byte geometry+0x13.
- `_rpSkinInitialize` A murni: bubble-sort bobot descending per
  bit-pattern + raise maxWeights, termasuk quirk w0≈1 dilewati
  total dan raise-ke-2 walau w1..w3 nol. `Deinitialize` A:
  native-only, free libc + null. `UseSkinning` A: poke
  `UseGpuSkinning`/`RQMaxBones` per sisi, numBones di batas.
- Native stream (`GeometryNativeSize/Write/Read`) + bsplit stream
  (create/destroy/getters/read/write/getSize): memory stream,
  byte persis. Hindari jalur quirk crash: bsplit read terpotong
  membebaskan `&skinSplitData` (free interior → abort kedua sisi,
  tercatat crash, bukan bukti); native read gagal membocorkan skin
  (jangan di-destroy). numBones besar untuk truncasi shift 26-bit
  hanya di `NativeSize` (tanpa alokasi).
- 17 P rpskin = callback plugin atomic/geometry + `SkinOpen/Close`:
  tidak langsung lewat `RpAtomicCreate/Destroy/Clone`,
  `RpGeometryCreate/Destroy/Clone`, dan chunk plugin di stream
  atomic/geometry (pola `rw2_clump`/`rw2_geometry`), sesudah
  `RpSkinPluginAttach` dan sebelum clump/geometry-open. Geometry
  sintetis kecil (beberapa vertex/triangle) cukup — **tidak** perlu
  clump/model game. `SkinOpen` tetap P karena
  `_rpSkinPipelinesCreate` GL; freelist+matrixCache-nya yang
  dibandingkan, slot pipeline dinormalisasi null/non-null.
  `SkinAtomicAlways/Rights` P: efeknya attach pipeline (sentinel).

### 4.4 Skin GL pipeline (skinmbr sisa 5P + matfx create 1P)

`_rpSkinOpenGLPipelineCreate`, `_rpSkinPipelinesCreate/Destroy`,
`openglSkinAllInOneAtomicInstanceCB/ReinstanceCB`, `SetBones`:
semuanya P. Yang masih bisa dibuktikan tanpa GL nyata:

- PipelineCreate/Create/Destroy: struktur RxPipeline hasil
  create/lock/add-fragment/unlock dibandingkan ternormalisasi
  (node definition OpenGL all-in-one adalah global p2core yang
  belum pernah dibuka adapter mana pun — risiko inisialisasi;
  callback instance/reinstance/render terpasang di node).
  Destroy dengan slot null = A-subset; slot berisi pipeline asli
  hanya bila Create di atas jalan.
- InstanceCB jalur native-geometry / reinstance-skip dan
  ReinstanceCB jalur CPU-blend (`UseSkinning` false): buffer mesh
  sintetis (`RxOpenGLMeshInstanceData`, vertexBuffer geometry),
  hasil blend bobot byte/ushort dibandingkan di buffer tujuan.
  Jalur instancing penuh menyentuh `emu_Arrays*` (upload GPU) —
  tanpa konteks GL bisa crash kedua sisi; jangan diklaim.
  `openglDefaultReinstanceCB` global harus terisi dulu (lewat
  PipelineCreate) atau ReinstanceCB deref null.
- `SetBones` (`_ZL`): transpose 4x3 → `emu_SkinSetMatrices`;
  hasilnya teramati lewat `emu_InternalSkinGetMatrices/VectorCount/
  MatricesDirty` per sisi (skin_map 128×12 float), numNodes ≤128
  saja (tanpa clamp — >128 overrun, jangan diuji). Tercapai hanya
  lewat instance/reinstance GPU-path, jadi tetap P.

### 4.5 Tool: charset, bmp, png, quat, slerp, tilerd

- **Slerp (3A)**: `RtSlerpCreate/Destroy` (engine alloc +
  `RwMatrixCreate`, mask ref 0–3, kegagalan alokasi tidak diuji),
  `RtQuatSetupSlerpCache` murni — quat unit acak, dot negatif
  (negasi raTo), dot ≥0.99999 (nearlyZero), identik/berlawanan;
  omega/raFrom/raTo dengan toleransi float (acos/sinf libm vs
  polinomial inline, §6), `nearlyZeroOm` persis.
  (Initialize/GetMatrix/SetLerp/ArgandCache sudah verified di luar
  slice.)
- **Quat diag (3P)**: `QuatFromX/Y/ZDiagDomMatrix` `_ZL`, sudah
  terlatih tidak langsung oleh `test_animation` convert 180x/y/z +
  diag acak; tambah matriks diag-dominant ketat per sumbu agar
  ketiga badan pasti kena. Tetap tidak bisa di-claim.
- **Charset (5A/6P)**: `AtariFontGet` A murni (desc {8,14,9,15,91,
  14,7}, rasSize 128, byte tabel glyph 91×15 dibandingkan),
  `GetDesc` A (termasuk null → RwError 0x80000016, error module
  dibuka), `Open/Close/Destroy` A dengan `_rtgBuffer` di-poke per
  sisi (Open dua kali = leak quirk, jangan; Close meninggalkan
  charSet/numChars basi — bandingkan apa adanya).
  `SetColors/Create` P: raster dibuat lewat stub engine
  (`rasterCreateStub`), glyph dirender ke image 128×128 lalu
  `RwRasterSetFromImage` dispatch — piksel image tidak teramati
  sesudah destroy kecuali stub menyalin; yang dibandingkan
  return/error/urutan dispatch. Print/Flush/ProcessString P:
  curCamera fabrikasi + render-state/Im2D recording stub
  (pola `rw2_raster`), vertex/index hasil glyph dibandingkan dari
  buffer yang ditangkap stub; perhatikan static `space` di
  ProcessString yang berubah permanen sesudah hideSpace=0 pertama
  (urutan sub-uji dalam case menentukan hasil — kunci urutannya,
  dan orig/rev harus mengalami urutan yang sama).
- **BMP (3P) / PNG (7P)**: semua filename + (PNG) libpng.
  Dengan path writable dari integrator: BMP tulis→baca roundtrip
  per depth 4/8/32 + RLE8 sintetis + header OS/2 vs Windows +
  BI_RLE4 ditolak; bandingkan piksel/palette hasil decode, bukan
  byte file (nFileSize quirk =54). PNG: bandingkan IHDR + piksel
  hasil decode, **bukan** byte terkompresi (libpng/zlib orig
  statis 1.6.34 vs rev bisa beda byte sah). Helper `_ZL` PNG
  hanya terlatih lewat read/write itu. Tanpa path: hanya
  null/missing/unknown-format yang langsung — tidak cukup klaim.
- **TileRd (2P)**: `RtTileRender` dengan camera/raster fabrikasi +
  renderCB/archiveCB adapter pencatat (renderCB tidak me-render
  sungguhan): urutan tile, view-window/offset per tile, validasi
  ukuran (bukan kelipatan, <tile, null) dibandingkan;
  `RwImageSetFromRaster` dispatch stub membatasi bukti piksel.
  `RtTileDefaultArchive`: struct arsip sintetis + image; byte band
  BGR + header Sun-raster hanya teramati bila filename writable
  (§2.2), aspect-crop quirk ikut diuji di situ.

## 5. State global yang harus dikendalikan per sisi

| Global | Dipakai | Perlakuan adapter |
|---|---|---|
| `RwEngineInstance` + blok RwGlobals | semua | fabrikasi per sisi (pola rw2), swap sebelum tiap panggilan sisi |
| `RpHAnimAtomicGlobals` {offset, hierarchyFreeList} | hanim | attach asli atau poke; offset harus sama kedua sisi |
| `_rpSkinGlobals` (0x70) {atomic/geometryOffset, matrixCache, freeList, platform.pipelines/lastHierarchyUsed/lastRenderFrame, module.numInstances} | skin | poke freelist+cache+sentinel pipeline; reset last* ; jangan SkinOpen asli |
| `UseGpuSkinning`, `RQMaxBones` | UseSkinning/instance | set eksplisit per sisi, restore |
| `RunUVAnim`, `RtAnimAnimationFreeList(+Space)`, `RtAnimInterpolatorInfoBlock[16]`+count | rtanim | snapshot/restore count; freelist via AnimOpen/poke |
| `_rtgBuffer` + static `space` (chrprint) | charset | poke buffer; urutan hideSpace dikunci |
| `skin_map/skin_num/skin_dirty` (emu) | SetBones | baca via getter emu; numNodes ≤128 |
| `openglDefaultReinstanceCB` | reinstance | hanya terisi lewat PipelineCreate |
| registry plugin (frame/atomic/geometry/engine) | attach/stream | registrasi sebelum module-open; satu kali per sisi per fork |
| error module (`RwErrorSet`) | GetDesc/SetColors/PNG/BMP | clear sebelum, bandingkan kode sesudah |

## 6. Risiko / jebakan

1. **Klaim `_ZL`** — 42 fungsi; melanggar kebijakan rw2 = verified
   palsu. Daftar mangled DT_TEST hanya boleh berisi 92 A.
2. **Float tidak bitwise**: slerp cache (acos/sinf), interpolasi
   stdkey jalur slerp umum, UpdateMatrices (multFn + quat→matrix),
   GenericMatrixBlend (FMA/NEON orig vs rev). Pakai toleransi
   framework; near-miss tercatat, bukan gagal. Sign flip dan
   beda integer tetap gagal.
3. **Sampah tak terinisialisasi**: nodeID/flags hierarchy bila array
   null, pad matriks, `axis/angle` RtSlerpCreate, bufferSize arsip
   tile saat stream gagal, kata tak terpakai chunk material.
   Bandingkan defined fields saja / mask, seperti rw2.
4. **Quirk crash/overrun yang jangan dipicu**: bsplit read
   terpotong (free interior), SetBones/emu >128 matriks,
   GenericMatrixBlend indeks bone ≥ numMatrices, charset char
   <' ' (UV raksasa, aman tapi jangan dibandingkan mentah),
   Deinitialize tanpa skin pada geometry native (deref null),
   Prepare tanpa skin/atomic (tidak di-cek), PNG/BMP depth aneh
   (deref palette null). Fork per case menampung crash, tapi crash
   kedua sisi bukan bukti kesetaraan.
5. **Urutan registrasi plugin** salah = offset slot beda/gagal
   register; attach hanya sekali — case yang butuh attach harus
   case tersendiri (fork bersih), tidak digabung case yang sudah
   membuka frame/clump module.
6. **Leak disengaja** (HAnimRead gagal, native read gagal, SkinOpen
   kedua, charset Open kedua): jangan destroy/free hasil parsial;
   biarkan fork mati.
7. **Callback adapter bersama** untuk skema rtanim sintetis:
   pastikan callback tidak menyimpan state yang membedakan sisi;
   reset log di antara run orig dan rev, bandingkan log ternormalisasi.
8. **PNG byte-compare** akan gagal sah karena zlib; decode-compare.
9. Geometry/clump **nyata tidak diperlukan** untuk satu pun A di
   atas; yang diperlukan hanya struct sintetis seukuran ABI +
   weights/indices/frame tree. Model game hanya menambah variabel
   tak terkendali. Sebaliknya instance/reinstance GL penuh memang
   butuh pipeline+konteks GL nyata — itu di luar harness, tetap P.

## 7. Urutan pengerjaan yang disarankan (integrator)

1. `skin_hanim_pure` — GenericMatrixBlend, slerp cache, AtariFontGet,
   getter skin/split/hierarchy, GetSize stream, Set360UVAnimHack
   (draft `.cpp` terlampir, pola paling jelas).
2. `rtanim_interp` — skema sintetis + stdkey, waktu/blend/sub, stream.
3. `hanim_hierarchy` — create/attach/update-matrices + plugin frame
   tidak langsung.
4. `skin_data` — create/destroy/initialize/native+bsplit stream,
   prepare-matrix, plugin atomic/geometry tidak langsung.
5. `charset_tool` — open/close/getdesc/destroy + print stub.
6. Sisanya P (GL pipeline, BMP/PNG/tile filename) hanya bila
   integrator menyediakan path writable + menerima bukti stub;
   tanpa itu biarkan `reversed` dengan alasan §2.

## Lampiran — klasifikasi 150 fungsi

A = bisa A/B langsung (92), P = parsial/tidak bisa di-claim (58), X = 0.

### `RWMBR/SDK/plugin/hanim/rphanim.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| A | 0x254B18 | `RpHAnimHierarchySetFreeListCreateParams(int, int)` |
| A | 0x254B2C | `RpHAnimPluginAttach()` |
| P | 0x254BCC | `HAnimOpen(void*, int, int)` |
| P | 0x254CA8 | `HAnimClose(void*, int, int)` |
| P | 0x254CE4 | `HAnimConstructor(void*, int, int)` |
| P | 0x254D04 | `HAnimDestructor(void*, int, int)` |
| P | 0x254E0C | `HAnimCopy(void*, void const*, int, int)` |
| P | 0x254FD4 | `HAnimRead(RwStream*, int, void*, int, int)` |
| P | 0x2551FC | `HAnimWrite(RwStream*, int, void const*, int, int)` |
| P | 0x25534C | `HAnimSize(void const*, int, int)` |
| A | 0x255390 | `RpHAnimHierarchyCreate(int, unsigned int*, int*, RpHAnimHierarchyFlag, int)` |
| A | 0x2554D4 | `RpHAnimHierarchyDestroy(RpHAnimHierarchy*)` |
| A | 0x255580 | `RpHAnimHierarchyCreateSubHierarchy(RpHAnimHierarchy*, int, RpHAnimHierarchyFlag, int)` |
| A | 0x25570C | `RpHAnimHierarchyCreateFromHierarchy(RpHAnimHierarchy*, RpHAnimHierarchyFlag, int)` |
| A | 0x2558A0 | `RpHAnimHierarchyAttach(RpHAnimHierarchy*)` |
| P | 0x255930 | `HAnimFramesLinkToHierarchy(RwFrame*, void*)` |
| A | 0x2559C0 | `RpHAnimHierarchyDetach(RpHAnimHierarchy*)` |
| A | 0x2559F4 | `RpHAnimHierarchyAttachFrameIndex(RpHAnimHierarchy*, int)` |
| P | 0x255AAC | `HAnimFrameLinkToHierarchy(RwFrame*, void*)` |
| A | 0x255B54 | `RpHAnimHierarchyDetachFrameIndex(RpHAnimHierarchy*, int)` |
| A | 0x255B68 | `RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy*)` |
| A | 0x255B70 | `RpHAnimFrameSetHierarchy(RwFrame*, RpHAnimHierarchy*)` |
| A | 0x255BA0 | `RpHAnimFrameGetHierarchy(RwFrame*)` |
| A | 0x255BB8 | `RpHAnimFrameSetID(RwFrame*, int)` |
| A | 0x255BD4 | `RpHAnimFrameGetID(RwFrame*)` |
| A | 0x255BE8 | `RpHAnimIDGetIndex(RpHAnimHierarchy*, int)` |
| A | 0x255C20 | `RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy*)` |

### `RWMBR/SDK/plugin/hanim/stdkey_hanim.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| A | 0x256D84 | `RpHAnimKeyFrameStreamRead(RwStream*, RtAnimAnimation*)` |
| A | 0x256E58 | `RpHAnimKeyFrameStreamWrite(RtAnimAnimation const*, RwStream*)` |
| A | 0x256EEC | `RpHAnimKeyFrameStreamGetSize(RtAnimAnimation const*)` |

### `RWMBR/SDK/plugin/skin2/bsplit.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| A | 0x25B790 | `_rpSkinGetMeshBoneRemapIndices` |
| A | 0x25B798 | `_rpSkinGetMeshBoneRLECount` |
| A | 0x25B7A0 | `_rpSkinGetMeshBoneRLE` |
| A | 0x25B7A8 | `_rpSkinSplitDataCreate` |
| A | 0x25B878 | `_rpSkinSplitDataDestroy` |
| A | 0x25B8C8 | `_rpSkinSplitDataStreamWrite(RwStream*, RpSkin const*)` |
| A | 0x25B95C | `_rpSkinSplitDataStreamRead(RwStream*, RpSkin*)` |
| A | 0x25BAA4 | `_rpSkinSplitDataStreamGetSize(RpSkin const*)` |

### `RWMBR/SDK/plugin/skin2/mbr/skinmbr.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| A | 0x25BACC | `UseSkinning(RpGeometry const*)` |
| P | 0x25BB1C | `_rpSkinPipelinesDestroy()` |
| A | 0x25BB80 | `_rpSkinInitialize` |
| A | 0x25BCC4 | `_rpSkinDeinitialize` |
| A | 0x25BD08 | `_rpSkinGeometryNativeSize(RpGeometry const*)` |
| A | 0x25BD28 | `_rpSkinGeometryNativeWrite(RwStream*, RpGeometry const*)` |
| A | 0x25BDDC | `_rpSkinGeometryNativeRead(RwStream*, RpGeometry*)` |
| P | 0x25BF10 | `_rpSkinOpenGLPipelineCreate(RpSkinType, void (*)(RwResEntry*, void*, unsigned char, unsigned int))` |
| P | 0x25BFE8 | `openglSkinAllInOneAtomicInstanceCB(void*, RxOpenGLMeshInstanceData*, int, int)` |
| P | 0x25C690 | `openglSkinAllInOneAtomicReinstanceCB(void*, RwResEntry*, RpMeshHeader const*, int, int (*)(void*, RxOpenGLMeshInstanceData*, int, int))` |
| A | 0x25C8D4 | `_rpSkinOpenGLPrepareAtomicMatrix(RpAtomic*, RpSkin*, RpHAnimHierarchy*)` |
| A | 0x25C970 | `_rpSkinOpenGLSkinPlatformGetMaxWeights(RpSkin const*)` |
| P | 0x25C978 | `SetBones(RpHAnimHierarchy const*, RwMatrixTag const*)` |

### `RWMBR/SDK/plugin/skin2/mbr/skinmbrmatfx.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| P | 0x25CA20 | `_rpSkinPipelinesCreate(unsigned int)` |
| A | 0x25CA78 | `_rpSkinPipelinesAttach(RpAtomic*, RpSkinType)` |

### `RWMBR/SDK/plugin/skin2/mbr/skinplatform.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| A | 0x25CAE4 | `RpSkinGetOpenGLPipeline` |

### `RWMBR/SDK/plugin/skin2/mbr/x86matbl.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| A | 0x25CAF8 | `_rpSkinPrepareAtomicMatrix(RpAtomic*, RpSkin*, RpHAnimHierarchy*)` |
| A | 0x25CC7C | `_rpSkinPrepareAtomicMatrixWorldSpace(RpAtomic*, RpSkin*, RpHAnimHierarchy*)` |
| A | 0x25CDD0 | `_rpSkinGenericMatrixBlend(int, RwMatrixWeights const*, unsigned int const*, RwMatrixTag const*, unsigned char*, RwV3d const*, unsigned char*, RwV3d const*, unsigned int)` |

### `RWMBR/SDK/plugin/skin2/rpskin.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| A | 0x25D3D8 | `RpSkinSetFreeListCreateParams` |
| A | 0x25D3EC | `_rpSkinGetAlignedMatrixCache()` |
| A | 0x25D3FC | `RpSkinPluginAttach` |
| P | 0x25D4F0 | `SkinOpen(void*, int, int)` |
| P | 0x25D5C0 | `SkinClose(void*, int, int)` |
| P | 0x25D624 | `SkinAtomicConstructor(void*, int, int)` |
| P | 0x25D638 | `SkinAtomicDestructor(void*, int, int)` |
| P | 0x25D654 | `SkinAtomicCopy(void*, void const*, int, int)` |
| P | 0x25D66C | `SkinAtomicRead(RwStream*, int, void*, int, int)` |
| P | 0x25D8A0 | `SkinAtomicWrite(RwStream*, int, void const*, int, int)` |
| P | 0x25D8A4 | `SkinAtomicGetSize(void const*, int, int)` |
| P | 0x25D8AC | `SkinAtomicAlways(void*, int, int)` |
| P | 0x25D944 | `SkinAtomicRights(void*, int, int, unsigned int)` |
| P | 0x25D9C0 | `SkinGeometryConstructor(void*, int, int)` |
| P | 0x25D9D4 | `SkinGeometryDestructor(void*, int, int)` |
| P | 0x25DA58 | `SkinGeometryCopy(void*, void const*, int, int)` |
| P | 0x25DA5C | `SkinGeometryRead(RwStream*, int, void*, int, int)` |
| P | 0x25DD1C | `SkinGeometryWrite(RwStream*, int, void const*, int, int)` |
| P | 0x25DE10 | `SkinGeometrySize(void const*, int, int)` |
| A | 0x25DE78 | `RpSkinAtomicSetHAnimHierarchy` |
| A | 0x25DE8C | `RpSkinAtomicGetHAnimHierarchy` |
| A | 0x25DEA0 | `RpSkinGeometryGetSkin` |
| A | 0x25DEB4 | `RpSkinGeometrySetSkin` |
| A | 0x25DF20 | `RpSkinCreate` |
| P | 0x25DF44 | `SkinCreate(unsigned int, unsigned int, unsigned int, unsigned int, RwMatrixWeights*, unsigned int*, RwMatrixTag*)` |
| A | 0x25E1EC | `RpSkinDestroy` |
| A | 0x25E24C | `RpSkinGetNumBones` |
| A | 0x25E254 | `RpSkinGetVertexBoneWeights` |
| A | 0x25E25C | `RpSkinGetVertexBoneIndices` |
| A | 0x25E264 | `RpSkinGetSkinToBoneMatrices` |
| A | 0x25E26C | `RpSkinIsSplit` |
| A | 0x25E27C | `RpSkinAtomicSetType` |
| A | 0x25E2D4 | `RpSkinAtomicGetType` |

### `RWMBR/SDK/tool/anim/rtanim.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| A | 0x287D24 | `Set360UVAnimHack(bool)` |
| A | 0x287D38 | `RtAnimAnimationFreeListCreateParams(int, int)` |
| A | 0x287D4C | `RtAnimInitialize()` |
| P | 0x287D80 | `AnimOpen(void*, int, int)` |
| P | 0x287DD8 | `AnimClose(void*, int, int)` |
| A | 0x287E1C | `RtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo*)` |
| A | 0x287EB0 | `RtAnimGetInterpolatorInfo(int)` |
| A | 0x287F04 | `RtAnimAnimationCreate(int, int, int, float)` |
| A | 0x287FE8 | `RtAnimAnimationDestroy(RtAnimAnimation*)` |
| P | 0x288010 | `RtAnimAnimationRead(char const*)` |
| A | 0x288080 | `RtAnimAnimationStreamRead(RwStream*)` |
| P | 0x28824C | `RtAnimAnimationWrite(RtAnimAnimation const*, char const*)` |
| A | 0x2882A0 | `RtAnimAnimationStreamWrite(RtAnimAnimation const*, RwStream*)` |
| A | 0x288374 | `RtAnimAnimationStreamGetSize(RtAnimAnimation const*)` |
| A | 0x288394 | `RtAnimAnimationGetNumNodes(RtAnimAnimation const*)` |
| A | 0x2883D8 | `RtAnimInterpolatorCreate(int, int)` |
| A | 0x28844C | `RtAnimInterpolatorDestroy(RtAnimInterpolator*)` |
| A | 0x288460 | `RtAnimInterpolatorSetCurrentAnim(RtAnimInterpolator*, RtAnimAnimation*)` |
| A | 0x288588 | `RtAnimInterpolatorSetKeyFrameCallBacks(RtAnimInterpolator*, int)` |
| A | 0x288608 | `RtAnimInterpolatorSetAnimLoopCallBack(RtAnimInterpolator*, RtAnimInterpolator* (*)(RtAnimInterpolator*, void*), void*)` |
| A | 0x288610 | `RtAnimInterpolatorSetAnimCallBack(RtAnimInterpolator*, RtAnimInterpolator* (*)(RtAnimInterpolator*, void*), float, void*)` |
| A | 0x28861C | `RtAnimInterpolatorCopy(RtAnimInterpolator*, RtAnimInterpolator*)` |
| A | 0x288648 | `RtAnimInterpolatorSubAnimTime(RtAnimInterpolator*, float)` |
| A | 0x2887B4 | `RtAnimInterpolatorAddAnimTime(RtAnimInterpolator*, float)` |
| A | 0x2889AC | `RtAnimInterpolatorSetCurrentTime(RtAnimInterpolator*, float)` |
| A | 0x2889E0 | `RtAnimAnimationMakeDelta(RtAnimAnimation*, int, float)` |
| A | 0x288B84 | `RtAnimInterpolatorBlend(RtAnimInterpolator*, RtAnimInterpolator*, RtAnimInterpolator*, float)` |
| A | 0x288C24 | `RtAnimInterpolatorAddTogether(RtAnimInterpolator*, RtAnimInterpolator*, RtAnimInterpolator*)` |
| A | 0x288CB4 | `RtAnimInterpolatorCreateSubInterpolator(RtAnimInterpolator*, int, int, int)` |
| A | 0x288D4C | `RtAnimInterpolatorBlendSubInterpolator(RtAnimInterpolator*, RtAnimInterpolator*, RtAnimInterpolator*, float)` |
| A | 0x288F7C | `RtAnimInterpolatorAddSubInterpolator(RtAnimInterpolator*, RtAnimInterpolator*, RtAnimInterpolator*)` |

### `RWMBR/SDK/tool/bmp/rtbmp.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| P | 0x289034 | `RtBMPImageRead(char const*)` |
| P | 0x289664 | `BMPImageSetSpan(RwImage*, int, unsigned char*, int, int)` |
| P | 0x289DDC | `RtBMPImageWrite(RwImage*, char const*)` |

### `RWMBR/SDK/tool/charse/chrprint.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| P | 0x28A1B4 | `RtCharsetBufferFlush()` |
| P | 0x28A308 | `RtCharsetPrintBuffered(RwRaster*, char const*, int, int, int)` |
| P | 0x28A478 | `CharsetProcessString(char const*, unsigned int, RwRaster*, int, int, RwOpenGLVertex*, unsigned short*, unsigned short, int)` |
| P | 0x28A768 | `RtCharsetPrint(RwRaster*, char const*, int, int)` |

### `RWMBR/SDK/tool/charse/rtcharse.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| A | 0x28A9F8 | `_rtCharsetAtariFontGet(RtCharsetDesc*, int*)` |
| A | 0x28AA30 | `RtCharsetGetDesc(RwRaster*, RtCharsetDesc*)` |
| P | 0x28AA94 | `RtCharsetSetColors(RwRaster*, RwRGBA const*, RwRGBA const*)` |
| A | 0x28AC08 | `RtCharsetDestroy(RwRaster*)` |
| P | 0x28AC78 | `RtCharsetCreate(RwRGBA const*, RwRGBA const*)` |
| A | 0x28AD28 | `RtCharsetClose()` |
| A | 0x28AD7C | `RtCharsetOpen()` |

### `RWMBR/SDK/tool/png/rtpng.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| P | 0x2AD4D0 | `RtPNGImageWrite(RwImage*, char const*)` |
| P | 0x2AD874 | `PNGMalloc(png_struct_def*, unsigned long)` |
| P | 0x2AD88C | `PNGFree(png_struct_def*, void*)` |
| P | 0x2AD8A4 | `PNGWrite(png_struct_def*, unsigned char*, unsigned long)` |
| P | 0x2AD8C4 | `PNGFlush(png_struct_def*)` |
| P | 0x2AD8C8 | `RtPNGImageRead(char const*)` |
| P | 0x2ADD5C | `PNGRead(png_struct_def*, unsigned char*, unsigned long)` |

### `RWMBR/SDK/tool/quat/rtquat.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| P | 0x2B6948 | `QuatFromXDiagDomMatrix(RtQuat*, RwMatrixTag const*)` |
| P | 0x2B69D8 | `QuatFromZDiagDomMatrix(RtQuat*, RwMatrixTag const*)` |
| P | 0x2B6A68 | `QuatFromYDiagDomMatrix(RtQuat*, RwMatrixTag const*)` |

### `RWMBR/SDK/tool/slerp/rtslerp.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| A | 0x2B7060 | `RtSlerpCreate(int)` |
| A | 0x2B71FC | `RtSlerpDestroy(RtSlerp*)` |
| A | 0x2B74CC | `RtQuatSetupSlerpCache(RtQuat*, RtQuat*, RtQuatSlerpCache*)` |

### `RWMBR/SDK/tool/tilerd/rttilerd.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| P | 0x2B7990 | `RtTileRender(RwCamera*, int, int, int, int, RwCamera* (*)(RwCamera*, int, int, void*), RwImage* (*)(RwImage*, int, int, void*), void*)` |
| P | 0x2B7FFC | `RtTileDefaultArchive(RwImage*, int, int, void*)` |
