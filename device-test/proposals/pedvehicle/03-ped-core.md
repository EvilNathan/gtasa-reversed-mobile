# 03-ped-core — proposal adapter A/B PED+VEHICLE (DRAFT)
Kelompok: `CPed`, `CPlayerPed`, `CCopPed`, `CCivilianPed`, `CEmergencyPed`, `CDummyPed`. Draft saja: tidak ada file bersama disentuh, tidak commit/push, tidak perangkat/ADB, `source/` tidak diubah. Adapter pendamping: `03-ped-core.cpp` (draft, belum dikompilasi/dijalankan — BELUM TERBUKTI).
## Cakupan ledger (persis)
- Query: `ledger/functions-arm64.csv`, class in daftar di atas, `status != verified` -> **115 baris**, **106 alamat unik**, **102 nama demangled unik** (C1/C2 dan D1/D2 alias berbagi badan; D0 badan sendiri). Angka tugas ±103 cocok ke nama unik, bukan baris.
- Per kelas (baris): CCivilianPed 6, CCopPed 10, CDummyPed 1, CEmergencyPed 5, CPed 67, CPlayerPed 26.
- Sudah punya DT_TEST tapi belum lulus: 96/115 baris (wave12 ped core, wave13 ped family). Belum ada DT_TEST: 19 baris = 11 di luar Peds (conversation/pickup/lighting/save) + 6 D0 + 2 tyres. Jadi pekerjaan bukan menulis adapter generik baru, melainkan fixture kurasi per keluarga di bawah; jangan duplikasi yang sudah verified (141 baris kelas ini).
- Pola yang dipakai ulang: `framework.h` `dt::Ctx::pair` per mangled, fork-per-case, banding return + jendela self + lane pointer dinormalisasi, global reset/snapshot, rand reseeded (wave12 `seedPed`/`enrichSide`, wave13 selfKind ped-like). Kelemahan fixture generik yang menjelaskan kegagalan sekarang (INFERENSI dari source): clump nol, weaponinfo/modelinfo tidak diseed per tipe, task-manager self-chain (sudah diperbaiki mode-2), self bukan slot pool (handle arithmetic dtor/ctor), audio entity vtable generik, sector list world tidak dikontrol.
## Kategori
- **bisa-A/B: 37 baris** (37 alamat unik) — jalur bermakna penuh dengan fixture kurasi deterministik.
- **parsial: 62 baris** (53 alamat unik) — hanya gate/cabang awal/subset; lulusnya menaikkan ledger ke verified menurut aturan any-variant, jadi bukti harus dilabeli parsial, bukan perilaku penuh.
- **tidak-bisa (isolated): 16 baris** (16 alamat unik) — butuh render/RW, world/path scan, file game, atau 1 frame ProcessControl penuh; tetap `reversed`.
## Kebutuhan entity state (kode S)
- **S1** — ped inti (0x988/0x998/0x9C8, vtable kelas asli per sisi, matrix/transform, flag, health, heading)
- **S2** — CPedIntelligence + task-manager: slot primary/secondary berujung null (bukan self-chain), event-group kosong, task palsu recording bertipe
- **S3** — CWorld::Players[0] + CPlayerPedData + CWanted (level +0x2C) + clothes desc
- **S4** — tabel CWeaponInfo per tipe dipakai (slot +0x14, model +0xC/+0x10) + 13 weapon slot (type/ammo/state) + current/delayed weapon
- **S5** — CReferences pEmptyList + node ref bebas; lane pointer dinormalisasi
- **S6** — RpHAnimHierarchy palsu: ID->index map + matrix array tulang deterministik
- **S7** — clump/modelinfo: m_pRwObject, weapon/goggles clump, frame gunflash, ms_modelInfoPtrs
- **S8** — pool asli-slot: ped stride 0x9C8 / dummy 0x60 / task / intelligence / object; storage+flags+freeIndex per sisi
- **S9** — global reset+snapshot per sisi (camera/audio/pads/population/conversation/coop/dll), rand reseeded
- **S10** — CWorld sector/repeat-sector lists kosong terkontrol + scan-code
- **S11** — CStreaming ms_aInfoForModel loaded-flag + antrean RequestModel
- **S12** — CPad state (sprint/aim/walk) diseed di Pads global
- **S13** — CPedGroups::ms_groups + membership leader/follower
- **S14** — CGenericGameStorage work-buffer (ptr/pos/size) input identik per sisi
- **S15** — vehicle fixture (posisi/matrix, type +0x734, driver/passenger, handling) — entBuf wave12 diperkaya
- **S16** — anim association list clump (assoc bertipe/id, blend) berujung null
- **S17** — audio entity ped/speech/weapon: Initialise/Terminate aman tanpa device audio hidup
- **S18** — CPickups aPickUps (stride 0x24) + AmmoForWeapon_OnStreet
- **S19** — SurfaceInfos tabel material (stairs/steep-slope) untuk material diseed
- **S20** — CTimer (ms/frame/timestep) tetap + rand() reseeded per sisi

Prioritas state utama: **S2** (intelligence/task-mgr berujung null) membuka keluarga holding/hand-signal/conversation/target; **S4** (weaponinfo+slots) membuka give/clear/delayed/request; **S6** (hierarchy palsu) membuka bone/head/LOS/shoulder; **S8** (self = slot pool asli) syarat ctor/dtor/D0/save-handle; **S3+S13** (player/group) untuk CanBeDeleted/FindTargetPriority/join-group; **S14** work-buffer untuk Save/Load yang belum ada adapter sama sekali.
## Rencana adapter per keluarga (urutan saran)
1. **cop-criminal + emergency-range** (bisa, murni ref/field): ClearCriminalsToKill, SetPartner, Add/RemoveCriminalToKill, InRange. S1,S5,S15,S20.
2. **task-query** (bisa): GetHoldingTask, GetEntityThatThisPedIsHolding, CanThrow..., IsPlaying/StopPlayingHandSignal, PedIsReady/Involved, PedCanPickUpPickUp, CanPlayerStartMission. S1,S2,S3,S9.
3. **weapon-slot** (bisa): GiveWeapon, ClearWeapons, ClearWeapon, GiveDelayedWeapon, RequestDelayedWeapon. S1,S4,S11.
4. **bone-math** (bisa): GetBonePosition, GetTransformedBonePosition, GetHeadAndFootPositions, DoesLOSBulletHitPed, IsPedHeadAbovePos, ShoulderBoneRotation. S1,S6.
5. **save-load** (bisa, belum ada DT): CPed/CPlayerPed Save+Load. S1,S3,S14 (+S8 untuk handle).
6. **field-logic** (bisa): CanBeDeleted, UpdatePosition, SpecialEntityPreCollisionStuff, SetLook, SetWeaponLockOnTarget, CanIKReachThisTarget, FindTargetPriority, ControlButtonSprint. S1,S2,S3,S12,S13,S15,S19,S20.
7. **parsial gate** sesudahnya; **tidak-bisa** jangan dipaksa adapter generik (crash/timeout wave12/13 sudah membuktikan biayanya).

Catatan integrasi untuk integrator: file `.cpp` draft memakai nama grup `pedcore03`; wiring `cases.inc`/CMake/loader adalah file bersama — di luar slice ini. Setiap DT_TEST hanya mencantumkan mangled yang benar-benar dipanggil dua sisi. Return void/ctor tidak dibandingkan (pelajaran wave11). Pointer hasil alokasi pool dibandingkan sebagai kelas/offset slot, bukan alamat.

## Tabel per fungsi (115 baris ledger)
| Alamat | Kelas | Fungsi | Kat | DT ada | Alasan | State |
|---|---|---|---|---|---|---|
| 0x3C5E2C | CPed | `CPed::PedIsReadyForConversation(bool)` | bisa-A/B | - | gate flag/moveState/createdBy + FindTaskByType/GetEventOfType atas task-mgr kosong; wanted player=0 | S1,S2,S3 |
| 0x3C7F24 | CPed | `CPed::PedIsInvolvedInConversation()` | bisa-A/B | - | banding pointer global CPedToPlayerConversations::m_pPed saja | S9 |
| 0x3E4A60 | CPed | `CPed::PedCanPickUpPickUp()` | bisa-A/B | - | abaikan this; FindTaskByType(0x2BD/0x640) di intelligence Players[0] kosong | S2,S3 |
| 0x3E8A00 | CPed | `CPed::CreateDeadPedMoney()` | parsial | - | gate type/createdBy/inVehicle/money<10 bisa; jalur sukses CreateSomeMoney menulis aPickUps | S1,S9,S18 |
| 0x3E8BD8 | CPed | `CPed::CreateDeadPedWeaponPickups()` | parsial | - | senjata kosong->ClearWeapons bisa; jalur penuh weaponinfo+merge aPickUps+GenerateNewOne | S1,S4,S18 |
| 0x4F5B14 | CPed | `CPed::SetupLighting()` | tidak-bisa | - | RW light state: ActivateDirectional/GenerateLights/GetLightingFromCol; tanpa RW+col hidup | S7,S9 |
| 0x4F5BEC | CPed | `CPed::RemoveLighting(bool)` | tidak-bisa | - | RemoveLights/SetAmbientColours/DeActivateDirectional = state lampu RW global | S9 |
| 0x5772C0 | CPed | `CPed::Save()` | bisa-A/B | - | PedSaveStructure::Construct + work-buffer; banding byte buffer (normalisasi handle pool) | S1,S8,S14 |
| 0x577344 | CPed | `CPed::Load()` | bisa-A/B | - | work-buffer input identik -> Extract ke ped; banding jendela ped | S1,S14 |
| 0x577390 | CPlayerPed | `CPlayerPed::Save()` | bisa-A/B | - | seperti CPed::Save + clothes desc di buffer; banding byte | S1,S3,S14 |
| 0x5774B8 | CPlayerPed | `CPlayerPed::Load()` | bisa-A/B | - | work-buffer identik -> extract ped+clothes; banding jendela | S1,S3,S14 |
| 0x593F54 | CCivilianPed | `CCivilianPed::CCivilianPed(ePedType, unsigned int)` | parsial | wave13 | CPed ctor + SetModelIndex + speech Initialise; tergantung fixture ctor/model | S1,S7,S8,S17 |
| 0x593F54 | CCivilianPed | `CCivilianPed::CCivilianPed(ePedType, unsigned int)` | parsial | wave13 | CPed ctor + SetModelIndex + speech Initialise; tergantung fixture ctor/model | S1,S7,S8,S17 |
| 0x593F9C | CCivilianPed | `CCivilianPed::~CCivilianPed()` | parsial | wave13 | tail CPed::~CPed (world remove/pool handle/audio terminate) | S1,S8,S10,S17 |
| 0x593F9C | CCivilianPed | `CCivilianPed::~CCivilianPed()` | parsial | wave13 | tail CPed::~CPed (world remove/pool handle/audio terminate) | S1,S8,S10,S17 |
| 0x593FA0 | CCivilianPed | `CCivilianPed::~CCivilianPed()` | parsial | - | D0: CPed dtor + pool delete; self wajib slot pool ped | S1,S8,S10 |
| 0x593FC4 | CCivilianPed | `CCivilianPed::ProcessControl()` | parsial | wave13 | gate CharCreatedBy==3 return dini bisa; jalur penuh CPed::ProcessControl 1 frame | S1,S2 |
| 0x594024 | CCopPed | `CCopPed::CCopPed(eCopType)` | parsial | wave13 | CPed ctor+SetModelIndex+GiveWeapon/GiveDelayedWeapon+streaming cop model | S1,S4,S7,S8,S17 |
| 0x594024 | CCopPed | `CCopPed::CCopPed(eCopType)` | parsial | wave13 | CPed ctor+SetModelIndex+GiveWeapon/GiveDelayedWeapon+streaming cop model | S1,S4,S7,S8,S17 |
| 0x5941E8 | CCopPed | `CCopPed::~CCopPed()` | parsial | wave13 | wanted RemovePursuitCop + partner/criminal ref + CPed dtor | S1,S3,S5,S8 |
| 0x5941E8 | CCopPed | `CCopPed::~CCopPed()` | parsial | wave13 | wanted RemovePursuitCop + partner/criminal ref + CPed dtor | S1,S3,S5,S8 |
| 0x59424C | CCopPed | `CCopPed::ClearCriminalsToKill()` | bisa-A/B | wave13 | 5 slot criminal: reset field + CleanUpOldReference; timer diseed | S1,S5,S20 |
| 0x5943F8 | CCopPed | `CCopPed::~CCopPed()` | parsial | - | D0: CCopPed dtor + pool delete; self wajib slot pool ped | S1,S3,S8 |
| 0x594464 | CCopPed | `CCopPed::ProcessControl()` | tidak-bisa | wave13 | selalu CPed::ProcessControl + weapon update/speech/LOS kamera | S1,S2,S9 |
| 0x5945F8 | CCopPed | `CCopPed::SetPartner(CCopPed*)` | bisa-A/B | wave13 | Register/CleanUpOldReference m_pPartner saja | S1,S5 |
| 0x594648 | CCopPed | `CCopPed::AddCriminalToKill(CPed*)` | bisa-A/B | wave13 | logika slot/duplikat/health/type murni + ref + field vehicle criminal opsional | S1,S5,S15,S20 |
| 0x5948E8 | CCopPed | `CCopPed::RemoveCriminalToKill(CPed*, int)` | bisa-A/B | wave13 | arg criminal diabaikan; bersihkan slot[index] + ref | S1,S5 |
| 0x594950 | CDummyPed | `CDummyPed::~CDummyPed()` | parsial | - | D0: CDummy dtor + operator delete pool dummy; self wajib slot pool asli (stride 0x60 < sizeof 0x68) | S8 |
| 0x594974 | CEmergencyPed | `CEmergencyPed::CEmergencyPed(unsigned int, unsigned int)` | parsial | wave13 | CPed ctor + SetModelIndex + speech Initialise | S1,S7,S8,S17 |
| 0x594974 | CEmergencyPed | `CEmergencyPed::CEmergencyPed(unsigned int, unsigned int)` | parsial | wave13 | CPed ctor + SetModelIndex + speech Initialise | S1,S7,S8,S17 |
| 0x5949BC | CEmergencyPed | `CEmergencyPed::ProcessControl()` | tidak-bisa | wave13 | CPed::ProcessControl + CWeapon::Update 2x | S1,S2,S4 |
| 0x594A2C | CEmergencyPed | `CEmergencyPed::InRange(CPed*)` | bisa-A/B | wave13 | m_pMyVehicle null=true; else jarak posisi vehicle-ped <=30 (NaN=in-range) | S1,S15 |
| 0x594AA4 | CEmergencyPed | `CEmergencyPed::~CEmergencyPed()` | parsial | - | D0: CPed dtor + pool delete; self wajib slot pool ped | S1,S8,S10 |
| 0x594D1C | CPed | `CPed::CPed(unsigned int)` | parsial | wave12 | audio/IK/intelligence+task pool alloc, acquaintances table, GiveWeapon unarmed, population, cheats, rand | S1,S4,S8,S9,S17,S20 |
| 0x594D1C | CPed | `CPed::CPed(unsigned int)` | parsial | wave12 | audio/IK/intelligence+task pool alloc, acquaintances table, GiveWeapon unarmed, population, cheats, rand | S1,S4,S8,S9,S17,S20 |
| 0x59525C | CPed | `CPed::GiveWeapon(eWeaponType, unsigned int, bool)` | bisa-A/B | wave12 | weaponinfo slot/model diseed; hindari AddWeaponModel via bInVehicle/slot!=current; ammo cap 99999 | S1,S4 |
| 0x59541C | CPed | `CPed::~CPed()` | parsial | wave12 | CWorld::Remove sector, handle pool (self=slot), blip, ClearWeapons, audio terminate, intelligence delete | S1,S4,S8,S10,S17 |
| 0x59541C | CPed | `CPed::~CPed()` | parsial | wave12 | CWorld::Remove sector, handle pool (self=slot), blip, ClearWeapons, audio terminate, intelligence delete | S1,S4,S8,S10,S17 |
| 0x595604 | CPed | `CPed::ClearWeapons()` | bisa-A/B | wave12 | RemoveWeaponModel(-1)/goggles null + Weapon::Shutdown 13 slot + SetCurrentWeapon(unarmed) | S1,S4,S7 |
| 0x5956B0 | CPed | `CPed::~CPed()` | parsial | - | D0: CPed dtor + pool delete; self wajib slot pool ped | S1,S8,S10 |
| 0x595898 | CPed | `CPed::Initialise()` | tidak-bisa | wave12 | CPedType::Initialise membaca DATA\PED.DAT (file game) + alokasi tabel | S9 |
| 0x595998 | CPed | `CPed::SetModelIndex(unsigned int)` | parsial | wave12 | CEntity clump create, anim clump init/frame array, pedstats, AddAnimation, hit-col, UpdateRpHAnim | S1,S6,S7,S16,S20 |
| 0x595BB4 | CPed | `CPed::DeleteRwObject()` | parsial | wave12 | tail CEntity::DeleteRwObject; cabang m_pRwObject=null bisa, destroy clump butuh RW | S1,S7 |
| 0x595CA4 | CPed | `CPed::PositionPedOutOfCollision(int, CVehicle*, bool)` | tidak-bisa | wave12 | LOS world, col-model vehicle, node path ThePaths, FindZCoorForPed | S1,S10,S15 |
| 0x597B04 | CPed | `CPed::UpdatePosition()` | bisa-A/B | wave12 | integrasi heading/velocity murni; ground physical/surface diseed, task swim/jetpack null, timestep tetap | S1,S2,S15,S19,S20 |
| 0x598078 | CPed | `CPed::ProcessBuoyancy()` | parsial | wave12 | gate tidak-di-air bisa; jalur penuh buoyancy/water-level/FX splash/audio/event | S1,S2,S9 |
| 0x598670 | CPed | `CPed::GetTransformedBonePosition(RwV3d&, unsigned int, bool)` | bisa-A/B | wave12 | hierarchy HAnim palsu + matrix array diseed; math transform | S1,S6,S7 |
| 0x598730 | CPed | `CPed::ProcessControl()` | tidak-bisa | wave12 | 1 frame penuh: intelligence, audio service, physics, FX, shadow, weapon | S1,S2,S9 |
| 0x598FA0 | CPed | `CPed::RequestDelayedWeapon()` | bisa-A/B | wave12 | weaponinfo model + ms_aInfoForModel loaded flag + RequestModel/GiveWeapon | S1,S4,S11 |
| 0x599078 | CPed | `CPed::PlayFootSteps()` | parsial | wave12 | assoc list kosong gate; jalur penuh audio event/FX/surface/water | S1,S16,S19 |
| 0x5996DC | CPed | `CPed::ProcessEntityCollision(CEntity*, CColPoint*)` | tidak-bisa | wave12 | ProcessColModels + damage event/calculator + surface; butuh col-model hidup | S1,S7,S19 |
| 0x59AEE4 | CPed | `CPed::GetBonePosition(RwV3d&, unsigned int, bool)` | bisa-A/B | wave12 | hierarchy palsu + matrix array; update=false hindari UpdateRpHAnim | S1,S6,S7 |
| 0x59B0D8 | CPed | `CPed::CanBeDeleted()` | bisa-A/B | wave12 | bInVehicle + group follower (ms_groups) + CharCreatedBy | S1,S3,S13 |
| 0x59B174 | CPed | `CPed::AddWeaponModel(int)` | parsial | wave12 | modelId=-1 gate bisa; jalur penuh CreateInstance clump+frame gunflash+FX | S1,S7 |
| 0x59B2B4 | CPed | `CPed::RemoveWeaponModel(int)` | parsial | wave12 | clump null/model mismatch bisa; destroy clump+FX butuh RW | S1,S7 |
| 0x59B38C | CPed | `CPed::AddGogglesModel(int, bool*)` | parsial | wave12 | CreateInstance clump goggles + modelinfo ref | S1,S7 |
| 0x59B400 | CPed | `CPed::RemoveGogglesModel()` | parsial | wave12 | clump null bisa; destroy+removeRef butuh clump asli | S1,S7 |
| 0x59B62C | CPed | `CPed::GiveDelayedWeapon(eWeaponType, unsigned int)` | bisa-A/B | wave12 | field delayed + DropEntity gate task-hold null + RequestDelayedWeapon | S1,S2,S4,S11 |
| 0x59B6BC | CPed | `CPed::DropEntityThatThisPedIsHolding(unsigned char)` | parsial | wave12 | tanpa holding-task gate bisa; jalur penuh DropEntity+CWorld::Remove | S1,S2,S10 |
| 0x59B998 | CPed | `CPed::ClearWeapon(eWeaponType)` | bisa-A/B | wave12 | weaponinfo slot + Shutdown + SetCurrentWeapon bila current | S1,S4 |
| 0x59BBC4 | CPed | `CPed::ReplaceWeaponWhenExitingVehicle()` | parsial | wave12 | player+stored-weapon cabang bisa; cabang NPC AddWeaponModel clump | S1,S3,S4,S7 |
| 0x59BCB0 | CPed | `CPed::DoGunFlash(int, bool)` | parsial | wave12 | clump/frame null=false bisa; jalur penuh RwMatrixRotate frame + rand | S1,S7,S20 |
| 0x59BD58 | CPed | `CPed::SetGunFlashAlpha(bool)` | parsial | wave12 | frame null gate bisa; jalur penuh atomic alpha via frame object | S1,S7 |
| 0x59BE2C | CPed | `CPed::ResetGunFlashAlpha()` | parsial | wave12 | frame/object null gate bisa; jalur penuh SetComponentAtomicAlpha | S1,S7 |
| 0x59BF84 | CPed | `CPed::ShoulderBoneRotation(RpClump*)` | bisa-A/B | wave12 | math Euler/matrix atas hierarchy palsu + matrix array | S1,S6 |
| 0x59C240 | CPed | `CPed::PreRender()` | tidak-bisa | wave12 | tail PreRenderAfterTest (render/shadow/FX) | S1,S6,S7 |
| 0x59C254 | CPed | `CPed::PreRenderAfterTest()` | tidak-bisa | wave12 | shadow, clothes scale tulang, wind, blood/FX, col-model skinned | S1,S6,S7,S9 |
| 0x59D3B8 | CPed | `CPed::Render()` | tidak-bisa | wave12 | RW render-state + RpClumpRender + vision FX + jetpack render | S1,S7,S9 |
| 0x59D75C | CPed | `CPed::SpecialEntityPreCollisionStuff(CPhysical*, bool, bool&, bool&, bool&, bool&)` | bisa-A/B | wave12 | logika flag entity/attach/vehicle murni; task climb null | S1,S2,S15 |
| 0x59DB98 | CPed | `CPed::SetLook(CEntity*)` | bisa-A/B | wave12 | ref look-entity + look timer/heading; CTimer diseed | S1,S5,S20 |
| 0x59DD90 | CPed | `CPed::Teleport(CVector, unsigned char)` | parsial | wave12 | flush intelligence + CWorld Remove/Add sector lists | S1,S2,S10 |
| 0x59E630 | CPed | `CPed::AttachPedToEntity(CEntity*, CVector, unsigned short, float, eWeaponType)` | parsial | wave12 | ref attach + weapon/camera mode + PositionAttachedPed matrix | S1,S4,S5,S9 |
| 0x59EAEC | CPed | `CPed::AttachPedToBike(CEntity*, CVector, unsigned short, float, float, eWeaponType)` | parsial | wave12 | tail AttachPedToEntity | S1,S4,S5,S9 |
| 0x59EB30 | CPed | `CPed::DettachPedFromEntity()` | parsial | wave12 | attach null gate; jalur penuh BlendAnimation+stored weapon+clear target | S1,S4,S16 |
| 0x59EC4C | CPed | `CPed::Undress(char*)` | parsial | wave12 | RequestSpecialModel streaming + CWorld::Remove + DeleteRwObject | S1,S10,S11 |
| 0x59ECA0 | CPed | `CPed::Dress()` | parsial | wave12 | CWorld::Add + SetModelIndex clump | S1,S7,S10 |
| 0x59ED00 | CPed | `CPed::GetHoldingTask()` | bisa-A/B | wave12 | FindActiveTaskByType 0x133/134/135 atas task-mgr berujung null | S1,S2 |
| 0x59ED54 | CPed | `CPed::GetEntityThatThisPedIsHolding()` | bisa-A/B | wave12 | holding task palsu dgn lane entity / tanpa task | S1,S2 |
| 0x59EDD0 | CPed | `CPed::CanThrowEntityThatThisPedIsHolding()` | bisa-A/B | wave12 | turunan GetHoldingTask + flag task | S1,S2 |
| 0x59EE30 | CPed | `CPed::GiveObjectToPedToHold(int, unsigned char)` | parsial | wave12 | object pool alloc+ctor model + CWorld::Add + hold-task alloc/secondary | S1,S2,S8,S10 |
| 0x59F2F0 | CPed | `CPed::IsPlayingHandSignal()` | bisa-A/B | wave12 | FindActiveTaskByType(0x1AA) task-mgr diseed | S1,S2 |
| 0x59F318 | CPed | `CPed::StopPlayingHandSignal()` | bisa-A/B | wave12 | task palsu recording MakeAbortable; banding panggilan+state | S1,S2 |
| 0x59F368 | CPed | `CPed::GetWalkAnimSpeed()` | parsial | wave12 | tanpa assoc gate; jalur penuh anim association+hierarchy uncompress | S1,S16 |
| 0x59F3EC | CPed | `CPed::SetWeaponLockOnTarget(CEntity*)` | bisa-A/B | wave12 | ref lock-on/magnetize + intelligence in-car check | S1,S2,S5 |
| 0x59F4C4 | CPed | `CPed::GetHeadAndFootPositions(CVector&, CVector&, bool)` | bisa-A/B | wave12 | hierarchy palsu matrix array tulang kepala/kaki | S1,S6,S7 |
| 0x5A6038 | CPed | `CPed::DoesLOSBulletHitPed(CColPoint&)` | bisa-A/B | wave12 | hierarchy palsu + colpoint input; math jarak tulang | S1,S6 |
| 0x5A60F0 | CPed | `CPed::IsPedHeadAbovePos(float)` | bisa-A/B | wave12 | hierarchy palsu posisi kepala vs z | S1,S6 |
| 0x5A6194 | CPed | `CPed::KillPedWithCar(CVehicle*, float, bool)` | tidak-bisa | wave12 | damage calculator/event, audio, pad shake, report crime, bonnet | S1,S2,S15 |
| 0x5A6E7C | CPed | `CPed::RemoveWeaponAnims(int, float)` | parsial | wave12 | assoc kosong gate; jalur penuh BlendAnimation clump | S1,S7,S16 |
| 0x5C0BAC | CPlayerPed | `CPlayerPed::CPlayerPed(int, bool)` | parsial | wave12 | CPed ctor+player-data alloc+group add+stats modifier+SetInitialState/SetModelIndex | S1,S3,S7,S8,S13 |
| 0x5C0BAC | CPlayerPed | `CPlayerPed::CPlayerPed(int, bool)` | parsial | wave12 | CPed ctor+player-data alloc+group add+stats modifier+SetInitialState/SetModelIndex | S1,S3,S7,S8,S13 |
| 0x5C0D50 | CPlayerPed | `CPlayerPed::SetInitialState(bool)` | parsial | wave12 | flush intelligence, remove anim assoc, task alloc, player-data, group | S1,S2,S3,S8,S16 |
| 0x5C0EFC | CPlayerPed | `CPlayerPed::~CPlayerPed()` | parsial | wave12 | group remove + player-data + CPed dtor | S1,S3,S8,S13 |
| 0x5C0EFC | CPlayerPed | `CPlayerPed::~CPlayerPed()` | parsial | wave12 | group remove + player-data + CPed dtor | S1,S3,S8,S13 |
| 0x5C0FB0 | CPlayerPed | `CPlayerPed::~CPlayerPed()` | parsial | - | D0: CPlayerPed dtor + pool delete; self wajib slot pool ped | S1,S3,S8 |
| 0x5C0FD4 | CPlayerPed | `CPlayerPed::SetupPlayerPed(int)` | parsial | wave12 | statik: pool alloc+ctor+Players[id]+CWorld::Add | S3,S8,S10 |
| 0x5C1140 | CPlayerPed | `CPlayerPed::DeactivatePlayerPed(int)` | parsial | wave12 | CWorld::Remove(Players[id]) sector lists | S3,S10 |
| 0x5C1158 | CPlayerPed | `CPlayerPed::ReactivatePlayerPed(int)` | parsial | wave12 | CWorld::Add(Players[id]) sector lists | S3,S10 |
| 0x5C1170 | CPlayerPed | `CPlayerPed::SetRealMoveAnim()` | tidak-bisa | wave12 | anim assoc/blend + pad aim + TestSphereAgainstWorld + stats sprint | S1,S12,S16 |
| 0x5C1FC4 | CPlayerPed | `CPlayerPed::CanPlayerStartMission()` | bisa-A/B | wave12 | coop global + task secondary + event group + alive/control field | S1,S2,S9 |
| 0x5C2088 | CPlayerPed | `CPlayerPed::ProcessControl()` | tidak-bisa | wave12 | 1 frame player penuh: pad, wanted, weapon, camera, group, breath | S1,S2,S3,S12 |
| 0x5C37E0 | CPlayerPed | `CPlayerPed::ProcessAnimGroups()` | parsial | wave12 | anim group/weapon/balaclava + streaming anim block request | S1,S4,S11,S16 |
| 0x5C40EC | CPlayerPed | `CPlayerPed::ReApplyMoveAnims()` | parsial | wave12 | assoc list palsu; AddAnimation bila assoc hilang | S1,S16 |
| 0x5C4314 | CPlayerPed | `CPlayerPed::MakeChangesForNewWeapon(int)` | parsial | wave12 | tail versi eWeaponType dari slot current | S1,S4 |
| 0x5C43FC | CPlayerPed | `CPlayerPed::MakeChangesForNewWeapon(eWeaponType)` | parsial | wave12 | camera weapon mode/crosshair + assoc 0xE0 + SetCurrentWeapon | S1,S4,S9,S16 |
| 0x5C4F90 | CPlayerPed | `CPlayerPed::CanIKReachThisTarget(CVector, CWeapon*, bool)` | bisa-A/B | wave12 | targetTooFarBelow: posisi+weapon type murni | S1,S4 |
| 0x5C51B0 | CPlayerPed | `CPlayerPed::DisplayTargettingDebug()` | tidak-bisa | wave12 | font print + CalcScreenCoors + scan ped pool; tanpa gate debug di badan | S1,S8,S9 |
| 0x5C597C | CPlayerPed | `CPlayerPed::FindTargetPriority(CEntity*)` | bisa-A/B | wave12 | type entity/health/vehicle/group/task 1000/0x44D murni | S1,S2,S13,S15 |
| 0x5C623C | CPlayerPed | `CPlayerPed::HandleTapToTarget(float, float, bool)` | tidak-bisa | wave12 | scan object world (sprayable) + weapon/camera lock-on | S1,S4,S10 |
| 0x5C6BE0 | CPlayerPed | `CPlayerPed::HandleMeleeTargeting()` | parsial | wave12 | scan target pool + weapon skill + lock-on; subset tanpa target bisa | S1,S4,S8 |
| 0x5C7AD4 | CPlayerPed | `CPlayerPed::SetPlayerMoveBlendRatio(CVector*)` | parsial | wave12 | field blend + tail SetRealMoveAnim anim/pad | S1,S12,S16 |
| 0x5C7E00 | CPlayerPed | `CPlayerPed::MakeThisPedJoinOurGroup(CPed*)` | parsial | wave12 | group membership/event/radar blip/stats/speech/task be-in-group | S1,S2,S3,S8,S13 |
| 0x5C86B8 | CPlayerPed | `CPlayerPed::ControlButtonSprint(eSprintType)` | bisa-A/B | wave12 | pad sprint diseed + sprint energy + tanpa vehicle; hasil float | S1,S3,S12 |
| 0x67E79C | CPed | `CPed::DeadPedMakesTyresBloody()` | parsial | - | repeat-sector kosong gate + scan-code; jalur penuh daftar vehicle sector | S1,S10,S15 |
| 0x67E8F4 | CPed | `CPed::MakeTyresMuddySectorList(CPtrList&)` | parsial | - | ptr-list vehicle diseed bisa sebagian; modelinfo col roda+audio+pad shake | S1,S7,S15 |

Mangled persis per baris ada di ledger; alias C1/C2 dan D1/D2 berbagi alamat+kategori, D0 diklasifikasikan terpisah di tabel (demangled sama, mangled `...D0Ev`).
