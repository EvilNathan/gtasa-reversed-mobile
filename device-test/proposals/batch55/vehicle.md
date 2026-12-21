# Batch55 vehicle

Basis: HEAD `1c126f6`, verified 15.471/18.265.
Batch54: `vehicle_wave14` 425 pass / 189 fail / 388
crash (1002 case). Tidak ada klaim verified di sini;
verified hanya dari rerun A/B di perangkat oleh
integrator sesudah regen `cases.inc`. Tanpa
commit/push/perangkat/file bersama/samptest/lib/
aset/TARGET.md; syntax-check NDK saja (bawah).

## Triase batch54 (TERAMATI dari jsonl)

- 404 entry: 344 all-pass, 22 pass-tapi-terveto,
  38 belum pernah pass.
- Mode 11 (`_af`, 60 case): 22 pass (18 ctor
  subclass, suspension auto/bike/monster/quad,
  UpdateWheelMatrix e66, Bmx PreRender e343),
  21 fail, 17 crash. Lane mode-11 terbukti membuka
  22 simbol.
- Pensiun veto: 180 varian non-pass dari 22 simbol
  itu dihapus, klaim pass (termasuk `_af`)
  dipertahankan. Case 1002 -> 822, lalu +38 `_ag`
  = 860.
- 38 belum pass semuanya dapat varian mode-12
  `_ag`. Fail `_af` 21: trailer ctor/suspension 3
  (aux @13059), FlyingControl/ProcessBikeWheel/
  ProcessBoatControl 3, PreRender 7 (auto/bike/
  heli/monster/plane/quad/trailer), ProcessControl
  6 (auto/heli/monster/plane/quad/trailer),
  control inputs bike/quad 2. Crash `_af` 17:
  dmgDraw, rider anims, search-light, SkipStation,
  upgrade/component 6, Render 3, boat
  ProcessControl, GenerateHeli, UpdateHelis,
  CreateMissionTrain.

## Akar masalah (label jujur)

- TERAMATI (trailer support x): aux @13059 adalah
  sign byte col-line 4 start.x; orig -1.0 vs rev
  +1.0. Rev support0 = +boxMax.x, support1 =
  -boxMin.x, kedua kaki +x di fixture simetris.
  Fix support0 ke -boxMax.x (start+end). Pilihan
  -boxMax.x vs boxMin.x tidak terbedakan fixture
  simetris (keduanya -1.0); -boxMax.x dipilih
  karena pasangan negasi dengan -boxMin.x.
- TERAMATI (boat control): aux @602 byte2 float
  ref lastImmersion; orig mempertahankan seed
  0.75 saat tidak di air, rev menolkan di early
  return. Fix: early return tanpa menulis.
- INFERENSI kuat (FlyingControl): self @106 byte2
  orig 0xc0 rev 0 pada lane kecepatan nol Dodo;
  pola byte cocok NaN 0x7FC00000 dari fraksi 0/0
  yang orig propagasikan, rev punya early return
  airSpeed==0. Early return dihapus. Risiko: bila
  orig sebenarnya gaya riil 1.5/-1.5 (byte sama),
  lane `_af` tetap fail dan `_ag` kecepatan maju
  yang membedakan.
- TERAMATI (bike PreRender): aux @8144 frame4
  (wheel-front) tx; orig seed 10.4 dipertahankan,
  rev menulis tx fork belakang 10.3. Fix: tx roda
  depan/mudguard = tx node depan sendiri.
- INFERENSI (PreRender smoothing): aux @7704
  node2 tz orig low byte 0xcd vs rev 0x9a (0.3
  height seed). Target smoothing
  wheelPos.z+upperLimit = 3.0+0.2 = 3.2 low byte
  0xcd; rev CAutomobile::PreRender tidak punya
  blok smoothing yang ada di Heli/Plane/Bike.
  Blok ditambah, gerbang bVehicleColProcessed
  seperti Heli/Plane. BELUM TERBUKTI gerbang orig
  sama: flag `_af` 0 tapi tz orig bergerak;
  mode 12 menyetel flag agar kedua sisi jalan.
  Monster pengecualian `_af` (orig 0.3 dipertahankan
  vs rev clamp 0.2): field clamp BELUM TERBUKTI,
  mode 12 suspension length 0.5 (clamp no-op).
- INFERENSI (lane mode 12): counter static-frame
  10 titik tetap ProcessControl (af orig 0 rev 1;
  rev ++/clamp dan orig tak menyentuh sama-sama
  berakhir 10) + ratios/history 1.0 (trailer af
  ratioHistory orig 1.0 rev 0.5); Render gerbang
  mirror-type 3 (+ boat model 460); dmgDraw pusat
  bound jauh; search-light arg radius/brightness
  0; upgrade parentCompId 1; boat ProcessControl
  model 460; FlyingControl kecepatan maju;
  ProcessBoatControl di air.
- BELUM TERBUKTI: ProcessBikeWheel @104,
  control inputs bike @2112 / quad @1521, heli
  ProcessControl @112, crash upgrade/component,
  rider anims, heli/train generation, boat
  ProcessControl, SkipStation. Tail FX/world/
  streaming/anim-creation/heap-atomic live tidak
  diklaim.

## Perubahan

- `source/game/Vehicles/Trailer.cpp`: support0
  x = -boxMax.x.
- `source/game/Vehicles/Vehicle.cpp`:
  ProcessBoatControl early return tanpa menolkan
  lastImmersion; FlyingControl Dodo tanpa early
  return airSpeed==0.
- `source/game/Vehicles/Bike.cpp`: PreRender tx
  roda depan/mudguard dari node depan sendiri.
- `source/game/Vehicles/Automobile.cpp`: blok
  smoothing suspension-height PreRender
  (bVehicleColProcessed, bentuk Heli/Plane).
- `device-test/native/tests/test_wave14.cpp`:
  header batch55, `seedVariant12` + dispatch
  mode 12, 180 case veto dipensiunkan, 38 case
  `_ag` baru, 2 gerbang argumen mode>=12
  (search-light F=0, dmgDraw weapon=0).
  Seeding/argumen mode<12 tidak berubah.
- `device-test/proposals/batch55/vehicle.md` --
  file ini.

Tidak ada file bersama (`cases.inc`, CMake, ledger,
docs, `RESULTS.md`), tidak commit/push/perangkat.
Syntax-check NDK lulus: test_wave14.cpp +
Automobile.cpp + Bike.cpp + Trailer.cpp +
Vehicle.cpp (`aarch64-linux-android26-clang++
-std=c++17 -fsyntax-only -Isource
-Idevice-test/native`, NDK 26.2; warning
pre-existing saja, 0 error). Host g++ juga lulus.

Risiko regresi: blok smoothing Automobile hanya
jalan bila bVehicleColProcessed (flag 0 di semua
lane lama PreRender, jadi klaim pass lama tidak
berubah jalurnya); fix Trailer/Bike/Boat/Flying
hanya menyentuh simbol belum-pass dan caller
ProcessControl keluarga yang juga belum pass
(boat model 460 / heli-plane FlyingControl model
bukan Dodo tidak kena early-return removal).

## Case baru (registration lines persis untuk integrator)

38 case `veh_w14_e<indeks>_ag`, indeks:
68 87 127 169 170 178 209 219 221 222 241 242 256 278 279 296 327 330 333 336 340 341 349 351 354 356 357 361 362 363 369 370 373 375 376 377 379 380

```cpp
DT_TEST(vehicle_wave14, veh_w14_e68_ag, "_ZN11CAutomobile28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e87_ag, "_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e127_ag, "_ZN5CHeli15SearchLightConeEi7CVectorS0_ffhhPS0_S1_S1_bffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e169_ag, "_ZN8CTrailerC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e170_ag, "_ZN8CTrailerC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e178_ag, "_ZN8CTrailer20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e209_ag, "_ZN6CTrain24SkipToNextAllowedStationEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e219_ag, "_ZN8CVehicle21AddReplacementUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e221_ag, "_ZN8CVehicle10AddUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e222_ag, "_ZN8CVehicle17AddVehicleUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e241_ag, "_ZN8CVehicle23CreateReplacementAtomicEP14CBaseModelInfoP7RwFrameibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e242_ag, "_ZN8CVehicle19CreateUpgradeAtomicEP14CBaseModelInfoPK15UpgradePosnDescP7RwFrameb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e256_ag, "_ZN8CVehicle13FlyingControlE12eFlightModelffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[256], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e278_ag, "_ZN8CVehicle16ProcessBikeWheelER7CVectorS1_S1_S1_iffffcPfP11tWheelState17eBikeWheelSpecialt") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e279_ag, "_ZN8CVehicle18ProcessBoatControlEP17tBoatHandlingDataRfbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e296_ag, "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e327_ag, "_ZN11CAutomobile9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e330_ag, "_ZN11CAutomobile14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e333_ag, "_ZN11CAutomobile6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e336_ag, "_ZN5CBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e340_ag, "_ZN5CBike20ProcessControlInputsEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e341_ag, "_ZN5CBike6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e349_ag, "_ZN5CBoat14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e351_ag, "_ZN5CBoat6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e354_ag, "_ZN5CHeli12GenerateHeliEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e356_ag, "_ZN5CHeli9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[356], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e357_ag, "_ZN5CHeli14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e361_ag, "_ZN5CHeli11UpdateHelisEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e362_ag, "_ZN13CMonsterTruck9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e363_ag, "_ZN13CMonsterTruck14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e369_ag, "_ZN6CPlane9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e370_ag, "_ZN6CPlane14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e373_ag, "_ZN9CQuadBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e375_ag, "_ZN9CQuadBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e376_ag, "_ZN9CQuadBike20ProcessControlInputsEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[376], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e377_ag, "_ZN8CTrailer9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e379_ag, "_ZN8CTrailer14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 12);
}
DT_TEST(vehicle_wave14, veh_w14_e380_ag, "_ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 12);
}
```
