# Batch51 vehicle

Basis: HEAD `004e8bc`, verified 15.345/18.265.
Batch50: `vehicle_wave14` 365 pass / 79 fail / 512 crash
(956 case). Tidak ada klaim verified di sini; verified
hanya dari rerun A/B di perangkat oleh integrator
sesudah regen `cases.inc`. `libGTASA.so` lokal untuk
disasm ber-hash `ab39a4ce...`, bukan target terkunci
`12527bfd...`; target tidak diubah. Tanpa
commit/push/perangkat/file bersama; syntax-check host
saja (bawah).

## Triase batch50 (TERAMATI dari jsonl)

- 404 entry: 306 all-pass, 23 pass-tapi-terveto,
  75 belum pernah pass.
- Mode 7 (`_ab`, 60 case): 23 pass / 5 fail / 32 crash.
  23 pass itu persis set veto (pass hanya `_ab`):
  85 89 101 128 136 150 161 248 276 277 281 288 322 323 335 338 339 345 346 381 390 392 393.
  5 fail: PreRender 327/362/369/373/377.
- Pensiun veto: 138 varian non-pass (6 per simbol)
  dihapus, klaim `_ab` dipertahankan. Daftar persis
  di bawah.
- 75 belum pass = crash `_ab` 32 + frontier fail
  (ctor/suspension/lights/wheel-col/wake/control-
  inputs/PreRender heli-plane/UpdateWheelMatrix/
  FlyingControl/ProcessBikeWheel/ProcessBoatControl).
  Semua 75 dapat varian mode-8 `_ac` (tugas batch51:
  simbol crash/fail belum pass).

## Akar masalah (label jujur)

- TERAMATI (lights stub rev): `DoHeadLightEffect`/
  `DoTailLightEffect` rev menyet `m_bLightOn*` dan
  return true kecuali disabled/force-off. Orig
  `0x6B4368`/`0x6B4DB8`: gate
  `MobileSettings::settings[4]==0` -> false, dummy
  structure nol + side 1 -> false (head indeks
  `(side<<1)*0xC`, tail `((side<<1)|1)*0xC`), return
  `!disabled`, TIDAK menyet bit lampu; pemanggil
  `DoVehicleLights` menyimpan return ke bit
  (`0x6B53A8` bfxil). Ini diff e249/e253
  (orig=0 rev=1; settings[4]=0 di proses test) dan
  PreRender automobile-family @1824 (orig=00
  rev=0f). Fix source: gate + return sesuai orig,
  `DoVehicleLights` assign bit dari return. Badan
  corona/beam tetap BELUM TERBUKTI.
- TERAMATI (ctor AutoPilot): orig `CVehicle` ctor
  `strh 0xFFFF` hanya di Region node
  (0x4C0/4C4/4C8, aPathNodeList 0x528..), Index dan
  TargetCoors tidak disentuh. Rev: NSDMI
  `CNodeAddress` + `SetEmpty()` menulis Index=0xFFFF
  (diff @1322 orig=40 rev=ff) dan NSDMI `CVector`
  menolkan TargetCoors (diff @1314 orig=50 rev=00).
  Fix: NSDMI `CNodeAddress` dihapus (pemakai lokal
  `closest` sudah `SetEmpty()` eksplisit), ctor
  menulis Region saja, `TargetCoors` jadi union
  tidak terinisialisasi default.
- TERAMATI (train ctor): orig `str wzr [x19,#0x4F8]`
  ActualSpeed=0 utuh; rev hanya byte rendah
  (diff @1274 orig=00 rev=20). Fix
  `AutoPilot.ActualSpeed = 0.0f`.
- TERAMATI (suspension fmadd): orig line-end
  `fmadd wheelScale*-0.5 + (lower-upper)` lalu
  `+ start` (0x66EF94), height `fnmsub`+`fmadd`
  (0x66F034). Rev mul/add terpisah asosiasi beda:
  diff m_fLineLength @2724, bike height @2434,
  monster rear height @2742. Fix `std::fma` di
  Automobile/Bike/Trailer line-end + height,
  MonsterTruck height.
- TERAMATI (bool return): `SetUpWheelColModel`
  entry flags 0 membandingkan return bool selebar
  register (orig=1 rev=-1); flags kini 32 (bool,
  byte rendah saja, pola entry bool lain). State
  diff kedua e55 BELUM TERBUKTI.
- INFERENSI (lane mode 8): kendaraan quiescent
  (mesin/lampu mati, kecepatan/pedal nol, health
  1000, tanpa occupant/tow/damage-entity,
  mission/tempaction 0; entry anim mempertahankan
  ped civilian mode 7), bike/bmx PreRender status 4
  (gate partikel roda status<4 di source) +
  col-processed clear, Render node misc 19..24
  null + dirt 0 + remap null, frame spare upgrade
  parent node 0 (mode 7 null), Teleport ratio 1 +
  ground physical null.
- BELUM TERBUKTI: crash ProcessControl/Render/
  Teleport/upgrade/train/heli/search-light/rider
  anims/dmgDraw/SetComponentAtomicAlpha tersisa;
  tail FX/world/streaming/anim-creation live tidak
  diklaim. `UpdateWheelMatrix` rev adalah
  simplifikasi vs orig (hFlags/scale-ratio/steer
  sign di disasm 0x679E00) -- tidak ditulis ulang
  slice ini. Diff fail lain (wake, FlyingControl,
  ProcessBikeWheel/BoatControl, control inputs,
  heli/plane PreRender aux @7648) belum tertutup.

## Perubahan

- `source/game/Vehicles/Vehicle.cpp`: gate/return
  DoHead/TailLightEffect, bit lampu dari return di
  DoVehicleLights, ctor Region-only.
- `source/game/Vehicles/Vehicle.h`: TargetCoors
  union tidak terinisialisasi default.
- `source/game/Vehicles/CarCtrl.h`: NSDMI
  CNodeAddress dihapus.
- `source/game/Vehicles/Train.cpp`: ActualSpeed=0
  utuh.
- `source/game/Vehicles/Automobile.cpp`,
  `Bike.cpp`, `Trailer.cpp`, `MonsterTruck.cpp`:
  suspension `std::fma` sesuai fmadd/fnmsub orig.
- `device-test/native/tests/test_wave14.cpp`:
  header batch51, flags bool e55, `seedVariant8` +
  dispatch mode 8, 138 case veto dipensiunkan,
  75 case `_ac` baru. Seeding/argumen mode<8 tidak
  berubah kecuali flags e55.
- `device-test/proposals/batch51/vehicle.md` --
  file ini.

Tidak ada file bersama (`cases.inc`, CMake, ledger,
docs, `RESULTS.md`), tidak commit/push/perangkat.

## Case baru (registration lines persis untuk integrator)

75 case `veh_w14_e<indeks>_ac`, indeks:
4 5 55 58 66 68 72 73 87 92 96 97 105 106 112 120 121 127 133 134 139 144 145 158 159 165 169 170 178 182 183 203 209 219 221 222 227 228 241 242 249 253 256 278 279 296 327 330 331 333 334 336 340 341 342 343 349 351 352 354 356 357 361 362 363 364 369 370 373 375 376 377 379 380 389

```cpp
DT_TEST(vehicle_wave14, veh_w14_e4_ac, "_ZN11CAutomobileC1Eihh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[4], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e5_ac, "_ZN11CAutomobileC2Eihh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[5], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e55_ac, "_ZN11CAutomobile18SetUpWheelColModelEP9CColModel") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[55], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e58_ac, "_ZN11CAutomobile20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e66_ac, "_ZN11CAutomobile17UpdateWheelMatrixEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[66], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e68_ac, "_ZN11CAutomobile28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e72_ac, "_ZN5CBikeC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[72], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e73_ac, "_ZN5CBikeC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[73], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e87_ac, "_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e92_ac, "_ZN5CBike20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e96_ac, "_ZN4CBmxC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e97_ac, "_ZN4CBmxC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e105_ac, "_ZN5CBoatC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[105], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e106_ac, "_ZN5CBoatC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[106], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e112_ac, "_ZN5CBoat22IsVertexAffectedByWakeE7CVectorPS_sb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[112], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e120_ac, "_ZN5CHeliC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e121_ac, "_ZN5CHeliC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e127_ac, "_ZN5CHeli15SearchLightConeEi7CVectorS0_ffhhPS0_S1_S1_bffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e133_ac, "_ZN13CMonsterTruckC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e134_ac, "_ZN13CMonsterTruckC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e139_ac, "_ZN13CMonsterTruck20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e144_ac, "_ZN6CPlaneC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e145_ac, "_ZN6CPlaneC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e158_ac, "_ZN9CQuadBikeC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e159_ac, "_ZN9CQuadBikeC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e165_ac, "_ZN9CQuadBike20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e169_ac, "_ZN8CTrailerC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e170_ac, "_ZN8CTrailerC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e178_ac, "_ZN8CTrailer20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e182_ac, "_ZN6CTrainC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[182], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e183_ac, "_ZN6CTrainC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[183], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e203_ac, "_ZN6CTrain21RemoveOneMissionTrainEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e209_ac, "_ZN6CTrain24SkipToNextAllowedStationEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e219_ac, "_ZN8CVehicle21AddReplacementUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e221_ac, "_ZN8CVehicle10AddUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e222_ac, "_ZN8CVehicle17AddVehicleUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e227_ac, "_ZN8CVehicleC1Eh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[227], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e228_ac, "_ZN8CVehicleC2Eh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[228], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e241_ac, "_ZN8CVehicle23CreateReplacementAtomicEP14CBaseModelInfoP7RwFrameibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e242_ac, "_ZN8CVehicle19CreateUpgradeAtomicEP14CBaseModelInfoPK15UpgradePosnDescP7RwFrameb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e249_ac, "_ZN8CVehicle17DoHeadLightEffectEiR7CMatrixhh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[249], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e253_ac, "_ZN8CVehicle17DoTailLightEffectEiR7CMatrixhhjh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[253], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e256_ac, "_ZN8CVehicle13FlyingControlE12eFlightModelffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[256], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e278_ac, "_ZN8CVehicle16ProcessBikeWheelER7CVectorS1_S1_S1_iffffcPfP11tWheelState17eBikeWheelSpecialt") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[278], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e279_ac, "_ZN8CVehicle18ProcessBoatControlEP17tBoatHandlingDataRfbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[279], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e296_ac, "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e327_ac, "_ZN11CAutomobile9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e330_ac, "_ZN11CAutomobile14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e331_ac, "_ZN11CAutomobile28ProcessControlCollisionCheckEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[331], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e333_ac, "_ZN11CAutomobile6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e334_ac, "_ZN11CAutomobile8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e336_ac, "_ZN5CBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e340_ac, "_ZN5CBike20ProcessControlInputsEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[340], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e341_ac, "_ZN5CBike6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e342_ac, "_ZN5CBike8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e343_ac, "_ZN4CBmx9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e349_ac, "_ZN5CBoat14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e351_ac, "_ZN5CBoat6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e352_ac, "_ZN5CBoat8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[352], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e354_ac, "_ZN5CHeli12GenerateHeliEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e356_ac, "_ZN5CHeli9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[356], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e357_ac, "_ZN5CHeli14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e361_ac, "_ZN5CHeli11UpdateHelisEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e362_ac, "_ZN13CMonsterTruck9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e363_ac, "_ZN13CMonsterTruck14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e364_ac, "_ZN13CMonsterTruck28ProcessControlCollisionCheckEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[364], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e369_ac, "_ZN6CPlane9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e370_ac, "_ZN6CPlane14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e373_ac, "_ZN9CQuadBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e375_ac, "_ZN9CQuadBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e376_ac, "_ZN9CQuadBike20ProcessControlInputsEh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[376], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e377_ac, "_ZN8CTrailer9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e379_ac, "_ZN8CTrailer14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e380_ac, "_ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 8);
}
DT_TEST(vehicle_wave14, veh_w14_e389_ac, "_ZN6CTrain8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[389], g, 8);
}
```

## Case dipensiunkan (138, persis)

Klaim pass yang dipertahankan (23): `veh_w14_e<indeks>_ab`
untuk indeks veto di atas.

```text
veh_w14_e85
veh_w14_e85_v
veh_w14_e85_w
veh_w14_e85_x
veh_w14_e85_z
veh_w14_e85_aa
veh_w14_e89
veh_w14_e89_v
veh_w14_e89_w
veh_w14_e89_x
veh_w14_e89_z
veh_w14_e89_aa
veh_w14_e101
veh_w14_e101_v
veh_w14_e101_w
veh_w14_e101_x
veh_w14_e101_z
veh_w14_e101_aa
veh_w14_e128
veh_w14_e128_v
veh_w14_e128_w
veh_w14_e128_x
veh_w14_e128_z
veh_w14_e128_aa
veh_w14_e136
veh_w14_e136_v
veh_w14_e136_w
veh_w14_e136_x
veh_w14_e136_z
veh_w14_e136_aa
veh_w14_e150
veh_w14_e150_v
veh_w14_e150_w
veh_w14_e150_x
veh_w14_e150_z
veh_w14_e150_aa
veh_w14_e161
veh_w14_e161_v
veh_w14_e161_w
veh_w14_e161_x
veh_w14_e161_z
veh_w14_e161_aa
veh_w14_e248
veh_w14_e248_v
veh_w14_e248_w
veh_w14_e248_x
veh_w14_e248_z
veh_w14_e248_aa
veh_w14_e276
veh_w14_e276_v
veh_w14_e276_w
veh_w14_e276_x
veh_w14_e276_z
veh_w14_e276_aa
veh_w14_e277
veh_w14_e277_v
veh_w14_e277_w
veh_w14_e277_x
veh_w14_e277_z
veh_w14_e277_aa
veh_w14_e281
veh_w14_e281_v
veh_w14_e281_w
veh_w14_e281_x
veh_w14_e281_z
veh_w14_e281_aa
veh_w14_e288
veh_w14_e288_v
veh_w14_e288_w
veh_w14_e288_x
veh_w14_e288_z
veh_w14_e288_aa
veh_w14_e322
veh_w14_e322_v
veh_w14_e322_w
veh_w14_e322_x
veh_w14_e322_z
veh_w14_e322_aa
veh_w14_e323
veh_w14_e323_v
veh_w14_e323_w
veh_w14_e323_x
veh_w14_e323_z
veh_w14_e323_aa
veh_w14_e335
veh_w14_e335_v
veh_w14_e335_w
veh_w14_e335_x
veh_w14_e335_z
veh_w14_e335_aa
veh_w14_e338
veh_w14_e338_v
veh_w14_e338_w
veh_w14_e338_x
veh_w14_e338_z
veh_w14_e338_aa
veh_w14_e339
veh_w14_e339_v
veh_w14_e339_w
veh_w14_e339_x
veh_w14_e339_z
veh_w14_e339_aa
veh_w14_e345
veh_w14_e345_v
veh_w14_e345_w
veh_w14_e345_x
veh_w14_e345_z
veh_w14_e345_aa
veh_w14_e346
veh_w14_e346_v
veh_w14_e346_w
veh_w14_e346_x
veh_w14_e346_z
veh_w14_e346_aa
veh_w14_e381
veh_w14_e381_v
veh_w14_e381_w
veh_w14_e381_x
veh_w14_e381_z
veh_w14_e381_aa
veh_w14_e390
veh_w14_e390_v
veh_w14_e390_w
veh_w14_e390_x
veh_w14_e390_z
veh_w14_e390_aa
veh_w14_e392
veh_w14_e392_v
veh_w14_e392_w
veh_w14_e392_x
veh_w14_e392_z
veh_w14_e392_aa
veh_w14_e393
veh_w14_e393_v
veh_w14_e393_w
veh_w14_e393_x
veh_w14_e393_z
veh_w14_e393_aa
```

## Cek host + ekspektasi rerun

- Syntax-check host TERAMATI lolos (bukan bukti
  verified): NDK `aarch64-linux-android26-clang++`
  `-O2 -std=c++17 -fPIC -fsyntax-only`
  `test_wave14.cpp` OK; source dengan `-Isource`:
  Vehicle/Train/Automobile/Bike/Trailer/
  MonsterTruck/CarCtrl OK (warning offsetof lama).
- Self-check TERAMATI: total case 956 - 138 + 75 =
  893; tidak ada nama duplikat; 138 nama pensiun
  tidak ada lagi; 23 klaim `_ab` tetap ada; 75
  `_ac` ada, mode 8, indeks `kEntries` cocok.
- Ekspektasi rerun (INFERENSI): integrator regen
  `cases.inc` dulu. Pensiun veto bisa menaikkan
  verified bila klaim `_ab` rerun pass. Fix source
  lights/ctor/train/suspension bisa mengubah
  varian lama e249/e253, ctor family, suspension
  family, PreRender automobile-family dari fail ke
  pass -- dibaca dari jsonl rerun, bukan diklaim
  di sini. Pass `_ac` saja tidak menaikkan verified
  selama varian lama simbol itu masih ada.
