# Batch48 WAVE15 — free interior GenerateCommon, stub out-param, seed argumen salah tipe

HEAD `ada8068`, verified 15.184/18.265 pada penugasan.
Host saja: tanpa ADB/run baru, tanpa commit/push, tanpa
klaim kenaikan verified. Label: TERAMATI / INFERENSI /
BELUM TERBUKTI.

Baseline batch47 `wave15` (TERAMATI jsonl): 469 pass /
4 fail / 30 crash dari 503.

Kaveat bukti biner: disassembly lokal memakai
`device-test/build/lib/arm64-v8a/libGTASA.so` SHA-256
`ab39a4ce…`, bukan build terkunci `12527bfd…`; alamat
simbol sama dengan ledger. Rerun perangkat menentukan.

## 1. AKAR SOURCE: GenerateCommon free pointer interior (TERAMATI)

`RwMeshOp.cpp` GenerateCommon mengalokasi outMesh satu
blok (`sizeof(RpMesh) + stripLen*2`, indices = outMesh+1)
lalu `EngineFree(outMeshes[i]->indices)` — free interior,
abort sig6. Disasm asli TriStripMeshGenerate 0x2C135C
`ldr x0,[x23]` (= outMeshes[i]) sebelum engine-free.
Fix: `EngineFree(outMeshes[i])`.

Kluster yang ditarget: world_06..11 (Default/Exhaustive/
Preprocess x winding), handy_25/27 ConvertGeometryToTS
(TS set flags|1 lalu RpGeometryUnlock -> _rpMeshOptimise
tristrip; TL lulus karena early-return), sebagian
world_21 optimise iter tristrip. Ini bug reversed nyata,
bukan pelonggaran oracle.

## 2. Fail matfx bump: stub slot 9 tidak mengisi out-param (TERAMATI)

4 fail tersisa semua `log[3/4].c orig=0 rev=20302`
(0x4F4E). Log itu flags RwRasterCreate dari
RwImageFindRasterFormat, yang membaca cType/cFormat dari
stack raster yang diisi stdFunc slot 9
(ImageFindRasterFormat). Stub generik return sukses tanpa
menulis out-raster, jadi flags = residu stack per sisi.
Kontrak asli `_rwOpenGLImageFindRasterFormat` (BaConvGl):
width/height dari image, depth 0, cType/cFormat terisi.
Fix fixture: `imageFindRasterFormatStub` di eng+0xC8
mengisi dims image, depth 0, cType=type, cFormat=0x05.
Target: matfx_20/29/36/38.

## 3. Seed argumen salah tipe / interior-free (TERAMATI pola)

Semua di `test_wave15_rw.cpp`, oracle tidak dilonggarkan:

- skin_28/39 SplitDataCreate/Destroy: seed split
  matrixRemapIndices = aux+0x4C0 interior; create/destroy
  free pointer itu -> abort kedua sisi. Seed null untuk
  kedua entry (keadaan pra-create yang valid); entry
  stream tetap seed split terisi. Lane split hasil create
  (data+numBones tak sejajar) dinormalisasi ke kelas heap
  di runEntry, null-vs-pointer + counts tetap eksak.
- skin_24/33/34 PrepareAtomicMatrix (Aaa): view1 hierarchy
  di-seed layout skin -> flags=2 NOMATRICES,
  pNodeInfo=1, fault di RwFrameGetLTM. View1 kini seed
  hierarchy (flags 0, 2 node, matriks identitas, frame
  hidup).
- hanim_20 SetCurrentAnim (aa): view1 animation di-seed
  interpolator -> interpInfo menunjuk struct currentAnim,
  callback sampah. View1 kini seed animation.
- hanim_46 HierarchyDestroy: aux hierarchy free
  pNodeInfo/currentAnim interior. Argumen diganti
  hierarchy asli hasil enrich (create+attach).
- world_21 _rpMeshOptimise: menghancurkan build mesh;
  meshTriangles aux interior abort di free. Argumen
  diganti objek `_rpBuildMeshCreate` asli, 2 segitiga sama.
- world_12 GenerateTriStrip: view1 RpTriStripData
  stripCB = pointer meshTriangles, dipanggil sebagai
  kode (sig11). stripCB kini RpTriStripMeshQuick asli
  per sisi, ignoreWinding 0.
- world_30/31 WriteSect/WorldRights: pipeline null di
  seed build-mesh, body deref pipeline+0x40 unchecked.
  Seed pipeline di sector+0xD8/world+0xA0 -> aux+0x400,
  pluginId 0x120/extra 7 di +0x40/+0x44.
- world_38/39 Tie/LightTieDestroy: seed build-mesh,
  unlink lewat lane hitungan segitiga di +0 (sig11).
  Seed link self-linked yang benar + atomic/sector/
  light hidup. FreeListFree atas aux asing return
  nullptr tanpa menulis (RwMemory TERAMATI), jadi
  snapshot aux tetap deterministik.
- txd_07 TxdStoreFindCB: tanpa database ter-load,
  GetDatabase("gta_int"/"gta3") null, Register(null)
  lalu GetTexture deref registered null. Seed dua
  database loaded kosong (TDBArray loaded, name
  +0x08, hashOffsets +0x100, numHashes 1) sehingga
  pencarian miss bersih dan jatuh ke dict walk.
  Fork-per-case menampung mutasi global.

## 4. Render/instance: seed instance + gate DrawStored (BELUM TERBUKTI)

matfx_42/43, world_05/34/35. Akar seed TERAMATI:
matfx_42 view0 generic (self-link di +0x30 dibaca sebagai
numMeshes/material), matfx_43 view0 bukan instance data.
Kini view0 di-seed RwResEntry+header+1 instance
(material fx.mat, vertexAlpha 0) / instance langsung.

DrawStored deref handle emu array; fixture ini tidak
punya GL device. Seed memakai gate engine sendiri:
`_rpSkipBlendRender(true)` + `emu_InternalBlendEnabled=1`
membuat DrawStored return sebelum draw, sementara
instance/render-state/dispatch material tetap jalan di
kedua sisi. BELUM TERBUKTI cukup: instance CB world
(emu ArraysStore, vertex array) dan bump render matfx
(SetTextureRaster raster masked, emu_glIsEnabled/Disable)
bisa crash/fail di titik lain pada rerun — itu hasil
jujur berikutnya, bukan regresi pass. Alpha-0 skip
ditolak sebagai jalan pintas karena dispatch efek tidak
teruji sama sekali.

## 5. Sisa crash yang tidak disentuh

- txd_26 ReadVideoCardCapsFile: CFileMgr::OpenFile ->
  OS_FileOpen platform layer tanpa storage terdaftar;
  akar persis BELUM TERBUKTI (core15 weapon-file juga
  BELUM TERBUKTI soal path mapping OS_FileOpen).
- txd_40/42 ConvertingTexturesScreen/DealWithTxdWriteError:
  DoRWStuffStartOfFrame + font/loading-screen state;
  butuh state platform/font, bukan seed fixture ini.
  DealWith juga loop sampai escape/quit.
Ketiganya dibiarkan crash jujur; jangan longgarkan
oracle untuknya.

## 6. File diubah + compile-check

- `source/game/Renderer/RwMeshOp.cpp` (free outMesh)
- `device-test/native/tests/test_wave15_rw.cpp`
  (stub slot 9, seed per-entry di atas)
- File ini.

Compile-check TERAMATI bersih: host g++ -fsyntax-only
dan NDK aarch64-linux-android26-clang++ -std=c++17 -fPIC
-O2 -fsyntax-only untuk kedua TU. File bersama
(cases.inc, CMakeLists, ledger/*, docs/*, RESULTS.md)
tidak disentuh; dirty file lain di tree milik slice
paralel (hud/wave13/ped).

## 7. Rerun yang diminta integrator

Grup `wave15` penuh (503 kasus). Pool target: fail
matfx x4; crash world_06..12/21/30/31/38/39,
handy_25/27, skin_24/28/33/34/39, hanim_20/46,
txd_07, matfx_42/43, world_05/34/35. Sisa yang
diharapkan tetap crash: txd_26/40/42. Verified hanya
naik dari pass A/B perangkat; tidak ada angka kenaikan
diklaim dari host.
