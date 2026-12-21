# Batch49 vehicle

Basis: HEAD `ae536c4`, verified 15.230/18.265 (83,38%).
Batch48: `vehicle_wave14` 326 pass / 65 fail / 538 crash
(929 case). No verified claim is made here; verified only
from the integrator's on-device A/B rerun after `cases.inc`
regen. The local `libGTASA.so` read for disasm hashes
`ab39a4ce...`, not the locked target `12527bfd...`; the
target was not changed from this slice. ADB offline:
host compile-check only.

## Triase batch48 (TERAMATI dari jsonl)

- 404 entry terdaftar; 65 entry crash di semua varian,
  persis set crash `_z` mode 5. 21 entry `_z` pass masih
  terveto varian crash lama (retirement = scope
  integrator, tidak disentuh slice ini), 20 `_z` fail
  (ctor/suspension/SetUpWheelColModel) adalah frontier
  fail terpisah.
- Mode 5 membuktikan lane suspension/ctor/col-model:
  ctor + `SetupSuspensionLines` `_z` sekarang fail-diff,
  `GetHeightAboveRoad`/`IsSphereTouchingVehicle` pass.
  Akar BELUM TERBUKTI batch48 tertutup sebagai lane
  fixture (bukan deref body).
- Cluster crash tersisa terbesar: ProcessControl family
  12 (9 ProcessControl + 3 ProcessControlCollisionCheck),
  PreRender/Render 11, upgrade/component 8
  (e219/e221/e222/e241/e242/e296/e297/e305),
  driving/rider anims 6, Teleport 4, BlowUpCar 4,
  train 4, heli khusus 4, winch/bomb/missile/gun/fill 7,
  misc 5 (e56/e68/e71/e136/e150).
- Diskriminator: `CVehicle::PreRender/Render`,
  heli/plane/train Render pass di base; heli PreRender
  fail bukan crash. Jadi lane render dasar sehat, tail
  subclass yang crash.

## Akar masalah (label jujur)

- TERAMATI (BSS stub rev): `RwFrameGetMatrix` /
  `RpAtomicGetFrame` dideklarasikan extern di
  `Vehicle.cpp`, padahal di orig keduanya makro inline
  (frame+0x20 modelling, atomic+0x08 object.parent;
  disasm `CreateUpgradeAtomic` 0x6B0F7C,
  `SetComponentRotation` 0x6AC308). Simbolnya tidak ada
  di kedua lib; di `libdtrev.so` keduanya slot BSS
  (`b _Z16RwFrameGetMatrixP7RwFrame`,
  `b _Z16RpAtomicGetFrameP8RpAtomic`), jadi sisi rev
  memanggil alamat BSS = crash untuk semua entry
  upgrade/component. Sama untuk `CCustomCarPlateMgr2`
  (nyata: `CCustomCarPlateMgr`, tail
  `RpMaterial*/uint8`, simbol
  `_ZN18CCustomCarPlateMgr29SetupClumpAfterVehicleUpgradeEP7RpClumpP10RpMaterialh`
  ada di kedua lib; deklarasi lama BSS stub).
- TERAMATI (layout PC vs mobile): `UpgradePosnDesc` di
  `Vehicle.cpp` memakai layout PC (mi+0x560, stride
  0x1C, quat+0/pos+0x10/parent int16 +0x1A). Orig
  `AddUpgrade` 0x6B05A4: descriptor di structure
  (mi+0x90)+0xB4, stride 0x20, pos+0/quat+0xC/parent
  int32 +0x1C (header DWARF `VehicleModelInfo.h` sudah
  benar: size 0x20, parentCompId 0x1C). Switch damaged
  (jump table 0x76254C, dibaca dari file): 0->3, 1->4,
  2->5, 6->7, 12->13; indeks lain memakai desc sama
  untuk atomic damaged, dam desc parentCompId -1 juga
  fallback ke desc sama. Lane structure fixture berisi
  pointer frame di sana, jadi parent id orig = bit
  pointer.
- TERAMATI (offset geometry/flags): `SetComponentAtomicAlpha`
  + `SetupUpgradeAtomicRendering` membaca geometry di
  atomic+0x18, flags geometry+0x18. Orig 0x6ADB28:
  `ldr x0,[x0,#0x30]`, `ldr w8,[x0,#0x10]`, `orr #0x40`.
  Flag `CreateUpgradeAtomic` orig 0x800/0x400 (rev
  0x100/0x200), flag alpha 0x40 (rev 0x400), flag matrix
  replacement di matrix+0xC (rev +0x40, di luar matrix).
  `AddReplacementUpgrade` orig 0x6B0390: atomic utama
  lewat `CreateReplacementAtomic`, exhaust node 19 +
  handling+0xCD bit 5 (rev node 18 + byte 0xC8 utuh),
  plate node 12/13 (rev 16/17), gerbang damaged
  `AsDamageAtomicModelInfoPtr()` vtable slot 3 (rev
  byte tipe mi+0x22==6).
- TERAMATI (audio this salah): `Automobile.cpp` memberi
  `this` kendaraan ke metode `CAEVehicleAudioEntity`
  (12 situs `Audio*(this)`); orig `ProcessControl`
  0x674600 `add x0, x19, #0x198` = `m_VehicleAudioEntity`
  embedded (Bike/Boat/Train sudah benar). Jalur
  ProcessControl + PreRender swinging-door crash
  rev-side di audio.
- TERAMATI (fixture bouncing panel): lane
  `BouncingPanels` fixture men-seed pointer node di atas
  `m_nComponentIndex` (int16 di 0x8C8), jadi
  `CAutomobile::PreRender` mengindeks
  `m_aCarNodes[bit-pointer]`.
- INFERENSI (lane mode 6): atomic/geometry/material
  proper (materials array -> material view, lFrame
  atomic ter-link ke node 0 saja, callback render/sync
  = fakeGeneric, flags byte 0 sehingga `RpClumpRender`
  melewati callback), descriptor upgrade layout benar,
  render live-clump tapi lampu/mesin mati, ProcessControl
  tanpa occupant/tow/ground + status 3 idle-skip,
  bouncing-panel component -1, pintu missing, wheel
  counts nol, node damage null untuk
  `SetupDamageAfterLoad`, ban bike sudah burst.
  Tail FX/shadow/anim-occupant adalah state dunia live,
  tidak diklaim.
- BELUM TERBUKTI: `DoHeadLightBeam` rev masih stub
  kosong `{}` (orig 0x6B4744, ~0x3C4 byte, baca dummy
  structure+side*0x18); e248 `_aa` diharapkan fail/crash
  orig-side corona, bukan ditutup slice ini. Driving/
  rider anims, BlowUpCar/Teleport/generation tetap
  butuh anim-blend/world/streaming live.

## Perubahan

- `source/game/Vehicles/Vehicle.cpp`: getter RW inline,
  alias `SetupClumpAfterVehicleUpgrade` ke simbol nyata,
  layout/offset/flag upgrade-component sesuai orig,
  `AddReplacementUpgrade`/`AddUpgrade` ditulis ulang
  mengikuti disasm orig.
- `source/game/Vehicles/Automobile.cpp`: 12 situs
  `Audio*(this)` -> `Audio*(&m_VehicleAudioEntity)`.
- `device-test/native/tests/test_wave14.cpp`: header
  batch49, `seedVariant6` (mode 6 di atas mode 5),
  dispatch mode 6, 65 case `_aa` baru. Seeding/argumen
  mode<6 tidak berubah.
- `device-test/proposals/batch49/vehicle.md` — file ini.

Tidak ada file bersama (`cases.inc`, CMake, ledger, docs,
`RESULTS.md`), tidak commit/push/perangkat/samptest/lib/
aset/TARGET.md.

## Case baru (registration lines persis untuk integrator)

65 case `veh_w14_e<indeks>_aa`, indeks:
56, 68, 71, 85, 87, 89, 101, 127, 128, 136, 150, 161, 203, 209, 219, 221, 222, 241, 242, 248, 276, 277, 281, 288, 296, 297, 305, 322, 323, 327, 330, 331, 333, 334, 335, 336, 338, 339, 341, 342, 343, 345, 346, 348, 349, 351, 352, 354, 357, 361, 362, 363, 364, 369, 370, 373, 375, 377, 379, 380, 381, 389, 390, 392, 393

```cpp
DT_TEST(vehicle_wave14, veh_w14_e56_aa, "_ZN11CAutomobile20SetupDamageAfterLoadEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[56], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e68_aa, "_ZN11CAutomobile28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e71_aa, "_ZN5CBike9BurstTyreEhb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[71], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e85_aa, "_ZN5CBike19ProcessDrivingAnimsEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e87_aa, "_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e89_aa, "_ZN5CBike18SetRemoveAnimFlagsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[89], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e101_aa, "_ZN4CBmx19ProcessDrivingAnimsEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e127_aa, "_ZN5CHeli15SearchLightConeEi7CVectorS0_ffhhPS0_S1_S1_bffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e128_aa, "_ZN5CHeli12SendDownSwatEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[128], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e136_aa, "_ZN13CMonsterTruck22ProcessEntityCollisionEP7CEntityP9CColPoint") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e150_aa, "_ZN6CPlane21ProcessFlyingCarStuffEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e161_aa, "_ZN9CQuadBike19ProcessDrivingAnimsEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[161], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e203_aa, "_ZN6CTrain21RemoveOneMissionTrainEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e209_aa, "_ZN6CTrain24SkipToNextAllowedStationEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e219_aa, "_ZN8CVehicle21AddReplacementUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e221_aa, "_ZN8CVehicle10AddUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e222_aa, "_ZN8CVehicle17AddVehicleUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e241_aa, "_ZN8CVehicle23CreateReplacementAtomicEP14CBaseModelInfoP7RwFrameibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e242_aa, "_ZN8CVehicle19CreateUpgradeAtomicEP14CBaseModelInfoPK15UpgradePosnDescP7RwFrameb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e248_aa, "_ZN8CVehicle15DoHeadLightBeamEiR7CMatrixh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e276_aa, "_ZN8CVehicle21PickUpEntityWithWinchEP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[276], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e277_aa, "_ZN8CVehicle33PossiblyDropFreeFallBombForPlayerE13eOrdnanceTypeb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e281_aa, "_ZN8CVehicle19ProcessDrivingAnimsEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[281], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e288_aa, "_ZN8CVehicle30ReleasePickedUpEntityWithWinchEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[288], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e296_aa, "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e297_aa, "_ZN8CVehicle20SetComponentRotationEP7RwFrameifb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[297], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e305_aa, "_ZN8CVehicle23SetTransmissionRotationEP7RwFrameff7CVectorb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[305], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e322_aa, "_ZN11CAutomobile9BlowUpCarEP7CEntityh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[322], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e323_aa, "_ZN11CAutomobile25BlowUpCarCutSceneNoExtrasEbbbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e327_aa, "_ZN11CAutomobile9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e330_aa, "_ZN11CAutomobile14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e331_aa, "_ZN11CAutomobile28ProcessControlCollisionCheckEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[331], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e333_aa, "_ZN11CAutomobile6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e334_aa, "_ZN11CAutomobile8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e335_aa, "_ZN5CBike9BlowUpCarEP7CEntityh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[335], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e336_aa, "_ZN5CBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e338_aa, "_ZN5CBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[338], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e339_aa, "_ZN5CBike28ProcessControlCollisionCheckEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[339], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e341_aa, "_ZN5CBike6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e342_aa, "_ZN5CBike8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e343_aa, "_ZN4CBmx9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e345_aa, "_ZN4CBmx14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[345], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e346_aa, "_ZN5CBoat9BlowUpCarEP7CEntityh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[346], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e348_aa, "_ZN5CBoat9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[348], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e349_aa, "_ZN5CBoat14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e351_aa, "_ZN5CBoat6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e352_aa, "_ZN5CBoat8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[352], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e354_aa, "_ZN5CHeli12GenerateHeliEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e357_aa, "_ZN5CHeli14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e361_aa, "_ZN5CHeli11UpdateHelisEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e362_aa, "_ZN13CMonsterTruck9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e363_aa, "_ZN13CMonsterTruck14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e364_aa, "_ZN13CMonsterTruck28ProcessControlCollisionCheckEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[364], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e369_aa, "_ZN6CPlane9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e370_aa, "_ZN6CPlane14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e373_aa, "_ZN9CQuadBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e375_aa, "_ZN9CQuadBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e377_aa, "_ZN8CTrailer9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e379_aa, "_ZN8CTrailer14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e380_aa, "_ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e381_aa, "_ZN6CTrain27DoTrainGenerationAndRemovalEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[381], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e389_aa, "_ZN6CTrain8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[389], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e390_aa, "_ZN8CVehicle16DoPlaneGunFireFXEP7CWeaponR7CVectorS3_i") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[390], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e392_aa, "_ZN8CVehicle19FillVehicleWithPedsEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[392], g, 6);
}
DT_TEST(vehicle_wave14, veh_w14_e393_aa, "_ZN8CVehicle22FireHeatSeakingMissileEP7CEntity13eOrdnanceTypeb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[393], g, 6);
}
```

## Ekspektasi rerun

- Total case vehicle_wave14: 929 -> 994 sesudah regen.
- Keluarga yang paling berpeluang bergerak dari crash ke
  pass/fail: upgrade/component (e219/e221/e222/e241/
  e242/e296/e297/e305, akar BSS+layout tertutup source),
  PreRender/Render automobile-family (e327/e333/e362/
  e369/e373/e377, audio-this + bouncing-panel +
  lampu-mati), ProcessControl automobile-family
  (e330/e357/e363/e370/e375/e379, audio-this + idle-skip),
  e56 (node damage null), e71 (sudah burst).
- Keluarga yang tetap jujur diharapkan crash/fail:
  driving/rider anims (anim-blend live), BlowUpCar/
  Teleport/generation (world/streaming/audio-device
  live), e248 DoHeadLightBeam (stub rev kosong),
  ProcessControl bike/bmx/boat (fisika live), train
  chain, search-light/swat.
- Verified TIDAK naik otomatis dari `_aa` pass: varian
  crash lama tetap memveto simbol sampai retirement
  batch berikutnya, dan 21 simbol `_z`-pass batch48
  juga masih terveto. Ekspektasi batch49 adalah crash
  turun + diskriminator akar, bukan verified naik.
- Compile-check host (PATH jdk17):
  `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -fsyntax-only device-test/native/tests/test_wave14.cpp`
  OK; `source/game/Vehicles/Vehicle.cpp` +
  `Automobile.cpp` dengan `-Isource` OK (warning lama
  undefined-internal saja). Ini bukan bukti verified.
