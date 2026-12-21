# Batch56 vehicle

Basis: HEAD `312c448`, verified 15.498/18.265.
Batch55: `vehicle_wave14` 448 pass / 114 fail / 298
crash (860 case). Tidak ada klaim verified di sini;
verified hanya dari rerun A/B di perangkat oleh
integrator sesudah regen `cases.inc`. Tanpa
commit/push/perangkat/file bersama/samptest/lib/
aset/TARGET.md; syntax-check NDK saja (bawah).

## Triase batch55 (TERAMATI dari jsonl)

- 404 entry (+1 case multi-simbol `veh_w14_5` pass):
  366 all-pass, 6 pass-tapi-terveto, 32 belum
  pernah pass.
- Mode 12 (`_ag`, 38 case): 5 pass (trailer ctor
  e169/e170, trailer suspension e178,
  FlyingControl e256, Boat Render e351), 17 fail,
  16 crash.
- Pensiun veto: 40 varian non-pass dari 6 simbol
  itu dihapus (e169/e170/e178/e256/e279/e351;
  termasuk `_ag` e279 yang fail di lane in-water),
  klaim pass dipertahankan. Case 860 -> 820, lalu
  +32 `_ah` = 852.
- 32 belum pass semuanya dapat varian mode-13
  `_ah`. Fail `_ag` 17: ProcessBikeWheel,
  PreRender 7 (auto/bike/heli/monster/plane/quad/
  trailer), ProcessControl 6 (auto/heli/monster/
  plane/quad/trailer), control inputs bike/quad.
  Crash `_ag` 16: dmgDraw, rider anims,
  search-light, SkipStation, upgrade/component 6,
  Render auto/bike, boat ProcessControl,
  GenerateHeli, UpdateHelis, CreateMissionTrain.

## Akar masalah (label jujur)

- TERAMATI (UpdateWheelMatrix mapping): PreRender
  node2 tz orig = heights[2] — `_af` 0.4 (seed
  0.3/0.35/0.4/0.45, low byte 0xcd), `_ag` 3.14
  (smoothed, low byte 0xc3) — rev menulis
  heights[0] (0.3/3.2). Map node->wheel rev
  terputar terhadap wheelIds GetWheelPosn
  {5,7,2,4}; fix ke inversnya (5->0, 7->1, 2->2,
  4->3). e66 tidak bisa membedakan (lane-nya
  menolkan semua heights, seedVariant3), dan
  PreRender keluarga Automobile satu-satunya
  caller, jadi klaim pass lama tidak berubah
  jalurnya. Ini juga mengoreksi inferensi batch55:
  tz `_af` 0xcd adalah heights[2] seed, bukan
  target smoothing 3.2.
- TERAMATI (Automobile smoothing): `_af` flag
  mati self heights cocok (tidak bergerak), `_ag`
  flag nyala orig height[0] low byte 0x00
  (kandidat 3.0 = wheelPos.z) vs rev 3.2
  (wheelPos.z+upperLimit), monster mempertahankan
  0.3. Target/gerbang orig BELUM TERBUKTI; blok
  batch55 dipertahankan, lane `_ah` titik tetap
  ratios/history 1.0 + heights 3.0 (target rev
  3.2-suspensionLength[0]), monster flag
  dimatikan (lane retained `_ag`).
- TERAMATI (ProcessControl pitch): `_ag`
  pitch[0] orig 1.05 = 0.1 + timestep 1.0 *
  angular 0.95, rev mempertahankan 0.1 (skip-
  physics lane rev tidak menjalankan loop pitch
  airborne; apakah orig menjalankan loop itu di
  luar skip-physics BELUM TERBUKTI). Lane `_ah`
  angular velocity nol (titik tetap pitch; lane
  rotor heli juga). Heli `_ag` @112 moveSpeed.z
  orig/rev beda BELUM TERBUKTI akarnya.
- INFERENSI (lane mode 13 lain): bike leanFwd
  orig 0.275 vs rev 0.3 (faktor BELUM TERBUKTI)
  -> ride-anim nol; quad control-inputs @0x5F1
  byte pointer -> pEntityWeAreOn null; bike
  PreRender frame4 ty orig low 0x00 vs rev 1.4
  -> col-line y/x nol; ProcessBikeWheel argumen
  float nol (impulse titik tetap); dmgDraw radius
  sphere 0; search-light count 0; upgrade modId
  -1; CreateReplacementAtomic damaged/wheel
  dibalik (mode lama damaged=1/wheel=0, komentar
  lamanya terbalik); alpha 255; boat status-2
  early return; CreateMissionTrain trainType 0
  (lane lama 537 = model id, indeks config);
  Render dummy-posisi nol.
- BELUM TERBUKTI: crash upgrade/component,
  rider anims, heli/train generation, boat
  ProcessControl, SkipStation, Render auto/bike.
  Tail FX/world/streaming/anim-creation/heap-
  atomic live tidak diklaim.

## Perubahan

- `source/game/Vehicles/Automobile.cpp`:
  UpdateWheelMatrix node->wheel map ke invers
  wheelIds {5,7,2,4}.
- `device-test/native/tests/test_wave14.cpp`:
  header batch56, `seedVariant13` + dispatch
  mode 13, 40 case veto dipensiunkan, 32 case
  `_ah` baru, 4 gerbang argumen mode>=13
  (CreateMissionTrain I=0, SetComponentAtomicAlpha
  255, CreateReplacementAtomic wheel, 
  ProcessBikeWheel F=0). Seeding/argumen mode<13
  tidak berubah.
- `device-test/proposals/batch56/vehicle.md` --
  file ini.

Tidak ada file bersama (`cases.inc`, CMake, ledger,
docs, `RESULTS.md`), tidak commit/push/perangkat.
Syntax-check NDK lulus: test_wave14.cpp +
Automobile.cpp (`aarch64-linux-android26-clang++
-std=c++17 -fsyntax-only -Isource
-Idevice-test/native`, NDK 26.2; warning
pre-existing saja, 0 error).

Risiko regresi: map UpdateWheelMatrix hanya
menyentuh PreRender keluarga Automobile (belum
pass) dan e66 (heights nol di lane-nya, hasil
identik); pitch/heights/angular hanya simbol
belum-pass.

## Case baru (registration lines persis untuk integrator)

32 case `veh_w14_e<indeks>_ah`, indeks:
68 87 127 209 219 221 222 241 242 278 296 327 330 333 336 340 341 349 354 356 357 361 362 363 369 370 373 375 376 377 379 380

```cpp
DT_TEST(vehicle_wave14, veh_w14_e68_ah, "_ZN11CAutomobile28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e87_ah, "_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e127_ah, "_ZN5CHeli15SearchLightConeEi7CVectorS0_ffhhPS0_S1_S1_bffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e209_ah, "_ZN6CTrain24SkipToNextAllowedStationEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e219_ah, "_ZN8CVehicle21AddReplacementUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e221_ah, "_ZN8CVehicle10AddUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e222_ah, "_ZN8CVehicle17AddVehicleUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e241_ah, "_ZN8CVehicle23CreateReplacementAtomicEP14CBaseModelInfoP7RwFrameibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e242_ah, "_ZN8CVehicle19CreateUpgradeAtomicEP14CBaseModelInfoPK15UpgradePosnDescP7RwFrameb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e278_ah, "_ZN8CVehicle16ProcessBikeWheelER7CVectorS1_S1_S1_iffffcPfP11tWheelState17eBikeWheelSpecialt") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e296_ah, "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e327_ah, "_ZN11CAutomobile9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e330_ah, "_ZN11CAutomobile14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e333_ah, "_ZN11CAutomobile6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e336_ah, "_ZN5CBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e340_ah, "_ZN5CBike20ProcessControlInputsEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e341_ah, "_ZN5CBike6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e349_ah, "_ZN5CBoat14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e354_ah, "_ZN5CHeli12GenerateHeliEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e356_ah, "_ZN5CHeli9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[356], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e357_ah, "_ZN5CHeli14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e361_ah, "_ZN5CHeli11UpdateHelisEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e362_ah, "_ZN13CMonsterTruck9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e363_ah, "_ZN13CMonsterTruck14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e369_ah, "_ZN6CPlane9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e370_ah, "_ZN6CPlane14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e373_ah, "_ZN9CQuadBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e375_ah, "_ZN9CQuadBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e376_ah, "_ZN9CQuadBike20ProcessControlInputsEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[376], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e377_ah, "_ZN8CTrailer9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e379_ah, "_ZN8CTrailer14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 13);
}
DT_TEST(vehicle_wave14, veh_w14_e380_ah, "_ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 13);
}
```
