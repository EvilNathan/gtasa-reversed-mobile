# 06 — ENTITY-BREAK-PROC: BreakObject_c / BreakManager_c / ProcSurfaceInfo_c / ProcObjectMan_c

Worker 6/10 slice SAVELOAD+ENTITY/COLLISION/WEAPONS/AI. Proposal saja —
tidak ada file bersama disentuh, tidak commit/push, tidak perangkat.
Draft adapter: `06-entity-break-proc.cpp` di folder ini (belum masuk
`device-test/native/tests/`, belum di-build ke APK, belum jalan di perangkat).

## Ringkasan jumlah

Ledger (`ledger/functions-arm64.csv`, dicek saat penulisan: verified
9.510/18.265): kelompok ini **45 baris, semuanya `reversed`,
subsystem `Entity/Physics`**, = **37 fungsi unik** (8 baris alias
C1/C2 + D1/D2 untuk 4 ctor + 4 dtor).

| Kelas | Baris | Unik | Bisa A/B penuh | Parsial | Tidak-bisa (level fungsi) |
|---|---|---|---|---|---|
| BreakObject_c | 13 | 11 | 9 unik / 11 baris | 2 | 0 |
| BreakManager_c | 11 | 9 | 7 unik / 9 baris | 2 | 0 |
| ProcSurfaceInfo_c | 9 | 7 | 3 unik / 5 baris | 4 | 0 |
| ProcObjectMan_c | 12 | 10 | 5 unik / 7 baris | 5 | 0 |
| **Total** | **45** | **37** | **24 unik / 32 baris** | **13** | **0** |

"Tidak-bisa" tidak ada di level fungsi karena setiap fungsi punya jalur
guard/gagal yang aman diuji; tapi **jalur sukses** beberapa fungsi
parsial memang tidak bisa diisolasi (daftar di bawah) — fungsi parsial
**tidak boleh** naik `verified` hanya dari guard-nya, kecuali integrator
memutuskan cakupan guard itu cukup (keputusan integrator, bukan worker).

Sumber analisis: `source/game/Objects/ProcObjects.h/.cpp` (satu-satunya
TU reversed untuk keempat kelas; DWARF aslinya `Objects/BreakObject.cpp`
+ `Objects/ProcObjects.cpp`), pola adapter `device-test/native/tests/`
(`test_entity.cpp` buffer ABI mentah, `test_wave10–13.cpp` snapshot
global + fake pool, seeding `srand` sama di kedua sisi di
`test_events.cpp`/`test_audio_util.cpp`).

## Fakta kunci yang menentukan desain adapter

1. **Layout (TERAMATI, VALIDATE_* di header):** `BreakObject_c` 0x28,
   `BreakGroup_t` 0x80 (mat 0x00, vel 0x40, atRest 0x4C, numTris 0x4E,
   tris 0x50, texture 0x58, restAxisId 0x60, restHeight 0x64,
   spinSpeed 0x68, spinAxis 0x6C, timer 0x78), `BreakTri_t` 0x48,
   `BreakInfo_t` 0x60, `BreakManager_c` 0xA00 (64×0x28),
   `ProcSurfaceInfo_c` 0x58 (entityList 0x40), `ProcObjectMan_c` 0x7C20
   (numAllocatedMatrices 0x0, numProcSurfaceInfos 0x4, infos[128] 0x8,
   entityItems[512] 0x2C08, entityPool 0x7C08), `EntityItem_c` 0x28,
   `CPlantLocTri` 0x60, `List_c` 0x18, `ListItem_c` 0x10.
2. **Dependensi sudah verified** (ledger): `List_c`/`ListItem_c` semua
   metode, `RwV3dNormalize/Length/TransformVector(s)/TransformPoints`,
   `RwMatrixRotate`, `RwTextureDestroy`, `RwRenderStateSet`,
   `RwFrameGetLTM`, `CModelInfo::GetModelInfo(const char*, int*)`,
   `SurfaceInfos_c::GetSurfaceIdFromName/IsWater`,
   `CPostEffects::IsVisionFXActive`, `Fx_c::AddSparks`,
   `FxSystem_c::AddParticle`, `CFileMgr::OpenFile/ChangeDir/SetDir`.
   Masih `reversed`: `RenderBegin/RenderAddTri`,
   `CWorld::ProcessVerticalLine`, `CFileLoader::LoadLine(uint64)`,
   `SurfaceInfos_c::Init/LoadSurfaceInfos/LoadAdhesiveLimits`.
3. **Global bersama vs salinan rev (INFERENSI dari `build_apk.sh`):**
   hanya simbol *terdefinisi* di kode reversed yang di-prefix `rev_`;
   simbol tak-terdefinisi di TU reversed terikat ke definisi asli
   libGTASA (DT_NEEDED stub). Akibatnya:
   - `g_procObjMan` (0xC36618) dan `g_breakMan` (0xC31CF0) **tidak
     terdefinisi** di `source/` (hanya `extern`/Storage) → kedua sisi
     memakai **global asli yang sama**. Adapter wajib snapshot/restore
     field yang disentuh (`g_procObjMan.m_entityPool` 0x7C08..0x7C20,
     `m_numAllocatedMatrices` 0x0) dan jalan sekuensial, pola sama
     seperti snapshot global wave10–13. `this` untuk metode
     ProcObjectMan_c sendiri tetap buffer lokal — yang bersama hanya
     rujukan `g_procObjMan` di dalam `ProcSurfaceInfo_c::Exit/AddObject`
     dan `ProcessTriangleRemoved`.
   - `g_fx`, `TheCamera`, `g_surfaceInfos`,
     `CModelInfo::ms_modelInfoPtrs`, `CPools::ms_pBuildingPool/
     ms_pObjectPool`, `CObject::nNoTempObjects`, `CGame::currArea`:
     sama, bersama (tak terdefinisi di TU ini; sebagian mungkin
     terdefinisi di TU reversed lain — **BELUM TERBUKTI** per simbol,
     integrator cek `rev_<sym>` ada/tidak sebelum mengandalkan).
   - `g_BreakablePlugin` **terdefinisi** di
     `source/game/Objects/BreakObjectFree.cpp:39` dan
     `AmbientLightColourForFrame` di `source/game/Renderer/Lights.cpp:67`
     → sisi rev punya salinan `rev_` sendiri (default 0). Adapter yang
     menyentuhnya (`SetBreakInfo`, `BreakObject_c::Init`) wajib menyetel
     **kedua** slot (`c.orig<...>` dan `c.rev<...>`) ke nilai sama.
4. **`rand()`**: kedua sisi berbagi libc yang sama → `srand(seed)` yang
   sama sebelum tiap sisi membuat urutan identik (pola terbukti di
   test_events). Fungsi pemakai rand: `SetGroupData`, `SetBreakInfo`
   (timer), `DoCollisionResponse`, `AddObject`, `AddObjects`
   (non-grid: `srand(seedDariTri)` sendiri + restore `srand(rand())` —
   perhatikan quirk restore-nya mengonsumsi satu rand).
5. **Heap per sisi**: `SetBreakInfo`/`Exit`/`Update(allDone)` mengalokasi
   dan membebaskan `m_groups`/`m_tris` (`new[]`/`delete[]`). Pointer
   tidak bisa dibandingkan mentah dan tidak boleh dibagi antar sisi
   (double-free). Alokasi terpisah per sisi, bandingkan isi ternormalisasi
   (offset/indeks), bebaskan sisa lewat `Exit` sisi masing-masing.
   Byte yang tidak ditulis asli (alpha `m_col[].alpha`, field grup di
   luar yang diisi `SetBreakInfo`) adalah sampah heap → mask saat
   membandingkan, jangan tuntut sama.
6. **FX/render/world tidak aman diisolasi**: `g_fx.m_dustSystem`
   (g_fx+0x48) dan `g_fx.AddSparks` butuh sistem FX terinisialisasi;
   `RenderBegin/AddTri/End` butuh RW raster/render state hidup;
   `CWorld::ProcessVerticalLine/Add/Remove` butuh sektor world;
   spawn `CBuilding/CObject` butuh pool + model info + RwObject.
   Semua jalur itu dihindari dengan konfigurasi guard (di bawah),
   bukan dipalsukan.

## Klasifikasi per fungsi

### Bisa A/B penuh (24 unik / 32 baris) — draft di .cpp

BreakObject_c:
- `BreakObject_c()` C1/C2 0x539844, `~BreakObject_c()` D1/D2 0x539850 —
  buffer 0x28 di-prefill pola; hanya m_smashed/m_active/m_groups ditulis
  (quirk: sisanya tak tersentuh — justru itu yang dibandingkan).
- `CalcGroupCenter(BreakGroup_t*)` 0x539854 — grup+tris buffer lokal;
  kasus 0 tri (sentinel → pusat 0), 1..N tri acak, NaN (cabang sumbu
  pertama). Satu-satunya panggilan keluar `RwV3dTransformVector`
  (verified). Bandingkan grup+tris utuh (float toleransi framework).
- `SetGroupData(RwMatrixTag*, RwV3d*, float)` 0x539B24 — m_groups
  array buffer lokal; velocity null/non-null × velScale 0/non-0;
  `srand` sama. `RwV3dNormalize` verified; sumbu spin nol persis
  (rand tak bisa dipaksa) dilewati.
- `SetBreakInfo(BreakInfo_t*, int)` 0x539D5C — BreakInfo sintetis
  (verts/texCoords/preLitCols/vtxIndices/groupId/pTexture/matCols
  buffer lokal, tekstur palsu dengan refCount di +0x64), type 1 dan
  non-1, grup kosong (count 0 → `new BreakTri_t[0]`), `srand` sama.
  Setel `AmbientLightColourForFrame` kedua slot. Risiko: static
  `lastNonFXAmb*` di dalam fungsi (salinan orig vs rev terpisah) +
  `IsVisionFXActive()` membaca state CPostEffects bersama — selama
  vision FX tidak aktif (default proses tes, BELUM TERBUKTI) kedua sisi
  menulis static-nya dari ambient yang sama; urutan kasus jangan
  mengaktifkan vision FX di tengah. Bandingkan per grup: numTris,
  timer, texture (indeks), tris (verts/texCoords/col RGB; alpha
  di-mask), refCount tekstur.
- `Exit()` 0x53A66C — m_groups=nullptr; dan heap asli per sisi dengan
  m_pTexture=nullptr (jalur `RwTextureDestroy` tekstur asli = parsial,
  lihat bawah). Periksa m_active=0, m_groups/m_numGroups **tidak**
  dibersihkan (quirk).
- `DoCollision(BreakGroup_t*, float)` 0x53AA70 — di atas tanah (no-op)
  dan di bawah tanah dengan m_smashed=1, m_produceSparks=0 (FX mati).
- `DoCollisionResponse(BreakGroup_t*, float, RwV3d*, float)` 0x53A700 —
  konfigurasi yang sama (smashed=1 → tanpa debu; sparks=0); speed
  di atas/di bawah 0.05 (atRest + timer rand), normal acak ternormalisasi,
  `srand` sama. Cabang debu (m_smashed=0) dan sparks
  (m_produceSparks=1): parsial, butuh g_fx hidup.
- `Update(float)` 0x53AA94 — grup buffer lokal, timer besar (tidak
  allDone): campuran atRest/bergerak, m_age ≤4 (spin) dan >4
  (penyelarasan sumbu istirahat, restAxisId 0/1/2, sudut ≤0.01 dan
  >0.01), tabrakan tanah di tengah update (FX mati seperti di atas).
  Kasus allDone terpisah dengan heap per sisi (timer habis → Exit
  membebaskan) + kasus m_numGroups=0 (tetap Exit+deaktif, quirk;
  m_groups=nullptr agar aman). restAxisId di luar 0..2 pada m_age>4
  deref null di asli — jangan diuji (crash tercatat, bukan bukti).

BreakManager_c (buffer 0xA00):
- `BreakManager_c()` C1/C2 0x53AFB0, `~BreakManager_c()` D1/D2
  0x53AFCC, `Init()` 0x53AFD0 (return 1), `Exit()` 0x53AFD8 (kosong).
- `GetFirstFreeSlot()` 0x53B0FC — pola m_active acak, semua aktif
  (nullptr), slot 0/63; bandingkan offset return.
- `Update(float)` 0x53AFDC — semua nonaktif; sebagian aktif dengan grup
  buffer lokal (delegasi BreakObject_c::Update, FX mati).
- `ResetAll()` 0x53B120 — slot aktif dengan m_groups=nullptr / heap per
  sisi tanpa tekstur; slot nonaktif tak tersentuh.

ProcSurfaceInfo_c (buffer 0x58):
- `ProcSurfaceInfo_c()` C1/C2 0x53F718, `~ProcSurfaceInfo_c()` D1/D2
  0x53F720 — hanya m_entityList (0x40) yang di-ctor/dtor (List_c
  verified); prefill pola, bandingkan utuh.
- `IsPtInTriangle2D(float,float,CVector×4,float*)` 0x53FE8C — murni;
  dalam/luar/tepi (sign ≤0 = dalam), v4.z kecil/negatif (outZ meledak
  tapi deterministik), NaN. outZ hanya ditulis bila dalam — prefill
  sentinel untuk membuktikan tidak ditulis bila luar. Quirk suku
  `-v4.y*y` ikut teruji apa adanya.

ProcObjectMan_c (buffer 0x7C20 — alokasi statis/heap di adapter,
bukan stack):
- `ProcObjectMan_c()` C1/C2 0x540360, `~ProcObjectMan_c()` D1/D2
  0x5403C8 — prefill pola, bandingkan utuh. **Catatan terbuka:**
  header reversed mengasumsikan infos[128]+items[512], tetapi catatan
  global-ctor di `L04GlobalCtors.cpp` menyebut loop 80 info / 800 item
  untuk ctor ter-inline di `_GLOBAL__sub_I_ProcObjects.cpp` — dua
  pembacaan ini tidak konsisten (800×0x28 melewati offset pool
  0x7C08). Adapter ctor inilah yang akan memutuskan di perangkat;
  jangan asumsikan salah satu sebelum hasil A/B.
- `Update()` 0x54077C — kosong.
- `GetEntityFromPool()` 0x53FE80, `ReturnEntityToPool(EntityItem_c*)`
  0x53F8C8 — `this` buffer lokal dengan m_entityPool dibangun manual
  (head/tail/numItems + item per sisi), termasuk pool kosong
  (nullptr). Bandingkan list ternormalisasi indeks. Ini menguji
  delegasi `List_c::RemoveHead/AddItem` (verified) lewat kelas ini.

### Parsial (13 unik / 13 baris) — guard/state saja di draft, jalur sukses tidak

- `BreakObject_c::Init(CObject*, RwV3d*, float, int)` 0x53A438 —
  guard penuh: m_pRwObject=nullptr, type byte ≠1, plugin info=nullptr
  (butuh `g_BreakablePlugin` kedua slot disetel ke offset aman di
  buffer plugin palsu) → return 0 tanpa menyentuh apa pun. Sukses:
  butuh clump asli + breakable plugin + `CModelInfo::ms_modelInfoPtrs`
  + `CWorld::ProcessVerticalLine` (world/sektor) → tidak-bisa isolasi.
- `BreakObject_c::Render(bool8)` 0x53ADC0 — guard: m_drawLast≠argumen,
  m_numGroups<1 → return. Sukses: RenderBegin/AddTri/End + raster RW
  hidup → tidak-bisa.
- `BreakManager_c::Render(bool8)` 0x53B028 — semua slot nonaktif hanya
  menyisakan 5× `RwRenderStateSet` (verified sebagai fungsi, tapi
  apakah aman tanpa RwEngine terinisialisasi: BELUM TERBUKTI — draft
  menyertakannya sebagai kasus terpisah berlabel risiko; crash di
  child tercatat framework, bukan bukti perilaku). Slot aktif →
  Render di atas.
- `BreakManager_c::Add(CObject*, RwV3d*, float, int)` 0x53B0B0 —
  semua slot aktif → 0; slot bebas + objek tanpa clump → Init gagal
  → 0. Sukses = Init sukses di atas.
- `ProcSurfaceInfo_c::Init(char*, char*, …)` 0x53F728 — jalur model
  tak dikenal: return 0, m_surfaceId+m_modelIndex tetap ditulis
  (quirk), sisanya tak tersentuh. `GetSurfaceIdFromName` verified dan
  tabel namanya statis (INFERENSI dari header SurfaceInfos.h: 179 nama
  urutan tabel) → id permukaan bisa diuji tanpa file. Jalur sukses
  butuh `CModelInfo::GetModelInfo` menemukan model → tabel model info
  terisi (lihat kebutuhan state). Apakah GetModelInfo aman dengan
  tabel kosong di proses tes: BELUM TERBUKTI (adapter verified-nya
  pernah jalan, konteks state-nya tidak dicek di sini).
- `ProcSurfaceInfo_c::Exit()` 0x53F838 — list kosong: no-op penuh.
  Non-kosong: item dikembalikan ke pool **global** `g_procObjMan`
  (snapshot/restore wajib) dan entitas dihancurkan
  (DeleteRwObject vtable + CWorld::Remove + deleting dtor) → butuh
  entitas asli di world; entitas palsu dengan vtable asli adalah
  wilayah integrator (pola fake entity wave13), bukan draft ini.
- `ProcSurfaceInfo_c::AddObject(CVector, CVector, uint8)` 0x53F8D4 —
  guard: pool global kosong → nullptr; m_alignObj && normal.z<0.95 &&
  m_numAllocatedMatrices≥200 → nullptr + item **hilang** (quirk,
  snapshot pool global + counter); jalur objek dengan
  `CObject::nNoTempObjects>149` → nullptr + item hilang (butuh
  ms_modelInfoPtrs[m_modelIndex] menunjuk model info palsu dengan
  m_dynamicIndex≠-1 dan slot nNoTempObjects bersama disetel —
  BELUM TERBUKTI simbolnya bersama/salinan). Sukses: spawn
  CBuilding/CObject asli, pool, CreateRwObject, CWorld::Add →
  tidak-bisa isolasi.
- `ProcSurfaceInfo_c::AddObjects(CPlantLocTri*)` 0x53FF24 — guard:
  kamera lebih dekat dari sqrt(m_minDistSq) ke pusat tri → 0 (setel
  TheCamera bersama: matrix ptr +0x18 = nullptr, posisi +0x08;
  snapshot/restore 0x00..0x20); grid dengan spacing besar sehingga
  tak ada titik di dalam tri → 0; non-grid expected≤0 → 0 (perhatikan
  srand/restore rand tetap jalan). Spawn nyata = AddObject sukses.
- `ProcObjectMan_c::Init()` 0x540438 — separuh: pool diisi 512 item
  (pool **tidak** dibersihkan dulu — quirk; mulai dari pool kosong
  ternormalisasi), m_numProcSurfaceInfos=0, m_numAllocatedMatrices=0;
  tetapi ia memanggil LoadDataFile → hasil akhir tergantung file
  (di bawah). Tanpa file yang bisa dibuka, perilaku
  `CFileLoader::LoadLine(handle gagal)` BELUM TERBUKTI — jangan uji
  Init sebelum state file jelas.
- `ProcObjectMan_c::LoadDataFile()` 0x54049C — hanya dengan state file
  (di bawah). Bandingkan m_numProcSurfaceInfos + isi infos[0..n)
  (termasuk quirk: count naik walau model tak dikenal, tanpa cap 128
  → file uji harus ≤128 baris data; sscanf gagal = buffer tak
  terinisialisasi, jangan beri baris pendek).
- `ProcObjectMan_c::Exit()` 0x5406AC — m_numProcSurfaceInfos=0:
  hanya `m_entityPool.RemoveAll()` (penuh untuk cakupan itu).
  Info non-kosong → ProcSurfaceInfo_c::Exit non-kosong di atas.
- `ProcObjectMan_c::ProcessTriangleAdded(CPlantLocTri*)` 0x540780 —
  tak ada surface cocok → 0; cocok tapi kamera dekat → 0 (quirk return
  bool8 terpotong hanya teruji bila spawn >255, tidak di sini).
- `ProcObjectMan_c::ProcessTriangleRemoved(CPlantLocTri*)` 0x540808 —
  tak ada surface cocok / list kosong / tak ada item pLocTri==tri →
  no-op (item per sisi, pData tak disentuh pada jalur ini). Item cocok
  → hancurkan entitas + pool global → tidak-bisa isolasi.

### Jalur sukses yang tidak-bisa diisolasi (tetap `reversed`)

Spawn prosedural nyata (AddObject/AddObjects/ProcessTriangleAdded
sukses), penghancuran entitas nyata (ProcSurfaceInfo_c::Exit /
ProcessTriangleRemoved dengan item), Init breakable sukses
(clump+plugin+world), Render breakable nyata, cabang debu/sparks
DoCollisionResponse. Semuanya butuh game state hidup (world, pool,
RW, FX) yang tidak direproduksi adapter isolasi — sesuai level bukti
README device-test ("Untested: needs game/render/audio state").

## Kebutuhan state / data

Untuk 24 fungsi penuh + guard parsial di draft: **tidak ada file data**.
Yang dibutuhkan hanya penyetelan slot global di proses tes (snapshot/
restore): `AmbientLightColourForFrame` (orig+rev), `g_BreakablePlugin`
(orig+rev, guard Init), `g_procObjMan.m_entityPool` +
`m_numAllocatedMatrices` (guard AddObject), `TheCamera` +0x08/+0x18
(guard AddObjects/ProcessTriangleAdded).

Untuk menaikkan parsial jadi lebih dalam (integrator, di luar draft):

1. **`data\procobj.dat`** dari cache GTASA (salin subset ke external
   files dir aplikasi tes, cache read-only — aturan README device-test;
   jangan commit aset). Dipakai `LoadDataFile`/`ProcObjectMan_c::Init`.
   Format per baris (dari sscanf reversed, TERAMATI):
   `surfaceName modelName spacing minDist minRotDeg maxRotDeg minScale
   maxScale minScaleZ maxScaleZ zOffMin zOffMax alignObj useGrid`,
   baris `#`/kosong dilewati. File asli menentukan jumlah baris —
   bila >128 baris data, quirk tanpa-cap menabrak entityItems;
   hitung dulu sebelum menjalankan di buffer 0x7C20 (di global asli
   pun itu perilaku aslinya, tapi adapter `this` lokal akan menulis
   melewati buffer). CFileMgr harus diarahkan ke folder salinan
   (`CFileMgr::SetDir/ChangeDir` verified; `CFileMgr::Initialise`
   masih reversed) dan pemisah path `data\procobj.dat` harus resolve
   di Android (BELUM TERBUKTI di konteks tes).
2. **`data\surface.dat`** (+ surface audio/adhesive) hanya bila
   integrator ingin `g_surfaceInfos` terisi penuh lewat
   `SurfaceInfos_c::Init/LoadSurfaceInfos` (masih reversed) — untuk
   `GetSurfaceIdFromName` dan `IsWater` pada id yang dikenal, tabel
   nama statis + array m_surfaceInfos yang belum dimuat mungkin cukup
   untuk A/B (kedua sisi membaca tabel bersama yang sama), tapi nilai
   IsWater-nya lalu bukan nilai game sebenarnya. Labeli apa adanya.
3. **Tabel model info terisi** untuk jalur sukses
   `ProcSurfaceInfo_c::Init`/`LoadDataFile` (model dikenal) dan guard
   nNoTempObjects AddObject: `CModelInfo::ms_modelInfoPtrs` +
   accelerator GetModelInfo. Mengisinya seperti game (IDE/IPL) di luar
   cakupan; alternatif integrator: tanam model info palsu di slot
   ms_modelInfoPtrs dan uji apakah GetModelInfo menemukannya
   (mekanisme pencarian BELUM TERBUKTI di sini).
4. Tidak relevan untuk kelompok ini: save game, surface.dat untuk
   BreakObject (tidak dibaca), procobj.dat untuk BreakManager.

## Urutan integrasi yang disarankan

1. Kasus penuh murni dulu (ctor/dtor, CalcGroupCenter,
   IsPtInTriangle2D, GetFirstFreeSlot, pool Get/Return, Update kosong,
   Init/Exit BreakManager) — tanpa global, tanpa rand.
2. Kasus rand + heap (SetGroupData, SetBreakInfo, DoCollision*,
   BreakObject::Update/Exit, BreakManager::Update/ResetAll).
3. Guard parsial dengan snapshot global (Init/Render/Add break,
   ProcSurface Init gagal, AddObject/AddObjects guard,
   ProcessTriangleAdded/Removed no-op, ProcObjectMan::Exit kosong).
4. LoadDataFile/ProcObjectMan::Init hanya sesudah state file (1) siap.
   Fungsi parsial tetap `reversed` sampai integrator memutuskan
   cakupan guard cukup atau jalur sukses teruji dengan cara lain.

## Risiko / BELUM TERBUKTI

- Konsistensi ctor ProcObjectMan_c 128/512 vs catatan global-ctor
  80/800 (di atas) — hasil A/B ctor yang memutuskan.
- Simbol global mana yang bersama vs salinan `rev_` per simbol
  (INFERENSI dari build script; cek daftar simbol libdtrev saat build).
- Keamanan `RwRenderStateSet` dan `CModelInfo::GetModelInfo` dengan
  state kosong di proses tes.
- `IsVisionFXActive()` default tidak aktif di proses tes.
- Draft .cpp hanya dicek sintaks di host; belum di-build arm64,
  belum jalan di perangkat, tidak ada klaim verified.
