# Batch43 — veto ped_wave13/vehicle_wave14/tasks_wave11: pensiun varian generik superseded

HEAD `78365c3`, verified 14.496/18.265. Pool INVENTORY batch42
§4/§6.1: ped_wave13 36 + vehicle_wave14 35 + tasks_wave11 ±7
simbol ever-pass ter-veto. Pola pensiun save batch42
(`git show 78365c3`, proposals/batch42/save-wave15.md §1):
hapus case varian generik non-pass, klaim varian kaya yang
pass tetap. Label: TERAMATI = jsonl/source/ledger dibaca;
INFERENSI = deduksi pola; BELUM TERBUKTI = butuh rerun.
File diubah: `device-test/native/tests/test_wave13.cpp`,
`test_wave14.cpp`, `test_wave11.cpp`, file ini. Tidak
commit/push; file bersama/ledger/TARGET/samptest tidak
disentuh. **cases.inc wajib regen integrator** (212 case
dihapus) sebelum rerun.

## 1. Identifikasi (TERAMATI, arsip `~/workspace/gtasa-results/**/*.jsonl`)

Klasifikasi ulang dari source+ledger+seluruh arsip
menghasilkan persis pool inventaris: 78 simbol `reversed`
(1 baris ledger tiap simbol) yang pernah pass di tepat satu
case dan non-pass di semua case klaim lain dalam grupnya.
Tidak ada klaim simbol-simbol ini di grup/file test lain
(cek seluruh `device-test/native/tests/*.cpp`), jadi tidak
ada veto lintas-file yang tersisa untuk pool ini. Semua case
terkait berklaim tunggal (1 simbol), jadi penghapusan tidak
menyentuh klaim simbol lain.

| Grup | Simbol | Varian kaya pass (tetap) | Varian generik dipensiunkan | Bukti arsip |
|---|---:|---|---|---|
| ped_wave13 | 36 | `_x` mode-3 (`ped_w13_x*`) | base mode-1 + `_v` mode-2 = 72 case (71 crash, 1 timeout) | run `2026-12-19-58cd5be/ped_wave13.jsonl` (satu-satunya arsip grup) |
| vehicle_wave14 | 35 | `_x` mode-3 (`veh_w14_e*_x`) | base + `_v` mode-1 + `_w` mode-2 = 105 case (81 crash, 18 fail, 6 timeout per-simbol) | generik non-pass berulang r17/r18/r19 + `2026-12-19-58cd5be`; `_x` pass di run terakhir itu |
| tasks_wave11 | 7 | `_x` mode-5 (`tasks_w11_x*`) | base + `_s`/`_p`/`_v` mode 1–3 + `_w` mode-4 = 35 case (semua crash) | run `2026-12-19-58cd5be/tasks_wave11.jsonl` (satu-satunya arsip grup) |

Fixture varian kaya memang lebih kuat, bukan sekadar beda
nama (TERAMATI header tiap file): ped mode-3 memperbaiki
lane col-model `ms_modelInfoPtrs`, korupsi layout
attractor/manager, slot membership kosong, dan node liar
scanner; vehicle mode-3 `seedVariant3` men-seed lane
statis/kosong (tow link null, gate pintu/roda, argumen
nullptr, gate kereta, dll); tasks mode-5 di atas mode-4
`_w`. Crash/fail varian generik adalah bukti fixture lama
tidak cukup, bukan bukti badan rev salah (INFERENSI,
konsisten pola save batch42).

Catatan scrutiny: 6 simbol vehicle generiknya **fail**
(bukan crash) di base/`_v`/`_w` lalu pass `_x`:
`CAutomobile::ProcessCarWheelPair`,
`CBoat::ProcessControlInputs`,
`CVehicle::AddSingleWheelParticles`,
`CVehicle::ApplyBoatWaterResistance`,
`CVehicle::CanPedJumpOutCar`,
`CVehicle::ScanAndMarkTargetForHeatSeekingMissile`.
Header test_wave14 pola (1) mengatribusikan fail semacam
ini ke lane seed tertahan orig vs byte tertulis rev
(fixture), dan `_x` men-seed lane itu; pensiun tetap
dilakukan mengikuti pola save (fail base/`_v` dipensiunkan
saat `_w` pass), tapi keenamnya yang paling wajib terbukti
pass ulang di rerun.

## 2. Yang diubah

212 case generik dihapus (bukan diag 0-klaim: case-nya
crash/fail deterministik, menyimpannya hanya menambah
noise rerun; sama seperti save batch42). Komentar header
batch43 ditambah di puncak ketiga file. Jumlah case:
ped_wave13 674→602, vehicle_wave14 992→887,
tasks_wave11 766→731. Klaim tersisa per simbol pool:
tepat satu, yaitu `_x` yang pernah pass — tidak ada klaim
satu-satunya yang dipensiunkan.

Simbol pool (case `_x` yang dipertahankan):

- ped_wave13 (36): CEntityScanner::Clear (x55);
  CPedAttractor::AbortPedTasks/GetTaskForPed/SetTaskForPed
  (x93/x95/x96), DeRegisterPed/RegisterPed (x248/x249);
  CPedAttractorManager::GetPedUsingEffect/
  GetRelevantAttractor/HasEmptySlot/HasQueueTailArrivedAtSlot/
  IsPedRegisteredWithEffect×2/RemoveEffect
  (x105/x107/x109/x110/x113/x114/x116),
  BroadcastArrival/BroadcastDeparture/DeRegisterPed
  (x250/x252/x254); CPedGeometryAnalyser::
  ComputeClosestSurfacePoint×2/ComputeEntityBoundingBoxCentre/
  CentreUncachedAll/Corners/CornersUncached/Planes/
  PlanesUncachedAll/SegmentPlanes/SegmentPlanesUncachedAll/
  ComputeEntityBoundingSphere/ComputeMoveDirToAvoidEntity/
  GetIsLineOfSightClear/IsEntityBlockingTarget/
  LiesInsideBoundingBox (x125/x126/x128/x130–x133/x135/x136/
  x138/x139/x144/x151/x154/x157); CPedGroupMembership
  copy-ctor C1/C2/From/RemoveMember/SetLeader
  (x183/x184/x186/x189/x191).
- vehicle_wave14 (35): CAutomobile::BurstTyre/CloseAllDoors/
  GetTowBarPos/GetTowHitchPos/PopDoor/ProcessCarWheelPair/
  SetDoorDamage/CustomCarPlate_AfterRenderingStop/
  CustomCarPlate_BeforeRenderingStart/ProcessControlInputs
  (e3/e6/e21/e22/e32/e36/e49/e325/e326/e332, semua `_x`);
  CBmx::ProcessBunnyHop/ProcessAI (e100/e344); CBoat::
  ProcessControlInputs (e350); CHeli::
  RenderAllHeliSearchLights (e360); CPlane::
  SwitchAmbientPlanes (e154); CTrailer::BreakTowLink/
  GetTowBarPos (e168/e171); CTrain::
  FindMaximumSpeedToStopAtStations/InitTrains/ProcessControl
  (e190/e382/e384); CVehicle::ActivateBombWhenEntered/
  AddSingleWheelParticles/AddWheelDirtAndWater/
  ApplyBoatWaterResistance/CanPedJumpOutCar/
  CustomCarPlate_TextureCreate/GetTowBarPos/GetTowHitchPos/
  InflictDamage/ReactToVehicleDamage/
  ScanAndMarkTargetForHeatSeekingMissile/
  SetTappedGasTankVehicle/SpecialEntityCalcCollisionSteps/
  UpdateTractorLink/UpdateWinch (e213/e220/e224/e225/e233/
  e243/e266/e267/e270/e286/e295/e304/e310/e313/e315).
- tasks_wave11 (7): CTaskSequences::Load (x47);
  CTaskInteriorBeInHouse::GetInfoForPedToUse (x223);
  CTaskInteriorBeInOffice::GetInfoForPedToUse (x224);
  CTaskManager::ManageTasks (x249);
  CTaskSimpleHoldEntity::DropEntity/ReleaseEntity
  (x279/x280); CPedList::RemovePedsAttackingPedType (x300).

## 3. Cek (TERAMATI)

- Script pasca-hapus: case pensiun tidak ada lagi di source,
  78 case `_x` tetap ada berklaim tunggal, tidak ada nama
  case duplikat, tidak ada case pass arsip grup ini yang
  hilang dari source, dan tidak ada lagi simbol
  ever-pass-`reversed` di ketiga grup yang berklaim >1.
- NDK `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -fsyntax-only` bersih untuk ketiga TU.

## 4. Risiko + rerun diminta

- Pass `_x` baru teramati **satu kali** per simbol (run
  2026-12-19-58cd5be); bila `_x` flake/crash di rerun,
  simbol itu tidak punya klaim cadangan — tapi varian
  generiknya pun tidak pernah pass, jadi tidak ada bukti
  yang hilang, hanya kenaikan yang tertunda. Prediksi
  +78 verified bila semua `_x` pass ulang dan apply
  `--veto` bersih (BELUM TERBUKTI).
- Rerun: regen cases.inc, run ped_wave13 + vehicle_wave14 +
  tasks_wave11 penuh, apply satu invokasi multi-file
  `--veto`. Verified hanya naik dari pass A/B rerun itu;
  perhatikan khusus 6 simbol vehicle fail→pass §1.
