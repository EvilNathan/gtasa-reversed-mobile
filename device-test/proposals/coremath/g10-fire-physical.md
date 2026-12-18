# Grup 10 Core/Math — CFireManager / CPhysical / sisanya: draft adapter A/B

Status: **proposal saja**. Tidak ada file bersama yang diubah, tidak ada
commit/push, tidak ada perangkat/ADB yang disentuh. Draft adapter untuk
yang bisa langsung ada di `g10-fire-physical-draft.cpp` (belum masuk
`cases.inc`, belum dikompilasi ke `libdtrev.so`, belum dijalankan di
perangkat — semua klaim perilaku di bawah TERAMATI dari `source/` +
ledger, bukan bukti device).

## Hitungan (di awal, sesuai permintaan)

Ekstraksi persis: `ledger/functions-arm64.csv`, `subsystem='Core/Math'`,
status efektif (sesudah `ledger/status-overrides.csv`) `!= 'verified'`,
`class` di daftar grup 10. Hasil **73 persis** seperti koreksi
(CFireManager 24, CPhysical 24, CMatrixLinkList 11, CPlayerPedData 7,
CTaskSimpleFight 3, cHandlingDataMgr 2, CDecisionMakerTypes 1,
CPtrListDoubleLink 1), semuanya `reversed`. Catatan: 73 baris ledger =
**69 alamat unik**; CFireManager C1/C2 + D1/D2 dan CPlayerPedData
C1/C2 + D1/D2 adalah alias alamat yang sama, jadi 4 baris tidak punya
badan terpisah — adapter tetap memanggil kedua simbolnya (pola
`test_maths.cpp` untuk alias CMatrix).

Klasifikasi:

| Kelas | Langsung | Parsial | Tidak-bisa | Total |
|---|---:|---:|---:|---:|
| CFireManager | 14 | 7 | 3 | 24 |
| CPhysical | 1 | 19 | 4 | 24 |
| CMatrixLinkList | 11 | 0 | 0 | 11 |
| CPlayerPedData | 3 | 4 | 0 | 7 |
| CTaskSimpleFight | 2 | 1 | 0 | 3 |
| cHandlingDataMgr | 0 | 2 | 0 | 2 |
| CDecisionMakerTypes | 0 | 1 | 0 | 1 |
| CPtrListDoubleLink | 0 | 1 | 0 | 1 |
| **Total** | **31** | **35** | **7** | **73** |

Definisi yang dipakai (konsisten untuk semua grup):

- **Langsung** — pola adapter yang sudah ada (buffer ABI mentah +
  sentinel, seed global skalar per-sisi, `srand`-sync) menutup cabang
  bermakna fungsi itu dengan aman; tidak perlu fake pool/world/file/
  FX/audio/model. Boleh masuk `DT_TEST`.
- **Parsial** — hanya subset cabang yang aman diisolasi (jalur
  early-return/no-op, entity/FX null, daftar kosong, fixture file
  read-only, fake pool/sector/model). **Jangan masukkan ke daftar
  `DT_TEST` apa adanya**: framework menaikkan semua simbol terdaftar
  ke `verified` bila case lulus, jadi bukti subset akan mengklaim
  lebih dari yang diuji. Integrator memutuskan: perluas cakupan dulu,
  atau jalankan sebagai case tanpa simbol terdaftar (bukti perilaku
  parsial, status tetap `reversed`).
- **Tidak-bisa** — jalur utama butuh state game/render/audio/world
  yang tidak bisa direproduksi terisolasi, atau subset amannya terlalu
  kecil/tidak bermakna. Structural saja, alasan dicatat.

Pola yang diikuti (dari `framework.h`, `test_entity.cpp`,
`test_core_util.cpp`, `test_maths.cpp`): adapter ABI mentah, header
`source/` tidak di-include, layout/offset disalin dari header pemilik,
buffer diisi sentinel agar field yang tidak disentuh ikut dibandingkan,
pointer hasil dibandingkan sebagai offset/indeks (bukan alamat mentah),
global per-sisi di-seed identik lalu di-restore, `rand()` libc bersama
di-`srand(seed)` ulang sebelum tiap sisi. Runner fork per case dengan
timeout 25 dtk (`loader.cpp`), jadi crash/hang satu case tidak
menjatuhkan run — tapi tetap dihindari by construction di bawah.

## Risiko utama lintas grup

1. **Audio/FX adalah tembok terbesar CPhysical + CFireManager.**
   Semua jalur *hit* `ApplyCollision*`/`ApplySoftCollision(CPhysical*)`
   memanggil `AudioEngine.ReportCollision` (global audio belum
   terinisialisasi di harness; perilaku/crash BELUM TERBUKTI), dan
   `StartFire*`/`ExtinguishPointWithWater` memanggil
   `FxManager_c::CreateFxSystem(g_fxMan, …)` + `FxSystem_c::Play/Kill`.
   Karena itu jalur hit/start tidak pernah diklaim langsung.
2. **World/sector/pool/model.** `Add/Remove/RemoveAndAdd`,
   `Process*SectorList`, `CheckCollision`, `PlacePhysical…`,
   `Dettach…` menyentuh `CWorld::ms_aSectors/ms_aRepeatSectors/
   ms_listMovingEntityPtrs`, pool `CPtrNodeDoubleLink`/
   `CEntryInfoNode` (operator new/delete pool, null sebelum
   `CPools::Initialise` → crash), dan
   `CModelInfo::ms_modelInfoPtrs[m_nModelIndex]->m_pColModel`
   (null → crash). Fake-nya mungkin (pola fake pool `test_events.cpp`,
   seed `ms_modelInfoPtrs` `test_models_misc.cpp`) tapi harus
   save/restore semua global per-sisi; mutasi global orig tidak boleh
   bocor ke case berikutnya (fork per case membantu, tapi di dalam
   satu case orig dan rev punya salinan global sendiri-sendiri).
3. **Vtable palsu.** Memanggil simbol mangled langsung melewati vptr
   untuk `this`, tapi panggilan virtual internal tidak:
   `CWorld::Add` → `entity->Add()` virtual, slot 50/54 di jalur
   special-col-model/ghost (`CallSlot50/54`), `IsGlassModel` slot 2
   model-info. Buffer mentah dengan vptr sentinel = crash. Adapter
   parsial yang menyentuhnya wajib memasang vptr per-sisi
   (`_ZTV9CPhysical + 0x10` sisi masing-masing) atau fake vtable.
4. **Fisika float / NaN / inf.** Massa 0/negatif, `turnMass` 0,
   normal nol/tidak satuan, `magA/magB = 0` (pembagian → NaN),
   kecepatan 1e20 (kuadrat → inf), `elasticity` NaN: perbandingan
   `vn >= 0` dengan NaN selalu false sehingga jalur hit tetap jalan
   (dan menabrak audio, lihat 1). `expectMem`/`NearF` framework
   menerima NaN-vs-NaN dan beda ~1 ULP sebagai near-miss; payload NaN
   dan tanda nol tidak dibedakan — catat sebagai batas bukti.
   `EffectiveMass` = `1/((door?0:1/(mult*mass)) + |cross|²/(mult*turnMass))`:
   penyebut 0 → inf, lalu impuls inf/NaN menyebar ke speed.
5. **Indeks tanpa bounds-check (quirk asli, jangan diuji OOB).**
   `CFireManager::{IsScriptFireExtinguished,RemoveScriptFire,
   SetScriptFireAudio,GetScriptFireCoords}(index)` mengindeks
   `m_Fires[60]` mentah; `LoadMeleeData` comboIndex/lineIndex bisa
   melewati `m_aComboData[13]`/`m_aHitOffset[7]`;
   `LoadEventIndices` menulis `indices[eventId]` mentah;
   `LoadHandlingData` nama tak dikenal → `veh=210` → tulis
   `m_aHandlingData[210]` OOB, baris `!` telanjang memakai
   `pBikeHand` basi/null. Adapter hanya memakai indeks/fixture sah.
6. **Hang.** Daftar intrusif siklik (`GetNum*`, `Flush`, sector list)
   loop selamanya; rect bound raksasa/NaN di `Add/RemoveAndAdd/
   CheckCollision/ProcessShift` → loop sektor tak berujung atau
   indeks sektor negatif (`sectorY*120+sectorX` dengan clamp
   -119..119 di source — posisi di luar ±3000 berbahaya). Batasi
   posisi/radius, topologi daftar selalu berujung sentinel/null.
7. **File I/O + state direktori global.** Tiga loader
   (`LoadEventIndices`, `LoadMeleeData`, `LoadHandlingData`/
   `Initialise`) membaca file game lewat `CFileMgr` (`SetDir` global
   per-sisi harus di-restore), `sscanf` tanpa batas ke buffer stack,
   dan perilaku file-hilang (`OpenFile` gagal → `ReadLine(0)`)
   BELUM TERBUKTI aman. Hanya fixture read-only salinan subset data
   (aturan README device-test: cache game tidak diubah), tidak pernah
   file hilang/korup.
8. **`rand()` + timer.** `StartFire*`, `Update` (riot/shadow),
   `ExtinguishPointWithWater` (steam), `StaticObjectBreakEffects`,
   `PlayerBreakStat` mengonsumsi `rand()` libc bersama: tanpa
   `srand`-sync per sisi, divergensi urutan konsumsi terlihat sebagai
   beda perilaku palsu. `CTimer::m_snTimeInMilliseconds/ms_fTimeStep/
   m_FrameCounter` dan `CTheScripts::pActiveScripts` di-seed per-sisi.

## Per kelas

### CFireManager (24) — `source/game/Core/FireManager.{h,cpp}`

Layout: `CFire` 0x38 × 60 + `m_nMaxGenerationsAllowed` @0xD20, total
0xD28, tanpa vtable. Flag byte @+0x00 (bit0 active, bit1 script,
bit2 noise, bit3 being-extinguished, bit4 first-generation, bit5..7
dipertahankan), `ScriptReferenceIndex` @+0x02, lokasi @+0x04,
`m_pEntityOnFire` @+0x10, `m_pEntityStartedFire` @+0x18,
`m_nTimeToBurn` @+0x20, `m_Strength` @+0x24, generasi @+0x28,
`m_RemovalDist` @+0x29, `m_fxSysPtr` @+0x30.

Langsung (14, di draft): C1, C2, Init, D1, D2, GetNumOfNonScriptFires,
FindNearestFire, PlentyFiresAvailable, IsScriptFireExtinguished,
ClearAllScriptFireFlags, SetScriptFireAudio, GetScriptFireCoords,
GetNumFiresInRange, GetNumFiresInArea.

- Ctor/Init: buffer sentinel membuktikan bit flag atas (0xE0)
  dipertahankan, `ScriptReferenceIndex=1`, strength 1.0, generasi 100,
  removal 60, `m_nMaxGenerationsAllowed=999999`; pad @+0x01 dan
  0x2A..0x2F tidak disentuh (ikut sentinel). Dtor = `ret` tunggal.
- Query: dummy entity bersama (hanya byte tipe @+0x5A dibaca
  FindNearestFire; ped=3 dilewati), jarak XY saja (z diabaikan —
  quirk), `bestDistSq` awal FLT_MAX sehingga distSq inf/NaN tidak
  pernah menang, tie → api pertama. PlentyFiresAvailable: true baru
  dari api inaktif ke-6 (uji batas 5 vs 6 — quirk `>4` sebelum
  increment). GetNumFiresInRange: `<= radius`, hanya
  `(flags&3)==1`; radius negatif/NaN → 0. GetNumFiresInArea: kotak
  inklusif, kotak terbalik (x1>x2) → 0, NaN → 0. Indeks script-fire
  hanya 0..59 (risiko 5).

Parsial (7): Shutdown, GetNextFreeFire, ExtinguishPoint,
ExtinguishPointWithWater, StartScriptFire, RemoveScriptFire,
RemoveAllScriptFires. Subset aman bersama: semua api
`m_fxSysPtr=nullptr` dan `m_pEntityOnFire=nullptr` sehingga
`ExtinguishInline` tidak memanggil `FxSystem_c::Kill` /
`CEntity::CleanUpOldReference` / slot back-pointer entity
(vehicle +0x5F8, ped +0x900). Yang teruji subset itu: mask flag
0xE4/0xE6, `m_nTimeToBurn=0`, urutan steal GetNextFreeFire (script+
first-gen terlindung), jarak 3D ExtinguishPoint (`< radius²` ketat,
radius negatif tetap menguadrat), RemoveScriptFire non-script = no-op.
ExtinguishPointWithWater subset: seed `ms_fTimeStep`,
`m_FrameCounter & 3 != 0` (hindari steam `g_fx+0x48` + rand),
`pActiveScripts=nullptr` kedua sisi (hindari cek nama script
`"firetru"` yang membaca `script+0x10` dan `next+0x10` tanpa null-check
pada next — crash bila daftar script 1 elemen), dan hindari cabang
perubahan int-strength yang memanggil CreateFireFx; cabang
strength<0 (extinguish mask 0xE6) aman. StartScriptFire subset:
entity=null + tidak ada api bebas (semua script+first-gen) → -1;
jalur utama butuh FX + `CTheScripts::GetNewUniqueScriptThingIndex`
(state script-thing global) + baca `gFireManager` global untuk clamp
generasi (bukan `this` — quirk; seed global kedua sisi bila jalur itu
pernah diuji).

Tidak-bisa (3): Update, StartFire(CVector,…), StartFire(CEntity*,…).
Update memanggil `CFire::ProcessFire` per api aktif, jalur riot
(`LaRiotsActiveHere` → posisi pemain/cheat, rand, TheCamera,
`FindGroundZFor3DCoord`, StartFire internal) dan clustering shadow
(`StoreStaticShadow`, rand); kekuatan NaN/≤-1 semua api membuat
original membaca `m_Fires[-1]` (source mencatat edge ini tidak
direproduksi — A/B di situ akan beda/crash, jangan diuji).
StartFire dua-duanya: `GetWaterLevelNoWaves` global air, rand+timer
untuk `m_nTimeToBurn`, Register/CleanUp reference, KillFx+CreateFireFx
(g_fxMan), dan versi entity menambah slot back-pointer
vehicle/ped/object (+0x1CC packed unaligned), `CDamageManager`
engine status, `CPed::IsPedInControl/IsPlayer`, `FindPlayerPed`,
`CCrime::ReportCrime`. Subset early-return-nya ada tapi terlalu kecil
untuk mengklaim fungsi 500/848 byte ini.

### CPhysical (24) — `source/game/Core/Physical.{h,cpp}`

Layout 0x198 (pola `test_entity.cpp`): `m_pMat` @0x18, entity flags
@0x28, `m_info` @0x5A (tipe 3 bit rendah, status 5 bit tinggi),
phys flags @0x64, move/turn speed @0x68/0x74, friction @0x80/0x8C,
mass @0xB0, turnMass @0xB4, COM @0xC8, entry list @0xD8, moving node
@0xE0, collision records @0xE9/0xF0, damage @0x124..0x148, attach
@0x150..0x180, shadow @0x190. Buffer parsial sering harus diperbesar
melewati 0x198 (field turunan vehicle/ped/object dibaca raw:
+0x1A4/+0x1C4 object, +0x538/+0x584/+0x58C/+0x6D8 ped,
+0x610/+0x640/+0x734/+0x738 vehicle) — adapter wajib mengalokasi
ukuran turunan terbesar yang disentuh cabang yang diuji.

Langsung (1, di draft): ApplyFriction(CPhysical*, float, CColPoint&).
Satu-satunya yang murni buffer+seed `CTimer::ms_fTimeStep`: empat
kombinasi pedPhysics, early-return vehicle, target kecepatan
tangensial, clamp `adhesiveLimit`, dv.z dinolkan kecuali pool-ball,
door/hanging (flag 0x60) melewati penulisan friction. Risiko float
penuh (risiko 4): mag=0 → dir NaN tapi `magA-target<=0` false untuk
NaN sehingga NaN menyebar; massa 0/negatif/inf; normal nol/NaN.
`m_pMat` per-sisi di-mask sebelum memcmp (alamat beda, isi sama).

Parsial (19) — subset aman + yang menghalangi jalur utama:

- D0: heap mentah 0x198 (bukan stack — D0 memanggil operator delete),
  shadow=null, entry list kosong, `m_pMat=null`; rantai dtor base
  (CEntity/CPlaceable: `gMatrixList`/`numMatrices`/`gDummyMatrix`)
  hanya aman pada konfigurasi itu.
- Add / Remove / RemoveAndAdd / AddToMovingList /
  RemoveFromMovingList: fake pool node+entry, seed/restore sector
  repeat + `ms_listMovingEntityPtrs`, fake model-info (radius kecil,
  posisi dalam ±3000, 1 sektor), tipe 2/3/4 saja (tipe lain → head
  null didereferensi original). Cabang BIGBuilding masuk
  `CEntity::Add/Remove` (sektor LOD) — pisahkan/tunda. RemoveAndAdd
  tanpa bounds-check rect (risiko 6).
- CheckCollision_SimpleCar: entry list kosong (scan-code global
  di-seed, jangan sampai wrap 0xFFFF → `ClearScanCodes` menyapu semua
  sektor) atau sector fake berisi node yang di-skip (self/scan-code
  sama/`bUsesCollision=0`/tidak touching). Node yang lolos masuk
  ProcessEntityCollision + SectorPointLoop (audio/friction).
- CheckCollision: seperti di atas + pre-pass ped (buffer ≥0x6E0,
  `IsPlayer` membaca field ped; jalur player+task-climb butuh
  intelligence fake @+0x538). Sektor kosong membuktikan rect/scan/
  flag, bukan tabrakan.
- ProcessCollisionSectorList_SimpleCar: `bUsesCollision=0` atau
  daftar object/vehicle kosong/ter-skip; jalur lolos = col-model +
  audio + `SwitchVehicleToRealPhysics`.
- TestCollision: `m_pMat` wajib ada (disalin/restore), applySpeed
  dua-duanya, sektor kosong; bit ped @+0x58C butuh buffer ped.
  Membuktikan flag 0x11000 dibersihkan dan matriks dipulihkan.
- ApplyCollision(CEntity*,…), ApplyCollisionAlt,
  ApplySoftCollision(CEntity*,…): subset *miss* (`vn>=0`, NaN
  dikecualikan karena NaN = hit) + ped-physics miss. Hit = audio
  (risiko 1). Alt menambah: attach soft-collision rekursif, slot 50
  special-col-model, subtype vehicle @+0x734, seed timer, akumulator
  move/turn; volume audio ped-branch register tak terinisialisasi di
  original (source mencatat deviasi 1.0 — A/B hit akan beda).
  Soft-entity non-ped sebenarnya hampir langsung (seed timer +
  5 global SOFTCOL_*, carline subtype-0 piece 13..16, subtype-1
  normalise normal — normal hasil proyeksi nol → Normalise quirk
  x=1), tapi cabang pedPhysics mendelegasikan ke ApplyCollision
  (audio), jadi tetap parsial.
- ApplyCollision(CPhysical*,…), ApplySoftCollision(CPhysical*,…):
  subset miss dua-badan/ped-ped + pre-pass static yang return false
  tanpa efek. Hit = audio dua arah; static-object = glass
  (model-info slot 2), ObjectDamage, hydrant/parking-meter FX+rand+
  pickup, PlayerBreakStat (Players global + stats + rand), cheat
  0x3E + FindPlayerVehicle, trailer @+0x640, link ped @+0x6D8,
  SafePositionTrick (ApplySpeed integrasi). Buffer turunan penuh.
- ProcessEntityCollision: fake col-model sphere kedua sisi +
  `ms_modelInfoPtrs` di-seed + matriks kedua entity ada (EnsureMatrix
  memakai pool `gMatrixList` global bila null); membuktikan count +
  collision records + bHasHitWall. Geometri `ProcessColModels`
  sendiri di luar fungsi ini — hasil count bergantung padanya.
- PlacePhysicalRelativeToOtherPhysical: `m_pRwObject=null` (hindari
  RW frame), seed timer, tapi `CWorld::Remove/Add` virtual +
  sector/pool/model (risiko 2+3).
- ApplyScriptCollision: position non-null (hindari col-model),
  subset miss (elasticity dipulihkan, impuls 0); hit = audio,
  friction>0 = ApplyFriction adhesive (surfaceInfos + rand + sparks
  g_fx).
- DettachEntityFromEntity: attach wajib non-null (EnsureMatrix(attach)
  crash bila null — quirk), bukan vehicle-vehicle (hindari
  ProcessColModels + temp col points global), infiniteMass=false
  (hindari object-data @+0x1C4), `CWorld::Remove/Add` seperti di atas,
  rotasi tmp dari x/y (NaN menyebar ke matriks hasil).

Tidak-bisa (4): ProcessCollision, ProcessCollisionSectorList,
ProcessShiftSectorList, ProcessShift. Keempatnya orkestrasi world:
sektor bangunan/kendaraan/ped/object, col-model, surfaceInfos,
audio/FX/damage/kill-ped, timer yang diubah di tengah
(ProcessCollision menulis `ms_fTimeStep` per sub-step), ghost-car
slot 54 + array turunan sampai +0xB28, cop-car elasticity, dsb.
Subset kosongnya tidak bermakna sebagai bukti fungsi 5360/1864/1436/
860 byte ini; structural saja sampai ada harness world utuh.

### CMatrixLinkList (11) — `source/game/Core/Placeable.{h,cpp}`

Langsung semua (di draft). Layout 0x278: 6 sentinel `CMatrixLink`
0x68 (matrix 0x50, pPlaceable @+0x50, prev @+0x58, next @+0x60) +
`m_pStore` @0x270. Adapter membangun topologi intrusif yang sama di
buffer per-sisi dan membandingkan urutan sebagai indeks link
(alamat mentah pasti beda).

- Init(count): count 0..64 saja (negatif/raksasa = bad_alloc/hang);
  free list terbalik sehingga urutan pop = store[0], store[1], …;
  prev/next sentinel menghadap luar tidak disentuh Init (sentinel
  membuktikannya). Isi matrix elemen store di-mask: default ctor
  CMatrix original ter-inline dan BELUM TERBUKTI menolkan basis,
  sedangkan rev menolkan — bandingkan pPlaceable/prev/next/
  m_pRwMat/m_owner saja. Init dua kali tanpa Shutdown = leak +
  store lama hilang (jangan diuji sebagai perilaku benar; selalu
  Shutdown sesudahnya).
- Shutdown: store dari Init sisi sendiri atau null; delete[] memanggil
  dtor CMatrix elemen (owner=0 dari Init → aman). Shutdown dua kali =
  delete[] null aman, tapi sentinel list masih menunjuk store bebas —
  jangan panggil GetNum*/Add sesudahnya.
- AddToList1/2: free kosong → nullptr; selain itu pop head free →
  push head tujuan. MoveToList1/2/FreeList: link wajib sedang berada
  di sebuah daftar (prev/next valid; null/lepas = crash original).
  Remove intrusif meninggalkan prev/next basi pada link yang dilepas
  (quirk, ikut dibandingkan sebagai indeks).
- GetNumFree/Used1/Used2: jalan sampai sentinel; daftar siklik =
  hang (risiko 6), tidak diuji.
- D2: sentinel matrix owner=0/rw=null → no-op; `m_pStore` TIDAK
  dibebaskan dtor (leak quirk — buktikan pointer tidak berubah,
  lalu Shutdown manual untuk bersih-bersih adapter). Hanya D2 di
  ledger, tidak ada D1.

### CPlayerPedData (7) — `source/game/Core/PlayerPedData.{h,cpp}`, layout `PlayerInfo.h` 0xD8

Langsung (3, di draft): C1, C2, SetInitialState. Buffer sentinel +
seed `CStats::StatTypesFloat[21..23]`/`StatTypesInt[105]` per-sisi
(save/restore) karena `ReadEnergyStats` membaca
`GetFatAndMuscleModifier(7/8)` (sprint energy @+0x24, breath @+0x58).
Quirk yang dibuktikan sentinel: flag word @+0x48 tidak dinolkan
(bit 5,8,9,10,13..15 dipertahankan, bit4+12 diset, bit7 dibersihkan
sesudah breath), ctor menolkan m_Wanted/m_pClothes sedangkan
SetInitialState mempertahankannya, field tak disentuh
(m_PlayerGroup, skate lean, water cover/height, padding) tetap
sentinel, LOS word @+0xC4 = 0x80000000.

Parsial (4): D1, D2, AllocateData, DeAllocateData. Rangkaian
Allocate→bandingkan→DeAllocate/Dtor per-sisi: wanted 0x3A0 di-nolkan
+ vptr scanner @+0x308 (alamat vtable orig vs rev beda — mask),
`CWanted::Initialise` + clothes 0x78 memset; Allocate kedua tidak
realloc tapi Initialise jalan lagi (quirk); wanted yang sudah ada
tidak di-nolkan ulang sebelum Initialise. Destroy memanggil dtor
scanner audio (statik `s_pPSControlling` — seed null kedua sisi agar
tidak StopCurrentSound) + operator delete. Heap hasil alokasi tidak
bisa dibandingkan alamatnya, hanya isi ter-mask.

### CTaskSimpleFight (3) — `source/game/Task/TaskAttack.{h,cpp}`

Langsung (2, di draft): GetHitLevel, GetHitSound. Statik murni
strcmp/switch: "HL"=4/"LL"=5/"GL"=6 persis, selain itu huruf pertama
B=3/G=1/L=2/lainnya=7 (termasuk string kosong, lowercase, "HLx");
GetHitSound 1..8 → 0x3E,0x3D,0x3F..0x44, di luar itu (termasuk
INT_MIN/MAX) → 0x3E. Null name = crash strcmp, tidak diuji.

Parsial (1): LoadMeleeData. Fixture `DATA\melee.dat` read-only +
seed/bandingkan global `m_aComboData[13]` (0x88/entry) +
`m_aHitOffset[7]` per-sisi. Default dulu (animGroup 0x21, range 100,
hitLevel 7, dst) lalu parse; nama anim group dicocokkan ke
`ExtGetAnimGroupName(i)` untuk i < `ExtNumAnimAssocDefinitions` —
global anim orig/rev belum terinisialisasi di harness, jadi
nAnimGroup hasil parse bergantung state itu (seed/samakan dulu atau
mask field itu dan catat). Risiko parse: sscanf stack tak
terinisialisasi untuk token hilang, word/name[64] overflow, combo
ke-14 / level ke-8 menulis OOB (risiko 5), sound id +0x3C dengan
cek unsigned `hitSound-1<=8`. File hilang tidak diuji (risiko 7).

### cHandlingDataMgr (2) — `source/game/Vehicles/HandlingDataMgr.{h,cpp}`

Parsial (2): Initialise, LoadHandlingData. Fixture `HANDLING.CFG`
read-only, manager buffer 0xC624 sentinel, bandingkan tabel
handling/bike/flying/boat + global `CVehicleAnimGroupData::
m_vehicleAnimGroups` (ditulis baris `^`, indeks dari file tanpa
bounds-check) per-sisi; `VehicleNames` global dibaca FindExactWord.
Initialise = LoadHandlingData + 5 skalar (restitution 0.1, wheel
friction 0.9, resistance 1.0/0.8/0.98) — hanya teruji utuh bersama
fixture. Konversi unit di dalam parse membawa float ekstrem file
(massa 0 → oneOverMass inf, submerged 0 → buoyancy inf — quirk
tercatat di source; fixture asli tidak memicunya, file buatan
sendiri untuk edge itu harus tetap dalam batas indeks sah).
Nama tak dikenal/baris telanjang/`^` indeks liar tidak diuji
(risiko 5).

### CDecisionMakerTypes (1) — `source/game/Peds/DecisionMakerTypes.{h,cpp}`

Parsial (1): LoadEventIndices(int*, const char*). `this` tidak
dipakai; indices 96 int di-nolkan (0x180) lalu diisi dari
`data\decision\<file>`. Fixture `PedEvent.txt` read-only, indices
dengan canary sesudah 96, restore `CFileMgr` dir per-sisi, jalankan
orig lalu rev atas file yang sama (read-only, tidak saling
mengganggu). Baris kosong/`\n` dilewati; eventId dari file asli
dipercaya dalam 0..95 (di luar itu tulis OOB, risiko 5); name[256]
sscanf tanpa batas. File hilang tidak diuji.

### CPtrListDoubleLink (1) — `source/game/Core/PtrListDoubleLink.{h,cpp}`

Parsial (1): Flush. Kosong = langsung aman (pool bahkan tidak
dibaca). Non-kosong butuh fake pool `CPtrNodeDoubleLink`
(`CPools::ms_pPtrNodeDoubleLinkPool` di-seed per-sisi, pola fake
pool test_events): node wajib slot pool (operator delete inlined
menghitung indeks dari pointer, tanpa cek), item tidak disentuh,
field node bebas tidak dibersihkan (m_pNext basi), prev basi di head
menyebar ke semua successor dan menulis `prev->m_pNext` tiap langkah
(quirk — uji dengan node prev pengorbanan). Siklik = hang + double
free (risiko 6), tidak diuji. Dtor kelas ini (tail-branch ke Flush)
ada di ledger subsystem lain, bukan grup ini.

## Urutan pengerjaan yang disarankan integrator

1. Draft langsung (31 simbol, 5 case) — tanpa fake apa pun.
2. Parsial murah: Fire extinguish/shutdown/get-next-free subset
   null-entity/FX; PlayerPedData allocate/deallocate; PtrList Flush
   fake pool; Physical miss-subset ApplyCollision*/ApplySoft* +
   moving-list fake pool.
3. Parsial fixture file: LoadEventIndices, LoadMeleeData,
   LoadHandlingData/Initialise (butuh salinan subset data di dir app
   + keputusan mask anim-group/handling global).
4. Parsial fake world: Add/Remove/RemoveAndAdd, CheckCollision*,
   sector-simple, Place/Dettach — satu harness fake
   sector+pool+model+vtable dipakai bersama.
5. Tidak-bisa (7) tetap structural dengan alasan di atas sampai ada
   harness world/audio/FX utuh.

## Yang belum terbukti

Semua di atas analisis source/ledger. Belum ada yang dikompilasi ke
libdtrev, dijalankan di perangkat, atau dinaikkan statusnya.
Perilaku AudioEngine/FxManager/CFileMgr file-hilang di harness,
default ctor CMatrix original, dan volume audio tak terinisialisasi
ApplyCollisionAlt ditandai BELUM TERBUKTI di tempatnya.
