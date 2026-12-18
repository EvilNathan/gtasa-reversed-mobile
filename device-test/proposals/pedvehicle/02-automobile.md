# Proposal adapter A/B — kelompok 02-automobile (PED+VEHICLE)

Status: DRAFT proposal, belum diintegrasikan, belum dijalankan di perangkat.
Draft .cpp lolos cek sintaks host (`g++ -fsyntax-only`, include disesuaikan
sementara); itu bukan bukti A/B dan bukan kompilasi arm64.
Kelas: `CAutomobile`, `CBmx`, `CDamageManager`, `CDoor` (subsystem=Vehicle).
Sumber daftar: `ledger/functions-arm64.csv`, `status != verified`, diambil
2026-12-18. Badan fungsi dibaca dari `source/game/Vehicles/Automobile.cpp`,
`Bmx.cpp`, `DamageMgr.cpp`, `Door.cpp` (+ header layout). Pola adapter
mengikuti `device-test/native/tests/test_entity.cpp` (kasus
`vehicle/automobile_helpers`, fake vtable pintu), `test_ped_vehicle_audio.cpp`
(arena dummy, normalisasi pointer, kZeroSeed dtor, catatan triage r10), dan
`test_wave12.cpp`/`test_wave13.cpp` (reset/snapshot global per sisi:
CTimer, `ms_modelInfoPtrs`, pool, Players, `rand()` reseed per sisi).
Fungsi yang sudah `verified` tidak diduplikasi (CAutomobile 29, CBmx 4,
CDamageManager 23, CDoor 2 di subsystem Vehicle; `CDoor::IsClosed/IsFullyOpen`
verified lewat subsystem Game/Other).

## Ringkasan jumlah

101 baris ledger = 97 alamat unik (alias C1/C2 ctor dan D1/D2 dtor berbagi
badan di CAutomobile dan CBmx; D0 terpisah).

| Kategori | Baris ledger | Alamat unik | Arti |
|---|---:|---:|---|
| B — bisa-A/B | 30 | 30 | Adapter isolasi buffer/arena + reset global per sisi dapat menguji jalur utama secara jujur; siap ditulis (draft di `02-automobile.cpp`). |
| P — parsial | 48 | 46 | A/B hanya subset cabang bermakna (gate/subset tanpa side-effect live); mendaftarkan di DT_TEST akan menaikkan ke `verified` dengan cakupan lemah — daftarkan hanya dengan catatan cakupan eksplisit, atau tunda sampai fixture pendukung ada. |
| T — tidak-bisa | 23 | 21 | Jalur utama butuh pool/world/render/audio/fx live, atau deleting-dtor; gate saja tidak cukup jujur untuk registrasi. Tetap `reversed`. |

Per kelas (baris ledger): CAutomobile B24/P43/T18 (85), CBmx B2/P5/T5 (12),
CDamageManager B2 (2), CDoor B2 (2).

Catatan ledger vs header: header Automobile.h menyebut D1/D2 di 0x66ED78 dan
D0 di 0x66ECD4, ledger sebaliknya (D1/D2 0x66ECD4 ukuran 104, D0 0x66ED78
ukuran 112). Adapter menyelesaikan simbol lewat mangled name, bukan alamat,
jadi klasifikasi mengikuti mangled ledger; selisih ini perlu dicek koordinator
saat integrasi (BELUM TERBUKTI mana yang benar).

## Kebutuhan entity state utama (fixture bersama yang diusulkan)

Satu fixture `AutoFixture` per sisi (orig/rev), di-seed identik, dibandingkan
sesudah tiap panggilan (buffer objek + arena, pointer lane dinormalisasi
seperti pola test_ped_vehicle_audio/wave12):

1. **Buffer kendaraan** 0xC00 byte (CAutomobile 0xBC8 + guard untuk field
   heli/plane 0xBE8/0xBF0 di luar sizeof; CBmx 0xA40 di buffer yang sama).
   Offset kunci: vptr 0x00 (fake vtable bila perlu), m_pMat 0x18,
   m_pRwObject 0x20, m_nFlags 0x28, m_nModelIndex 0x32 (i16), pReferences
   0x38, m_info/status 0x5A (5 bit bawah), m_nPhysicalFlags 0x64,
   m_vecMoveSpeed 0x68, m_vecTurnSpeed 0x74, m_fMass 0xB0, m_fTurnMass 0xB4,
   m_vecCOM 0xC8, m_nNoOfCollisionRecords 0xE9, collision record ptrs 0xF0,
   m_VehicleAudioEntity 0x198, pHandling 0x4A8, hFlagsLocal 0x4B8,
   AutoPilot 0x4C0 (0xA8; slowing flag +0x4B), m_nVehicleFlags 0x568,
   m_wheelScale 0x598, CarAlarmState 0x59C, pDriver 0x5A0,
   m_nSpecialColModel 0x5EF (seed -1 agar GetColModel tidak masuk
   m_aSpecialColModel global), m_fSteerAngle 0x600, VehicleCreatedBy 0x610,
   m_nHealth 0x634, m_pTowingVehicle 0x638, m_pVehicleBeingTowed 0x640,
   m_eDoorLockState 0x684, m_cHorn 0x6A4, m_vehicleType 0x738,
   Damage 0x758 (0x18), Door[6] 0x770 (CDoor 0x18), m_aCarNodes[25] 0x800,
   BouncingPanels[3] 0x8C8, ChassisDoor 0x928, m_aWheelColPoints[4] 0x940,
   m_aWheelRatios 0x9F0, m_aRatioHistory 0xA00, m_aWheelCounts 0xA10,
   m_aWheelPitchAngles 0xA44, m_aWheelSuspensionHeights 0xA54,
   m_aWheelAngularVelocity 0xA64, m_nAutomobileFlags 0xA84,
   m_nSuspensionHydraulics 0xA88, m_nOldSuspensionHydraulics 0xA8A,
   m_nBusDoorTimer 0xA8C, m_nBusDoorStart 0xA90, m_fSuspensionLength 0xA94,
   m_fLineLength 0xAA4, m_fHeightAboveRoad 0xAB4, ZRot 0xAC4,
   CumulativeDamage 0xB90, m_pFxSysNitro1/2 0xBB0/0xBB8.
   CBmx tambahan: m_aWheelOrigHeights (di CBike), m_fControlJump 0xA18,
   m_fMidWheelDistY 0xA30, m_fMidWheelFracY 0xA34.
2. **Matrix arena** 0x50 (CMatrix: basis 0x00/0x10/0x20, translasi 0x30,
   m_pRwMat 0x40) ditunjuk m_pMat; seed rotasi valid + edge (zz<0, degenerat).
   GetMatrix/GetPosition/GetSpeed/ApplyMoveForce/ApplyTurnForce adalah
   field math murni di atas state ini (ComWorld membaca m_pMat+m_vecCOM).
3. **Frame arena** per node 0xD0: privateFlags byte 0x03 bersih, modelling
   RwMatrixTag 0x20, ltm 0x60, objectList 0xA0 (list kosong: next/prev
   menunjuk head sendiri), child 0xB0=null, next 0xB8=null, root 0xC0=self.
   Ini membuat RwFrameForAllObjects/ForAllChildren/SetComponentVisibility
   (frame tanpa atomic/child) dan RwFrameGetLTM (tanpa sync) berjalan jujur.
   Node yang tidak dipakai = nullptr (banyak early-return bergantung padanya).
4. **ModelInfo arena** 0x6B0 + plant/restore `CModelInfo::ms_modelInfoPtrs`
   per sisi (pola wave12, simpan nilai lama, pulihkan sesudah kasus):
   m_pColModel 0x30, pCustomPlateMaterial 0x50, m_wheelScale 0x70,
   m_wheelScaleRear 0x74, m_handlingId 0x7A, m_numDoors 0x7C,
   m_pStructure 0x90 -> structure arena 0x360 dengan
   m_nFlagDamageModelsAvailable 0x35C (mask damageable per node),
   exhaust vector 0x5C0. Model index di-seed ke slot yang ditanam saja.
5. **ColModel/colData arena**: box bound (min/max), sphere bound,
   m_pColData -> colData arena (m_pSphereArray, m_pLineArray, counts)
   untuk GetTowHitchPos/SetUpWheelColModel/DoHover/ProcessSuspension.
6. **Handling arena** 0xE0 ditunjuk pHandling: fMass 0x04, Transmission
   0x2C, mFlags 0xCC, hFlags 0xD0.
7. **Damage/Door seed**: Damage bytes (engine 0x04, wheel 0x05, door 0x09,
   lights 0x10, panels 0x14 relatif Damage) dan Door[6] (openAngle 0x00,
   closedAngle 0x04, dirn 0x08, axis 0x0A, state 0x0B, angle 0x0C,
   prevAngle 0x10, angVel 0x14) disapu status 0..5, axis 0..2, dirn bit
   0x10/0x20/0x40/0x80/0x100.
8. **Global reset/snapshot per sisi** (resolve mangled, simpan, seed identik,
   bandingkan lane sesudah, pulihkan): `CTimer::m_snTimeInMilliseconds`,
   `CTimer::ms_fTimeStep`, `CTimer::m_FrameCounter`,
   `CCheat::m_aCheatsActive` (byte 56, 0x39), `CWeather::WetRoads`,
   `CAutomobile::m_sAllTaxiLights`, `pOldMatTexture`,
   `CDoor::DOOR_SPEED_MAX_CAPPED` (0.5f), TheCamera+0x43, stats untuk
   LaunchBunnyHopCB. Tabel read-only yang identik di kedua library
   (g_surfaceInfos adhesion, G_aComponentDamage) tidak perlu reset.
   `rand()`: `std::srand(seed)` ulang sebelum sisi orig dan sebelum sisi rev
   (pola wave12) untuk semua fungsi ber-rand.
9. **Entity lain arena**: towing/attach vehicle (buffer 0x758, pReferences
   kosong), driver ped (flag IsPlayer), list node Rcbandit. Pointer ke arena
   sendiri dinormalisasi jadi offset saat membandingkan.
10. **Fake vtable recording** (pola test_entity pintu): hanya slot yang
    dibutuhkan, mis. PlayCarHorn untuk PlayHornIfNecessary; hitungan panggilan
    dibandingkan, bukan alamat fungsi.

Penghalang utama kategori T/P: object/ped/vehicle pool + CWorld sector list,
audio entity live (AddAudioEvent/Say/Terminate), fx system (CreateFxSystem/
Kill/Play), RW clump/atomic/render state, pad/player global, pathfind
ThePaths, water level, streaming. Semua itu state game hidup yang tidak dapat
dibuat jujur dari buffer (bukti terkuat: triage r10 di
test_ped_vehicle_audio.cpp — rantai dtor CAutomobile crash di kedua sisi
sesudah seed dalam; jangan daftarkan dtor lagi tanpa live vehicle state).

## Klasifikasi per fungsi

Kode state: A=buffer kendaraan, F=frame arena, M=modelInfo arena+plant
ms_modelInfoPtrs, H=handling arena, X=matrix arena, C=colmodel/colData arena,
D=Damage/Door seed, W=wheel arrays, P=ped/driver arena, L=entity/list arena
lain, RW=clump/material/texture arena, V=fake vtable recording,
G=global reset/snapshot per sisi, R=rand reseed per sisi,
POOL=butuh state live (penghalang).

### CAutomobile

| Alamat | Fungsi | Kat | State | Alasan / batas |
|---|---|---|---|---|
| 0x3DF6C4 | `CAutomobile::HasCarStoppedBecauseOfLight() const` | P | A+G(ThePaths) | status!=1 gate + scan link; butuh snapshot/restore ThePaths + arena area/node/link per sisi, AutoPilot Old/New/VeryOld node |
| 0x66E500 | `CAutomobile::CAutomobile(int, unsigned char, unsigned char)` (C1/C2) | P | A+M+H+RW+G+R | ctor: CVehicle base, modelInfo/handling manager global, ChooseVehicleColour(rand), SetModelIndex virtual->FillFrameArray clump, AudioInitialise; lane pointer pHandling/audio dinormalisasi |
| 0x66ECD4 | `CAutomobile::~CAutomobile()` (D1/D2) | T | POOL | rantai dtor CVehicle/CPhysical: CWorld::Remove sector, audio Terminate, DeleteRwObject/upgrades; triage r10 test_ped_vehicle_audio crash kedua sisi zero-seed (CMonsterTruck/CTrailer) |
| 0x66ED3C | `CAutomobile::StopNitroEffect()` | P | A | fx null = no-op teruji; cabang Kill() virtual FxSystem_c belum ada fake vtable terverifikasi slotnya |
| 0x66ED78 | `CAutomobile::~CAutomobile()` | T | POOL | deleting dtor: operator delete pool, self bukan slot pool |
| 0x66EDE8 | `CAutomobile::SetModelIndex(unsigned int)` | P | A+M+RW | CVehicle::SetModelIndex (modelInfo/RwObject) + SetupModelNodes FillFrameArray clump |
| 0x66EE24 | `CAutomobile::SetupModelNodes()` | P | A+RW | memset node + FillFrameArray deref clump->frame unchecked; clump arena childless hanya menguji memset |
| 0x66EE5C | `CAutomobile::SetupSuspensionLines()` | P | A+M+C | modelInfo GetWheelPosn (clump frame), colData lines CMemoryMgr::Malloc (pointer beda, isi dibandingkan, leak per iterasi), appearance |
| 0x66F384 | `CAutomobile::HydraulicControl()` | P | A+P+G | gate status/hFlags teruji; jalur utama driver player/pad + special col model + audio |
| 0x66FF88 | `CAutomobile::UpdateMovingCollision(float)` | P | A+P+G | gate status/createdBy/model teruji; jalur utama pad player + special col/hydraulic data |
| 0x6707F4 | `CAutomobile::AddMovingCollisionSpeed(CVector&)` | B | A+X+F+G(timer) | field status/hydraulics/model + modelling node + matrix + ms_fTimeStep reset; return CVector HFA |
| 0x670A1C | `CAutomobile::GetMovingCollisionOffset()` | B | A | murni field hydraulics/model/node-null |
| 0x670AC0 | `CAutomobile::GetComponentWorldPosition(int, CVector&)` | B | A+F | node null (out untouched) + frame arena root=self, privateFlags bersih, ltm+0x30..0x38 |
| 0x670B10 | `CAutomobile::OpenDoor(CPed*, int, eDoors, float, bool)` | P | A+F+D | playSound=false,ped=nullptr,frame objectList kosong; cabang audio/AddSoundQuietEvent/FindPlayerVehicle dikecualikan |
| 0x670F14 | `CAutomobile::dmgDrawCarCollidingParticles(CVector const&, float, eWeaponType)` | T | POOL | hanya gate GetIsOnScreen yang isolable; jalur utama g_fx sparks/particle + colour table |
| 0x6711C0 | `CAutomobile::ProcessCarOnFireAndExplode(unsigned char)` | P | A+G(timer/frame)+R | subset health>=250/status5/drowning + timer plane/heli sebelum BlowUp/fx/event; createFx/explosion dikecualikan |
| 0x671888 | `CAutomobile::VehicleDamage(float, unsigned short, CEntity*, CVector*, CVector*, eWeaponType)` | T | POOL | hanya gate flag 0x56A; jalur utama pad/cheat/player/event/audio/damage chain live |
| 0x672838 | `CAutomobile::TellHeliToGoToCoors(float, float, float, float, float)` | B | A(0xC00)+X | AutoPilot+altitude 0xBE8/0xBF0 di luar sizeof (buffer 0xC00) + ZRot/GetATanOfXY deterministik |
| 0x6728EC | `CAutomobile::TellPlaneToGoToCoors(float, float, float, float, float)` | B | A(0xC00)+X | sama TellHeli + bEngineOn |
| 0x672964 | `CAutomobile::ProcessFlyingCarStuff()` | P | A+G(cheat56/timer) | gate status/cheat/timestep/speed; FlyingControl saat cheat on+bergerak dikecualikan |
| 0x6729EC | `CAutomobile::SetBumperDamage(ePanels, bool)` | P | A+F+M+D+R | dontSpawn=true status 0/1/2/3 + damageable mask + bouncing slot; spawn=true SpawnFlyingComponent dikecualikan |
| 0x672B74 | `CAutomobile::SpawnFlyingComponent(int, unsigned int)` | T | POOL | object pool, RpAtomicClone, CWorld::Add, collision, visibility callback |
| 0x6731C0 | `CAutomobile::SetPanelDamage(ePanels, bool)` | P | A+F+M+D+R | dontSpawn=true panel non-windscreen; audio windscreen status1 + CGlass shatter status3 dikecualikan |
| 0x6733BC | `CAutomobile::SetDoorDamage(eDoors, bool)` | P | A+F+M+H+D | dontSpawn=true, prevAngle=0 (hindari audio), status1/2/3/4+boot/lock; spawn dikecualikan |
| 0x6736BC | `CAutomobile::SetRandomDamage(bool)` | B | A+F+M+D+R | rand reseed + damageable mask structure+0x35C + visibility frame kosong |
| 0x673990 | `CAutomobile::SetTotalDamage(bool)` | B | A+F+M+D+R | sama SetRandomDamage, randomness dua nilai |
| 0x673BA8 | `CAutomobile::ProcessBuoyancy()` | T | POOL | mod_Buoyancy/water/surface + ped damage event + BlowUp; gate tidak bermakna |
| 0x67459C | `CAutomobile::ProcessControl()` | T | POOL | orkestrasi penuh: audio/AI/physics/collision/pad/world |
| 0x67638C | `CAutomobile::ProcessAutoBusDoors()` | P | A+F+D+G(timer) | timer+gettingInFlags+door missing subset; OpenDoor playSound=true membawa risiko audio entity zero-seed |
| 0x676588 | `CAutomobile::TankControl()` | T | POOL | weapon/explosion/LOS/pad; hanya gate model/status |
| 0x676D28 | `CAutomobile::TowTruckControl()` | P | A+P | gate status/driver-nonplayer; jalur pad GetCarGunUpDown + FindObjectsInRange dikecualikan |
| 0x676F80 | `CAutomobile::BoostJumpControl()` | P | A+P | gate driver; jalur FindPlayerPed global/pad jump + ApplyForce dikecualikan |
| 0x677034 | `CAutomobile::NitrousControl(signed char)` | P | A+G(timer) | status>7 (pDriver tak dideref) boost>=1/<0 + fx null; ekor tyreTemp->DoNitroEffect/pad dikecualikan |
| 0x677260 | `CAutomobile::ProcessCarWheelPair(int, int, float, CVector*, CVector*, float, float, float, bool)` | P | A+X+H+C+G(timer) | transmission di pHandling+0x2C, contact speed/point array, ProcessWheel; subset drive/brake, belum fixture utuh |
| 0x677C58 | `CAutomobile::ProcessHarvester()` | T | POOL | ped/object pool, streaming, audio, localisation; hanya gate status |
| 0x678274 | `CAutomobile::ProcessAI(unsigned int&)` | T | POOL | CarAI/CarCtrl/player/pad/LOS/recording live |
| 0x679188 | `CAutomobile::ScanForCrimes()` | P | A+X+G(Players) | Players plant null/player-vehicle arena: gate alarm/status/jarak; SetWantedLevelNoDrop pada ped arena perlu snapshot |
| 0x679294 | `CAutomobile::RcbanditCheckHitWheels() const` | P | A+X+G(world sector/scan) | sector kosong snapshot/restore + scan code; isi sector live dikecualikan |
| 0x679404 | `CAutomobile::DoSoftGroundResistance(unsigned int&)` | B | A+X+W+G(timer/weather) | surface adhesion table read-only identik + ApplyMoveForce field math + extraFlags out |
| 0x679700 | `CAutomobile::PlayHornIfNecessary()` | B | A+V | fake vtable PlayCarHorn recording; flag AutoPilot+0x4B & status!=1 menghindari ThePaths |
| 0x67974C | `CAutomobile::ProcessControlCollisionCheck(bool)` | T | POOL | CPhysical CheckCollision world sector/collision live di kedua cabang |
| 0x67984C | `CAutomobile::Teleport(CVector, unsigned char)` | T | POOL | CWorld::Remove/Add sector list live (akar crash r10); matrix/speed/reset saja tidak cukup |
| 0x679928 | `CAutomobile::ProcessSwingingDoor(int, eDoors)` | P | A+F+X+D+G(timer)+R | status1 door Process + frame matrix; bonnet spawn/audio slam dikecualikan (angVel kecil, speed rendah) |
| 0x679D18 | `CAutomobile::RemoveBonnetInPedCollision()` | P | A+D | gate node/status/angle; jalur SpawnFlyingComponent+audio dikecualikan |
| 0x679E00 | `CAutomobile::UpdateWheelMatrix(int, int)` | P | A+F+D+W+G(frame) | matrix roda murni; ekor particle dikecualikan via ratio>=1 atau frame ganjil |
| 0x67A600 | `CAutomobile::PreRender()` | T | POOL | CVehicle::PreRender, particle, lights, shadow, swinging door render |
| 0x67C21C | `CAutomobile::Render()` | T | POOL | RW render state + atomic render callback live |
| 0x67C5A4 | `CAutomobile::CustomCarPlate_BeforeRenderingStart(CVehicleModelInfo*)` | B | A+RW+G(pOldMatTexture) | material/texture arena refcount+0x64, global reset/banding per sisi, RpMaterialSetTexture |
| 0x67C5D4 | `CAutomobile::CustomCarPlate_AfterRenderingStop(CVehicleModelInfo*)` | P | A+RW+G(pOldMatTexture) | seed refcount texture >1 agar RwTextureDestroy tidak free arena; cabang destroy-nyata dikecualikan |
| 0x67C60C | `CAutomobile::ProcessEntityCollision(CEntity*, CColPoint*)` | P | A+X+C+L | dua colmodel arena + ProcessColModels; collision record/wheel ratio subset, fixture col belum terbukti |
| 0x67CCFC | `CAutomobile::ProcessControlInputs(unsigned char)` | P | A+P+G(pad/timer) | pDriver=null + pad global seed snapshot; task manager driver dikecualikan |
| 0x67D2D8 | `CAutomobile::DebugCode()` | P | A+M+G(Players/handling) | plant Players playerVehicle=this/bukan; baca mod_HandlingManager global per sisi (isi harus identik/reset) |
| 0x67D3AC | `CAutomobile::BlowUpCar(CEntity*, unsigned char)` | T | POOL | explosion/fx/event/passenger/object spawn |
| 0x67D804 | `CAutomobile::BlowUpCarCutSceneNoExtras(bool, bool, bool, bool)` | T | POOL | sama BlowUpCar impl |
| 0x67DB78 | `CAutomobile::SetUpWheelColModel(CColModel*)` | B | A+F+M+C | model gate + box/sphere copy + sphere array colData arena + modelling node roda |
| 0x67DD98 | `CAutomobile::BurstTyre(unsigned char, bool)` | P | A+X+D+R+G(stats) | gate model/flag/wheel; IncrementStat/audio/SwitchVehicleToRealPhysics dikecualikan atau snapshot, physicalEffect math subset |
| 0x67DF0C | `CAutomobile::Fix()` | P | A+F+H+RW+D | clump arena atomicList kosong (nullptr crash RpClumpForAllAtomics) + frame matrix + bouncing reset |
| 0x67E04C | `CAutomobile::FixTyre(eWheels)` | B | A+D | murni Damage wheel status |
| 0x67E058 | `CAutomobile::FixDoor(int, eDoors)` | B | A+F+H+D | handling mFlags, Door Open(0), visibility frame kosong, FixNodeMatrix |
| 0x67E10C | `CAutomobile::PopDoor(int, eDoors, bool)` | P | A+F+D | spawn=false; spawn=true flying component/audio dikecualikan |
| 0x67E1EC | `CAutomobile::FixPanel(int, ePanels)` | B | A+F+D | panel status + bouncing reset + visibility/frame matrix |
| 0x67E2B0 | `CAutomobile::PopPanel(int, ePanels, bool)` | P | A+F+D | spawn=false; spawn=true dikecualikan |
| 0x67E368 | `CAutomobile::SetupDamageAfterLoad()` | P | A+F+M+H+D+R | status 0/1/2 subset via Set*Bumper/Door/PanelDamage dontSpawn=false; status3 spawn dikecualikan |
| 0x67E47C | `CAutomobile::SetAllTaxiLights(bool)` | B | G(m_sAllTaxiLights) | static per library: resolve, reset, banding lane global |
| 0x67E490 | `CAutomobile::PlayCarHorn()` | P | A+R | pDriver=null subset alarm/horn/noHorn/rand timer; cabang pDriver->Say speech dikecualikan |
| 0x67E578 | `CAutomobile::RcbanditCheck1CarWheels(CPtrList&) const` | P | A+X+M+C+L+G(scan) | list kendaraan arena + modelInfo col/wheelPosn(clump) + TestSphereBox; fixture list belum terbukti |
| 0x67EEC8 | `CAutomobile::SetBusDoorTimer(unsigned int, unsigned char)` | B | A+G(timer) | clamp 1000 + m_snTimeInMilliseconds reset per sisi |
| 0x67EEFC | `CAutomobile::BlowUpCarsInPath()` | P | A+L | gate speed/tank flag + collision list kosong; BlowUp kendaraan lain/crime dikecualikan |
| 0x67EFE8 | `CAutomobile::DoNitroEffect(float)` | P | A+M+X | fx null + modelling null (tak create) + water flag mati; CreateFxSystem/SetConstTime/Play/Stop dikecualikan |
| 0x67F230 | `CAutomobile::GetTowHitchPos(CVector&, bool, CVehicle*)` | B | A+X+M+C | checkModel dua nilai + col box max.y + matrix |
| 0x67F2A8 | `CAutomobile::GetTowBarPos(CVector&, bool, CVehicle*)` | B | A+X+F+M+C+L | model 531/525/514..608 branch + node20 LTM + fallback hitch; attachTo arena |
| 0x67F474 | `CAutomobile::SetTowLink(CVehicle*, bool)` | P | A+X+L | tractor arena, reference list kosong, moving list global; placeOnRoadProperly=true/UpdateTrailerLink belum fixture |
| 0x67F698 | `CAutomobile::PlaceOnRoadProperly()` | T | POOL | CWorld::ProcessVerticalLine live world + col lines |
| 0x67FAD8 | `CAutomobile::BreakTowLink()` | B | A+L+P | towing arena pReferences kosong (CleanUpOldReference no-op) + status/driver/health branch |
| 0x67FBA0 | `CAutomobile::PopBoot()` | B | A+F+D | status 0/2 + frame modelling rotate axis 0..2; status lain gate |
| 0x67FC6C | `CAutomobile::PopBootUsingPhysics()` | B | A+D | murni status boot + angVel |
| 0x67FCCC | `CAutomobile::CloseBoot()` | B | A+F+D | frame wajib ada (tanpa null check) + modelling rotate |
| 0x67FD80 | `CAutomobile::CloseAllDoors()` | P | A+F+M+D | numDoors branch + OpenDoor playSound=true risiko audio; door missing subset aman |
| 0x67FEB8 | `CAutomobile::DoHoverSuspensionRatios()` | P | A+X+C+W | gate zz/flag + col lines; GetWaterLevel data air live dikecualikan (cabang tanpa air saja) |
| 0x680050 | `CAutomobile::DoBurstAndSoftGroundRatios()` | B | A+X+M+W+D+R+G(timer/weather) | wheel ratio math + surface table + modelInfo wheelScale |
| 0x68036C | `CAutomobile::ProcessSuspension()` | P | A+X+M+C+W+G(cheat) | spring/damping ApplyForce field math subset ratio kontak; colmodel/modelInfo/cheat fixture belum utuh |
| 0x680CE8 | `CAutomobile::FindWheelWidth(bool)` | B | A+M | modelInfo wheelScale/Rear + hFlagsLocal bit + model 571 |
| 0x680DB0 | `CAutomobile::DoHeliDustEffect(float, float)` | P | A+X+G(camera/frame) | gate jarak kamera/vehicleType; fx dust + ProcessVerticalLine + event dikecualikan |

### CBmx

| Alamat | Fungsi | Kat | State | Alasan / batas |
|---|---|---|---|---|
| 0x68A7D8 | `CBmx::CBmx(int, unsigned char)` (C1/C2) | P | A+M+RW+G(anim) | CBike base ctor + ms_modelInfoPtrs + ms_aAnimBlocks + bike node frame unchecked |
| 0x68A934 | `CBmx::~CBmx()` (D1/D2) | T | POOL | AudioTerminate + rantai ~CBike/CVehicle sama akar r10 |
| 0x68A96C | `CBmx::~CBmx()` | T | POOL | deleting dtor pool |
| 0x68A9AC | `CBmx::ProcessControl()` | P | A+P+G(timer) | CBike::ProcessControl jalan duluan penuh; subset postponed/no-driver saja, anim assoc driver dikecualikan |
| 0x68AB64 | `CBmx::ProcessAI(unsigned int&)` | T | POOL | CarAI/pad/stats/transmission/player live |
| 0x68B684 | `CBmx::ProcessBunnyHop()` | P | A+P+G(timer) | no-driver assoc blend subset; pad/BlendAnimation/help widget dikecualikan |
| 0x68B948 | `CBmx::ProcessDrivingAnims(CPed*, unsigned char)` | P | A+P+G(timer) | ped arena tanpa assoc subset; BlendAnimation/ProcessRiderAnims live dikecualikan |
| 0x68C0DC | `CBmx::LaunchBunnyHopCB(CAnimBlendAssociation*, void*)` | B | A+X+W+G(stats/cheat) | wheel counts gate + ApplyMove/TurnForce field math + global reset; data=CBmx buffer |
| 0x68C200 | `CBmx::GetFrameOffset(float&, float&)` | B | A+W | murni suspension height/orig/mid frac/dist, atan2; distY=0 edge disertakan |
| 0x68C254 | `CBmx::PreRender()` | T | POOL | CVehicle::PreRender, shadow, particle, lean matrix render |

### CDamageManager

| Alamat | Fungsi | Kat | State | Alasan / batas |
|---|---|---|---|---|
| 0x690AB4 | `CDamageManager::ProgressDoorDamage(unsigned char, CAutomobile*)` | B | D+A(door array)+R | status 0..4+default, CDoor::Open pada Door[door] 0x770, rand status3 |
| 0x690C50 | `CDamageManager::ApplyDamage(CAutomobile*, tComponent, float, float)` | B | D+A+F-null+R | flags 0xA84 bit4, component group, impulse threshold; Set*Damage early-return frame null sehingga progress Damage terbanding penuh |

### CDoor

| Alamat | Fungsi | Kat | State | Alasan / batas |
|---|---|---|---|---|
| 0x6910FC | `CDoor::Process(CVehicle*, CVector&, CVector&, CVector&)` | B | D+L(vehicle)+X+G(timer/camera) | GetSpeed field math, matrix, dirn/axis/state; TheCamera+0x43 + DOOR_SPEED_MAX_CAPPED reset/snapshot |
| 0x691578 | `CDoor::ProcessImpact(CVehicle*, CVector&, CVector&, CVector&)` | B | D+L(vehicle)+X+R | dirn 0..5 saja (dirn>5 axis uninit stack di orig, deviasi source); rand threshold reseed |

## Rencana adapter (urutan integrasi yang disarankan)

Draft kode kategori B ada di `02-automobile.cpp` (belum dikompilasi/diintegrasikan;
helper lokal meniru test_entity.cpp, bukan file bersama). Kasus yang diusulkan:

1. `automobile_pure_fields` — GetMovingCollisionOffset, FixTyre,
   PopBootUsingPhysics, SetAllTaxiLights, SetBusDoorTimer,
   TellHeliToGoToCoors, TellPlaneToGoToCoors.
2. `automobile_damage_visibility` — SetRandomDamage, SetTotalDamage, FixDoor,
   FixPanel, PopBoot, CloseBoot (frame arena kosong).
3. `automobile_geometry` — AddMovingCollisionSpeed (return CVector HFA),
   GetComponentWorldPosition, FindWheelWidth, GetTowHitchPos, GetTowBarPos,
   SetUpWheelColModel, BreakTowLink.
4. `automobile_ratios` — DoSoftGroundResistance, DoBurstAndSoftGroundRatios,
   PlayHornIfNecessary (fake vtable), CustomCarPlate_BeforeRenderingStart.
5. `damage_door` — CDamageManager::ProgressDoorDamage, ApplyDamage,
   CDoor::Process, CDoor::ProcessImpact.
6. `bmx_pure` — CBmx::GetFrameOffset, LaunchBunnyHopCB.

Kategori P hanya diintegrasikan sesudah fixture pendukungnya terbukti di
kasus B (frame/modelInfo/global reset), dengan catatan cakupan di header file
test dan pemecahan per 1–6 entri seperti triage wave12 agar satu crash hanya
memblokir dirinya. Prioritas P termurah: StopNitroEffect (fx null),
PopDoor/PopPanel (spawn=false), OpenDoor (playSound=false),
SetBumper/Panel/DoorDamage (dontSpawn=true), NitrousControl (boost!=0),
PlayCarHorn (driver null), UpdateWheelMatrix (tanpa particle),
CustomCarPlate_AfterRenderingStop (refcount>1), ProcessFlyingCarStuff (gate),
TowTruck/BoostJump (gate driver), RemoveBonnetInPedCollision (gate).

Yang sengaja tidak diusulkan: semua kategori T, D0 deleting dtor, dan
registrasi gate-saja untuk fungsi orkestrasi (ProcessControl/ProcessAI/
VehicleDamage/PreRender/Render/BlowUpCar/SpawnFlyingComponent/Teleport/
PlaceOnRoadProperly/TankControl/ProcessHarvester/ProcessBuoyancy/
dmgDrawCarCollidingParticles/ProcessControlCollisionCheck, CBmx
ProcessAI/PreRender, dtor D1/D2 kedua kelas).
