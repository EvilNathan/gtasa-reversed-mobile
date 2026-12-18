# 09 — COLLISION-STORE: CColStore / CCollisionData / CColAccel

Worker 9/10 slice SAVELOAD+ENTITY/COLLISION/WEAPONS/AI. Proposal saja —
tidak ada file bersama disentuh, tidak commit/push, tidak perangkat/ADB,
kode reversed tidak diubah. Draft adapter: `09-collision-store.cpp` di
folder ini (belum masuk `device-test/native/tests/`, belum di-build ke
APK, belum jalan di perangkat; lolos `g++ -std=c++17 -fsyntax-only
-Wall -Wextra` di host saja).

## Ringkasan jumlah

Ledger (`ledger/functions-arm64.csv`, dicek saat penulisan; verified
9.510/18.265 per tugas): subsystem `Collision` belum-verified ada 95
baris; kelompok ini **45 baris, semuanya `reversed`** =
**44 fungsi unik** (1 alias: `CCollisionData` C1/C2 di alamat sama).

| Kelas | Baris | Unik | Bisa A/B penuh | Parsial | Tidak-bisa (level fungsi) |
|---|---|---|---|---|---|
| CCollisionData | 12 | 11 | 12 baris / 11 unik | 0 | 0 |
| CColStore | 22 | 22 | 16 | 6 | 0 |
| CColAccel | 11 | 11 | 9 | 2 | 0 |
| **Total** | **45** | **44** | **37 baris / 36 unik** | **8** | **0** |

"Tidak-bisa" tidak ada di level fungsi karena setiap fungsi punya jalur
aman yang bisa diisolasi; tapi **jalur penuh** 8 fungsi parsial tidak
bisa diisolasi (file .col/CINFO.BIN nyata, player ped/vehicle, CD
streaming) — fungsi parsial **tidak boleh** naik `verified` hanya dari
guard-nya, kecuali integrator memutuskan cakupan itu cukup (keputusan
integrator, bukan worker). Draft .cpp meng-claim 44/45 mangled dalam 9
case; yang sengaja absen hanya `CColStore::LoadCol(int, const char*)`
(alasan di bawah). Case guard parsial dipisah (`colstore_parsial_guards`,
7 simbol) supaya lolosnya tidak ikut menaikkan simbol parsial bila
integrator memilih membuang/menandai case itu.

Sumber analisis: `source/game/Collision/{ColModel,ColStore,ColAccel}.{h,cpp}`,
dependensi `Collision.cpp` (cache triangle-plane), `Core/QuadTree.cpp`,
`Core/Streaming.cpp`, `Core/FileLoader.cpp`, `Core/FileMgr.cpp`,
`ModelInfo/BaseModelInfo.cpp`; pola adapter
`device-test/native/tests/test_collision.cpp` (buffer ABI mentah,
sentinel, mangled verbatim), `test_events.cpp` (fake pool + seeding
global dua sisi), `test_platform_world.cpp` (peringatan seeding rev).

## Fakta kunci yang menentukan desain adapter

1. **Layout (TERAMATI, VALIDATE_* di header):** `CCollisionData` 0x58
   (counts 0x00–0x06, flag byte 0x07, sphere 0x08, box 0x10, line/disk
   0x18, triVerts 0x20, tris 0x28, planes 0x30, shadTriCount 0x38,
   shadVertCount 0x3C, shadVerts 0x40, shadTris 0x48, modelSec 0x50);
   `CColTriangle` 0x10, `CColTrianglePlane` 0x14, elemen sphere 0x14 /
   box 0x1C / line 0x20 / disk 0x24; `ColDef` 0x2C (bb 0x00, name
   0x10[18], first/last/ref 0x22/0x24/0x26, loaded/required/
   inMemoryAlways/interior 0x28–0x2B); `IplDef` 0x34;
   `CColAccelItem` 0x30, `CIplAccelItem` 0x14, `CColDefAccelItem`
   0x18; `CColModel` 0x38 (level 0x28, flag byte 0x29, data 0x30);
   pool generik {storage 0x00, flags 0x08, size 0x10, firstFree 0x14,
   owns 0x18}, flag bit7 = bebas, 7 bit bawah = generasi.
2. **Global rev terpisah (INFERENSI dari `build_apk.sh`, pola yang sama
   didokumentasikan `test_platform_world.cpp`):** simbol yang
   *terdefinisi* di arsip reversed di-rename `rev_*` beserta
   referensinya, jadi kode rev membaca global `rev_*` dan memanggil
   callee `rev_*`; hanya eksternal yang belum pernah di-reverse yang
   terikat ke asli di kedua sisi. Akibatnya adapter wajib seeding
   **kedua sisi** untuk: `CColStore::ms_pColPool/ms_pQuadTree`,
   `CQuadTreeNode::ms_pQuadTreeNodePool`,
   `CPools::ms_pPtrNodeSingleLinkPool/ms_pColModelPool`,
   `CModelInfo::ms_modelInfoPtrs` (array objek — seeding entri),
   `CCollision::ms_colModelCache` (objek 0x68 — seeding byte di
   tempat), semua statik `CColAccel`, `CStreaming::ms_aInfoForModel`
   + list head/counter/`ms_disableStreaming`,
   `CStreamingInfo::ms_pArrayBase`, `CGame::currArea`,
   `CTheScripts::MissionCleanUp`, `TheCamera` (objek; LODDistMultiplier
   +0xF4), `CFileMgr::ms_dirName/fileDataArea`. Pointer hasil
   dibandingkan ternormalisasi (indeks slot/offset), tidak pernah mentah.
   **Bersama (tidak terdefinisi di `source/`)**: `bDontBuildPaths` —
   satu-satunya global bersama yang relevan; set/restore eksplisit.
   File-local `entityAreaCode/gCollisionPosn/gCheckCollisionPosn` di
   ColStore.cpp tidak bisa di-seed di sisi orig (simbol lokal) →
   hanya teramati lewat urutan panggilan.
3. **Init libdtrev di-neuter** (`tools/neuter_init.py`): nilai `.data`
   rev seperti `CColAccel::mp_cCacheName="CINFO.BIN"` dan
   `m_iCachingIPLSize=20000` **BELUM TERBUKTI** hidup di harness →
   draft men-seed keduanya eksplisit sebelum `startCache`.
4. **Alokasi**: `CMemoryMgr::Malloc/Free` rev = `malloc/free`
   (MemoryMgr.cpp), jadi array fixture `malloc` per sisi aman
   dibebaskan kedua library; alokasi hasil fungsi dibandingkan isinya,
   bukan alamatnya. Byte yang tidak ditulis asli (nama slot hasil
   `AddColSlot`/`Initialise` — nama tidak pernah disimpan, TERAMATI;
   spare slot plane; tail byte sphere +0x13 sesudah realloc di `Copy`;
   pad quad root +0x3C) adalah sampah heap → di-mask, bukan dituntut sama.
5. **Dependensi**: sudah `verified` di ledger:
   `CBaseModelInfo::SetColModel/DeleteCollisionModel`,
   `CFileMgr::OpenFile`, `CKeyGen::GetUppercaseKey`,
   `CCamera::GetScreenFadeStatus`. Masih `reversed` (ikut teruji
   tidak langsung, tidak ikut ter-claim): `CQuadTreeNode::*`,
   `CPtrNodeSingleLink::operator new/delete`, `CStreaming::RequestModel/
   RemoveModel/LoadAllRequestedModels`, `CFileLoader::LoadCollisionFile*`,
   `CMemoryMgr::Malloc/Free`, `CCollision::RemoveTrianglePlanes`,
   `CColModel` ctor/operator new, `FindPlayerPed/Vehicle`,
   `CFileMgr::OpenFileForWriting/Write/CloseFile`, `OS_FileRead`.
   Dummy `CBaseModelInfo` butuh vtable palsu: slot 5 `GetModelType`,
   slot 6 `GetTimeInfo` → nullptr (di-deref `SetColModel(owns=true)`).
6. **Streaming slot col**: model id = slot + 25000 (25001–25254),
   `CStreamingInfo` stride 0x14 (next 0x00, prev 0x02, flags 0x06,
   status 0x10; 0=not-loaded, 1=loaded, 2=requested). Sentinel list
   adalah 4 entri terakhir array 26316 (TERAMATI Init2). Dengan status
   di-seed 0/2, `RequestModel`/`RemoveModel` hanya memanipulasi
   list/counter — aman dan teramati. Status 1 (loaded) memicu
   `RemoveCol` rekursif / `DeleteRwObject`: dihindari.
7. **Tidak ada player di harness** adalah asumsi yang dipakai case lain
   (test_platform_world) tapi **BELUM TERBUKTI** untuk
   `FindPlayerPed(-1)` di kedua library → jalur `area==-1` dan
   vehicle look-ahead `LoadCollision` diklasifikasikan parsial.

## Klasifikasi per fungsi

### CCollisionData — bisa A/B penuh semua (12 baris / 11 unik)

Case draft: `collision_data_pure` (10) + `collision_data_copy_remove` (2).

- `CCollisionData()` C1/C2 0x3A3DDC — buffer 0x58 sentinel 0x00/0xFF/0xA5;
  counts/pointer nol, flag byte `& 0xF8` (bit atas awet — justru itu
  yang dibandingkan).
- `GetTrianglePoint(CVector&, int) const` 0x3A44B8,
  `GetShadTrianglePoint` 0x3A44F8 — array vertex bersama (read-only),
  out sentinel, indeks 0..7 acak. Indeks negatif/OOB tidak diuji
  (baca liar di asli).
- `GetNoVectors() const` 0x3A4BF8, `GetNoShadVectors() const` 0x3A4C50 —
  max index+1; count 0/negatif → 1 tanpa deref array (null aman);
  indeks negatif ikut diuji.
- `CalculateTrianglePlanes()` 0x3A4424 — alokasi (n+1)×0x14, `Set()`
  tiap plane (termasuk segitiga degenerat), spare slot di-mask,
  pointer lama bocor di asli → mulai dari nullptr. n=0 ikut diuji.
- `RemoveTrianglePlanes()` 0x3A4538 — free + null; nullptr aman.
- `SetLinkPtr` 0x3A4564 / `GetLinkPtr` 0x3A4584 — slot link di
  `align8(n*0x14)`, n ∈ {0,1,2,3,7,48}; tanpa null-check di asli,
  jadi plane array selalu ada.
- `Copy(const CCollisionData&)` 0x3A3EB8 — dst di-seed per sisi
  (count sama = reuse alokasi, beda = realloc, sumber 0 = free+null),
  sumber bersama read-only; sphere/box/line-vs-disk/tri/shadow,
  `m_useColModelSections` awet, plane array + `m_modelSec` tak
  tersentuh, tail byte sphere di-mask. **Dikecualikan**: indeks tri
  ≥ 0xFFFF (count vertex wrap → pointer dangling di asli, TERAMATI di
  source) dan count negatif (loop unsigned lari keluar).
- `RemoveCollisionVolumes()` 0x3A3E14 — array volume `malloc` per sisi
  dibebaskan; `CCollision::RemoveTrianglePlanes(this)` meng-unlink
  link plane ke free list `ms_colModelCache` → cache palsu 0x68
  di-seed byte-nya di kedua sisi (sentinel used/free + link node).
  Shadow counts/`m_modelSec`/flag byte sengaja tak berubah di asli —
  ikut dibandingkan.

### CColStore — bisa A/B penuh (16)

Case draft: `colstore_slots` (8), `colstore_initialise_shutdown` (2),
`colstore_required` (5), `colstore_loadcol_buffer` (1). Fake state:
pool 255 slot (loop asli hardcode 255/254) + quad root datar depth 0
(ForAllMatching mengunjungi tiap item sekali; AddItem prepend;
DeleteItem remove — semua lewat ptr-node pool palsu) + col-model pool
+ dummy model info. Pohon depth 3 asli hanya dibuat `Initialise`.

- `Initialise()` 0x3A50C8 — pool null → buat pool 255 +
  `AddColSlot("generic")` + quad root depth 3 dari quad pool; panggilan
  kedua (pool ada) ikut diuji. Nama slot di-mask (sampah heap).
- `Shutdown()` 0x3A544C — sesudah Initialise: semua slot valid
  di-RemoveColSlot, pool+pohon dibebaskan, global null. (Varian
  `ownsAllocations=false`/pool kecil tidak di draft; mudah ditambah
  dengan pool heap per sisi — loop tetap membaca flag map 255 byte.)
- `AddColSlot(const char*)` 0x3A51C4 — nama procobj/proc_int/proc_int2
  (inMemoryAlways), 15 prefix interior, case-insensitive, nama kosong;
  nama tidak disimpan (sentinel awet); flag generasi + firstFree
  dibandingkan. Pool penuh deref slot null di asli: dikecualikan.
- `RemoveColSlot(int)` 0x3A552C / `RemoveCol(int)` 0x3A5688 — slot
  loaded/tidak, model 100..107 dengan kombinasi flags&0x80 ×
  level==slot; tree delete + pool delete dibandingkan. Slot bebas:
  `RemoveCol` deref nullptr, `RemoveColSlot` menulis sebelum flag map
  via `PoolDelete(nullptr)` → dikecualikan.
- `FindColSlot(const char*)` 0x3A5734 — stub selalu -1, termasuk nullptr.
- `LoadCol(int, unsigned char*, int)` 0x3A579C — buffer COL2 sintetis
  (peta byte di bawah): jalur FirstTime (first>last, +IncludeModelIndex,
  +addCacheCol no-op saat state≠SAVING) dan normal; magic tak dikenal /
  size ≤8; return + loaded + first/last + header/data col model
  ternormalisasi. **Dikecualikan**: COLL (v1) dengan vertex — loader
  v1 mengalokasi count×6 lalu menyalin count×12 (heap overflow di
  asli, TERAMATI); COL3/COL4 (shadow/wide offset) belum di draft,
  formatnya sama keluarga Ver234, tinggal varian buffer.
- `AddRef(int)` 0x3A5824 / `RemoveRef(int)` 0x3A5850 — akses slot
  langsung termasuk slot bebas, wrap int16 32767→-32768.
- `GetBoundingBox(int)` 0x3A587C — slot valid → offset &def.bb;
  slot bebas → nullptr (tidak di-deref).
- `IncludeModelIndex(int, int)` 0x3A58B0 — perluas [first,last],
  truncasi int16 (70000, 32768). Slot bebas deref nullptr: dikecualikan.
- `SetCollisionRequired(const CVector&, int)` 0x3A5A54 — area eksplisit
  0/1/13 × titik di dalam/luar bb, interior vs bukan, bb menyusut 80
  untuk cross-area. `area==-1` parsial (butuh player ped/currArea).
- `RequestCollision(const CVector&, int)` 0x3A60E0 — required + titik
  di bb menyusut 110 → `RequestModel(slot+25000, 0x18)` di list
  streaming ter-seed; required dibersihkan.
- `HasCollisionLoaded(const CVector&, int)` 0x3A625C — murni scan
  1..253 (quirk bound 0xFE), pembersihan required slot gagal + semua
  sesudahnya sampai 254, return bool.
- `RemoveAllCollision()` 0x3A6408 — `RemoveModel` kecuali byte di
  `info-10` berbit 0x06; status requested/not-loaded ter-seed
  (counter/unlink/status teramati). Cabang loaded (rekursi RemoveCol)
  dikecualikan.
- `BoundingBoxesPostProcess()` 0x3A6570 — kedua state cache: NONE
  (bb +120/sisi, addColDef) dan LOADING (getColDef menimpa
  bb/first/last/bool), AddItem ke pohon, cursor colBounds = 5.

### CColStore — parsial (6)

Guard-nya ada di case `colstore_parsial_guards` (kecuali LoadCol nama):

- `LoadCol(int, const char*)` 0x3A573C — **parsial, tidak di draft**.
  Memanggil `CFileLoader::LoadCollisionFile(name, slot)` yang membuka
  file lewat `CFileMgr::OpenFile` (`ms_dirName` + nama) lalu membaca
  entri COLL/COL2/COL3. Jalur penuh butuh file .col sintetis di
  direktori files aplikasi + seeding `ms_dirName`/`fileDataArea`
  kedua sisi (lihat Kebutuhan state/file). Bahkan jalur file-hilang
  melewati `OS_FileRead`/`CloseFile` pada handle null — perilaku di
  harness **BELUM TERBUKTI**, jadi tidak dimasukkan draft. `loaded`
  diset true apa pun hasil loader.
- `AddCollisionNeededAtPosn(const CVector&)` 0x3A5904 — **parsial**:
  hanya menulis file-local `gCheckCollisionPosn/gCollisionPosn`;
  teramati hanya lewat `LoadCollision` berikutnya (draft menguji
  urutan itu, termasuk arg2=true mengawetkan flag). Tidak ada observasi
  langsung di sisi orig.
- `LoadCollision(CVector, bool)` 0x3A5AFC — **parsial**: guard
  disableStreaming + jalur no-player/MissionCleanUp kosong/streaming
  ter-seed di draft. Jalur penuh: vehicle look-ahead
  (`FindPlayerPed/Vehicle`, velocity +0x68), entri MissionCleanUp
  ped/vehicle (pool + entity + matrix), status streaming loaded.
- `EnsureCollisionIsInMemory(const CVector&)` 0x3A5EA4 — **parsial**:
  guard disabled + sudah-loaded (status 1) di draft. Jalur load penuh
  memanggil `RequestModel` + `MessageScreen("LOADCOL")` +
  `CTimer::Suspend/Resume` + `LoadAllRequestedModels(true)` (channel
  CD, FlushChannels, TextureDatabase) — tidak aman diisolasi.
- `LoadAllBoundingBoxes()` 0x3A6480 — **parsial**: cabang cache
  (cacheLoadCol) bisa penuh; cabang non-cache = per slot
  Request+`LoadAllRequestedModels`+Remove. Draft hanya no-slot.
- `LoadAllCollision()` 0x3A6504 — **parsial**: sama, tanpa cabang
  cache. Draft hanya no-slot.

### CColAccel — bisa A/B penuh (9)

Case draft: `colaccel_defs` (6) + `colaccel_ipl_cacheload` (3).
Statik di-seed per sisi (array colItems/iplItems/sectionSize/iplDefs/
colBounds + counter + state).

- `isCacheLoading()` 0x55151C — state 0/1/2/3/-1.
- `addCacheCol(int, const CColModel&)` 0x5516F0 — SAVING saja; item
  bounds/model/level/hasVolumes (bitfield byte 0x2C/0x2D). Tanpa cek
  kapasitas di asli → tetap dalam array.
- `cacheLoadCol()` 0x551760 — LOADING saja; col model baru dari pool,
  SetColModel(owns=true, vtable palsu), IncludeModelIndex ke pool col.
- `addColDef(ColDef)` 0x551860 / `getColDef(ColDef&)` 0x5518B8 —
  cursor bersama; bool raw saat add (0x03/0xFE awet), mask &1 saat
  get; field lain output tak tersentuh (sentinel).
- `setIplDef(int, IplDef)` 0x551910 / `getIplDef(int)` 0x55194C —
  copy struct utuh 0x34, indeks 0/1/127/255. OOB dikecualikan.
- `cacheIPLSection(CEntity**, int)` 0x551988 — SAVING mencatat akhir
  section; NONE no-op; LOADING replay aksi 1/8/4/2 (flag entity bit20,
  flags model |=0x20, lodDistance=400, ambil col model LOD via
  Delete+SetColModel) dengan entity/model dummy per sisi; arg2 tak
  dipakai. Ini jalur IPL tanpa file IPL: item-nya sintetis.
- `addIPLEntity(CEntity**, int, int)` 0x551B30 — SAVING saja; kombinasi
  numLodChildren 0/1/2, lodDistance×LODDistMultiplier>300 (TheCamera
  +0xF4 di-seed kedua sisi), bit20 flag, col model sama/beda;
  item tanpa aksi dibuang. **LOD null crash di asli** (deref sebelum
  cek, TERAMATI) → dikecualikan.

### CColAccel — parsial (2)

- `startCache()` 0x5511E0 — **parsial**: jalur tanpa-file (→SAVING,
  alokasi array, caching size dari pool col model) di draft. Jalur
  LOADING butuh CINFO.BIN sintetis + `bDontBuildPaths` bersama
  diset + `ms_dirName` kedua sisi; array lama bocor di asli. Format
  file di bawah. Perilaku `OS_FileOpen/Read` di harness BELUM TERBUKTI.
- `endCache()` 0x551534 — **parsial**: state non-SAVING (delete[] +
  null + NONE) di draft, memakai array hasil startCache. Jalur SAVING
  menulis CINFO.BIN — bandingkan byte file sesudah tiap sisi secara
  sekuensial (orig tulis → baca & simpan → rev timpa → bandingkan),
  hanya di direktori files aplikasi, jangan pernah di cache GTASA.

## Kebutuhan state/file (col files, IPL, cache GTASA)

Tidak ada kebutuhan aset game asli untuk 37 fungsi bisa-penuh: semua
input sintetis. File hanya untuk jalur penuh 4 fungsi parsial
(`LoadCol` nama, `startCache`, `endCache`, dan tidak langsung
`LoadAllBoundingBoxes` cabang cache).

1. **File .col sintetis** (untuk `LoadCol(slot, name)`): tulis dari
   adapter/integrator ke direktori external files aplikasi
   (`/sdcard/Android/data/com.evilnathan.gtasareversed.test/files/`,
   sesuai README device-test), seed `CFileMgr::ms_dirName` kedua sisi
   ke direktori itu + `/` (nama tanpa `:` ditempel di belakangnya),
   `fileDataArea` kedua sisi nol, dummy model info + pool seperti
   case buffer. Isi = entri yang sama dengan buffer COL2 di bawah,
   boleh multi-entri. Jangan membaca/menulis `/sdcard/GTASA` (read-only
   per README; salin subset ke files dir dulu bila suatu saat mau
   membandingkan .col asli — tidak direkomendasikan: tidak deterministik
   antar versi cache dan aset tidak boleh masuk repo).
   Peta byte entri COL2 yang dipakai draft (TERAMATI dari
   FileLoader.cpp Ver234): magic `COL2` +0x00, sizeField +0x04
   (total entri = sizeField+8), nama model +0x08[24], id u16 +0x1E,
   data +0x20: bounding box/sphere 0x28, counts sphere/box/tri i16
   +0x28/+0x2A/+0x2C, lines i8 +0x2E, flags +0x30, offset u32
   sphere/box/line/vert/tri +0x34..+0x44 dengan konvensi payload byte
   ke-k (dari data+0x4C) ber-offset 0x68+k; vertex terkompresi i16×3
   (×0.0078125f), tri u16×3+surface+lighting (8 byte). COL3 = header
   0x58 + shadow; COL4 = offset u64 header 0x88; COLL v1 hindari
   vertex (overflow di atas).
2. **CINFO.BIN sintetis** (untuk `startCache` LOADING / `endCache`
   SAVING): dump mentah berurutan (TERAMATI ColAccel.h): i32
   numColItems, `CColAccelItem[num]` (0x30), i32 numSections,
   i32 sectionSize[num], `IplDef[256]` (0x34), i32 numColBounds,
   `CColDefAccelItem[num]` (0x18), i32 numIPLItems,
   `CIplAccelItem[num]` (0x14). Syarat loading: file terbuka **dan**
   `bDontBuildPaths` (global bersama) true — set sebelum, restore
   sesudah; sesudah load, counter section/IPL/bounds jadi cursor 0
   sedangkan numColItems tetap. Tulis file yang sama untuk kedua sisi
   (dibaca sekuensial, tidak dimutasi saat load); untuk endCache
   bandingkan byte hasil tulis per sisi seperti di atas. Direktori
   sama dengan .col; `mp_cCacheName` di-seed `"CINFO.BIN"` kedua sisi.
3. **IPL**: tidak ada file .ipl yang dibutuhkan kelompok ini.
   `cacheIPLSection/addIPLEntity` bekerja atas array entity + item
   cache; definisi IPL hidup sebagai `IplDef[256]` di dalam CINFO.BIN.
   IPL asli (streaming 25255+, CIplStore) di luar kelompok ini.
4. **State bersama yang wajib di-seed dua sisi** dirinci di Fakta
   kunci 2; yang paling mudah terlewat: `ms_pArrayBase` streaming
   (tanpa itu AddToList menulis indeks liar), sentinel list streaming,
   vtable palsu model info, quad/ptr-node/col-model pool, cache
   triangle-plane, `TheCamera+0xF4`, MissionCleanUp nol,
   `mp_cCacheName`/`m_iCachingIPLSize` rev.
5. **Cache GTASA**: tidak dibutuhkan. Bila integrator ingin bukti
   tambahan dari data nyata, salin satu .col kecil + CINFO.BIN dari
   cache ke files dir (read-only, jangan modifikasi cache) dan jalankan
   jalur file yang sama — hasil banding tetap orig-vs-rev, bukan
   terhadap ekspektasi manual.

## Risiko / BELUM TERBUKTI

- Perilaku `OS_FileOpen/Read/Write/Close` + `CFileMgr` di harness
  (fileDataArea belum terinisialisasi game) belum terbukti; jalur file
  parsial bisa gagal di kedua sisi karena harness, bukan karena kode
  reversed. Uji dulu dengan file sintetis kecil sebelum mengklaim.
- Asumsi no-player untuk `FindPlayerPed(-1)` kedua library.
- Nilai `.data` rev sesudah neuter init (`mp_cCacheName`,
  `m_iCachingIPLSize`, `m_onlyBB`) — draft men-seed yang dipakai.
- `Guard` di draft menyimpan maks 64 slot pointer; install berulang
  dalam satu case bisa melewati cap (restore tidak lengkap, tapi tiap
  case fork child sendiri). Integrator: naikkan cap atau install sekali.
- Draft belum pernah jalan di perangkat: urutan seeding, ukuran pool
  palsu (quad 64, ptr-node 256, col-model 64), dan normalisasi pointer
  adalah desain dari source, bukan bukti. Crash di satu case tercatat
  per case oleh framework dan tidak menggagalkan case lain.
- Jalur crash/UB asli yang sengaja dikecualikan (jangan ditambah
  sebagai kasus "harus sama-sama crash"): pool col penuh, slot bebas
  untuk RemoveCol/IncludeModelIndex/RemoveColSlot, indeks tri
  ≥0xFFFF di Copy, COLL v1 ber-vertex, LOD null di addIPLEntity,
  indeks OOB set/getIplDef, count negatif di Copy.

## Langkah integrasi (untuk integrator, bukan worker ini)

1. Pindahkan 8 case bisa-penuh dari draft ke
   `device-test/native/tests/test_collision.cpp` (atau file baru
   `test_collision_store.cpp`; `gen_includes.py` memindai semua
   `native/tests/*.cpp`, nama case harus unik) — sesuaikan include
   framework (`../framework.h`) dan namespace helper agar tidak bentrok
   dengan helper test_collision yang ada.
2. Putuskan nasib `colstore_parsial_guards`: buang, atau simpan tanpa
   meng-claim 7 simbolnya (kosongkan daftar DT_TEST) sampai jalur
   file/player/CD terbukti; `LoadCol(name)` tetap tanpa case.
3. Build APK + jalan di perangkat sesuai README device-test; hanya
   case bisa-penuh yang lolos yang boleh menaikkan 37 baris itu ke
   `verified` lewat `ledger/status-overrides.csv` (aturan repo:
   verified wajib bukti A/B perangkat).
4. Bila jalur file sintetis terbukti jalan di harness, `LoadCol(name)`,
   `startCache`, `endCache` bisa naik kelas parsial→bisa dengan case
   file terpisah; `LoadCollision/Ensure/LoadAll*` tetap parsial
   sampai ada seeding player + CD streaming yang aman.
