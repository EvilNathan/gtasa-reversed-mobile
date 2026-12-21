# Batch54 vehicle

Basis: HEAD `65cd788`, verified 15.452/18.265.
Batch53: `vehicle_wave14` 390 pass / 199 fail / 424
crash (1013 case). Tidak ada klaim verified di sini;
verified hanya dari rerun A/B di perangkat oleh
integrator sesudah regen `cases.inc`. `libGTASA.so`
lokal untuk disasm ber-hash `ab39a4ce...`, bukan
target terkunci `12527bfd...`; target tidak diubah.
Tanpa commit/push/perangkat/file bersama;
syntax-check NDK saja (bawah).

## Triase batch53 (TERAMATI dari jsonl)

- 404 entry: 335 all-pass, 9 pass-tapi-terveto,
  60 belum pernah pass.
- Mode 10 (`_ae`, 69 case): 9 pass (e182/e183 ctor
  train, e203 RemoveOneMissionTrain, e227/e228 ctor
  CVehicle, e334/e342/e352/e389 Teleport), 41 fail,
  19 crash. Lane mode-10 terbukti membuka 9 simbol.
- Pensiun veto: 71 varian non-pass dari 9 simbol itu
  dihapus, klaim `_ae` dipertahankan.
- 60 belum pass semuanya dapat varian mode-11 `_af`.
  Fail `_ae` tersisa 41: ctor 18, suspension 5,
  PreRender 6, ProcessControl 6, control inputs 2,
  FlyingControl/ProcessBikeWheel/ProcessBoatControl/
  UpdateWheelMatrix 4. Crash `_ae` 19: dmgDraw,
  rider anims, search-light, SkipStation, upgrade/
  component 6, Render 3, bike/bmx PreRender 2, boat
  ProcessControl, GenerateHeli, UpdateHelis,
  CreateMissionTrain.

## Akar masalah (label jujur)

- TERAMATI (suspension height sign): `fnmsub
  Rd,Rn,Rm,Ra` = Rn*Rm-Ra, bukan Ra-Rn*Rm. Rev
  Automobile/Bike/Trailer/MonsterTruck
  SetupSuspensionLines terbalik tanda height dan
  wheel heights (orig 0x66F034/0x66F070,
  0x681B84/0x681B98, 0x69EA78/0x69EACC,
  0x697F68/0x697F80). Bukti bit persis: mode-10
  ws0/z0 orig +0.1 vs rev -0.1; mode-9 ws2/z5 orig
  -3.8999996 (0xC0799998) vs rev +5.8999996;
  mode-5 ws1/z3 orig -2.4 vs rev +3.4. Fix empat
  file itu; QuadBike mewarisi Automobile. Bike
  springFactor juga disamakan ke bentuk orig
  `1 + 1/(force*-4)` (0x681B60).
- TERAMATI (ProcessControl @440): counter static
  frame adalah CPhysical +0xE8
  (`m_nNoOfStaticFrames`, orig ldrb/strb
  [x19,#0xE8] 0x674F5C/0x674BE4); rev Automobile
  menulis +0x1B8 di dalam embedded audio entity
  pada 6 situs (ProcessControl, BurstTyre, tail
  PreRender). Fix ke `m_nNoOfStaticFrames`.
- TERAMATI (ctor tail): diff @2370/@2056/@2114
  adalah float seed yang dipertahankan orig di
  lane tail subclass yang di-nol-kan NSDMI rev
  (wheel col points, bike ground normal, boat
  wake coords). Mode 11 menolkan tail subclass
  0x758..0xC68 di kedua sisi untuk entry ctor
  (lane StoredCollPolys digeneralisasi;
  SetModelIndex mengisi ulang nodes/rw).
- INFERENSI (lane mode 11): wheelScale 0
  (modelInfo + self) + pitch 0 untuk
  PreRender/UpdateWheelMatrix (simplifikasi
  scale/rotate rev vs lane hFlags/steer/pi orig
  BELUM TERBUKTI pada scale nonzero, aux
  @7648/@7668); bike/bmx PreRender dan Render
  mengembalikan nodes/clump hidup (nulling mode-10
  crash di deref unchecked, mis. node wheel-front
  Bike); search-light mati; state stasiun train
  nol; dmgDraw tanpa kontak roda.
- BELUM TERBUKTI: FlyingControl @106,
  ProcessBikeWheel @104, ProcessBoatControl aux
  @602, control inputs bike @2112 / quad @1521,
  heli ProcessControl @112, crash upgrade/
  component, rider anims, heli/train generation,
  boat ProcessControl. Tail FX/world/streaming/
  anim-creation live tidak diklaim.

## Perubahan

- `source/game/Vehicles/Automobile.cpp`:
  suspension height/wheel heights tanda fnmsub;
  counter static frame +0x1B8 -> m_nNoOfStaticFrames
  (6 situs).
- `source/game/Vehicles/Bike.cpp`: suspension
  height/wheel heights + springFactor bentuk orig.
- `source/game/Vehicles/Trailer.cpp`: suspension
  height/wheel heights tanda fnmsub.
- `source/game/Vehicles/MonsterTruck.cpp`:
  suspension height/wheel heights tanda fnmsub.
- `device-test/native/tests/test_wave14.cpp`:
  header batch54, `seedVariant11` + dispatch
  mode 11, 71 case veto dipensiunkan, 60 case
  `_af` baru. Seeding/argumen mode<11 tidak
  berubah.
- `device-test/proposals/batch54/vehicle.md` --
  file ini.

Tidak ada file bersama (`cases.inc`, CMake, ledger,
docs, `RESULTS.md`), tidak commit/push/perangkat.
Syntax-check NDK lulus: test_wave14.cpp +
Automobile.cpp + Bike.cpp + Trailer.cpp +
MonsterTruck.cpp (`aarch64-linux-android26-clang++
-std=c++17 -fsyntax-only -Isource
-Idevice-test/native`; warning pre-existing saja).

## Case baru (registration lines persis untuk integrator)

60 case `veh_w14_e<indeks>_af`, indeks:
4 5 58 66 68 72 73 87 92 96 97 105 106 120 121 127 133 134 139 144 145 158 159 165 169 170 178 209 219 221 222 241 242 256 278 279 296 327 330 333 336 340 341 343 349 351 354 356 357 361 362 363 369 370 373 375 376 377 379 380

```cpp
DT_TEST(vehicle_wave14, veh_w14_e4_af, "_ZN11CAutomobileC1Eihh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e5_af, "_ZN11CAutomobileC2Eihh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e58_af, "_ZN11CAutomobile20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e66_af, "_ZN11CAutomobile17UpdateWheelMatrixEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[66], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e68_af, "_ZN11CAutomobile28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e72_af, "_ZN5CBikeC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[72], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e73_af, "_ZN5CBikeC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[73], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e87_af, "_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e92_af, "_ZN5CBike20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e96_af, "_ZN4CBmxC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e97_af, "_ZN4CBmxC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e105_af, "_ZN5CBoatC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e106_af, "_ZN5CBoatC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e120_af, "_ZN5CHeliC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e121_af, "_ZN5CHeliC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e127_af, "_ZN5CHeli15SearchLightConeEi7CVectorS0_ffhhPS0_S1_S1_bffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e133_af, "_ZN13CMonsterTruckC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e134_af, "_ZN13CMonsterTruckC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e139_af, "_ZN13CMonsterTruck20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e144_af, "_ZN6CPlaneC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e145_af, "_ZN6CPlaneC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e158_af, "_ZN9CQuadBikeC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e159_af, "_ZN9CQuadBikeC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e165_af, "_ZN9CQuadBike20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e169_af, "_ZN8CTrailerC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e170_af, "_ZN8CTrailerC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e178_af, "_ZN8CTrailer20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e209_af, "_ZN6CTrain24SkipToNextAllowedStationEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e219_af, "_ZN8CVehicle21AddReplacementUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e221_af, "_ZN8CVehicle10AddUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e222_af, "_ZN8CVehicle17AddVehicleUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e241_af, "_ZN8CVehicle23CreateReplacementAtomicEP14CBaseModelInfoP7RwFrameibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e242_af, "_ZN8CVehicle19CreateUpgradeAtomicEP14CBaseModelInfoPK15UpgradePosnDescP7RwFrameb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e256_af, "_ZN8CVehicle13FlyingControlE12eFlightModelffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[256], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e278_af, "_ZN8CVehicle16ProcessBikeWheelER7CVectorS1_S1_S1_iffffcPfP11tWheelState17eBikeWheelSpecialt") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e279_af, "_ZN8CVehicle18ProcessBoatControlEP17tBoatHandlingDataRfbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e296_af, "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e327_af, "_ZN11CAutomobile9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e330_af, "_ZN11CAutomobile14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e333_af, "_ZN11CAutomobile6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e336_af, "_ZN5CBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e340_af, "_ZN5CBike20ProcessControlInputsEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e341_af, "_ZN5CBike6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e343_af, "_ZN4CBmx9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e349_af, "_ZN5CBoat14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e351_af, "_ZN5CBoat6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e354_af, "_ZN5CHeli12GenerateHeliEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e356_af, "_ZN5CHeli9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[356], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e357_af, "_ZN5CHeli14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e361_af, "_ZN5CHeli11UpdateHelisEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e362_af, "_ZN13CMonsterTruck9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e363_af, "_ZN13CMonsterTruck14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e369_af, "_ZN6CPlane9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e370_af, "_ZN6CPlane14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e373_af, "_ZN9CQuadBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e375_af, "_ZN9CQuadBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e376_af, "_ZN9CQuadBike20ProcessControlInputsEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[376], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e377_af, "_ZN8CTrailer9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e379_af, "_ZN8CTrailer14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 11);
}
DT_TEST(vehicle_wave14, veh_w14_e380_af, "_ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 11);
}
```
