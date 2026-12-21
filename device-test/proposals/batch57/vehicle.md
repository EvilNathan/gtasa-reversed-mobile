# Batch57 vehicle

Basis: HEAD `6863ee5`, verified 15.546/18.265.
Batch56: `vehicle_wave14` 459 pass / 109 fail / 283
crash / 1 timeout (852 case). Tidak ada klaim
verified di sini; verified hanya dari rerun A/B di
perangkat oleh integrator sesudah regen `cases.inc`.
Tanpa commit/push/perangkat/file bersama/ledger/docs.

## Triase batch56 (TERAMATI dari jsonl)

- 404 entry (+1 case multi-simbol `veh_w14_5` pass):
  373 all-pass, 7 pass-tapi-terveto, 25 belum
  pernah pass.
- Mode 13 (`_ah`, 32 case): 7 pass (ProcessBikeWheel
  e278, bike/quad control inputs e340/e376, boat
  ProcessControl e349, heli PreRender/ProcessControl
  e356/e357, plane PreRender e369), 10 fail,
  14 crash, 1 timeout (CreateMissionTrain e380).
- Pensiun veto: 68 varian non-pass dari 7 simbol
  itu dihapus, klaim `_ah` dipertahankan.
  Case 852 -> 784, lalu +25 `_ai` = 809.
- 25 belum pass semuanya dapat varian mode-14 `_ai`.
  Fail `_ah` 10: PreRender auto/bike/monster/quad/
  trailer, ProcessControl auto/monster/plane/quad/
  trailer. Crash `_ah` 14: dmgDraw, rider anims,
  search-light, SkipStation, upgrade/component 6,
  Render auto/bike, GenerateHeli, UpdateHelis.

## Akar masalah (label jujur)

- TERAMATI (ProcessControl tyreTemp): `_ah` self
  @2752 (0xAC0) orig=0x66 (seed 0.65 dipertahankan)
  rev=0x00 (skip-physics menulis 1.0) untuk
  auto/plane/quad/trailer. Apakah orig menulis
  tyreTemp di cabang itu BELUM TERBUKTI (tidak ada
  bukti disasm di slice ini) — source TIDAK diubah;
  lane `_ai` tyreTemp 1.0 titik tetap.
- TERAMATI (PreRender heights): `_ah` self @2644
  (heights[0]) orig=0xcc rev=0x00 — titik tetap
  3.0 bergerak di orig, dipertahankan rev; target/
  gerbang orig BELUM TERBUKTI. Lane `_ai`:
  bVehicleColProcessed dimatikan (lane _af batch54:
  orig mempertahankan heights saat flag mati) +
  pitch/steer nol, smoothing mati dua sisi.
- TERAMATI (monster): ProcessControl `_ah` @2644
  orig=0x00 rev=0x9a (0.3 dipertahankan) — orig
  clamp/extend ke line length 0.5 meski speed nol
  (gerbang BELUM TERBUKTI); lane `_ai`
  heights=lengths=0.5 titik tetap. PreRender
  monster aux @7874 + bike aux @8768 lane rotasi
  frame roda: pitch/angular/steer dinolkan.
- INFERENSI (lane crash mode 14): search-light
  vektor degenerat nol; upgrade/component modId -1
  + parentCompId -1; Render rw-object null;
  heli generation timer dipin; CreateMissionTrain
  node/track 1 (trainType 0 timeout di `_ah`);
  dmgDraw move-speed nol; rider anims pitch nol.
- BELUM TERBUKTI: semua crash upgrade/component,
  rider anims, heli/train generation, SkipStation,
  Render auto/bike, dmgDraw, search-light. Tail
  FX/world/streaming/anim-creation/heap-atomic
  live tidak diklaim.

## Perubahan

- `device-test/native/tests/test_wave14.cpp`:
  header batch57, `seedVariant14` + dispatch
  mode 14, 68 case veto dipensiunkan, 25 case
  `_ai` baru, 2 gerbang argumen mode>=14
  (CreateMissionTrain node/track 1, SearchLightCone
  vektor nol). Seeding/argumen mode<14 tidak berubah.
  Tidak ada perubahan source (fix tyreTemp/heights
  belum terbukti disasm).
- `device-test/proposals/batch57/vehicle.md` --
  file ini.

Tidak ada file bersama (`cases.inc`, CMake, ledger,
docs, `RESULTS.md`), tidak commit/push/perangkat.
Syntax-check NDK lulus: test_wave14.cpp
(`aarch64-linux-android26-clang++ -std=c++17
-fsyntax-only -Isource -Idevice-test/native`,
NDK 26.2.11394342, exit 0, tanpa warning).

Risiko regresi: seeding mode 14 hanya menyentuh
25 simbol belum-pass; pensiun veto hanya varian
non-pass simbol yang sudah pass `_ah`.

## Case baru (registration lines persis untuk integrator)

25 case `veh_w14_e<indeks>_ai`, indeks:
68 87 127 209 219 221 222 241 242 296 327 330 333 336 341 354 361 362 363 370 373 375 377 379 380

```cpp
DT_TEST(vehicle_wave14, veh_w14_e68_ai, "_ZN11CAutomobile28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e87_ai, "_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e127_ai, "_ZN5CHeli15SearchLightConeEi7CVectorS0_ffhhPS0_S1_S1_bffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e209_ai, "_ZN6CTrain24SkipToNextAllowedStationEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e219_ai, "_ZN8CVehicle21AddReplacementUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e221_ai, "_ZN8CVehicle10AddUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e222_ai, "_ZN8CVehicle17AddVehicleUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e241_ai, "_ZN8CVehicle23CreateReplacementAtomicEP14CBaseModelInfoP7RwFrameibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e242_ai, "_ZN8CVehicle19CreateUpgradeAtomicEP14CBaseModelInfoPK15UpgradePosnDescP7RwFrameb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e296_ai, "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e327_ai, "_ZN11CAutomobile9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e330_ai, "_ZN11CAutomobile14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e333_ai, "_ZN11CAutomobile6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e336_ai, "_ZN5CBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e341_ai, "_ZN5CBike6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e354_ai, "_ZN5CHeli12GenerateHeliEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e361_ai, "_ZN5CHeli11UpdateHelisEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e362_ai, "_ZN13CMonsterTruck9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e363_ai, "_ZN13CMonsterTruck14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e370_ai, "_ZN6CPlane14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e373_ai, "_ZN9CQuadBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e375_ai, "_ZN9CQuadBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e377_ai, "_ZN8CTrailer9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e379_ai, "_ZN8CTrailer14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 14);
}
DT_TEST(vehicle_wave14, veh_w14_e380_ai, "_ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 14);
}
```
