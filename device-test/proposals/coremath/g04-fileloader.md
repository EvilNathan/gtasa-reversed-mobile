# Proposal adapter A/B — CORE/MATH grup 04 (FileLoader dkk.)

## Hitungan (di awal, sesuai permintaan)

Ekstraksi `ledger/functions-arm64.csv`, `subsystem='Core/Math'`,
`status!='verified'`, class ∈ {CFileLoader, CFileMgr, CAccidentManager,
CVehicleModelInfo, CVehicle, CSerializedColTrianglePlane, CObjectData}:
**73 fungsi, semuanya status `reversed`** — cocok persis dengan rincian
tugas (CFileLoader 49, CFileMgr 10, CAccidentManager 7, CVehicleModelInfo 3,
CVehicle 2, CSerializedColTrianglePlane 1, CObjectData 1). Konteks: Core/Math
total 1.364 (634 verified, 730 reversed).

| Klasifikasi | Jumlah | Isi |
|---|---:|---|
| **L — bisa A/B langsung** | **9** | CAccidentManager 7 baris (5 simbol unik; C1/C2 dan D1/D2 berbagi body), `CSerializedColTrianglePlane::Fixup`, `CFileLoader::ReloadObjectTypes` |
| **P — parsial** | **61** | butuh salah satu: fixture file sintetis + seeding layer OS (16), seeding registry global (25), perbandingan pointer-graph collision (6), fabrikasi RW engine/stream/dict (12), seeding lighting (2) |
| **T — tidak bisa (harness sekarang)** | **3** | `CFileMgr::Initialise`, `CFileLoader::LoadLevel`, `CVehicleModelInfo::SetupCommonData` |
| Total | 73 | |

Definisi yang dipakai (agar "parsial" tidak jadi keranjang sampah):

- **Langsung**: adapter baru cukup pola yang sudah terbukti di
  `test_core_util.cpp`/`test_models_misc.cpp` (buffer ABI lokal, prefill
  sentinel identik, seed state kedua sisi, bandingkan snapshot, normalisasi
  pointer) — tanpa fixture file, tanpa RW engine, tanpa registry besar.
- **Parsial**: bisa di-A/B secara bermakna, tapi butuh pekerjaan harness
  tambahan yang spesifik (disebut per subkelompok di bawah), atau hanya
  sebagian cabang yang aman diuji. Kredit `verified` hanya layak bila jalur
  utama benar-benar dieksekusi — bukan hanya jalur gagal/kosong (preseden
  `CFileMgr::OpenFile`/`Seek` yang terverifikasi hanya dari jalur tolak
  mode `'a'`/whence invalid di `test_core_util.cpp` jangan diulang untuk
  fungsi loader; itu bukti perilaku sempit, bukan bukti parser).
- **Tidak bisa**: butuh urutan loading game penuh, layer Java/service, atau
  pipeline render yang tidak bisa diisolasi di harness fork-per-case
  sekarang. Jalur trivial (mis. `LoadLevel` atas file berisi `EXIT` saja)
  memang bisa dipanggil, tapi mengkreditkannya sebagai `verified` tidak
  jujur — karena itu tetap T.

Draft adapter untuk 9 fungsi L (+ kerangka P-file CFileMgr) ada di
`g04-fileloader-draft.cpp` di direktori ini. Belum di-build/dijalankan;
tidak ada akses perangkat/ADB dalam penyusunan proposal ini.

## Temuan kunci soal file/cache (TERAMATI dari source, bukan dugaan)

1. **Layer OS file sudah reversed** (`OS_FileOpen/Read/Write/Close/Size/
   GetPosition/SetPosition`, `source/library/os_android/L39AndFileThread.cpp`,
   status ledger `reversed`). Karena `build_apk.sh` me-rename simbol
   terdefinisi **dan** referensi undefined yang sama ke `rev_`, sisi rev
   memanggil `rev_OS_File*` dengan globalnya sendiri
   (`rev_StorageRootBuffer`, `rev_BasePath`, `rev_fileDataArea`, …),
   sisi orig memanggil yang asli. Jadi state file kedua sisi bisa di-seed
   identik secara terpisah — syarat utama A/B file terpenuhi.
2. **Path baca**: `CFileMgr::OpenFile` → `OS_FileOpen(area, …)` →
   `NvFOpen(BasePath, nama, userArea, true)` →
   `fopen(StorageRootBuffer + BasePath + nama, "rb")` (backslash diubah
   jadi `/` di `OS_FileOpen`). `NvFOpen` sendiri sudah `verified`.
   Jadi adapter cukup men-seed `StorageRootBuffer` kedua sisi ke direktori
   fixture (mis. `<external-files>/g04/`, dengan trailing `/`), `BasePath=""`,
   `CFileMgr::ms_dirName=""`, `fileDataArea=0`, lalu nama gaya game
   (`DATA\CARCOLS.DAT`) terbaca dari fixture sintetis yang sama untuk
   kedua sisi (read-only, aman dibagi).
3. **Jebakan AAssetManager**: tanpa inisialisasi Java, `s_manager` null dan
   `NvFOpen` jalur baca memanggil `AAssetManager_open(nullptr, …)` tanpa
   cek → crash (TERAMATI, dicatat di `test_lib_media.cpp`). Trik yang sudah
   terbukti di sana: panggil dulu `NvFOpen(nullptr, "/data/app/dt_no_such…",
   false, true)` di **kedua** sisi untuk menyalakan static `ReadApkAsZip`,
   sesudah itu cabang asset dilewati dan jalur `fopen` biasa yang jalan.
   Adapter file grup ini wajib melakukan pemanasan yang sama sebelum
   `OpenFile` baca pertama.
4. **Path tulis**: akses write membuat `userArea=true` →
   `fopen(StorageRootBuffer + "/" + BasePath + nama, "wb")` (+ `mkdir`
   direktori prefix). Tulis harus ke file **terpisah per sisi**
   (`…_orig`/`…_rev`) di direktori fixture, lalu byte hasilnya dibandingkan.
   Jangan pernah menulis ke cache game.
5. **Cache asli `/sdcard/GTASA`**: README device-test sudah menetapkan
   aturannya — read-only, salin subset yang dibutuhkan ke external files
   dir aplikasi dulu, jangan ubah cache. Manifest test APK tidak meminta
   izin storage dan `targetSdkVersion=35`, jadi akses langsung ke
   `/sdcard/GTASA` dari proses test kemungkinan besar ditolak scoped
   storage (INFERENSI dari manifest; BELUM TERBUKTI di perangkat — proposal
   ini tidak mengakses perangkat). Kesimpulan praktis:
   - **Fixture sintetis adalah jalur utama**: deterministik, bisa memuat
     edge case (baris rusak, section tak dikenal, hitungan nol), kecil,
     dan tidak memasukkan aset game ke repo.
   - **Subset cache asli yang disalin integrator** (bukan oleh adapter,
     bukan di-commit) berguna sebagai putaran kedua untuk parser yang
     quirk-nya hanya muncul di data produksi: `DATA\CARCOLS.DAT`
     (komentar `#` yang di-scan tanpa cek), `DATA\CARMODS.DAT`,
     `DATA\OBJECT.DAT` (dedupe, jumlah slot < 160), satu IDE/IPL kecil,
     satu `.COL`, satu `.DFF`, satu `.TXD`. Adapter yang sama membaca
     keduanya; yang berubah hanya isi direktori fixture.
   - Yang **tidak** terbantu cache asli: fungsi yang butuh state game
     (registry model/TXD/path/zone, RW engine, lighting) — cache memberi
     byte file, bukan state. Itu sebabnya mayoritas grup ini P-registry/
     P-RW, bukan P-file.
6. **Plumbing yang belum ada**: `dt::Ctx` tidak membawa path external-files
   dir (loader tahu `outDir`, adapter tidak). Integrator perlu salah satu:
   (a) tambah field path fixture ke `Ctx` (file bersama — di luar wewenang
   grup ini), atau (b) hardcode
   `/storage/emulated/0/Android/data/com.evilnathan.gtasareversed.test/files`
   (rapuh: asumsi user 0). Draft memakai konstanta placeholder + komentar;
   opsi (a) direkomendasikan. Adapter juga harus **membuat sendiri** file
   fixture sintetisnya di awal case (tulis via libc `fopen` biasa ke
   direktori itu) supaya case mandiri dan idempoten antar-run; fixture
   cache asli, bila dipakai, disalin integrator sebelum run dan adapter
   hanya membaca.

## L — bisa A/B langsung (9)

- **CAccidentManager (7 baris / 5 unik)** — murni buffer 0x100
  (16 slot × 0x10). Ctor menolkan pointer+2 bool per slot, padding tidak
  disentuh (bandingkan buffer prefill pola penuh); dtor kosong.
  `ComputeNoOfFreeAccidents`/`GetNearestFreeAccident[ExceptThisOne]`
  membaca fake ped di offset tetap: posisi `+0x08` (simple transform) atau
  matrix `+0x18`→`+0x30`, flag in-water `+0x64` bit 8, `bRemoveHead`
  `+0x584` bit 15. Return pointer dibandingkan sebagai **indeks slot**
  (offset dari base buffer), bukan alamat. Edge: semua slot kosong (null
  ped = tidak free), tie jarak (slot awal menang), jarak NaN (tidak pernah
  menang), `except=nullptr`, skip-remove-head on/off, posisi via matrix
  vs transform. `IsFree`/`ReportAccident`/`GetAccidentManager` sudah
  verified, jadi pola fake ped ini konsisten dengan yang sudah terbukti.
- **`CSerializedColTrianglePlane::Fixup`** — array sintetis stride 0x0A →
  hasil malloc stride 0x14; normal ×1/4096, offset **tanpa** skala (quirk
  TERAMATI), principal axis disalin, tail padding hasil `0x11..0x13`
  dinormalisasi sebelum banding. `count=0` hanya cek null-ness (malloc(0));
  `count<0` jangan diuji (malloc raksasa, hasil tak dicek → UB).
- **`CFileLoader::ReloadObjectTypes`** — stub kosong (satu `ret`).
  Panggil kedua sisi, cek `ms_line` kedua sisi tak berubah. Bukti lemah
  tapi jujur untuk fungsi yang memang tidak melakukan apa-apa.

## P — parsial (61), per subkelompok

### P-file: fixture sintetis + seeding layer OS (16)

`CFileMgr::LoadFile/OpenFileForWriting/Read_old/ReadBytes/Write/ReadLine/
CloseFile/GetTotalSize/Tell` (9), `CFileLoader::LoadLine(file)`,
`LoadCollisionFile(name, area)`, `LoadObjectTypes`, `ReloadPaths`,
`CObjectData::Initialise`, `CVehicleModelInfo::LoadVehicleColours`,
`LoadVehicleUpgrades`.

Rancangan bersama: seed `StorageRootBuffer`/`BasePath`/`ms_dirName`/
`fileDataArea` kedua sisi + pemanasan `ReadApkAsZip` (temuan 3), tulis
fixture sintetis via libc, lalu operasi yang sama per sisi. Handle adalah
pointer opaque berbeda per sisi — bandingkan hanya null-ness, return code,
buffer, posisi (`Tell`), ukuran, dan byte file hasil tulis per sisi.
`ReadLine` wajib mencakup dua jalurnya: fast path (strip `\r`, buang `\n`,
rewind) dan fallback byte-at-a-time (short read, `\n` dipertahankan) —
fixture dengan baris pendek di akhir file memicu fallback. `LoadLine(file)`
menambah `CheckForPump()` (seed `CLoadingScreen::m_bActive=0` dan
`bLoadingScene=0` kedua sisi agar no-op; static `lastPump` per sisi tidak
teramati bila kedua flag mati) dan transformasi `,`/kontrol → spasi +
skip leading; bandingkan isi `ms_line` + offset return dari base-nya.
`LoadVehicleColours` fixture wajib memuat `#` di tiap baris warna (scan
`#` tanpa cek = hang/crash bila absen) dan model kendaraan fake terdaftar
by-name untuk section `car/car4` (deref tanpa cek bila nama tak dikenal).
`LoadVehicleUpgrades` butuh fake atomic/vehicle model info untuk token
`link/mods/wheel` termasuk `hydralics`+`stereo` yang selalu ditambahkan.
`CObjectData::Initialise` butuh fake model info by-name + state
`g_fxMan.FindFxSystemBP` (pakai `nFxType=0` untuk menghindari lookup, atau
seed tabel FX); bandingkan `ms_aObjectInfo[160]` dengan `pFxSystemBP`
dinormalisasi + `m_dynamicIndex` tiap model; preset 0 hanya tertulis
sebagian (tail dipertahankan) jadi seed array kedua sisi identik dulu.
`LoadObjectTypes`/`ReloadPaths` adalah dispatch section di atas parser
P-registry — kerjakan sesudah parser barisnya, fixture IDE kecil per
section, bandingkan registry hasil.

### P-registry: seeding registry global (25)

IDE: `LoadObject/LoadTimeObject/LoadWeaponObject/LoadClumpObject/
LoadAnimatedClumpObject/LoadVehicleObject/LoadPedObject` (7).
IPL/baris: `LoadZone/LoadCullZone/LoadOcclusionVolume/LoadAudioZone/
LoadEntryExit/LoadGarage/LoadPickup/LoadStuntJump/LoadTimeCyclesModifier/
Load2dEffect/LoadTXDParent/LoadPedPathNode/LoadCarPathNode` (13).
Lainnya: `LoadCarGenerator` ×2 overload, `LoadObjectInstance` ×2 overload,
`LoadScene` (5).

Pola yang sudah ada: fake TXD pool + `ms_modelInfoPtrs` + poke vtable
store rev (`test_models_misc.cpp` model_info), fake pool per registry
(`test_platform_world.cpp`). Per fungsi: seed registry tujuan identik
kedua sisi (array + count), beri baris sintetis (valid, rusak/sscanf
kurang, nilai batas), bandingkan entri registry yang tercipta +
return id. Catatan risiko spesifik:
`LoadVehicleObject` membaca `CTxdStore` slot `"vehicle"` dan
`cHandlingDataMgr::GetHandlingId` (seed handling table atau nama tak
dikenal yang perilakunya diketahui); `LoadPedObject` memanggil lookup
ped-type/stats/anim-group/audio-voice (seed tabelnya atau pakai nama
yang miss secara deterministik — perilaku miss harus dicek di source
lookup-nya dulu); `Load2dEffect` type 0 memanggil `RwTextureRead`
(hindari type 0, atau seed TXD `"particle"`); `LoadEntryExit` menulis
flag ke entri pool walau null (quirk — seed pool cukup besar);
`LoadObjectInstance` mengalokasikan entity asli (ctor per sisi) —
bandingkan buffer entity ternormalisasi + mutasi instance (quat dinegasi
in-place); `LoadScene` paling berat di subkelompok ini: `gpLoadedBuildings`
file-local tidak bisa di-resolve sisi orig, jadi observasi lewat array
entitas IPL (`CIplStore::GetIplEntityIndexArray`) + registry zone/garage/
pickup/dll., dengan fixture IPL sangat kecil (beberapa baris `inst` +
satu section lain) dan quirk header `path` yang memotong file diuji
terpisah. Bila observasi `LoadScene` ternyata tidak cukup, turunkan ke T
dengan alasan tercatat — jangan kreditkan dari "tidak crash".

### P-col: pointer-graph collision (6)

`LoadCollisionFile(buffer,size,area)`, `LoadCollisionFileFirstTime`,
`LoadCollisionModel` (v1), `LoadCollisionModelVer2/Ver3/Ver4`.
Buffer COL sintetis kecil per versi (header + sphere/box/triangle/vertex
hitungan 0, 1, beberapa) → bandingkan `CColModel` (0x38) + `CCollisionData`
(0x58) + isi tiap array yang ditunjuk, pointer dibandingkan sebagai
null-ness/offset-relatif (Ver2/3/4 single-alloc: pointer hasil rebase
harus menunjuk ke dalam blok yang sama dengan offset yang sama).
Butuh fake `RwEngineInstance` kedua sisi (slot free `+0x250`, pola
`test_rw2.cpp` openEngine) karena v1 membebaskan array lama lewat tabel
engine, dan fake `ms_modelInfoPtrs` + pool `CColStore` untuk varian
file-utuh. Risiko quirk: v1 mengalokasikan array vertex **setengah**
ukuran yang di-copy (heap overflow asli) — pakai hitungan vertex sangat
kecil dan sadari bahwa lolosnya bisa bergantung pada slack malloc
bionic; catat sebagai risiko, bukan sebagai bukti keamanan. Varian
`LoadCollisionFile(name)` (P-file) punya quirk deref `CColModel` null
bila model belum punya col model — pre-seed col model agar jalur normal
yang diuji.

### P-RW: fabrikasi RW engine/stream/dict (12)

`LoadAtomicFile2Return`, `SetRelatedModelInfoCB`, `FindRelatedModelInfoCB`,
`LoadAtomicFile(stream,id)`, `LoadClumpFile(stream,id)`,
`StartLoadClumpFile`, `FinishLoadClumpFile`, `LoadTexDictionary`,
`AddTexDictionaries`, `SaveTexDictionary`, `LoadAtomicFile(name)`,
`LoadClumpFile(name)`.

Pola `test_rw2.cpp`: fabrikasi `RwEngineInstance` per sisi, buka modul
memory/error/vector/matrix/string/filesystem/plugin, ganti slot fileFuncs
dengan libc (`fopen` dkk.) agar stream filename membaca fixture absolut,
dan memory-stream untuk varian `RwStream*`. Input: DFF/TXD sintetis
minimal (chunk clump 0x10 / texdict 0x16) atau subset cache asli yang
disalin; jalur chunk-absen/rusak juga diuji (quirk: `LoadClumpFile`
mengembalikan true bila chunk tak ditemukan). Observasi: return bool,
model info hasil (`m_pRwObject` null-ness, atomic terpasang), struktur
clump/dict ternormalisasi — **bukan** byte mentah objek RW (pointer
internal dan freelist berbeda per sisi). `Start/FinishLoadClumpFile`
bergantung pada state split-read `RpClumpGtaStreamRead1/2` (reversed,
belum verified) — urutan Start→Finish per sisi harus utuh dalam satu
case. `SaveTexDictionary` menulis per sisi ke fixture dir, bandingkan
byte file. Callback `Set/FindRelatedModelInfoCB` butuh atomic+frame fake
dengan nama node (plugin nama frame) + registry model info.

### P-light: seeding lighting (2)

`CVehicle::SetupLighting/RemoveLighting`. Buffer kendaraan fake
(`bRenderScorched` bit 29 di `+0x64`, `m_lightingFromPointLights +0x18C`,
posisi via transform/matrix). Cabang scorched memanggil
`WorldReplaceNormalLightsWithScorched(g_sceneWorld, …)` — butuh fake
`RpWorld`/lights; cabang normal butuh `CPointLights` ter-seed (pola
sudah verified di `test_platform_world.cpp`), `GetLightingFromCol`
(model+col fake), dan global warna ambient/directional
(`ActivateDirectional/SetAmbientColours/SetLightColours…`, reversed).
Observasi jujur: return bool + `m_lightingFromPointLights` + snapshot
global warna yang disentuh. Jangan kreditkan hanya dari cabang scorched
atau hanya dari return value.

## T — tidak bisa di harness sekarang (3)

- **`CFileMgr::Initialise`** — memanggil `OS_FileGetArchiveName(1/2)` dan
  `OS_ServiceAppCommand("IsAmazonBuild","")`, yang masuk ke layer Java
  (`NVThreadGetCurrentJNIEnv` + `s_event_globalThiz` + method ID) yang
  tidak ada di test APK; tanpa itu crash sebelum logika apa pun, dan
  `ZIP_AddStorage` mendaftarkan arsip ke registry bersama yang tidak
  bisa di-reset simetris per sisi. Butuh fake JNI service di loader —
  pekerjaan file bersama, di luar grup ini. Satu-satunya efek yang bisa
  diamati tanpa Java (`fileDataArea=0`) tidak cukup untuk kredit.
- **`CFileLoader::LoadLevel`** — orkestrasi loading penuh: dispatch
  TEXDICTION/IMG/COLFILE/MODELFILE/HIERFILE/IDE/IPL, `LoadingScreen`
  (render), `CObjectData::Initialise`, `SetupCommonData`,
  `CStreaming::Init2`, `LoadAllBoundingBoxes`, `ConvertAnimFileIndex`
  atas 20.000 slot, `LoadScene`, IPL tersisa, `CTrain::InitTrains`,
  `RemoveAllCollision`. Tidak bisa diisolasi tanpa state game + render;
  bagian-bagiannya tercakup adapter P di atas.
- **`CVehicleModelInfo::SetupCommonData`** — memanggil kedua loader P di
  atas plus `LoadEnvironmentMaps`, muat `MODELS\GENERIC\VEHICLE.TXD`,
  `RwTextureRead` lampu kendaraan, alokasi pool struktur, 
  `CarFXInitialiseDirtTexture`, dan `AddRemap` atas 12 model kendaraan
  bernama (deref tanpa cek). State teramati menyebar ke TXD/texture/pool/
  remap; tanpa urutan loading + pipeline tekstur hasilnya tidak bisa
  dibandingkan secara bermakna. Dua loader komponennya tetap P.

## Risiko utama

1. **Kredit sempit** (risiko proses terbesar): jalur gagal/kosong mudah
   lolos dan menggoda untuk dikreditkan. Aturan grup ini: `verified`
   hanya bila jalur utama parser/loader dieksekusi dan state hasilnya
   dibandingkan.
2. **Crash asset-manager** pada baca file pertama bila pemanasan
   `ReadApkAsZip` dilewatkan (temuan 3) — akan tampak seperti crash
   fungsi yang diuji padahal crash harness.
3. **Path fixture**: tanpa plumbing `outDir` ke `Ctx`, hardcode path
   external-files rapuh; fixture tulis harus per sisi dan tidak pernah
   menyentuh cache.
4. **Pointer-graph & padding**: objek RW/collision/entity mengandung
   pointer per sisi dan padding tak terinisialisasi; bandingkan field
   terdefinisi + relasi, bukan memcmp mentah (pelajaran near-miss
   `test_core_util.cpp`).
5. **Quirk destruktif asli**: overflow alokasi vertex COL v1, deref null
   `LoadCollisionFile(name)`, scan `#` tanpa cek di carcols, flag-write
   ke entri null di entry-exit, `LoadScene` terpotong header `path`.
   Fixture harus menghindari pemicunya kecuali quirk itu sendiri yang
   diuji dalam case terpisah yang siap crash (fork-per-case menampungnya,
   tapi case yang crash tidak memberi kredit).
6. **State bersama yang tidak ter-reset**: registry yang hanya tumbuh
   (model store, TXD pool, zone, car generator) membuat urutan case
   berpengaruh; seed ulang count/array kedua sisi di awal tiap case,
   dan pisahkan case per simbol (pola slice wave sebelumnya) agar satu
   crash tidak menghilangkan kredit simbol lain.
7. **Dependensi reversed-belum-verified** di jalur P (`OS_File*`,
   `RpClumpGtaStreamRead1/2`, `CTxdStore::FindTxdSlot`,
   `CTheCarGenerators::CreateCarGenerator`, lookup ped/anim/audio):
   kegagalan A/B bisa berasal dari dependensi, bukan fungsi grup ini —
   triase per simbol, jangan simpulkan fungsi grup ini salah.

## Tabel 73 fungsi

L = langsung, P = parsial, T = tidak bisa. Urutan ledger.

| Class | Fungsi | Alamat | Kelas |
|---|---|---|---|
| CAccidentManager | `CAccidentManager::CAccidentManager()` | 0x49E9F0 | L |
| CAccidentManager | `CAccidentManager::CAccidentManager()` | 0x49E9F0 | L |
| CAccidentManager | `CAccidentManager::~CAccidentManager()` | 0x49EA74 | L |
| CAccidentManager | `CAccidentManager::~CAccidentManager()` | 0x49EA74 | L |
| CAccidentManager | `CAccidentManager::ComputeNoOfFreeAccidents() const` | 0x49EC80 | L |
| CAccidentManager | `CAccidentManager::GetNearestFreeAccident(CVector const&, bool)` | 0x49ECF0 | L |
| CAccidentManager | `CAccidentManager::GetNearestFreeAccidentExceptThisOne(CVector const&, CAccident*, bool)` | 0x49EDB8 | L |
| CFileLoader | `CFileLoader::LoadLine(unsigned long long)` | 0x4D007C | P |
| CFileLoader | `CFileLoader::LoadAtomicFile2Return(char const*)` | 0x4D01C4 | P |
| CFileLoader | `CFileLoader::SetRelatedModelInfoCB(RpAtomic*, void*)` | 0x4D0364 | P |
| CFileLoader | `CFileLoader::LoadAtomicFile(RwStream*, unsigned int)` | 0x4D046C | P |
| CFileLoader | `CFileLoader::LoadClumpFile(RwStream*, unsigned int)` | 0x4D054C | P |
| CFileLoader | `CFileLoader::StartLoadClumpFile(RwStream*, unsigned int)` | 0x4D071C | P |
| CFileLoader | `CFileLoader::FinishLoadClumpFile(RwStream*, unsigned int)` | 0x4D07A4 | P |
| CFileLoader | `CFileLoader::LoadCollisionFile(unsigned char*, unsigned int, unsigned char)` | 0x4D0840 | P |
| CFileLoader | `CFileLoader::LoadCollisionModel(unsigned char*, CColModel&, char const*)` | 0x4D0AA0 | P |
| CFileLoader | `CFileLoader::LoadCollisionModelVer2(unsigned char*, unsigned int, CColModel&, char const*)` | 0x4D0E74 | P |
| CFileLoader | `CFileLoader::LoadCollisionModelVer3(unsigned char*, unsigned int, CColModel&, char const*)` | 0x4D1294 | P |
| CFileLoader | `CFileLoader::LoadCollisionModelVer4(unsigned char*, unsigned int, CColModel&, char const*)` | 0x4D1928 | P |
| CFileLoader | `CFileLoader::LoadObjectInstance(char const*)` | 0x4D206C | P |
| CFileLoader | `CFileLoader::LoadObjectInstance(CFileObjectInstance*, char const*)` | 0x4D20FC | P |
| CFileLoader | `CFileLoader::LoadCarGenerator(CFileCarGenerator*, int)` | 0x4D25F0 | P |
| CSerializedColTrianglePlane | `CSerializedColTrianglePlane::Fixup(CSerializedColTrianglePlane*, int)` | 0x4D2780 | L |
| CFileMgr | `CFileMgr::Initialise()` | 0x4D282C | T |
| CFileMgr | `CFileMgr::LoadFile(char const*, unsigned char*, int, char const*)` | 0x4D2A80 | P |
| CFileMgr | `CFileMgr::OpenFileForWriting(char const*)` | 0x4D2C4C | P |
| CFileMgr | `CFileMgr::Read_old(unsigned long long, char*, int)` | 0x4D2C64 | P |
| CFileMgr | `CFileMgr::ReadBytes(unsigned long long, char*, int)` | 0x4D2C8C | P |
| CFileMgr | `CFileMgr::Write(unsigned long long, char*, int)` | 0x4D2CB4 | P |
| CFileMgr | `CFileMgr::ReadLine(unsigned long long, char*, int)` | 0x4D2D48 | P |
| CFileMgr | `CFileMgr::CloseFile(unsigned long long)` | 0x4D2F4C | P |
| CFileMgr | `CFileMgr::GetTotalSize(unsigned long long)` | 0x4D2F68 | P |
| CFileMgr | `CFileMgr::Tell(unsigned long long)` | 0x4D2F6C | P |
| CVehicle | `CVehicle::SetupLighting()` | 0x4F5C0C | P |
| CVehicle | `CVehicle::RemoveLighting(bool)` | 0x4F5CE4 | P |
| CFileLoader | `CFileLoader::LoadLevel(char const*)` | 0x551CEC | T |
| CFileLoader | `CFileLoader::LoadTexDictionary(char const*)` | 0x55223C | P |
| CFileLoader | `CFileLoader::AddTexDictionaries(RwTexDictionary*, RwTexDictionary*)` | 0x5522C0 | P |
| CFileLoader | `CFileLoader::LoadCollisionFile(char const*, unsigned char)` | 0x5522DC | P |
| CFileLoader | `CFileLoader::LoadAtomicFile(char const*)` | 0x5524A0 | P |
| CFileLoader | `CFileLoader::LoadClumpFile(char const*)` | 0x552518 | P |
| CFileLoader | `CFileLoader::LoadObjectTypes(char const*)` | 0x5525AC | P |
| CObjectData | `CObjectData::Initialise(char*, bool)` | 0x5536AC | P |
| CVehicleModelInfo | `CVehicleModelInfo::SetupCommonData()` | 0x553C18 | T |
| CFileLoader | `CFileLoader::LoadScene(char const*)` | 0x553DBC | P |
| CFileLoader | `CFileLoader::SaveTexDictionary(RwTexDictionary*, char const*)` | 0x554644 | P |
| CFileLoader | `CFileLoader::FindRelatedModelInfoCB(RpAtomic*, void*)` | 0x5546C8 | P |
| CFileLoader | `CFileLoader::LoadObject(char const*)` | 0x5547BC | P |
| CFileLoader | `CFileLoader::LoadTimeObject(char const*)` | 0x554970 | P |
| CFileLoader | `CFileLoader::LoadWeaponObject(char const*)` | 0x554B80 | P |
| CFileLoader | `CFileLoader::LoadClumpObject(char const*)` | 0x554C54 | P |
| CFileLoader | `CFileLoader::LoadAnimatedClumpObject(char const*)` | 0x554D14 | P |
| CFileLoader | `CFileLoader::LoadVehicleObject(char const*)` | 0x554EA4 | P |
| CFileLoader | `CFileLoader::LoadPedObject(char const*)` | 0x5553E4 | P |
| CFileLoader | `CFileLoader::LoadPedPathNode(char const*, int, int)` | 0x555694 | P |
| CFileLoader | `CFileLoader::LoadCarPathNode(char const*, int, int, bool)` | 0x5557F8 | P |
| CFileLoader | `CFileLoader::Load2dEffect(char const*)` | 0x55598C | P |
| CFileLoader | `CFileLoader::LoadTXDParent(char const*)` | 0x556280 | P |
| CFileLoader | `CFileLoader::ReloadObjectTypes(char const*)` | 0x556340 | L |
| CFileLoader | `CFileLoader::ReloadPaths(char const*)` | 0x556344 | P |
| CFileLoader | `CFileLoader::LoadZone(char const*)` | 0x556794 | P |
| CFileLoader | `CFileLoader::LoadCullZone(char const*)` | 0x556840 | P |
| CFileLoader | `CFileLoader::LoadOcclusionVolume(char const*, char const*)` | 0x55696C | P |
| CFileLoader | `CFileLoader::LoadAudioZone(char const*)` | 0x556A84 | P |
| CFileLoader | `CFileLoader::LoadEntryExit(char const*)` | 0x556B80 | P |
| CFileLoader | `CFileLoader::LoadGarage(char const*)` | 0x556D64 | P |
| CFileLoader | `CFileLoader::LoadPickup(char const*)` | 0x556E14 | P |
| CFileLoader | `CFileLoader::LoadCarGenerator(char const*, int)` | 0x556EA8 | P |
| CFileLoader | `CFileLoader::LoadStuntJump(char const*)` | 0x556F2C | P |
| CFileLoader | `CFileLoader::LoadTimeCyclesModifier(char const*)` | 0x557000 | P |
| CFileLoader | `CFileLoader::LoadCollisionFileFirstTime(unsigned char*, unsigned int, unsigned char)` | 0x5570C0 | P |
| CVehicleModelInfo | `CVehicleModelInfo::LoadVehicleColours()` | 0x557D10 | P |
| CVehicleModelInfo | `CVehicleModelInfo::LoadVehicleUpgrades()` | 0x5582F8 | P |
