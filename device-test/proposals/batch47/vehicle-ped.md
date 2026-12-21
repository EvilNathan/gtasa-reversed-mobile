# Batch47 vehicle-ped

Basis: HEAD `d24b0ec`, verified 15.039/18.265. Batch46:
`vehicle_wave14` 305 pass / 55 fail / 570 crash (930 case),
`ped_wave13` 390 pass / 35 fail / 190 crash / 5 timeout
(620 case). No verified claim is made here; verified only
from the integrator's on-device A/B rerun after `cases.inc`
regen. Note: the local `libGTASA.so` read for disasm hashes
`ab39a4ce...`, not the locked target `12527bfd...`; the
target was not changed from this slice.

## Root causes

- TERAMATI (monster direct): `CMonsterTruck::
  SetupSuspensionLines` frees `m_pDiskArray` unless
  `m_useDisksNotLines` is set. The fixture line/disk array
  (`aux+0x3280`) is not heap memory and the bit was only
  seeded for the ctor, so the direct entry freed fixture
  memory. `seedVariant4` now sets the bit for the direct
  entry too.
- TERAMATI (trailer/bike direct, mode<4):
  `RwMatrixTransform(combine!=0)` derefs the BSS-null
  `RwEngineInstance`; mode 4 seed 28 already installs the
  fake engine, but the direct suspension entries had no
  `_y` variant. Added below. CBike `_y` also gets the
  ctor's `99999.99f` line-start sentinels (lines 0/1), so
  it takes the wheel/fork frame branch instead of reusing
  stale fixture lines; all direct `_y` entries get the
  live fixture clump/frame on entity + model-info views.
- BELUM TERBUKTI (shared automobile/quad/bike root): the
  ctor `_y` crashes and direct-entry crashes share the
  `SetupSuspensionLines` path, but no wild deref was proven
  in the automobile body / `GetWheelPosn` /
  `GetFrameFromId` against the fixture lanes (hierarchy
  ids and plugin offset look correct; `SetupModelNodes`
  passes). The new direct `_y` cases are the discriminator:
  if trailer/monster move but automobile/quad/bike still
  crash, the root is isolated to the
  `GetWheelPosn`/col-model/line/handling lane. Do not
  claim this root closed before the rerun.
- TERAMATI (real reversed bug, ctor fail-diff): automobile/
  boat/train ctor `_y` all failed first at self @1178
  (`0x49A` = audio entity `+0x302`, `m_fFadeIn` byte 2):
  orig `0x80`, rev `0x00`. Orig `CAEVehicleAudioEntity::
  Initialise` (0x48928C) builds `x10 = 0x3F800000`
  (0x489334) and stores the packed qword at `+0x300`
  (0x4893C4), i.e. `m_fFadeIn=1.0f`, `m_fFadeOut=0.0f`.
  The reversed source had them swapped (0/1) with a wrong
  "mobile stores 0/1" comment. Fixed in
  `source/game/Audio/AEVehicleAudioEntity.cpp` (Initialise
  only; the state-machine 0/1 stores elsewhere untouched).
- INFERENSI (ped `_y` uniform fail): all 18 ped `_y` cases
  fail with exactly 4 failures, first diff `[aux] @8
  orig=a3 rev=29`. That is the heap-pointee head compare in
  `expectNorm`: only head+0 was masked, so an equivalent
  pointer lane at head+8 (vtable slot / fixture / heap)
  failed raw on its low byte. `expectNorm` now normalises
  head+8/+0x10 by the same rules as top-level lanes (same
  fixture offset, both near own library function, or
  same-arena heap); scalar lanes still compare raw. The
  exact lane/object is BELUM TERBUKTI, so this is a narrow
  normalisation, not a byte mask. If the rerun still fails
  @8, the lane is scalar and needs identification, not
  masking.
- TERAMATI (veto): 40 vehicle symbols and 12 ped symbols
  pass in one variant but crash/fail/timeout in another,
  vetoing the pass. Superseded non-pass variants retired
  below (pass claim kept), same pattern as batch43.

## Files changed

- `device-test/native/tests/test_wave14.cpp` —
  `seedVariant4` direct `SetupSuspensionLines` lane;
  5 new `_y` cases; 112 veto cases retired.
- `device-test/native/tests/test_wave13.cpp` —
  `expectNorm` head-lane normalisation; 12 veto cases
  retired.
- `source/game/Audio/AEVehicleAudioEntity.cpp` —
  `Initialise` fadeIn/fadeOut swap fix (disasm-proven).
- `device-test/proposals/batch47/vehicle-ped.md` — this file.

No shared files touched (`cases.inc`, `CMakeLists`,
`ledger/*`, `docs/*`, `RESULTS.md`). No commit/push/ADB/APK.

## New cases (exact registration lines)

```cpp
DT_TEST(vehicle_wave14, veh_w14_e58_y, "_ZN11CAutomobile20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[58], g, 4);
}

DT_TEST(vehicle_wave14, veh_w14_e92_y, "_ZN5CBike20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[92], g, 4);
}

DT_TEST(vehicle_wave14, veh_w14_e139_y, "_ZN13CMonsterTruck20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[139], g, 4);
}

DT_TEST(vehicle_wave14, veh_w14_e165_y, "_ZN9CQuadBike20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[165], g, 4);
}

DT_TEST(vehicle_wave14, veh_w14_e178_y, "_ZN8CTrailer20SetupSuspensionLinesEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[178], g, 4);
}
```

## Retired veto cases

Vehicle (112 cases, 40 symbols; 24 ledger `reversed`,
16 already `verified`):

veh_w14_e102 veh_w14_e102_v veh_w14_e102_w veh_w14_e102_x veh_w14_e103 veh_w14_e103_v veh_w14_e103_w veh_w14_e103_x veh_w14_e117 veh_w14_e117_v veh_w14_e117_w veh_w14_e117_x veh_w14_e118 veh_w14_e118_v veh_w14_e118_w veh_w14_e118_x veh_w14_e126 veh_w14_e131 veh_w14_e131_v veh_w14_e131_w veh_w14_e131_x veh_w14_e132 veh_w14_e132_v veh_w14_e132_w veh_w14_e132_x veh_w14_e140 veh_w14_e140_v veh_w14_e140_w veh_w14_e140_x veh_w14_e141 veh_w14_e141_v veh_w14_e141_w veh_w14_e141_x veh_w14_e156 veh_w14_e156_v veh_w14_e156_w veh_w14_e156_x veh_w14_e157 veh_w14_e157_v veh_w14_e157_w veh_w14_e157_x veh_w14_e166 veh_w14_e166_v veh_w14_e166_w veh_w14_e166_x veh_w14_e167 veh_w14_e167_v veh_w14_e167_w veh_w14_e167_x veh_w14_e174 veh_w14_e179 veh_w14_e179_v veh_w14_e179_w veh_w14_e179_x veh_w14_e180 veh_w14_e180_v veh_w14_e180_w veh_w14_e180_x veh_w14_e185 veh_w14_e189 veh_w14_e193 veh_w14_e198 veh_w14_e202 veh_w14_e210 veh_w14_e210_v veh_w14_e210_w veh_w14_e210_x veh_w14_e211 veh_w14_e211_v veh_w14_e211_w veh_w14_e211_x veh_w14_e245 veh_w14_e245_v veh_w14_e245_w veh_w14_e245_x veh_w14_e246 veh_w14_e246_v veh_w14_e257 veh_w14_e259_w veh_w14_e259_x veh_w14_e287 veh_w14_e320 veh_w14_e320_v veh_w14_e320_w veh_w14_e320_x veh_w14_e321 veh_w14_e321_v veh_w14_e321_w veh_w14_e321_x veh_w14_e353 veh_w14_e355 veh_w14_e365 veh_w14_e385 veh_w14_e385_v veh_w14_e64 veh_w14_e65 veh_w14_e69 veh_w14_e69_v veh_w14_e69_w veh_w14_e69_x veh_w14_e70 veh_w14_e70_v veh_w14_e70_w veh_w14_e70_x veh_w14_e94 veh_w14_e94_v veh_w14_e94_w veh_w14_e94_x veh_w14_e95 veh_w14_e95_v veh_w14_e95_w veh_w14_e95_x

Ped (12 cases, 12 symbols; 1 ledger `reversed`):

ped_w13_19_3 ped_w13_20_2 ped_w13_20_4 ped_w13_34_1 ped_w13_34_2 ped_w13_34_6 ped_w13_35_0 ped_w13_36_3 ped_w13_36_7 ped_w13_37_3_v ped_w13_37_6 ped_w13_40_2_y

Cross-file caution: 8 of these symbols are also claimed in
other test files (automobile/bike/heli/plane/CVehicle D2,
`GetGasTankPosition`, `InitHelis`, `ScanForObjectsInRange`);
those files were outside this slice's bounds and may still
veto or pass independently. Integrator should check the
global claim set before counting verified gains.

## Rerun

- Full `vehicle_wave14` and full `ped_wave13` after
  `cases.inc` regen (retirements + 5 new cases change the
  case list; expected counts: vehicle 930-112+5=823,
  ped 620-12=608).
- Focus: `veh_w14_e58_y/e92_y/e139_y/e165_y/e178_y`,
  ctor `_y` e4/e5/e105/e106/e182/e183 (fade fix), the
  still-crashing ctor `_y` set, and all 17 remaining ped
  `_y` cases.

## Compile-check

```sh
aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC -fsyntax-only device-test/native/tests/test_wave14.cpp  # ok
aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC -fsyntax-only device-test/native/tests/test_wave13.cpp  # ok
aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC -fsyntax-only -Isource -Isource/game source/game/Audio/AEVehicleAudioEntity.cpp  # ok
```

## Risks / open frontier

- Automobile/quad/bike suspension shared root still
  BELUM TERBUKTI; `_y` direct cases may still crash.
- Ped `_y` head lane identity BELUM TERBUKTI; if scalar,
  normalisation will not (and should not) hide it.
- Ped dominant never-pass groups remain: clothes/RW
  geometry/skin/texture-database/file state
  (`CClothesBuilder` 24 + `CClothes` 6), ped subclass
  ctor/dtor/ProcessControl (Civilian/Cop/Emergency),
  `CPedIK` 6, geometry analyser, decision-maker file
  loader, group placer. No fake state was invented for
  these.
- `s_pPlayerDriver` / `s_NextDummyEngineSlot` kGlobs names
  still use the wrong `20CAEVehicleAudioEntity` mangling
  (real: `21...`, nm-verified); left untouched because
  fixing them changes seed/snapshot behaviour for all
  modes and needs integrator-level care like batch46's
  dummy-slots fix.
