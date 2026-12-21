# Batch48 vehicle

Basis: HEAD `ada8068`, verified 15.184/18.265 (83,13%).
Batch47: `vehicle_wave14` 305 pass / 45 fail / 473 crash
(823 case). No verified claim is made here; verified only
from the integrator's on-device A/B rerun after `cases.inc`
regen. The local `libGTASA.so` read for disasm hashes
`ab39a4ce...`, not the locked target `12527bfd...`; the
target was not changed from this slice.

## Triase batch47 (TERAMATI dari jsonl)

- 405 entry terdaftar di jsonl; 106 entry crash di semua
  varian yang tersedia (daftar indeks di bawah).
- 19 crash `_y` tersisa persis: ctor CBike/CBmx/CHeli/
  CMonsterTruck/CPlane/CQuadBike/CTrailer (C1+C2 = 14)
  + 5 direct `SetupSuspensionLines`
  (automobile/bike/monster/quad/trailer).
- Ctor `_y` yang selamat dari crash: CAutomobile
  (mode>=3 argumen setupSuspensionLines=false, jadi tidak
  memanggilnya), CBoat, CTrain (tidak memanggilnya).
  Semua ctor `_y` yang masih crash mencapai suatu
  `SetupSuspensionLines` (heli/plane lewat base
  `CAutomobile(model, createdBy, 1)`; quad/trailer/monster
  memanggil versi own-class; bike own, bmx lewat base
  bike). Jadi crash ctor tersisa dan direct suspension
  berbagi jalur yang sama.
- Semua crash tercatat hanya `signal 11`, tanpa stack
  trace dan tanpa sisi orig/rev.

## Akar masalah (label jujur)

- TERAMATI (argumen node/model salah domain):
  `CVehicle::GetReplacementUpgrade(int)` /
  `RemoveReplacementUpgrade(int)` mencari frame hierarchy
  id dari argumen generik 0..2; child fixture ber-id
  1..24, id 0 tidak ditemukan, lalu
  `RwFrameForAllObjects(nullptr, ...)` tanpa null check.
  Sama untuk `AddReplacementUpgrade(upgrade, nodeId)`,
  `AddUpgrade(modelIndex, upgradeIndex)` (parent id dari
  UpgradePosnDesc entBuf+0x560 berisi pola byte warna),
  `AddVehicleUpgrade`/`RemoveVehicleUpgrade` (upgrade
  0..2, modId lane entBuf+0x23 = 0). Mode 5 memberi node
  id 5, upgrade model 400, posn desc parent id 5,
  modId=5 + replacement lane.
- TERAMATI (CreateInstance null): model-info generic
  vtable membuat `CreateInstance()` mengembalikan
  nullptr; `CreateUpgradeAtomic`/`CreateReplacementAtomic`/
  `AddReplacementUpgrade`/`AddUpgrade`/`AddVehicleUpgrade`
  deref atomic itu tanpa null check. Mode 5 memasang
  fake model-info vtable (slot 11/12 batch44) untuk semua
  entry, dengan return atomic view `clumpBuf+0x100` untuk
  keluarga upgrade/atomic dan clump untuk sisanya.
- TERAMATI (render lane mode<4): `SetupRender`/
  `ResetAfterRender`/Render/PreRender memanggil
  `RwRenderStateSet` yang deref `RwEngineInstance`
  BSS-null di mode<4, dan mode 3 meng-null-kan
  `m_pRwObject`. Entry-entry ini tidak pernah mendapat
  mode 4. Mode 5 = mode 4 (fake engine seed 28) + live
  clump/atomic/geometry/material di self dan model-info
  view + visible/lights-on lane.
- TERAMATI (argumen tipe salah): `SetComponentAtomicAlpha`
  menerima clump padahal butuh RpAtomic;
  `SetComponentRotation`/`SetTransmissionRotation`/
  `Create*Atomic` menerima frame standalone padahal
  parent/component harus node hierarchy; 
  `PickUpEntityWithWinch` menerima entBuf padahal butuh
  entity kendaraan; `DoPlaneGunFireFX` menerima col-model
  view padahal butuh weapon. Mode 5 mengarahkan argumen
  itu ke atomic/node-frame-5/veh-slot-1/weapon lane.
- INFERENSI (occupied-seat): `SetupPassenger` seat 0
  terisi mengembalikan passenger yang duduk;
  `FillVehicleWithPeds` dengan maxPassengers=1 dan
  driver+passenger terisi tidak memanggil spawn populasi.
  Jalur spawn live (model ped/streaming) tidak diklaim.
- BELUM TERBUKTI (akar suspension/ctor + trivial
  col-model): deref persis `SetupSuspensionLines`
  automobile/bike/monster/quad/trailer dan ctor terkait
  belum terbukti. Lane fixture yang dibaca jalur itu
  (ms_modelInfoPtrs -> entBuf, entBuf+0x30 col model,
  colData line/sphere/box, pHandling suspension, node
  frame hierarchy id 0..24 di plugin offset 0xC8, fake
  RwEngineInstance mode>=4) tampak valid;
  `SetupModelNodes`/`GetComponentWorldPosition` pass di
  frame yang sama. Diskriminator: `CVehicle::
  GetHeightAboveRoad` dan `IsSphereTouchingVehicle`
  crash di semua varian padahal body-nya trivial
  (model-info -> col model -> float) dan
  `GetSpecialColModel` pass lewat `GetColModel` yang
  sama. Mode 5 me-re-assert semua lane itu persis seperti
  seedSide; kalau `_z` e258/e272/suspension tetap crash,
  akarnya di luar lane body (setup/compare/global state
  yang belum terpetakan), bukan deref yang di-seed.
  Jangan klaim akar ini tertutup sebelum rerun.
- Tidak ada fix source: batch47 tidak membuktikan bug
  reversed vehicle baru. Fail-diff ctor `_y`
  automobile/boat/train @1192 orig=58 rev=24 (sesudah fix
  fadeIn/fadeOut batch47) adalah frontier fail terpisah,
  bukan crash, tidak disentuh slice ini.
- Diketahui tapi sengaja tidak disentuh (risiko veto
  semua mode): `CWorld::Players` di-memset/memcpy 0x400
  padahal ukuran simbol 0x3B0 di kedua lib (overflow
  men-zero-kan flag CWorld tetangga + kepala sectors;
  mengubahnya mengubah seeding semua mode), dan nama
  kGlobs dummy-engine `20CAEVehicleAudioEntity` yang
  salah mangling (batch46 sudah seed storage asli di
  seedVariant4; memperbaiki kGlobs mengubah snapshot
  mode>=1). Keduanya butuh keputusan integrator.

## Perubahan

- `device-test/native/tests/test_wave14.cpp` saja:
  header batch48, `seedVariant5` (mode 5 di atas mode 4),
  argumen mode-5 di `runEntry`, 106 case `_z` baru.
  Seeding/argumen mode<5 tidak berubah.
- `device-test/proposals/batch48/vehicle.md` — file ini.

Tidak ada file bersama (`cases.inc`, CMake, ledger, docs,
`RESULTS.md`), tidak commit/push/perangkat.

## Case baru (registration lines persis untuk integrator)

106 case `veh_w14_e<indeks>_z`, indeks:
11, 27, 37, 55, 56, 58, 68, 71, 72, 73, 74, 80, 81, 85, 86, 87, 89, 90, 92, 96, 97, 101, 120, 121, 124, 125, 127, 128, 133, 134, 136, 139, 144, 145, 150, 158, 159, 161, 165, 169, 170, 173, 178, 203, 209, 219, 221, 222, 241, 242, 248, 258, 263, 272, 276, 277, 281, 288, 291, 293, 296, 297, 305, 322, 323, 327, 328, 330, 331, 333, 334, 335, 336, 338, 339, 341, 342, 343, 345, 346, 348, 349, 351, 352, 354, 357, 361, 362, 363, 364, 369, 370, 373, 375, 377, 378, 379, 380, 381, 389, 390, 392, 393, 407, 409, 410

```cpp
DT_TEST(vehicle_wave14, veh_w14_e11_z, "_ZN11CAutomobile23DoHoverSuspensionRatiosEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[11], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e27_z, "_ZN11CAutomobile19PlaceOnRoadProperlyEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[27], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e37_z, "_ZN11CAutomobile22ProcessEntityCollisionEP7CEntityP9CColPoint") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[37], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e55_z, "_ZN11CAutomobile18SetUpWheelColModelEP9CColModel") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[55], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e56_z, "_ZN11CAutomobile20SetupDamageAfterLoadEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[56], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e58_z, "_ZN11CAutomobile20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e68_z, "_ZN11CAutomobile28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e71_z, "_ZN5CBike9BurstTyreEhb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[71], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e72_z, "_ZN5CBikeC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[72], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e73_z, "_ZN5CBikeC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[73], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e74_z, "_ZN5CBike19CalculateLeanMatrixEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[74], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e80_z, "_ZN5CBike29GetCorrectedWorldDoorPositionER7CVectorS0_S0_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[80], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e81_z, "_ZN5CBike19PlaceOnRoadProperlyEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[81], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e85_z, "_ZN5CBike19ProcessDrivingAnimsEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e86_z, "_ZN5CBike22ProcessEntityCollisionEP7CEntityP9CColPoint") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[86], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e87_z, "_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e89_z, "_ZN5CBike18SetRemoveAnimFlagsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[89], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e90_z, "_ZN5CBike18SetUpWheelColModelEP9CColModel") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[90], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e92_z, "_ZN5CBike20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e96_z, "_ZN4CBmxC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[96], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e97_z, "_ZN4CBmxC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[97], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e101_z, "_ZN4CBmx19ProcessDrivingAnimsEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e120_z, "_ZN5CHeliC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[120], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e121_z, "_ZN5CHeliC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[121], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e124_z, "_ZN5CHeli20Post_SearchLightConeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[124], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e125_z, "_ZN5CHeli19Pre_SearchLightConeEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[125], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e127_z, "_ZN5CHeli15SearchLightConeEi7CVectorS0_ffhhPS0_S1_S1_bffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e128_z, "_ZN5CHeli12SendDownSwatEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[128], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e133_z, "_ZN13CMonsterTruckC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[133], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e134_z, "_ZN13CMonsterTruckC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[134], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e136_z, "_ZN13CMonsterTruck22ProcessEntityCollisionEP7CEntityP9CColPoint") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e139_z, "_ZN13CMonsterTruck20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e144_z, "_ZN6CPlaneC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[144], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e145_z, "_ZN6CPlaneC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[145], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e150_z, "_ZN6CPlane21ProcessFlyingCarStuffEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e158_z, "_ZN9CQuadBikeC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[158], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e159_z, "_ZN9CQuadBikeC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[159], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e161_z, "_ZN9CQuadBike19ProcessDrivingAnimsEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[161], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e165_z, "_ZN9CQuadBike20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e169_z, "_ZN8CTrailerC1Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[169], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e170_z, "_ZN8CTrailerC2Eih") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[170], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e173_z, "_ZN8CTrailer22ProcessEntityCollisionEP7CEntityP9CColPoint") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[173], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e178_z, "_ZN8CTrailer20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e203_z, "_ZN6CTrain21RemoveOneMissionTrainEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e209_z, "_ZN6CTrain24SkipToNextAllowedStationEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e219_z, "_ZN8CVehicle21AddReplacementUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e221_z, "_ZN8CVehicle10AddUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e222_z, "_ZN8CVehicle17AddVehicleUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e241_z, "_ZN8CVehicle23CreateReplacementAtomicEP14CBaseModelInfoP7RwFrameibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e242_z, "_ZN8CVehicle19CreateUpgradeAtomicEP14CBaseModelInfoPK15UpgradePosnDescP7RwFrameb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e248_z, "_ZN8CVehicle15DoHeadLightBeamEiR7CMatrixh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e258_z, "_ZNK8CVehicle18GetHeightAboveRoadEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[258], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e263_z, "_ZN8CVehicle21GetReplacementUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[263], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e272_z, "_ZN8CVehicle23IsSphereTouchingVehicleEffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[272], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e276_z, "_ZN8CVehicle21PickUpEntityWithWinchEP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[276], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e277_z, "_ZN8CVehicle33PossiblyDropFreeFallBombForPlayerE13eOrdnanceTypeb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e281_z, "_ZN8CVehicle19ProcessDrivingAnimsEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[281], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e288_z, "_ZN8CVehicle30ReleasePickedUpEntityWithWinchEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[288], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e291_z, "_ZN8CVehicle24RemoveReplacementUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[291], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e293_z, "_ZN8CVehicle20RemoveVehicleUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[293], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e296_z, "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e297_z, "_ZN8CVehicle20SetComponentRotationEP7RwFrameifb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[297], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e305_z, "_ZN8CVehicle23SetTransmissionRotationEP7RwFrameff7CVectorb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[305], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e322_z, "_ZN11CAutomobile9BlowUpCarEP7CEntityh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[322], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e323_z, "_ZN11CAutomobile25BlowUpCarCutSceneNoExtrasEbbbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e327_z, "_ZN11CAutomobile9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e328_z, "_ZN11CAutomobile9ProcessAIERj") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[328], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e330_z, "_ZN11CAutomobile14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e331_z, "_ZN11CAutomobile28ProcessControlCollisionCheckEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[331], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e333_z, "_ZN11CAutomobile6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e334_z, "_ZN11CAutomobile8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e335_z, "_ZN5CBike9BlowUpCarEP7CEntityh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[335], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e336_z, "_ZN5CBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e338_z, "_ZN5CBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[338], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e339_z, "_ZN5CBike28ProcessControlCollisionCheckEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[339], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e341_z, "_ZN5CBike6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e342_z, "_ZN5CBike8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e343_z, "_ZN4CBmx9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e345_z, "_ZN4CBmx14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[345], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e346_z, "_ZN5CBoat9BlowUpCarEP7CEntityh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[346], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e348_z, "_ZN5CBoat9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[348], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e349_z, "_ZN5CBoat14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e351_z, "_ZN5CBoat6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e352_z, "_ZN5CBoat8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[352], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e354_z, "_ZN5CHeli12GenerateHeliEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e357_z, "_ZN5CHeli14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e361_z, "_ZN5CHeli11UpdateHelisEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e362_z, "_ZN13CMonsterTruck9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e363_z, "_ZN13CMonsterTruck14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e364_z, "_ZN13CMonsterTruck28ProcessControlCollisionCheckEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[364], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e369_z, "_ZN6CPlane9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e370_z, "_ZN6CPlane14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e373_z, "_ZN9CQuadBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e375_z, "_ZN9CQuadBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e377_z, "_ZN8CTrailer9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e378_z, "_ZN8CTrailer9ProcessAIERj") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[378], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e379_z, "_ZN8CTrailer14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e380_z, "_ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e381_z, "_ZN6CTrain27DoTrainGenerationAndRemovalEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[381], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e389_z, "_ZN6CTrain8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[389], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e390_z, "_ZN8CVehicle16DoPlaneGunFireFXEP7CWeaponR7CVectorS3_i") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[390], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e392_z, "_ZN8CVehicle19FillVehicleWithPedsEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[392], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e393_z, "_ZN8CVehicle22FireHeatSeakingMissileEP7CEntity13eOrdnanceTypeb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[393], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e407_z, "_ZN8CVehicle16ResetAfterRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[407], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e409_z, "_ZN8CVehicle14SetupPassengerEiibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[409], g, 5);
}
DT_TEST(vehicle_wave14, veh_w14_e410_z, "_ZN8CVehicle11SetupRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[410], g, 5);
}
```

## Ekspektasi rerun

- Total case vehicle_wave14: 823 -> 929 sesudah regen.
- Keluarga yang paling berpeluang bergerak dari crash ke
  pass/fail: upgrade/component (e219/e221/e222/e241/e242/
  e263/e291/e293/e296/e297/e305), render/setup/reset
  (e327/e333/e336/e341/e343/e348/e351/e362/e369/e373/
  e377/e407/e410), search-light/swat (e124/e125/e127/
  e128), passenger/peds (e392/e409), winch/bomb
  (e276/e277/e288), train chain (e203/e209/e380/e381),
  bike anim/lean/door/burst (e71/e74/e80/e85/e87/e89/
  e101/e161/e281).
- Keluarga yang tetap jujur diharapkan crash/fail:
  ProcessControl/ProcessAI/BlowUpCar/Teleport/generation
  (world/streaming/audio-device live), driving/rider
  anims (anim-blend live), heap upgrade atomic yang
  destroy/clone fixture frame, dan suspension/ctor +
  GetHeightAboveRoad/IsSphereTouchingVehicle bila akar
  BELUM TERBUKTI di atas bukan lane fixture.
- Verified TIDAK naik otomatis dari `_z` pass: varian
  crash lama tetap ada dan memveto simbol sampai
  retirement batch berikutnya (pola batch44 `_y` ->
  batch47 retirement). Ekspektasi batch48 adalah crash
  turun dan diskriminator akar, bukan verified naik.
- Compile-check host: `aarch64-linux-android26-clang++
  -O2 -std=c++17 -fPIC -fsyntax-only
  device-test/native/tests/test_wave14.cpp` OK.
  Ini bukan bukti verified.
