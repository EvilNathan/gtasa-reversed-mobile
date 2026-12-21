# Batch61 vehicle

Basis: HEAD `cef0446`, verified 15.773/18.265.
Batch60: `vehicle_wave14` 505 pass / 29 fail /
247 crash / 4 timeout (785 case). Tidak ada klaim
verified di sini; verified hanya dari rerun A/B di
perangkat oleh integrator sesudah regen `cases.inc`.
`libGTASA.so` lokal untuk disasm ber-hash
`ab39a4ce...`, bukan target terkunci `12527bfd...`;
target tidak diubah. Tanpa commit/push/perangkat/
file bersama/samptest (baca saja untuk disasm).

## Triase batch60 (TERAMATI dari jsonl)

- 405 entry: 387 all-pass, 7 pass-tapi-terveto,
  11 belum pernah pass.
- Mode 17 (`_al`, 18 case): 7 pass (dmgDraw e68,
  rider e87, PreRender auto/monster/trailer
  e327/e362/e377, Render auto/bike e333/e341 —
  akar batch60 terbukti), 1 fail (QuadBike
  PreRender e373, aux @10804 node16 modelling),
  10 crash (search-light e127, SkipStation e209,
  upgrade/component e219/e221/e222/e241/e242,
  Bike PreRender e336, GenerateHeli e354,
  CreateMissionTrain e380).
- Pensiun veto: 93 varian non-pass dari 7 simbol
  terveto dipensiunkan (785-93=692). Varian pass
  dipertahankan.
- 11 belum pass semuanya dapat varian mode-18
  `_am`: e127/e209/e219/e221/e222/e241/e242/e336/
  e354/e373/e380. Case 692 -> 703.

## Akar masalah (label jujur)

- TERAMATI (quad): orig `CQuadBike::PreRender`
  0x69E3F0 membaca `m_aWheelSuspensionHeights[1]`
  (0xA58) dan `[3]` (0xA60) untuk
  `SetTransmissionRotation` node 16; rev memberi
  `m_aWheelPitchAngles[1]/[3]`. Fix di
  QuadBike.cpp (sama pola MonsterTruck yang sudah
  lulus).
- TERAMATI (bike): handlebar orig 0x6868A8
  gerbang rotate `(m_info & 0xF0) == 0x20` =
  status 4, rev `GetStatus() == 2` (aux @8768
  node7 modelling pada `_ah`). Point/wheel ty
  orig 0x68667C/0x686718/0x686A00 membaca
  `line[a+1].start.y` (lines+0x24/+0x64), rev
  `end.x`. Fix di Bike.cpp.
- TERAMATI (upgrade crash): `RwFrameAddChild`
  0x26FF54 — root flags&3==0 memasukkan root ke
  dirty-list di engine+0x168; head list fixture
  null, store ke null+8. `_al` memperbaiki unlink
  walk, crash pindah ke sini. `_am` root node0
  flags|=3 (sudah dirty, insert dilewati).
- TERAMATI (search-light crash):
  `RwIm3DTransform` 0x275D54 ->
  `RxPipelineExecute` 0x277D74 deref
  `_rxHeapGlobal` (null, +0x28) dan pipeline di
  engine+0 (lane device `_al`). `_am` seed heap
  nol (global seed-30) + pipeline palsu aux+0x3F00
  node-body `fakeGeneric` (return 0, transform
  return null, ekor render tidak jalan).
- TERAMATI (SkipStation crash): `LoadScene`
  0x396F54 deref `ms_pEndRequestedList` (null,
  prev id +2) dan `FlushChannels` 0x396D34
  cursor `renderQueue+0x420` (null). `_am` seed
  sentinel requested-list (start null, end prev
  -1), lane cursor renderQueue, txd pool size 0;
  rantai train diputus di slot 1 (engine = slot 1
  itu sendiri, mode17 seed slot 1 tapi rantai
  jalan ke slot 2). Ekor streaming (LoadIpls/
  AddModels/radar/path-nodes) BELUM TERBUKTI.
- TERAMATI (GenerateHeli/CreateMissionTrain
  crash): alokasi pool slot 3+ berisi pattern
  fill, `m_pMat` sampah untuk ctor heli/train.
  `_am` nolkan slot 3..7; CreateMissionTrain
  trainType 9 (tunggal 449, lewati AddPedInCar).
  Ekor world/population BELUM TERBUKTI.
- INFERENSI gerbang `_am` lain: Bike PreRender
  counts/engine/lights on + pitch seeded (lane
  `_ah` yang hanya fail; `_ai` pitch-nol dan
  `_al` counts-off sama-sama crash).

## File diubah

- `device-test/native/tests/test_wave14.cpp` --
  header batch61, global seed-30 (`_rxHeapGlobal`,
  requested-list start/end, `renderQueue`, hanya
  mode>=18), `seedVariant18`, gerbang mode>=18 di
  runEntry, argumen trainType 9 mode>=18, pensiun
  93 varian veto, 11 case `_am` baru.
  Seeding/argumen mode<18 tidak berubah.
- `source/game/Vehicles/QuadBike.cpp` -- heights
  untuk SetTransmissionRotation.
- `source/game/Vehicles/Bike.cpp` -- handlebar
  status 4, ty `start.y` (2 lane).
- `device-test/proposals/batch61/vehicle.md` --
  file ini.

Tidak ada file bersama (`cases.inc`, CMake,
ledger, docs, `RESULTS.md`), tidak
commit/push/perangkat. Syntax-check NDK lulus:
test_wave14.cpp + Bike.cpp + QuadBike.cpp
(`aarch64-linux-android26-clang++ -std=c++17
-fsyntax-only -Isource -Idevice-test/native`,
NDK 26.2.11394342, exit 0 semua).

Risiko regresi: fix quad hanya e373 (belum pass);
fix bike hanya keluarga Bike PreRender (belum
pass; ty lane mode13 dinolkan, handlebar lane
status-4 adalah lane fixture semua mode);
global seed-30 dan lane `_am` hanya mode 18,
tidak menyentuh klaim pass mode<18. Pensiun veto
hanya varian non-pass dari simbol yang sudah
punya varian pass.
