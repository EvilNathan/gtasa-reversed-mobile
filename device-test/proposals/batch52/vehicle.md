# Batch52 vehicle

Basis: HEAD `ded8bd3`, verified 15.395/18.265.
Batch51: `vehicle_wave14` 377 pass / 117 fail / 399
crash (893 case). Tidak ada klaim verified di sini;
verified hanya dari rerun A/B di perangkat oleh
integrator sesudah regen `cases.inc`. `libGTASA.so`
lokal untuk disasm ber-hash `ab39a4ce...`, bukan
target terkunci `12527bfd...`; target tidak diubah.
Tanpa commit/push/perangkat/file bersama;
syntax-check NDK saja (bawah).

## Triase batch51 (TERAMATI dari jsonl)

- 404 entry: 331 all-pass, 2 pass-tapi-terveto
  (e331/e364 ProcessControlCollisionCheck, pass
  hanya `_ac`), 71 belum pernah pass.
- Mode 8 (`_ac`, 75 case): 4 pass (e249/e253 lights,
  e331/e364), 46 fail, 25 crash. Mode 8 mengubah
  mayoritas crash lama jadi fail berdiferensiasi.
- Pensiun veto: 14 varian non-pass e331/e364
  (base/_v/_w/_x/_z/_aa/_ab per simbol) dihapus,
  klaim `_ac` dipertahankan.
- 71 belum pass semuanya dapat varian mode-9 `_ad`.
  Crash `_ac` tersisa 25: dmgDraw, rider anims,
  search-light, train mission 2, upgrade/component
  6, Render 3, Teleport 4, bike/bmx PreRender 2,
  boat/heli/plane ProcessControl 3, GenerateHeli,
  UpdateHelis, CreateMissionTrain.

## Akar masalah (label jujur)

- TERAMATI (ctor radio): orig `CVehicle` ctor
  `0x6A509C` tidak pernah menyimpan
  `m_nRadioStation` 0x6A0 (hanya tetangga
  0x6A1/0x6A2/0x6A3/0x6AA/0x6AB nol). Rev menolkan
  -- diff semua ctor @1696 orig=01 rev=00 (byte
  seeding fixture). Fix: assignment dihapus.
- TERAMATI (wheel-col gate): orig
  `SetUpWheelColModel` `0x67DBB4` mask model-531
  bit {8,40,48,49} = model {539,571,579,580}
  return false. Rev {525,532,571} -- model gate
  fixture 525 orig=1 rev=0. Fix set model.
- TERAMATI (wheel status): orig `UpdateWheelMatrix`
  `0x67A234` membandingkan wheel status ==1 saja;
  rev zero-scale status 2 (seeding damage j%3),
  menolkan modelling xx -- aux @7650 orig=80 rev=00,
  heli/plane PreRender @7648. Fix: zero-scale
  dihapus. Badan UpdateWheelMatrix selebihnya
  (hFlags/scale-ratio/steer sign) tetap simplifikasi
  BELUM TERBUKTI.
- TERAMATI (wake globals): `fTimeMult` BSS diisi
  global ctor 1.2/150 di orig, tetap 0 di proses
  test rev -- return wake orig=0.608 rev=1.
  `fShapeLength/fShapeTime/fRangeMult` .data
  0.4/0.05/0.6 (0x88CF7C..84). Fixture seed 29
  (mode>=9 saja) menyet keempatnya sama di kedua
  sisi. Formula wake/trailer fmadd/fminnm disamakan
  ke disasm (`0x68EFD4/0x68F070`, `0x69EA78`).
- TERAMATI (panel fixture): PreRender @2250
  orig=7c rev=7f adalah bit pointer fixture di
  `BouncingPanels[0].m_nBounceAxis` (mode 6 hanya
  menyet component -1). Mode 9: panel sane
  (component -1, axis 0, mult 1, sudut 0) + damage
  nol untuk automobile-family.
- BELUM TERBUKTI (suspension height): diff
  @2742/@2434 byte2 -0x40 di semua keluarga
  (automobile/bike/monster/quad/trailer) padahal
  formula height rev sama persis dengan disasm
  fmadd/fnmsub orig. Mode 9 lane diskriminasi:
  wheelScale 2 + frame pos z 5 pada entry
  suspension/ctor, supaya rerun membedakan suku
  wheelScale vs wheel-pos dari magnitudo diff.
- INFERENSI (lane mode 9): physical flags sane
  (bDoGravity+bUsesCollisionRecords; bit pattern
  byte 0x65 adalah diff ProcessBoatControl @101),
  PreRender misc node 19..24 null, rantai train
  diputus, pHelis null untuk GenerateHeli/
  UpdateHelis.
- BELUM TERBUKTI: ProcessControl moveSpeed.z
  @112 orig byte2=c0 rev=00 (heli terbalik),
  FlyingControl @106, ProcessBikeWheel @104,
  ProcessBoatControl badan penuh (rev stub vs orig
  besar 0x6AC53C), control inputs bike @2112 /
  quad @1521, crash Render/Teleport/upgrade/train/
  heli/rider/dmgDraw/search-light tersisa. Tail
  FX/world/streaming/anim-creation live tidak
  diklaim.

## Perubahan

- `source/game/Vehicles/Vehicle.cpp`: ctor tidak
  menyentuh m_nRadioStation.
- `source/game/Vehicles/Automobile.cpp`: gate
  SetUpWheelColModel {539,571,579,580};
  UpdateWheelMatrix tanpa zero-scale status 2.
- `source/game/Vehicles/Trailer.cpp`: height
  `std::fma` sesuai fnmsub/fmadd orig.
- `source/game/Vehicles/Boat.cpp`: wake radius/
  distSq/value `std::fma` + `std::fmin` sesuai
  disasm.
- `device-test/native/tests/test_wave14.cpp`:
  header batch52, kGlobs seed 29 wake (mode>=9),
  `seedVariant9` + dispatch mode 9, 14 case veto
  dipensiunkan, 71 case `_ad` baru. Seeding/
  argumen mode<9 tidak berubah.
- `device-test/proposals/batch52/vehicle.md` --
  file ini.

Tidak ada file bersama (`cases.inc`, CMake, ledger,
docs, `RESULTS.md`), tidak commit/push/perangkat.
Syntax-check NDK lulus: test_wave14.cpp +
Vehicle/Automobile/Trailer/Boat.cpp
(`aarch64-linux-android26-clang++ -fsyntax-only`;
satu warning pre-existing EventSoundQuietVtable).

## Case baru (registration lines persis untuk integrator)

71 case `veh_w14_e<indeks>_ad`, indeks:
4 5 55 58 66 68 72 73 87 92 96 97 105 106 112 120 121 127 133 134 139 144 145 158 159 165 169 170 178 182 183 203 209 219 221 222 227 228 241 242 256 278 279 296 327 330 333 334 336 340 341 342 343 349 351 352 354 356 357 361 362 363 369 370 373 375 376 377 379 380 389

```cpp
DT_TEST(vehicle_wave14, veh_w14_e4_ad, "_ZN11CAutomobileC1Eihh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e5_ad, "_ZN11CAutomobileC2Eihh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e55_ad, "_ZN11CAutomobile18SetUpWheelColModelEP9CColModel") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[55], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e58_ad, "_ZN11CAutomobile20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e66_ad, "_ZN11CAutomobile17UpdateWheelMatrixEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[66], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e68_ad, "_ZN11CAutomobile28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e72_ad, "_ZN5CBikeC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[72], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e73_ad, "_ZN5CBikeC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[73], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e87_ad, "_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e92_ad, "_ZN5CBike20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e96_ad, "_ZN4CBmxC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e97_ad, "_ZN4CBmxC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e105_ad, "_ZN5CBoatC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e106_ad, "_ZN5CBoatC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e112_ad, "_ZN5CBoat22IsVertexAffectedByWakeE7CVectorPS_sb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e120_ad, "_ZN5CHeliC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e121_ad, "_ZN5CHeliC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e127_ad, "_ZN5CHeli15SearchLightConeEi7CVectorS0_ffhhPS0_S1_S1_bffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e133_ad, "_ZN13CMonsterTruckC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e134_ad, "_ZN13CMonsterTruckC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e139_ad, "_ZN13CMonsterTruck20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e144_ad, "_ZN6CPlaneC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e145_ad, "_ZN6CPlaneC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e158_ad, "_ZN9CQuadBikeC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e159_ad, "_ZN9CQuadBikeC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e165_ad, "_ZN9CQuadBike20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e169_ad, "_ZN8CTrailerC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e170_ad, "_ZN8CTrailerC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e178_ad, "_ZN8CTrailer20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e182_ad, "_ZN6CTrainC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[182], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e183_ad, "_ZN6CTrainC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e203_ad, "_ZN6CTrain21RemoveOneMissionTrainEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e209_ad, "_ZN6CTrain24SkipToNextAllowedStationEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e219_ad, "_ZN8CVehicle21AddReplacementUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e221_ad, "_ZN8CVehicle10AddUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e222_ad, "_ZN8CVehicle17AddVehicleUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e227_ad, "_ZN8CVehicleC1Eh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[227], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e228_ad, "_ZN8CVehicleC2Eh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e241_ad, "_ZN8CVehicle23CreateReplacementAtomicEP14CBaseModelInfoP7RwFrameibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e242_ad, "_ZN8CVehicle19CreateUpgradeAtomicEP14CBaseModelInfoPK15UpgradePosnDescP7RwFrameb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e256_ad, "_ZN8CVehicle13FlyingControlE12eFlightModelffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[256], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e278_ad, "_ZN8CVehicle16ProcessBikeWheelER7CVectorS1_S1_S1_iffffcPfP11tWheelState17eBikeWheelSpecialt") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e279_ad, "_ZN8CVehicle18ProcessBoatControlEP17tBoatHandlingDataRfbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e296_ad, "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e327_ad, "_ZN11CAutomobile9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e330_ad, "_ZN11CAutomobile14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e333_ad, "_ZN11CAutomobile6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e334_ad, "_ZN11CAutomobile8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e336_ad, "_ZN5CBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e340_ad, "_ZN5CBike20ProcessControlInputsEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e341_ad, "_ZN5CBike6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e342_ad, "_ZN5CBike8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e343_ad, "_ZN4CBmx9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e349_ad, "_ZN5CBoat14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e351_ad, "_ZN5CBoat6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e352_ad, "_ZN5CBoat8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[352], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e354_ad, "_ZN5CHeli12GenerateHeliEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e356_ad, "_ZN5CHeli9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[356], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e357_ad, "_ZN5CHeli14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e361_ad, "_ZN5CHeli11UpdateHelisEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e362_ad, "_ZN13CMonsterTruck9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e363_ad, "_ZN13CMonsterTruck14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e369_ad, "_ZN6CPlane9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e370_ad, "_ZN6CPlane14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e373_ad, "_ZN9CQuadBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e375_ad, "_ZN9CQuadBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e376_ad, "_ZN9CQuadBike20ProcessControlInputsEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[376], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e377_ad, "_ZN8CTrailer9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e379_ad, "_ZN8CTrailer14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e380_ad, "_ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 9);
}
DT_TEST(vehicle_wave14, veh_w14_e389_ad, "_ZN6CTrain8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[389], g, 9);
}
```
