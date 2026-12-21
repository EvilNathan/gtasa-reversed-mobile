# Proposal batch59-next — EVENTS + TASKS + AI/Population (pemetaan)

- Basis: HEAD `6a89b52` (batch57, verified 15.566/18.265),
  `docs/PROGRESS.md` + `ledger/functions-arm64.csv` +
  `device-test/native/cases.inc` (15.232 case) dihitung ulang
  read-only untuk dokumen ini.
- Sisa `reversed`: **Events 57** (36.364 byte) + **Tasks 32**
  (28.300 byte) + **AI/Population 11** (2.416 byte) = **100
  baris ledger / 67.080 byte**.
- **Semua 100 sudah diklaim** case aktif di `cases.inc`
  (TERAMATI, parse kSyms→kCases): tidak ada yang belum
  terklaim. Masalahnya bukan adapter baru dari nol, melainkan
  case lama yang tidak pernah pass (crash/fail) + veto
  `apply_verified.py --veto` (pass di satu case, crash/fail
  di case pengklaim lain = tertahan).
- Slice ini **tidak mengklaim verified**, tidak edit
  source/test/ledger, tanpa commit/push/perangkat. Verified
  hanya naik sesudah rerun A/B perangkat + veto integrator.
  Target terkunci tetap `12527bfd…` per `AGENTS.md`/
  `docs/TARGET.md`; tidak diubah dokumen ini.
- Label: TERAMATI = parse/baca langsung; INFERENSI =
  penilaian dari badan source/adapter; BELUM TERBUKTI =
  butuh run perangkat/qemu.

## 1. Peta cluster → adapter existing

### Events 57

| Cluster | n | Adapter / grup / case | Pola |
|---|---:|---|---|
| E1 Compute* kecil | 23 | `test_wave25.cpp` grup `events`, **1 case** `events_compute_simple` | fixture handler/ped/intel/event crafted + fake task pool stride 0xA8; ctor task asli jalan |
| E2 fclass | 4 | grup `fclass`: `events_object_collision` (2), `events_danger`, `events_ped_friend` | draft fclass |
| E3 Compute* menengah-besar | 28 | `test_wave92–97.cpp` grup `wave92..97`, 1 case/simbol (`w92_ev_*` … `w97_ev_*`) | GOT-recorder: sink ctor/audio/IK/group/wanted diganti perekam preset di kedua DSO, global dialihkan ke storage fabrikasi |
| E4 ScriptCommand | 1 | `save_wave15` `save_w15_8_5{,_v,_w}` (372 B) | generik save |
| E5 SetPedSafePosition | 1 | `test_wave85.cpp` `w85_safe_position` (1.092 B) | khusus KnockOffBike |

Isi E1 (semua ≤276 B kecuali PedToChase 176): AreaCodes,
CarUpsideDown, ChatPartner, CreatePartnerTask, Death (72),
DontJoinGroup (52), FireNearby, InWater (48), InteriorUseInfo,
LowHealth, OnEscalator, OnFire, PassObject, PedSoundQuiet,
PedThreatBadlyLit, PedToChase, PlayerWantedLevel,
ReallyLowHealth, SeenCop, SexyPed, SignalAtPed, VehicleDied,
VehicleToSteal.
E2: ObjectCollision (140) + ObjectCollisionPassive (136),
Danger (236), PedFriend (276).
E3 per wave: 92 = Attractor, VehiclePotentialPassiveCollision,
LowAnger, HighAnger, WaterCannon (5 dari 8; Flee/CopCar/
SexyVehicle **sudah verified** — pola GOT-recorder terbukti
sebagian, TERAMATI dari ledger); 93 = ShotFiredWhizzedBy,
Revive, PotentialPedCollide, DeadPed; 94 = PedEnteredVehicle,
Special, VehicleOnFire, VehicleDamage, ShotFired; 95 =
VehicleCollision, BuildingCollision, GunAimedAt,
PlayerCollisionWithPed, KnockOffBike; 96 = DraggedOutCar,
PedCollisionWithPlayer, VehiclePotentialCollision, PedThreat,
Damage (2.504, 4 arg); 97 = EditableResponse::
ComputeResponseTaskOfType (212), Damage::ComputeDeathAnim
(1.216), Damage::ComputeDamageAnim (2.408),
PedCollisionWithPed (2.732, terbesar Events).

### Tasks 32

| Cluster | n | Adapter | Catatan |
|---|---:|---|---|
| T1 generik wave10 | 11 | `tasks_wave10`, 9 varian/simbol (`_e/_s/_p` + `_y/_z/_w` × i1/i2) = 99 case | fixture kurasi wave10 (pool, modelInfo, clump/assoc, IK, streaming) |
| T2 generik wave11 | 15 | `tasks_wave11`, 5 varian/simbol (base/`_s/_p/_v` laneMode 1-3 + `_w` laneMode 4) = 75 case | driver ABI generik + wSeed |
| T3 dtor | 6 baris / 4 badan | `wave111` D1/D2 (2 case) + `batch2_small`/`batch_small` D0 | PlayHandSignalAnim D1/D2 alias 0x5D889C (308) + D0 36; ProstituteSolicit D1/D2 alias 0x62FAF0 (104) + D0 112 |

T1: CarSetPedInAsPassenger/Out/InAsDriver ProcessPed (996/
728/1.180), KillPedWithCar (1.276), PlayHandSignalAnim::
StartAnim (568), UseGun::AimGun (1.936), GangDriveBy::FireGun
(1.280), LeaveCarAsPassengerWait::SetPedInZerothPassengerSeat
(144), DoHandSignal (236), GoTo::SetUpIK (472),
Swim::ApplyRollAndPitch (240).
T2: RunNamedAnim::FinishRunAnimMovePedCB (136),
GoToCarDoor::ComputeRouteToDoor (576), CarGoToPointNearDoor::
ComputeTarget (124), CarEnterExit GetNearestCarPassengerDoor
(1.348)/SetAnimOffset (820)/SetPedInCarDirect (564),
UtilityLineUpPedWithCar (3.820), HitPedWithCar::
ComputeEvasiveStepMoveDir (140), FollowPointRoute::
CalcBlendRatio (444), FollowNodeRoute::ComputeRoute (272),
JetPack::ProcessControlInput (1.904), PlayerOnFoot
ProcessPlayerWeapon (6.128, terbesar Tasks)/PlayIdleAnimations
(684)/PlayerControlZelda (1.212), Swim::CreateFxSystem (100).

Data run terakhir yang menyentuh cluster ini (TERAMATI):
batch43 `tasks_wave11.jsonl` — ke-15 simbol T2 crash di
base/`_s/_p/_v`; di `_w` (laneMode 4) 4 berubah jadi **fail**
(ComputeRouteToDoor, GetNearestCarPassengerDoor,
LineUpPedWithCar, ComputeEvasiveStepMoveDir), 11 tetap crash.
Batch44–57 hanya menjalankan hud/ped/vehicle/coremath/library/
wave15/wave23: **Events, AI, tasks_wave10, wave92–97, wave111
tidak di-rerun** sejak era wave-nya (verified saat itu
12.636), padahal ±2.900 verified naik sesudahnya dari fix
source/fixture lain. INFERENSI: sebagian dari 100 ini mungkin
sudah pass apa adanya; peta crash/fail segar belum ada.

### AI/Population 11

| Cluster | n | Adapter |
|---|---:|---|
| A1 CCarCtrl | 10 | `test_wave18.cpp` grup `weapon_ai`, **1 case** `carctrl_ai_pure` |
| A2 ManageDummy | 1 | `test_wave71.cpp` `w71_manage_dummy` (192 B) |

A1: StopCarIfNodesAreInvalid (168), TestCollisionBetween2
MovingRects_OnlyFrontBumper (380) + TestCollisionBetween2
MovingRects (652), SwitchVehicleToRealPhysics (52),
SlowCarDownForObject (240), IsAnyoneParking (140),
ThisVehicleShouldTryNotToTurn (96), FindGhostRoadHeight
(256), FindMaxSteerAngle (68), FindPercDependingOnDistToLink
(172). Source semua di `source/game/Vehicles/CarCtrl.cpp`
(4.545 baris), ManageDummy di `source/game/Peds/Population.cpp`.

## 2. Akar masalah per cluster (hipotesis berlabel)

1. **Case bundel = satu crash memblokir semua** (TERAMATI
   struktur): E1 23 simbol/1 case dan A1 10 simbol/1 case.
   Preseden wave11 r11: case bundel buruk dipecah per simbol
   (318 singleton) supaya crash hanya memblokir dirinya.
   Selama bundel, tidak bisa tahu simbol mana yang crash,
   mana yang sudah pass — dan veto menahan semuanya.
2. **E1 ctor asli tanpa perekam** (INFERENSI dari badan
   `EventHandler.cpp`): respon kecil = `NewTask(size)` dari
   pool + ctor task asli (mis. Death→CTaskSimpleDead,
   InWater→CTaskComplexInWater, OnEscalator menimpa vtable
   `g_VtblOnEscalator+0x10`). Fixture wave25 memasang pool
   palsu tapi membiarkan ctor/chain-nya menyentuh global
   ped/intel/task-manager/model yang tidak di-seed. Pola
   yang terbukti jalan untuk keluarga ini adalah
   GOT-recorder wave92 (3/8 verified), bukan fixture polos.
3. **E3 sisa = cabang dalam** (INFERENSI): perekam sudah
   menutup sink permukaan; sisa 28 adalah yang badannya
   ≥716 B (kecuali wave92/93 kecil) — cabang intel/group/
   wanted/IK/audio/player yang preset perekamnya belum
   mencakup semua jalur, atau perbandingan state sesudah
   mutasi perekam. Perlu triase per case dari hasil rerun
   segar (crash PC / firstFail), bukan tebakan.
4. **T1/T2 fixture generik mentok di state hidup**
   (TERAMATI dari header wave10/11 + batch43): self pola
   int-kecil + fixture kurasi menjalankan gate keadaan-kosong;
   badan yang butuh anim clump/assoc asli, vehicle door/model
   structure, route/node graph, pad/player weapon state
   crash di semua lane. `_w` mengubah 4 jadi fail = fixture
   lebih dalam memang menggerakkan jarum (preseden ped
   mode10→15, hud mode→20, vehicle mode→14 di batch58:
   varian mode baru hanya untuk case crash, case pass tidak
   disentuh).
5. **T3 dtor** (TERAMATI header wave11): PlayHandSignalAnim
   dtor membaca array global `ms_modelInfoPtrs`,
   ProstituteSolicit dtor memanggil `FindPlayerPed(-1)`
   sedangkan fixture player indeks 0. Wave111 sudah membuat
   adapter khusus; belum ada hasil run-nya di batch44–57.
6. **A1 murni tapi bundel + fixture kendaraan tipis**
   (INFERENSI): TestCollision* butuh matrix/colmodel kedua
   kendaraan, FindGhostRoadHeight/StopCarIfNodesAreInvalid
   butuh node/pathfind state, IsAnyoneParking memindai pool
   kendaraan. Semua kecil (≤652 B) dan deterministik —
   kandidat termurah sesudah dipecah.

## 3. Rencana fix (urutan pengerjaan)

**Langkah 0 — rerun segar dulu (integrator/perangkat, tanpa
edit):** grup `events`, `fclass`, `wave85`, `wave92`–`wave97`,
`weapon_ai`, `wave71`, `wave111`, `tasks_wave10`,
`tasks_wave11`, `save_wave15`. Alasan: data terakhir cluster
ini dari era verified 12.636 (tasks_wave11: batch43);
fix source batch44–58 (Ped/Vehicle/HUD/Core) bisa sudah
mengubah hasil. Output yang dibutuhkan per case:
pass/fail/crash/timeout + firstFail. Tanpa ini, urutan di
bawah adalah INFERENSI.

**Langkah 1 — pecah case bundel (mekanis, tanpa ubah
semantik):**
- E1 `events_compute_simple` → 23 case singleton
  `events_compute_<nama>` (driver sama, entries dipisah).
- A1 `carctrl_ai_pure` → 10 case singleton `weapon_ai_<nama>`.
- Regen `cases.inc` oleh integrator. Ini saja bisa
  melepaskan simbol yang sebenarnya sudah pass.

**Langkah 2 — AI dulu (11, termurah):** fixture kendaraan
per sisi (matrix + colmodel + pool kendaraan untuk
IsAnyoneParking, node/link stub untuk FindPerc/StopCar/
GhostRoad). Target: A1 10 + A2 ManageDummy. Ukuran total
hanya 2.416 byte; tidak ada dependensi anim/audio/GL.

**Langkah 3 — E1+E2+E4 via port GOT-recorder wave92
(28 simbol kecil):** ganti ctor task asli dengan perekam
preset (arena slot berurutan, log sink dibandingkan),
seed global yang dibaca badan kecil. Preseden: 3/8 wave92
verified dengan pola ini. E4 ScriptCommand (372) ikut
cluster ini, pensiunkan varian generik save_wave15-nya
bila case baru pass (veto retirement seperti batch43/58:
hapus varian crash lama hanya sesudah varian baru pass di
run yang sama).

**Langkah 4 — T3 dtor (6 baris):** seed `ms_modelInfoPtrs`
kedua sisi + `FindPlayerPed(-1)` mengembalikan fixture
player (atau GOT-patch FindPlayerPed). D1/D2 satu badan
alias: klaim keduanya dari case yang sama seperti wave111;
D0 tetap case terpisah. Kecil, tapi bergantung hasil
rerun wave111 di langkah 0.

**Langkah 5 — Tasks per sub-cluster fixture (T1+T2, 26):**
varian mode baru (laneMode berikutnya) hanya untuk simbol
crash, urutan sub-cluster dari yang fixture-nya paling
berbagi:
  a. Car-enter-exit (9): SetPedInZerothPassengerSeat,
     ComputeTarget, ComputeRouteToDoor, GetNearestCar
     PassengerDoor, SetAnimOffset, SetPedInCarDirect,
     LineUpPedWithCar, CarSetPedInAsPassenger/Out/InAsDriver
     — satu fixture vehicle+door+model structure+anim offset.
     4 di antaranya sudah fail (bukan crash) di `_w` batch43:
     mulai dari firstFail mereka.
  b. Anim/IK (5): FinishRunAnimMovePedCB, StartAnim,
     DoHandSignal, SetUpIK, CalcBlendRatio — fixture
     clump/assoc + IK manager.
  c. Route (1): FollowNodeRoute::ComputeRoute — node graph stub.
  d. Combat (3): AimGun, FireGun, KillPedWithCar +
     ComputeEvasiveStepMoveDir — weapon/target/vehicle state.
  e. Player (5, terakhir): ProcessPlayerWeapon (6.128),
     PlayerControlZelda, PlayIdleAnimations,
     JetPack::ProcessControlInput, Swim ApplyRollAndPitch/
     CreateFxSystem — pad + player state + FX; paling dalam.

**Langkah 6 — E3 besar + E5 (29):** triase per case dari
rerun langkah 0; perbaiki preset perekam per cabang yang
crash/fail, urut ukuran naik (wave92/93 sisa 148–544 dulu,
Damage/PedThreat/PedCollisionWithPed 2.184–2.732 dan
ComputeDamageAnim 2.408 terakhir). E5 SetPedSafePosition
berbagi fixture vehicle/physics dengan 5a — kerjakan
sesudahnya.

## 4. Aturan main (dari preseden batch43/58)

- Varian/mode baru hanya untuk case crash/fail; case yang
  sudah pass tidak disentuh.
- Pensiun veto: varian lama pengklaim simbol yang sama
  dihapus hanya bila varian baru pass di run yang sama
  (bukan sebelumnya).
- Satu crash memblokir ≤1 simbol: tidak ada case bundel
  baru untuk cluster ini.
- Fix source hanya bila disasm membuktikan beda perilaku
  orig vs rev (preseden Ped::SetMoveAnim PED_DIE batch58);
  crash karena fixture ≠ bug source.
- Klaim verified tetap wewenang integrator sesudah rerun
  A/B + `--veto`; dokumen ini tidak menaikkan angka apa pun.

## 5. BELUM TERBUKTI / risiko

- Hasil rerun segar cluster ini belum ada; langkah 0 bisa
  mengecilkan daftar 100 ini tanpa edit apa pun, atau
  menunjukkan fail (beda perilaku) yang menuntut fix source.
- Akar crash per simbol E3/T1/T2 belum teramati (butuh
  crash PC/firstFail per case, idealnya reproduksi qemu
  lokal seperti batch58 ped — di luar mandat pemetaan ini).
- Estimasi urutan di §3 adalah INFERENSI dari ukuran badan,
  pola adapter, dan preseden; bukan janji jumlah verified
  per langkah.
