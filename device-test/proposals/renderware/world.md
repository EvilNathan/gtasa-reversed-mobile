# Proposal A/B device-test — RenderWare `world` (worker 8/10)

Status: DRAFT proposal, belum diimplementasikan, belum ada bukti perangkat.
Semua klaim di bawah INFERENSI dari source reversed + pola adapter yang sudah
ada, kecuali yang ditandai TERAMATI (ledger / header test / isi source).

## Cakupan (TERAMATI, dihitung via python csv)

Filter: `subsystem=RenderWare`, `status!=verified`,
`source_file_dwarf` diawali `RWMBR/SDK/world/` di
`ledger/functions-arm64.csv`.

- **Total: 190 fungsi, semuanya `reversed`** (bukan ±191).
- Di prefix yang sama sudah ada 200 `verified` — terutama lewat case
  `rw2/world`, `rw2/clump`, `rw2/geometry` di
  `device-test/native/tests/test_rw2.cpp`. Sisa 190 ini persis yang
  dulu sengaja tidak diklaim.
- **84 dari 190 adalah TU-static (`_ZL…`)**. Aturan header `test_rw2.cpp`
  (TERAMATI): static tidak pernah diklaim, karena `libdtrev` link dengan
  `--allow-multiple-definition` sehingga `rev__ZL…` bisa resolve ke body
  TU lain yang namanya sama. Jadi plafon klaim langsung = 106 fungsi publik.

## Hasil klasifikasi

| Kategori | Jumlah | Arti |
|---|---:|---|
| bisa-A/B | **80** | publik, bisa diklaim langsung dengan infra harness yang ada |
| parsial | **22** | publik, hanya jalur dispatch/degenerate/emu-tanpa-GL yang terjangkau; klaim penuh akan melebih-lebihkan |
| tidak-bisa | **88** | 84 TU-static (tak bisa diklaim langsung) + 4 publik emu-GL nyata |
| **Total** | **190** | |

Per file (bisa/parsial/tidak):

| File DWARF | n | bisa | parsial | tidak |
|---|---:|---:|---:|---:|
| baworobj.cpp | 42 | 3 | 2 | 37 |
| bameshop.cpp | 28 | 16 | 0 | 12 |
| pipe/p2/mbr/openglpipe.cpp | 20 | 12 | 7 | 1 |
| babinwor.cpp | 19 | 14 | 0 | 5 |
| pipe/p2/mbr/opengllights.cpp | 16 | 7 | 2 | 7 |
| baclump.cpp | 14 | 2 | 1 | 11 |
| pipe/p2/mbr/native.cpp | 13 | 11 | 2 | 0 |
| pipe/p2/bapipew.cpp | 9 | 6 | 2 | 1 |
| baworld.cpp | 7 | 1 | 1 | 5 |
| pipe/p2/mbr/nodeOpenGLAtomicAllInOne.cpp | 7 | 1 | 3 | 3 |
| pipe/p2/mbr/wrldpipe.cpp | 7 | 5 | 2 | 0 |
| pipe/p2/mbr/nodeOpenGLWorldSectorAllInOne.cpp | 5 | 1 | 0 | 4 |
| balight.cpp | 2 | 0 | 0 | 2 |
| basector.cpp | 1 | 1 | 0 | 0 |

## Infra yang sudah terbukti (TERAMATI dari test_rw2.cpp / test_rwcore.cpp)

Harness TIDAK membuka engine sungguhan. Yang sudah jalan dan bisa dipakai
ulang untuk kelompok ini:

- RwGlobals fabrikasi per sisi (`openEngine`): tabel memory/string/file →
  libc/stub pencatat, `stdFunc` + `fpSystem` → stub pencatat per slot.
- Module-open per sisi di offset tetap (`kOffWorld=0x8C0`,
  `kOffSector=0x8E0`, `kOffClump=0x7F0`, `kOffGeometry=0x800`,
  `kOffMesh=0x820`, `kOffLight=0x860`, …). Case `rw2/world` bahkan
  memfabrikasi globals modul world di `eng+0` karena `WorldOpen` static.
- Konstruksi sintetis yang sudah terverifikasi: `RpWorldCreate` (1 sector
  kosong), `RpClumpCreate`, `RpAtomicCreate`, `RpLightCreate`,
  `RwCameraCreate`, add/remove atomic/clump/light/camera ke world,
  `RpGeometryCreate`, build-mesh (`_rpBuildMeshCreate/AddTriangle`),
  stream memori (`memStreamWrite/Read`) + banding bytes.
- Normalisasi output: pointer → null/non-null/offset, urutan callback,
  refcount; float pakai toleransi `expectMem/expectF32`.
- Tiap case fork child sendiri: crash satu case tidak membunuh run.
  Ini penting untuk fungsi ber-quirk deref-unchecked (di bawah).

Konsekuensi: "butuh engine" hampir tidak pernah jadi penghalang di
kelompok ini. Penghalang nyata hanya tiga: (1) static `_ZL`,
(2) panggilan langsung `emu_gl*`/`emu_Arrays*` (bukan lewat tabel stub,
jadi tidak bisa di-intercept; tanpa konteks GL perilakunya BELUM
TERBUKTI), (3) `RxPipelineExecute` nyata.

## Analisis per kelompok

### babinwor.cpp (19) → source/game/Renderer/RwBinWorld.cpp — 14 bisa
Stream world murni CPU + mem-stream yang sudah ada polanya (geometry/
clump/light stream sudah verified dengan cara sama).
- Rights 6 fungsi: baca/tulis int32 pluginId+extraData ke stream;
  quirk TERAMATI: `_rpWriteWorldRights` deref `world->pipeline`
  unchecked → world sintetis harus punya pipeline non-null (atau
  pipeline palsu dengan word di +0x40). State global
  `lastSeenWorld/SectRightsPluginId+ExtraData` per sisi terpisah
  (orig vs rev globals beda) — bandingkan lewat perilaku read→size,
  jangan baca globalnya langsung.
- `RpWorldStreamGetSize/Write/Read` + 3 `ChunkInfoRead`: world sintetis
  kosong + sector terisi sintetis (verts/polys/materials di-poke ke
  array sector, mesh dibangun via unlock seperti case world).
  Roundtrip write→read→write, banding bytes + ukuran. Jalur
  plane-sector (BSP) hanya terjangkau lewat 5 static-nya → tidak
  diklaim; tapi bisa dilatih tak langsung dengan mem-poke
  `world->rootSector` ke `RpPlaneSector` sintetis yang anaknya world
  sector. Itu cakupan tak langsung, bukan klaim.
- `_rpBinaryWorldOpen/Close`: pasangan module-open biasa di offset
  fabrikasi.

### baclump.cpp (14) → RwClump.cpp — 2 bisa, 1 parsial, 11 static
- `RpClumpRender` **bisa sebagai dispatch**: iterasi atomic list,
  cek `object.flags&4`, `RwFrameGetLTM`, panggil `renderCallBack`
  atomic (+0x70). Dengan renderCB pencatat, yang terbukti: urutan,
  skip atomic non-renderable, quirk hasil-null-tapi-terus-render.
  Render nyata tidak terbukti — catat di komentar case seperti pola
  header test_rw2, jangan klaim lebih.
- `RpAtomicInstance` **bisa dispatch**: geometry sintetis
  (numMorphTargets≠1 → 0; flag native → 1; selain itu flag
  0x02000000 dipasang, renderCB pencatat dipanggil, flag jadi
  0x01000000). Quirk: geometry null = deref crash (fork child
  menampung; jangan jadikan case).
- `AtomicDefaultRenderCallBack` **parsial**: ujungnya
  `RxPipelineExecute(pipeline, atomic, 1)`; pipeline null → ambil
  default dari pipe-globals. Pipeline kosong sintetis mungkin
  execute tanpa node (BELUM TERBUKTI) — itu pun hanya membuktikan
  dispatch, bukan render.
- 11 static (tidy-destroy, ext init/deinit, AtomicSync, ClumpCallBack,
  GeometryListInitialize, ClumpAtomicStreamWrite/Read): tidak diklaim;
  sebagian sudah terlatih tak langsung oleh case clump stream/clone
  yang verified.

### balight.cpp (2) → RpLight.cpp — 2 static
`LightSync`, `LightTidyDestroyLight`: tak bisa diklaim; terlatih tak
langsung via frame sync + `RpLightDestroy` (verified).

### bameshop.cpp (28) → RwMeshOp.cpp — 16 bisa, 12 static
Kelompok paling bersih: murni CPU, tanpa GL, tanpa device. Infra
build-mesh sudah verified (`geometry_s4a_buildmesh`).
- 7 generator tri-strip (trivial/default/ignore-winding/preprocess/
  exhaustive + varian) + `_rpTriListMeshGenerate` + `_rpMeshOptimise`:
  `RpBuildMesh` sintetis (grid, strip panjang, segitiga degenerate,
  material campur), banding `RpMeshHeader` hasil: numMeshes,
  totalIndices, urutan index, material per mesh (normalisasi pointer
  material → indeks). Exhaustive pada mesh besar bisa lambat —
  batasi ukuran input.
- `RpTriStripDefaultCost`, `RpTriStripPolygonFollowStrip`,
  `RpTriStripMeshTunnel`, `RpTriStripMeshQuick`: butuh
  `RpTriStripMesh/Polygon` sintetis sesuai layout RwMeshOp.h
  (konstruktornya static `_rpTriStripMeshCreate`, jadi struct
  dibangun tangan). Bisa, tapi adapter-nya paling rapuh di kelompok
  ini — layout harus persis DWARF.
- `RpMeshSet/GetTriStripMethod`: global method+data di mesh-globals
  engine; set → get → kembalikan default sesudahnya (state global
  bersama per sisi; jangan bocor ke sub-case lain dalam case sama).
- 12 static tri-strip internal: tak diklaim, terlatih tak langsung
  lewat generator publik di atas. Ini cakupan tak langsung terbesar
  yang realistis didapat.

### basector.cpp (1) → RpSector.cpp — 1 bisa
`RpWorldSectorRender`: tail-call `curWorld->renderCallBack(sector)`
tanpa null-check (quirk TERAMATI). Bisa dispatch: pasang curWorld
sintetis (engine+0x08) dengan renderCB pencatat. Jangan uji null.

### baworld.cpp (7) → RwWorld.cpp — 1 bisa, 1 parsial, 5 static
- `RpWorldPluginAttach` **bisa, case sendiri**: registrasi 8 plugin
  engine (material/mesh/geometry/clump/light/sector/world/binary) +
  extensions + `_rxWorldDevicePluginAttach`. Bandingkan return +
  offset plugin yang dihasilkan. Risiko: menggeser offset registrasi
  untuk apa pun sesudahnya di child yang sama → isolasi satu case,
  jangan gabung dengan case lain yang mengasumsikan offset.
- `RpWorldRender` **parsial**: `RwCameraForAllSectorsInFrustum`
  (curCamera) → static `WorldSectorRender` → sector renderCB +
  atomic renderCB pencatat + frustum test sphere. Dispatch-nya
  terjangkau penuh dengan camera sintetis (plane frustum di-poke,
  pola case camera), render nyatanya tidak.
- Static: `WorldSectorRender` (tak langsung via RpWorldRender),
  `WorldSectorDeinstanceAll`/`WorldSectorDestroyRecurse` (tak
  langsung via `RpWorldDestroy` verified), `WorldOpen/Close` (sudah
  difabrikasi manual di case world; tak langsung).

### baworobj.cpp (42) → RwWorldObj.cpp — 3 bisa, 2 parsial, 37 static
File terbesar, tapi hampir semua static: ext init/deinit/copy
(camera/atomic/clump/light), plugin stream mesh/native geometry &
sector, add/remove clump-atomic/light/camera, dan sync
(`WorldCameraSync/Begin/EndUpdate`, `WorldAtomicSync`,
`WorldLightSync`). Semua tak bisa diklaim langsung; sebagian besar
sudah terlatih tak langsung oleh case world verified
(add/remove clump/atomic/light/camera memasang ext + sync function).
Sync BSP-walk (atomic/light pindah sector) BELUM tentu terlatih —
untuk melatihnya: atomic di world + frame digeser + sync dipanggil
lewat `object.sync` function pointer, bandingkan tie list sector.
Itu usulan case tak-langsung, tetap tanpa klaim ledger.
- `_rpTieDestroy`, `_rpLightTieDestroy` **bisa**: tie sintetis di
  list sector, bandingkan list sesudah destroy + free-list.
- `RwCameraForAllSectorsInFrustum` **bisa**: BSP sintetis (plane
  sector + world sector) + plane frustum camera di-poke; callback
  pencatat membuktikan urutan/pruning. Ini juga fondasi RpWorldRender.
- `RwCameraForAllClumpsInFrustum/NotInFrustum` **parsial**: butuh
  clump+atomic+tie di sector + camera ext; dispatch saja, setup
  terberat di kelompok ini. Signatur `(RwCamera*, void*)` /
  `(RwCamera*, int, void*)` — data callback harus dibaca dari source
  sebelum adapter ditulis (BELUM TERBUKTI dari demangled saja).

### pipe/p2/bapipew.cpp (9) → RpPipeWorld.cpp — 6 bisa, 2 parsial, 1 static
- `RpGeometryIsCorrectlySorted`, `RpGeometrySortByMaterial` **bisa**:
  geometry sintetis multi-material; callback sort pencatat;
  quirk TERAMATI: geometry native skip scan (selalu sorted),
  alloc gagal → nullptr tanpa menulis *result. `SortVertsByMaterialCB`
  static tak diklaim (terlatih via qsort di SortByMaterial).
- 3 setter default pipeline **bisa**: slot pipe-globals
  (engine+`_rxPipelineGlobalsOffset`); nullptr → substitusi platform
  pipeline (quirk). Kembalikan slot sesudahnya.
- `_rpWorldPipeAttach` **bisa** (return 1 konstan, TERAMATI).
- `_rpWorldPipelineOpen/Close` **parsial**: membuat/menghancurkan
  platform pipeline (RxPipelineCreate/Lock/AddFragment) dan jalur
  atomic menyentuh lights-open emu. Buktikan return + slot terisi/
  kosong saja.

### pipe/p2/mbr/native.cpp (13) → NativePipe.cpp — 11 bisa, 2 parsial
- Murni/sintetis **bisa**: `_rpGeometryNativeCompressNormal/TexCoord`
  (termasuk NaN→0, clamp), `VertexAttrFormatToGL` (tabel + out-of-range
  → 0), `_rpGeometryNeedsPrecideUVs` (quirk: negatif besar tidak
  dihitung), `_rpGeometryNeedsPreciseSkin`, `_rpGeometryNativeSize`,
  `_rpGeometryStreamBuilder::WriteStreamInfo` (builder sintetis +
  mem-stream), trio world-sector native (write/size/read nyaris no-op,
  TERAMATI — tetap bandingkan return persis).
- `_rpGeometryNativeWrite` **bisa**: geometry sintetis (posisi/uv/
  normal/prelit/skin varian flag) + mem-stream, banding bytes.
  State global `streams` di-reset di dalam fungsi (TERAMATI
  `streams.numEntries=0`) jadi deterministik; tapi buffer
  `ownsBuffer` dibebaskan di dalamnya — jangan pakai ulang pointer
  sesudah call.
- `RegisterStream` **parsial**: append ke global `streams`; hanya
  teramati lewat NativeWrite sesudahnya.
- `_rpGeometryNativeRead` **parsial**: `emu_ArraysReset/VertexAttrib/
  Store` — vertex-buffer store emu; field geometry hasil mungkin
  bisa dibandingkan, isi buffer emu tidak (BELUM TERBUKTI tanpa GL).

### pipe/p2/mbr/nodeOpenGLAtomicAllInOne.cpp (7) — 1 bisa, 3 parsial, 3 static
- `RxNodeDefinitionGetOpenGLAtomicAllInOne` **bisa**: bandingkan field
  struct definisi (nama, privateDataSize 0x28, flag), function pointer
  dinormalisasi non-null (alamat orig vs rev pasti beda).
- Node/instance-vertex-array/lighting-CB **parsial**: ujungnya
  instance+lighting+render emu; instance vertex array sebagian CPU
  tapi menyentuh emu arrays.
- Static init/instance/reinstance CB: tak diklaim.

### pipe/p2/mbr/nodeOpenGLWorldSectorAllInOne.cpp (5) — 1 bisa, 4 static
Sama: hanya getter definisi node yang bisa; node/init/instance/
lighting static + emu.

### pipe/p2/mbr/opengllights.cpp (16) → OpenGLLights.cpp — 7 bisa, 2 parsial, 7 tidak
- **Bisa**: `GetNextLightApplied`/`ClearLightApplied` (array global
  `openglLightApplied[8]`; quirk TERAMATI slot 0 tak dicek, slot 7
  terbalik — reset via Clear di kedua sisi sebelum urutan uji),
  `_rpOpenGLLightPluginAttach` (registrasi plugin light, bandingkan
  offset), 4 accessor attenuation/soft-spot (butuh attach dulu agar
  `rpOpenGLLightOffset` valid; light sintetis; soft-spot hanya
  subType 130, selain itu 0).
- **Parsial**: `_rwOpenGLLightsOpen/Close` — `emu_glIsEnabled`
  dipanggil langsung; tanpa konteks GL hasilnya BELUM TERBUKTI
  (mungkin 0 di kedua sisi, mungkin crash di orig). Uji hanya di
  case fork sendiri dan terima hasil apa adanya; jangan jadikan
  prasyarat case lain.
- **Tidak**: `Enable/GlobalLightsEnable/LocalLightEnable/
  SetMaterialProperties` — `emu_glLight*/glMaterial*` nyata, state
  GL tidak bisa dibandingkan dari harness ini.
- 3 static ctor/dtor/copy plugin: tak diklaim; terlatih tak langsung
  via attach + RpLightCreate/clone.

### pipe/p2/mbr/openglpipe.cpp (20) → OpenGLPipe.cpp — 12 bisa, 7 parsial, 1 static
- **Bisa**: 10 accessor privateData node (set/get instance/reinstance/
  lighting/render CB + instanceDLandVA; node sintetis, privateData di
  +0x28, TERAMATI), `_rxOpenGLMeshGetNumVerticesAndMinIndex` (murni),
  `_rxOpenGLReinstance` sebagai dispatch (instanceCB pencatat,
  numMeshes 0 / CB null → 1).
- **Parsial**: `_rxOpenGLInstance` (dispatch instanceCB + alokasi
  resEntry bisa; jalur display-list/vertex-array emu tidak),
  `DrawStored` + `DefaultAllInOneRenderCB` (emu draw/blend),
  `PipelineInit/Term` (emu_glIsEnabled + refcount global
  `openglAllInOneInitRefCount` — pasangan init/term harus seimbang
  per sisi), `_rpSkipBlendRender/_rpSkipNonblendRender` (write-only;
  quirk arg diabaikan di Nonblend; efek hanya terlihat di render CB
  emu → klaim lemah, pertimbangkan tidak diklaim).
- Static `openglResEntryDestructor`: tak diklaim; jalur
  emuArrayRef-null terlatih tak langsung via _rxOpenGLInstance.

### pipe/p2/mbr/wrldpipe.cpp (7) → WorldPipe.cpp — 5 bisa, 2 parsial
- **Bisa**: `_rxWorldDevicePluginAttach` (= light plugin attach),
  create/destroy material pipelines (no-op/return 1, TERAMATI),
  create/destroy world-sector pipelines (RxPipelineCreate + node
  definition sector + slot platform/default; quirk TERAMATI:
  setter(nullptr) dulu saat destroy, pipeline lama ditimpa tanpa
  destroy saat create).
- **Parsial**: create/destroy atomic pipelines — sama tapi ditambah
  lights-open/close emu; quirk slot menggantung bila lights-open
  gagal. Buktikan slot + return saja.

## State global yang harus dikelola adapter

- RwGlobals fabrikasi per sisi + offset modul tetap (pola test_rw2).
  `curWorld` engine+0x08 dan `curCamera` ditukar masuk hanya selama
  dibutuhkan lalu dipulihkan (case world sudah mencontohkan, karena
  globals modul world difabrikasi menimpa area itu).
- Pipe-globals (`_rxPipelineGlobalsOffset`): slot platform/default
  pipeline — simpan & pulihkan; jangan bocor antar sub-case.
- Registrasi plugin: offset berubah permanen dalam satu child →
  `RpWorldPluginAttach` dan `_rpOpenGLLightPluginAttach` di case
  terisolasi / urutan tetap yang sama di kedua sisi.
- Global per-TU yang tak terjangkau langsung: `lastSeen*Rights*`
  (babinwor), `streams` (native), `openglLightApplied[8]` +
  `rpOpenGLLightOffset` (opengllights), `openglAllInOneInitRefCount`
  + skip-blend flag (openglpipe), method tri-strip (bameshop).
  Semua terpisah orig vs rev; reset lewat fungsi publiknya
  (ClearLightApplied, set-method kembali, init/term berpasangan)
  atau terima sebagai bagian urutan uji yang identik di kedua sisi.
- Free-list tie/light-tie/world-list: dibuat oleh module-open;
  destroy berulang tanpa create mengacaukan perbandingan list.

## Risiko

1. **Klaim dispatch ≠ render.** RpClumpRender/RpWorldRender/
   RpWorldSectorRender/RpAtomicInstance/_rxOpenGLReinstance hanya
   terbukti dispatch-nya. Komentar case wajib menyatakan itu, seperti
   header test_rw2; kalau integrator menilai itu tak cukup untuk
   `verified`, turunkan 5 fungsi itu ke parsial (bisa 80→75).
2. **emu_* tanpa konteks GL** (lights open/close, pipeline init/term,
   native read): perilaku orig BELUM TERBUKTI; bisa crash/berbeda
   antar perangkat. Isolasi fork, jangan jadi prasyarat.
3. **Deref unchecked** (write-rights pipeline, sector-render curWorld,
   atomic-instance geometry, lights-term array): input null bukan
   case yang sah; fork menampung crash tapi hasil crash-vs-crash
   bukan bukti perilaku.
4. **Layout struct sintetis** (RpTriStripMesh/Polygon, plane sector,
   builder native): salah offset = crash atau lolos semu. Ambil dari
   header reversed (RwMeshOp.h, RwWorld.h, NativePipe.h), static_assert
   ukuran/offset seperti test_rwcore.
5. **Exhaustive tri-strip** pada input besar: waktu jalan meledak;
   batasi segitiga.
6. **Pollusi registrasi/offset** dalam satu child (plugin attach,
   method tri-strip, slot pipeline): urutan identik kedua sisi +
   pulihkan state, atau case terpisah.

## Urutan implementasi yang disarankan

1. Murni tanpa engine (draft `world.cpp` di folder ini): compress,
   VertexAttrFormatToGL, NeedsPrecise*, MeshGetNumVerticesAndMinIndex,
   accessor privateData, getter node definition, GetNext/ClearLightApplied.
2. bameshop generator + method set/get (infra build-mesh sudah ada).
3. babinwor stream world + rights; native write/size/stream-info.
4. bapipew sort + setter pipeline; wrldpipe sector pipelines.
5. Dispatch render: clump/atomic-instance/sector-render, frustum
   sectors, tie destroy; lalu parsial frustum clumps + world render.
6. Terakhir/opsional: plugin attach terisolasi, lights open/close,
   pipeline init/term, native read — terima parsial apa adanya.

Draft adapter untuk langkah 1 ada di `world.cpp` sebelah file ini
(belum terhubung ke build/cases.inc; pola `c.pair` + mangled verbatim
dari ledger, tanpa engine). Langkah 2–6 butuh infra `Eng/Side/
openEngine` dari test_rw2.cpp yang masih di anonymous namespace —
integrator perlu mengangkatnya atau menulis case di dalam test_rw2.cpp.

## Lampiran: klasifikasi per fungsi (190)

| File | Fungsi | Kategori | Alasan (parsial/tidak) |
|---|---|---|---|
| babinwor.cpp | `_rpReadWorldRights` | bisa |  |
| babinwor.cpp | `_rpWriteWorldRights` | bisa |  |
| babinwor.cpp | `_rpSizeWorldRights` | bisa |  |
| babinwor.cpp | `_rpReadSectRights` | bisa |  |
| babinwor.cpp | `_rpWriteSectRights` | bisa |  |
| babinwor.cpp | `_rpSizeSectRights` | bisa |  |
| babinwor.cpp | `RpWorldStreamGetSize` | bisa |  |
| babinwor.cpp | `PlaneSectorStreamGetSize` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| babinwor.cpp | `RpWorldStreamWrite` | bisa |  |
| babinwor.cpp | `WorldSectorStreamWrite` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| babinwor.cpp | `PlaneSectorStreamWrite` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| babinwor.cpp | `RpWorldStreamRead` | bisa |  |
| babinwor.cpp | `WorldSectorStreamRead` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| babinwor.cpp | `PlaneSectorStreamRead` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| babinwor.cpp | `_rpWorldSectorChunkInfoRead` | bisa |  |
| babinwor.cpp | `_rpPlaneSectorChunkInfoRead` | bisa |  |
| babinwor.cpp | `_rpWorldChunkInfoRead` | bisa |  |
| babinwor.cpp | `_rpBinaryWorldClose` | bisa |  |
| babinwor.cpp | `_rpBinaryWorldOpen` | bisa |  |
| baclump.cpp | `AtomicDefaultRenderCallBack` | parsial | butuh RxPipelineExecute nyata (pipeline kosong = dispatch saja) |
| baclump.cpp | `ClumpTidyDestroyClump` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baclump.cpp | `ClumpTidyDestroyAtomic` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baclump.cpp | `ClumpInitCameraExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baclump.cpp | `ClumpDeInitCameraExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baclump.cpp | `ClumpInitLightExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baclump.cpp | `ClumpDeInitLightExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baclump.cpp | `RpClumpRender` | bisa |  |
| baclump.cpp | `AtomicSync` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baclump.cpp | `ClumpCallBack` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baclump.cpp | `GeometryListInitialize` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baclump.cpp | `ClumpAtomicStreamWrite` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baclump.cpp | `ClumpAtomicStreamRead` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baclump.cpp | `RpAtomicInstance` | bisa |  |
| balight.cpp | `LightSync` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| balight.cpp | `LightTidyDestroyLight` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bameshop.cpp | `RpBuildMeshGenerateTrivialTriStrip` | bisa |  |
| bameshop.cpp | `RpBuildMeshGenerateDefaultTriStrip` | bisa |  |
| bameshop.cpp | `TriStripMeshGenerate` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bameshop.cpp | `RpBuildMeshGenerateDefaultIgnoreWindingTriStrip` | bisa |  |
| bameshop.cpp | `RpBuildMeshGeneratePreprocessTriStrip` | bisa |  |
| bameshop.cpp | `RpBuildMeshGeneratePreprocessIgnoreWindingTriStrip` | bisa |  |
| bameshop.cpp | `RpBuildMeshGenerateExhaustiveTriStrip` | bisa |  |
| bameshop.cpp | `BuildMeshGenerateExhaustiveTriStrip` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bameshop.cpp | `RpBuildMeshGenerateExhaustiveIgnoreWindingTriStrip` | bisa |  |
| bameshop.cpp | `RpTriStripDefaultCost` | bisa |  |
| bameshop.cpp | `RpTriStripPolygonFollowStrip` | bisa |  |
| bameshop.cpp | `RpTriStripMeshTunnel` | bisa |  |
| bameshop.cpp | `RpTriStripMeshQuick` | bisa |  |
| bameshop.cpp | `_rpTriStripEdgeFindNext` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bameshop.cpp | `RpBuildMeshGenerateTriStrip` | bisa |  |
| bameshop.cpp | `SortPolygons` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bameshop.cpp | `_rpTriStripMeshCreate` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bameshop.cpp | `_rpTriStripMeshCreateOutput` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bameshop.cpp | `RpMeshSetTriStripMethod` | bisa |  |
| bameshop.cpp | `RpMeshGetTriStripMethod` | bisa |  |
| bameshop.cpp | `_rpTriListMeshGenerate` | bisa |  |
| bameshop.cpp | `SortPolygonsInTriListMesh` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bameshop.cpp | `_rpMeshOptimise` | bisa |  |
| bameshop.cpp | `TriStripJoin` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bameshop.cpp | `TriStripBinEntryArrayCreate` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bameshop.cpp | `TriStripMarkTriUsed` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bameshop.cpp | `TriStripFollow` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bameshop.cpp | `_rpTriStripGetStrip` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| basector.cpp | `RpWorldSectorRender` | bisa |  |
| baworld.cpp | `RpWorldRender` | parsial | dispatch frustum+sector/atomic CB; render nyata tidak |
| baworld.cpp | `WorldSectorRender` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworld.cpp | `WorldSectorDeinstanceAll` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworld.cpp | `WorldSectorDestroyRecurse` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworld.cpp | `RpWorldPluginAttach` | bisa |  |
| baworld.cpp | `WorldOpen` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworld.cpp | `WorldClose` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `_rpLightTieDestroy` | bisa |  |
| baworobj.cpp | `_rpTieDestroy` | bisa |  |
| baworobj.cpp | `WorldObjectOpen` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldObjectClose` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldInitCameraExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldDeInitCameraExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldCopyCameraExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldInitAtomicExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldDeInitAtomicExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldCopyAtomicExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldInitClumpExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldDeInitClumpExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldCopyClumpExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldInitLightExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldDeInitLightExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldCopyLightExt` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `readGeometryMesh` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `writeGeometryMesh` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `sizeGeometryMesh` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `readSectorMesh` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `writeSectorMesh` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `sizeSectorMesh` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `readGeometryNative` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `writeGeometryNative` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `sizeGeometryNative` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `readWorldSectorNative` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `writeWorldSectorNative` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `sizeWorldSectorNative` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldAddClumpAtomic` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldAddClumpLight` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldAddClumpCamera` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldRemoveClumpAtomic` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldRemoveClumpLight` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldRemoveClumpCamera` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `RwCameraForAllSectorsInFrustum` | bisa |  |
| baworobj.cpp | `RwCameraForAllClumpsInFrustum` | parsial | setup clump+tie+camera-ext berat; dispatch saja |
| baworobj.cpp | `RwCameraForAllClumpsNotInFrustum` | parsial | idem + flag invert |
| baworobj.cpp | `WorldCameraSync` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldCameraBeginUpdate` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldCameraEndUpdate` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldAtomicSync` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| baworobj.cpp | `WorldLightSync` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bapipew.cpp | `RpGeometryIsCorrectlySorted` | bisa |  |
| bapipew.cpp | `RpGeometrySortByMaterial` | bisa |  |
| bapipew.cpp | `SortVertsByMaterialCB` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| bapipew.cpp | `RpWorldSetDefaultSectorPipeline` | bisa |  |
| bapipew.cpp | `RpAtomicSetDefaultPipeline` | bisa |  |
| bapipew.cpp | `RpMaterialSetDefaultPipeline` | bisa |  |
| bapipew.cpp | `_rpWorldPipelineClose` | parsial | destroy platform pipeline + lights-close (emu) |
| bapipew.cpp | `_rpWorldPipelineOpen` | parsial | create platform pipeline + lights-open (emu_glIsEnabled) |
| bapipew.cpp | `_rpWorldPipeAttach` | bisa |  |
| native.cpp | `RegisterStream` | parsial | state global streams; hanya teramati via NativeWrite |
| native.cpp | `_rpGeometryNeedsPrecideUVs` | bisa |  |
| native.cpp | `_rpGeometryNeedsPreciseSkin` | bisa |  |
| native.cpp | `_rpGeometryNativeCompressNormal` | bisa |  |
| native.cpp | `_rpGeometryNativeCompressTexCoord` | bisa |  |
| native.cpp | `_rpGeometryNativeWrite` | bisa |  |
| native.cpp | `VertexAttrFormatToGL` | bisa |  |
| native.cpp | `_rpGeometryNativeRead` | parsial | emu_Arrays* vertex-buffer store |
| native.cpp | `_rpGeometryNativeSize` | bisa |  |
| native.cpp | `_rpWorldSectorNativeWrite` | bisa |  |
| native.cpp | `_rpWorldSectorNativeRead` | bisa |  |
| native.cpp | `_rpWorldSectorNativeSize` | bisa |  |
| native.cpp | `_rpGeometryStreamBuilder::WriteStreamInfo` | bisa |  |
| nodeOpenGLAtomicAllInOne.cpp | `RxNodeDefinitionGetOpenGLAtomicAllInOne` | bisa |  |
| nodeOpenGLAtomicAllInOne.cpp | `_rxOpenGLDefaultAtomicAllInOneNode` | parsial | node pipeline: instance+lighting+render emu |
| nodeOpenGLAtomicAllInOne.cpp | `openglAtomicAllInOnePipelineInit` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| nodeOpenGLAtomicAllInOne.cpp | `_rxOpenGLAllInOneAtomicInstanceVertexArray` | parsial | isi instance-data CPU, tapi emu arrays |
| nodeOpenGLAtomicAllInOne.cpp | `_rxOpenGLDefaultAllInOneAtomicLightingCB` | parsial | lights-enable emu_gl* |
| nodeOpenGLAtomicAllInOne.cpp | `openglDefaultAtomicInstanceCB` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| nodeOpenGLAtomicAllInOne.cpp | `openglDefaultAtomicReinstanceCB` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| nodeOpenGLWorldSectorAllInOne.cpp | `RxNodeDefinitionGetOpenGLWorldSectorAllInOne` | bisa |  |
| nodeOpenGLWorldSectorAllInOne.cpp | `openglWorldSectorAllInOneNode` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| nodeOpenGLWorldSectorAllInOne.cpp | `openglWorldSectorAllInOnePipelineInit` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| nodeOpenGLWorldSectorAllInOne.cpp | `openglDefaultWorldSectorInstanceCB` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| nodeOpenGLWorldSectorAllInOne.cpp | `openglDefaultWorldSectorLightingCB` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| opengllights.cpp | `GetNextLightApplied` | bisa |  |
| opengllights.cpp | `ClearLightApplied` | bisa |  |
| opengllights.cpp | `_rpOpenGLLightPluginAttach` | bisa |  |
| opengllights.cpp | `openglLightConstructor` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| opengllights.cpp | `openglLightDestructor` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| opengllights.cpp | `openglLightCopy` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| opengllights.cpp | `_rwOpenGLLightsOpen` | parsial | emu_glIsEnabled langsung + malloc status |
| opengllights.cpp | `_rwOpenGLLightsClose` | parsial | emu_glDisable + free status |
| opengllights.cpp | `_rwOpenGLLightsEnable` | tidak | emu_glEnable/Disable LIGHTING nyata |
| opengllights.cpp | `_rwOpenGLLightsGlobalLightsEnable` | tidak | emu_glLight* global nyata |
| opengllights.cpp | `_rwOpenGLLightsLocalLightEnable` | tidak | emu_glLight* lokal nyata |
| opengllights.cpp | `_rwOpenGLLightsSetMaterialProperties` | tidak | emu_glMaterial* nyata |
| opengllights.cpp | `RpOpenGLLightSetAttenuationParams` | bisa |  |
| opengllights.cpp | `RpOpenGLLightGetAttenuationParams` | bisa |  |
| opengllights.cpp | `RpOpenGLLightSetSoftSpotExponent` | bisa |  |
| opengllights.cpp | `RpOpenGLLightGetSoftSpotExponent` | bisa |  |
| openglpipe.cpp | `_rxOpenGLInstance` | parsial | instanceCB recording bisa; jalur DL/VA emu tidak |
| openglpipe.cpp | `openglResEntryDestructor` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| openglpipe.cpp | `_rxOpenGLMeshGetNumVerticesAndMinIndex` | bisa |  |
| openglpipe.cpp | `RxOpenGLMeshInstanceData::DrawStored` | parsial | emu_ArraysDrawStored (draw nyata) |
| openglpipe.cpp | `_rpSkipBlendRender` | parsial | write-only global; efek hanya di render CB |
| openglpipe.cpp | `_rpSkipNonblendRender` | parsial | write-only global (quirk: arg diabaikan) |
| openglpipe.cpp | `_rxOpenGLReinstance` | bisa |  |
| openglpipe.cpp | `_rxOpenGLDefaultAllInOneRenderCB` | parsial | emu blend/draw nyata |
| openglpipe.cpp | `_rxOpenGLAllInOnePipelineInit` | parsial | emu_glIsEnabled + refcount global |
| openglpipe.cpp | `_rxOpenGLAllInOnePipelineTerm` | parsial | emu_glDisable + refcount global |
| openglpipe.cpp | `RxOpenGLAllInOneSetInstanceCallBack` | bisa |  |
| openglpipe.cpp | `RxOpenGLAllInOneGetInstanceCallBack` | bisa |  |
| openglpipe.cpp | `RxOpenGLAllInOneSetReinstanceCallBack` | bisa |  |
| openglpipe.cpp | `RxOpenGLAllInOneGetReinstanceCallBack` | bisa |  |
| openglpipe.cpp | `RxOpenGLAllInOneSetLightingCallBack` | bisa |  |
| openglpipe.cpp | `RxOpenGLAllInOneGetLightingCallBack` | bisa |  |
| openglpipe.cpp | `RxOpenGLAllInOneSetRenderCallBack` | bisa |  |
| openglpipe.cpp | `RxOpenGLAllInOneGetRenderCallBack` | bisa |  |
| openglpipe.cpp | `RxOpenGLAllInOneSetInstanceDLandVA` | bisa |  |
| openglpipe.cpp | `RxOpenGLAllInOneGetInstanceDLandVA` | bisa |  |
| wrldpipe.cpp | `_rxWorldDevicePluginAttach` | bisa |  |
| wrldpipe.cpp | `_rpCreatePlatformMaterialPipelines` | bisa |  |
| wrldpipe.cpp | `_rpDestroyPlatformMaterialPipelines` | bisa |  |
| wrldpipe.cpp | `_rpCreatePlatformWorldSectorPipelines` | bisa |  |
| wrldpipe.cpp | `_rpDestroyPlatformWorldSectorPipelines` | bisa |  |
| wrldpipe.cpp | `_rpCreatePlatformAtomicPipelines` | parsial | lights-open emu_glIsEnabled |
| wrldpipe.cpp | `_rpDestroyPlatformAtomicPipelines` | parsial | lights-close emu |
