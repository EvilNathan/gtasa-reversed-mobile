# Proposal A/B device-test — RenderWare `rwstuff-rest` (worker pengganti)

Status: DRAFT proposal, belum diimplementasikan, belum ada bukti perangkat.
Semua klaim di bawah INFERENSI dari source reversed + pola adapter yang sudah
ada, kecuali yang ditandai TERAMATI (ledger / header test / isi source).

## Cakupan (TERAMATI, dihitung via python csv)

Filter: `subsystem=RenderWare`, `status!=verified`,
`source_file_dwarf` diawali `RwStuff/` dan BUKAN
`VisibilityPlugins.cpp`/`handy.cpp` di `ledger/functions-arm64.csv`.

- **Total: 119 fungsi, semuanya `reversed`** (bukan ±117; selisihnya
  2 fungsi `RwCam.cpp` yang ikut filter prefix ini).
- **12 dari 119 adalah TU-static (`_ZL…`)**: 6 NodeNamePlugin,
  5 PipelinePlugin, 1 ClumpLoad. Aturan header `test_rw2.cpp`
  (TERAMATI): static tidak pernah diklaim, karena `libdtrev` link
  dengan `--allow-multiple-definition` sehingga `rev__ZL…` bisa
  resolve ke body TU lain yang namanya sama. Jadi plafon klaim
  langsung = 107 fungsi publik. Static tetap terlatih tak langsung
  lewat caller publiknya (plugin attach + stream frame/atomic,
  `RpClumpGtaStreamRead*`).
- Tumpang tindih yang harus dicek integrator sebelum menulis case:
  `device-test/native/tests/test_wave15_rw.cpp` (belum commit,
  TERAMATI di working tree) sudah menamai 43 fungsi kelompok ini
  (TxdStore/TxdLoad) di daftar `DT_TEST`-nya dengan driver generik
  stream-nol, dan `test_platform_world.cpp` memanggil
  `CMemoryMgr::MallocAlign` di jalur diag rev-only. Proposal ini
  tidak mengubah file itu; jangan klaim dobel — pilih satu jalur
  per fungsi. Adapter di sini dirancang lebih dalam dari driver
  generik itu (state pool/plugin/lights diseed dan dibandingkan),
  jadi untuk TxdStore/TxdLoad sebaiknya ganti entri generiknya,
  bukan menambah case kedua.

## Hasil klasifikasi

| Kategori | Jumlah | Arti |
|---|---:|---|
| bisa-A/B | **96** | publik, bisa diklaim langsung dengan infra harness yang ada |
| parsial | **7** | publik, hanya sebagian jalur yang terjangkau; klaim penuh akan melebih-lebihkan |
| tidak-bisa | **16** | 12 TU-static + 2 heap mati MemoryMgr + 2 layar render TxdLoad |
| **Total** | **119** | |

Per file (bisa/parsial/tidak):

| File DWARF | n | bisa | parsial | tidak | Source reversed |
|---|---:|---:|---:|---:|---|
| TxdStore.cpp | 31 | 30 | 1 | 0 | `source/game/Renderer/TxdStore.cpp` |
| MemoryMgr.cpp | 26 | 23 | 1 | 2 | `source/game/Core/MemoryMgr.cpp` (+`MemoryMgrFree2.cpp`) |
| lights.cpp | 25 | 25 | 0 | 0 | `source/game/Renderer/Lights.cpp` |
| TxdLoad.cpp | 12 | 5 | 5 | 2 | `source/game/Renderer/TxdLoadFree.cpp` |
| NodeNamePlugin.cpp | 9 | 3 | 0 | 6 | `source/game/Renderer/NodeNamePluginFree.cpp` |
| PipelinePlugin.cpp | 8 | 3 | 0 | 5 | `source/game/Renderer/PipelinePluginFree.cpp` |
| ClumpLoad.cpp | 6 | 5 | 0 | 1 | `source/game/Renderer/ClumpLoadFree.cpp` |
| RwCam.cpp | 2 | 2 | 0 | 0 | `source/game/Renderer/RwCamFree2.cpp` |

Catatan kejujuran: ±19 dari 96 "bisa" adalah stub kosong/true/identity
(`LightsEnable`, 5 fungsi kosong + 2 `MoveMemory` MemoryMgr,
4 loader stub CTxdStore, `CanVideoCardDoDXT`/`CheckVideoCardCaps`/
`WriteVideoCardCapsFile`, `CreateTxdImageForVideoCard`,
`RpClumpStreamReadAtomics`, `TxdStoreLoadCB`,
`TxdParentDestructor`). Klaimnya hanya return + tidak crash. Kalau
integrator menilai itu tak cukup untuk `verified`, turunkan ke
parsial (bisa 96→77) — keputusan itu di luar proposal ini, tapi
jangan diam-diam mengklaimnya sebagai cakupan perilaku.

## Infra yang sudah terbukti (TERAMATI dari test_rw2.cpp / test_*.cpp)

Harness TIDAK membuka engine sungguhan. Yang sudah jalan dan bisa
dipakai ulang untuk kelompok ini:

- RwGlobals fabrikasi per sisi (`openEngine` di test_rw2.cpp):
  tabel memory/string/file → libc/stub pencatat, `stdFunc` +
  `fpSystem` → stub pencatat per slot. Slot penting kelompok ini:
  `stdFunc[26]` di eng+0x150 = nativeTextureRead (TxdLoad),
  `fpSystem` eng+0x20 (RwCam video mode, req 6/10).
- Module-open per sisi di offset tetap (`kOffFrame=0x480`,
  `kOffTexture=0x490`, `kOffCamera=0x730`, `kOffRaster=0x740`,
  `kOffClump=0x7F0`, `kOffGeometry=0x800`, `kOffLight=0x860`,
  `kOffWorld=0x8C0`, …) dan konstruksi sintetis terverifikasi:
  `RwFrameCreate`, `RwTextureCreate`/`RwTexDictionaryCreate`,
  `RpAtomicCreate`, `RpClumpCreate`, `RpLightCreate`,
  `RwCameraCreate`, `RpWorldCreate`, stream memori
  (`memStreamWrite/Read`) + banding bytes, stream clump/geometry/
  texture hasil write sisi yang sama.
- Global per sisi diakses lewat `c.origFn/revFn` dengan mangled
  verbatim (pola `ms_pTxdPool`/`ms_lastSlotFound` di
  test_models_misc.cpp, `CTimer::m_snTimeInMilliseconds`,
  `CGame::currArea`, `RsGlobal` di test_hud_core2.cpp). Semua
  state kelompok ini terjangkau dengan pola itu kecuali yang
  file-static (di bawah).
- Fake TxdPool sudah ada polanya (test_models_misc.cpp `TxdFake`:
  TxdDef 0x40, CTxdPool 0x20, byteMap bit7=free), tapi untuk
  kelompok ini pool ASLI dari `CTxdStore::Initialise` lebih baik:
  5000 slot, dan yang diuji justru pengelolaan pool-nya.
- Normalisasi output: pointer → null/non-null/offset, refcount,
  urutan callback; float pakai toleransi `expectMem/expectF32`.
  Tiap case fork child sendiri: crash satu case tidak membunuh
  run, dan global mulai segar per case. Dua case draft di
  `rwstuff-rest.cpp` mengandalkan kesegaran itu.

Penghalang nyata kelompok ini hanya empat: (1) static `_ZL`,
(2) heap utama/small MemoryMgr yang tidak pernah di-Init di build
ini, (3) decode texture native + layar render (GL/file game),
(4) database texdb nyata untuk jalur hit `TxdStoreFindCB`.

## Analisis per kelompok

### NodeNamePlugin.cpp (9) → NodeNamePluginFree.cpp — 3 bisa, 6 static

- `NodeNamePluginAttach` **bisa, case terisolasi**: sesudah
  `openEngine` (plugin registry terbuka), attach kedua sisi,
  bandingkan return; baru sesudah itu open frame module agar
  freelist frame memuat plugin 0x18 byte. Registrasi menggeser
  offset permanen dalam satu child — jangan gabung dengan case
  lain yang mengasumsikan offset frame.
- `SetFrameNodeName`/`GetFrameNodeName` **bisa** sesudah attach:
  frame sintetis per sisi, nama pendek/pas 0x17/lebih panjang
  (strncpy 0x17 + terminator paksa di slot[0x17], quirk TERAMATI),
  bandingkan string hasil Get + byte slot. Pra-attach juga bisa
  dan sudah didraft (`nodename_pre_attach`): offset .bss 0 →
  Get null, Set no-op. `GetPipelineID` pra-attach TIDAK aman
  (offset awal -1, deref) — jangan uji jalur itu.
- 6 static ctor/dtor/copy/stream: tidak diklaim; terlatih tak
  langsung via attach + `RwFrameCreate`/clone + stream frame
  (pola stream frame test_rw2 sudah ada). StreamRead menulis
  `slot[length]='\0'` tanpa cek panjang (quirk) — input stream
  plugin hasil write sendiri saja, jangan panjang >0x17.

### PipelinePlugin.cpp (8) → PipelinePluginFree.cpp — 3 bisa, 5 static

Sama persis polanya: `PipelinePluginAttach` terisolasi (plugin
atomic 4 byte, id 0x0253F2F3; jalur gagal stream-register
mengembalikan offset ke -1 — hanya terjangkau bila registrasi
stream dipaksa gagal, BELUM TERBUKTI bisa dipaksa dari harness;
jangan klaim jalur itu), lalu open clump/atomic module,
`RpAtomicCreate`, `SetPipelineID`/`GetPipelineID` roundtrip
(0, 1, 0xFFFFFFFF; Set mengembalikan id). 5 static tidak diklaim;
ctor/copy/stream terlatih via create/clone/stream atomic.
`PipelineStreamGetSize` mengembalikan 0 bila id 0 (quirk) —
teramati tak langsung dari ukuran stream atomic.

### ClumpLoad.cpp (6) → ClumpLoadFree.cpp — 5 bisa, 1 static

- `RpClumpStreamReadAtomics` stub true: bisa trivial (draft).
- `RpClumpGtaStreamRead` **bisa**: format GTA (struct chunk,
  frame list 0x0E, geometry list 0x1A, atomic 0x14) dibangun
  tangan di mem-stream: header chunk + isi frame-list/geometry
  diambil dari stream hasil write test_rw2 (frame/geometry
  chunk), atomic struct 12 byte (frameIndex/geometryIndex/
  flags). Varian: 0 atomic/0 geometry, 1 atomic+1 geometry,
  geometry inline (numGeoms 0 → geometry dibaca di dalam atomic
  lalu di-destroy sesudah SetGeometry, quirk), stream kosong/
  terpotong di tiap tahap → null. Bandingkan struktur clump
  hasil secara ternormalisasi (jumlah atomic, flags byte atomic,
  frame/geometry terpasang) — pola banding clump test_rw2.
  Apakah bytes `RpClumpStreamWrite` standar langsung diterima
  reader GTA ini BELUM TERBUKTI (chunk extension/plugin di
  antaranya); coba sebagai input tambahan, jangan andalkan.
  Input cache GTASA (`.dff` dari gta3.img) diusulkan sebagai
  varian ketiga — lihat "Usulan input" — tapi sintetis saja
  sudah cukup untuk klaim.
- `RpClumpGtaStreamRead1`+`RpClumpGtaStreamRead2` **bisa sebagai
  urutan**: Read1 membaca separuh geometry (`numGeoms/2`, trunc)
  ke file-static `gClumpInfo/gFrameList/gGeomList/streamPosition/
  numberGeometrys`, Read2 skip selisih posisi stream lalu sisanya.
  Urutan identik per sisi atas bytes yang sama; bandingkan return
  + clump hasil + posisi stream sesudah tiap fase. Jumlah geometry
  ganjil/genap/0/1 wajib (pembagian trunc + loop Read2).
- `RpClumpGtaCancelStream` **bisa**: sesudah Read1 sukses sebagian
  (geometry teralokasi) dan sesudah Read1 gagal di tengah
  (geometry bocor untuk cancel, quirk TERAMATI); bandingkan
  perilaku Read2/Cancel berikutnya, bukan isi static-nya langsung
  (static tak terjangkau). Cancel pada state segar (semua nol)
  juga aman diuji di child sendiri.
- Static `ClumpAtomicGtaStreamRead`: tidak diklaim, terlatih tak
  langsung oleh keempat reader di atas. Indeks frame/geometry
  tidak dicek batas (quirk) — input indeks di luar daftar jangan
  diuji (crash bukan bukti).

### lights.cpp (25) → Lights.cpp — 25 bisa

Kelompok paling bersih sesudah MemoryMgr: semua fungsi bekerja
atas global publik (`pAmbient`, `pDirect`, `pExtraDirectionals[3]`,
`NumExtraDirLightsInWorld`, `AmbientLightColourForFrame`,
`..._PedsCarsAndObjects`, `DirectionalLightColourForFrame`,
`DirectionalLightColourFromDay`, `LightStrengths[3]`, `FullLight`,
tabel `IndicateR/G/B[7]`) yang bisa diseed/dibaca per sisi, plus
`RpLightSetColor` nyata atas light sintetis (warna di light+0x2C,
flags +0x02, frame +0x08, isMainLight +0x62; layout RwWorldObj.h
TERAMATI). Setup per sisi: openEngine + light/frame/world module,
`RpLightCreate` ×5 (ambient, direct, 3 extra) + frame untuk
direct/extra, poke global menunjuk light sisi itu. Bandingkan:
warna RGB light (alpha MASK: warna stack di scorched/extra-light
alpha-nya tak terinisialisasi dan file-static alpha tak pernah
ditulis, quirk TERAMATI — bandingkan alpha hanya di jalur yang
menulisnya: night/infrared-default/FullLight), flags, global
*ForFrame, `NumExtraDirLightsInWorld`/`LightStrengths`.

State eksternal yang diseed per sisi (semua global publik, pola
sudah terbukti): `CTimeCycle::m_CurrentColours` (skyTop uint16
+0x24.., directionalMultiplier float +0xA4), `m_vecDirnLightToSun`,
`m_BrightnessAddedToAmbient{Red,Green,Blue}`, getter ambient
CTimeCycle membaca state itu (sudah reversed), `CCoronas::LightsMult`,
`CWeather::LightningFlash`, `CGame::currArea`,
`CTimer::m_snTimeInMilliseconds` (bit 8 flashy),
`CPostEffects::m_fInfraredVisionHeatObjectCol`.

Per fungsi: `SetLightsWithTimeOfDayColour` bisa (pAmbient null
vs ada; pDirect WAJIB non-null — isMainLight ditulis sebelum cek,
quirk; LightningFlash on/off; sun vector non-degenerate, jangan
sejajar sumbu z; matrix transform frame dibandingkan field
terdefinisi saja, flags/pad/pos tak terinisialisasi).
`LightsDestroy` bisa sebagai urutan terakhir sub-case (world
sintetis + light ditambah ke world; return == world; global
ternolkan; world null → return null, global utuh; frame ambient
sengaja TIDAK di-destroy, quirk — jangan double-free saat cleanup
adapter). Scorched/normal, `AddAnExtraDirectionalLight`
(currArea 0 limit 2 vs dalam ruangan limit 3; slot penuh → ganti
terlemah hanya bila strictly stronger, seri pertama menang;
kekuatan = max RGB), `RemoveExtraDirectionalLights` (extra wajib
non-null), keluarga Set*Colours (mult 0/negatif/>1; flashy kedua
fase timer; road-group 0..13 — negatif indeks OOB, jangan uji;
peds/cars/objects lantai 0.2 hanya currArea≠0), infrared
store→ubah→restore sebagai urutan (file-static original* tak
terbaca langsung; Restore sebelum Store membaca nol — uji di
child segar atau urutan tetap), night/default. `LightsEnable`
kosong, trivial.

### MemoryMgr.cpp (26) → MemoryMgr.cpp + MemoryMgrFree2.cpp — 23 bisa, 1 parsial, 2 tidak

Sudah didraft penuh untuk yang bisa (`memory_libc` +
`memory_tracking` di rwstuff-rest.cpp, syntax-check host lolos).

- Kosong/identity/libc/align (15 di draft): bisa. Align hanya
  pangkat dua; align 0 (tulis base di p-8) dan non-pangkat-dua
  jangan diuji; `FreeAlign(nullptr)` fault, jangan uji.
  Pointer hasil tak dibandingkan; alignment + isi + calloc-nol +
  realloc-bertahan yang dibandingkan.
- Tracking (5): `InitMemoryTracking`/`RegisterMalloc`/
  `RegisterFree`/`GetMemoryUsed`/`GetBlocksUsed` bisa sebagai
  urutan. Header blok palsu: blockSize int32 di ptr-0x18, refId
  int16 di ptr-0xE (TERAMATI). refId -1 hanya total; `m_memUsed`/
  `m_blocksUsed` dibaca via simbol global. Quirk yang wajib
  tercermin di urutan: `m_blocksUsed` TIDAK direset
  InitMemoryTracking, array bocor tiap init, stack id push tanpa
  cek batas (batasi panggilan init <16 per child), numIds<1 dan
  Get* sebelum init jangan diuji (malloc raksasa / deref null).
  `RegisterMalloc(nullptr)` tanpa cek vs `RegisterFree(nullptr)`
  no-op — yang kedua saja diuji.
- Scratch (3): `InitScratchPad`/`MallocFromScratchPad`/
  `MallocAlignFromScratchPad` bisa sebagai urutan. Heap 0x4000 di
  `PC_Scratch`; buffer itu BISA bersama kedua sisi (catatan
  test_world_parse TERAMATI), jadi selesaikan urutan orig, catat
  offset terhadap basis, baru urutan rev menimpa buffer sama.
  Jangan habiskan scratch: heap Malloc null →
  `RegisterMalloc(null)` crash (quirk). refId blok scratch -1
  (InitMemoryTracking hanya menyet id heap utama/small), jadi
  hanya total tracking yang bergerak — itu sendiri cek yang bagus.
- `InternalRealloc` **parsial**: hanya cabang ptr-di-scratch yang
  hidup (sesudah InitScratchPad + MallocFromScratchPad, grow/
  shrink di dalam 0x4000, isi bertahan, offset hasil). Cabang
  small/main heap mati (di bawah).
- `InternalMalloc`, `GetSizeOfHoles` **tidak-bisa**: heap utama/
  small (`gMainHeap`/`gSmallHeap`, TU-static) tidak pernah
  di-Init di build ini — satu-satunya pemanggil
  `CMemoryHeap::Init` adalah InitScratchPad (TERAMATI di header
  MemoryMgr.h) — dan ctor hanya menolkan `m_pHeap`, jadi
  `Malloc`/`GetSizeOfHoles` berjalan di free-list nol dan fault
  (INFERENSI dari source). Crash-vs-crash bukan bukti perilaku,
  dan heap-nya tak bisa diseed dari adapter karena static `_ZL`.
  Ini kode mati sisa PC; catat sebagai tidak-bisa, jangan paksa.
  (`SetRestrictMemoryMove`/`GetLargestFreeBlock`/`PushMemId`/
  `PopMemId` bukan kelompok ini: ledger menaruhnya di
  subsystem Game/Other, TERAMATI.)

### RwCam.cpp (2) → RwCamFree2.cpp — 2 bisa

- `CameraSize` bisa dengan stub `fpSystem` khusus adapter:
  stub bawaan test_rw2 hanya menulis int pertama, padahal
  CameraSize membaca `mode.flags` (+0x0C) — pasang stub yang
  menjawab req 10 (current mode) dan req 6 (mode info: isi
  width/height/depth/flags ter-script) per sisi. Camera sintetis
  (`RwCameraCreate`) + raster frame/z (`RwRasterCreate` pola
  raster test_rw2, poke width/height). Varian: camera null
  (return sebelum panggilan apa pun), rect null × flags&1 on/off,
  rect sama/beda ukuran (zBuffer hanya disentuh bila ukuran
  berubah, quirk), w>h / w<h / w==h (cabang viewWindow),
  tan/aspect ekstrem tapi hingga. Bandingkan viewWindow
  (camera+0x90) + recipViewWindow, ukuran raster, dan
  `RsGlobal.maximumWidth/Height` (+0x08/+0x0C, diseed per sisi).
  frameBuffer null jangan diuji (deref unchecked).
- `CameraDestroy` bisa: varian frame ada/tidak, raster
  null/parent null/parent diri sendiri (tidak double-destroy)/
  parent beda. Hasil akhir void; yang teramati: tidak crash/
  double-free, dan create berikutnya di freelist yang sama
  jalan. Klaimnya dispatch-destroy, catat di komentar case.

### TxdLoad.cpp (12) → TxdLoadFree.cpp — 5 bisa, 5 parsial, 2 tidak

- `destroyTexture` bisa: texture sintetis (dalam dict dan
  lepas), return null selalu, dict sesudahnya kosong.
- 4 reader stream **parsial**: `RwTextureGtaStreamRead`,
  `RwTexDictionaryGtaStreamRead{,1,2}`. Decode payload texture
  adalah slot `stdFunc[26]` (eng+0x150, nativeTextureRead) —
  adapter menggantinya dengan stub sendiri yang mencatat length,
  memasang texture palsu/sintetis dengan `filterAddressing`
  ter-script (+0x60), dan return ter-script. Dengan itu yang
  terbukti penuh: pencarian chunk 0x15/0x01, remap filter
  3→4/1→2/lainnya tetap, hitungan texture (chunk count dibaca
  raw sebesar length chunk, quirk), split Read1 (separuh,
  `numberTextures`/`streamPosition` file-static) → Read2 (skip
  selisih posisi), jalur gagal tengah → FailDict (destroy semua
  texture + dict, return null), dict hasil (jumlah texture,
  nama/filter). Yang TIDAK terbukti: decode native texture
  sungguhan (upload GL) — karena itu parsial, bukan bisa.
  Stub bawaan test_rw2 TIDAK boleh dipakai di sini: ia return 1
  tanpa memasang *texture, dan orig membaca pointer tak
  terinisialisasi (rev menginisialisasi null — penyimpangan
  tercatat di source). `gGameState==8` menggerakkan
  `texLoadTime/texNumLoaded` dari cycle counter nyata: nilai
  waktunya tak deterministik antar sisi; uji hanya
  `texNumLoaded` naik + `texLoadTime` hingga, atau seed
  gGameState≠8 untuk jalur deterministik.
- `ReadVideoCardCapsFile` **parsial**: tanpa file
  `DATA\CAPS.DAT` keempat out = 0xFFFFFFFF (jalur yang pasti
  terjangkau). Menanam file di cwd aplikasi untuk jalur baca
  BELUM TERBUKTI resolusi path CFileMgr-nya dari harness dan
  meninggalkan file di perangkat — jangan lakukan tanpa
  keputusan integrator; usulan input cache di bawah menyebut
  variannya.
- `CanVideoCardDoDXT`/`CheckVideoCardCaps` true,
  `WriteVideoCardCapsFile` kosong, `CreateTxdImageForVideoCard`
  true + alokasi CDirectory(5000) bocor: bisa trivial (draft;
  Create sekali per sisi).
- `ConvertingTexturesScreen`, `DealWithTxdWriteError`
  **tidak-bisa**: render frame + font + sprite 2D nyata, dan
  loop poll pad sampai escape/quit (risiko hang di harness).
  Jalur early-return bergantung state frame eksternal yang tak
  dikendalikan adapter; klaim degeneratnya tak berarti.

### TxdStore.cpp (31) → TxdStore.cpp — 30 bisa, 1 parsial

State: pool asli 5000 slot (`ms_pTxdPool`, TxdDef 0x40,
CTxdPool 0x20; layout TxdStore.h TERAMATI), `ms_lastSlotFound`,
`ms_curDB/ms_storedDB/ms_curName[64]/ms_storedName[64]`,
file-static `ms_txdPluginOffset` + `gSpecialSlots[4]` (tak
terbaca langsung; teramati lewat perilaku). Urutan case yang
disarankan dalam satu child: openEngine → `PluginAttach` →
open texture module → `Initialise` → operasi slot → … →
`GameShutdown`/`Shutdown` paling akhir (Shutdown membebaskan
pool tapi `ms_pTxdPool` menggantung, quirk — sesudahnya jangan
sentuh pool lagi di child itu; Initialise kedua menambah 4 slot
spesial lagi, quirk — uji sebagai urutan tetap bila mau).

- `PluginAttach` bisa terisolasi (plugin dict 8 byte id
  0x0253F2F5, sebelum texture module open). `TxdParentConstructor`/
  `Destructor`/`CopyConstructor` publik (bukan _ZL) bisa dipanggil
  langsung sesudah attach atas buffer dict sebesar offset+8;
  juga terlatih via create/clone dict.
- `Initialise` bisa: pool terbuat (m_nSize 5000, m_nFirstFree
  sesudah 4 slot spesial), `GetSpecialTxdSlot(0..3)` = 0..3,
  callback find/read terpasang di texture-globals (bandingkan
  slot == simbol sisi itu sendiri, bukan alamat mentah).
- Slot: `AddTxdSlot` (nama/dbname <20 char — strcpy tak terbatas
  ke field 20 byte, quirk; keepCPU on/off; hash
  GetUppercaseKey; bandingkan TxdDef masking pTxd),
  `FindTxdSlot` (duplikat nama: pencarian dari ms_lastSlotFound
  turun dulu lalu naik — seed ms_lastSlotFound dan bandingkan
  sesudahnya; miss -1; beda kapital ketemu), `FindTxdSlotFromHashKey`,
  `GetNumRefs`/`AddRef`/`RemoveRef`/`RemoveRefWithoutDelete`
  (wrap int16: seed 32767 → AddRef → -32768), `RemoveTxdSlot`
  (pTxd null/dict nyata; slot bebas jangan — PoolDelete indeks
  negatif menulis sebelum byteMap, quirk), `Create` (slot terisi;
  slot bebas GetAt null deref, jangan), `RemoveTxd` (texture
  refCount campuran, parent refCount--, pTxd ternolkan),
  `RemoveIfRefCountIsGreaterThanOne` (refCount +0x64 texture;
  1 tetap, ≥2 destroy-lalu-remove, urutan TERAMATI),
  `SetupTxdParent` (parentId -1 no-op; valid → link + refCount
  parent++; parent pTxd null), `SetTxdParent`/`GetTxdParent`.
- `GameShutdown` bisa: slot refCount 0 (pTxd ada/tidak) dibebaskan,
  refCount≠0 dan slot bebas dilewati (cek byteMap + pTxd).
  `Shutdown` bisa sebagai penutup urutan (pool null di child segar
  = no-op; sesudah Initialise = bebas; jangan deref sesudahnya).
- `SetCurrentTxd`/`PushCurrentTxd`/`PopCurrentTxd` bisa dengan
  database palsu: buffer 0x118 nol, `name` di +0x08, entries
  kosong +0x20; seed `TextureDatabaseRuntime::loaded`/
  `registered` (TDBArray global per sisi: numAlloced/numEntries/
  dataPtr ke array adapter per sisi) berisi DB palsu itu.
  Register/Unregister nyata atas daftar itu teramati; bandingkan
  isi registered, `ms_curDB/ms_storedDB` (sebagai indeks DB
  palsu), `ms_curName/ms_storedName`, `curParentName`. Varian:
  dbname eksplisit vs dari def, nama DB awalan 't' (tidak
  di-unregister, quirk), Pop tanpa Push (stored null), SetCurrent
  ke DB yang sama (no-op register). Hindari dbname "player"
  (GetDatabase mengalihkan ke "playerhi" bergantung
  UseHiDetailPlayer). DB tak terdaftar di loaded → GetDatabase
  null → Register(null) mengotori daftar: jangan uji jalur itu
  kecuali sebagai urutan terakhir yang dicatat apa adanya.
- `TxdStoreFindCB` **parsial**: dengan DB palsu gta_int/gta3 di
  loaded+registered, yang terjangkau: siklus register→GetTexture
  (entries kosong → null)→unregister untuk yang belum terdaftar,
  skip untuk yang sudah terdaftar (quirk), lalu jalan rantai
  parent dict current (`RwTexDictionarySetCurrent` + parent via
  SetTxdParent) sampai texture ketemu/tidak. Yang tidak
  terjangkau: hit di dalam database texdb nyata (butuh entries +
  hashOffsets + GetRWTexture/upload). Tanpa DB palsu, FindCB di
  state segar mendaftarkan null lalu GetTexture menderef-nya
  (INFERENSI dari source) — jangan panggil tanpa seed.
- Loader stub 4 + `TxdStoreLoadCB`: bisa trivial (draft).

## State global yang harus dikelola adapter

- RwGlobals fabrikasi per sisi + offset modul tetap (pola
  test_rw2). Registrasi plugin (NodeName/Pipeline/TxdStore)
  menggeser offset permanen dalam satu child: attach dulu, baru
  module-open objeknya, dan urutan identik kedua sisi; idealnya
  satu case per plugin.
- Lights: 5 pointer light + warna *ForFrame + strengths/num
  diseed ulang tiap sub-urutan; file-static warna
  (Ambient/Directional/original*) hanya lewat perilaku —
  urutan store/restore dan set-colours harus tetap. State
  eksternal (TimeCycle/Coronas/Weather/Game/Timer/PostEffects)
  diseed per sisi dan dipulihkan bila case lain di child sama
  memakainya.
- MemoryMgr: tracking (array per-id bocor, m_blocksUsed tak
  reset, stack id tumbuh) dan scratch (PC_Scratch mungkin
  bersama; heap per sisi terpisah) — urutan per sisi diselesaikan
  dan dicatat sebelum sisi lain jalan bila buffer bersama.
  Heap utama/small mati: jangan disentuh.
- TxdStore: pool + ms_lastSlotFound + cur/stored DB/nama +
  registered/loaded texdb + current dict. Shutdown/GameShutdown
  destruktif: taruh di akhir urutan child; pool menggantung
  sesudah Shutdown.
- Stream split (ClumpLoad/TxdLoad): file-static posisi/jumlah
  per sisi; Read1 dan Read2/Cancel harus berpasangan dalam
  urutan yang sama, jangan selingi stream lain di antaranya.
- `texLoadTime/texNumLoaded/gGameState`, `RsGlobal` (maximum
  size/quit), slot stdFunc[26] dan fpSystem yang diganti stub
  adapter: pulihkan sesudah case bila child dipakai ulang.

## Risiko

1. **Klaim stub/dispatch ≠ perilaku.** ±19 stub trivial dan
   beberapa klaim dispatch (CameraDestroy, reader TxdLoad
   parsial) mudah terbaca lebih kuat dari buktinya. Komentar
   case wajib menyatakan batasnya, seperti header test_rw2.
2. **Deref unchecked di mana-mana** (pDirect lights, frameBuffer
   RwCam, slot bebas TxdStore, indeks atomic ClumpLoad, nama
   >19 char AddTxdSlot, group negatif road-group, align 0):
   input itu bukan case sah; fork menampung crash tapi
   crash-vs-crash bukan bukti.
3. **Alpha/matrix tak terinisialisasi** (warna stack lights,
   matrix SetLightsWithTimeOfDayColour, texture uninit di
   RwTextureGtaStreamRead orig): mask field itu; stub
   nativeTextureRead wajib memasang *texture.
4. **Buffer bersama antar sisi** (PC_Scratch): bandingkan offset
   + catatan urutan, jangan isi simultan.
5. **Pollusi registrasi/state dalam satu child** (plugin offset,
   pool TxdStore, registered texdb berisi null, tracking stack):
   urutan identik kedua sisi + case terisolasi untuk yang
   destruktif (attach, Initialise/Shutdown, LightsDestroy).
6. **Waktu nyata** di texLoadTime: jangan bandingkan nilai
   mentah antar sisi.
7. **Tumpang tindih wave15**: 43 fungsi TxdStore/TxdLoad sudah
   dinamai driver generik test_wave15_rw.cpp; integrasi ganda
   mengklaim dobel. Putuskan satu jalur per fungsi sebelum
   menulis case (lihat Cakupan).

## Usulan input

- Sintetis (utama, cukup untuk semua klaim bisa di atas): bytes
  stream dibangun tangan + chunk frame/geometry/texture hasil
  write harness sendiri; nama slot pendek; warna/mult/timer
  ter-seed; header blok palsu MemoryMgr; DB texdb palsu kosong.
- Cache GTASA (usulan, opsional, jangan akses perangkat dari
  proposal ini): satu `.dff` kecil dan satu `.txd` kecil dari
  cache game (mis. hasil ekstrak gta3.img/texdb yang sudah ada
  di workspace integrator) sebagai input `RpClumpGtaStreamRead{,1,2}`
  dan — dengan stub nativeTextureRead tetap terpasang — reader
  TxdLoad, untuk membuktikan parser menerima bytes produksi,
  bukan hanya bytes buatan adapter. Jangan commit aset game ke
  repo (aturan AGENTS.md); file cache tinggal di sisi integrator/
  perangkat. Untuk `ReadVideoCardCapsFile`, varian file
  `DATA\CAPS.DAT` dari cache hanya bila integrator memutuskan
  cara menanam + membersihkannya; tanpa itu tetap parsial.
- Input yang sengaja TIDAK diusulkan: texture native sungguhan
  untuk decode GL, database texdb terisi untuk hit FindCB,
  layar converting/error — ketiganya di luar jangkauan harness
  ini dan menjadi alasan parsial/tidak di atas.

## Urutan implementasi yang disarankan

1. Tanpa engine (draft `rwstuff-rest.cpp` di folder ini):
   MemoryMgr libc/tracking/scratch, stub trivial, NodeName
   pra-attach. 37 fungsi.
2. Lights (seed global + light sintetis; tanpa stream/plugin).
3. Plugin attach terisolasi ×3 (NodeName, Pipeline, TxdStore)
   + accessor sesudahnya.
4. TxdStore pool/slot/current-txd dengan DB palsu; FindCB parsial.
5. ClumpLoad stream sintetis (+cache .dff bila tersedia);
   TxdLoad reader parsial dengan stub nativeTextureRead.
6. RwCam dengan stub fpSystem khusus.
7. Terakhir/opsional: InternalRealloc cabang scratch (parsial);
   InternalMalloc/GetSizeOfHoles dan layar TxdLoad tetap
   tidak-bisa, jangan dipaksa.

Draft adapter untuk langkah 1 ada di `rwstuff-rest.cpp` sebelah
file ini (belum terhubung ke build/cases.inc; pola `c.pair` +
mangled verbatim dari ledger, tanpa engine; syntax-check host
`g++ -std=c++17 -fsyntax-only` lolos). Langkah 2–7 butuh infra
`Eng/Side/openEngine` dari test_rw2.cpp yang masih di anonymous
namespace file itu — integrator perlu mengangkatnya atau menulis
case di dalam test_rw2.cpp.

## Lampiran: klasifikasi per fungsi (119)

| File | Fungsi | Kategori | Alasan (parsial/tidak) |
|---|---|---|---|
| NodeNamePlugin.cpp | `NodeNamePluginAttach()` | bisa |  |
| NodeNamePlugin.cpp | `NodeNameConstructor(void*, int, int)` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| NodeNamePlugin.cpp | `NodeNameDestructor(void*, int, int)` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| NodeNamePlugin.cpp | `NodeNameCopy(void*, void const*, int, int)` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| NodeNamePlugin.cpp | `NodeNameStreamRead(RwStream*, int, void*, int, int)` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| NodeNamePlugin.cpp | `NodeNameStreamWrite(RwStream*, int, void const*, int, int)` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| NodeNamePlugin.cpp | `NodeNameStreamGetSize(void const*, int, int)` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| NodeNamePlugin.cpp | `SetFrameNodeName(RwFrame*, char const*)` | bisa |  |
| NodeNamePlugin.cpp | `GetFrameNodeName(RwFrame*)` | bisa |  |
| PipelinePlugin.cpp | `PipelinePluginAttach()` | bisa |  |
| PipelinePlugin.cpp | `PipelineConstructor(void*, int, int)` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| PipelinePlugin.cpp | `PipelineCopy(void*, void const*, int, int)` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| PipelinePlugin.cpp | `PipelineStreamRead(RwStream*, int, void*, int, int)` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| PipelinePlugin.cpp | `PipelineStreamWrite(RwStream*, int, void const*, int, int)` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| PipelinePlugin.cpp | `PipelineStreamGetSize(void const*, int, int)` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| PipelinePlugin.cpp | `GetPipelineID(RpAtomic*)` | bisa |  |
| PipelinePlugin.cpp | `SetPipelineID(RpAtomic*, unsigned int)` | bisa |  |
| ClumpLoad.cpp | `RpClumpStreamReadAtomics(RwStream*, RpAtomic* (*)(RpAtomic*))` | bisa |  |
| ClumpLoad.cpp | `RpClumpGtaStreamRead(RwStream*)` | bisa |  |
| ClumpLoad.cpp | `ClumpAtomicGtaStreamRead(RwStream*, rwFrameList*, rpGeometryList*)` | tidak | TU-static _ZL: rev_ bisa resolve ke TU lain (aturan test_rw2), tak bisa diklaim langsung |
| ClumpLoad.cpp | `RpClumpGtaStreamRead1(RwStream*)` | bisa |  |
| ClumpLoad.cpp | `RpClumpGtaStreamRead2(RwStream*)` | bisa |  |
| ClumpLoad.cpp | `RpClumpGtaCancelStream()` | bisa |  |
| lights.cpp | `SetLightsWithTimeOfDayColour(RpWorld*)` | bisa |  |
| lights.cpp | `LightsEnable(int)` | bisa |  |
| lights.cpp | `LightsDestroy(RpWorld*)` | bisa |  |
| lights.cpp | `WorldReplaceNormalLightsWithScorched(RpWorld*, float)` | bisa |  |
| lights.cpp | `WorldReplaceScorchedLightsWithNormal(RpWorld*)` | bisa |  |
| lights.cpp | `AddAnExtraDirectionalLight(RpWorld*, float, float, float, float, float, float)` | bisa |  |
| lights.cpp | `RemoveExtraDirectionalLights(RpWorld*)` | bisa |  |
| lights.cpp | `SetAmbientAndDirectionalColours(float)` | bisa |  |
| lights.cpp | `SetFlashyColours(float)` | bisa |  |
| lights.cpp | `SetFlashyColours_Mild(float)` | bisa |  |
| lights.cpp | `SetBrightMarkerColours(float)` | bisa |  |
| lights.cpp | `ReSetAmbientAndDirectionalColours()` | bisa |  |
| lights.cpp | `DeActivateDirectional()` | bisa |  |
| lights.cpp | `ActivateDirectional()` | bisa |  |
| lights.cpp | `SetAmbientColoursToIndicateRoadGroup(int)` | bisa |  |
| lights.cpp | `SetFullAmbient()` | bisa |  |
| lights.cpp | `SetAmbientColours()` | bisa |  |
| lights.cpp | `SetAmbientColours(RwRGBAReal*)` | bisa |  |
| lights.cpp | `SetDirectionalColours(RwRGBAReal*)` | bisa |  |
| lights.cpp | `SetLightColoursForPedsCarsAndObjects(float)` | bisa |  |
| lights.cpp | `SetLightsForInfraredVisionHeatObjects()` | bisa |  |
| lights.cpp | `StoreAndSetLightsForInfraredVisionHeatObjects()` | bisa |  |
| lights.cpp | `RestoreLightsForInfraredVisionHeatObjects()` | bisa |  |
| lights.cpp | `SetLightsForInfraredVisionDefaultObjects()` | bisa |  |
| lights.cpp | `SetLightsForNightVision()` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::Init()` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::Shutdown()` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::InternalMalloc(unsigned long)` | tidak | heap utama/small tak pernah Init di build ini; free-list nol, fault (kode mati) |
| MemoryMgr.cpp | `CMemoryMgr::InternalRealloc(void*, unsigned long)` | parsial | hanya cabang ptr-di-scratch hidup; cabang small/main heap mati |
| MemoryMgr.cpp | `CMemoryMgr::Free(void*)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::Malloc(unsigned long)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::Realloc(void*, unsigned long)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::Calloc(unsigned long, unsigned long)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::InitScratchPad()` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::MallocFromScratchPad(unsigned long)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::RegisterMalloc(void*)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::MallocAlignFromScratchPad(unsigned long, unsigned long)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::LockScratchPad()` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::ReleaseScratchPad()` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::MallocAlign(unsigned long, unsigned long)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::FreeAlign(void*)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::MoveMemory(void*)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::MoveMemory(void*, void**, int)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::GetSizeOfHoles()` | tidak | idem: jalan di free-list heap mati |
| MemoryMgr.cpp | `CMemoryMgr::PrintFrequencies()` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::InitMemoryTracking(int)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::RegisterFree(void*)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::GetMemoryUsed(int)` | bisa |  |
| MemoryMgr.cpp | `CMemoryMgr::GetBlocksUsed(int)` | bisa |  |
| MemoryMgr.cpp | `mallocAlignPC(int, int)` | bisa |  |
| MemoryMgr.cpp | `freeAlignPC(void*)` | bisa |  |
| RwCam.cpp | `CameraSize(RwCamera*, RwRect*, float, float)` | bisa |  |
| RwCam.cpp | `CameraDestroy(RwCamera*)` | bisa |  |
| TxdLoad.cpp | `destroyTexture(RwTexture*, void*)` | bisa |  |
| TxdLoad.cpp | `RwTextureGtaStreamRead(RwStream*)` | parsial | decode native texture (stdFunc[26]/GL) di-stub; chunk+filter-remap saja |
| TxdLoad.cpp | `RwTexDictionaryGtaStreamRead(RwStream*)` | parsial | idem: dict/count/gagal terbukti, decode texture tidak |
| TxdLoad.cpp | `RwTexDictionaryGtaStreamRead1(RwStream*)` | parsial | idem + split separuh/streamPosition |
| TxdLoad.cpp | `RwTexDictionaryGtaStreamRead2(RwStream*, RwTexDictionary*)` | parsial | idem + skip selisih posisi |
| TxdLoad.cpp | `ReadVideoCardCapsFile(unsigned int&, unsigned int&, unsigned int&, unsigned int&)` | parsial | hanya jalur file tidak ada (0xFFFFFFFF); jalur baca CAPS.DAT belum terbukti dari harness |
| TxdLoad.cpp | `CanVideoCardDoDXT()` | bisa |  |
| TxdLoad.cpp | `CheckVideoCardCaps()` | bisa |  |
| TxdLoad.cpp | `WriteVideoCardCapsFile()` | bisa |  |
| TxdLoad.cpp | `ConvertingTexturesScreen(unsigned int, unsigned int, char const*)` | tidak | render frame/font/sprite 2D nyata |
| TxdLoad.cpp | `DealWithTxdWriteError(unsigned int, unsigned int, char const*)` | tidak | loop render + poll pad sampai escape/quit (risiko hang) |
| TxdLoad.cpp | `CreateTxdImageForVideoCard()` | bisa |  |
| TxdStore.cpp | `TxdParentConstructor(void*, int, int)` | bisa |  |
| TxdStore.cpp | `TxdParentDestructor(void*, int, int)` | bisa |  |
| TxdStore.cpp | `TxdParentCopyConstructor(void*, void const*, int, int)` | bisa |  |
| TxdStore.cpp | `CTxdStore::Initialise()` | bisa |  |
| TxdStore.cpp | `CTxdStore::AddTxdSlot(char const*, char const*, bool)` | bisa |  |
| TxdStore.cpp | `CTxdStore::TxdStoreFindCB(char const*)` | parsial | DB palsu kosong + rantai parent dict; hit di texdb nyata tidak terjangkau |
| TxdStore.cpp | `TxdStoreLoadCB(char const*, char const*)` | bisa |  |
| TxdStore.cpp | `CTxdStore::PluginAttach()` | bisa |  |
| TxdStore.cpp | `CTxdStore::Shutdown()` | bisa |  |
| TxdStore.cpp | `CTxdStore::GameShutdown()` | bisa |  |
| TxdStore.cpp | `CTxdStore::GetNumRefs(int)` | bisa |  |
| TxdStore.cpp | `CTxdStore::RemoveTxdSlot(int)` | bisa |  |
| TxdStore.cpp | `CTxdStore::FindTxdSlot(char const*)` | bisa |  |
| TxdStore.cpp | `CTxdStore::FindTxdSlotFromHashKey(int)` | bisa |  |
| TxdStore.cpp | `CTxdStore::LoadTxd(int, char const*)` | bisa |  |
| TxdStore.cpp | `CTxdStore::SetupTxdParent(int)` | bisa |  |
| TxdStore.cpp | `CTxdStore::SetTxdParent(RwTexDictionary*, RwTexDictionary*)` | bisa |  |
| TxdStore.cpp | `CTxdStore::AddRef(int)` | bisa |  |
| TxdStore.cpp | `CTxdStore::LoadTxd(int, RwStream*)` | bisa |  |
| TxdStore.cpp | `CTxdStore::StartLoadTxd(int, RwStream*)` | bisa |  |
| TxdStore.cpp | `CTxdStore::FinishLoadTxd(int, RwStream*)` | bisa |  |
| TxdStore.cpp | `CTxdStore::Create(int)` | bisa |  |
| TxdStore.cpp | `RemoveIfRefCountIsGreaterThanOne(RwTexture*, void*)` | bisa |  |
| TxdStore.cpp | `CTxdStore::RemoveTxd(int)` | bisa |  |
| TxdStore.cpp | `CTxdStore::RemoveRef(int)` | bisa |  |
| TxdStore.cpp | `CTxdStore::SetCurrentTxd(int, char const*)` | bisa |  |
| TxdStore.cpp | `CTxdStore::PushCurrentTxd()` | bisa |  |
| TxdStore.cpp | `CTxdStore::PopCurrentTxd()` | bisa |  |
| TxdStore.cpp | `CTxdStore::RemoveRefWithoutDelete(int)` | bisa |  |
| TxdStore.cpp | `CTxdStore::GetSpecialTxdSlot(int)` | bisa |  |
| TxdStore.cpp | `CTxdStore::GetTxdParent(RwTexDictionary*)` | bisa |  |
