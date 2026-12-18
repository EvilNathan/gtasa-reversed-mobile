# Proposal A/B kelompok 10 — groups + scanners (+ Vehicle residual)

Status: DRAFT proposal worker. Belum di-build/di-run di perangkat, belum
verified apa pun. Hanya file ini + `10-groups-scanners.cpp` draft di
folder yang sama; tidak ada file bersama/source yang disentuh.

## Scope persis dari ledger (HEAD saat analisis)

Ledger `ledger/functions-arm64.csv`: verified 9.510 / reversed 8.755.
Kelas yang disebut tugas (CGroupEventHandler, CPedGroupMembership,
CPedGroup, CPedGroupIntelligence, CPedGroups, CPedGroupPlacer,
CPedGroupDefaultTaskAllocator StandStill/Chat/SitInLeaderCar + plural,
CPedAcquaintanceScanner, CEventScanner, COctTreeBase, COctTree,
CEntityScanner, scanner kecil CVehicle/CPed/CObject/*PotentialCollision/
CSexyPed/CNearbyFire/CMentalState/CCollisionEvent/CPedStuckChecker)
dengan `status != verified` = **95 fungsi**.

Catatan selisih hitungan tugas: tidak ada class `'?'` di ledger.
Class kosong (`''`) + subsystem Vehicle = **17 fungsi** free-function,
bukan ±106. Angka ±106 paling dekat dengan residual subsystem Vehicle
di luar 11 kelas inti wave14 (CVehicle..CBmx): 115 fungsi termasuk 17
free-function itu. Supaya tidak ada yang hilang, proposal ini
mengklasifikasikan keduanya: inti 95+17=**112** (tabel utama) dan
lampiran residual Vehicle **98** fungsi lain (total Vehicle residual
115; kelas inti wave14 tidak diulang). CAttractorScanner (7) dan
CAEPoliceScannerAudioEntity (17) TIDAK dimasukkan: tidak disebut tugas
(audio/attractor kelompok lain) — koordinator cek tumpang tindih.

Ringkasan inti 112: **bisa-A/B 62 / parsial 46 /
tidak-bisa 4**.
Lampiran residual 98: bisa-A/B 15 / parsial 63 /
tidak-bisa 20.

Per kelas inti: '' (Vehicle free) 17, CBuildingPotentialCollisionScanner 1, CCollisionEventScanner 1, CEntityScanner 2, CEventScanner 6, CGroupEventHandler 16, CMentalState 1, CNearbyFireScanner 1, CObjectPotentialCollisionScanner 1, CObjectScanner 2, COctTree 4, COctTreeBase 5, CPedAcquaintanceScanner 6, CPedGroup 10, CPedGroupDefaultTaskAllocatorChat 1, CPedGroupDefaultTaskAllocatorSitInLeaderCar 1, CPedGroupDefaultTaskAllocatorStandStill 2, CPedGroupDefaultTaskAllocators 1, CPedGroupIntelligence 4, CPedGroupMembership 13, CPedGroupPlacer 4, CPedGroups 6, CPedPotentialCollisionScanner 1, CPedScanner 1, CPedStuckChecker 1, CSexyPedScanner 2, CVehiclePotentialCollisionScanner 1, CVehicleScanner 1

## Definisi kategori

- **bisa-A/B**: adapter langsung layak; jalur utama terlatih dengan
  fixture fake-entity + seed global di bawah, hasil/side-effect
  dibandingkan (pointer dinormalisasi). Layak menaikkan verified bila
  case lulus di perangkat.
- **parsial**: hanya gate/cabang degenerat/subset yang jujur terlatih
  terisolasi, atau jalur utama butuh state live (world/population/
  IK/audio/script) yang seed-nya akan memalsukan separuh game.
  Case parsial berguna triase, tapi **jangan naikkan verified hanya
  dari cabang degenerat** — labeli di DT_TEST terpisah dari case bisa.
- **tidak-bisa**: tidak ada A/B terisolasi yang jujur (destruksi
  statis, delete entity live, spawn populasi, render).

## Fixture / kebutuhan entity state (pola wave11–14)

Reuse pola `test_wave11.cpp`/`test_wave14.cpp`: FakePool stride asli,
seed global per sisi lewat simbol data (`c.orig/rev<void**>`), restore
sesudah case, `srand(seed)` sebelum tiap sisi untuk pemakai `rand()`
(Chat, Flee, Stare, HandSignal, Greet, GetObjectForPedToHold),
bandingkan return + buffer self/argumen + snapshot global dengan
normalisasi lane pointer (offset pool / identitas singleton via
GetType / tipe task), bukan alamat mentah (vptr orig != rev).

State yang dibutuhkan, per keluarga:

1. **Fake ped** (stride pool 0x9C8 bila masuk ped pool): posisi
   +0x08 / matrix ptr +0x18 (pos matrix+0x30, forward +0x10),
   flags entity +0x28, scanCode +0x48, areaCode +0x4B, modelIndex
   +0x32, type byte +0x5A, intelligence +0x538, playerData +0x540
   (null = bukan player), CharCreatedBy +0x548, pedState +0x54C
   (IsAlive: `(state & ~1) != 54`), pedFlags +0x584/+0x58C
   (bit8 in-vehicle, byte +0x58D bit5 blip/bit6 separation-exempt),
   acquaintances +0x63C, health +0x6AC, heading +0x6C4/+0x6C8,
   vehicle +0x708, pedType +0x720, pedStats +0x728 (sexiness +0x27),
   weapons +0x730 stride 0x20 + currentWeapon +0x8DC, fire +0x900.
   Vtable rekaman generik (return 0) kecuali virtual yang memang
   diuji (teleport slot +0x78, FlagToDestroy slot 22).
2. **Fake intelligence** per ped: taskManager +0x08 (task ptr
   +0x08/+0x10/+0x18 di intelligence), eventHandler history +0x70,
   eventGroup +0xC8 (list kosong ter-seed + event pool), decision
   maker +0x160, hearing/seeing range +0x168/+0x16C,
   maxFriendsToInform +0x170, ped-scanner entities +0x228/closest
   +0x2A8, mentalState +0x2B0. SetPedDecisionMakerType/
   RestorePedDecisionMakerType menulis ke sini — bandingkan.
3. **Fake group** 0x4A0: lastPedRespondedTo +0x00, followLeader
   +0x08, membership +0x10 (members[8] di +0x18, leader = [7],
   maxSeparation +0x58), intelligence +0x60 (current/highest event
   +0x68/+0x70, 4x pair arrays +0x78/+0x178/+0x278/+0x378 stride
   0x20, defaultAllocator +0x478, primary/event allocator
   +0x480/+0x488, decisionMaker +0x490, sequenceId +0x494),
   createdBy +0x498 (nonzero menekan gang-object handout).
   Membership m_pPedGroup harus menunjuk group fake (ctor asli
   tidak menginisialisasinya — seed manual, jangan bandingkan lane
   itu sesudah ctor).
4. **Pool**: task pool stride 0xA8 (`_ZN6CPools12ms_pTaskPoolE`),
   allocator pool, event pool, ped pool 0x9C8, ptr-node pool untuk
   RegisterReference/CleanUpOldReference (entity ref head),
   ped-intelligence pool. Semua di-install per sisi + restore.
5. **Global di-seed dua sisi**: `CPedGroups::ms_groups[8]` (0x4A0x8),
   `ms_activeGroups`, `ScriptReferenceIndex`,
   `ms_bIsPlayerOnAMission`, `ms_iNoOfPlayerKills`;
   `CWorld::ms_aRepeatSectors` + `ms_nCurrentScanCode` untuk scanner
   sector; `CTimer::m_snTimeInMilliseconds` untuk timer gate
   scanner; Players/PlayerInFocus + Wanted untuk FindPlayerPed/
   FindPlayerWanted; `ms_RadarTrace` untuk ClearBlipForEntity;
   MI_GANG_SMOKE/DRINK + MI_OBJECTFORMAGNOCRANE1..3; Scene untuk
   IsOnScreen; work-buffer CGenericGameStorage untuk Save/Load.
   Global yang hanya ada di original dan tidak di-seed = state
   bersama antar sisi; mutasi sisi pertama terlihat sisi kedua —
   catat sebagai kegagalan triase, jangan disembunyikan (pola wave14).
6. **Fake vehicle**: driver +0x5A8, maxPassengers +0x5EC, health
   +0x634, baseVehicleType +0x734, vehicleType +0x738, model ptr
   +0x4A8; **fake event**: vtable rekaman (GetEventType slot +0x10,
   Clone +0x28, HasEditableResponse +0x50, GetSourceEntity +0x58),
   response type int16 +0x0E, payload ptr +0x10/+0x18/+0x20.
7. **OctTree**: pool sendiri per sisi via `COctTree::InitPool(buf,
   size)` (simbol verified, hanya setup), root COctTreeBase 0x38
   via ctor verified. Bandingkan palette byte + cc/leaf/nextIndex/
   noOfColsLeft, bukan vptr. **Blocker source (bukan adapter)**:
   `octReducible` di `OctTree.cpp` masih `static` sedangkan
   `OctTreeBase.cpp` meng-extern `_ZL12octReducible` — di
   `build-android/libgtarev.a` simbol itu `U` (undefined) di satu TU
   dan `b` lokal di TU lain, jadi jalur reduce rev
   (Insert-saat-penuh/ReduceBranches) tidak terhubung ke kandidat
   yang sama seperti original. Koordinator perlu fix source dulu
   (drop `static` + asm label, sesuai catatan di OctTreeBase.cpp)
   sebelum case reduce dijalankan; draft .cpp sengaja menghindari
   jalur reduce.

## Urutan case yang diusulkan

1. Draft .cpp terlampir (5 case bisa-A/B, tanpa entity live):
   octtree pool/base tanpa-reduce, allocator Get/GetType,
   StandStill AllocateDefaultTasks, scanner gate murni
   (Building noop, GetClosestObject, Sexy/Acquaintance
   IsScanPermitted), Vehicle CB murni (Bike/Boat CB, TrainHitStuff).
2. Membership mutators + PedGroup query/Flush + PedGroups
   Remove/RegisterKill (fixture ped+group+pool).
3. Allocator Chat + Intelligence SetDefaultTaskAllocatorType +
   GEH bisa-A/B (task pool + normalisasi tipe task/allocator).
4. Entity/Vehicle/Ped/Object scanner dengan sector fixture;
   MentalState threshold sweep.
5. Case parsial terpisah (gate saja, tanpa klaim verified):
   Placer dispatch/num gate, EventScanner dispatch timer tertutup,
   potential-collision dengan array kosong, GEH parsial,
   Save/Load work-buffer.
6. Tidak-bisa: catat alasan di ledger notes, jangan buat case.

## Tabel inti 112

| Kelas | Fungsi | Addr | Kategori | Alasan / kebutuhan state |
|---|---|---|---|---|
| '' | `__cxx_global_array_dtor` | 0x238280 | tidak-bisa | destruksi statis TU; memanggil = menghancurkan global, tak terobservasi jujur |
| '' | `DisableMatFx(RpMaterial*, void*)` | 0x673B6C | parsial | RpMatFX plugin data pada material fake |
| '' | `GetBikeAtomicObjectCB(RwObject*, void*)` | 0x6813F4 | bisa-A/B | flags byte +0x02 objek fake |
| '' | `GetBoatAtomicObjectCB(RwObject*, void*)` | 0x68CC08 | bisa-A/B | flags byte +0x02 objek fake |
| '' | `MarkSurroundingEntitiesForCollisionWithTrain(CVector, float, CEntity*, bool)` | 0x6A26DC | parsial | repeat sector lists + MI magnocrane globals + moving list |
| '' | `TrainHitStuff(CPtrList&, CEntity*)` | 0x6A2EB0 | bisa-A/B | CPtrList fake entity; hindari/seed cabang magnocrane |
| '' | `DestroyVehicleAndDriverAndPassengers(CVehicle*)` | 0x6A9220 | tidak-bisa | delete vehicle + CWorld::Remove + RegisterKillByPlayer live |
| '' | `SetVehicleAtomicVisibilityCB(RwObject*, void*)` | 0x6AC20C | parsial | free function Vehicle; lihat alasan per fungsi |
| '' | `SetVehicleAtomicVisibilityCB(RwFrame*, void*)` | 0x6AC258 | parsial | free function Vehicle; lihat alasan per fungsi |
| '' | `RemoveUpgradeCB(RpAtomic*, void*)` | 0x6B0CC8 | parsial | free function Vehicle; lihat alasan per fungsi |
| '' | `FindUpgradeCB(RpAtomic*, void*)` | 0x6B0D54 | parsial | free function Vehicle; lihat alasan per fungsi |
| '' | `RemoveObjectsCB(RwObject*, void*)` | 0x6B0DA4 | parsial | free function Vehicle; lihat alasan per fungsi |
| '' | `RemoveObjectsCB(RwFrame*, void*)` | 0x6B0E34 | parsial | free function Vehicle; lihat alasan per fungsi |
| '' | `CopyObjectsCB(RwObject*, void*)` | 0x6B0E7C | tidak-bisa | RpAtomicClone RW live + gpClumpToAddTo file-static tak bisa di-seed di rev |
| '' | `FindReplacementUpgradeCB(RwObject*, void*)` | 0x6B0EE0 | parsial | free function Vehicle; lihat alasan per fungsi |
| '' | `RemoveAllUpgradesCB(RpAtomic*, void*)` | 0x6B0F34 | parsial | free function Vehicle; lihat alasan per fungsi |
| '' | `IsOnScreen(CVector const&, float, bool)` | 0x6BB314 | parsial | seed Scene->rwCamera near/far + matrix kamera |
| CBuildingPotentialCollisionScanner | `CBuildingPotentialCollisionScanner::ScanForBuildingPotentialCollisionEvents(CPed const&)` | 0x5B7A88 | bisa-A/B | bare ret di original |
| CCollisionEventScanner | `CCollisionEventScanner::ScanForCollisionEvents(CPed&, CEventGroup*)` | 0x5BB1F4 | parsial | collision records + damage + task + event group |
| CEntityScanner | `CEntityScanner::Clear()` | 0x5B5D70 | bisa-A/B | sector list CWorld di-seed + fake entity |
| CEntityScanner | `CEntityScanner::ScanForEntitiesInRange(int, CPed const&)` | 0x5B5DD4 | bisa-A/B | sector list CWorld di-seed + fake entity |
| CEventScanner | `CEventScanner::CEventScanner()` | 0x5BBE5C | bisa-A/B | buffer 0x130 sub-scanner; bandingkan non-vptr |
| CEventScanner | `CEventScanner::CEventScanner()` | 0x5BBE5C | bisa-A/B | buffer 0x130 sub-scanner; bandingkan non-vptr |
| CEventScanner | `CEventScanner::~CEventScanner()` | 0x5BBF58 | bisa-A/B | buffer sub-scanner kosong/seed timer |
| CEventScanner | `CEventScanner::ScanForEventsNow(CPed const&, int)` | 0x5BBF5C | parsial | dispatch sub-scanner tergantung flag/timer |
| CEventScanner | `CEventScanner::ScanForEvents(CPed&)` | 0x5BBF94 | parsial | seluruh sub-scanner + mental state + fire/sexy/collision |
| CEventScanner | `CEventScanner::Clear()` | 0x5BC4B8 | bisa-A/B | seed sub-scanner refs/timer |
| CGroupEventHandler | `CGroupEventHandler::ComputeResponseLeaderEnteredCar(CEvent const&, CPedGroup*, CPed*)` | 0x5AED1C | bisa-A/B | fake group/members + task/allocator pool; normalisasi task |
| CGroupEventHandler | `CGroupEventHandler::ComputeResponseLeaderExitedCar(CEvent const&, CPedGroup*, CPed*)` | 0x5AF554 | bisa-A/B | fake group/members + task/allocator pool; normalisasi task |
| CGroupEventHandler | `CGroupEventHandler::ComputeResponsLeaderQuitEnteringCar(CEvent const&, CPedGroup*, CPed*)` | 0x5AF868 | bisa-A/B | fake group/members + task/allocator pool; normalisasi task |
| CGroupEventHandler | `CGroupEventHandler::ComputeLeanOnVehicleResponse(CEvent const&, CPedGroup*, CPed*)` | 0x5B087C | bisa-A/B | fake group/members + task/allocator pool; normalisasi task |
| CGroupEventHandler | `CGroupEventHandler::ComputeKillThreatsBasicResponse(CPedGroup*, CPed*, CPed*, unsigned char)` | 0x5B08FC | bisa-A/B | fake group/members + task/allocator pool; normalisasi task |
| CGroupEventHandler | `CGroupEventHandler::ComputeFleePedResponse(CPedGroup*, CPed*, CPed*, unsigned char)` | 0x5B0978 | bisa-A/B | fake group/members + task/allocator pool; normalisasi task |
| CGroupEventHandler | `CGroupEventHandler::ComputeStareResponse(CPedGroup*, CPed*, CPed*, int, int)` | 0x5B0AD0 | bisa-A/B | fake group/members + task/allocator pool; normalisasi task |
| CGroupEventHandler | `CGroupEventHandler::ComputeHassleThreatResponse(CPedGroup*, CPed*, CPed*, bool)` | 0x5B0C24 | bisa-A/B | fake group/members + task/allocator pool; normalisasi task |
| CGroupEventHandler | `CGroupEventHandler::ComputeMemberResponses(CEvent const&, CPedGroup*, CPed*)` | 0x5B0E40 | parsial | Clone event + ComputeEventResponseTask per member; event/task-manager state |
| CGroupEventHandler | `CGroupEventHandler::ComputeDrivebyResponse(CPedGroup*, CPed*, CPed*)` | 0x5B0F58 | parsial | FindActiveTaskByType(912) + vehicle/fx state member |
| CGroupEventHandler | `CGroupEventHandler::ComputeDoDealResponse(CPedGroup*, CPed*, CPed*)` | 0x5B0F8C | parsial | IKChainManager LookAt + partner event ke event group ped lain |
| CGroupEventHandler | `CGroupEventHandler::ComputeGreetResponse(CPedGroup*, CPed*, CPed*)` | 0x5B125C | parsial | IKChainManager LookAt + partner event; rand |
| CGroupEventHandler | `CGroupEventHandler::ComputeHandSignalResponse(CPedGroup*, CPed*, CPed*)` | 0x5B1550 | bisa-A/B | fake group/members + task/allocator pool; normalisasi task |
| CGroupEventHandler | `CGroupEventHandler::ComputeKillPlayerBasicResponse(CPedGroup*, CPed*, CPed*, unsigned char)` | 0x5B16F8 | bisa-A/B | fake group/members + task/allocator pool; normalisasi task |
| CGroupEventHandler | `CGroupEventHandler::ComputeResponseGather(CEvent const&, CPedGroup*, CPed*)` | 0x5B188C | parsial | seek-entity calculator + RegisterReference member |
| CGroupEventHandler | `CGroupEventHandler::ComputeWalkAlongsideResponse(CPedGroup*, CPed*, CPed*)` | 0x5B1B10 | bisa-A/B | fake group/members + task/allocator pool; normalisasi task |
| CMentalState | `CMentalState::Process(CPed const&)` | 0x5BB054 | bisa-A/B | health/anger ped+vehicle + event group kosong |
| CNearbyFireScanner | `CNearbyFireScanner::ScanForNearbyFires(CPed const&)` | 0x5B91AC | parsial | fire manager + go-to task + event group |
| CObjectPotentialCollisionScanner | `CObjectPotentialCollisionScanner::ScanForObjectPotentialCollisionEvents(CPed const&)` | 0x5B7A8C | parsial | stack object scanner + sector + model/col |
| CObjectScanner | `CObjectScanner::ScanForObjectsInRange(CPed const&)` | 0x5B6654 | bisa-A/B | gate ped + sector fixture |
| CObjectScanner | `CObjectScanner::GetClosestObjectInRange() const` | 0x5B66A8 | bisa-A/B | gate ped + sector fixture |
| COctTree | `COctTree::~COctTree()` | 0x54660C | bisa-A/B | pool sendiri via InitPool |
| COctTree | `COctTree::~COctTree()` | 0x54660C | bisa-A/B | pool sendiri via InitPool |
| COctTree | `COctTree::operator new(unsigned long)` | 0x5467D4 | bisa-A/B | pool sendiri via InitPool |
| COctTree | `COctTree::operator delete(void*)` | 0x546854 | bisa-A/B | pool sendiri via InitPool |
| COctTreeBase | `COctTreeBase::Init(int)` | 0x54731C | bisa-A/B | pool sendiri via InitPool; tanpa entity |
| COctTreeBase | `COctTreeBase::InsertTree(unsigned char, unsigned char, unsigned char)` | 0x547408 | bisa-A/B | pool sendiri via InitPool; tanpa entity |
| COctTreeBase | `COctTreeBase::Insert(unsigned char, unsigned char, unsigned char)` | 0x547450 | parsial | jalur tanpa-reduce bisa; reduce kena octReducible U di rev (lihat blocker) |
| COctTreeBase | `COctTreeBase::ReduceBranches(int)` | 0x547754 | parsial | octReducible tidak terhubung di rev (U _ZL12octReducible); sesudah fix source jadi bisa |
| COctTreeBase | `COctTreeBase::FillPalette(unsigned char*)` | 0x5478E8 | bisa-A/B | pool sendiri via InitPool; tanpa entity |
| CPedAcquaintanceScanner | `CPedAcquaintanceScanner::ScanForPedAcquaintanceEvents(CPed&, CEntity**, int)` | 0x5B7DE0 | parsial | entity array + acquaintance + event group |
| CPedAcquaintanceScanner | `CPedAcquaintanceScanner::IsScanPermitted(CPed const&) const` | 0x5B7EE0 | bisa-A/B | flags/CharCreatedBy + history event null/tipe36 rekaman |
| CPedAcquaintanceScanner | `CPedAcquaintanceScanner::FindClosestAcquaintance(CPed&, int, CEntity**, int, CPed*&, int&)` | 0x5B7FD8 | parsial | entity array + acquaintance + event group |
| CPedAcquaintanceScanner | `CPedAcquaintanceScanner::CanJoinLARiot(CPed const&, CPed const&)` | 0x5B840C | parsial | tipe/acquaintance dua ped + posisi/LOS/cheat global |
| CPedAcquaintanceScanner | `CPedAcquaintanceScanner::ScanAcquaintanceTypes(CPed const&, int, int, CPed*, CPed*&, int&)` | 0x5B8630 | parsial | entity array + acquaintance + event group |
| CPedAcquaintanceScanner | `CPedAcquaintanceScanner::AddAcquaintanceEvent(CPed const&, int, CPed*)` | 0x5B88F8 | parsial | entity array + acquaintance + event group |
| CPedGroup | `CPedGroup::Process()` | 0x5B1CA4 | parsial | delegasi Membership+Intelligence Process (event/allocator) |
| CPedGroup | `CPedGroup::Flush()` | 0x5B1CCC | bisa-A/B | fake group/members posisi+flags |
| CPedGroup | `CPedGroup::RemoveAllFollowers()` | 0x5B1CFC | bisa-A/B | fake group/members posisi+flags |
| CPedGroup | `CPedGroup::Teleport(CVector const&)` | 0x5B1D08 | parsial | virtual teleport rekaman bisa; eject-car ProcessPed + PositionAnyPedOutOfCollision live |
| CPedGroup | `CPedGroup::PlayerGaveCommand_Attack(CPed*, CPed*)` | 0x5B1ED4 | parsial | event pool + AddEvent intelligence + Say audio |
| CPedGroup | `CPedGroup::PlayerGaveCommand_Gather(CPed*)` | 0x5B1F9C | parsial | CFormation destinations + ped list + SetTask |
| CPedGroup | `CPedGroup::GetClosestGroupPed(CPed*, float*)` | 0x5B20C8 | bisa-A/B | fake group/members posisi+flags |
| CPedGroup | `CPedGroup::IsAnyoneUsingCar(CVehicle const&) const` | 0x5B2164 | bisa-A/B | fake group/members posisi+flags |
| CPedGroup | `CPedGroup::FindDistanceToFurthestMember()` | 0x5B2208 | bisa-A/B | fake group/members posisi+flags |
| CPedGroup | `CPedGroup::FindDistanceToNearestMember(CPed**)` | 0x5B2294 | bisa-A/B | fake group/members posisi+flags |
| CPedGroupDefaultTaskAllocatorChat | `CPedGroupDefaultTaskAllocatorChat::AllocateDefaultTasks(CPedGroup*, CPed*) const` | 0x5AC108 | bisa-A/B | members posisi/heading + task pool + srand per sisi |
| CPedGroupDefaultTaskAllocatorSitInLeaderCar | `CPedGroupDefaultTaskAllocatorSitInLeaderCar::GetType() const` | 0x5B42B4 | bisa-A/B | this tidak dibaca |
| CPedGroupDefaultTaskAllocatorStandStill | `CPedGroupDefaultTaskAllocatorStandStill::AllocateDefaultTasks(CPedGroup*, CPed*) const` | 0x5ABEC0 | bisa-A/B | default pairs + task pool |
| CPedGroupDefaultTaskAllocatorStandStill | `CPedGroupDefaultTaskAllocatorStandStill::GetType() const` | 0x5B429C | bisa-A/B | default pairs + task pool |
| CPedGroupDefaultTaskAllocators | `CPedGroupDefaultTaskAllocators::Get(int)` | 0x5AC804 | bisa-A/B | tabel singleton; bandingkan null/distinct + GetType |
| CPedGroupIntelligence | `CPedGroupIntelligence::SetDefaultTaskAllocatorType(int)` | 0x5ACC94 | bisa-A/B | singleton dinormalisasi via GetType; FlushTasks+allocate (pakai tipe 2/out-of-range) |
| CPedGroupIntelligence | `CPedGroupIntelligence::ProcessIgnorePlayerGroup()` | 0x5AE264 | parsial | FindPlayerPed/Wanted global + event vtable + delete event/allocator pool |
| CPedGroupIntelligence | `CPedGroupIntelligence::Process()` | 0x5AE61C | parsial | promosi event + allocator vcall + ComputeEventResponseTasks |
| CPedGroupIntelligence | `CPedGroupIntelligence::ComputeEventResponseTasks()` | 0x5AEA78 | parsial | dispatch GEH; tergantung tipe event/allocator hasil |
| CPedGroupMembership | `CPedGroupMembership::CPedGroupMembership(CPedGroupMembership const&)` | 0x5AAD24 | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupMembership | `CPedGroupMembership::CPedGroupMembership(CPedGroupMembership const&)` | 0x5AAD24 | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupMembership | `CPedGroupMembership::From(CPedGroupMembership const&)` | 0x5AAD28 | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupMembership | `CPedGroupMembership::Flush()` | 0x5AAEE8 | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupMembership | `CPedGroupMembership::RemoveMember(int)` | 0x5AAFAC | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupMembership | `CPedGroupMembership::RemoveAllFollowers(bool)` | 0x5AB084 | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupMembership | `CPedGroupMembership::RemoveNFollowers(int)` | 0x5AB1A8 | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupMembership | `CPedGroupMembership::AddMember(CPed*, int)` | 0x5AB2FC | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupMembership | `CPedGroupMembership::SetLeader(CPed*)` | 0x5AB3B8 | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupMembership | `CPedGroupMembership::RemoveMember(CPed*)` | 0x5AB604 | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupMembership | `CPedGroupMembership::AddFollower(CPed*)` | 0x5AB6A8 | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupMembership | `CPedGroupMembership::Process()` | 0x5AB9E4 | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupMembership | `CPedGroupMembership::AppointNewLeader()` | 0x5ABBA4 | bisa-A/B | fake ped pool + intelligence; ref/decision-maker |
| CPedGroupPlacer | `CPedGroupPlacer::PlaceGroup(ePedType, int, CVector const&, int) const` | 0x5B2D38 | parsial | mode invalid->false + dispatch; worker spawn live |
| CPedGroupPlacer | `CPedGroupPlacer::PlaceFormationGroup(ePedType, int, CVector const&, int) const` | 0x5B2D64 | tidak-bisa | CPopulation::AddPed spawn + ground/LOS/camera live; gate saja tidak cukup |
| CPedGroupPlacer | `CPedGroupPlacer::PlaceChatGroup(ePedType, int, CVector const&, int) const` | 0x5B32B8 | parsial | gate num<2/claim bisa; spawn AddPed+LOS/ground live tidak |
| CPedGroupPlacer | `CPedGroupPlacer::PlaceRandomGroup(ePedType, int, CVector const&, int) const` | 0x5B39C8 | parsial | gate num<2/claim bisa; spawn AddPed+LOS/ground live tidak |
| CPedGroups | `CPedGroups::Save()` | 0x57B104 | parsial | work-buffer save di-seed + ped ref pool; fence globals |
| CPedGroups | `CPedGroups::Load()` | 0x57C0F0 | parsial | work-buffer + ped pool + task/event script-command; jangan flush grup lama |
| CPedGroups | `CPedGroups::RemoveGroup(int)` | 0x5B2454 | bisa-A/B | seed ms_groups/ms_activeGroups; member fake |
| CPedGroups | `CPedGroups::RemoveAllFollowersFromGroup(int)` | 0x5B24A8 | bisa-A/B | seed ms_groups/ms_activeGroups; member fake |
| CPedGroups | `CPedGroups::Process()` | 0x5B26B0 | parsial | IsPlayerOnAMission script global + Intelligence Process 8 grup |
| CPedGroups | `CPedGroups::RegisterKillByPlayer()` | 0x5B2940 | bisa-A/B | seed ms_bIsPlayerOnAMission/ms_iNoOfPlayerKills |
| CPedPotentialCollisionScanner | `CPedPotentialCollisionScanner::ScanForPedPotentialCollisionEvents(CPed const&, CPed*) const` | 0x5B74C4 | parsial | ped-scanner array + go-to task + event group |
| CPedScanner | `CPedScanner::ScanForPedsInRange(CPed const&)` | 0x5B6608 | bisa-A/B | gate IsAlive + sector fixture |
| CPedStuckChecker | `CPedStuckChecker::TestPedStuck(CPed*, CEventGroup*)` | 0x5B53EC | parsial | counter/timer + task type + world probe + event group |
| CSexyPedScanner | `CSexyPedScanner::IsScanPermitted(CPed const&) const` | 0x5B8C4C | parsial | timer + entity array + stats + LOS + event group |
| CSexyPedScanner | `CSexyPedScanner::ScanForSexyPedEvents(CPed const&, CEntity**, int)` | 0x5B8C70 | parsial | timer + entity array + stats + LOS + event group |
| CVehiclePotentialCollisionScanner | `CVehiclePotentialCollisionScanner::ScanForVehiclePotentialCollisionEvents(CPed const&, CEntity**, int)` | 0x5B77E0 | parsial | closest vehicle + col model + event group |
| CVehicleScanner | `CVehicleScanner::ScanForVehiclesInRange(CPed const&)` | 0x5B6564 | bisa-A/B | gate ped + sector fixture |

## Lampiran: residual Vehicle lain 98 (di luar kelas inti wave14)

| Kelas | Fungsi | Addr | Kategori | Alasan / kebutuhan state |
|---|---|---|---|---|
| CBouncingPanel | `CBouncingPanel::ProcessPanel(CVehicle*, RwFrame*, CVector, CVector, float, float)` | 0x691938 | parsial | panel entity/matrix |
| CCarGenerator | `CCarGenerator::SwitchOn()` | 0x68F52C | parsial | generator state + spawn vehicle/streaming |
| CCarGenerator | `CCarGenerator::DoInternalProcessing()` | 0x68F560 | parsial | generator state + spawn vehicle/streaming |
| CCarGenerator | `CCarGenerator::CheckForBlockage(int)` | 0x68FF24 | parsial | generator state + spawn vehicle/streaming |
| CCarGenerator | `CCarGenerator::Process()` | 0x690100 | parsial | generator state + spawn vehicle/streaming |
| CCarGenerator | `CCarGenerator::CheckIfWithinRangeOfAnyPlayers()` | 0x69021C | parsial | generator state + spawn vehicle/streaming |
| CDamageManager | `CDamageManager::ProgressDoorDamage(unsigned char, CAutomobile*)` | 0x690AB4 | bisa-A/B | buffer damage panel/door |
| CDamageManager | `CDamageManager::ApplyDamage(CAutomobile*, tComponent, float, float)` | 0x690C50 | bisa-A/B | buffer damage panel/door |
| CDoor | `CDoor::Process(CVehicle*, CVector&, CVector&, CVector&)` | 0x6910FC | parsial | buffer door ratio/angle |
| CDoor | `CDoor::ProcessImpact(CVehicle*, CVector&, CVector&, CVector&)` | 0x691578 | parsial | buffer door ratio/angle |
| CPed | `CPed::DeadPedMakesTyresBloody()` | 0x67E79C | parsial | fake ped; subsystem Vehicle |
| CPed | `CPed::MakeTyresMuddySectorList(CPtrList&)` | 0x67E8F4 | parsial | fake ped; subsystem Vehicle |
| CPlaneTrails | `CPlaneTrails::Update()` | 0x6CA174 | parsial | trail render state |
| CSpecialPlateHandler | `CSpecialPlateHandler::Find(int, char*)` | 0x68F2EC | bisa-A/B | plate text buffer statis |
| CSpecialPlateHandler | `CSpecialPlateHandler::Add(int, char*)` | 0x68F490 | bisa-A/B | plate text buffer statis |
| CSpecialPlateHandler | `CSpecialPlateHandler::Remove(int)` | 0x68F4E0 | bisa-A/B | plate text buffer statis |
| CTheCarGenerators | `CTheCarGenerators::Process()` | 0x690560 | parsial | array generator global + spawn |
| CTheCarGenerators | `CTheCarGenerators::CreateCarGenerator(float, float, float, float, int, short, short, unsigned char, unsigned char, unsigned char, unsigned short, unsigned short, unsigned char, unsigned char)` | 0x6905FC | parsial | array generator global + spawn |
| CTheCarGenerators | `CTheCarGenerators::RemoveCarGenerators(unsigned char)` | 0x690764 | parsial | array generator global + spawn |
| CTheCarGenerators | `CTheCarGenerators::Init()` | 0x6907A8 | parsial | array generator global + spawn |
| CTrainDoor | `CTrainDoor::IsClosed() const` | 0x691818 | bisa-A/B | buffer door + ratio/posisi |
| CTrainDoor | `CTrainDoor::RetTranslationWhenClosed() const` | 0x69183C | bisa-A/B | buffer door + ratio/posisi |
| CTrainDoor | `CTrainDoor::IsFullyOpen() const` | 0x691854 | bisa-A/B | buffer door + ratio/posisi |
| CTrainDoor | `CTrainDoor::RetTranslationWhenOpen() const` | 0x691890 | bisa-A/B | buffer door + ratio/posisi |
| CTrainDoor | `CTrainDoor::IsInUse()` | 0x6918A8 | bisa-A/B | buffer door + ratio/posisi |
| CTrainDoor | `CTrainDoor::Open(float)` | 0x6918D0 | bisa-A/B | buffer door + ratio/posisi |
| CTrainNode | `CTrainNode::GetLightingFromCollision()` | 0x69FD30 | bisa-A/B | node track buffer |
| CVehicleAnimGroup | `CVehicleAnimGroup::GetGroup(int)` | 0x6B6F24 | bisa-A/B | tabel anim group statis |
| CVehicleAnimGroup | `CVehicleAnimGroup::ComputeAnimDoorOffsets(int)` | 0x6B6FB4 | bisa-A/B | tabel anim group statis |
| CWaterLevel | `CWaterLevel::WaterLevelInitialise()` | 0x6B8688 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::AddWaterLevelQuad(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar, int, int, CRenPar, unsigned int)` | 0x6B8C98 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::AddWaterLevelTriangle(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar, unsigned int)` | 0x6B8F7C | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::FillQuadsAndTrianglesList()` | 0x6B9100 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::AddToQuadsAndTrianglesList(int, int, int, unsigned int)` | 0x6B9664 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::MarkQuadsAndPolysToBeRendered(int, int, bool)` | 0x6B9714 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::Shutdown()` | 0x6B9894 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::AddWaterLevelVertex(int, int, CRenPar)` | 0x6B98F4 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::AddWaveToResult(float, float, float*, float, float, CVector*)` | 0x6B9A34 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::CalculateWavesOnlyForCoordinate(int, int, float, float, float*)` | 0x6BA668 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::AddWaveToResult(int, int, float*, float, float)` | 0x6BA830 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::GetWaterLevel(float, float, float, float*, bool, CVector*)` | 0x6BA834 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::GetWaterLevelNoWaves(float, float, float, float*, float*, float*)` | 0x6BA8DC | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::TestQuadToGetWaterLevel(CWaterQuad*, float, float, float, float*, float*, float*)` | 0x6BAAFC | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::TestTriangleToGetWaterLevel(CWaterTriangle*, float, float, float, float*, float*, float*)` | 0x6BAD40 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::TestLineAgainstWater(CVector, CVector, CVector*)` | 0x6BB044 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::PreRenderWater()` | 0x6BB3A8 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::ScanThroughBlocks()` | 0x6BB4CC | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::HandleBeachToysStuff()` | 0x6BB94C | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::RenderSeaBedSegment(int, int, float, float, float, float)` | 0x6BB994 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::RenderDetailedSeaBedSegment(int, int, float, float, float, float)` | 0x6BBABC | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::RenderWater()` | 0x6BBCA4 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::RenderAndEmptyRenderBuffer()` | 0x6BC678 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::RenderWaterTriangle(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar)` | 0x6BC6F0 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::RenderWaterRectangle(int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar)` | 0x6BC8C0 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::RenderBoatWakes()` | 0x6BCA80 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::BlockHit(int, int)` | 0x6BCE60 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::CalculateWavesForCoordinate(int, int, float, float, float*, float*, float*, CVector*)` | 0x6BCF08 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::RenderHighDetailWaterTriangle(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar)` | 0x6BD248 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::SplitWaterTriangleAlongXLine(int, int, int, CRenPar, int, int, CRenPar, int, int, CRenPar)` | 0x6BD3D4 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::RenderHighDetailWaterTriangle_OneLayer(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar, int, int, int, int)` | 0x6BD704 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::RenderFlatWaterTriangle(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar)` | 0x6BDDC8 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::RenderFlatWaterTriangle_OneLayer(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar, int)` | 0x6BDE80 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::RenderHighDetailWaterRectangle(int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar)` | 0x6BE140 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::SplitWaterRectangleAlongXLine(int, int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar)` | 0x6BE330 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::SplitWaterRectangleAlongYLine(int, int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar)` | 0x6BE498 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::SetUpWaterFog(int, int, int, int)` | 0x6BE600 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::RenderHighDetailWaterRectangle_OneLayer(int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar, int, int, int, int, int)` | 0x6BE780 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::RenderFlatWaterRectangle(int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar)` | 0x6BEE3C | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::RenderFlatWaterRectangle_OneLayer(int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar, int)` | 0x6BF1AC | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::SplitWaterTriangleAlongYLine(int, int, int, CRenPar, int, int, CRenPar, int, int, CRenPar)` | 0x6BF474 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::RenderTransparentWater()` | 0x6BFAC8 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::RenderWakeSegment(CVector2D&, CVector2D&, CVector2D&, CVector2D&, float&, float&, float&, float&, float&)` | 0x6BFACC | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::ChangeWaterConfiguration(int)` | 0x6BFF48 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::GetGroundLevel(CVector const&, float*, ColData*, float)` | 0x6BFF84 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::GetGroundLevel_WS(CVector const&, float*, ColData*, float)` | 0x6C0028 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::GetWaterDepth(CVector const&, float*, float*, float*)` | 0x6C0178 | parsial | tabel air global di-seed; render/init file parsial |
| CWaterLevel | `CWaterLevel::RenderWaterFog()` | 0x6C0268 | tidak-bisa | render GL/RW live |
| CWaterLevel | `CWaterLevel::CreateBeachToy(CVector const&, eBeachToy)` | 0x6C0640 | parsial | tabel air global di-seed; render/init file parsial |
| WaterCreatureManager_c | `WaterCreatureManager_c::TryToExitGroup(WaterCreature_c*)` | 0x6B7D74 | parsial | pool creature + spawn/update world |
| WaterCreatureManager_c | `WaterCreatureManager_c::Init()` | 0x6B7F98 | parsial | pool creature + spawn/update world |
| WaterCreatureManager_c | `WaterCreatureManager_c::Exit()` | 0x6B7FEC | parsial | pool creature + spawn/update world |
| WaterCreatureManager_c | `WaterCreatureManager_c::Update(float)` | 0x6B8098 | parsial | pool creature + spawn/update world |
| WaterCreatureManager_c | `WaterCreatureManager_c::GetRandomWaterCreatureId()` | 0x6B8480 | parsial | pool creature + spawn/update world |
| WaterCreatureManager_c | `WaterCreatureManager_c::TryToFreeUpWaterCreatures(int)` | 0x6B85B0 | parsial | pool creature + spawn/update world |
| WaterCreature_c | `WaterCreature_c::Init(int, CVector*, WaterCreature_c*, float, float)` | 0x6B70E0 | parsial | entity/matrix/anim creature |
| WaterCreature_c | `WaterCreature_c::Exit()` | 0x6B7470 | parsial | entity/matrix/anim creature |
| WaterCreature_c | `WaterCreature_c::Update(float)` | 0x6B74E8 | parsial | entity/matrix/anim creature |
| cBuoyancy | `cBuoyancy::ProcessBuoyancy(CPhysical*, float, CVector*, CVector*)` | 0x691C98 | parsial | entity+col model+water level |
| cBuoyancy | `cBuoyancy::PreCalcSetup(CPhysical*, float)` | 0x691F04 | parsial | entity+col model+water level |
| cBuoyancy | `cBuoyancy::AddSplashParticles(CPhysical*, CVector, CVector, CVector, unsigned char)` | 0x6922AC | parsial | entity+col model+water level |
| cBuoyancy | `cBuoyancy::SimpleCalcBuoyancy(CPhysical*)` | 0x692734 | parsial | entity+col model+water level |
| cBuoyancy | `cBuoyancy::CalcBuoyancyForce(CPhysical*, CVector*, CVector*)` | 0x692B14 | parsial | entity+col model+water level |
| cBuoyancy | `cBuoyancy::FindWaterLevel(CVector const&, CVector*, tWaterLevel*)` | 0x692BBC | parsial | entity+col model+water level |
| cBuoyancy | `cBuoyancy::FindWaterLevelNorm(CVector const&, CVector*, tWaterLevel*, CVector*)` | 0x692C78 | parsial | entity+col model+water level |
| cBuoyancy | `cBuoyancy::SimpleSumBuoyancyData(CVector&, tWaterLevel)` | 0x692D38 | parsial | entity+col model+water level |
| cBuoyancy | `cBuoyancy::ProcessBuoyancyBoat(CVehicle*, float, CVector*, CVector*, bool)` | 0x692EA0 | parsial | entity+col model+water level |
| cHandlingDataMgr | `cHandlingDataMgr::GetHandlingId(char const*)` | 0x693378 | tidak-bisa | load handling.cfg file IO |
| cTransmission | `cTransmission::CalculateDriveAcceleration(float const&, unsigned char&, float&, float const&, float*, float*, unsigned char, unsigned char)` | 0x6A4CB0 | bisa-A/B | handling/transmission buffer |
