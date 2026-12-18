# 01 — CCarCtrl (Platform/Input, 88 fungsi belum-verified)
Worker slice PLATFORM/INPUT 1/10. Sumber: `ledger/functions-arm64.csv` (subsystem=`Platform/Input`, status!=`verified`, class=`CCarCtrl` = 88 baris, 0x3AADA8..0x3C0DD4), implementasi `source/game/Vehicles/CarCtrl.cpp` (4487 baris) + `CarCtrl.h`, pola adapter `device-test/native/tests/test_platform_world.cpp` (run_car_ctrl: 21 fungsi CCarCtrl sudah verified — chooser/sequence/interest-list; komentar di sana eksplisit: "Spawning, steering physics and loaded-node searches excluded" — 88 ini persis sisa itu) dan `test_wave14.cpp` (vehicle-pool fixture). Draft kode: `01-ccarctrl.cpp` di folder ini (belum di-wire ke CMake/cases.inc, sesuai aturan tidak menyentuh file bersama).
## Hitungan
| Kelas | Arti | Jumlah |
|---|---|---|
| A bisa-A/B-langsung | fake vehicle/entity + global ter-seed kedua sisi + srand ulang; jalur utama terjangkau, tanpa spawn/delete/sektor-global/graf node | **29** |
| B parsial | butuh satu fixture tambahan yang bisa dibangun (F-path/F-sektor-global/F-pool/pool ped/event) atau hanya subset cabang yang jujur terjangkau / efek callee tak terbandingkan | **51** |
| C tidak-bisa (terisolasi) | spawn/delete kendaraan+ped nyata, CWorld::Add/Remove, streaming/model RW, manager accident/fire/train/plane; early-out saja tidak cukup untuk klaim verified | **8** |
| Total | | **88** |
Catatan kejujuran klaim: kelas B yang hanya menguji subset (early-out/kosong/tanpa-delete/tanpa-tembak) TIDAK boleh menaikkan ledger ke `verified` sendirian — catat sebagai bukti parsial. Kelas B yang fixture-nya lengkap (F-path untuk FindPathDirection/Clip/DealWithBend/FindLinks/PickNextNodeToChaseCar) bisa naik A sesudah fixture terbukti di perangkat.
## Fixture yang dibutuhkan
### F1 — fake vehicle pair (kelas A, preseden run_car_ctrl + wave14)
- Dua buffer identik 0xC68 (stride pool kendaraan; menutup CAutomobile 0xBC8, CHeli 0xC60,
  CPlane 0xC68) vehO/vehR + matrix 0x48 matO/matR terpisah; seed: m_pMat+0x18->mat sendiri,
  pos sederhana+0x08, RandomSeed+0x30, m_nModelIndex+0x32, m_info+0x5A (type2|status<<3),
  MoveSpeed+0x68, AutoPilot+0x4C0 (Old/New/VeryOldNode, link, DrivingMode+0x4EA,
  Mission+0x4EB, target+0x51C, path nodes+0x528, NumPathNodes+0x548, pTargetEntity+0x550,
  CruiseSpeed byte+0x500, SpeedMultiplier+0x4F8), flags+0x568, driver+0x5A0/passengers+0x5A8,
  ForcedRandomSeed+0x59E, createdBy+0x610, kontrol pesawat/heli+0xBC8..0xBD8, +0xB88/+0xBEC/+0xBF4.
  Bandingkan seluruh buffer + matrix; lane pointer (m_pMat, driver, target) dinormalisasi/
  dikecualikan — jangan memcmp pointer mentah antar sisi.
- Vtable: recording vtable adapter (128 slot, hitung panggilan+arg terakhir per slot, reset
  per sisi) untuk slot virtual (DeleteVehicle slot1, SetIsStatic slot5, Teleport slot15,
  slot54 tinggi). Panggilan non-virtual (CanBeDeleted, IsUpsideDown, GetBoundCentre,
  FireFixedMachineGuns, PlaceOnRoadProperly, SetUpDriver/SetupPassenger) TIDAK bisa dicegat:
  callee asli vs rev_ jalan di buffer fake — itu bagian A/B, tapi seed harus cukup agar tidak
  crash (model-info/col, matrix tegak, driver null bila perlu).
- Fake model-info/col: `CModelInfo::ms_modelInfoPtrs` kedua sisi -> info adapter yang sama
  (m_pColModel+0x30 -> col dengan bounds +0x00/+0x04/+0x0C/+0x10, radius+0x24;
  m_vehicleType+0x6C untuk GetNewVehicle). Preseden pwFakeModelInfos (hanya 512 entri —
  model kendaraan 400..611 butuh >=612 entri, wave14 memakai 4096).
- Global ter-seed KEDUA sisi (peringatan r8 di test_platform_world: simbol reversed terikat
  rev_, seeding satu sisi = crash/fail dominan): CTimer m_snTimeInMilliseconds/
  m_snPreviousTimeInMilliseconds/m_FrameCounter/ms_fTimeStep; CWorld::Players/PlayerInFocus
  via pwSeedPlayer (ped di (120,220,10), wanted+0x2C, playerData+0x540) — FindPlayerPed/
  Coors/Speed/Vehicle/Wanted deref Players[0] tanpa cek; CWorld::ms_nCurrentScanCode;
  CCarCtrl statics + apCarsToKeep/aCarsToKeepTime (nama lokal _ZL.. di rev, preseden run_car_ctrl);
  CStreaming::ms_aInfoForModel[].m_status untuk ChoosePoliceCarModel.
- `srand(seed)` diulang persis sebelum panggilan orig dan rev (preseden run_car_ctrl);
  fungsi yang srand(ForcedRandomSeed) sendiri tetap di-seed sama.
- Input/OS/file: TIDAK ada kebutuhan input sentuh/HID, file, atau jaringan untuk 88 fungsi ini.
  Satu-satunya "OS" adalah fork-per-case runner yang sudah ada. Game cache /sdcard/GTASA
  tidak dibutuhkan (tidak ada parsing file di kelas ini); jangan baca/tulis cache.

### F2 — daftar sektor buatan (argumen CPtrList&)
CPtrList = head pointer saja: head -> PtrNode{item,next} adapter -> fake entity F1.
Seed scan-code entity+0x48 != ms_nCurrentScanCode, flag+0x28 bit0 sesuai gerbang tiap fungsi
(perhatikan WeaveThroughObjects terbalik), m_info type+0x5A (2 kendaraan/3 ped).
Preseden: argumen 'l' sector-list wave11/13/14.

### F-pool — fake vehicle/ped pool (preseden wave14, terbukti)
CPools::ms_pVehiclePool kedua sisi -> FakePool stride 0xC68 (storage+0x00, flags+0x08,
size+0x10, freeIndex+0x14), slot terisi flag>=0, kosong 0x80|i; ped pool stride 0x9C8.
Restore pointer global sesudah case. Untuk IsPoliceVehicleInPursuit read-only = A;
spawn/delete di atasnya tetap B/C (identitas objek hasil spawn tak terbandingkan jujur).

### F-path — graf node buatan (BELUM ada preseden; kunci 16 fungsi B)
ThePaths (CPathFind 0x4CA8) kedua sisi: tulis pointer yang SAMA ke array adapter untuk
pNodes[region]+0x1008, pLinks+0x1248, pAdjacentNodes+0x1488, pAdjacentLinks+0x1B48,
NumNodes+0x1FC8 (layout DWARF di CarCtrl.cpp:685, VALIDATE_SIZE 0x4CA8); region lain null;
restore sesudah case. Node CPathNode 0x28 (coors int16/8 di +0x10, IndexAdjacentNodes+0x18,
Address+0x1A, NumberAdjNodes nibble+0x20, Speed/Density+0x21/+0x22), link CCarPathLink 0xE
(coors+0x00, DirXb/DirYb+0x08/+0x09, Width+0x0A, lanes+0x0B). Risiko: offset ThePaths asli
vs reversed harus sama (keduanya dari DWARF yang sama, tapi belum terbukti di perangkat);
search nyata (FindNodeClosestToCoorsFavourDirection, Find2NodesForCarCreation, DoPathSearch)
juga membaca apHashTable+0x08/grid — F-path array saja tidak cukup untuk itu, makanya
Join*/GenerateCarCreationCoors2/ReconsiderRoute tetap B walau F-path ada.

### F-sektor-global — CWorld::ms_aRepeatSectors
256 repeat sector x 0x18 (list kendaraan+0x00/ped+0x08/objek+0x10) kedua sisi menunjuk
daftar F2 yang sama + ms_nCurrentScanCode seed (termasuk kasus wrap 0xFFFF -> ClearScanCodes,
yang menyentuh semua sektor/entitas — seed harus konsisten). Untuk FindMaximumSpeed/
ScanForPedDanger/FindAngleToWeaveThroughTraffic.
## Temuan yang memengaruhi desain tes
- Beberapa badan reversed adalah INFERENSI/stub, bukan transkripsi penuh: PossiblyFireHSMissile
  dan FireHeliRocketsAtTarget berhenti sesudah menulis timer (proyektil/roket tidak ditembak),
  SteerAICarWithPhysicsFollowPreRecordedPath stub StopPlaybackWithIndex, PickNextNodeForPlayer
  = delegasi PickNextNodeRandomly, SteerPlayerWhilstCruising/SteerAICarParkParallel/
  FollowPath_Racing = delegasi + paksa pedal, DealWithBend_Racing mengabaikan Link3/4,
  GenerateCarCreationCoors2/GenerateOneRandomCar/GenerateOneEmergencyServicesCar/
  PickNextNode*/AdvanceNode/SteerTowards ditandai INFERENSI detail. A/B kelas A/B di atas
  memang dirancang menangkap beda itu; kegagalan di cabang tersebut adalah temuan reversed,
  bukan kegagalan adapter — jangan di-skip diam-diam.
- Quirks tercatat di header CarCtrl.cpp yang relevan: pool-full menghapus kendaraan terdekat
  (RemoveCarsIfThePoolGetsFull memilih dist terkecil — nama fungsi menipu), IsThisVehicleOnRadar
  selalu 1 (sudah verified), apCarsToKeep hanya 2, GenerateRandomCars mengurangi
  TimeNextMadDriverChaseCreated ms_fTimeStep/50.
- FindLinksToGoWithTheseNodes membaca pAdjacentLinks[adjIndex+12] bila newNode tidak ketemu
  di 12 adj pertama — fixture F-path wajib menyediakan >=13 entri adj/link.
- DragCarToPoint/UpdateCarOnRails menulis point.z=15 dan pitch dari ground height; tanpa
  collision world hasil z adalah lastHeight seed — bandingkan apa adanya, jangan "perbaiki".
## Klasifikasi per fungsi (88)
| Alamat | Fungsi | Kelas | Alasan / kebutuhan |
|---|---|---|---|
| 0x3AADA8 | `CCarCtrl::GetNewVehicleDependingOnCarModel(int, unsigned char)` | B | F-pool wave14 + fake model-info m_vehicleType+0x6C per tipe 0..11; ctor chain (handling/anim/audio/model RW) jalan di slot pool — bandingkan offset slot+byte ternormalisasi, JANGAN dtor/delete slot; belum terbukti untuk semua subkelas |
| 0x3AAFCC | `CCarCtrl::GenerateCarCreationCoors2(CVector, float, float, float, bool, float, float, CVector*, CNodeAddress*, CNodeAddress*, float*, bool, bool)` | B | butuh ThePaths terisi + Find2NodesForCarCreation (search hash/grid) + TheCamera::IsSphereVisible + cache statik lokal (Stored*Node/UpdateCoors/UpdateTime beda per sisi, reset via lompatan waktu/pos); subset kosong=return false saja tanpa fixture node |
| 0x3ABB3C | `CCarCtrl::GenerateRandomCars()` | C | spawn massal GenerateOneRandomCar x100 + CTrain/CPlane::Do*GenerationAndRemoval + emergency; hanya early-out (cutscene/gang-war/currArea) yang terisolasi — tidak cukup klaim verified |
| 0x3ABC94 | `CCarCtrl::GenerateOneRandomCar()` | C | spawn kendaraan+occupants, CWorld::Add, streaming request/out, PlaceOnRoadProperly, convoy; butuh model ter-load + node graph + pool/ped nyata |
| 0x3ADA7C | `CCarCtrl::GenerateEmergencyServicesCar()` | C | accident/fire manager + streaming ambulance/fire + spawn; hanya gerbang awal (bAllow/wanted/area/total) terisolasi |
| 0x3ADCD8 | `CCarCtrl::ChoosePoliceCarModel(unsigned int)` | A | F1+wanted seed (pwSeedPlayer) + seed CStreaming::ms_aInfoForModel[285,286,287,427,432,433,490].m_status=1 & GetDefaultCopCarModel globals kedua sisi + srand ulang; murni pilihan model |
| 0x3AE158 | `CCarCtrl::PickNextNodeRandomly(CVehicle*)` | B | F-path (pNodes/pAdjacentNodes/pAdjacentLinks kedua sisi menunjuk array adapter yang sama) + srand(ForcedRandomSeed+0x59E) + AdvanceNode/FindLinks; IsThisAnAppropriateNode menyentuh CWorld::FindObjectsKindaColliding (sektor kosong=count0) |
| 0x3AEFB4 | `CCarCtrl::CreatePoliceChase(CVehicle*, int, CNodeAddress)` | C | spawn police+driver/passengers, event hate ke intelligence, task wander, CWorld::Add; early-out roll/model-belum-load saja yang terisolasi |
| 0x3AF450 | `CCarCtrl::CreateConvoy(CVehicle*, int)` | C | spawn 2-3 kendaraan+occupants+task+RegisterReference, CWorld::Add |
| 0x3AF8B8 | `CCarCtrl::SetUpDriverAndPassengersForVehicle(CVehicle*, int, int, bool, bool, int)` | B | spawn ped: F-pool ped wave13/14 + CAnimManager::GetAnimationBlockIndex("van") + MI_GANG_SMOKE + model-info vtable slot15; bandingkan slot driver/passenger, bukan identitas ped |
| 0x3AFA70 | `CCarCtrl::CreateCarForScript(int, CVector, unsigned char)` | C | ctor kendaraan (boat/car/train), CWorld::Add sektor, ClearSpaceForMissionEntity, mission-cleanup list + pool handle, JoinCarWithRoadSystem |
| 0x3AFDD8 | `CCarCtrl::JoinCarWithRoadSystem(CVehicle*)` | B | FindNodeClosestToCoorsFavourDirection = search ThePaths nyata (hash/grid); subset node kosong/adj=0 terisolasi, jalur penuh butuh graf node terisi yang konsisten dengan hash |
| 0x3B0000 | `CCarCtrl::SetCoordsOfScriptCar(CVehicle*, float, float, float, unsigned char, unsigned char)` | B | vtable slot5 SetIsStatic + slot15 Teleport (recording vtable), ClearSpaceForMissionEntity (sektor), PlaceOnRoadProperly, JoinMenurutMission (F-path), pool handle F-pool, FindGroundZForCoord bila z<=-100; subset tipe boat(5) menghindari join |
| 0x3B016C | `CCarCtrl::JoinCarWithRoadAccordingToMission(CVehicle*)` | B | dispatch DrivingMode ke JoinCarWithRoadSystem/GotoCoors — sekelas B keduanya; mode default (no-op) subset A |
| 0x3B02F4 | `CCarCtrl::RemoveDistantCars()` | B | F-pool iterasi + PossiblyRemoveVehicle (delete dikecualikan) + CRoadBlocks::GenerateRoadBlockPedsForCar spawn ped bila flag roadblock & dekat player — jaga flag mati untuk subset loop |
| 0x3B0410 | `CCarCtrl::PossiblyRemoveVehicle(CVehicle*)` | B | cabang non-delete (early-return, fade-out flag, interesting, range) F1+TheCamera seed+pwSeedPlayer; ekor DeleteFromWorld=CWorld::Remove sektor+dtor virtual tidak jujur di harness (preseden dtor wave10) |
| 0x3B0920 | `CCarCtrl::RemoveCarsIfThePoolGetsFull()` | B | F-pool + TheCamera pos + apCarsToKeep seed; kasus tanpa-delete (frame%8!=3, free>7, semua interesting/locked) subset; delete farthest dikecualikan |
| 0x3B0B88 | `CCarCtrl::UpdateCarOnRails(CVehicle*)` | B | F-path link + CCurves::CalcCurvePoint + DragCarToPoint (collision) + SlowOnRails + PickNextNodeAccordingStrategy; misi 1/12/24 subset berhenti |
| 0x3B1090 | `CCarCtrl::SlowCarOnRailsDownForTrafficAndLights(CVehicle*)` | B | CTrafficLights::ShouldCarStopForLight/Bridge (link/node+timer) + FindMaximumSpeed (sektor) + CAutoPilot::ModifySpeed; cabang stagger (frame+seed)&3!=0 subset A |
| 0x3B1188 | `CCarCtrl::PickNextNodeAccordingStrategy(CVehicle*)` | B | F-path node speed/density + dispatch chase/follow/random (semua B) + pwSeedPlayer |
| 0x3B12C8 | `CCarCtrl::DragCarToPoint(CVehicle*, CVector*)` | B | CCollision::ProcessLineSphere/IsStoredPolyStillValidVerticalLine + CWorld::ProcessVerticalLine (sektor/col nyata) + UpdateLightingFromStoredPolys + vtable slot54; subset dunia kosong (no-hit=lastHeight) saja |
| 0x3B17A8 | `CCarCtrl::FindMaximumSpeedForThisCarInTraffic(CVehicle*)` | B | scan CWorld::ms_aRepeatSectors[256] kedua sisi + ClearScanCodes/scan-code wrap + 3 sector-list; tempAction early-return subset A |
| 0x3B1A38 | `CCarCtrl::SlowCarDownForCarsSectorList(CPtrList&, CVehicle*, float, float, float, float, float*, float)` | A | F2 daftar sektor buatan (CPtrList head->PtrNode->fake entity) + scan-code seed; SlowCarDownForOtherCar hanya bila InSlowBox — atur entitas di luar box & satu di dalam dengan waktu aman (lihat B SlowCarDownForOtherCar) |
| 0x3B1B9C | `CCarCtrl::SlowCarDownForPedsSectorList(CPtrList&, CVehicle*, float, float, float, float, float*, float)` | B | F2 + event CEventPotentialGetRunOver ke CEventGroup intelligence ped (pool event/task) + driver IsPlayer; subset tanpa event (ped jauh/sudah scan) — efek event tidak terbandingkan byte-wise |
| 0x3B21D8 | `CCarCtrl::SlowCarDownForObjectsSectorList(CPtrList&, CVehicle*, float, float, float, float, float*, float)` | A | F2 + seed MI_ROADWORKBARRIER1/MI_ROADBLOCKFUCKEDCAR1/2 kedua sisi; model non-roadblock = skip, roadblock di luar box = skip |
| 0x3B237C | `CCarCtrl::ScanForPedDanger(CVehicle*)` | B | scan ms_aRepeatSectors + SlowPeds (event) + pwSeedPlayer |
| 0x3B256C | `CCarCtrl::SlowCarDownForOtherCar(CEntity*, CVehicle*, float*, float)` | B | F1 dua kendaraan+col, tetapi cabang rem mendaftarkan RegisterReference (reference pool/pEmptyList wave14) + FindPlayerVehicle; subset ahead<0 / time>=1.5 |
| 0x3B2E3C | `CCarCtrl::FindAngleToWeaveThroughTraffic(CVehicle*, CPhysical*, float, float, float)` | B | scan ms_aRepeatSectors + 3 WeaveThrough*SectorList; subset sektor kosong = Direction/left/right murni |
| 0x3B3300 | `CCarCtrl::WeaveThroughCarsSectorList(CPtrList&, CVehicle*, CPhysical*, float, float, float, float, float*, float*)` | A | F2 + fake entity/model-info/col; WeaveForOtherCar murni sudut |
| 0x3B3444 | `CCarCtrl::WeaveThroughPedsSectorList(CPtrList&, CVehicle*, CPhysical*, float, float, float, float, float*, float*)` | A | F2 + pwSeedPlayer (WeaveForPed cek FindPlayerPed) |
| 0x3B3584 | `CCarCtrl::WeaveThroughObjectsSectorList(CPtrList&, CVehicle*, float, float, float, float, float*, float*)` | A | F2; perhatikan gerbang terbalik !(flags&1) di reversed — uji kedua nilai flag |
| 0x3B3A5C | `CCarCtrl::PickNextNodeToChaseCar(CVehicle*, float, float, float, CVehicle*)` | B | F-path + AdvanceNode/FindLinks + srand seed |
| 0x3B41E0 | `CCarCtrl::PickNextNodeToFollowPath(CVehicle*)` | B | path-node di kendaraan+0x528/0x548 + RemoveOnePathNode + AdvanceNode (F-path), atau fallback JoinGotoCoors (path search) |
| 0x3B47E0 | `CCarCtrl::IsThisAnAppropriateNode(CVehicle*, CNodeAddress, CNodeAddress, CNodeAddress, bool, bool)` | B | F-path node switched-off/adj + IsLawEnforcementVehicle + CWorld::FindObjectsKindaColliding (sektor kosong subset) |
| 0x3B4E00 | `CCarCtrl::FindPathDirection(CNodeAddress, CNodeAddress, CNodeAddress, bool*)` | B | F-path coors 3 node saja (paling ringan di grup B; naik A begitu F-path terbukti) + node kosong/region null subset A |
| 0x3B4FA8 | `CCarCtrl::PickNextNodeForPlayer(CVehicle*)` | B | delegasi PickNextNodeRandomly di reversed (3636B asli vs wrapper) — B sekelas Randomly, A/B menguji klaim delegasi itu |
| 0x3B5B44 | `CCarCtrl::SwitchBetweenPhysicsAndGhost(CVehicle*)` | B | CColStore::HasCollisionLoaded (seed statik col-store) + PlaceOnRoadProperly + CDamageManager::SetWheelStatus; gerbang flag/mission/type subset A |
| 0x3B5E00 | `CCarCtrl::JoinCarWithRoadSystemGotoCoors(CVehicle*, CVector const&, bool, bool)` | B | ThePaths::DoPathSearch+RemoveBadStartNode = search graf nyata; subset graf kosong -> fallback JoinCarWithRoadSystem+return 1 |
| 0x3B5F68 | `CCarCtrl::SteerAICarWithPhysics(CVehicle*)` | B | SwitchBetweenPhysicsAndGhost + AreNodesLoadedForArea + JoinMenurutMission + OnlyMission (semua B) |
| 0x3B67D8 | `CCarCtrl::SteerAICarWithPhysics_OnlyMission(CVehicle*, float*, float*, float*, bool*)` | B | dispatch misi ke FollowPath/HeadingForTarget/park/block/escort (campuran A/B); misi 1/24 subset berhenti A |
| 0x3B7884 | `CCarCtrl::SteerAICarWithPhysicsHeadingForTarget(CVehicle*, CPhysical*, float, float, float*, float*, float*, bool*)` | B | FindAngleToWeaveThroughTraffic (scan sektor) sebelum SteerTowards |
| 0x3B7BB8 | `CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget(CVehicle*, CEntity*, float, float, float, float, float*, float*, float*, bool*)` | B | delegasi HeadingForTarget (scan sektor) |
| 0x3B7C7C | `CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget_Stop(CVehicle*, float, float, float, float, float*, float*, float*, bool*)` | A | F1; jaga tegak (IsUpsideDown=false) / driver=null agar TellOccupantsToLeaveCar tidak terpanggil; out-param steer/gas/brake/hand |
| 0x3B7E90 | `CCarCtrl::SteerAICarWithPhysicsFollowPath(CVehicle*, float*, float*, float*, bool*)` | B | F-path node/link + FindMaximumSpeed (sektor) + traffic lights; node kosong subset rem A |
| 0x3B8A24 | `CCarCtrl::SteerAICarWithPhysicsFollowPath_Racing(CVehicle*, float*, float*, float*, bool*)` | B | delegasi FollowPath + paksa gas=1/brake=0 di reversed (INFERENSI) — B sekelas FollowPath |
| 0x3B972C | `CCarCtrl::SteerAICarWithPhysicsFollowPreRecordedPath(CVehicle*, float*, float*, float*, bool*)` | B | HeadingForTarget (sektor) + StopPlaybackWithIndex recording (stub kosong di reversed) — cabang recording>=0 & dekat target patut dicurigai beda |
| 0x3B9ACC | `CCarCtrl::SteerAIHeliTowardsTargetCoors(CAutomobile*)` | A | F1 (0xC60) target+0x51C, cabang +0xB88<0 / fixed-orientation |
| 0x3B9B74 | `CCarCtrl::SteerAIPlaneTowardsTargetCoors(CAutomobile*)` | B | FlyAIPlaneInCertainDirection (FindFlightHeight+SetGearUp) |
| 0x3B9BC4 | `CCarCtrl::SteerAIBoatWithPhysicsHeadingForTarget(CVehicle*, float, float, float*, float*, float*)` | A | F1; SteerTowards murni field+out-param |
| 0x3B9D48 | `CCarCtrl::SteerAIBoatWithPhysicsAttackingPlayer(CVehicle*, float*, float*, float*, bool*)` | A | F1+pwSeedPlayer (FindPlayerCoors/Speed dari Players[0] seed) |
| 0x3B9FC4 | `CCarCtrl::SteerAIBoatWithPhysicsCirclingPlayer(CVehicle*, float*, float*, float*, bool*)` | A | F1+pwSeedPlayer; Normalise rel — hindari pos==player (div0) kecuali kasus tepi terpisah |
| 0x3BA1C8 | `CCarCtrl::SteerAICarBlockingPlayerForwardAndBack(CVehicle*, float*, float*, float*, bool*)` | A | F1+pwSeedPlayer |
| 0x3BA3F0 | `CCarCtrl::SteerAICarTowardsPointInEscort(CVehicle*, CVehicle*, float, float, float*, float*, float*, bool*)` | B | HeadingForTarget (scan sektor), exception=target car |
| 0x3BA72C | `CCarCtrl::GetAIPlaneToAttackPlayer(CAutomobile*)` | B | FlyAIPlane + TriggerDogFightMoves + TestWhetherToFirePlaneGuns (tembak) |
| 0x3BA830 | `CCarCtrl::GetAIPlaneToFlyInDirection(CAutomobile*)` | B | delegasi FlyAIPlaneInCertainDirection (4B asli = thunk; reversed wrapper) |
| 0x3BA834 | `CCarCtrl::SteerAIPlaneToFollowEntity(CAutomobile*)` | B | FlyAIPlaneInCertainDirection; target null subset A |
| 0x3BA8B8 | `CCarCtrl::SteerAIPlaneToCrashAndBurn(CAutomobile*)` | A | F1; tulis field 0xBC8/0xBCC/0xBD0/0xBD4 dari RandomSeed parity |
| 0x3BA8EC | `CCarCtrl::SteerAIHeliToCrashAndBurn(CAutomobile*)` | A | F1; tulis field 0xBCC/0xBD0/0xBD4/0xBD8 |
| 0x3BA92C | `CCarCtrl::GetAIHeliToAttackPlayer(CAutomobile*)` | B | FlyAIHeli (A) + TestWhetherToFirePlaneGuns (tembak) |
| 0x3BAAE4 | `CCarCtrl::GetAIHeliToFlyInDirection(CAutomobile*)` | A | F1; FlyAIHeliInCertainDirection(orientasi+0xBF4,1000,false) |
| 0x3BAAF8 | `CCarCtrl::SteerAIHeliToFollowEntity(CAutomobile*)` | A | F1+fake target entity+0x550 (termasuk null) |
| 0x3BADCC | `CCarCtrl::SteerAIHeliAsPoliceHeli(CAutomobile*)` | A | F1+pwSeedPlayer |
| 0x3BAEDC | `CCarCtrl::SteerAIHeliFlyingAwayFromPlayer(CAutomobile*)` | A | F1+pwSeedPlayer |
| 0x3BAF68 | `CCarCtrl::SteerAICarParkPerpendicular(CVehicle*, float*, float*, float*, bool*)` | A | F1 target AutoPilot+0x51C; cabang sampai (<1) & SteerTowards |
| 0x3BB268 | `CCarCtrl::SteerAICarParkParallel(CVehicle*, float*, float*, float*, bool*)` | A | F1; delegasi ParkPerpendicular di reversed — A/B justru menguji kesetaraan itu |
| 0x3BB534 | `CCarCtrl::SteerAIHeliToLand(CAutomobile*)` | A | F1 target+0x51C |
| 0x3BB63C | `CCarCtrl::SteerAIHeliToKeepEntityInView(CAutomobile*)` | A | F1+fake target + srand ulang (jitter rand) |
| 0x3BB918 | `CCarCtrl::GetAIPlaneToDoDogFight(CAutomobile*)` | B | FlyAIPlane + TestWhetherToFirePlaneGuns + srand jitter; target null subset A |
| 0x3BBAC8 | `CCarCtrl::GetAIPlaneToDoDogFightAgainstPlayer(CAutomobile*)` | B | pwSeedPlayer target=player vehicle/ped + GetAIPlaneToDoDogFight (B) |
| 0x3BBB14 | `CCarCtrl::SteerPlayerWhilstCruising(CVehicle*, float*, float*, float*, bool*)` | B | delegasi FollowPath di reversed (2912B asli) — B sekelas FollowPath, klaim delegasi yang diuji |
| 0x3BC674 | `CCarCtrl::DealWithBend_Racing(CVehicle*, CLinkAddress, CLinkAddress, CLinkAddress, CLinkAddress, signed char, signed char, signed char, signed char, float, float*, float*, float*, float*, CVector*)` | B | F-path 2 link (Link3/4 & invert3/4 diabaikan reversed, INFERENSI) — out-param bend/dist/inpoint |
| 0x3BCE0C | `CCarCtrl::ClipTargetOrientationToLink(CVehicle*, CLinkAddress, signed char, float*, float, float)` | B | F-path link dir/lanes/width; region null subset return A |
| 0x3BD3F8 | `CCarCtrl::FlyAIPlaneInCertainDirection(CPlane*)` | B | FindFlightHeight(plane,angle) eksternal (state plane/world belum dipetakan) + CPlane::SetGearUp bila z>50; tulis kontrol 0xBC8/0xBCC/0xBD0/0xBD4 |
| 0x3BDA1C | `CCarCtrl::TriggerDogFightMoves(CVehicle*, CVehicle*)` | A | F1 dua fake plane + srand ulang; dist>70 early-out & tulis 0xBCC/0xBD0 |
| 0x3BDC08 | `CCarCtrl::TestWhetherToFirePlaneGuns(CVehicle*, CEntity*)` | B | cabang tembak CVehicle::FireFixedMachineGuns (weapon/audio/projectile, non-virtual tak bisa dicegat); subset null/jauh>150/dot<=0.8 A |
| 0x3BDD08 | `CCarCtrl::PossiblyFireHSMissile(CVehicle*, CEntity*)` | B | reversed STUB sesudah timer (AddProjectile tidak dipanggil) vs asli menembak — cabang tembak diperkirakan BEDA + efek projectile pool; subset null/jauh/cooldown A, dan kegagalan cabang tembak adalah temuan, bukan alasan skip |
| 0x3BDE78 | `CCarCtrl::FlyAIHeliInCertainDirection(CHeli*, float, float, bool)` | A | F1; delegasi FixedOrientation |
| 0x3BE71C | `CCarCtrl::FlyAIHeliToTarget_FixedOrientation(CHeli*, float, CVector, bool)` | A | F1; tulis kontrol 0xBCC/0xBD0/0xBD4/0xBD8, desiredHeight+0xBEC |
| 0x3BEAE8 | `CCarCtrl::FireHeliRocketsAtTarget(CAutomobile*, CEntity*)` | B | reversed STUB sesudah timer (roket tidak ditembak) — sama seperti PossiblyFireHSMissile |
| 0x3BEE0C | `CCarCtrl::FindLinksToGoWithTheseNodes(CVehicle*)` | B | F-path adj/link + srand(ForcedRandomSeed) + CCollision::DistToLine murni; baca adj[found] bisa out-of-range bila newNode tak ketemu (found=12) — fixture sediakan 13 entri |
| 0x3BF388 | `CCarCtrl::GenerateOneEmergencyServicesCar(unsigned int, CVector)` | C | spawn CAutomobile+occupants (ambulance/fire/police), CWorld::Add, node creation coors + ground collision |
| 0x3BF808 | `CCarCtrl::ScriptGenerateOneEmergencyServicesCar(unsigned int, CVector)` | C | delegasi GenerateOneEmergencyServicesCar (spawn) + JoinGotoCoors (path search) |
| 0x3BF9E8 | `CCarCtrl::ReconsiderRoute(CVehicle*)` | B | FindNodesThisCarIsNearestTo (F-path) + DoPathSearch bila target jauh + FindLinks |
| 0x3BFDC4 | `CCarCtrl::FindNodesThisCarIsNearestTo(CVehicle*, CNodeAddress&, CNodeAddress&)` | B | F-path scan 3x3 region + FindX/YRegionForCoors + DistToLine; subset semua region null = empty/empty |
| 0x3C02FC | `CCarCtrl::IsPoliceVehicleInPursuit(int)` | A | F-pool read-only (preseden wave14 FakePool stride 0xC68) + pwSeedPlayer; tanpa delete |
| 0x3C0680 | `CCarCtrl::WeaveForOtherCar(CEntity*, CVehicle*, float*, float*)` | A | F1 fake other+col bounds + pwSeedPlayer; murni sudut, tanpa spawn |
| 0x3C0BDC | `CCarCtrl::WeaveForPed(CEntity*, CVehicle*, float*, float*)` | A | F1 + pwSeedPlayer + col half-width; murni sudut |
| 0x3C0DD4 | `CCarCtrl::WeaveForObject(CEntity*, CVehicle*, float*, float*)` | A | F1 fake object+col bounds; murni sudut (margin 0.145) |

Mangled name persis ada di `01-ccarctrl.cpp` (kelas A sebagai DT_TEST draft, B/C sebagai daftar komentar) — salin dari ledger, jangan ketik ulang.
## Urutan pengerjaan yang disarankan
1. Kelas A 29 fungsi dengan F1+F2+F-pool-readonly (draft cpp sudah mengelompokkan
   5-6 simbol per DT_TEST mengikuti pola split r5; satu case gagal tidak menjatuhkan sisanya).
2. F-path, lalu B ringan: FindPathDirection, ClipTargetOrientationToLink, DealWithBend_Racing,
   FindLinksToGoWithTheseNodes, PickNextNodeToChaseCar, IsThisAnAppropriateNode (sektor kosong).
3. F-sektor-global, lalu FindMaximumSpeedForThisCarInTraffic, FindAngleToWeaveThroughTraffic,
   ScanForPedDanger, dan rantai HeadingForTarget/BlockTarget/Escort/PreRecorded/OnlyMission.
4. Subset B sisanya dengan klaim parsial eksplisit; kelas C tetap `reversed` dengan alasan
   spawn/delete/world-state (sesuai tingkat bukti di device-test/README.md).
