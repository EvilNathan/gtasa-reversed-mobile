# 08-aircraft-boat — proposal adapter A/B (PED+VEHICLE)

Kelompok: `CPlane`, `CHeli`, `CBoat`, `cBuoyancy`,
`WaterCreatureManager_c`, `WaterCreature_c`, `CPlaneTrails`
(subsystem=Vehicle, status!=verified di `ledger/functions-arm64.csv`).

**Total 91 fungsi, semua status `reversed`** (TERAMATI dari ledger):
CPlane 25, CHeli 24, CBoat 23, cBuoyancy 9, WaterCreatureManager_c 6,
WaterCreature_c 3, CPlaneTrails 1. C1/C2 dan D1/D2 berbagi badan;
D0 adalah deleting-dtor terpisah di tiap kelas kendaraan.

Draft adapter pendamping: `08-aircraft-boat.cpp` di direktori ini
(29 dari 38 fungsi "bisa" yang belum punya adapter khusus; sisanya
sudah dicoba generik oleh wave14, lihat §3). Draft lolos
`g++ -std=c++17 -fsyntax-only -Wall -Wextra` di host dan 29 nama
mangled-nya terverifikasi ada di ledger, tapi **belum** dibangun
ke APK/dijalankan di perangkat (BELUM TERBUKTI) — ini proposal,
bukan bukti verified. Nama global data turunan Itanium di draft
wajib diverifikasi dengan nm sebelum integrasi.

## 1. Ringkasan klasifikasi

| Kategori | Jumlah | Arti |
|---|---:|---|
| bisa-A/B | 38 | Adapter langsung layak: jalur utama + edge terjangkau dengan fixture entity/global di §2; boleh masuk daftar `DT_TEST` untuk kredit verified bila lulus di perangkat |
| parsial | 50 | Hanya subset jalur aman/bermakna yang bisa di-A/B (gate tertutup, model tertentu, tanpa render/fx/audio/spawn dunia). Adapter tetap berguna untuk triase, tapi **jangan dikreditkan verified** tanpa perluasan fixture + keputusan koordinator |
| tidak-bisa | 3 | Tidak ada A/B terisolasi yang bermakna/aman; tetap `reversed`, alasan dicatat |
| **Total** | **91** | |

Per kelas:

| Kelas | bisa | parsial | tidak | total |
|---|---:|---:|---:|---:|
| CBoat | 12 | 10 | 1 (D0) | 23 |
| CHeli | 5 | 18 | 1 (D0) | 24 |
| CPlane | 10 | 14 | 1 (D0) | 25 |
| cBuoyancy | 8 | 1 | 0 | 9 |
| WaterCreature_c | 0 | 3 | 0 | 3 |
| WaterCreatureManager_c | 3 | 3 | 0 | 6 |
| CPlaneTrails | 0 | 1 | 0 | 1 |

Pola umumnya jelas: fungsi murni/statik/wake/gear/buoyancy hampir
semua bisa; yang parsial adalah ctor/dtor rantai base, `Process*`,
`PreRender`/`Render`, `BlowUpCar`, dan spawn/generation — semuanya
menabrak state dunia hidup (pool, sektor, streaming, fx, audio, GL)
yang di fixture kosong hanya menjalankan gate-nya.

## 2. Kebutuhan entity state (fixture bersama)

Prinsip dari adapter yang sudah ada (`test_entity.cpp`,
`test_ped_vehicle_audio.cpp`, `test_wave14.cpp`): buffer ABI mentah
(tanpa include header source), seed identik kedua sisi, global
di-seed **terpisah** per sisi lewat `c.orig<T*>(mangled)` /
`c.rev<T*>(mangled)` (rev = `rev_<mangled>` di libdtrev), snapshot
sebelum + restore sesudah, `srand(seed)` sebelum tiap sisi (rand
libc bersama), banding return + buffer + arena dengan normalisasi
lane pointer (vtable/pool-slot/offset buffer). Fork-per-case sudah
dari runner.

### 2.1 Self kendaraan (CBoat 0x9E0 / CHeli 0xC60 / CPlane 0xC68)

Satu slot pool kendaraan stride 0xC68 per sisi (seperti wave14),
di-seed per kelas. Lane yang benar-benar dibaca kelompok ini:

- Kepala entity/physical: vptr kelas asli (per sisi), `m_pMat`
  0x18 → matriks identitas+posisi (0x50, tx/ty/tz di +0x30),
  `m_pRwObject` 0x20 → clump palsu (atau null untuk gate),
  modelIndex i16 0x32, byte tipe/status 0x5A (tipe 2 = vehicle;
  status di bit atas — `GetStatus()` dan cek `At<uint8>(this,0x5A)`
  membaca byte mentah ini, jadi seed keduanya konsisten),
  moveSpeed 0x68, turnSpeed 0x74, move/turn friction 0x80/0x8C,
  mass 0xB0, turnMass 0xB4, airResistance 0xBC, elasticity 0xC0,
  buoyancyConstant 0xC4, COM 0xC8, damageEntity 0x128,
  damageImpulseMagnitude/normal/pos ±0x124..0x144.
- CVehicle: audio entity tertanam 0x198 (vtable generik),
  pHandling 0x4A8, pFlyingHandling 0x4B0, hFlagsLocal 0x4B8,
  AutoPilot 0x4C0 (Mission, pTargetEntity, CruiseSpeed),
  vehicleFlags 0x568 (bCanBeDamaged, bEngineOn, bIsDrowning,
  bIsRCVehicle, bTakeLessDamage, bLightsOn...), pDriver 0x5A0,
  pPassengers 0x5A8, steerAngle 0x600, gas/brake pedal,
  VehicleCreatedBy 0x610, health 0x634, DelayedExplosion 0x666,
  fxSysEngFire/Overheat 0x708.., fSteer 0x730,
  **m_baseVehicleType 0x734 / m_vehicleType 0x738** (boat=5,
  heli=3, plane=4 — wave14 salah seed boat=2, lihat §3),
  DontUseSmallerRemovalRange, OverrideLights, BombOnBoard.
- CAutomobile (heli/plane): Damage 0x758 (wheel/door/comp status),
  Door[6] 0x770, m_aCarNodes[25] 0x800 → frame palsu **berbeda per
  node** (wave14 menunjuk satu frame yang sama untuk semua node;
  `GetComponentWorldPosition`/PreRender butuh LTM per node),
  BouncingPanels 0x8C8, ChassisDoor 0x928, wheelColPoints 0x940,
  wheelRatios 0x9F0, wheelPitchAngles 0xA44,
  wheelAngularVelocity 0xA64 (rotor heli = [1]), suspension
  hydraulics 0xA88, suspensionLength 0xA94, lineLength 0xAA4,
  wheelSuspensionHeights, oldMove/TurnSpeed 0xAD0, PropRotate
  0xB8C, nNoOfContactWheels 0xB94.
- CBoat tail: m_fScan 0x758, m_fEngineSpeed 0x75C,
  m_fPropellerAngle 0x760, boatFlags 0x764, m_aBoatNodes[12]
  0x768, BoatDoor 0x7C8, pBoatHandling 0x7E0, fLockedHeading
  0x7E8, m_nNextTalkTimer 0x7EC, m_BlowUpTimer 0x7F4,
  pEntityThatSetUsOnFire 0x7F8, old speeds 0x800/0x80C,
  m_fxSysProp[2] 0x818 (**null** untuk jalur aman; wave14 mengisi
  [0] dengan buffer aux), m_fxBuoyancyForce 0x828, nCurrentField
  0x834, nPadNum 0x835, fPrevVolume 0x838, m_nNumWakeCoords
  0x83C, m_vecWakeCoords[32] 0x840 (**stride CVector2D = 8**,
  wave14 salah stride 0xC), m_fWakePtCounters[32] 0x940,
  m_fWakeBoatSpeed[32] u8 0x9C0.
- CHeli tail: heliFlags 0xBC8, yaw/pitch/roll/throttle control
  0xBCC..0xBD8, engineSpeed 0xBDC, rotor angles 0xBE0/0xBE4,
  flight heights 0xBE8..0xBF0, flightDirection 0xBF4,
  m_nSwatOnBoard 0xBF9, m_SwatRopeActive[4] 0xBFA,
  search-light history 0xC00..0xC30, m_SearchLightXYZ 0xC34,
  m_LightBrightness 0xC40, m_nNextTalkTimer 0xC48,
  m_GunflashFxPtrs 0xC50 (**null**; wave14 mengisi buffer aux —
  dtor mengiterasi `GetPlaneNumGuns()` elemen array itu),
  m_bSearchLightOn 0xC59, m_crashAndBurnTurnSpeed 0xC5C.
- CPlane tail: controls 0xBC8.., scriptThrottle 0xBD8,
  stallCounter 0xBE0, takeOff/flight direction, onGroundTimer
  0xC00, engineSpeed 0xC04, propellerAngle, LGearAngle 0xC0C,
  damageWaveCounter 0xC10, gunflashFxPtrs 0xC18 (null),
  fireMissilePressedTime 0xC24, lastMissileTarget 0xC28,
  fxSysNozzle[4] 0xC38 (null semua), fxSysFire 0xC58 (null),
  fireTime 0xC60, fxActive 0xC64.

### 2.2 Arena pendukung

- **Handling**: tHandlingData (fMass, fTurnMass, CentreOfMass,
  fBuoyancyConstant, fDragCoeff, fSteeringLock, fCollisionDamage-
  Multiplier, fSuspensionDamping +0xB0, mFlags, hFlags),
  tFlyingHandlingData (fGearUpResMult, fGearDownLiftMult,
  fAttackLiftMult, stabilise +0x1C/+0x24), tBoatHandlingData.
  Pointer pHandling hasil ctor menunjuk ke dalam
  `mod_HandlingManager` global per sisi — isi handling dari ctor
  tidak bisa dibandingkan langsung, hanya lane scalar hasil salin.
- **Model info**: `CModelInfo::ms_modelInfoPtrs[]` per sisi →
  entri palsu (handlingId byte +0x7A, m_pColModel +0x30,
  m_pStructure +0x90 dengan m_positions, wheel posn, colours).
  Satu entri bersama untuk semua model cukup untuk gate, tapi
  ctor per-model (484/425/513/519/520/539...) butuh modelIndex
  argumen = model asli, bukan 0..2 generik.
- **ColModel**: box min +0x0 / max +0xC; `GetColModel()` untuk
  vehicle membaca byte special 0x5EF (seed 0xFF = tidak spesial)
  lalu `ms_modelInfoPtrs[model]->m_pColModel`.
- **Pad**: `Pads[]` global per sisi (NewState/OldState,
  analogue, DisablePlayerControls +0x110); getter
  GetBrake/GetAccelerate/GetSteering*/GetTurret*/GetHorn membaca
  field pad + mode steering. `CHID::GetInputType()` dan
  `CHID::IsPressed(mapping,&value)` membaca state HID global —
  belum ada fixture-nya; jalur HID (inputType==2) heli/plane
  karena itu parsial.
- **Player**: `CWorld::Players[PlayerInFocus]` (pPed/pVehicle),
  ped pemain palsu (m_pPlayerData +0x540 → wanted level +0x2C,
  m_waterCoverPerc, pedType +0x720, intelligence +0x538).
  `FindPlayerPed/Vehicle/Coors/Entity/Wanted` membaca global ini
  per sisi.
- **Pool**: vehicle pool stride 0xC68 (objects +0x0, flags +0x8,
  size +0x10; flag negatif = kosong) untuk FillBoatList /
  CountPlanesAndHelis / SwitchAmbientPlanes / generation;
  ped/object/ptr-node pool untuk spawn path (parsial).
- **Timer/clock/weather**: `CTimer::m_snTimeInMilliseconds`,
  `ms_fTimeStep`, `m_snPreviousTimeInMilliseconds`,
  `m_FrameCounter`; `CClock::ms_nGameClockHours`;
  `CWeather::{Wavyness,OldWeatherType,NewWeatherType,WeatherRegion}`;
  cheat array `CCheat::m_aCheatsActive[0x22/0x2A]`.
- **Kamera**: `TheCamera` per sisi (m_pMat +0x18 atau translate
  +0x8, forward +0x980) untuk FillBoatList, zona plane,
  searchlight, water creature.
- **Air (buoyancy/water creature)**: dua cara, keduanya di draft:
  (a) posisi di luar world-bounds (|x| atau |y| > 3000) →
  `GetWaterLevelNoWaves` mengembalikan level 0 + bigWaves 1
  tanpa tabel apa pun; (b) satu quad air palsu:
  `CWaterLevel::m_aVertices[0..3]`, `m_aQuads[0]`,
  `m_QuadsAndTrianglesInEachBlock[6][6] = (1<<14)|0`, plus
  `m_nWaterTimeOffset` = timer (dt=0) dan `CWeather::Wavyness`
  di-seed sama. Cara (b) memberi level miring/bergelombang dan
  normal; cara (a) cukup untuk jalur datar.
- **Global kelas**: statik CBoat (apFrameWakeGeneratingBoats,
  MAX_WAKE_LENGTH 50, MIN_WAKE_INTERVAL 2, WAKE_LIFETIME 150),
  CHeli (pHelis[2], HeliSearchLights[4] 0x130,
  NumberOfSearchLights, TestForNewRandomHelisTimer,
  bPoliceHelisAllowed), CPlane (GenPlane_*, PLANE_*_PROP_SPEED,
  HARRIER_*), fShapeLength/fShapeTime/fRangeMult/fTimeMult
  (wake), fVolMultiplier + tabel distribusi boat, TempVertexBuffer
  + TempBuffer*Stored (searchlight), g_fx/g_fxMan (fx — gate
  saja), AudioEngine (gate saja), MobileSettings::settings
  (settings[0].value +0x10 untuk PlaneTrails; sensitivitas
  +0x4E8/+0x510 untuk input), CStreaming::ms_aInfoForModel
  (stride 0x14, status +0x10; model 283/488/497/model GenPlane),
  CWorld::ms_nCurrentScanCode, g_waterCreatureMan +
  ms_waterCreatureInfos[7] (pModelIndex menunjuk MI_* per sisi),
  CObject::nNoTempObjects, CPlaneTrails::aArray[3] (0x300).
- **TU statics tak bernama** (tidak bisa di-seed/dibaca langsung
  dari adapter; orig tidak di dynsym): nWakeSkipCounters[4] +
  nWakeSkipCounterVertex[4] (boat wake), KeepWaterOutVertices/
  Indices (boat Render), fThisVolume/fFraction/fRemainingSlice/
  AverageOfWaterLevel (SimpleSum — ditulis ulang tiap panggilan
  kontributor, jadi urutan panggilan deterministik cukup),
  nKeyboardSuspensionDirection (plane input HID). Untuk wake:
  protokol reset-dulu (`IsVertexAffectedByWake(...,reset=true)`)
  membuat state deterministik; `CheckForSkippingCalculations`
  hanya teramati lewat probe IsVertex berikutnya → parsial.

### 2.3 Yang sengaja tidak di-fixture-kan

RenderWare device/GL (RwIm3D*, CEntity::Render clump asli),
FxManager dengan definisi fx ter-load (CreateFxSystem
"boat_prop"/"jetthrust"/"fire_med"), audio device
(CAEVehicleAudioEntity Initialise/Service/Terminate nyata,
ReportWaterSplash), streaming model asli, sektor dunia terisi
(LOS/ground-Z nyata), dan alokasi pool yang membebaskan slot
fixture (D0). Fungsi yang jalur utamanya lewat sini = parsial/
tidak-bisa di tabel §4, dengan gate aman yang tetap bisa diuji
disebut eksplisit.

## 3. Hubungan dengan wave14 yang sudah ada

TERAMATI: `device-test/native/tests/test_wave14.cpp` (untracked,
belum dijalankan di perangkat; ledger masih `reversed` untuk semua
91) sudah mendaftarkan **69 dari 91** fungsi kelompok ini — semua
CBoat/CHeli/CPlane kecuali 3 D0 — dalam fixture pool kendaraan
generik. Yang belum ada adapter-nya sama sekali: cBuoyancy (9),
WaterCreature_c (3), WaterCreatureManager_c (6), CPlaneTrails (1).

Proposal ini karena itu bukan adapter duplikat, melainkan:
(a) audit celah fixture wave14 untuk 69 itu, (b) adapter khusus
untuk 22 sisanya + fungsi murni yang seeding generiknya lemah.

Celah wave14 yang relevan untuk kelompok ini (dari membaca
seeding-nya, BELUM TERBUKTI di perangkat):

1. `kBaseType[CBoat]=2`, padahal ctor/FillBoatList memakai
   baseVehicleType **5** — FillBoatList tidak akan pernah
   menemukan boat di fixture itu; AddWakePoint cap-branch juga
   bergeser.
2. Wake coords di-seed stride 0xC (CVector) padahal
   m_vecWakeCoords adalah CVector2D[32] stride 8; m_fWakeBoatSpeed
   di-seed sebagai float padahal u8[32]; m_nNumWakeCoords ditulis
   sebagai int (u16 di 0x83C, dua byte berikutnya ikut tertimpa).
3. m_fxSysProp[0], m_GunflashFxPtrs (heli+plane), m_fxSysNozzle[0],
   m_fxSysFire diisi pointer buffer aux generik — dtor/PreRender
   akan memanggil Kill()/DestroyFxSystem/delete[] atas buffer itu.
   Jalur aman butuh null; jalur non-null butuh FxSystem palsu
   dengan vtable Kill yang mencatat panggilan.
4. Semua m_aCarNodes/m_aBoatNodes menunjuk frame aux yang sama —
   GetComponentWorldPosition tidak bisa membedakan komponen,
   PreRender menulis rotasi node yang sama berulang kali.
5. Model index self selalu 400 dan argumen ctor kecil generik —
   cabang per-model (boat 430/446/452/453/454/460/472/473/484/595,
   heli 417/425/447/465/488/497/501, plane 464/476/512/513/519/
   520/539/553/577/592) hampir tidak terjangkau; Render boat
   misalnya selalu jatuh ke quad-default.
6. Global yang dibaca kelompok ini tapi tidak di-reset wave14:
   fShape*/fRangeMult/fTimeMult, mod_HandlingManager,
   CStreaming::ms_aInfoForModel, CCheat::m_aCheatsActive,
   MobileSettings::settings, CWeather::*, CClock, TempVertexBuffer,
   gVehicleDistanceFromCamera, gpWaterTex, CWorld::ms_nCurrentScanCode.
   Global yang hanya ada di orig (undefined di rev, terikat ke
   libGTASA) dipakai bersama kedua sisi — mutasi sisi orig terlihat
   sisi rev dan tercatat sebagai fail triase, bukan bukti bug.
7. Entri render/process-control/generation ditaruh terakhir
   (keputusan wave14 sendiri) karena risiko crash GL/world —
   konsisten dengan klasifikasi parsial di sini.

Rekomendasi integrasi: jalankan wave14 apa adanya dulu untuk
baseline, lalu perbaiki seeding 1–6 di atas untuk entri kelompok
ini, dan tambahkan adapter khusus draft .cpp untuk buoyancy +
water-creature manager + statik murni. Entri parsial yang lulus
di wave14 **tidak otomatis** layak verified — koordinator perlu
memutuskan apakah cakupan gate-nya cukup (lihat catatan per
fungsi).

## 4. Klasifikasi per fungsi

Keterangan state singkat; detail fixture di §2. "Gate" = jalur
early-return/tertutup yang aman diuji walau jalur penuh parsial.

### 4.1 CBoat (23) — source/game/Vehicles/Boat.cpp, size 0x9E0

| Fungsi | Kat | Alasan / state |
|---|---|---|
| CBoat::CBoat(int,u8) C1 0x68CC18 | parsial | Rantai CVehicle ctor + modelInfo[model].handlingId + mod_HandlingManager + ChooseVehicleColour + SetModelIndex/SetupModelNodes + AudioInitialise. Scalar hasil salin bisa dibandingkan; pointer handling ke global per sisi + audio nyata tidak. Butuh argumen model boat asli (484 vs lain) |
| CBoat::CBoat(int,u8) C2 0x68CC18 | parsial | Badan sama dengan C1 |
| CBoat::~CBoat() D1 0x68CE60 | parsial | Kill fxSysEngFire/fxSysProp + AudioTerminate + ~CVehicle (pool/world/RwObject). Aman dengan fx null + audio vtable generik; Kill/Destroy nyata tidak terverifikasi |
| CBoat::~CBoat() D2 0x68CE60 | parsial | Badan sama dengan D1 |
| CBoat::~CBoat() D0 0x68CEC8 | tidak | D1 + operator delete membebaskan slot pool fixture; mengukur fixture, bukan kelas (pengecualian wave11–14) |
| SetModelIndex(u32) 0x68CF38 | bisa | CVehicle::SetModelIndex + SetupModelNodes; clump kosong/frame bernama, model boat + non-boat |
| SetupModelNodes() 0x68CF74 | bisa | Memset m_aBoatNodes + FillFrameArray(clump); frame palsu bernama membuktikan pemetaan node |
| GetComponentWorldPosition(int,CVector&) 0x68CFAC | bisa | RwFrameGetLTM(node[comp]) → translasi LTM; frame berbeda per node, comp 0..11 (tanpa bounds-check, jangan keluar) |
| PreRender() 0x68CFEC | parsial | CVehicle::PreRender + rotasi node/propeller + alpha + BoatDoor 484 + scan 430/453/454 + fx prop CreateFxSystem/Play + DoBoatSplashes. Aman: model lain, fxSysProp null+node null atau non-null+tidak-di-air (Stop) |
| Render() 0x68D54C | parsial | DontUseSmallerRemovalRange + CVehicle::Render + quad KeepWaterOut via RwIm3D (GL). Aman: model 460 (return), model tanpa quad, cheat 0x22 aktif. Quad per-model tidak bisa tanpa RW device; TU statics tak teramati |
| ProcessControlInputs(u8) 0x68DAC0 | bisa | Pad fixture (brake/accelerate/steering) + ms_fTimeStep + pHandling.fSteeringLock; player 0..1 (GetPad tak di-clamp walau nPadNum di-clamp), matriks brake/gas/steer incl. quirk fSteer dobel |
| DebugCode() 0x68DC38 | bisa | FindPlayerVehicle==this + pad Start/DPadLeft edge + reset pHandling dari modelInfo + SetupModelNodes; semua state seedable |
| ProcessControl() 0x68DCE8 | parsial | AudioService, talk-timer player ped, status switch (CarAI/SteerAICarWithPhysics/drive-by/guns), damage+fire fx, ProcessBoatControl (buoyancy), FlyingControl 460/cheat glider, locked-XY. Gate: status 4/5 jauh dari pemain (return), status 2 |
| PruneWakeTrail() 0x68E508 | bisa | Murni m_fWakePtCounters[32]+m_nNumWakeCoords+ms_fTimeStep; incl. quirk semua-32-hidup |
| Teleport(CVector,u8) 0x68E558 | parsial | CWorld::Remove/Add (sektor+ptr-node+moving list+UpdateRwFrame) di sekitar tulis posisi/kecepatan. Upgrade ke bisa bila sektor kosong + ptr-node pool per sisi di-seed dan dibandingkan ternormalisasi |
| DisplayHandlingData() 0x68E624 | bisa | Dua sprintf ke buffer lokal, tanpa output teramati; bukti = tidak crash + self/handling tak berubah (lemah tapi langsung) |
| ModifyHandlingValue(bool&) 0x68E6A8 | bisa | Hanya nCurrentField==4 mengubah pHandling.fSteeringLock ±1 |
| BlowUpCar(CEntity*,u8) 0x68E6DC | parsial | Gate bCanBeDamaged; penuh: CamShake, KillPedsInVehicle, CExplosion::AddExplosion, CDarkel, spawn CObject kloning atomic node[1] + CWorld::Add. Aman: gate mati; node[1] null sesudah ledakan |
| AddWakePoint(CVector) 0x68EA80 | bisa | Murni wake arrays + PosRef + statik WAKE_LIFETIME/MIN_WAKE_INTERVAL; cabang cap dari byte 0x5A/VehicleCreatedBy/m_nNumWakeCoords |
| FillBoatList() 0x68EBF4 | bisa | Statik: pool kendaraan stride 0xC68 + kamera (pos+forward 0x980) + apFrameWakeGeneratingBoats dibandingkan sebagai indeks slot; incl. quirk penggantian terjauh. Syarat baseVehicleType=5 |
| IsSectorAffectedByWake(CVector2D,float,CBoat**) 0x68EE44 | bisa | Statik apFrame + wake arrays + fShapeTime/fShapeLength + WAKE_LIFETIME; out-array dibandingkan sebagai indeks slot |
| IsVertexAffectedByWake(CVector,CBoat*,i16,bool) 0x68EF2C | bisa | Protokol reset=true dulu (TU statics deterministik), index 0..3, fShape*/fTimeMult/fRangeMult; hindari radius 0 (divisi) kecuali kasus khusus |
| CheckForSkippingCalculations() 0x68F088 | parsial | Hanya TU statics nWakeSkip*; teramati tak langsung lewat probe IsVertexAffectedByWake sesudahnya (skip>0 → return 0) |

### 4.2 CHeli (24) — source/game/Vehicles/Heli.cpp, size 0xC60

| Fungsi | Kat | Alasan / state |
|---|---|---|
| CHeli::CHeli(int,u8) C1 0x693764 | parsial | Rantai CAutomobile ctor + door model 425 + timer + rand crashAndBurn (srand). Scalar tail bisa; base+audio/model nyata tidak |
| CHeli::CHeli(int,u8) C2 0x693764 | parsial | Badan sama dengan C1 |
| CHeli::~CHeli() D1 0x6938A8 | parsial | Gunflash array Kill+DestroyFxSystem+delete[] + AudioTerminate + ~CAutomobile. Aman dengan gunflash null |
| CHeli::~CHeli() D2 0x6938A8 | parsial | Badan sama dengan D1 |
| CHeli::~CHeli() D0 0x693954 | tidak | Deleting dtor, alasan sama dengan CBoat D0 |
| ProcessControl() 0x693978 | parsial | CAutomobile::ProcessControl, pad horn searchlight, misi 39/40 target/shooting (LOS, FireOneInstantHitRound, audio SayPedless), SendDownSwat, rope RegisterRope, UpdateWinch/ProcessWeapons, interesting events rand |
| SendDownSwat() 0x694284 | parsial | Gate bisa semua: target deref dulu (quirk, target wajib non-null), swat=0, di air, streaming 283 !=1, rand&0x7F, jarak>50, speed>0.1, ground/water. Penuh spawn ped+rope+task sequence+anim = dunia hidup |
| FindSwatPositionRelativeToHeli(int) 0x6945EC | bisa | Tabel murni, index -1..5 |
| ProcessControlInputs(u8) 0x694624 | parsial | Jalur pad (inputType!=2) bisa penuh: throttle/roll/pitch/yaw turret, hover horn+pFlyingHandling, DisablePlayerControls, health<250. Jalur HID (type 2, IsPressed/mouse/sensitivitas) belum ada fixture CHID |
| ProcessFlyingCarStuff() 0x694A84 | parsial | Rotor speed + FlyingControl heli/RC + blade collision + CWindModifiers + audio event kamera. Gate: status decay + handling flag, rotor rendah, model 465/501 |
| PreRender() 0x694F64 | parsial | CVehicle::PreRender, searchlight AddHeliSearchLight (clock 19–6), wheel suspension modelInfo, UpdateWheelMatrix, DoHeliDustEffect fx, rotor angle/node, StoreShadowForVehicle. Matematika rotor bisa diisolasi, fungsi penuh tidak |
| AddHeliSearchLight(...) 0x695400 | bisa | Statik HeliSearchLights+NumberOfSearchLights seed/banding; count 0..3 saja (tanpa bounds-check, count>=4 menulis keluar array) |
| Render() 0x69545C | parsial | gVehicleDistanceFromCamera, modelInfo SetVehicleColour, alpha node rotor, CEntity::Render (GL clump) |
| Fix() 0x695584 | bisa | Damage.ResetDamageStatus + bIsDamaged=0 |
| InitHelis() 0x6955C4 | bisa | Statik pHelis/searchlights/Number/bPoliceHelisAllowed; bandingkan 0x130 penuh untuk membuktikan quirk memset 0x6C |
| UpdateHelis() 0x695608 | parsial | Wanted NumOfHelisRequired, streaming 488/497, GenerateHeli spawn, delete heli misi 42 jauh, cull/weather/area gate. Gate tertutup + penyesuaian required bisa |
| GenerateHeli(CPed*,bool) 0x6959CC | parsial | Alloc pool + ctor 488/497 + rand angle + FindGroundZForCoord + CWorld::Add + SetUpDriver. Return slot + field autopilot/height bisa dibandingkan ternormalisasi; driver/world tidak |
| RenderAllHeliSearchLights() 0x695D64 | parsial | Loop SearchLightCone; count=0 trivial, 1 lampu = parsial SearchLightCone |
| SearchLightCone(...) 0x695E04 | parsial | LOS dunia, RegisterCorona, TempVertexBuffer/indices, RwIm3D GL, StoreShadowToBeRendered. Out ellipse centre/forward/side bisa dibandingkan bila RwIm3DTransform gagal aman (curCamera null) + dunia kosong |
| TestSniperCollision(CVector*,CVector*) 0x696698 | parsial | Gate delta.z + pHelis kosong/bNotDamagedByBullets + DistToLine>=0.8 bisa penuh; hit memanggil BlowUpCar + rand ZRotSpeed |
| Pre_SearchLightCone() 0x6968A8 | parsial | Hanya RwRenderStateSet x10; tanpa RW engine+camera hanya error-return, tak ada state teramati |
| Post_SearchLightCone() 0x69692C | parsial | Sama, RwRenderStateSet x8 |
| BlowUpCar(CEntity*,u8) 0x696998 | parsial | Gate bCanBeDamaged + misi 58 early (status>=8) bisa; penuh: stats/wanted, damage, SpawnFlyingComponent, fire manager, explosion, Darkel |
| SwitchPoliceHelis(bool) 0x696D44 | bisa | Statik bPoliceHelisAllowed |

### 4.3 CPlane (25) — source/game/Vehicles/Plane.cpp, size 0xC68

| Fungsi | Kat | Alasan / state |
|---|---|---|
| CPlane::CPlane(int,u8) C1 0x698F58 | parsial | Rantai CAutomobile ctor + switch model door/hideNode GetFirstObject (513/519) + panel 539 + GetWheelPosn modelInfo. Scalar tail bisa; base/model nyata tidak |
| CPlane::CPlane(int,u8) C2 0x698F58 | parsial | Badan sama dengan C1 |
| CPlane::~CPlane() D1 0x699298 | parsial | Gunflash Kill+Destroy+delete[], nozzle/fire Kill, AudioTerminate, ~CAutomobile. Aman dengan semua fx null |
| CPlane::~CPlane() D2 0x699298 | parsial | Badan sama dengan D1 |
| CPlane::~CPlane() D0 0x699394 | tidak | Deleting dtor, alasan sama dengan CBoat D0 |
| ProcessControl() 0x6993B8 | parsial | HID fxActive toggle model 512/513, CAutomobile::ProcessControl, stall→audio, ProcessWeapons, fire fx AddParticle g_fx. Gate: fxActive mati + model bukan 539/512/513 |
| ProcessControlInputs(u8) 0x699628 | parsial | Jalur pad bisa: smoothing pitch/roll/yaw, steer, throttle, gear toggle/anim (butuh FindGroundZFor3DCoord dunia kosong + wheelRatios), harrier nozzle, brake, DisablePlayerControls. Jalur HID + TU static arah keyboard parsial |
| SetGearDown() 0x699ECC | bisa | LGearAngle=0, airResistance dari pHandling.fDragCoeff, Damage wheel=0 |
| SetGearUp() 0x699EFC | bisa | LGearAngle=1, airResistance × pFlyingHandling.fGearUpResMult, wheel=2 |
| ProcessFlyingCarStuff() 0x699F40 | parsial | Rand wave counter, damage comp 12..24 + panel + smoke fx, FlyingControl plane/dodo/RC/harrier-heli (swap flying handling model 425), HeightAboveCeiling. Gate: timeStep<=0, status decay engine |
| PreRender() 0x69AA14 | parsial | 432 baris: suspension, control surfaces quaternion node, propeller alpha, gear doors per model, harrier nozzle fx jetthrust, hover skirt 539, bouncing panels, shadow, motion-blur streaks, fxActive particles, splash 460 |
| Render() 0x69BDE0 | parsial | DontUseSmallerRemovalRange + CVehicle::Render (GL) |
| IsAlreadyFlying() 0x69BDF8 | bisa | Void quirk: m_OnGroundTimer = timer-20000 |
| Fix() 0x69BE14 | bisa | Damage.ResetDamageStatus + door status bila pHandling.mFlags&0x100 + bIsDamaged=0 |
| SetupDamageAfterLoad() 0x69BE94 | bisa | Hanya bIsDamaged=0 (base tidak dipanggil, quirk) |
| VehicleDamage(float,u16,CEntity*,CVector*,CVector*,eWeaponType) 0x69BEA4 | parsial | Gate + matematika health/threshold bisa (539 delegasi, bCanBeDamaged, onlyDamagedByPlayer, impulse 0 vs weapon mask 19/20/21/51, divisor player/less-damage); penuh: BlowUpCar, comp terdekat node, ProgressAeroplaneDamage, panel, partikel, fire fx |
| OpenDoor(CPed*,int,eDoors,float,bool) 0x69C414 | parsial | Delegasi CAutomobile::OpenDoor (ped+door+anim state); hanya mask a&1 milik CPlane |
| FindPlaneCreationCoors(CVector*,CVector*,float*,float*,bool) 0x69C41C | bisa | Statik: srand, FindPlayerCoors (Players global), kamera forward, LOS + CheckCameraCollisionBuildings di dunia kosong (sektor nol), ms_nCurrentScanCode seed; out start/end/angle/height dibandingkan. Loop berhenti iterasi pertama di dunia kosong; jalur extra>499 butuh dunia terisi |
| CountPlanesAndHelis() 0x69C6D0 | bisa | Statik pool kendaraan, hitung vehicleType 3..5 (termasuk boat, quirk) pada slot aktif |
| AreWeInNoPlaneZone() 0x69C768 | bisa | Statik posisi kamera (mat + translate) vs 3 zona |
| AreWeInNoBigPlaneZone() 0x69C868 | bisa | Statik posisi kamera vs 2 lingkaran 800 |
| DoPlaneGenerationAndRemoval() 0x69C8F4 | parsial | Gate frameCounter&31, GenPlane_Active/Status, wanted/player vehicle, weather/zone, streaming RequestModel bisa; spawn plane/heli + JoinCarWithRoadSystem + CWorld::Add + target/event parsial |
| InitPlaneGenerationAndRemoval() 0x69D4B0 | bisa | Statik GenPlane_Status/LastTimeGenerated/Active (ModelIndex tidak disentuh) |
| SwitchAmbientPlanes(bool) 0x69D4DC | parsial | Transisi aktif sederhana bisa; aktif→nonaktif menghapus+delete kendaraan type 3/4 createdBy=1 dari pool (dtor chain) |
| BlowUpCar(CEntity*,u8) 0x69D5B0 | parsial | Gate + misi 57 early bisa; penuh sama pola heli (stats, occupant flags, damage, fire, explosion, Darkel) |

### 4.4 cBuoyancy (9) — source/game/Vehicles/Buoyancy.cpp, size 0xE0

Self = buffer 0xE0 sendiri per sisi (bukan mod_Buoyancy global;
mat tertanam 0x10, Pos 0x0, ShipPos 0x68, fWaterLevel 0x74,
limits 0x80/0x8C, count 0x98, valid 0xA8, step/scale
0xAC..0xC0, bUpsideDown 0xC8, bIsBoat 0xCA, VolumeUnderWater
0xCC, CentreOfBuoyancy 0xD0). Physical = buffer kendaraan
0xC68 + mat + colModel lewat modelInfo.

| Fungsi | Kat | Alasan / state |
|---|---|---|
| ProcessBuoyancy(CPhysical*,float,CVector*,CVector*) 0x691C98 | bisa | Fixture air §2.2 (quad/out-of-bounds) + PreCalcSetup + jalur ped (ratio, splash gate speed<=0.05) + jalur vehicle SimpleCalc (hindari edge splash) + CalcBuoyancyForce. Return valid\|\|bIsBoat |
| PreCalcSetup(CPhysical*,float) 0x691F04 | bisa | GetColModel box + tweak per model boat (446/452/453/454/472/473/484/493/595/default), 460, 417, heli type3; step/scale; fWaterLevel+=fWaveOffset quirk |
| AddSplashParticles(CPhysical*,CVector,CVector,CVector,u8) 0x6922AC | parsial | Gate speed<=0.05 bisa; penuh FxAddParticle g_fx wake/splash + ped swim task + audio ReportWaterSplash + rand jitter. `this` tidak dipakai |
| SimpleCalcBuoyancy(CPhysical*) 0x692734 | bisa | Grid 3x3 FindWaterLevel+SimpleSum, fVolMultiplier reset per sampel; pilih kedalaman di luar interval edge-splash (midZ,MaxZ) agar AddSplashParticles tidak jalan, plus kasus kering penuh |
| CalcBuoyancyForce(CPhysical*,CVector*,CVector*) 0x692B14 | bisa | Valid flag, mat×CentreOfBuoyancy, volume×konstanta×ms_fTimeStep, momentum clamp |
| FindWaterLevel(CVector&,CVector*,tWaterLevel*) 0x692BBC | bisa | Mat/Pos/limits + fixture air; level IN_WATER/SUBMERGED/HIGH_N_DRY + clamp z; kasus blok kering (tag 0) |
| FindWaterLevelNorm(...,CVector*) 0x692C78 | bisa | Sama + normal gelombang out-param |
| SimpleSumBuoyancyData(CVector&,tWaterLevel) 0x692D38 | bisa | fVolMultiplier global, bIsBoat kuadrat, bUpsideDown, running average count/Centre; TU statics ditulis ulang tiap sampel kontributor — urutan panggilan sama kedua sisi |
| ProcessBuoyancyBoat(CVehicle*,float,CVector*,CVector*,bool) 0x692EA0 | bisa | Grid 3x3 + tabel distribusi per model (461/493/595 speed, 472/473 dinghy, 484 sail, default), pHandling damping +0xB0, GetSpeed/ApplyTurnForce murni, noTurnForce dua-duanya; force.x/y tak ditulis (quirk) |

### 4.5 WaterCreature_c (3) — size 0x48

| Fungsi | Kat | Alasan / state |
|---|---|---|
| Init(int,CVector*,WaterCreature_c*,float,float) 0x6B70E0 | parsial | Gate bisa: nNoTempObjects>149, leader null + high<low. Penuh: alloc object pool + CObject ctor model info + SetIsStatic + rand posisi/heading/speed + UpdateRwFrame + CWorld::Add. Info table ms_waterCreatureInfos + MI_* per sisi wajib di-seed |
| Exit() 0x6B7470 | parsial | List global g_waterCreatureMan RemoveItem/AddItem murni, tapi CWorld::Remove(m_pObject) + delete object (vtable deleting-dtor) + nNoTempObjects--. m_pObject null crash di Remove (quirk) |
| Update(float) 0x6B74E8 | parsial | Leader-follow bisa sebagian (transform-only object, rand srand); penuh: LOS collision, player ped burst, jellyfish water level, UpdateRwMatrix/Frame, CWorld::Remove/Add, TryToExitGroup global saat jauh dari kamera |

### 4.6 WaterCreatureManager_c (6) — size 0x2438

Self = buffer manager sendiri (items 128×0x48 di 0x0, pool List_c
0x2400, list List_c 0x2418, m_lastUpdateTime 0x2430; List_c =
head/tail/numItems). Perhatian: Exit/TryToFreeUp/DestroyCreature
memakai **g_waterCreatureMan global**, bukan this — seed global
per sisi untuk jalur itu.

| Fungsi | Kat | Alasan / state |
|---|---|---|
| TryToExitGroup(WaterCreature_c*) 0x6B7D74 | bisa | List this + leader/group <=32 + posisi object (transform/mat) + kamera; m_delete=1 hanya bila semua >60 dari kamera; num<2 return |
| Init() 0x6B7F98 | bisa | AddItem 128 item ke pool + m_lastUpdateTime=0, return 1; bandingkan head/tail/count ternormalisasi offset item |
| Exit() 0x6B7FEC | parsial | List kosong + pool RemoveAll bisa; terisi = DestroyCreature global + world remove + delete object per creature |
| Update(float) 0x6B8098 | parsial | Gate waterCoverPerc<0x33 + list kosong trivial; penuh spawn (timer, rand arah, IsSphereVisible kamera, GetWaterDepth, Init group) + Update semua + destroy m_delete |
| GetRandomWaterCreatureId() 0x6B8480 | bisa | Hanya rand; srand + cari seed untuk cabang 0..2/3..4/5/6 |
| TryToFreeUpWaterCreatures(int) 0x6B85B0 | parsial | num=0/tidak ada yang eligible (bOffscreen+leader) bisa; destroy = jalur global Exit |

### 4.7 CPlaneTrails (1)

| Fungsi | Kat | Alasan / state |
|---|---|---|
| Update() 0x6CA174 | parsial | Gate MobileSettings settings[0].value<2 + matematika 3 titik lingkaran + RegisterPoint ke aArray[3] + timer bisa penuh di siang hari (clock di jendela skip corona); malam memanggil RegisterCorona/UpdateCoronaCoors (array corona global) — jalur itu parsial. Draft .cpp menyertakan versi siang tanpa kredit DT_TEST |

## 5. Rencana adapter (urutan kerja)

1. **Draft .cpp kelompok ini** (29 fungsi bisa): buoyancy 8,
   water-manager 3, heli statik/murni 5, boat wake 4, plane
   murni 9. Integrasikan sebagai file test baru atau gabung ke
   wave berikutnya; jangan daftarkan fungsi parsial di daftar
   mangled DT_TEST.
2. **Perbaiki seeding wave14** untuk 9 fungsi bisa sisanya
   (boat SetModelIndex/SetupModelNodes/GetComponentWorldPosition/
   ProcessControlInputs/DebugCode/DisplayHandlingData/
   ModifyHandlingValue/FillBoatList, plane
   FindPlaneCreationCoors): baseVehicleType boat=5, frame per
   node, pad/player fixture, pool+camera, dunia kosong untuk
   LOS. Ini menutup 38/38 bisa.
3. **Parsial sebagai triase**: biarkan entri wave14 berjalan,
   pisahkan case per fungsi (pola suffix wave sebelumnya) agar
   crash render/process tidak memblokir fungsi murni dalam case
   yang sama; catat cakupan gate di komentar case. Keputusan
   kredit verified untuk parsial = koordinator, bukan adapter.
4. **Tidak-bisa**: 3 D0 tetap reversed dengan alasan deleting-dtor
   (konsisten wave11–14); jangan paksa dengan slot pengorbanan
   kecuali koordinator mengubah kebijakan D0 secara umum.

Risiko utama: (a) global orig-only yang dipakai bersama kedua
sisi (fx/audio/temp-buffer) membuat fail semu — reset/snapshot
semua global di §2.2 atau batasi ke gate; (b) pointer ke global
per sisi (handling dari ctor, pHelis/apFrame ke slot) harus
dinormalisasi sebagai indeks/offset, bukan dimask membabi buta,
agar perbedaan nyata tidak tertutup; (c) argumen di luar domain
(component>=12, searchlight count>=4, wake index>=4, player>=2)
crash di orig juga — itu quirk, bukan bukti, dan tidak boleh
masuk matriks input.
