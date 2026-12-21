# Batch58 vehicle

Basis: HEAD `6a89b52`, verified 15.566/18.265.
Batch57: `vehicle_wave14` 464 pass / 68 fail / 275
crash / 2 timeout (809 case). Tidak ada klaim
verified di sini; verified hanya dari rerun A/B di
perangkat oleh integrator sesudah regen `cases.inc`.
`libGTASA.so` lokal untuk disasm ber-hash
`ab39a4ce...`, bukan target terkunci `12527bfd...`;
target tidak diubah. Tanpa commit/push/perangkat/
file bersama/samptest/lib/aset/TARGET; syntax-check
NDK saja (bawah).

## Triase batch57 (TERAMATI dari jsonl)

- 404 entry: 384 pass, 5 pass-tapi-terveto
  (ProcessControl auto/monster/plane/quad/trailer
  e330/e363/e370/e375/e379, pass hanya `_ai`),
  20 belum pernah pass.
- Mode 14 (`_ai`, 25 case): 5 pass, 4 fail
  (PreRender auto/monster/quad/trailer aux @7651
  orig=80 rev=00), 15 crash, 1 timeout
  (CreateMissionTrain e380; `_ah` juga timeout).
- Pensiun veto: 65 varian non-pass dari 5 simbol
  itu dihapus, klaim `_ai` dipertahankan.
  Case 809 -> 744, lalu +20 `_aj` = 764.
- 20 belum pass semuanya dapat varian mode-15
  `_aj`: dmgDraw, rider anims, search-light,
  SkipStation, upgrade/component 6, PreRender
  auto/bike/monster/quad/trailer, Render auto/bike,
  GenerateHeli, UpdateHelis, CreateMissionTrain.

## Akar masalah (label jujur)

- TERAMATI (wheel matrix): aux @7651 adalah node2
  modelling xx byte3: orig -0.0 vs rev +0.0
  (near-float, jadi diff aux nyata lain tersembunyi
  di belakangnya). Orig `UpdateWheelMatrix`
  `0x679E00` jump table node 5/6/7/2/3/4 -> wheel
  0/1/1/2/3/3, tanda sisi -/-/-/+/+/+, steer kiri
  lane pi, pitch bertanda sisi, status burst 1
  menambah `sin(pitch)*0.3` ke rotasi z, dan
  `SetScale(factor*scaleY, scaleY, scaleY)` dari
  skala model-info +0x70/+0x74 (custom wheel
  mi+0x78==-1: m_wheelScale, factor
  miFront/(m_wheelScale*0.7); nibble hFlags
  0.65/0.8/1.1/1.25; vehicleType 1..3 factor 1;
  model 571 factor x3). Rev tidak punya lane
  tanda/pi, pitch tak bertanda, burst menambah ke
  pitch, dan skala belakang dibaca dari +0x5A0
  (pDriver). Fix di Automobile.cpp. Lane `_aj`
  PreRender skala roda 1.0 + bit atas nibble
  hFlags (factor 1) untuk mendiskriminasi lane
  tanda/pi pada skala nonzero. Ekor camber/
  selisih tinggi dan lane tank 532 node 3/6
  BELUM TERBUKTI, tidak dimodelkan.
- TERAMATI (Render automobile): orig `0x67C21C`
  render state 30, DontUseSmallerRemovalRange =
  waktu+3000, cheat 34 merender node roda
  4/7/2/5 (+3/6), selain itu CVehicle::Render,
  lalu headlight beam gerbang model -2/432/441,
  flag +0x56C bit 7, appearance 3, bit lampu
  +0x720 (kedua beam side 0). Rev merender node
  misc 19..24 state 9, lane tow-wire, appearance
  5. Fix jalur utama di Automobile.cpp; loop
  track tank 432 BELUM TERBUKTI, tidak dimodelkan.
  Crash Render kemungkinan RwRenderState tanpa
  engine RW di kedua sisi (BELUM TERBUKTI).
- TERAMATI (alpha statis): orig
  `SetComponentAtomicAlpha` `0x6ADB28` statis
  (x0=atomic, w1=alpha). Rev non-statis dan entry
  adapter flags 16, jadi kendaraan diteruskan
  sebagai atomic. Fix `static` di Vehicle.h +
  flags entry 17 (varian lama semua crash, tidak
  ada klaim pass yang berubah).
- TERAMATI (upgrade bitfield): orig
  Add/RemoveVehicleUpgrade `0x6AFF84`/`0x6B0748`
  modId = bit 10..14 uint16 mi+0x2C, dummy bit 8,
  node roda 5/4/7, wheelScale mi+0x70. Rev membaca
  int8 +0x23/byte +0x24, node 13/12/14, skala
  +0x670. Fix di Vehicle.cpp. Lane `_aj` mi+0x2C=0
  (modId 0, tanpa dummy) + parentCompId 1.
- TERAMATI (dmgDraw): GetIsOnScreen `0x4CBC98`
  membaca pusat bound colModel+0x18, radius
  +0x24; lane lama memindah mat/self/radius saja,
  pusat tetap di origin. Lane `_aj` pusat jauh.
- TERAMATI (UpdateHelis): FindPlayerWanted
  `0x4F0454` = Players[0]+8, null di fixture,
  NumOfHelisRequired `0x5060D0` men-deref-nya.
  Lane `_aj` fixture wanted nol (required 0).
- INFERENSI (lane crash mode 15): search-light
  vektor tak degenerat (sumber di atas target;
  `_ai` vektor nol membuat Normalise 0/0), bike
  PreRender wheel counts nol + engine/lampu mati,
  rider anims turn speed nol, Render bit lampu
  mati.
- BELUM TERBUKTI: semua crash GenerateHeli,
  SkipStation, CreateMissionTrain (timeout),
  rider anims, search-light, upgrade/component
  sesudah fix bitfield, Render auto/bike, bike
  PreRender (fail `_ah`, crash `_ai`), dan diff
  aux PreRender di belakang -0.0/+0.0. Tail
  FX/world/streaming/anim-creation/heap-atomic/
  RW-state live tidak diklaim.

## Perubahan

- `source/game/Vehicles/Automobile.cpp`:
  UpdateWheelMatrix tanda/pi/pitch/skala orig;
  Render jalur utama orig.
- `source/game/Vehicles/Vehicle.cpp`:
  Add/RemoveVehicleUpgrade bitfield mi+0x2C, node
  roda 5/4/7, wheelScale mi+0x70; komentar alpha
  statis.
- `source/game/Vehicles/Vehicle.h`:
  SetComponentAtomicAlpha statis.
- `device-test/native/tests/test_wave14.cpp`:
  header batch58, `seedVariant15` + dispatch
  mode 15, 65 case veto dipensiunkan, 20 case
  `_aj` baru, flags e296 statis, 1 gerbang
  argumen mode>=15 (search-light vektor).
  Seeding/argumen mode<15 tidak berubah selain
  flags e296.
- `device-test/proposals/batch58/vehicle.md` --
  file ini.

Tidak ada file bersama (`cases.inc`, CMake, ledger,
docs, `RESULTS.md`), tidak commit/push/perangkat.
Syntax-check NDK lulus: test_wave14.cpp +
Automobile/Vehicle/Boat/Heli.cpp
(`aarch64-linux-android26-clang++ -std=c++17
-fsyntax-only -Isource -Idevice-test/native`,
NDK 26.2.11394342, exit 0; warning pre-existing
saja).

Risiko regresi: UpdateWheelMatrix menyentuh e66
`_af` (skala nol, heights nol; tanda/pi pada skala
nol hanya -0.0/+0.0 near-float) dan PreRender
keluarga Automobile (belum pass); Render automobile
hanya e333; bitfield upgrade menyentuh
RemoveVehicleUpgrade e292 pass lane dasar
(mi+0x2C=0 = modId 0 sama seperti lane lama,
cabang roda modId 2 tidak terlatih); alpha statis
menyentuh caller Boat/Heli Render (pass; panggilan
member ke fungsi statis, ABI kini sama orig);
seeding mode 15 hanya 20 simbol belum-pass; pensiun
veto hanya varian non-pass simbol yang sudah pass
`_ai`.

## Case baru (registration lines persis untuk integrator)

20 case `veh_w14_e<indeks>_aj`, indeks:
68 87 127 209 219 221 222 241 242 296 327 333 336 341 354 361 362 373 377 380

```cpp
DT_TEST(vehicle_wave14, veh_w14_e68_aj, "_ZN11CAutomobile28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e87_aj, "_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e127_aj, "_ZN5CHeli15SearchLightConeEi7CVectorS0_ffhhPS0_S1_S1_bffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e209_aj, "_ZN6CTrain24SkipToNextAllowedStationEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e219_aj, "_ZN8CVehicle21AddReplacementUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e221_aj, "_ZN8CVehicle10AddUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e222_aj, "_ZN8CVehicle17AddVehicleUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e241_aj, "_ZN8CVehicle23CreateReplacementAtomicEP14CBaseModelInfoP7RwFrameibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e242_aj, "_ZN8CVehicle19CreateUpgradeAtomicEP14CBaseModelInfoPK15UpgradePosnDescP7RwFrameb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e296_aj, "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e327_aj, "_ZN11CAutomobile9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e333_aj, "_ZN11CAutomobile6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e336_aj, "_ZN5CBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e341_aj, "_ZN5CBike6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e354_aj, "_ZN5CHeli12GenerateHeliEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e361_aj, "_ZN5CHeli11UpdateHelisEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e362_aj, "_ZN13CMonsterTruck9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e373_aj, "_ZN9CQuadBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e377_aj, "_ZN8CTrailer9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 15);
}
DT_TEST(vehicle_wave14, veh_w14_e380_aj, "_ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 15);
}
```
