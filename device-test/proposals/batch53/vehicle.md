# Batch53 vehicle

Basis: HEAD `5dafaf5`, verified 15.433/18.265.
Batch52: `vehicle_wave14` 381 pass / 160 fail / 409
crash (950 case). Tidak ada klaim verified di sini;
verified hanya dari rerun A/B di perangkat oleh
integrator sesudah regen `cases.inc`. `libGTASA.so`
lokal untuk disasm ber-hash `ab39a4ce...`, bukan
target terkunci `12527bfd...`; target tidak diubah.
Tanpa commit/push/perangkat/file bersama;
syntax-check NDK saja (bawah).

## Triase batch52 (TERAMATI dari jsonl)

- 404 entry: 333 all-pass, 2 pass-tapi-terveto
  (e55 SetUpWheelColModel pass _z/_ac/_ad,
  e112 wake pass hanya `_ad`), 69 belum pernah pass.
- Mode 9 (`_ad`, 71 case): 2 pass (e55/e112),
  45 fail, 24 crash. Fix batch52 (wheel-col gate,
  wake globals) terbukti membuka kedua simbol itu.
- Pensiun veto: 6 varian non-pass e55/e112
  (e55 base/_v/_w/_x, e112 base/_ac) dihapus,
  klaim pass dipertahankan.
- 69 belum pass semuanya dapat varian mode-10 `_ae`.
  Crash `_ad` tersisa 24: dmgDraw, rider anims,
  search-light, train mission 2, upgrade/component
  6, Render 3, Teleport 4, bike/bmx PreRender 2,
  boat ProcessControl, GenerateHeli, UpdateHelis,
  CreateMissionTrain.

## Akar masalah (label jujur)

- TERAMATI (ctor StoredCollPolys): diff ctor
  @1710 orig=50 rev=00. Orig `CVehicle` ctor
  `0x6A509C` hanya menyimpan `bValidPolyStored`
  (strb wzr 0x6D0/0x6FC); V1..V3/lighting
  `StoredCollPolys` tidak disentuh. Rev menolkan
  lewat NSDMI `CVector`. Mode 10 seed polys nol
  di kedua sisi (lane memori tak terinisialisasi;
  menghapus NSDMI di luar slice ini).
- TERAMATI (PreRender old speed): diff @2770
  orig=00 rev=80 (seed oldMoveSpeed.x=1.0). Orig
  `CAutomobile::PreRender` `0x67B7AC` menulis
  oldMove/oldTurn = speed+friction sesudah
  panels/chassis; rev tidak pernah menulisnya.
  Fix di Automobile.cpp pada posisi yang sama.
- TERAMATI (UpdateWheelMatrix pos): aux @7696
  orig=33 rev=00 (modelling tx=10.2). Orig
  `0x679E00` menyimpan tx/ty, memulihkannya
  sesudah scale/rotate, dan menulis
  suspensionHeight ke tz (`0x67A2E4`); rev
  menolkan tx (SetScale) dan menulis height
  (dengan suku ratio/lineLength) ke ty. Fix
  disamakan ke jalur umum orig; cabang
  hFlags/model khusus selebihnya tetap
  simplifikasi BELUM TERBUKTI.
- TERAMATI+BELUM TERBUKTI (suspension height):
  lane diskriminasi mode 9 memberi orig =
  rev - wheelScale persis (ws2/z5: 3.9 vs 5.9;
  ws1/z3: 2.4 vs 3.4) padahal fmadd height sama
  dengan disasm `0x66F034`. Suku input yang beda
  belum terbukti; mode 10 wheelScale 0 + frame
  z 0 pada entry suspension/ctor untuk
  membedakan suku wheelScale vs wheel-pos.
- INFERENSI (lane mode 10): gravity mati +
  friction nol untuk keluarga ProcessControl
  (@112 moveSpeed.z orig=c0 rev=00 saat gravity
  nyala; gate CPhysical sisi mana yang beda
  BELUM TERBUKTI), Render/Teleport rw-object
  null, bike/bmx PreRender node null,
  upgrade/remap null, rantai train diputus.
- BELUM TERBUKTI: FlyingControl @106,
  ProcessBikeWheel @104, ProcessBoatControl
  badan penuh, control inputs bike @2112 /
  quad @1521, heli/plane PreRender aux @7668,
  crash Render/Teleport/upgrade/train/heli/
  rider/dmgDraw/search-light tersisa. Tail
  FX/world/streaming/anim-creation live tidak
  diklaim.

## Perubahan

- `source/game/Vehicles/Automobile.cpp`:
  PreRender snapshot oldMove/oldTurn speed+
  friction; UpdateWheelMatrix pulihkan tx/ty,
  tz=suspensionHeight.
- `device-test/native/tests/test_wave14.cpp`:
  header batch53, `seedVariant10` + dispatch
  mode 10, 6 case veto dipensiunkan, 69 case
  `_ae` baru. Seeding/argumen mode<10 tidak
  berubah.
- `device-test/proposals/batch53/vehicle.md` --
  file ini.

Tidak ada file bersama (`cases.inc`, CMake, ledger,
docs, `RESULTS.md`), tidak commit/push/perangkat.
Syntax-check NDK lulus: test_wave14.cpp +
Automobile.cpp (`aarch64-linux-android26-clang++
-fsyntax-only -Isource -Idevice-test/native`;
warning pre-existing saja).

## Case baru (registration lines persis untuk integrator)

69 case `veh_w14_e<indeks>_ae`, indeks:
4 5 58 66 68 72 73 87 92 96 97 105 106 120 121 127 133 134 139 144 145 158 159 165 169 170 178 182 183 203 209 219 221 222 227 228 241 242 256 278 279 296 327 330 333 334 336 340 341 342 343 349 351 352 354 356 357 361 362 363 369 370 373 375 376 377 379 380 389

```cpp
DT_TEST(vehicle_wave14, veh_w14_e4_ae, "_ZN11CAutomobileC1Eihh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e5_ae, "_ZN11CAutomobileC2Eihh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e58_ae, "_ZN11CAutomobile20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e66_ae, "_ZN11CAutomobile17UpdateWheelMatrixEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[66], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e68_ae, "_ZN11CAutomobile28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e72_ae, "_ZN5CBikeC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[72], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e73_ae, "_ZN5CBikeC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[73], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e87_ae, "_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e92_ae, "_ZN5CBike20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e96_ae, "_ZN4CBmxC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e97_ae, "_ZN4CBmxC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e105_ae, "_ZN5CBoatC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e106_ae, "_ZN5CBoatC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e120_ae, "_ZN5CHeliC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e121_ae, "_ZN5CHeliC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e127_ae, "_ZN5CHeli15SearchLightConeEi7CVectorS0_ffhhPS0_S1_S1_bffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e133_ae, "_ZN13CMonsterTruckC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e134_ae, "_ZN13CMonsterTruckC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e139_ae, "_ZN13CMonsterTruck20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e144_ae, "_ZN6CPlaneC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e145_ae, "_ZN6CPlaneC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e158_ae, "_ZN9CQuadBikeC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e159_ae, "_ZN9CQuadBikeC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e165_ae, "_ZN9CQuadBike20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e169_ae, "_ZN8CTrailerC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e170_ae, "_ZN8CTrailerC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e178_ae, "_ZN8CTrailer20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e182_ae, "_ZN6CTrainC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[182], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e183_ae, "_ZN6CTrainC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e203_ae, "_ZN6CTrain21RemoveOneMissionTrainEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e209_ae, "_ZN6CTrain24SkipToNextAllowedStationEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e219_ae, "_ZN8CVehicle21AddReplacementUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e221_ae, "_ZN8CVehicle10AddUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e222_ae, "_ZN8CVehicle17AddVehicleUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e227_ae, "_ZN8CVehicleC1Eh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[227], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e228_ae, "_ZN8CVehicleC2Eh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e241_ae, "_ZN8CVehicle23CreateReplacementAtomicEP14CBaseModelInfoP7RwFrameibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e242_ae, "_ZN8CVehicle19CreateUpgradeAtomicEP14CBaseModelInfoPK15UpgradePosnDescP7RwFrameb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e256_ae, "_ZN8CVehicle13FlyingControlE12eFlightModelffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[256], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e278_ae, "_ZN8CVehicle16ProcessBikeWheelER7CVectorS1_S1_S1_iffffcPfP11tWheelState17eBikeWheelSpecialt") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e279_ae, "_ZN8CVehicle18ProcessBoatControlEP17tBoatHandlingDataRfbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e296_ae, "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e327_ae, "_ZN11CAutomobile9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e330_ae, "_ZN11CAutomobile14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e333_ae, "_ZN11CAutomobile6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e334_ae, "_ZN11CAutomobile8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e336_ae, "_ZN5CBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e340_ae, "_ZN5CBike20ProcessControlInputsEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e341_ae, "_ZN5CBike6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e342_ae, "_ZN5CBike8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e343_ae, "_ZN4CBmx9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e349_ae, "_ZN5CBoat14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e351_ae, "_ZN5CBoat6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e352_ae, "_ZN5CBoat8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[352], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e354_ae, "_ZN5CHeli12GenerateHeliEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e356_ae, "_ZN5CHeli9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[356], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e357_ae, "_ZN5CHeli14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e361_ae, "_ZN5CHeli11UpdateHelisEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e362_ae, "_ZN13CMonsterTruck9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e363_ae, "_ZN13CMonsterTruck14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e369_ae, "_ZN6CPlane9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e370_ae, "_ZN6CPlane14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e373_ae, "_ZN9CQuadBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e375_ae, "_ZN9CQuadBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e376_ae, "_ZN9CQuadBike20ProcessControlInputsEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[376], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e377_ae, "_ZN8CTrailer9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e379_ae, "_ZN8CTrailer14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e380_ae, "_ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 10);
}
DT_TEST(vehicle_wave14, veh_w14_e389_ae, "_ZN6CTrain8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[389], g, 10);
}
```
