# Proposal adapter A/B — 06-bikes-special (PED+VEHICLE)

Status: DRAFT proposal, belum terintegrasi, belum dijalankan di
perangkat. Klaim TERAMATI dari `ledger/functions-arm64.csv` +
`source/` + adapter `device-test/native/tests/` yang ada, kecuali
ditandai INFERENSI/BELUM TERBUKTI.

## Cakupan

Ledger `subsystem=Vehicle`, class in {CBike, CQuadBike,
CMonsterTruck, CTrailer, CBouncingPanel, cHandlingDataMgr,
cTransmission, CVehicleAnimGroup, CCarGenerator,
CTheCarGenerators, CSpecialPlateHandler}, `status != verified`:
**96 baris, semuanya `reversed`** (88 alamat unik; 8 baris adalah
alias C1/C2 dan D1/D2 beralamat sama untuk ctor/dtor CBike,
CQuadBike, CMonsterTruck, CTrailer). 46 baris lain dari kelas
yang sama sudah `verified` dan tidak dibahas.

Kategori:

- **bisa** — adapter targeted deterministik: buffer ABI +
  arena/fake entity + seed global dua sisi (pola
  `test_entity.cpp`/`test_ped_vehicle_audio.cpp`) menjangkau
  jalur utama + edge/quirk. Layak didaftarkan `DT_TEST`.
- **parsial** — hanya subset cabang (guard/early-return/status
  tertentu/gate state-kosong) yang seedable; jalur utama butuh
  state hidup (world sektor, anim assoc, pad/player, AI, audio,
  render). Adapter subset boleh ditulis untuk triase, tapi
  passing-nya bukti lemah — integrator yang memutuskan apakah
  didaftarkan untuk `verified` (preseden: guard
  `CalculateDriveAcceleration` di `test_entity.cpp` sengaja
  TIDAK didaftarkan).
- **tidak-bisa** — tidak ada adapter isolasi yang bermakna:
  D0 deleting dtor (membebaskan slot pool fixture) dan spawn
  kendaraan hidup.

| Kategori | Jumlah (dari 96 baris) |
|---|---:|
| bisa | 31 |
| parsial | 60 |
| tidak-bisa | 5 |

Per kelas: CBike 9/24/1, CQuadBike 2/12/1, CMonsterTruck
4/8/1, CTrailer 5/11/1, CBouncingPanel 1/0/0, cHandlingDataMgr
1/0/0, cTransmission 1/0/0, CVehicleAnimGroup 1/1/0,
CCarGenerator 1/3/1, CTheCarGenerators 3/1/0,
CSpecialPlateHandler 3/0/0 (bisa/parsial/tidak-bisa).

## Konteks penting: wave14 sudah mencoba 75 baris ini

`device-test/native/tests/test_wave14.cpp` (untracked saat
proposal ini ditulis, belum ada hasil wave14 di
`device-test/RESULTS.md`, ledger masih `reversed`) sudah memuat
fixture generik vehicle-pool untuk CBike/CQuadBike/
CMonsterTruck/CTrailer — semua baris kelompok ini dari empat
kelas itu kecuali 4 D0. Jadi:

1. Jangan tulis adapter generik kedua untuk 75 baris itu.
   Langkah pertama integrator: jalankan wave14, lihat case mana
   yang lulus/crash/gagal, baru tambal dengan adapter targeted
   di bawah untuk fungsi yang gagal atau yang cakupan cabangnya
   tipis (wave14 sendiri mengakui: null-branch tidak diuji,
   helper streaming/world/render/audio jalan di gate
   state-kosong, bukan state hidup).
2. Yang **belum** dicoba adapter mana pun: 21 baris kelas kecil
   (CBouncingPanel, cHandlingDataMgr, cTransmission,
   CVehicleAnimGroup, CCarGenerator, CTheCarGenerators,
   CSpecialPlateHandler). Draft `06-bikes-special.cpp` di
   folder ini menutup 13 baris "bisa" dari kelompok itu
   (syntax-check host lolos; belum dikompilasi arm64, belum
   dijalankan).
3. `cTransmission::CalculateDriveAcceleration` pernah dipanggil
   di `test_entity.cpp` tapi dikeluarkan dari `DT_TEST` karena
   asumsi guard-nya salah dan hang. Draft di sini memakai
   seeding penuh (lihat kebutuhan state) — tetap awasi timeout
   pada run pertama, pisahkan case-nya sendiri.

## Klasifikasi per fungsi

| Alamat | Kelas | Fungsi | Kategori | Alasan / kebutuhan utama |
|---|---|---|---|---|
| 0x681404 | CBike | `CBike::CBike(int, unsigned char)` | parsial | base CVehicle + modelInfo/handling-manager/anim-block/col-line malloc/audio-init/colour rand; wave14 generik saja |
| 0x681404 | CBike | `CBike::CBike(int, unsigned char)` | parsial | base CVehicle + modelInfo/handling-manager/anim-block/col-line malloc/audio-init/colour rand; wave14 generik saja |
| 0x68173C | CBike | `CBike::~CBike()` | parsial | D1/D2: audio-terminate + rantai dtor base (pool/world/clump); pola fake-pool zero-seed; D0 lihat baris 0x681784 |
| 0x68173C | CBike | `CBike::~CBike()` | parsial | D1/D2: audio-terminate + rantai dtor base (pool/world/clump); pola fake-pool zero-seed; D0 lihat baris 0x681784 |
| 0x681784 | CBike | `CBike::~CBike()` | tidak-bisa | D0 deleting dtor: D1 + operator delete membebaskan slot pool fixture (eksklusi wave11-14) |
| 0x6817D4 | CBike | `CBike::SetModelIndex(unsigned int)` | parsial | base + FillFrameArray butuh hierarki frame clump bernama asli |
| 0x681810 | CBike | `CBike::SetupModelNodes()` | parsial | FillFrameArray butuh hierarki frame clump bernama asli |
| 0x681848 | CBike | `CBike::SetupSuspensionLines()` | bisa | fake modelInfo+colData lines[4]/spheres, pHandling, frame node roda/fork; dua cabang sentinel/reuse |
| 0x681CF4 | CBike | `CBike::GetComponentWorldPosition(int, CVector&)` | bisa | node null + fake RwFrame chain (RwFrameGetLTM); indeks 0..9 |
| 0x681D48 | CBike | `CBike::DamageKnockOffRider(CVehicle*, float, unsigned short, CEntity*, CVector&, CVector&)` | parsial | early-return+force math seedable; jalur sukses event/task/skill/CCullZones/FindPlayerPed |
| 0x682288 | CBike | `CBike::VehicleDamage(float, unsigned short, CEntity*, CVector*, CVector*, eWeaponType)` | parsial | guard+health math seedable; Say/wanted/knock-off butuh player/ped hidup |
| 0x6825F8 | CBike | `CBike::SetRemoveAnimFlags(CPed*)` | parsial | type!=3 mudah; type=3 butuh fake daftar assoc anim clump |
| 0x682654 | CBike | `CBike::ProcessBuoyancy()` | parsial | mod_Buoyancy/water-level global; cabang false+resistance saja, breath/event ped parsial |
| 0x682BC8 | CBike | `CBike::ProcessControl()` | parsial | 10,9KB: world-collision/AI/pad/surface/fx/audio; hanya gate kosong wave14 |
| 0x6856B4 | CBike | `CBike::ProcessAI(unsigned int&)` | parsial | status 1/4/5/9/default+recording-gate targeted; status 0/2/3 CarAI/CarCtrl/pad/player |
| 0x685C64 | CBike | `CBike::DoSoftGroundResistance(unsigned int&)` | bisa | ratios+colpoint surface, seed g_surfaceInfos adhesion, m_pMat, timer |
| 0x685EAC | CBike | `CBike::PlayHornIfNecessary()` | bisa | byte AutoPilot + vptr kelas asli, state horn dibuat guard/no-op |
| 0x685EC8 | CBike | `CBike::ProcessControlCollisionCheck(bool)` | parsial | CheckCollision butuh sektor CWorld; cabang applySpeed=false di world kosong |
| 0x685FC8 | CBike | `CBike::Teleport(CVector, unsigned char)` | parsial | CWorld::Remove/Add sektor; cabang mat/rotasi di world kosong |
| 0x6860C8 | CBike | `CBike::PreRender()` | parsial | partikel/corona/shadow/light/fx + node deref unchecked; hanya gate wave14 |
| 0x686C20 | CBike | `CBike::CalculateLeanMatrix()` | bisa | m_bLeanMatrix, RideAnimData lean, m_pMat, col-box via fake modelInfo |
| 0x686D28 | CBike | `CBike::Render()` | parsial | render-state/headlight-beam/base Render; hanya gate wave14 |
| 0x686DAC | CBike | `CBike::ProcessEntityCollision(CEntity*, CColPoint*)` | parsial | ProcessColModels geometri deterministik tapi fixture col dua entity+ref-list+collision-record besar |
| 0x687214 | CBike | `CBike::ProcessControlInputs(unsigned char)` | parsial | math input seedable via Pads global; knock-off event + DisablePlayerControls/player parsial |
| 0x687708 | CBike | `CBike::BlowUpCar(CEntity*, unsigned char)` | parsial | guard bCanBeDamaged mudah; jalur true explosion/camera/kill-peds/Darkel global |
| 0x68787C | CBike | `CBike::SetUpWheelColModel(CColModel*)` | bisa | fake modelInfo wheel-scale, frame node roda, col-model sendiri+out |
| 0x687A04 | CBike | `CBike::BurstTyre(unsigned char, bool)` | parsial | guard/status/rand-sync/force math seedable; audio-event + SwitchVehicleToRealPhysics parsial |
| 0x687D20 | CBike | `CBike::DoBurstAndSoftGroundRatios()` | bisa | srand-sync, seed adhesion+WetRoads+timer, fake modelInfo scale |
| 0x688110 | CBike | `CBike::PlayCarHorn()` | bisa | alarm/status/counter + srand-sync; pDriver null/autopilot-bit 0 hindari Say |
| 0x6881F0 | CBike | `CBike::PlaceOnRoadProperly()` | parsial | ProcessVerticalLine butuh sektor world; cabang no-hit di world kosong |
| 0x6884D0 | CBike | `CBike::GetCorrectedWorldDoorPosition(CVector&, CVector, CVector)` | bisa | m_pMat + col-box via fake modelInfo murni math |
| 0x688640 | CBike | `CBike::ProcessDrivingAnims(CPed*, unsigned char)` | parsial | early-return offscreen+status targeted; selain itu ProcessRiderAnims |
| 0x688670 | CBike | `CBike::ProcessRiderAnims(CPed*, CVehicle*, CRideAnimData*, tBikeHandlingData*, short)` | parsial | blend/add anim assoc clump ped + skill + event; hanya gate wave14 |
| 0x689154 | CBike | `CBike::FixHandsToBars(CPed*)` | parsial | hierarki HAnim clump ped + IK; hanya gate wave14 |
| 0x68F2EC | CSpecialPlateHandler | `CSpecialPlateHandler::Find(int, char*)` | bisa | buffer 0xF4+guard, count -1..16, plate NUL-terminated (draft .cpp) |
| 0x68F490 | CSpecialPlateHandler | `CSpecialPlateHandler::Add(int, char*)` | bisa | count 0..16 dalam guard, plate <=11 char (draft .cpp) |
| 0x68F4E0 | CSpecialPlateHandler | `CSpecialPlateHandler::Remove(int)` | bisa | index -1..16 dalam guard, swap-remove quirk (draft .cpp) |
| 0x68F52C | CCarGenerator | `CCarGenerator::SwitchOn()` | bisa | seed CTimer ms saja (draft .cpp) |
| 0x68F560 | CCarGenerator | `CCarGenerator::DoInternalProcessing()` | tidak-bisa | spawn hidup: streaming/population/pool/ctor kendaraan/path/zone/rand; hanya gate populasi/model-belum-load |
| 0x68FF24 | CCarGenerator | `CCarGenerator::CheckForBlockage(int)` | parsial | fake modelInfo col + FindObjectsKindaColliding sektor world; kosong=0 |
| 0x690100 | CCarGenerator | `CCarGenerator::Process()` | parsial | gate timer/count + fake vehicle-pool handle/status; jalur spawn delegasi DoInternalProcessing |
| 0x69021C | CCarGenerator | `CCarGenerator::CheckIfWithinRangeOfAnyPlayers()` | parsial | seed player centre/speed, TheCamera, occlusion, CurrArea, counter; cabang boat modelInfo |
| 0x690560 | CTheCarGenerators | `CTheCarGenerators::Process()` | parsial | seed statics array/counter; FindPlayerTrain+cutscene global; slot used delegasi CCarGenerator::Process |
| 0x6905FC | CTheCarGenerators | `CTheCarGenerators::CreateCarGenerator(float, float, float, float, int, short, short, unsigned char, unsigned char, unsigned char, unsigned short, unsigned short, unsigned char, unsigned char)` | bisa | seed statics array+Num + timer; gate model/heading/full (draft .cpp) |
| 0x690764 | CTheCarGenerators | `CTheCarGenerators::RemoveCarGenerators(unsigned char)` | bisa | seed statics; quirk slot unused ikut decrement (draft .cpp) |
| 0x6907A8 | CTheCarGenerators | `CTheCarGenerators::Init()` | bisa | seed statics pola acak, bandingkan array/counter/plates (draft .cpp) |
| 0x691938 | CBouncingPanel | `CBouncingPanel::ProcessPanel(CVehicle*, RwFrame*, CVector, CVector, float, float)` | bisa | panel+vehicle mat/speed+frame modelling, seed timer+BOUNCE_* (draft .cpp) |
| 0x693378 | cHandlingDataMgr | `cHandlingDataMgr::GetHandlingId(char const*)` | bisa | seed VehicleNames[210][14] identik dua sisi + restore (draft .cpp) |
| 0x697D68 | CMonsterTruck | `CMonsterTruck::CMonsterTruck(int, unsigned char)` | parsial | rantai ctor CAutomobile + SetupSuspensionLines sendiri; wave14 generik |
| 0x697D68 | CMonsterTruck | `CMonsterTruck::CMonsterTruck(int, unsigned char)` | parsial | rantai ctor CAutomobile + SetupSuspensionLines sendiri; wave14 generik |
| 0x697DC4 | CMonsterTruck | `CMonsterTruck::~CMonsterTruck()` | parsial | D1/D2 rantai dtor CAutomobile, pola fake-pool sudah ada; D0 baris 0x697DC8 |
| 0x697DC4 | CMonsterTruck | `CMonsterTruck::~CMonsterTruck()` | parsial | D1/D2 rantai dtor CAutomobile, pola fake-pool sudah ada; D0 baris 0x697DC8 |
| 0x697DC8 | CMonsterTruck | `CMonsterTruck::~CMonsterTruck()` | tidak-bisa | D0 deleting dtor: D1 + operator delete membebaskan slot pool fixture (eksklusi wave11-14) |
| 0x697DEC | CMonsterTruck | `CMonsterTruck::SetupSuspensionLines()` | bisa | fake modelInfo GetWheelPosn+colData; pre-seed disk-array+useDisks hindari malloc/free |
| 0x698054 | CMonsterTruck | `CMonsterTruck::ResetSuspension()` | bisa | base reset field-only + heights=lineLength + compression=1 |
| 0x698090 | CMonsterTruck | `CMonsterTruck::ProcessControl()` | parsial | recompute-ratios+extend seedable; delegasi CAutomobile::ProcessControl |
| 0x6982E8 | CMonsterTruck | `CMonsterTruck::ExtendSuspension()` | bisa | field heights/ratios/lengths + seed timer+fWheelExtensionRate (draft .cpp) |
| 0x6983D0 | CMonsterTruck | `CMonsterTruck::ProcessControlCollisionCheck(bool)` | parsial | extend+recompute seedable; cek collision CAutomobile butuh world |
| 0x69859C | CMonsterTruck | `CMonsterTruck::ProcessSuspension()` | bisa | spring collision/dampening math, ground-ptr null; jalur crush kendaraan lain parsial |
| 0x698B2C | CMonsterTruck | `CMonsterTruck::PreRender()` | parsial | CAutomobile PreRender + node transmisi/dumper + modelInfo |
| 0x698C6C | CMonsterTruck | `CMonsterTruck::ProcessEntityCollision(CEntity*, CColPoint*)` | parsial | ProcessColModels disk dua entity + ref-list/record |
| 0x69DA18 | CQuadBike | `CQuadBike::CQuadBike(int, unsigned char)` | parsial | rantai ctor CAutomobile + modelInfo/handling-manager; wave14 generik |
| 0x69DA18 | CQuadBike | `CQuadBike::CQuadBike(int, unsigned char)` | parsial | rantai ctor CAutomobile + modelInfo/handling-manager; wave14 generik |
| 0x69DABC | CQuadBike | `CQuadBike::~CQuadBike()` | parsial | D1/D2 rantai dtor CAutomobile fake-pool zero-seed; D0 baris 0x69DAF4 |
| 0x69DABC | CQuadBike | `CQuadBike::~CQuadBike()` | parsial | D1/D2 rantai dtor CAutomobile fake-pool zero-seed; D0 baris 0x69DAF4 |
| 0x69DAF4 | CQuadBike | `CQuadBike::~CQuadBike()` | tidak-bisa | D0 deleting dtor: D1 + operator delete membebaskan slot pool fixture (eksklusi wave11-14) |
| 0x69DB34 | CQuadBike | `CQuadBike::SetupSuspensionLines()` | parsial | swing=1 + delegasi CAutomobile (modelInfo/col/handling/node) |
| 0x69DB40 | CQuadBike | `CQuadBike::ResetSuspension()` | bisa | tail-call CAutomobile::ResetSuspension field-only (ratios/counts/pitch/state) |
| 0x69DB44 | CQuadBike | `CQuadBike::ProcessControl()` | parsial | damping math seedable; delegasi CAutomobile::ProcessControl besar |
| 0x69DDC4 | CQuadBike | `CQuadBike::ProcessAI(unsigned int&)` | parsial | status0 gate recording/no-driver/task + lean math; delegasi status!=0 + pad/cheat |
| 0x69E2C0 | CQuadBike | `CQuadBike::ProcessControlInputs(unsigned char)` | parsial | delegasi CAutomobile inputs (pad) + lean easing seedable |
| 0x69E374 | CQuadBike | `CQuadBike::ProcessSuspension()` | parsial | tail-call suspensi CAutomobile: spring math + ground-ptr |
| 0x69E378 | CQuadBike | `CQuadBike::ProcessDrivingAnims(CPed*, unsigned char)` | parsial | early-return offscreen targeted; selain itu ProcessRiderAnims |
| 0x69E3A0 | CQuadBike | `CQuadBike::PreRender()` | parsial | CAutomobile PreRender + node/modelInfo wheel-pos |
| 0x69E584 | CQuadBike | `CQuadBike::Fix()` | bisa | Damage field + RpClumpForAllAtomics daftar atom kosong (pola fakeClump) |
| 0x69E648 | CQuadBike | `CQuadBike::SetupDamageAfterLoad()` | parsial | node null subset; SetBumper/DoorDamage butuh frame node |
| 0x69E6A4 | CTrailer | `CTrailer::CTrailer(int, unsigned char)` | parsial | rantai ctor CAutomobile + SetupSuspensionLines virtual; wave14 generik |
| 0x69E6A4 | CTrailer | `CTrailer::CTrailer(int, unsigned char)` | parsial | rantai ctor CAutomobile + SetupSuspensionLines virtual; wave14 generik |
| 0x69E728 | CTrailer | `CTrailer::~CTrailer()` | parsial | D1/D2 tail rantai dtor CAutomobile fake-pool; D0 baris 0x69E72C |
| 0x69E728 | CTrailer | `CTrailer::~CTrailer()` | parsial | D1/D2 tail rantai dtor CAutomobile fake-pool; D0 baris 0x69E72C |
| 0x69E72C | CTrailer | `CTrailer::~CTrailer()` | tidak-bisa | D0 deleting dtor: D1 + operator delete membebaskan slot pool fixture (eksklusi wave11-14) |
| 0x69E750 | CTrailer | `CTrailer::SetupSuspensionLines()` | bisa | jalur support: fake modelInfo/col lines prealloc/frame20/handling; sentinel delegasi parsial |
| 0x69EB18 | CTrailer | `CTrailer::ProcessControl()` | parsial | extension/min-ratio math seedable; delegasi CAutomobile::ProcessControl |
| 0x69EC18 | CTrailer | `CTrailer::ProcessAI(unsigned int&)` | parsial | delegasi CAutomobile AI; cabang status10/4 + ScanForTowLink world |
| 0x69ED3C | CTrailer | `CTrailer::ScanForTowLink()` | parsial | early-return targeted; sukses butuh FindObjectsInRange sektor world |
| 0x69EEC0 | CTrailer | `CTrailer::ProcessSuspension()` | parsial | suspensi CAutomobile + support spring + ProcessCarWheelPair |
| 0x69F350 | CTrailer | `CTrailer::PreRender()` | parsial | CAutomobile PreRender + frame support/model610 PropRotate |
| 0x69F51C | CTrailer | `CTrailer::ResetSuspension()` | bisa | base reset + support ratios/extension termasuk quirk sentinel |
| 0x69F56C | CTrailer | `CTrailer::GetTowHitchPos(CVector&, bool, CVehicle*)` | bisa | fake modelInfo structure positions[9]+col-box, m_pMat, gate model 525 |
| 0x69F630 | CTrailer | `CTrailer::GetTowBarPos(CVector&, bool, CVehicle*)` | bisa | gate model 606/607/checkModel + col-box + m_pMat |
| 0x69F6BC | CTrailer | `CTrailer::SetTowLink(CVehicle*, bool)` | parsial | gate status+link ptr seedable; moving-list global/audio/align PlaceOnRoadProperly |
| 0x69F8C4 | CTrailer | `CTrailer::BreakTowLink()` | bisa | towing null/status + linked dengan ref-list kosong + audio entity buffer |
| 0x69F958 | CTrailer | `CTrailer::ProcessEntityCollision(CEntity*, CColPoint*)` | parsial | varian 6-line ProcessColModels + ref-list/record; sentinel delegasi |
| 0x6A4CB0 | cTransmission | `cTransmission::CalculateDriveAcceleration(float const&, unsigned char&, float&, float const&, float*, float*, unsigned char, unsigned char)` | bisa | gears 1..5 rasio monoton + seed timer/TRANSMISSION_*; anti-hang di .md (draft .cpp) |
| 0x6B6F24 | CVehicleAnimGroup | `CVehicleAnimGroup::GetGroup(int)` | bisa | buffer 0x94 flags/groups, sapu anim 340..400 (draft .cpp) |
| 0x6B6FB4 | CVehicleAnimGroup | `CVehicleAnimGroup::ComputeAnimDoorOffsets(int)` | parsial | cache offset nonzero targeted; cache nol butuh assoc/hierarchy/sequence CAnimManager |

## Kebutuhan entity state (untuk adapter targeted)

Ukuran kelas (VALIDATE_SIZE): CBike 0xA18, CQuadBike 0xC00,
CMonsterTruck 0xBE0, CTrailer 0xC38, CBouncingPanel 0x20,
cHandlingDataMgr 0xC624, cTransmission 0x68, CVehicleAnimGroup
0x94, CCarGenerator 0x20, CSpecialPlateHandler 0xF4. Buffer
selalu + guard 0x40 dan pointer-lane dinormalisasi/dimask
seperti `test_ped_vehicle_audio.cpp` (vtable dan pointer
ke-global/alokasi berbeda antar-library).

### Fixture kendaraan bersama (CBike/CQuadBike/CMonsterTruck/CTrailer)

- Self harus slot vehicle-pool asli stride 0xC68 bila badan
  menyentuh pool/refcount (dtor, ctor, tow-link, collision
  record); pola wave14: `CPools::ms_pVehiclePool` fake 16 slot
  per sisi, slot 0 = self (vptr kelas asli per sisi), slot 1 =
  kendaraan argumen, ped-pool stride 0x9C8 untuk driver/
  passenger. Dtor: zero-seed + fake clump daftar atom kosong +
  health > ambang blown-up + entity-type vehicle (pola
  `test_ped_vehicle_audio.cpp` r7/r8) — tanpa itu rantai dtor
  crash di `DeleteRwObject`/pool.
- Head bersama: `m_pMat` 0x18 → CMatrix 0x50 (rotasi +
  translasi; beberapa badan deref unchecked, jangan nullptr),
  modelIndex 0x32, entity-type/status byte 0x5A (status =
  byte>>3 secara INFERENSI dari pemakaian; seed per status yang
  diuji), `m_vecMoveSpeed` 0x68, `m_vecTurnSpeed` 0x74,
  `m_fMass` 0xB0, `m_VehicleAudioEntity` 0x198 (buffer audio
  nol; event audio tidak teramati selain lewat buffer ini),
  `pHandling` 0x4A8 → tHandlingData 0xE0 arena,
  `pFlyingHandling` 0x4B0, `hFlagsLocal` 0x4B8, AutoPilot
  0x4C0 (byte flag +0x4B relatif AutoPilot untuk horn/AI,
  RecordingNumber), vehicle-flags 0x568, `pDriver` 0x5A0,
  `pPassengers` 0x5A8, `m_fSteerAngle` 0x600, gear 0x628,
  health 0x634, tow-link 0x638/0x640, horn 0x6A4,
  `m_baseVehicleType` 0x734, `m_vehicleType` 0x738.
- `CModelInfo::ms_modelInfoPtrs[model]` kedua sisi → fake
  CVehicleModelInfo multi-view: `m_pColModel` +0x30 →
  CColModel (box/sphere bound, `m_pColData` → lines/disks/
  spheres array arena), handlingId (byte +0x7A untuk quad),
  vehicleType +0x6C, structure +0x90 (dummy positions termasuk
  hitch [9], wheel-pos untuk GetWheelPosn), wheelScale/
  wheelScaleRear, steerAngle. Ini prasyarat hampir semua
  SetupSuspensionLines/SetUpWheelColModel/GetTow*/lean/door.
- Handling arena: tHandlingData (mass, suspension
  upper/lower/force/damping/bias, traction, steering lock,
  brake, collision-damage mult, hFlags/mFlags) +
  tBikeHandlingData 0x40 (lean/wheelie/stoppie balance) untuk
  bike/quad. Ctor membaca `mod_HandlingManager` global
  masing-masing sisi — seed isi manager kedua sisi identik,
  dan mask pointer `pHandling`/`pBikeHandling` saat membandingkan
  (menunjuk manager sisi sendiri).
- Node frame: CBike `m_aBikeNodes[10]` 0x758; keluarga
  CAutomobile `m_aCarNodes[25]` 0x800. Fake RwFrame: parent
  +0x08, modelling +0x20 (0x40). Rantai parent harus berakhir
  (nullptr atau frame stop) — FrameMatrixTo/SetupSuspensionLines
  berjalan menaiki rantai. Node yang deref unchecked
  (PreRender roda/mudguard, forks) wajib non-null.
- Ekor suspensi: CBike ratios 0x900/history 0x910/counts
  0x920/colpoints 0x850 (surface byte +0x23, lighting +0x25
  per colpoint), pitch 0x940, heights 0x950/0x958, suspension
  length 0x960, line length 0x970, RideAnimData 0x830,
  pBikeHandling 0x828, wheel-status 0x84C. CAutomobile:
  Damage 0x758, colpoints 0x940, ratios 0x9F0, counts 0xA10,
  pitch 0xA44, suspension heights 0xA54, suspension length
  0xA94, line length 0xAA4, ground-ptr 0xB08. CTrailer:
  support colpoints 0xBC8, support ratios 0xC20, extension
  0xC2C (sentinel -1000 = no-support), min-ratio 0xC30.
  CMonsterTruck: big-tyre compression 0xBC8, wheel radius
  0xBD8. CQuadBike: pBikeHandling 0xBC8, RideAnimData 0xBD0.
- Global yang wajib di-seed identik dua sisi + restore
  (snapshot-bandingkan bila badan menulis): `CTimer::
  m_snTimeInMilliseconds`, `CTimer::ms_fTimeStep`, `Pads`
  (ProcessControlInputs), `TheCamera`, `CWorld::Players`/
  `PlayerInFocus` (FindPlayer*), `g_surfaceInfos` adhesion
  table (DoSoftGroundResistance/DoBurstAndSoftGroundRatios),
  `CWeather::WetRoads`, statics kelas (BOUNCE_*,
  TRANSMISSION_*, `fWheelExtensionRate`, trailer
  suspension/damping force, DUMPER_COL_ANGLEMULT,
  vecQuadResistance/bDoQuadDamping), `CAnimManager::
  ms_aAnimBlocks`/assoc-groups (ctor bike, rider anims),
  `CVehicleRecording::bUseCarAI`, `CCheat::m_aCheatsActive`
  (quad ProcessAI). `rand()` libc bersama: `srand(seed)`
  sebelum tiap sisi (PlayCarHorn, BurstTyre,
  DoBurstAndSoftGroundRatios, colour ctor).
- Yang TIDAK bisa di-seed meyakinkan dan membuat parsial:
  sektor `CWorld` berisi entity asli (CheckCollision,
  ProcessVerticalLine, FindObjectsInRange/
  FindObjectsKindaColliding), daftar assoc anim clump ped
  yang hidup (ProcessRiderAnims/FixHandsToBars/
  SetRemoveAnimFlags jalur penuh), intelligence/event-group/
  task-manager ped untuk event knock-off, streaming +
  population + path node untuk spawn cargen, render-state/
  corona/shadow/particle untuk PreRender/Render. Gate
  state-kosong wave14 menjangkau sebagian, tapi itu bukan
  bukti jalur utama.

### Kelas kecil (draft .cpp)

- CSpecialPlateHandler: buffer 0xF4 + guard 0x40; count
  -1..16 dan index Remove -1..16 agar quirk OOB tetap di
  guard; plateText tiap slot NUL-terminated, plate argumen
  ≤11 char. Count >16 / plate >11 = overrun disengaja, jangan
  diuji.
- CBouncingPanel::ProcessPanel: panel 0x20 (axis dibaca
  unsigned), vehicle buffer `m_pMat`/`m_vecMoveSpeed`/
  `m_vecTurnSpeed`, frame modelling +0x20, seed timer +
  lima BOUNCE_*; axis 0/1/2/3/-1 dan pasangan return/damp
  (custom hanya bila keduanya > -1).
- cHandlingDataMgr::GetHandlingId: `this` tak dipakai; seed
  `VehicleNames[210][14]` identik dua sisi + restore.
- cTransmission::CalculateDriveAcceleration: gears 1..5
  (≥6 menulis melewati array — quirk hang, di luar domain),
  rasio changeUp/changeDown/maxVel monoton pola
  InitGearRatios, currentGear 0..gears, inertia ≠ 0, seed
  timer + enam TRANSMISSION_*; out revs/force non-null dan
  null, cheat 0/1/2, driveWheels 0/1. Speed sedikit di luar
  [maxReverse, maxVel] untuk dua early-return.
- CVehicleAnimGroup::GetGroup: buffer 0x94, first/second
  group int8, m_flags 0x04; sapu anim 340..400 (377 quirk
  default). ComputeAnimDoorOffsets cache-nol butuh
  CAnimManager assoc → hierarchy → sequence + keyframes;
  hanya cache-nonzero yang targeted.
- CCarGenerator::SwitchOn: seed timer saja.
  CheckForBlockage/Process/CheckIfWithinRangeOfAnyPlayers
  parsial: fake modelInfo col (radius +0x24, box z +0x08/
  +0x14), fake vehicle-pool untuk LatestCarID handle,
  seed player centre/speed + TheCamera
  GenerationDistMultiplier + occlusion + `CGame::currArea` +
  GenerateEvenIfPlayerIsCloseCounter; jalur spawn jangan
  dipicu (GenerateCount=0 / timer belum lewat / jauh).
- CTheCarGenerators: statics `CarGeneratorArray[500]` (0x3E80),
  `NumOfCarGenerators`, `ProcessCounter`,
  `GenerateEvenIfPlayerIsCloseCounter`,
  `m_SpecialPlateHandler` — snapshot, seed identik per sisi,
  bandingkan, restore; CreateCarGenerator juga seed timer.
  Process parsial: seed `CCutsceneMgr::ms_cutsceneProcessing`
  dan player-train; slot `m_used=0` semua agar tidak delegasi
  spawn, atau terima delegasi gate-kosong.

## Draft adapter

`06-bikes-special.cpp` (folder ini): 8 case targeted untuk 13
baris "bisa" kelas kecil + CMonsterTruck::ExtendSuspension —
CSpecialPlateHandler Find/Add/Remove, CBouncingPanel
ProcessPanel, GetHandlingId, CalculateDriveAcceleration,
GetGroup, SwitchOn, CTheCarGenerators Init/Create/Remove,
ExtendSuspension. Mangled name verbatim dari ledger; hanya
simbol yang dipanggil dua sisi yang masuk `DT_TEST`. Belum
terintegrasi ke `device-test/native/tests/` (include
`../framework.h` mengasumsikan lokasi itu), belum dikompilasi
arm64, belum dijalankan di perangkat — syntax-check host
(`g++ -std=c++17 -fsyntax-only`) lolos saat proposal ditulis.

Sisa 18 baris "bisa" (CBike 9, CQuadBike 2, CMonsterTruck 3
selain ExtendSuspension, CTrailer 5) adalah adapter targeted
di atas fixture kendaraan bersama di atas; tulis hanya sesudah
hasil wave14 diketahui, untuk fungsi yang gagal di wave14 atau
yang cabang pentingnya tidak terjangkau gate generik
(SetupSuspensionLines dua cabang sentinel, DoBurst/
DoSoftGround dengan surface adhesion, PlayCarHorn pola rand,
GetTowHitch/BarPos, BreakTowLink linked).

## Urutan kerja yang disarankan

1. Jalankan wave14 apa adanya; petakan 75 baris
   bike/quad/monster/trailer ke lulus/crash/gagal per case.
2. Integrasikan draft kelas kecil ini sebagai case terpisah
   per fungsi (satu crash hanya memblokir dirinya), dengan
   CalculateDriveAcceleration sendirian (riwayat hang).
3. Tambal kegagalan wave14 dengan adapter targeted "bisa";
   untuk "parsial" putuskan per fungsi apakah bukti subset
   cukup untuk `verified` atau tetap `reversed` dengan alasan
   tercatat — jangan naikkan diam-diam.
4. 5 baris "tidak-bisa" (4 D0 + DoInternalProcessing) tetap
   `reversed`; DoInternalProcessing hanya bisa dibuktikan
   lewat spawn hidup di game, di luar harness isolasi ini.
