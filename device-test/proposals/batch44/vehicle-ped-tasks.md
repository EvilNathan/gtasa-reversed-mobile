# Batch44 — triase crash vehicle/ped/tasks + fix akar terbesar (ctor/dtor vehicle)

HEAD `fada80a`, verified 14.679/18.265. Sumber: jsonl batch43
(`~/workspace/gtasa-results/2026-12-21-batch43/`), ledger, source
reversed, disasm lib asli (llvm-objdump NDK, hanya baca).
Label: TERAMATI = jsonl/source/disasm dibaca; INFERENSI = deduksi;
BELUM TERBUKTI = butuh rerun perangkat. File diubah:
`device-test/native/tests/test_wave14.cpp` + file ini.
Tidak commit/push/run perangkat; file bersama/ledger/samptest
tidak disentuh. **cases.inc wajib regen integrator** (43 case
`_y` baru) sebelum rerun. Tidak ada klaim verified.

## 1. Angka batch43 (TERAMATI)

| Grup | Case | Pass/Fail/Crash/Timeout | Simbol | Reversed never-pass | Case mereka |
|---|---:|---|---:|---:|---:|
| vehicle_wave14 | 887 | 282/49/556/0 | 412 | 146 | 584 (546 crash, 38 fail) |
| ped_wave13 | 602 | 386/19/192/5 | 351 | 95 | 200 (184 crash, 16 fail) |
| tasks_wave11 | 731 | 369/11/343/8 | 326 | 15 | 75 (71 crash, 4 fail) |

Crash di luar reversed-never adalah varian generik simbol yang
sudah verified lewat varian kaya (veto sudah diterapkan batch43;
sisa veto-blocked reversed: 1 simbol vehicle, fail `_w`/`_x`).

## 2. Kelompok akar (reversed never-pass)

### vehicle_wave14 (146)
- **Ctor/dtor/DeleteRwObject: 43** (20 ctor subclass + 22 dtor +
  `CVehicle::DeleteRwObject`; `CVehicle` ctor C1/C2 fail-diff,
  bukan crash, tidak termasuk). Crash semua varian base/`_v`/`_w`/`_x`.
  Akar terbukti §3 — **ini yang diperbaiki**.
- ProcessControl/ProcessControlCollisionCheck/Inputs: 14;
  PreRender/Render/SetupRender/ResetAfterRender: 14;
  Teleport/BlowUpCar: 8; ProcessAI/generation/UpdateHelis: 6.
  Callee bersama (disasm PLT): `CPad::GetPad`, `FindPlayerPed`,
  `CWorld::Add/Remove`, `CShadows::StoreShadowForVehicle`,
  `RwRenderStateSet`, `CExplosion::AddExplosion` — state
  world/render/audio hidup, belum ada lane kosong terbukti.
- Sisa 60: SetupSuspensionLines ×5, ProcessEntityCollision ×4,
  ProcessDrivingAnims ×4, upgrade atomics ×6
  (Add/Remove/Create/Replacement), lampu ×3, winch ×2,
  search-light ×3, PlaceOnRoadProperly ×2, SetUpWheelColModel ×2,
  kereta ×2, sisanya tunggal (fail-diff murni: UpdateWheelMatrix,
  DoHead/TailLightEffect, ProcessBikeWheel, ProcessBoatControl,
  CBike/CQuadBike ProcessControlInputs, CHeli::PreRender,
  FlyingControl `_x`).

### ped_wave13 (95)
- Clothes/RW: CClothesBuilder 25 + CClothes 6 + callback RW 6 +
  TryClothes 1 = 38. Callee: `RpClumpForAllAtomics`,
  `RwRasterLock/Unlock`, `RpSkinGeometryGetSkin`,
  `RpHAnimIDGetIndex` — raster/geometry/skin hidup.
- Ped subclass ctor/dtor/ProcessControl: 13 (Civilian 5, Cop 5,
  Emergency 3). Akar sekeluarga vehicle §3a: `CPed::SetModelIndex`
  memanggil `RpAnimBlendClumpInit(m_pRwObject)` +
  `RpAnimBlendClumpFillFrameArray` + `AddAnimation` tanpa
  null-check (TERAMATI Ped.cpp), dan CreateInstance fixture
  return nullptr; tapi lane ped jauh lebih berat (anim blend,
  hit-col-model, speech initialise) — tidak dikerjakan ronde ini.
- CPedIK 6 (frame hierarchy), CPedGeometryAnalyser 5 (fail-diff
  `_x`: ComputeEntityHitSide orig=2 rev=-1 ×2,
  ComputeRouteRoundEntityBoundingBox orig=2 rev=-1 ×2,
  GetIsLineOfSightClear orig=-1 rev=1 — kandidat bug badan,
  belum dibuktikan disasm), decision-maker/file-loader 6,
  CPedGroupPlacer 4, attractor/manager/shelter 6 (fail-diff aux
  SArray @12436 orig=00 rev=ff), CPedType/Stats 4,
  CPedDebugVisualiser 3, sisanya tunggal.
- Noise: case grup `ped_w13_21` fail (8 klaim allocator) —
  semua 8 simbol sudah verified dari case lain, dan klaimnya
  tidak cocok entry yang dijalankan (klaim SitInLeaderCar,
  yang jalan Chat::AllocateDefaultTasks). Tidak membuka simbol;
  dibiarkan, dicatat saja.

### tasks_wave11 (15)
- Geometri pintu mobil: CCarEnterExit 3 + GoToCarDoor/
  CarGoToPointNearDoor/LineUpPedWithCar/HitPedWithCar/
  WalkRoundCar(fail) — 4 di antaranya sudah fail (bukan crash)
  di `_w` (diff ent/aux/ped, ComputeEvasiveStepMoveDir
  orig=1 rev=0): lane `_w` menembus crash, sisa diff geometri.
- Player control: CTaskSimplePlayerOnFoot 3 + JetPack 1
  (callee `CPlayerPed::GetPadFromPlayer`, `CPad::GetTarget`,
  `CWeaponInfo::GetWeaponInfo` — pad/weapon state).
- Anim: RunNamedAnim FinishRunAnimMovePedCB, Fight StartAnim,
  Swim CreateFxSystem; route: FollowPointRoute/FollowNodeRoute;
  GangFollower CalculateOffsetPosition (fail-diff).

## 3. Akar terbesar terbukti + fix (vehicle ctor/dtor, 43 simbol)

TERAMATI:
- (a) Ctor subclass → `SetModelIndex` virtual →
  `SetupModelNodes()` → `CClumpModelInfo::FillFrameArray(
  m_pRwObject, m_aCarNodes)` tanpa null-check
  (Automobile.cpp:343-353; Bike/Boat/Train sama).
  `m_pRwObject` diisi `CEntity::CreateRwObject` dari
  `model->CreateInstance()` virtual; fixture menaruh
  generic vtable (semua slot return 0) di entBuf, jadi
  CreateInstance = nullptr dan FillFrameArray deref
  `clump->frame` di null+8 (`RwFrameForAllChildren`
  orig 0x26FFCC: `ldr x0,[x20,#176]`).
- (b) `CVehicle::DeleteRwObject` orig 0x6A569C:
  `ldr x0,[x19,#32]` (m_pRwObject) **tanpa cbz**, langsung
  `bl RpClumpForAllAtomics`, lalu tail-call
  `CEntity::DeleteRwObject`. Fixture runEntry justru
  men-null-kan m_pRwObject untuk entry dtor/DeleteRwObject,
  jadi semua 22 dtor + DeleteRwObject crash di titik itu.
- Ekor yang ikut deref tanpa null-check: CreateRwObject →
  `GetFirstAtomic` + `IsCBPCPipelineAttached(atomic)`
  (geometry atomic+0x30), `CTxdStore::AddRef/RemoveRef`
  (`ms_pTxdPool->m_pObjects[slot].refCount++/--`),
  `CAEVehicleAudioEntity::Initialise` →
  `RequestBankSlot` → `AEAudioHardware.LoadSoundBank`
  kecuali semua dummy slot terpakai (return -1) atau
  bank -1/0x81. Plugin offset extra-vert-colour = -1
  (tidak terdaftar) di kedua lib (TERAMATI .data orig
  0x85EBB8 = -1; rev init -1).
- Slot CreateInstance 11/12 TERAMATI dari relokasi vtable
  `CVehicleModelInfo` orig (address point 0x82F3B0).
- FillFrameArray menulis `frames[id]` tanpa cek batas:
  id fixture 1..24 meluber dari m_aBikeNodes[10]/
  m_aBoatNodes[12]/m_aTrainNodes[17].

Fix (mode-4 `_y` di atas `_x`, hanya 43 entry itu; varian lama
tidak disentuh):
- Vtable model-info palsu: slot 11/12 return clump fixture
  sisi yang sedang jalan, slot lain generic 0.
- Clump ctor: tipe 2, frame node 0, satu atomic
  (geometry cl+0x180, inClumpLink atomic+0x60) supaya ekor
  CreateRwObject aman; hierarchy id di-cap per ukuran array
  node kelas; lane disk CMonsterTruck
  (`m_useDisksNotLines=1`, jangan Free array fixture).
- Dummy-engine slots semua NumberOfUsers=1 →
  RequestBankSlot return -1, tanpa sentuh hardware audio.
- Pool CTxdStore palsu (aux+0x3C00, TxdDef refCount 10) +
  plugin offset extra-vert-colour 0xA8 (lane null di
  geometry view), keduanya hanya mode ≥4 (seed 25/26).
- Dtor/DeleteRwObject: lane clump kosong — m_pRwObject
  non-null, atomic list kosong, type byte 0 supaya
  `CEntity::DeleteRwObject` tidak RpClumpDestroy memori
  fixture (destroy clump hidup tetap BELUM TERBUKTI;
  RpClumpDestroy menyentuh RwEngineInstance yang null di
  proses test).

## 4. Perkiraan terbuka + risiko

- Terbuka bila `_y` pass: sampai **43 simbol** vehicle
  (20 ctor + 22 dtor + DeleteRwObject). BELUM TERBUKTI —
  sesudah akar ini masih ada ekor ctor/dtor lain yang baru
  terlihat di rerun (ChooseVehicleColour, SetupSuspensionLines
  heli/plane/monster/trailer/quad/bike, ClearBlipForEntity,
  RideAnimData dtor, diff retained-seed ala CVehicle ctor).
  Perkiraan jujur: sebagian besar crash-nya hilang; pass
  penuh tergantung diff ekor itu.
- Risiko: `g_fakeClump` global per-sisi (sisi jalan
  sekuensial, pola sama dengan fixture lain); entBuf vtable
  berubah hanya mode 4; glob baru hanya disemai/disnapshot
  mode ≥4, jadi case lama tidak berubah perilakunya.
- Rerun diminta: regen cases.inc, run vehicle_wave14 penuh
  (887 + 43 `_y`), perhatikan khusus 43 case `_y` dan apakah
  case lama berubah status. Ped/tasks tidak diubah ronde ini.

## 5. Cek (TERAMATI)

- NDK `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -fsyntax-only` bersih untuk test_wave14.cpp.
- Diff hanya test_wave14.cpp (+415 baris) + file ini;
  perubahan worker lain di tree tidak disentuh.
