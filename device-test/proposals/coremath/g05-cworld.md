# CORE/MATH grup 05 — CWorld / CIdleCam / CPools / SurfaceInfos_c / CPlayerCrossHair / CWeaponInfo / CFont

Proposal worker (belum di-wire). Draft adapter: `g05-cworld.cpp` di folder ini
(kelas A saja yang didaftarkan `DT_TEST`; B/C hanya komentar di akhir draft).

## Hitungan klasifikasi (73 fungsi)

| Kelas | Arti | Jumlah |
|---|---|---|
| A bisa-A/B-langsung | jalur utama terjangkau dgn fixture fake di bawah; hasil teramati dibandingkan orig vs rev | **35** |
| B parsial | hanya subset jujur (kosong/luar-radius/early-out) atau fixture belum terbukti (F-file); subset B **tidak** boleh menaikkan ledger ke `verified` sendirian | **35** |
| C tidak-bisa terisolasi | butuh frame/render/TXD live; early-out saja tidak jujur | **3** |

Per class asal: CWorld 41 = A17/B23/C1 · CIdleCam 15 = A12/B3/C0 ·
CPools 8 = A6/B2/C0 · SurfaceInfos_c 4 = B4 · CPlayerCrossHair 2 = B1/C1 ·
CWeaponInfo 2 = B2 · CFont 1 = C1.

Ekstraksi (TERAMATI, 2026-12-18): `ledger/functions-arm64.csv`,
`subsystem='Core/Math' AND status!='verified'` dibatasi 7 class di atas =
tepat 73 (CWorld 41, CIdleCam 15, CPools 8, SurfaceInfos_c 4,
CPlayerCrossHair 2, CWeaponInfo 2, CFont 1). Catatan: simbol ke-16 CIdleCam,
`GetLookAtPositionOnTarget` 0x4B1C80, subsystem `Game/Other` — bukan grup ini.
Dari 73 mangled target, hanya `CPools::Initialise` yang sudah muncul di adapter
existing (`pwSetupPools`, sebagai setup, tak diklaim) — tetap belum-verified.

Definisi jujur: A = cabang utama fungsi itu sendiri terjangkau dan teramati;
mengintersep virtual (recording vtable) membuktikan dispatch + cabang pemanggil,
bukan badan callee. B subset yang lolos dicatat sebagai bukti parsial, bukan
`verified`. Preseden empty-sector CWorld existing (42 fungsi verified) tidak
diperluas otomatis ke fungsi destruktif grup ini.

## Fixture yang dibutuhkan

- **F1 fake entity pair** (per sisi, buffer ≥0xC68, pola sampah identik):
  vtable recording (slot1 deleting-dtor, 2 Add, 3 AddRect, 4 Remove,
  5 SetIsStatic, 15 Teleport, 41 vehicle, 44 tyre, 57), `m_pMat+0x18` ke
  CMatrix pair sendiri (null memicu AllocateMatrix), transform pos +0x08,
  `m_pRwObject+0x20` null (non-null = jalur RW), flags +0x28 (bit0
  bUsesCollision, bit2 bIsStatic, bit11 bRemoveFromWorld, bit18
  bIsStaticWaitingForCollision), model +0x32, pReferences +0x38,
  scanCode +0x48, `m_info+0x5A` type bit0-2 (1 building,2 vehicle,3 ped,
  4 object,5 dummy; di luar 1..5 = list null deref asli, jangan uji),
  `m_pMovingListNode+0xE0`, ped +0x538/+0x548/+0x54C/+0x585/+0x720/+0x900,
  vehicle +0x568/+0x5F8/+0x610/+0x650, object +0x1A0/+0x1C4.
  Model-info pair: flags +0x2C, colModel ptr +0x30; CColModel pair 0x38
  (box min+0x00/max+0x0C, sphere centre+0x18/radius+0x24, level+0x28,
  flags+0x29, colData+0x30) + CCollisionData pair (count sphere+0x00,
  box+0x02, array ptr +0x08/+0x10). `ms_modelInfoPtrs[model]` kedua sisi
  menunjuk salinan masing-masing — **jangan objek bersama** (spread LOS
  memutasi bound lalu restore; panggilan kedua membaca sisa pertama).
- **F2 sektor global pair**: nolkan `ms_aSectors` 0x38400,
  `ms_aRepeatSectors` 0x1800, `ms_aLodPtrLists` 0x1C20 kedua sisi tiap
  iterasi; seed `ms_nCurrentScanCode`, `pIgnoreEntity`, `bIncludeDeadPeds`,
  `bIncludeCarTyres`, `bIncludeBikers`, `fWeaponSpreadRate`,
  `ms_iProcessLineNumCrossings`, `gCurCamColVars`, `Players` 0x1D8*2 +
  `PlayerInFocus` (FindPlayerPed deref Players[0].pPed tanpa cek).
  Node list pair (item+0x00,next+0x08); bandingkan urutan item sebagai index
  fixture, bukan alamat node. Grid 120x120 sel 50: index clamp
  floor(v/50)+60 ke 0..119; repeat `(rawX&15)|((rawY&15)<<4)`.
- **F3 fake pool pair**: header 0x20 (storage+0x00, flags+0x08, size+0x10,
  freeIndex+0x14, ownsArrays+0x18); stride ped 0x9C8, vehicle 0xC68,
  object 0x220, dummy/building 0x60. Pasang di static pool kedua sisi,
  restore sesudah case. ShutDown/Flush tidak boleh menyentuh fake pool
  ownsArrays (double-free); Flush non-kosong butuh ptr-node pool asli
  (`CPools::Initialise` kedua sisi, preseden `pwSetupPools`).
- **F4 IdleCam pair**: instance 0xA8 pola sampah, pCam pair 0x228
  (Mode int16+0x0E, FOV+0x8C, Front+0x168, Source+0x174, Up+0x18C),
  pad pair (LastTimeTouched+0x134) + `currentPad` kedua sisi,
  `CTimer::m_snTimeInMilliseconds`/`ms_fTimeStep`/`m_FrameCounter`/
  `bSkipProcessThisFrame`, TheCamera (ActiveCam+0x5F, Cams+0x178 stride
  0x228), `gIdleCam`, `g_InterestingEvents` (+0x14C), `gHandShaker`,
  `CReferences::pEmptyList` node fake per sisi. Pointer pTarget dibandingkan
  sebagai identitas fixture per sisi, bukan alamat mentah lintas sisi.
- **F-file (B, BELUM TERBUKTI)**: loader SurfaceInfos/WeaponInfo membuka
  `data\surface.dat`, `data\surfinfo.dat`, `data\surfaud.dat`,
  `DATA\WEAPON.DAT` tanpa cek handle 0 — file absen berpotensi crash di
  LoadLine(0), bukan subset aman. Jalur yang masuk akal: salin/tulis file
  sintetis ke external files dir app (cache `/sdcard/GTASA` read-only,
  jangan dimodifikasi), seed `ms_dirName`/`ms_rootDirName`/`fileDataArea`
  kedua sisi ke direktori itu (backslash jadi bagian nama file di Android),
  object buffer identik, bandingkan 0xA5C exact. Apakah OS_FileOpen area 0
  menghormati path itu belum terbukti; bila tidak, 6 fungsi file ini turun
  ke C. Token sscanf tanpa width: jaga token <32 byte (audio <64), baris
  lengkap (local persisten antar baris di LoadWeaponData).

## Risiko utama

1. **State global dua salinan** (pola fail dominan r8): CWorld, CPools,
   CTimer, Players, TheCamera, ms_modelInfoPtrs, file manager, fire/tag/
   interesting-events/hand-shaker masing-masing punya salinan orig & rev
   (`rev_` rename di build_apk.sh juga mengikat undefined reference).
   Seed **kedua sisi** sebelum tiap panggilan; reseed tiap iterasi agar
   divergensi tak menular. Pointer alokasi tak dibandingkan mentah —
   normalisasi ke index/offset/non-null.
2. **Sektor/pool/scan-code**: AdvanceCurrentScanCode wrap 0xFFFF memanggil
   ClearScanCodes atas semua sektor — hanya aman bila list kosong/fixture
   konsisten. Urutan tulis scan-code beda LOS vs vertical; itu perilaku
   yang diuji, jangan dinormalisasi. Node hasil Add/Remove dari pool:
   bandingkan isi, bukan alamat.
3. **Fake entity tak lengkap = crash**: m_pMat null (AllocateMatrix),
   model tanpa model-info (deref colModel), type invalid (list null),
   field jauh ped/vehicle di luar buffer. Buffer ≥ stride pool relevan.
4. **Virtual & delete**: recording vtable membuktikan dispatch saja.
   Deleting-dtor slot1 / `delete entity` di buffer adapter = free palsu;
   hanya buffer malloc per sisi + recording dtor. DeleteEntity/RemovePed/
   DeleteVehicle/StartFire/event = efek live tak terbandingkan (kelas B).
5. **Float/NaN/inf**: SectorCoord cast float raksasa/NaN/inf = overflow/
   loop rect raksasa — batasi koordinat ±3000, radius kecil, uji tepi
   clamp terkontrol. Radius negatif/NaN di explosion/area. ProcessSlerp
   duration 0/negatif/NaN (t tak di-clamp bawah; t dari
   timeLastTargetSelected). ProcessFOVZoom duration 0/NaN, slerp NaN masuk
   cabang selesai (`!(slerp<1)`). Ticker cast timeStep NaN/inf/besar.
   CrossHair clamp NaN->-0.9 adalah quirk yang wajib diuji. Spread LOS
   restore bound bisa beda 1 ULP — toleransi float, colModel tak bersama.
   `expectMem` toleransi float-lane bisa menyembunyikan beda integer:
   state integer/flag bandingkan exact field-per-field. Return bool/int8/
   int16: bandingkan lebar deklarasi saja (bit atas ABI-undefined).
6. **Byte uninitialized/quirk**: CPools::Initialise tak menulis
   dealWithNoMemory+0x19; CIdleCam::Init tak menyentuh lastFrameProcessed/
   pCam/padding; pad CColLine/CColPoint tak selalu ditulis. Sentinel
   identik membantu, tapi byte hasil alokasi tak boleh dibandingkan.
7. **File/render**: handle 0 tak dicek loader; row adhesive ke-7 overflow
   tabel 36 float; aim-offset group-11 OOB; skill>3 index basi.
   CrossHair Render & Font Initialise: render state/TXD/sprite tanpa
   observable byte-wise (C).

## Klasifikasi per fungsi (73)

| Alamat | Fungsi | Kelas | Alasan / fixture |
|---|---|---|---|
| 0x506EE4 | `CWorld::ShutDown()` | B | subset dunia kosong (DeleteList/Flush kosong, DeAllocateData Players nol) + leftover sprintf %120; delete entitas nyata destruktif, Flush non-kosong butuh ptr-node pool |
| 0x5073A0 | `CWorld::Remove(CEntity*)` | A | recording vtable slot4 + type fisik/nonfisik -> RemoveFromMovingList (node fake +0xE0); bandingkan hitungan slot + head moving-list |
| 0x5073F0 | `CWorld::ClearForRestart()` | B | subset pool/sektor kosong; DeleteAllTemp/MissionObjects, ConvertAllObjectsToDummy, ReInit pickups = callee live |
| 0x507518 | `CWorld::Add(CEntity*)` | A | m_pRwObject null + recording slot2; predikat quirk ((type&3)|4)==5/static vs AddToMovingList; varian RW-matrix = B |
| 0x508B70 | `CWorld::GetIsLineOfSightSectorClear(CSector&, CRepeatSector&, CColLine const&, bool, bool, bool, bool, bool, bool, bool)` | A | F1+F2: 5 list fake, bool dispatch, shootThrough hanya ke objects (checkCamera), scan/ignore/camera-ignore |
| 0x508C7C | `CWorld::ProcessLineOfSight(CVector const&, CVector const&, CColPoint&, CEntity*&, bool, bool, bool, bool, bool, bool, bool, bool)` | A | F2 sektor global terisi fake building col-box (hit) + kosong (miss); DDA sektor, scan-code, crossings=0, entity/dist/colPoint |
| 0x509DD0 | `CWorld::ProcessLineOfSightSector(CSector&, CRepeatSector&, CColLine const&, CColPoint&, float&, CEntity*&, bool, bool, bool, bool, bool, bool, bool, bool)` | A | F1+F2; simpan/restore bIncludeDeadPeds/bIncludeBikers/fWeaponSpreadRate (quirk spread negatif->0, bool ternormalisasi) |
| 0x50A01C | `CWorld::ProcessLineOfSightSectorList(CPtrList&, CColLine const&, CColPoint&, float&, CEntity*&, bool, bool, bool)` | A | F1 col-box/sphere hit+miss, scan/ignore, spread>0 (mutasi bound lalu restore persis); ped/tyre = cabang B di dalam (AnimatePedColModelSkinned/vslot44) |
| 0x50A700 | `CWorld::ProcessVerticalLine(CVector const&, float, CColPoint&, CEntity*&, bool, bool, bool, bool, bool, bool, CStoredCollPoly*)` | A | F2; sektor dari pos, line vertikal, hit col-box/kosong, storedPoly null |
| 0x50A87C | `CWorld::ProcessVerticalLineSector(CSector&, CRepeatSector&, CColLine const&, CColPoint&, CEntity*&, bool, bool, bool, bool, bool, bool, CStoredCollPoly*)` | A | F1+F2 dispatch 5 list, dist lokal 1.0 |
| 0x50A9C8 | `CWorld::ProcessVerticalLine_FillGlobeColPoints(CVector const&, float, CEntity*&, bool, bool, bool, bool, bool, bool, CStoredCollPoly*)` | A | F2; FilledColPointIndex=0 dulu, gaTempSphereColPoints kedua sisi dibandingkan |
| 0x50AB3C | `CWorld::ProcessVerticalLineSector_FillGlobeColPoints(CSector&, CRepeatSector&, CColLine const&, CEntity*&, bool, bool, bool, bool, bool, bool, CStoredCollPoly*)` | A | F1+F2 dispatch; entity/storedPoly tak dipakai (quirk) |
| 0x50AC28 | `CWorld::ProcessVerticalLineSectorList_FillGlobeColPoints(CPtrList&, CColLine const&, CEntity*&, bool, CStoredCollPoly*)` | A | F1 col-box bertumpuk: retry loop, scan-code-1, cap 32, step z +-0.1; dz=0/NaN jangan (loop) |
| 0x50AE14 | `CWorld::ProcessVerticalLineSectorList(CPtrList&, CColLine const&, CColPoint&, float&, CEntity*&, bool, CStoredCollPoly*)` | A | F1 hit/miss, urutan scan-set sesudah ignore (kebalikan LOS), crossings |
| 0x50AF60 | `CWorld::TriggerExplosion(CVector const&, float, float, CEntity*, CEntity*, bool, float)` | B | subset repeat-sector kosong/jauh; dispatch rect sektor saja, efek ledakan di SectorList |
| 0x50B0F4 | `CWorld::TriggerExplosionSectorList(CPtrList&, CVector const&, float, float, CEntity*, CEntity*, bool, float)` | B | subset dist>=radius, bIgnoresExplosions, static non-collision; damage/force/event/glass/hydrant = live |
| 0x50BDD0 | `CWorld::ProcessForAnimViewer()` | B | subset bRemoveFromWorld + m_pRwObject null (UpdateAnim/UpdateRw no-op teramati); clump anim nyata di luar |
| 0x50BE40 | `CWorld::Process()` | C | frame penuh: event group/queue, groups, load monitor, IK, messages, Players::Process, scripted tasks, fallen ped/car; subset kosong tidak jujur |
| 0x50C6BC | `CWorld::RemoveEntityInsteadOfProcessingIt(CEntity*)` | B | subset player-ped (Remove+delete recording) & non-ped; CPopulation::RemovePed live |
| 0x50C788 | `CWorld::ProcessAttachedEntities()` | B | subset pool tanpa attach (+0x150 null); PositionAttachedEntity/Remove/Add attach nyata |
| 0x50C984 | `CWorld::RemoveFallenPeds()` | B | subset z>=-100 + fallback node=-1 (tz=-49, speed nol); FindNodeClosestToCoors/ThePaths + RemovePed/Teleport live |
| 0x50CB64 | `CWorld::RemoveFallenCars()` | B | subset z>=-100 + delete-recording; pathfind/Teleport/player-vehicle live |
| 0x50CDC8 | `CWorld::ProcessPedsAfterPreRender()` | B | subset bSkipProcessThisFrame + non-ped; CPedIntelligence::ProcessAfterPreRender di fake intel belum terbukti aman |
| 0x50F594 | `CWorld::RemoveReferencesToDeletedObject(CEntity*)` | A | F3 tiga pool: collision-record array digeser, ped +0x6D8 dinolkan, vehicle vslot41 recording |
| 0x50F738 | `CWorld::SetPedsOnFire(float, float, float, float, CEntity*)` | B | subset luar fire-box/immune/creator-radius 0.5; gFireManager.StartFire live |
| 0x50F8E0 | `CWorld::SetPedsChoking(float, float, float, float, CEntity*)` | B | subset luar box/immune; GenerateDamageEvent live |
| 0x50FA40 | `CWorld::SetCarsOnFire(float, float, float, float, CEntity*)` | B | subset luar box/status5/fire-ptr; StartFire live |
| 0x50FB8C | `CWorld::SetWorldOnFire(float, float, float, float, CEntity*)` | B | subset sphere kosong -> return (creator dibuang, quirk); GetNumFiresInRange/StartFire live |
| 0x50FEA4 | `CWorld::SprayPaintWorld(CVector&, CVector&, float, bool)` | B | subset tanpa tag (return 0, outUp tak disentuh); ms_tagDesc + atomic user-value RW untuk alpha/stale-alpha quirk |
| 0x50FFE4 | `CWorld::RepositionCertainDynamicObjects()` | A | F3 dummy pool stride 0x60 -> RepositionOneObject per slot terisi |
| 0x510058 | `CWorld::RepositionOneObject(CEntity*)` | A | F1+F2 kosong: MI_* di-seed kedua sisi (ground/lamp/buoy/skip), modelInfo flags+0x2C, col-box, tz tertulis, UpdateRw null-RW |
| 0x510798 | `CWorld::UseDetonator(CEntity*)` | B | subset tak-match; match menulis +0x61A/+0x666/+0x668 + RegisterReference + RemoveDetonatorProjectiles |
| 0x510B18 | `CWorld::RemoveStaticObjects()` | B | subset sektor kosong; DeleteList+Flush non-kosong destruktif/ptr-node pool |
| 0x510E34 | `CWorld::ClearExcitingStuffFromArea(CVector const&, float, unsigned char)` | B | subset pool kosong + removeProjectiles 0/1; delete ped/vehicle, fire, explosion, pickups live |
| 0x511280 | `CWorld::ExtinguishAllCarFiresInArea(CVector, float)` | B | subset luar radius; ExtinguishCarFire callee di fake vehicle |
| 0x511348 | `CWorld::ClearCarsFromArea(float, float, float, float, float, float)` | B | subset luar rect/protected/!CanBeDeleted; RemoveDriverAndPassengers+DeleteVehicle live |
| 0x511568 | `CWorld::ClearPedsFromArea(float, float, float, float, float, float)` | B | subset luar rect/player/!CanBeDeleted; RemovePed live |
| 0x5116E8 | `CWorld::CallOffChaseForArea(float, float, float, float)` | B | dispatch rect+ext10 terjangkau, tapi list ped = B (event/task); kendaraan saja A |
| 0x511874 | `CWorld::CallOffChaseForAreaSectorListVehicles(CPtrList&, float, float, float, float, float, float, float, float)` | A | F1 kendaraan: scan, ext-rect, flag+0x568, modelByte mask {2,3,4,5,52,53}, tulis +0x4EB/+0x4EC, col-sphere overlap -> clamp moveSpeed |
| 0x511AC8 | `CWorld::CallOffChaseForAreaSectorListPeds(CPtrList&, float, float, float, float, float, float, float, float)` | B | subset scan/luar ext/bukan chasing; alokasi CTaskSimpleStandStill + CEventScriptCommand ke intelligence live |
| 0x511ED8 | `CWorld::FindUnsuspectingTargetPed(CVector, CVector)` | A | F3 ped pool: state+0x548, IsAlive (pedState+0x54C), pedType+0x720, task fake (intel+0x538 -> taskMgr+8, vslot5 !=0x390), dot matrix |
| 0x49FC2C | `CIdleCam::IdleCamGeneralProcess()` | A | abaikan this: g_InterestingEvents+0x14C &0xFE (tulis 2x quirk), TheCamera ActiveCam+0x5F/Cams Mode+0xE (FOLLOWPED=4), gIdleCam ticker |
| 0x4B0850 | `CIdleCam::Reset(bool)` | A | instance pair; resetPadTime true/false -> currentPad LastTimeTouched+0x134 = CTimer kedua sisi |
| 0x4B1878 | `CIdleCam::IsItTimeForIdleCam()` | A | stub selalu false (8 byte); panggil kedua sisi, bandingkan return |
| 0x4B1880 | `CIdleCam::Init()` | A | instance pair 0xA8 pola sampah; lastFrameProcessed+0x34 & pCam+0xA0 tak disentuh (quirk) |
| 0x4B1930 | `CIdleCam::Process()` | A | ticker + return false; currentPad/CTimer ter-seed |
| 0x4B19C8 | `CIdleCam::ProcessIdleCamTicker()` | A | lastTimePadTouched sama/beda; ms_fTimeStep/50*1000 cast uint32 (NaN/negatif = risiko, lihat risiko) |
| 0x4B1A5C | `CIdleCam::SetTargetPlayer()` | A | Players[0].pPed fake + SetTarget + bForceAZoomOut=1 |
| 0x4B1A94 | `CIdleCam::Run()` | B | orkestrasi target-selection+slerp+FOV+finalise; subset target=player, shake clamp; hand-shaker callee |
| 0x4B1B1C | `CIdleCam::IsTargetValid(CEntity*)` | A | null/player/dist<4/dist>80/slerpTime<1/LOS kosong/counter reject; pIgnoreEntity restore |
| 0x4B1CE0 | `CIdleCam::ProcessTargetSelection()` | B | subset elapsed<=minimum + fallback player; CInterestingEvents Invalidate/Get/InvalidateEvent + event entity live |
| 0x4B1EFC | `CIdleCam::SetTarget(CEntity*)` | A | F4 pCam Source+Front vs lastIdlePos; Register/CleanUpOldReference dgn CReferences::pEmptyList fake per sisi |
| 0x4B1FC8 | `CIdleCam::ProcessSlerp(float*, float*)` | A | F4 pTarget fake (ped +0x720 / non-ped), pCam Source, timer; t dari timeLastTargetSelected (quirk), WrapAngle, Ease sin |
| 0x4B21E0 | `CIdleCam::ProcessFOVZoom(float)` | A | state machine zoom 0..3, wantZoomIn dist/ped-special, LOS kosong, stale-interpolation counter>=11 (quirk), pCam FOV+0x8C |
| 0x4B25D0 | `CIdleCam::FinaliseIdleCamera(float, float, float)` | B | Front/Up orthonormalise 3x + fixZeroFront terjangkau, tapi CHandShaker::Process menulis gHandShaker (seed identik, bandingkan sesudah) |
| 0x4B2B6C | `CIdleCam::VectorToAnglesRotXRotZ(CVector*, float*, float*)` | A | murni: GetATanOfXY + pi; vektor nol/sumbu/NaN/inf (expectF32 toleransi, NaN==NaN di NearF) |
| 0x4F1364 | `CPools::Initialise()` | A | 17 pool: count/stride/flags 0x80/freeIndex/owns dibandingkan; storage non-null saja, byte dealWithNoMemory+0x19 tak ditulis (quirk, kecualikan); leak di fork-child, jangan panggil 2x tanpa restore |
| 0x4F1D44 | `CPools::ShutDown()` | B | subset semua pointer null / size<1; sesudah Initialise pool dibebaskan & pointer statik tak dinolkan (quirk) - membaca pool bebas = UAF, tak terbandingkan jujur |
| 0x4F233C | `CPools::CheckPoolsEmpty()` | A | badan kosong (4 byte ret); panggil kedua sisi |
| 0x4F2340 | `CPools::GetPedRef(CPed*)` | A | F3 fake ped pool stride 0x9C8: (index<<8)|flag; tanpa bounds-check (quirk) - index valid saja |
| 0x4F23BC | `CPools::GetVehicleRef(CVehicle*)` | A | F3 stride 0xC68; idem |
| 0x4F2438 | `CPools::GetObjectRef(CObject*)` | A | F3 stride 0x220 (sizeof CObject 0x1F8, quirk); idem |
| 0x4F24AC | `CPools::MakeSureSlotInObjectPoolIsEmpty(int)` | B | subset slot bebas (flag<0) return; createdBy3 delete-recording; clone CObject ctor+Add+memcpy 0x220 live |
| 0x4F258C | `CPools::CheckBuildingAtomics()` | A | selalu -1 (8 byte) |
| 0x4FFD78 | `SurfaceInfos_c::Init()` | B | F-file: memset m_surfaceInfos saja (adhesive tak dibersihkan, quirk) + 3 loader; bergantung file sintetis terbaca OS_FileOpen |
| 0x4FFDB8 | `SurfaceInfos_c::LoadAdhesiveLimits()` | B | F-file data\surface.dat: 6 baris segitiga bawah, token - =0, mirror transpose; baris ke-7 overflow (jangan) |
| 0x4FFF7C | `SurfaceInfos_c::LoadSurfaceInfos()` | B | F-file data\surfinfo.dat: token adhesion/skidmark SANDY/MUDDY tertukar/friction/bullet, bitfield; sscanf tanpa width (token <32) |
| 0x500588 | `SurfaceInfos_c::LoadSurfaceAudioInfos()` | B | F-file data\surfaud.dat: 9 flag audio per nama; nama tak dikenal -> id 0 (DEFAULT) |
| 0x4EFF18 | `CPlayerCrossHair::Update(int, CPad*)` | B | subset bActivated=false + aktif tanpa tembak: steering pad fake, clamp +-0.9, NaN->-0.9 (quirk), InvertLook settings+0x268; tembak = CamShake+FireInstantHit M4 live |
| 0x4F0CBC | `CPlayerCrossHair::Render(int)` | C | render sprite korona: RwRenderStateSet, gpCoronaTexture[8] raster, RsGlobal, sprite buffer; subset bActivated=false saja tidak cukup |
| 0x560E20 | `CWeaponInfo::Initialise()` | B | default 80 slot aWeaponInfo + aim offsets nol terbandingkan, tapi tail-call LoadWeaponData (file) |
| 0x560EA8 | `CWeaponInfo::LoadWeaponData()` | B | F-file DATA\WEAPON.DAT %/$/0xA3/ENDWEAPONDATA + anim-group globals + ms_modelInfoPtrs[modelId]+0x50; group-11 OOB & skill>3 stale-index (quirk) |
| 0x55BFEC | `CFont::Initialise()` | C | TXD fonts/ps2btns load, sprite texture, DATA\FONTS.DAT, bahasa FrontEndMenuManager+0x48; butuh RW/TXD/file live |

## Rekomendasi urutan implementasi integrator

1. `coremath_g05_pools` + `coremath_g05_idle_pure` (tanpa sektor): 6 A pools
   (Initialise terakhir di case-nya, fork-child menanggung leak) dan
   Init/Reset/IsItTime/Process/Ticker/Vector/GeneralProcess.
2. `coremath_g05_idle_target`: SetTarget/SetTargetPlayer/IsTargetValid/
   ProcessSlerp/ProcessFOVZoom (F4 + sektor kosong untuk LOS).
3. `coremath_g05_world_add_remove`: Add/Remove recording vtable + moving
   list; opsi varian vtable asli `_ZTV7CEntity+16` kedua sisi untuk
   membuktikan inseri sektor nyata (bandingkan head ternormalisasi).
4. `coremath_g05_world_los_vertical`: keluarga LOS/vertical/FillGlobe
   (F1 col-box + F2). Ped-skin & tyre vslot44 dicatat belum terjangkau.
5. `coremath_g05_world_misc_a`: CallOffChase kendaraan, FindUnsuspecting,
   Reposition*, RemoveReferences.
6. B: jalankan subset sebagai bukti parsial saja; F-file dibuktikan dulu
   (satu loader, file sintetis) sebelum 6 fungsi file dinaikkan dari B.
   C (CWorld::Process, CrossHair::Render, Font::Initialise) tetap
   `reversed`, alasan di tabel.

Draft `g05-cworld.cpp` belum di-wire ke CMake/`cases.inc` dan belum teruji
di perangkat; include framework relatif dari folder proposal
(`../../native/framework.h`) perlu disesuaikan saat dipindah ke
`device-test/native/tests/`.
