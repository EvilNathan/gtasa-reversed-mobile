# Worker 1/10 — WORLD/STREAMING: draft adapter A/B + kebutuhan cache

Slice: 127 fungsi `World/Streaming` di `ledger/functions-arm64.csv`
status != verified (CStreaming 72, (no class) 30, CStreamingInfo 3,
CIplStore 7, CRenderer 2, CWorld 1, CWorldScan 2, CGridRef 1,
COcclusion 1, COccluder 2, CDraw 2, CEntity 3, CAutomobile 1).
Semua 127 berstatus `reversed`; 0 pernah diklaim `DT_TEST` di
`device-test/native/tests/*.cpp` (dicek terhadap seluruh macro).
Draft pendamping: `01-world-streaming.cpp` (7 case, 28 simbol tier A).
**Proposal saja: belum diintegrasikan, belum dijalankan, tidak ada
fungsi yang naik verified dari file ini.**

## Ringkasan klasifikasi

| Tier | Arti | Jumlah |
|---|---|---:|
| A | bisa A/B langsung dengan fixture di bawah, tanpa cache asli | 65 |
| B | parsial: hanya cabang kosong/sintetis yang aman; jalur penuh butuh CdStream/cache/RW render/state hidup | 58 |
| C | tidak bisa di harness sekarang | 4 |

Per class: CStreaming 33A/37B/2C, (no class) 17A/11B/2C,
CStreamingInfo 3A, CIplStore 2A/5B, CRenderer 2A, CWorld 1A,
CWorldScan 2A, CGridRef 1B, COcclusion 1B, COccluder 2A, CDraw 2A,
CEntity 1A/2B, CAutomobile 1B.

Konteks harness (RESULTS.md wave 13): 9.510/18.265 verified (52,07%),
fork-per-case, toleransi float relatif 2e-5. Slice ini memang inti
yang sengaja dihindari adapter lama: header `test_platform_world.cpp`
menyatakan load/convert/remove CStreaming yang menyentuh CD image /
model-info RW object tidak diuji, hanya state/flag/list helper pada
static yang diseed sebagian (`ms_aInfoForModel` hanya 1024 entry
pertama, sentinel palsu dari entry 0/1). Fixture F1 di bawah menutup
celah itu.

## Aturan seeding yang mengikat semua tier A

1. **Seed kedua sisi.** Symbol `rev_` mengikat externals kelas reversed
   ke state reversed; seeding hanya original adalah pola crash/fail
   dominan historis. Init `libdtrev` di-neuter: global reversed mulai
   nol, original bisa ctor/.data-initialized.
2. **Pointer dibandingkan sebagai indeks/offset** (list info = int16
   relatif `ms_pArrayBase`; pool = indeks slot; `gpEntityList`,
   `pCurrentRenderLink` = offset), tidak pernah alamat mentah.
3. **Buffer palsu bersama** (modelinfo/entity/material) di-snapshot
   sebelum sisi original dan di-restore sebelum sisi reversed, lalu
   dibandingkan sesudahnya.
4. **`rand()`**: `srand(seed)` ulang sebelum tiap sisi. Waktu
   (`OS_TimeAccurate`, `CTimer`) tidak bisa dibekukan: fungsi yang
   hasilnya bergantung delta waktu turun ke tier B.
5. **Static lokal fungsi** (`SortRequests::inSort`,
   `LoadRequestedModels::currentChannel`, `Update::lastTime`,
   `StreamOneNewCar::lastHarvester`, `particleTxdSlot`, …) tidak
   ter-reset antar panggilan dalam satu case; fork-per-case hanya
   mengisolasi antar-case. Urutan orig→rev dalam case harus sadar ini.
6. Case kecil (≤8 simbol klaim), fungsi rawan crash terakhir/terpisah,
   producer/setup tetap real di semua slice, simbol diklaim hanya di
   slice pemiliknya (pola wave14/15). Klaim parsial tidak boleh
   ditulis seolah jalur penuh: catat cakupan cabang di komentar case.

## Fixture

### F1 — inti streaming (membuka 33 A CStreaming + info/sort)
- `ms_aInfoForModel[26316]` PENUH kedua sisi (0x14/entry), semua
  next/prev/nextModelOnCd = -1; sentinel 26312..26315 saling link
  loaded/requested; `ms_pArrayBase` + 4 head/tail menunjuk array
  masing-masing sisi. Range model: DFF 0..19999, TXD 20000..24999,
  COL 25000..25254, IPL 25255..25510, DAT 25511..25574, IFP
  25575..25754, RRR 25755..26229, SCM 26230..26315.
- `ms_files[8]` (stride 0x30, `m_lsn`+0x2C) terkontrol;
  `ms_numModelsRequested`, `ms_numPriorityRequests`,
  `ms_disableStreaming`, `ms_memoryUsed/Available`,
  `ms_channel[2]` idle (`currentLoading` semua -1, stride 0x98),
  `ms_pStreamingBuffer`, `ms_bLoadingBigModel`,
  `ms_bEnableRequestListPurge`, `ms_currentZoneType`,
  `ms_pedsLoaded[8]`/`ms_numPedsLoaded`, `ms_vehiclesLoaded`,
  `ms_loadedGangs/GangCars`, `ms_channelError=-1`, `ms_bIsInitialised`,
  `desiredNumVehiclesLoaded`, flag harvester/boats.
- File-global: `sorted/numberOfEntries/hasSortError` (SortRequests),
  cop-bike flags, `gbForceLayerRead`, timer gang/load,
  `CurrentGangMemberToLoad`, `pCurrentRenderLink` (offset).
  **Risiko resolusi:** data global file-scope original hanya bisa
  di-seed bila ada di dynsym (fallback ledger-address loader hanya
  untuk fungsi). Draft menjaga ini: bila `sorted` dkk tak ter-resolve
  di satu sisi, `SortRequests` tidak dipanggil dan klaim gugur —
  integrator verifikasi dulu sebelum mengklaim.
- `CModelInfo::ms_modelInfoPtrs[20000]` → modelinfo palsu bervariasi
  (type/animFileIndex via vtable slot 5/15, `m_numRefs`+0x22,
  `m_txdIndex`+0x24, lodDistance, hash/name, colModel, timeInfo).
  Anggota grup kosong harus -1 (bukan 0: .bss nol terbaca model 0).
- Grup `CPopulation` (car/ped/boats/gang, translation, count),
  `CVehicleModelInfo::ms_linkedUpgrades`, lane parent TXD pool,
  byte loaded anim-block.
- Bandingkan: return, entry info relevan + sentinel, urutan list
  sebagai indeks, counter, state channel/grup, field modelinfo yang
  termutasi.

### F2 — world sector/pool (renderer scan, sector request/instance/delete)
- `CWorld::ms_aSectors` 120×120 stride 0x10, `ms_aRepeatSectors`
  16×16 stride 0x18, `ms_aLodPtrLists`, node `CPtrList` palsu.
- Entity palsu: pos/matrix, modelIndex, areaCode, scanCode, flag
  visible/dontStream/dontDelete/rendered/BIG, LOD; `m_pRwObject=null`
  untuk jalur delete (early-return), non-null sentinel untuk
  menghindari `CreateInstance` di jalur instance.
- Pool palsu: building/dummy stride 0x60, object 0x220, ped 0x9C8,
  vehicle 0xC68; header storage+0 byteMap+8 size+0x10 firstFree+0x14.
- `CGame::currArea`, `CWorld::ms_nCurrentScanCode`, players kosong
  atau player palsu. `PC_Scratch` di-snapshot per sisi (renderer).

### F3 — kamera/layar/oklusi
- `TheCamera`: `m_pMat`/transform, `m_viewMatrix`+0xA10 (CMatrix
  0x50), LOD multiplier, lane RwCamera+0x930 bila perlu.
- `RsGlobal.maximumWidth/Height` +0x08/+0x0C; `CDraw::ms_fFOV/
  ms_fAspectRatio`; global `gOccluderCoors*`/valid/center/min-max;
  `COcclusion::aActiveOccluders[28]` (stride 0xAC) + count.
- `OS_ScreenGetWidth/Height` eksternal bersama (tidak direversed):
  kedua sisi membaca layar yang sama, aman untuk CalculateAspectRatio.

### F4 — IPL
- Pool `CIplStore` 256 slot (slot 0 "generic"), `IplDef` 0x34
  bervariasi (bbox valid/kosong/interior/large, loaded/required/
  ignore, staticIndex, range building/dummy); model IPL = slot+25255.
- Quadtree asli per sisi (ctor/AddItem fungsi masing-masing sisi);
  jangan ganti stub tak setara lalu mengklaim SetIplsRequired penuh.
- State `CColAccel` (`m_iCacheState`, `m_iplDefs`), entity-index
  array, mission-cleanup + pool ped/vehicle untuk LoadIpls parsial.
- Buffer IPL sintetis: teks `inst…end`; biner `bnry` 0 instance
  (stride instance 0x28, car-generator 0x30; buffer biner dimutasi:
  offset +0x1C ditulis ulang jadi pointer absolut — salin per sisi).

### F5 — populasi/zona + RW callback parsial
- `CPopCycle::m_pCurrZoneInfo` null & non-null, gang/dealer byte,
  `CTheZones::m_CurrLevel`, cheat, wanted palsu, weather region,
  timer/frame; `srand` per sisi.
- Geometry/material/texture/atomic/clump palsu dengan offset benar,
  lane refcount, rantai material; nama texture
  "carplate"/"carpback"/lain/null; tabel plateback + design/region.
  Render callback/Im2D butuh engine/scene/GL — jangan dipaksakan.

## Kebutuhan cache /sdcard/GTASA

Kesimpulan: **65 tier A + sebagian besar cabang aman tier B tidak
butuh cache asli** (state/buffer sintetis). Cache hanya untuk jalur
penuh tier B/C tertentu. Aturan README harness tetap: cache
read-only, salin subset ke external files dir aplikasi dulu, jangan
pernah memodifikasi cache.

| Kebutuhan | Untuk | Alternatif sintetis |
|---|---|---|
| `TEXDB\GTA3.IMG`, `TEXDB\GTA_INT.IMG` (+ image lain yang didaftarkan init game ke `ms_files[8]`; daftar persisnya verifikasi dari init path, jangan dikarang) | InitImageList/AddImageToList jalur sukses, RequestModelStream, ProcessLoadingChannel data nyata, LoadAllRequestedModels, FlushChannels saat loading, GetDiscInDrive, LoadScene, SetupRelatedIpls/LoadAllRemainingIpls cabang normal | tidak ada untuk jalur baca asli; cabang file-absen/list-penuh/idle tetap bisa tanpa cache |
| Isi .img: .dff/.txd | ConvertBufferToObject + FinishLoadingLargeFile range DFF/TXD, texture light 2d-effect ("particle"), carplate | buffer COL/IPL/DAT/IFP/RRR/SCM sintetis untuk cabang store-nya |
| .ipl teks/biner (di .img atau lepas) | LoadIpl jalur penuh (instance + car generator) | buffer `inst…end` / `bnry` sintetis in-memory |
| `DATA\GRIDREF.DAT` | CGridRef::Init | file sintetis `%c%d %s` di dir tes aplikasi |
| file `.met` | ReadMetFile | file sintetis `METRICS1…` di dir tes |
| `CINFO.BIN` | cabang cache CColAccel (SetupRelatedIpls/LoadAllRemainingIpls) | seed state ColAccel langsung |
| `MODELS\MINFO.BIN`, `stream.ini` | prasyarat init terkait (CStreaming::Init2/ReadIniFile, bukan slice ini) | seed modelinfo/streaming state langsung (F1) |
| .ide | **tidak dibaca langsung fungsi slice ini**; hanya prasyarat init yang membangun `ms_modelInfoPtrs`/slot TXD-COL-IPL | modelinfo palsu F1 menggantikannya |

Kendala yang belum terbukti di APK tes (karena itu fungsi CdStream
tetap B walau cache tersedia):
- `CdStreamOpen` → `OS_FileOpen(OSFDA_Storage,…)`; belum terbukti
  pemetaan path-nya ke external files dir aplikasi, dan terjemahan
  backslash (`TEXDB\GTA3.IMG`, `DATA\GRIDREF.DAT`) oleh OS layer.
- `CFileMgr::ms_rootDirName/ms_dirName` harus diarahkan ke dir tes
  di kedua sisi (GRIDREF/.met).
- CdStreamRead async (thread/semaphore/mutex); handle/slot image
  per sisi bisa berbeda urutan — membuka image sama dua kali tidak
  menghasilkan state identik yang bisa dibandingkan mentah.
- `CGridRef::Init` juga butuh `RwEngineInstance+0x230` (uppercase RW)
  palsu/asli; parse tanpa bounds-check — input sintetis harus valid.

## Tier C — tetap reversed, jangan diklaim
- `__cxx_global_array_dtor` + `.3`: simbol lokal duplikat antar-TU
  (46 duplikat semacam ini = structural failure di RESULTS.md),
  bare `ret`, tak bisa diresolusi unik per nama. Structural saja.
- `CStreaming::RetryLoadFile`: loop tak terbatas sampai
  `ms_channelError==-1`, loading-screen pause/continue, status
  CdStream async. Jalur error=-1 trivial tidak membuktikan retry.
- `CStreaming::LoadScene`: scene penuh (delete RW, big buildings,
  IPL, LoadAll x2, radar, pathfind, zone vehicle, population);
  butuh cache + state game hidup. Fixture kosong yang tidak crash
  bukan bukti perilaku.

## Rencana case (integrator)
1. Draft `01-world-streaming.cpp` → `native/tests/test_world_streaming.cpp`
   (include `../framework.h`), `tools/gen_includes.py`, build, run
   filter `ws01`. 7 case: info_list, sort_requests, request_core,
   draw_worldscan, effect2d_trivial, rw_callbacks, calc_screen
   (28 simbol A). Nama case dicek unik terhadap adapter existing;
   syntax-check host lolos; **belum dijalankan di perangkat**.
2. Gelombang berikutnya per family F1/F2: sector request/instance/
   delete, loaded-vehicle/ped slot, AddEntity/render-link,
   renderer scan, FindUnsuspectingTargetCar, occluder, IPL
   required/request, IsEntityOccluded. Maks ±8 klaim/case, yang
   destruktif (delete RW) terakhir dan terpisah.
3. Tier B hanya diklaim bila cabang yang diuji dinyatakan jujur di
   komentar case dan memang meng-exercise logika fungsi (bukan
   sekadar early-return kosong); selain itu tetap `reversed` dengan
   alasan tabel di bawah. Ledger hanya naik untuk case A/B-direct
   yang lulus di perangkat.

## Risiko utama
- Resolusi data-global file-scope original (dynsym) — lihat F1.
- `g2dEffectPluginOffset`: draft menjaga pair-nya; bila tak
  ter-resolve satu sisi, klaim ctor/copy 2d-effect gugur.
- Kepemilikan allocator: Shutdown/DeleteAllRwObjects/destructor
  2d-effect hanya aman atas objek yang dialokasi sisi itu sendiri.
- Comparator SortRequests mengembalikan +1 untuk posn sama (bukan 0);
  qsort libc sama + urutan input sama membuat hasil deterministik.
- ScanWorld: buffer lokal 5 titik, extra-block tanpa bounds check —
  jaga ≤5 titik distinct dan total extra ≤4; points dimutasi,
  salin per sisi; recorder callback di-reset per sisi.
- AddToList/RemoveFromList deref tetangga: sentinel/head harus
  punya next/prev valid.

## Klasifikasi per fungsi (127)

| Alamat | Class | Fungsi | Tier | Alasan / fixture / cache |
|---|---|---|---|---|
| 0x2385E8 | (no class) | `__cxx_global_array_dtor` | C | simbol lokal duplikat antar-TU (structural failure RESULTS.md); bare ret, tak bisa diresolusi unik per nama |
| 0x2385EC | (no class) | `__cxx_global_array_dtor.3` | C | simbol lokal duplikat antar-TU (structural failure RESULTS.md); bare ret, tak bisa diresolusi unik per nama |
| 0x33B5F4 | CIplStore | `CIplStore::LoadIpl(int, unsigned char*, int)` | B | buffer teks/bnry sintetis bisa, tapi LoadObjectInstance bikin entity (pool/modelinfo/CWorld::Add) + car generator; jalur inst kosong/bnry-0 saja yg aman |
| 0x33C328 | CIplStore | `CIplStore::SetupRelatedIpls(char const*, int, CEntity**)` | B | cabang cache-loading (ColAccel state+quadtree) bisa diseed; cabang normal Request+LoadAllRequestedModels -> CdStream/cache .img |
| 0x33C938 | CIplStore | `CIplStore::SetIplsRequired(CVector const&, int)` | A | pool IplDef + quadtree asli per sisi (ctor/AddItem) + currArea; area eksplisit hindari FindPlayerPed |
| 0x33CA20 | CIplStore | `CIplStore::LoadIpls(CVector, bool)` | B | player/vehicle look-ahead + MissionCleanUp pool ped/vehicle + Request/RemoveModel; pool kosong+tanpa player saja aman |
| 0x33CD08 | CIplStore | `CIplStore::EnsureIplsAreInMemory(CVector const&)` | B | jalur muat: Request+LoadAllRequestedModels(true)+CTimer Suspend/Resume+MessageScreen; tanpa required aman |
| 0x33CEBC | CIplStore | `CIplStore::RequestIpls(CVector const&, int)` | A | SetIplsRequired di atas + RequestModel model IPL (>19999, tanpa modelinfo) |
| 0x33D0DC | CIplStore | `CIplStore::LoadAllRemainingIpls()` | B | cabang cache bisa diseed; cabang normal siklus Request/LoadAll/Remove -> CdStream .img |
| 0x391130 | CStreamingInfo | `CStreamingInfo::AddToList(CStreamingInfo*)` | A | F1: array info+sentinel+ms_files.m_lsn diseed dua sisi; indeks int16 relatif ms_pArrayBase |
| 0x391184 | CStreamingInfo | `CStreamingInfo::RemoveFromList()` | A | F1: array info+sentinel+ms_files.m_lsn diseed dua sisi; indeks int16 relatif ms_pArrayBase |
| 0x3912A8 | CStreamingInfo | `CStreamingInfo::GetCdPosn()` | A | F1: array info+sentinel+ms_files.m_lsn diseed dua sisi; indeks int16 relatif ms_pArrayBase |
| 0x3913F8 | CStreaming | `CStreaming::InitImageList()` | B | CdStreamOpen membuka TEXDB\GTA3.IMG/GTA_INT.IMG asli (handle/gCdImageNames per sisi); jalur file-absen/list-penuh saja tanpa cache |
| 0x39155C | CStreaming | `CStreaming::AddImageToList(char const*, bool)` | B | CdStreamOpen membuka TEXDB\GTA3.IMG/GTA_INT.IMG asli (handle/gCdImageNames per sisi); jalur file-absen/list-penuh saja tanpa cache |
| 0x391680 | CStreaming | `CStreaming::Shutdown()` | B | FreeAlign buffer + delete CDirectory: kepemilikan allocator per sisi harus dari MallocAlign/ctor sisi itu |
| 0x3916DC | CStreaming | `CStreaming::ReInit()` | B | Flush+DeleteAll+RemoveAllUnused+mission/SCM/special-slot modelinfo; hanya fixture kosong penuh yg deterministik |
| 0x391BA0 | CStreaming | `CStreaming::FlushRequestList()` | B | RemoveModel per requested + FlushChannels (renderQueue/mutex/CdStreamSync/TextureDB) |
| 0x391C70 | CStreaming | `CStreaming::DeleteAllRwObjects()` | B | walk 120x120 sector; aman m_pRwObject=null, objek asli -> RpClump/AtomicDestroy+RemoveEntity+escalator |
| 0x391D90 | CStreaming | `CStreaming::RemoveAllUnusedModels()` | B | RemoveLoadedVehicle x50 + scan modelinfo 1000..19999; loaded refs=0 -> RemoveModel per range store |
| 0x391FF0 | CStreaming | `CStreaming::RemoveModel(int)` | B | per-range: DFF ped/vehicle vtable DeleteRwObject, TXD/COL/IPL/DAT/IFP/SCM store-remove; slice per status/range, bukan sekali jalan |
| 0x392478 | CStreaming | `CStreaming::Update()` | B | OS_TimeAccurate tak deterministik -> delta TextureDB; kamera/player/col/ipl; jalur pause saja yg stabil |
| 0x392874 | CStreaming | `CStreaming::AddModelsToRequestList(CVector const&, unsigned int)` | A | F2 sector/LOD lists kosong+entity palsu; gate+RequestModel F1; currArea/scanCode diseed |
| 0x392B6C | CStreaming | `CStreaming::AddLodsToRequestList(CVector const&, unsigned int)` | A | F2 sector/LOD lists kosong+entity palsu; gate+RequestModel F1; currArea/scanCode diseed |
| 0x392CFC | CStreaming | `CStreaming::StreamVehiclesAndPeds_Always(CVector const&)` | B | FindPlayerVehicle/frame/grup mobil/zone-gangs/reclassify; zone null+tanpa vehicle aman |
| 0x392DF4 | CStreaming | `CStreaming::StreamVehiclesAndPeds()` | B | wanted/popcycle/weather/harvester MI + StreamOneNewCar (rand/ChooseCarModel) |
| 0x3938E4 | CStreaming | `CStreaming::StreamZoneModels(CVector const&)` | B | PopCycle PickPedMI (rand+grup) + gang translation; zone null trivial |
| 0x394008 | CStreaming | `CStreaming::LoadRequestedModels()` | B | channel status + ProcessLoadingChannel/RequestModelStream -> CdStream async; idle+requested kosong aman |
| 0x3940E8 | CStreaming | `CStreaming::PurgeRequestList()` | A | F1 requested list; RemoveModel jalur REQUESTED (unlink+counter) |
| 0x3941C4 | CStreaming | `CStreaming::UpdateForAnimViewer()` | B | AddModels+LoadRequestedModels+gString bersama; sector/channel kosong saja |
| 0x394220 | CStreaming | `CStreaming::RetryLoadFile(int)` | C | loop tak terbatas sampai channelError=-1 + loading-screen pause + CdStream status/read async; hanya jalur error=-1 trivial |
| 0x394338 | CStreaming | `CStreaming::ProcessLoadingChannel(int)` | B | CdStreamGetStatus thread async; konversi buffer per model; channel idle+status 0+slot -1 aman, jalur error -> RetryLoadFile |
| 0x394648 | CStreaming | `CStreaming::GetDiscInDrive()` | B | CdStreamSync/Read(0,buf,0,1) ke .img asli + status async; butuh CdStream init+cache |
| 0x3946DC | CStreaming | `CStreaming::ProcessEntitiesInSectorList(CPtrList&, unsigned int)` | A | F2 node/entity/modelinfo(timeInfo)+CClock; m_pRwObject non-null lewati CreateRwObject |
| 0x394808 | CStreaming | `CStreaming::ProcessEntitiesInSectorList(CPtrList&, float, float, float, float, float, float, float, unsigned int)` | A | F2 node/entity/modelinfo(timeInfo)+CClock; m_pRwObject non-null lewati CreateRwObject |
| 0x3949E0 | CStreaming | `CStreaming::RequestModel(int, int)` | A | F1 inti: status/flags/list/counter; modelinfo animFile/type via vtable palsu |
| 0x394CA0 | CStreaming | `CStreaming::InstanceLoadedModels(CVector const&)` | A | F2; entity areaCode cocok + m_pRwObject non-null (CreateRwObject tak terpanggil) + varian area tak cocok |
| 0x394ED4 | CStreaming | `CStreaming::InstanceLoadedModelsInSectorList(CPtrList&)` | A | F2; entity areaCode cocok + m_pRwObject non-null (CreateRwObject tak terpanggil) + varian area tak cocok |
| 0x394F58 | CStreaming | `CStreaming::RemoveCarModel(int)` | A | grup mobil CPopulation+ms_vehiclesLoaded diseed -1/anggota; driver-model: model non-spesifik/463 |
| 0x395044 | CStreaming | `CStreaming::RequestVehicleUpgrade(int, int)` | A | ms_linkedUpgrades diseed (m_number+pasangan) + RequestModel F1 |
| 0x395114 | CStreaming | `CStreaming::ConvertBufferToObject(char*, int, int)` | B | per-range: COL/IPL buffer sintetis bisa; DAT/IFP/RRR/SCM store; DFF atomic/clump RW+TXD+anim butuh .dff/.txd asli |
| 0x3956BC | CStreaming | `CStreaming::AddToLoadedVehiclesList(int)` | A | grup mobil/gang diseed; PopCycle zone null -> inappropriate; byte modelinfo+0x80 |
| 0x395948 | CStreaming | `CStreaming::FinishLoadingLargeFile(char*, int)` | B | bukan-FINISHING aman; FINISHING DFF/TXD -> FinishLoadClump/Txd RW stream asli |
| 0x395D10 | CStreaming | `CStreaming::MakeSpaceFor(int)` | B | eviction RemoveLeastUsedModel/DeleteRwObjectsBehindCamera; memoryUsed kecil = no-op saja |
| 0x395D7C | CStreaming | `CStreaming::GetNextFileOnCd(int, bool)` | A | F1 requested list + animFile/txd-parent/cutscene flag; murni pilihan posn CD |
| 0x3963D0 | CStreaming | `CStreaming::RequestModelStream(int)` | B | CdStreamGetLastPosn+CdStreamRead async ke buffer; requested kosong aman, baca asli butuh .img+thread |
| 0x396894 | (no class) | `CompareRequest(void const*, void const*)` | A | F1 + sorted/numberOfEntries/hasSortError; qsort libc sama, input sama |
| 0x396930 | (no class) | `SortRequests(CStreamingInfo**, CStreamingInfo**)` | A | F1 + sorted/numberOfEntries/hasSortError; qsort libc sama, input sama |
| 0x396B28 | CStreaming | `CStreaming::LoadAllRequestedModels(bool)` | B | FlushChannels+CdStreamSync+RequestModelStream loop; idle+kosong aman |
| 0x396D1C | CStreaming | `CStreaming::FlushChannels()` | B | renderQueue palsu+OS_Mutex + CdStreamSync channel + TextureDB; channel idle saja |
| 0x396E70 | CStreaming | `CStreaming::RequestFilesInChannel(int)` | A | ms_channel currentLoading diseed; siklus Remove+Request F1 |
| 0x396EEC | CStreaming | `CStreaming::LoadScene(CVector const&)` | C | scene penuh: DeleteAll/big-buildings/IPL/LoadAll x2/radar/pathfind/zone-vehicle/population; butuh cache+state game hidup |
| 0x397270 | CStreaming | `CStreaming::RequestBigBuildings(CVector const&)` | A | pool building palsu + TheCamera+0x930 farClip + ShouldModelBeStreamed/RequestModel |
| 0x39732C | CStreaming | `CStreaming::LoadZoneVehicle(CVector const&)` | B | zone null aman; selain itu GetZoneInfo+ChooseCarModelToLoad (rand/grup)+RequestModel |
| 0x397368 | CStreaming | `CStreaming::StreamCopModels(int)` | A | currArea/wanted null (Players kosong)/timer; rand di-reseed utk cabang wanted; Request/SetDeletable F1 |
| 0x39769C | CStreaming | `CStreaming::LoadSceneCollision(CVector const&)` | B | ColStore_LoadCollision+LoadIpls+LoadAllRequestedModels; store/channel kosong saja |
| 0x3976E0 | CStreaming | `CStreaming::DeleteRwObjectsInSectorList(CPtrList&, int, int)` | A | F2; m_pRwObject=null -> DeleteRwObject early-return; flag dontDelete/rendered diseed |
| 0x397760 | CStreaming | `CStreaming::DeleteRwObjectsAfterDeath(CVector const&)` | A | F2; m_pRwObject=null -> DeleteRwObject early-return; flag dontDelete/rendered diseed |
| 0x3978F0 | CStreaming | `CStreaming::RemoveBigBuildings()` | B | pool building/object/dummy; DeleteRwObject objek asli destruktif RW, null saja aman |
| 0x3979AC | CStreaming | `CStreaming::RemoveBuildingsNotInArea(int)` | B | pool building/object/dummy; DeleteRwObject objek asli destruktif RW, null saja aman |
| 0x397B84 | CStreaming | `CStreaming::RequestAllModels()` | A | pool building+dummy palsu (stride 0x60, byteMap) + RequestModel F1 |
| 0x397C70 | CStreaming | `CStreaming::RemoveLeastUsedModel(unsigned int)` | B | loaded list+anim/script refs+kamera ground-height+eviction entity/vehicle/ped |
| 0x39825C | CStreaming | `CStreaming::DeleteLeastUsedEntityRwObject(bool, unsigned int)` | B | list rwObjectInstances+kamera/modelinfo col/player ped; DeleteRwObject asli destruktif |
| 0x3984F0 | CStreaming | `CStreaming::DeleteRwObjectsBehindCamera(int)` | B | sweep sector kamera depan/belakang+frustum; target memori tercapai = early-return saja |
| 0x398CE4 | CStreaming | `CStreaming::AddEntity(CEntity*)` | A | ms_rwObjectInstances + store 1498 link diseed dua sisi; banding urutan link sbg offset, bukan pointer mentah |
| 0x398DCC | CStreaming | `CStreaming::StartRenderEntities()` | A | ms_rwObjectInstances + store 1498 link diseed dua sisi; banding urutan link sbg offset, bukan pointer mentah |
| 0x398DE0 | CStreaming | `CStreaming::RenderEntity(CLink<CEntity*>*)` | A | ms_rwObjectInstances + store 1498 link diseed dua sisi; banding urutan link sbg offset, bukan pointer mentah |
| 0x398E24 | CStreaming | `CStreaming::RemoveEntity(CLink<CEntity*>*)` | A | ms_rwObjectInstances + store 1498 link diseed dua sisi; banding urutan link sbg offset, bukan pointer mentah |
| 0x398E78 | CStreaming | `CStreaming::DeleteRwObjectsBehindCameraInSectorList(CPtrList&, int)` | B | entity list+scanCode+player ped/IsVisible; DeleteRwObject+RemoveModel bila refs=0 |
| 0x398F7C | CStreaming | `CStreaming::DeleteRwObjectsNotInFrustumInSectorList(CPtrList&, int)` | B | entity list+scanCode+player ped/IsVisible; DeleteRwObject+RemoveModel bila refs=0 |
| 0x399154 | CStreaming | `CStreaming::RequestSpecialModel(int, char const*, int)` | B | hash cocok aman; selain itu hapus ped/object pool + extraObjectsDir FindItem + TXD store |
| 0x399494 | CStreaming | `CStreaming::RequestPlayerSection(int, char const*, int)` | B | hash cocok aman; selain itu RemoveModel+extraObjectsDir+RequestModel |
| 0x399564 | CStreaming | `CStreaming::RequestFile(int, int, int, int, int)` | A | F1: jalur sama-file + ganti posn/size/image, status NOT_LOADED/REQUESTED |
| 0x399634 | CStreaming | `CStreaming::LoadInitialPeds()` | A | delegasi RequestModel/StreamCopModels di atas F1 |
| 0x399654 | CStreaming | `CStreaming::LoadInitialWeapons()` | A | delegasi RequestModel/StreamCopModels di atas F1 |
| 0x39991C | CStreaming | `CStreaming::StreamAmbulanceAndMedic(bool)` | A | currLevel diseed; SetModelIsDeletable/RequestModel F1; return status LOADED |
| 0x399DD0 | CStreaming | `CStreaming::StreamFireEngineAndFireman(bool)` | A | currLevel diseed; SetModelIsDeletable/RequestModel F1; return status LOADED |
| 0x39A26C | CStreaming | `CStreaming::StreamZoneModels_Gangs(CVector const&)` | B | zone gang bytes+GangWars+translation/ped/car grup+rand; zone null trivial |
| 0x39AE2C | CStreaming | `CStreaming::RemoveCurrentZonesModels()` | A | ms_pedsLoaded + translation/pedGroups diseed + RequestModel(7) |
| 0x39B074 | CStreaming | `CStreaming::RemoveInappropriatePedModels()` | B | PopCycle IsPedAppropriate transitive; zone null saja penuh |
| 0x39B2A0 | CStreaming | `CStreaming::RequestSpecialChar(int, char const*, int)` | B | delegasi RequestSpecialModel(+290); hanya jalur hash cocok |
| 0x39B4B8 | CStreaming | `CStreaming::StreamOneNewCar()` | B | zone/cheat/boats/harvester+ChooseCarModel(rand)+driver models; zone null trivial |
| 0x39B6C4 | CStreaming | `CStreaming::PossiblyStreamCarOutAfterCreation(int)` | A | byte modelinfo+0x7E + srand reseed per sisi + SetModelIsDeletable |
| 0x39B948 | CStreaming | `CStreaming::StreamPedsForInterior(int)` | A | translation/pedGroups/nNumPeds diseed; srand reseed; ClearSlots/RequestModel |
| 0x39BDE8 | CStreaming | `CStreaming::StreamPedsIntoRandomSlots(int*)` | A | argumen slot/ms_pedsLoaded diseed + SetModelIsDeletable/RequestModel |
| 0x39BFF0 | CStreaming | `CStreaming::RemoveDodgyPedsFromRandomSlots()` | A | argumen slot/ms_pedsLoaded diseed + SetModelIsDeletable/RequestModel |
| 0x39C13C | CStreaming | `CStreaming::CarIsCandateForRemoval(int)` | A | m_numRefs modelinfo + flags/status F1; murni query |
| 0x4F7258 | CRenderer | `CRenderer::ScanSectorList_ListModels(int, int)` | A | F2 sector/repeat + gpEntityList per sisi + currArea/scanCode; PC_Scratch snapshot per sisi |
| 0x4F752C | CRenderer | `CRenderer::ScanSectorList_ListModelsVisible(int, int)` | A | F2 sector/repeat + gpEntityList per sisi + currArea/scanCode; PC_Scratch snapshot per sisi |
| 0x511DC8 | CWorld | `CWorld::FindUnsuspectingTargetCar(CVector, CVector)` | A | pool vehicle palsu stride 0xC68; field +0x738/+0x610/status/matrix/pos diseed |
| 0x6C0C54 | (no class) | `void SwapEndianness<LightAttrFileStructure>(LightAttrFileStructure*)` | A | bare ret; buffer tak berubah |
| 0x6C0C58 | (no class) | `void SwapEndianness<OldLightAttrFileStructure>(OldLightAttrFileStructure*)` | A | bare ret; buffer tak berubah |
| 0x6C0C5C | (no class) | `void SwapEndianness<ParticleAttrFileStructure>(ParticleAttrFileStructure*)` | A | bare ret; buffer tak berubah |
| 0x6C0C60 | (no class) | `void SwapEndianness<RoadsignAttrFileStructure>(RoadsignAttrFileStructure*)` | A | bare ret; buffer tak berubah |
| 0x6C0C64 | (no class) | `void SwapEndianness<PedQueueAttrFileStructure>(PedQueueAttrFileStructure*)` | A | bare ret; buffer tak berubah |
| 0x6C0CE4 | (no class) | `RpGeometry2dEffectConstructor(void*, int, int)` | A | g2dEffectPluginOffset diseed sama; slot plugin di-null-kan, return geometry |
| 0x6C0CF8 | (no class) | `RpGeometry2dEffectDestructor(void*, int, int)` | B | block CMemoryMgr + roadsign atomic/frame destroy + light texture destroy; count 0 aman |
| 0x6C0E04 | (no class) | `RpGeometry2dEffectCopy(void*, void const*, int, int)` | A | g2dEffectPluginOffset diseed sama; slot plugin di-null-kan, return geometry |
| 0x6C0E18 | (no class) | `RpGeometry2dEffectStreamRead(RwStream*, int, void*, int, int)` | B | RwStream memori sintetis per tipe bisa; tipe light -> CTxdStore particle+RwTextureRead; static particleTxdSlot per sisi |
| 0x6C1348 | (no class) | `RpGeometry2dEffectStreamWrite(RwStream*, int, void const*, int, int)` | A | return stream / -1, tanpa I/O |
| 0x6C134C | (no class) | `RpGeometry2dEffectStreamGetSize(void const*, int, int)` | A | return stream / -1, tanpa I/O |
| 0x6C7904 | CEntity | `CEntity::ProcessLightsForEntity()` | B | clock/weather/timecycle/modelinfo 2d-effect+registry corona/pointlight+rand; tanpa effect aman, jalur corona penuh butuh registry diseed |
| 0x6C896C | (no class) | `SetCustomCarPlateCB(RpAtomic*, void*)` | B | RpGeometryForAllMaterials transitive RW; geometry tanpa material saja aman |
| 0x6C89E4 | (no class) | `SetCustomCarPlateAfterUpgradeCB(RpAtomic*, void*)` | B | RpGeometryForAllMaterials transitive RW; geometry tanpa material saja aman |
| 0x6C8ECC | (no class) | `SetCarPlateMatCB(RpMaterial*, void*)` | B | carplate -> CreatePlateTexture (raster/texture RW); carpback/null/lain bisa diseed |
| 0x6C8FBC | (no class) | `SetCarPlateMatAfterUpgradeCB(RpMaterial*, void*)` | B | carplate -> ReplaceOldMaterialWithNewMaterial; carpback/null/lain bisa diseed |
| 0x6C95C8 | (no class) | `SetTextureMatCB(RpMaterial*, void*)` | A | material/texture palsu; SetTexture transitive refcount diseed; alpha=byte data |
| 0x6C9620 | (no class) | `SetMaterialAlphaCB(RpMaterial*, void*)` | A | material/texture palsu; SetTexture transitive refcount diseed; alpha=byte data |
| 0x6C9C88 | CDraw | `CDraw::SetFOV(float, bool)` | A | static aspect/FOV diseed; OS_ScreenGetWidth/Height eksternal bersama (tak direversed), layar sama |
| 0x6C9CC8 | CDraw | `CDraw::CalculateAspectRatio()` | A | static aspect/FOV diseed; OS_ScreenGetWidth/Height eksternal bersama (tak direversed), layar sama |
| 0x6CA988 | CEntity | `CEntity::RemoveEscalatorsForEntity()` | B | aArray escalator+step entity: CWorld::Remove (sector) + virtual deleting dtor; tanpa match aman |
| 0x6CB988 | (no class) | `ReadMetFile(char*, int)` | B | file .met via CFileMgr root + JMet/JPN global; file sintetis di app dir, resolusi path BELUM TERBUKTI |
| 0x6D27B8 | CGridRef | `CGridRef::Init()` | B | file DATA\GRIDREF.DAT via CFileMgr root + RwEngineInstance+0x230 uppercase; resolusi OS_FileOpen di APK tes BELUM TERBUKTI |
| 0x6D2D80 | (no class) | `CalcScreenCoors(CVector const&, CVector*, float*, float*)` | A | F3 kamera+RsGlobal+CDraw::ms_fFOV; termasuk z<=1 dan alias pScaleX==pScaleY |
| 0x6D2E70 | (no class) | `CalcScreenCoors(CVector const&, CVector*)` | A | F3 kamera+RsGlobal+CDraw::ms_fFOV; termasuk z<=1 dan alias pScaleX==pScaleY |
| 0x6D3290 | COcclusion | `COcclusion::ProcessBeforeRendering()` | B | list far/near+interior+kamera+ProcessOneOccluder transitive+cull hides-behind; list kosong trivial |
| 0x6D37FC | COccluder | `COccluder::ProcessOneOccluder(CActiveOccluder*)` | A | F3 kamera (viewMatrix/m_pMat) + RsGlobal + gOccluderCoors* diseed; flat+box; LinesUsed 0..5 |
| 0x6D4658 | COccluder | `COccluder::ProcessLineSegment(int, int, CActiveOccluder*)` | A | F3 kamera (viewMatrix/m_pMat) + RsGlobal + gOccluderCoors* diseed; flat+box; LinesUsed 0..5 |
| 0x6D4B80 | CEntity | `CEntity::IsEntityOccluded()` | A | F3 + aActiveOccluders/NumActive + colModel sphere/box + bound centre; entity palsu |
| 0x6DB66C | (no class) | `ShCamStdClumpRenderVehicleCB(RpAtomic*, void*)` | B | AtomicDefaultRenderCallBack = render GL/RW; swap callback teramati tapi panggilan render tak aman tanpa engine/scene |
| 0x6DB6B0 | (no class) | `ShCamStdClumpRenderCB(RpAtomic*, void*)` | B | AtomicDefaultRenderCallBack = render GL/RW; swap callback teramati tapi panggilan render tak aman tanpa engine/scene |
| 0x6DBE74 | (no class) | `Im2DRenderQuad(float, float, float, float, float, float, float)` | B | RwIm2DRenderPrimitive GL; vertex di stack tak teramati, hanya return 1 |
| 0x6E72D8 | (no class) | `MarkerAtomicCB(RpAtomic*, void*)` | A | tulis *data=atomic, return atomic |
| 0x6E7930 | (no class) | `RemoveRefsCB(RpAtomic*, void*)` | A | atomic palsu dgn lane modelinfo GetModelInfo + m_numRefs; RemoveRef teramati |
| 0x6E7958 | (no class) | `RemoveRefsForAtomic(RpClump*)` | B | RpClumpForAllAtomics transitive; clump tanpa atomic saja aman |
| 0x6F05A8 | CAutomobile | `CAutomobile::FireTruckControl(CFire*)` | B | non-player status4+fire+timer+WaterCannons registry bisa; player butuh pad/kamera mode/GetCarGun* |
| 0x6F31F0 | CWorldScan | `CWorldScan::ScanWorld(RwV2d*, int, void (*)(int, int))` | A | geometri murni + callback recorder adapter; salinan points per sisi; total extra <=4, titik distinct <=5 |
| 0x6F3A60 | CWorldScan | `CWorldScan::SetExtraRectangleToScan(float, float, float, float)` | A | geometri murni + callback recorder adapter; salinan points per sisi; total extra <=4, titik distinct <=5 |
