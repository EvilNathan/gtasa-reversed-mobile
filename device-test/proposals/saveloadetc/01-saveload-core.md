# Proposal adapter A/B — SAVELOAD-CORE (Worker 1/10)

Slice: `CGenericGameStorage`, `CPools`, `CTheScripts`, `C_PcSave`, fungsi bebas
SaveLoad, dan `*SaveStructure` (CObject/CPed/CVehicle/CPlayerPedData/
CPlayerInfo/CGangWars). Daftar diambil persis dari
`ledger/functions-arm64.csv` (`subsystem=SaveLoad`, `status!=verified`,
class di atas + class kosong): **45 fungsi**, semua status `reversed`.
Di luar slice (worker lain / sudah verified): `CSimpleVariablesSaveStructure`,
`CPostEffectsSaveStructure`, `CDate`, Save/Load per-subsistem lain
(CGarages, CRadar, dst), `CPed/CVehicle/CObject::Save/Load` itu sendiri,
work-buffer/fence/version/name yang sudah verified di
`device-test/native/tests/test_models_misc.cpp`
(`saveload/workbuffer_fence`, `saveload/version_name_date`,
`saveload/serialize_copies`).

Draft adapter pendamping: `01-saveload-core.cpp` di direktori ini
(**draft, belum dikompilasi/dijalankan**; tidak masuk glob
`native/tests/*.cpp` di `build_apk.sh`, jadi tidak mengganggu wave14).

## Ringkasan klasifikasi

Definisi yang dipakai (agar keputusan `verified` jujur):

- **Bisa A/B langsung** — fixture sintetis (buffer ABI + global di-seed per
  sisi) menjangkau jalur utama fungsi; output/side-effect terbandingkan.
- **Parsial** — minimal satu jalur non-trivial (cabang/loop/transformasi
  data) bisa A/B terisolasi, tetapi jalur inti lain butuh file/state hidup.
  Lulus parsial **tidak** cukup sendirian untuk menaikkan ke `verified`
  tanpa catatan scope dari koordinator.
- **Tidak bisa** — hanya early-exit/no-op/count=0 trivial yang terisolasi,
  atau inti fungsi butuh state game/file/streaming/world hidup.

| Kelas | Langsung | Parsial | Tidak | Total |
|---|---:|---:|---:|---:|
| `*SaveStructure` (6 pasang) | 11 | 1 | 0 | 12 |
| Fungsi bebas (`IsGameResuming`, `Save/LoadBriefs`) | 3 | 0 | 0 | 3 |
| `C_PcSave` | 1 | 3 | 1 | 5 |
| `CGenericGameStorage` | 0 | 6 | 4 | 10 |
| `CPools` | 3 | 4 | 3 | 10 |
| `CTheScripts` | 2 | 3 | 0 | 5 |
| **Total** | **20** | **17** | **8** | **45** |

Temuan terpenting:

1. **SaveStructure adalah kemenangan termurah**: 11/12 langsung, murni
   salin field + matematika matriks, tanpa file/pool/world. Satu-satunya
   pengecualian `CPedSaveStructure::Extract` jalur senjata terisi
   (streaming model senjata).
2. **Save-side pool bisa, load-side pool tidak**: `SavePedPool/
   SaveVehiclePool/SaveObjectPool` hanya membaca pool + menulis work
   buffer (vtable stub perekam menggantikan `CPed/CVehicle::Save` yang
   bukan slice ini). Sebaliknya `Load*Pool` mengalokasi dari pool asli,
   menjalankan ctor entity, streaming model, dan `CWorld::Add` — tidak
   terisolasi kecuali ekor `LoadVehiclePool` count=0.
3. **Semua yang menyentuh file save asli berhenti di pemetaan
   `OS_File*` area 1 (MyDocuments)**. `CFileMgr::SetDirMyDocuments()`
   hanya menyetel `fileDataArea=1`; pemetaan ke filesystem Android ada di
   platform layer `OS_FileOpen` (0x31B7CC, belum reversed di slice ini)
   dan **belum terbukti** apakah itu direktori aplikasi test atau
   `/sdcard/GTASA`. README device-test: `/sdcard/GTASA` read-only untuk
   tes, jangan dimodifikasi. Jadi jalur file-sukses (Open/Close/Check/
   Populate/Delete) hanya parsial sampai ada probe pemetaan dengan nama
   file unik yang aman; jangan pernah menunjuk nama slot asli
   (`GTASAsf1.b` dst) dari adapter.
4. **Binding global rev harus diverifikasi per simbol sebelum seeding.**
   Preseden `test_models_misc.cpp`: sebagian referensi asm-label di TU rev
   (`UseDataFence`, `TotalLoadSize`, `DefaultPCSaveFileName`, fence)
   teramati membaca global original, bukan rev. Adapter di draft ini
   dirancang binding-agnostic: seed global original **dan** rev identik,
   jalankan satu sisi, snapshot, seed ulang, jalankan sisi lain,
   bandingkan snapshot (pola delta `TotalLoadSize` yang sudah verified).
   Sebelum integrasi, cek dengan `llvm-nm` pada `libgtarev_prefixed.a`
   simbol mana yang benar-benar `rev_`-bound.
5. `GenericSave/GenericLoad/SaveSlot` inti tidak bisa diverifikasi
   terisolasi: 29 block dari seluruh state game. Early-exit gagal-buka-file
   saja tidak dihitung sebagai bukti (klasifikasi tidak-bisa).

## Format save & kebutuhan state (dari source reversed)

Sumber: `source/game/Core/GenericGameStorage.cpp`,
`source/game/Core/PcSave.cpp`, `source/game/Core/Pools.cpp`,
`source/game/Scripts/TheScripts.cpp`, `source/game/Core/SaveGameOverlay.cpp`.

- **Nama file**: `GTASAsf<slot+1>.b` (slot 0–8; 6/7 cloud:
  `GTASAsf<slot+1>_<RockstarID>.b`), marketing `GTASAmf<slot+1>.b` bila
  byte `FrontEndMenuManager+0xC0` (`m_bUseDebugScripts`) menyala.
  `DefaultPCSaveFileName[260]="GTASAsf"`, `MarketingPCSaveFileName[260]=
  "GTASAmf"`. `SetSaveDirectory(dir)` kuirk: kedua sprintf masuk ke
  `DefaultPCSaveFileName` (`<dir>\GTASAmf` lalu ditimpa `<dir>\GTASAsf`),
  marketing tidak pernah disentuh.
- **Lokasi**: `CFileMgr::SetDirMyDocuments()` → `fileDataArea=1`, lalu
  `OpenFile(name,"rb"/"wb")`; `SetDir("")` sesudahnya. Jalur absolut tidak
  ada di kode reversed; jangan asumsikan `/sdcard/GTASA`.
- **Struktur file**: 29 block berurutan, tiap block diawali tag 5 byte
  `"BLOCK"` (`ms_BlockTagName[6]`). Urutan `eBlocks` 0–28:
  SIMPLE_VARIABLES, SCRIPTS, POOLS, GARAGES, GAMELOGIC, PATHS, PICKUPS,
  PHONEINFO (tag saja), RESTART, RADAR, ZONES, GANGS, CARGENERATORS,
  PEDGENERATORS (tag saja), AUDIOSCRIPTOBJECT (tag saja), PLAYERINFO,
  STATS, SETPIECES, STREAMING, PEDTYPE, TAGS, IPLS, SHOPPING, GANGWARS,
  STUNTJUMPS, ENTRYEXIT, RADIO, USER_3DMARKERS, POSTEFFECTS.
  Sesudah block terakhir: `SaveBriefs()`, padding posisi buffer ke 64996
  dengan **byte basi** work buffer (kuirk), lalu checksum.
- **Work buffer**: alokasi 65001 byte, flush di 65000, checksum append di
  ≥64997 (rekursi `SaveWorkBuffer(false)` menghitung ulang checksum —
  kuirk). Checksum = jumlah byte (uint32) semua yang di-flush, ditulis
  sebagai 4 byte terakhir file. `CheckDataNotCorrupt` menjumlah ulang per
  chunk 65000 dan membandingkan dengan 4 byte terakhir; chunk baca harus
  kelipatan 4 (`LoadWorkBuffer` menolak selain itu).
- **Versi**: uint32 pertama SimpleVariables (0x1AC byte, dibaca
  `PopulateSlotInfo` dari offset file 5) = `CKeyGen::GetKey("GTASA<n>")`,
  current n=4. Load menolak versi ≤1 (`out=true`, `ms_bLoading` tertinggal
  true), versi 2 menyalakan `UseDataFence`, versi <3 tanpa block
  POSTEFFECTS. Nama save GXT 0x30 byte di SimpleVariables+4;
  `TopLineEmptyFile="THIS FILE IS NOT VALID YET"` dibandingkan 26 byte.
- **Data fence** (versi 2 / mission save): uint16
  `(0x4000 + currentSaveFenceCount++)` sebelum banyak nilai;
  `ReadDataFence` membuang 2 byte tanpa validasi dan tanpa menaikkan
  counter load.
- **Pool di file** (`BLOCK_POOLS`): ped = count, lalu per ped
  ref/modelIndex/pedType (+nama 9 byte bila model 290–299) +
  `CPed::Save`; vehicle = count, ref/modelIndex + `CVehicle::Save`
  (+train flags/bDisableRandomTrains) + 9 ref penumpang, lalu fence +
  ref remote vehicle, target kamera (type+ref; **asimetri kuirk**: save
  tidak menulis apa pun bila target null, load selalu membaca type),
  fence + ref towed. Object = fence+count (count=0 → `ms_bFailed=1`,
  return false — kuirk), per object fence+ref, fence+modelIndex,
  ukuran 0x34, `CObjectSaveStructure` 0x34 byte. Mission save menambah
  ped tasks/groups/decision-maker dump 0xF1C0/onscreen timer/audio/
  densitas/`SaveAfter`.
- **Scripts di file**: `varSpaceSize` int32 dari `ScriptSpace+3`
  (unaligned), isi ScriptSpace per chunk 65000, ScriptsForBrains
  70×20 byte, BuildingSwap 25, Invisibility 20 (load: dibaca lalu
  dibuang), VehicleModelsBlocked 20, ConnectLods 10×8, AnimGroups 8×20,
  lalu running scripts (index int16, streamedIndex, block 0x100,
  offset PC/stack relatif ScriptSpace; mission script menambah dua chunk
  ScriptSpace 0x86C4 + local vars 0x1000).
- **Briefs**: 20 `CPreviousMessage` (0x30): length int32 (0 bila
  pMessage null), label, 6 angka; fence sebelum tiap nilai bila aktif.
  Load: length<1 mengosongkan label+pMessage; length>8 meluber dari
  TextLabel[8] (kuirk, jangan diuji).

## Pola fixture yang dipakai draft

Mengikuti preseden `test_entity.cpp` (buffer ABI raw, offset dari header,
header source tidak di-include), `test_models_misc.cpp` (work buffer per
sisi, seed global kedua sisi, normalisasi pointer), dan wave13/14
(fake pool stride asli: ped 0x9C8, vehicle 0xC68, object 0x220;
`CPool` 0x20: storage/flags/size/freeIndex; flag bit7=free, 7 bit bawah
generasi; ref = `index<<8 | flag`).

- **WorkSide**: buffer 128 KiB per sisi dipasang ke
  `_ms_WorkBuffer/ms_WorkBufferPos/ms_WorkBufferSize/ms_bFailed` kedua
  sisi; fence globals (`UseDataFence/currentSaveFenceCount/
  currentLoadFenceCount/DataFence=0x4000`) di-seed; bandingkan byte
  buffer + pos + counter sesudah tiap sisi (seed ulang di antaranya).
- **FakePool**: storage+flags adapter, dipasang ke
  `CPools::ms_pPedPool/ms_pVehiclePool/ms_pObjectPool` original dan rev
  bergantian per sisi yang diuji (simpan/pulihkan pointer lama).
- **Vtable stub perekam** untuk `CPed::Save` (slot 25) dan
  `CVehicle::Save` (slot 65): fungsi adapter yang sama dipasang di buffer
  kedua sisi, mencatat urutan `this` sebagai index pool. Ini mengisolasi
  logika pool dari Save entity (slice worker lain); jangan klaim
  `CPed/CVehicle::Save` teruji dari case ini.
- **Normalisasi pointer**: hasil pointer (zona gang war, entity
  LoadAfter, pMessage brief) dibandingkan sebagai offset/index terhadap
  base per sisi atau null/non-null + isi, tidak pernah alamat mentah.
- **Float**: matriks identitas + translasi; heading `atan2f` dan matriks
  terkompresi dibandingkan dengan toleransi framework (`expectMem`
  near-float), bukan bitwise murni.

## Klasifikasi per fungsi (45)

### *SaveStructure — 11 langsung, 1 parsial

| Fungsi | Alamat | Kelas | Alasan + kebutuhan state |
|---|---|---|---|
| `CObjectSaveStructure::Construct(CObject*)` | 0x576540 | Langsung | Buffer CObject 0x1F8 pola + `m_pMat`→matriks 0x50 valid; `CompressFromFullMatrix` murni. Bandingkan struct 0x34 (prefill pola sama agar padding setara). Tanpa null-check: jangan uji `m_pMat=null`. |
| `CObjectSaveStructure::Extract(CObject*)` | 0x57663C | Langsung | Struct pola → object+matriks buffer. Kuirk `ObjectCreatedBy` dipaksa 2 dan 7 bit physical flags teruji. |
| `CPedSaveStructure::Construct(CPed*)` | 0x576758 | Langsung | Ped 0x988 pola, dua varian `m_pMat`/transform; `m_pLastEntryExit=null`→index −1, plus varian linked dengan fake `CEntryExitManager::mp_poolEntryExits` per sisi (objects base + areacode di pLink+0x32). Senjata salin raw 13×0x1C. |
| `CPedSaveStructure::Extract(CPed*)` | 0x576960 | **Parsial** | Semua senjata `WEAPONTYPE_UNARMED`: penuh (posisi/heading/health, `SetCharCreatedBy`, `SetCurrentWeapon`, flags hanya bila `IsMissionSave`, entry-exit index via fake pool flags). Senjata terisi memanggil `CWeaponInfo::GetWeaponInfo` + `CStreaming::RequestModel/LoadAllRequestedModels` + `GiveWeapon` — butuh tabel weapon/model streaming, tidak terisolasi. |
| `CVehicleSaveStructure::Construct(CVehicle*)` | 0x576AF8 | Langsung | Vehicle 0x758 pola + matriks; `CMatrixSerialize::operator=` murni. Bandingkan 0x80. |
| `CVehicleSaveStructure::Extract(CVehicle*)` | 0x576BA8 | Langsung | `m_pMat` non-null (hindari `AllocateMatrix`); `SetMatrix` salin matriks. `SetVehicleCreatedBy` dengan nilai sama = no-op; varian beda menyentuh counter `CCarCtrl::UpdateCarCount` — seed+snapshot counter per sisi. |
| `CPlayerPedDataSaveStructure::Construct(CPlayerPedData*)` | 0x576C80 | Langsung | Data 0xD8, `m_Wanted`→buffer CWanted, `m_pClothes`→0x78. Salin murni, truncasi wanted level ke uint8 teruji. |
| `CPlayerPedDataSaveStructure::Extract(CPlayerPedData*)` | 0x576CDC | Langsung | Kebalikannya; padding 0x05–0x07/0x81–0x83 tidak ditulis kedua sisi (prefill sama). |
| `CPlayerInfoSaveStructure::Construct(CPlayerInfo*)` | 0x576D38 | Langsung | Salin field murni dari buffer 0x1D8; kuirk `TimeLastEaten` int16→byte rendah. |
| `CPlayerInfoSaveStructure::Extract(CPlayerInfo*)` | 0x576DCC | Langsung | Salin murni; kuirk double-store CarDensity + zero-extend TimeLastEaten. |
| `CGangWarsSaveStructure::Construct()` | 0x576E68 | Langsung | Seed statik `CGangWars` + `CTheZones::ZoneInfoArray[380]/NavigationZoneArray[380]` + count per sisi; pointer zona = elemen array/null/di luar array (→−1, aman, hanya compare pointer). |
| `CGangWarsSaveStructure::Extract()` | 0x577054 | Langsung | Index −1→null dan index valid saja; hasil pointer dinormalisasi ke index. Index liar = pointer liar unchecked (kuirk) — jangan diuji. |

### Fungsi bebas — 3 langsung

| Fungsi | Alamat | Kelas | Alasan + kebutuhan state |
|---|---|---|---|
| `IsGameResuming(bool)` | 0x574A20 | Langsung | Seed `DoingCheckpointLoad` per sisi {0,1,0xFF}×clear{false,true}; bandingkan return + global sesudahnya. Cek binding rev (extern di MiscFree5.cpp). |
| `SaveBriefs()` | 0x582370 | Langsung | Seed `CMessages::PreviousBriefs[20]` per sisi (label, pMessage sentinel non-null/null, 6 angka); work buffer fence off + on. Kuirk label kosong tapi pMessage ada: hanya length 0. |
| `LoadBriefs()` | 0x582780 | Langsung | Stream disiapkan; seed `TheText` kosong per sisi (KeyArray count 0) agar `CText::Get` mengembalikan error string per sisi; pMessage dinormalisasi non-null+isi. Batasi length ≤7; length>8 meluber (kuirk) jangan diuji. |

### C_PcSave — 1 langsung, 3 parsial, 1 tidak

| Fungsi | Alamat | Kelas | Alasan + kebutuhan state |
|---|---|---|---|
| `C_PcSave::SetSaveDirectory(const char*)` | 0x5D42D8 | Langsung | Seed `Default/MarketingPCSaveFileName` kedua sisi, dir pendek; bandingkan 260+260 byte. Kuirk marketing tak tersentuh teruji. Pulihkan global sesudahnya. |
| `C_PcSave::GenerateGameFilename(int,char*)` | 0x5D444C | Parsial | Slot non-cloud + byte marketing `FrontEndMenuManager+0xC0` langsung. Slot cloud 6/7 memanggil `GetRockstarID()` (import SCAnd) — return di test app belum terbukti, jangan panggil sebelum probe. |
| `C_PcSave::DeleteSlot(signed char)` | 0x5D4708 | Parsial | File tak ada: `OS_FileDelete` area 1 + `OpenFile rb` gagal → true, `PcSaveHelper.ErrorCode=0`. Jalur file-ada butuh file dummy di area dokumen (pemetaan belum terbukti); jangan sentuh nama slot asli. |
| `C_PcSave::PopulateSlotInfo()` | 0x5D44E8 | Parsial | Semua slot kosong: `ms_Slots=1`, nama/tanggal dikosongkan, `CheckDataNotCorrupt` gagal → `TheText.Get("FEC_SLC")`+`InsertNumberInString` (seed TheText kosong). Slot valid butuh file header 0x1AC + checksum + GXT termuat. |
| `C_PcSave::SaveSlot(signed char,bool)` | 0x5D4338 | Tidak | Inti = `DoGameSpecificStuffBeforeSave` + `GenericSave(0)` menulis file dari seluruh state game (+upload SC cloud slot 6/7). Jalur gagal saja trivial. |

### CGenericGameStorage — 6 parsial, 4 tidak

| Fungsi | Alamat | Kelas | Alasan + kebutuhan state |
|---|---|---|---|
| `OpenFileForWriting()` | 0x5747BC | Parsial | Gagal (nama mustahil di `ms_ValidSaveName`) → false + `PcSaveHelper=4`. Sukses menulis file area dokumen + alokasi work buffer 65001; hanya sesudah probe pemetaan + nama unik + cleanup. |
| `CloseFile()` | 0x574854 | Parsial | `DeleteWorkBuffer` teruji: `_ms_WorkBuffer` menunjuk heap adapter per sisi → sesudahnya null + `ms_WorkBuffer` nol. `FileMgrCloseFile(handle invalid/0)` perilaku platform bersama; sukses butuh handle nyata. |
| `OpenFileForReading(char*,uint)` | 0x574EFC | Parsial | Konstruksi `ms_LoadFileName/ms_LoadFileNameWithPath` (non-cloud/marketing) + file tak ada → false + ErrorCode 4. Sukses butuh file dummy; cloud butuh `GetRockstarID`. |
| `CheckSlotDataValid(int,bool)` | 0x5757D4 | Parsial | Slot kosong → false + `PcSaveHelper=7` (`deleteRwObjects` tak terpanggil). Valid butuh file checksum benar + `CStreaming::DeleteAllRwObjects` (RW/streaming). |
| `CheckDataNotCorrupt(int,char*)` | 0x575874 | Parsial | File tak ada → false. Logika checksum (sum byte, 4 byte terakhir, chunk kelipatan 4) hanya teruji dengan file dummy terkontrol di area dokumen. |
| `DoAnytimeSavingStuffAfterSucessLoad()` | 0x5D40CC | Parsial | `anytimeMissionScript[0]=0`: `CMessages::ReloadPreviousBriefArray` (seed briefs + TheText kosong) + clear. Non-kosong memanggil `CText::LoadMissionText` (file TEXT). |
| `GenericSave(int)` | 0x5743A4 | Tidak | 29 block seluruh state game + file + padding byte basi + `CPad::FixPadsAfterSave`. Pool/global kosong = crash, bukan fixture. |
| `GenericLoad(bool&)` | 0x574A40 | Tidak | Baca file + semua block Load + streaming + `DoGameSpecificStuffAfterSucessLoad`. File-tak-ada early-exit trivial saja. |
| `DoGameSpecificStuffAfterSucessLoad()` | 0x5D4124 | Tidak | `CText::Load` file, sort collision, load scene streaming, rebuild clothes player, `CWorld/CTheScripts::Process`. Butuh player/world hidup. |
| `DoGameSpecificStuffBeforeSave()` | 0x5D4238 | Tidak | Ropes/pickups/gang-war/stats/pass-time + deref player ped (`Players[0].pPed+0x6AC`, `FindPlayerPed(-1)`). Fake ped saja tidak mengisolasi helper-nya. |

### CPools — 3 langsung, 4 parsial, 3 tidak

| Fungsi | Alamat | Kelas | Alasan + kebutuhan state |
|---|---|---|---|
| `SavePedPool()` | 0x57AC84 | Langsung | Fake ped pool stride 0x9C8; player (pedType 0) vs non-player × `IsMissionSave`; model spesial 290–299 dengan fake `CModelInfo::ms_modelInfoPtrs` (nama di +0xC); vtable stub slot 25 perekam. Bandingkan stream + urutan stub. |
| `SaveVehiclePool()` | 0x579548 | Langsung | Fake vehicle pool 0xC68; predikat simpan (createdBy/driver player/mission), train type 6, 9 ref penumpang, remote vehicle `Players[0]+0xE0`, target kamera `TheCamera+0x938` (null/vehicle/ped), towed via player ped `m_pMyVehicle+0x640`; stub slot 65. Seed `CWorld::Players/TheCamera` per sisi. |
| `SaveObjectPool()` | 0x57A35C | Langsung | Fake object pool 0x220, `ObjectCreatedBy=2` vs lain, matriks valid; Construct asli slice ini. Count=0 → false+`ms_bFailed=1` kuirk. Fence on/off. |
| `SavePedTasks()` | 0x57AEDC | Parsial | `CTaskSequences::Save` dengan global sequences kosong ter-seed (stream 0x100+0x40+type −1 deterministik) + fake ped pool; ped non-mission → ref −1. Ped mission + intelligence memanggil `CPedIntelligence::Save` (slice lain, state task). |
| `LoadPedTasks()` | 0x57C03C | Parsial | Stream sequences kosong + fence + count dengan ref −1 (skip). Ref valid mission ped → `CPedIntelligence::Load` + `loadingPed`; di luar isolasi. |
| `LoadVehiclePool()` | 0x579D9C | Parsial | Count=0: ekor bermakna — remoteRef −1, targetType 0/2/3, towedRef −1/valid di fake pool, `TheCamera+0x370` fallback ke player ped. Count>0: streaming+ctor subclass+world+task masuk kendaraan, tidak terisolasi. |
| `Save()` | 0x57A9F8 | Parsial | `IsMissionSave=0`: komposisi penuh tiga Save*Pool fixture di atas, return dari SaveObjectPool. Mission=1 menambah groups/decision dump/audio/SaveAfter (slice lain). |
| `LoadPedPool()` | 0x57BE6C | Tidak | Count>0: request model/streaming, `operator new(handle)` pool asli, ctor ped subclass, `CPed::Load`, `CWorld::Add`. Count=0 trivial. |
| `LoadObjectPool()` | 0x57A650 | Tidak | Count>0: convert dummy slot lama, ctor CObject dari model info, dedupe dupPos, `CWorld::Add/Remove`. Count=0 kuirk false saja. |
| `Load()` | 0x57BD48 | Tidak | Komposisi Load*Pool di atas; mission menambah groups/decision/timer/audio/LoadAfter. Kosong saja trivial. |

### CTheScripts — 2 langsung, 3 parsial

| Fungsi | Alamat | Kelas | Alasan + kebutuhan state |
|---|---|---|---|
| `SaveAfter()` | 0x57BADC | Langsung | Seed `EntitiesWaitingForScriptBrain[150]` per sisi: null, type lain, entity vehicle/ped/object di fake pool (ref dari Get*Ref), brainIndex; fence on/off. Bandingkan stream. |
| `LoadAfter()` | 0x57C7BC | Langsung | Stream 150 entri disiapkan; fake pool flags valid; hasil entity dinormalisasi ke index pool, brainIndex + pos buffer dibandingkan. Ref −1/type invalid termasuk. |
| `Save()` | 0x57D88C | Parsial | State kosong terkendali penuh: ScriptSpace seed kecil (`varSpaceSize` di +3), brains/swap/invisibility/blocked/connect/anim-groups seed, `pActiveScripts=null`, `CScriptResourceManager::Save` kosong, IsOddJob 0. Script non-mission mungkin dengan fake CRunningScript; mission/streamed + building swap non-null di luar. Side-effect `IsMissionSave/Load=0` dibandingkan. |
| `Load()` | 0x57E500 | Parsial | Stream kosong yang sama; `Init()` di awal me-reset ScriptSpace/idle scripts/brains/resource manager (snapshot sebagian). Count>0 `StartNewScript`, mission chunk, anim group model≠−1, building swap type 2 di luar isolasi. |
| `DoScriptSetupAfterPoolsHaveLoaded()` | 0x57EF94 | Parsial | Handle −1 skip; handle stale (generasi flag tak cocok di fake object pool) → `ScriptConnectLodsFunction` false → kedua handle −1. Handle valid sukses menyentuh `CWorld::Remove/Add` + `SetupBigBuilding`. |

## Urutan implementasi yang disarankan

1. `savestructure_pure` + `savestructure_ped_gangwars` (12 fungsi,
   11 langsung + Extract ped unarmed) — tanpa global file/pool.
2. `briefs_resuming` + `pcsave_names` (SetSaveDirectory,
   GenerateGameFilename non-cloud, DoAnytime kosong).
3. `pools_save_fixture` (SavePed/Vehicle/ObjectPool + SaveAfter/
   LoadAfter + `CPools::Save` non-mission).
4. Parsial stream: `pools_load_tail` (LoadVehiclePool count=0,
   Save/LoadPedTasks kosong, DoScriptSetup stale) dan
   `scripts_save_load_empty`.
5. Probe pemetaan area dokumen (nama unik, bukan slot asli; cari file
   hasil, hapus sesudahnya) — hanya bila koordinator menyetujui; hasilnya
   menentukan apakah Open/Close/Check/Populate/Delete bisa naik dari
   parsial. Tanpa probe itu, jangan tulis file apa pun dari adapter.

## Risiko / yang belum terbukti

- Binding `rev_` vs original untuk global asm-label (fence, PcSaveHelper,
  DefaultPCSaveFileName, IsMissionSave, DoingCheckpointLoad, pool
  pointers, TheText, PreviousBriefs, statik CGangWars/CTheZones,
  EntitiesWaitingForScriptBrain, ScriptSpace) — verifikasi `llvm-nm`
  sebelum integrasi; draft sudah binding-agnostic lewat seed-snapshot
  per sisi, tetapi pointer pool yang dipasang harus ke sisi yang benar.
- `GetRockstarID`/`IsSCCloudAvailable`/`SaveGameToSCCloud` di test app:
  belum terbukti aman dipanggil; hindari slot cloud.
- `OS_FileClose(0)` dan `OS_FileDelete` area 1: perilaku platform
  bersama kedua sisi, hasil A/B bisa sama-sama error tanpa membuktikan
  logika rev — catat sebagai parsial.
- Stub vtable pool membuktikan logika pool, bukan `CPed/CVehicle::Save`;
  jangan masukkan simbol itu ke daftar DT_TEST case pool.
- Draft `.cpp` belum dikompilasi; offset yang ditandai `TODO(verify)`
  harus dicocokkan ke header sebelum dipindah ke `native/tests/`.
