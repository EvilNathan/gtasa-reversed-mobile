# Batch60 vehicle

Basis: HEAD `f99ea01`, verified 15.660/18.265.
Batch59: `vehicle_wave14` 479 pass / 47 fail /
237 crash / 4 timeout (767 case). Tidak ada klaim
verified di sini; verified hanya dari rerun A/B di
perangkat oleh integrator sesudah regen `cases.inc`.
`libGTASA.so` lokal untuk disasm ber-hash
`ab39a4ce...`, bukan target terkunci `12527bfd...`;
target tidak diubah. Tanpa commit/push/perangkat/
file bersama/samptest (baca saja untuk disasm).

## Triase batch59 (TERAMATI dari jsonl)

- 404 entry + `veh_w14_5`: 386 all-pass, 0
  pass-tapi-terveto, 18 belum pernah pass.
  Pensiun veto: tidak ada yang dipensiunkan.
- Mode 16 (`_ak`, 19 case): 1 pass
  (SetComponentAtomicAlpha e296 — akar
  pointer-restore batch59 terbukti), 4 fail
  (PreRender auto/monster/quad/trailer e327/
  e362/e373/e377, aux saja), 13 crash, 1 timeout
  (CreateMissionTrain e380).
- 18 belum pass semuanya dapat varian mode-17
  `_al`: dmgDraw e68, rider anims e87,
  search-light e127, SkipStation e209,
  upgrade/component e219/e221/e222/e241/e242,
  PreRender auto/bike/monster/quad/trailer
  e327/e336/e362/e373/e377, Render auto/bike
  e333/e341, GenerateHeli e354, CreateMissionTrain
  e380. Case 767 -> 785.

## Akar masalah (label jujur)

- TERAMATI (skala roda): PreRender `_ak` aux
  @8322 = node5 modelling xx byte2, orig 0xA0
  (1.25) rev 0x80 (1.0) pada hFlags nibble 8
  (seedVariant15 `|0x8800`). Orig
  `UpdateWheelMatrix` 0x67A114..0x67A168: nibble
  0 membiarkan factor, bit terendah yang set
  menskala 0.65/0.8/1.1/1.25. Rev memberi 1.25
  justru saat bit atas clear (terbalik). Fix di
  Automobile.cpp; lane `_al` mempertahankan
  nibble 8 agar mendiskriminasi fix.
- TERAMATI (node roda 3/6 + flags): monster
  `_ak` aux @7930 = node3 modelling tz byte2,
  orig 0x00 (height[3]=0.5) rev 0x40 (3.0 seeded
  retained). Orig `CAutomobile::PreRender`
  0x67B4D8..0x67B554 memanggil
  `UpdateWheelMatrix` node 2/5/4/7 dengan flags
  7 pada tank (model 432), 0 selain itu, lalu
  node 3/6 kapan pun node-nya ada. Rev memberi
  flags 1/0/1/0 (salah menggerbangi lane
  asin-camber) dan node 3/6 hanya pada tank.
  Fix di Automobile.cpp.
- TERAMATI (dmgDraw): orig 0x67110C gerbang
  debris `speedSq > 0.0625` (rev terbalik `<=`),
  brightness `m_lightingFromCollision` +0x188
  (rev +0x60), sistem smoke `g_fx+0x40` (rev
  +0x10), ekor mult 0.1 (rev 1.0),
  `AddParticle(-1, 1.2, force, 0)` (rev
  `1,1,1,1`). Fix di Automobile.cpp. Crash-nya
  sendiri belum terpisah dari lane FX/frustum;
  `_al` memakai lane sphere-map kamera
  (`IsSphereVisible` 0x3C0430: `m_sphereMapRadius`
  +0x96C = 1, centre jauh, mirror off) —
  INFERENSI.
- TERAMATI (Render crash): `RwRenderStateGet`
  0x27D6B8 deref `[RwEngineInstance]` sebagai
  device lalu `[device+0x38]`; blok engine
  fixture device-nya null. `_al` menyetel
  device = blok engine itu sendiri + fn
  render-state set/get (+0x30/+0x38, orig
  0x27D668/0x27D6B8) ke `fakeGeneric`. Lane yang
  sama dibaca `RwIm3DTransform` 0x275D8C
  (search-light), tapi ekor pipeline Rx
  (`RxPipelineExecute`, heap global) BELUM
  TERBUKTI.
- TERAMATI (upgrade crash): frame atomic spare
  diparent ke node 0 (seedVariant8) tetapi tidak
  ada di child-list node 0, jadi unlink walk
  `RwFrameAddChild` 0x26FE48 deref null di ujung
  rantai node 1..24. `_al` spare parent null,
  root dirinya.
- INFERENSI gerbang `_al` lain: rider — argumen
  kendaraan slot 1 (mode16 salah seed self):
  kecepatan maju 0.1 (lane sit/quat mati), turn
  speed nol, player-data ped null (skill tanpa
  lookup stat), argumen ride-data (auxBuf) lane
  0x1C dinolkan, `fFullAnimAngle` 1. Bike
  PreRender — counts/engine/lights mati, pitch
  dikembalikan ke lane seeded (pitch nol
  mode14 adalah langkah crash `_ai`; `_ah`
  hanya fail). SkipStation — argumen slot 1:
  flag engine +0x770 bit3, posisi/speed nol,
  station coors nol (ekor streaming/stat/zones
  BELUM TERBUKTI). CreateMissionTrain —
  `gbModelViewer=1` (ProcessControl early
  return; badan creation/link/out tetap jalan).
  GenerateHeli/search-light tanpa gerbang baru
  selain device lane; ekor
  world/streaming/anim/heap/FX BELUM TERBUKTI.

## File diubah

- `device-test/native/tests/test_wave14.cpp` --
  header batch60, `seedVariant17`, gerbang
  mode>=17 di runEntry, 18 case `_al` baru.
  Seeding/argumen mode<17 tidak berubah.
- `source/game/Vehicles/Automobile.cpp` -- tiga
  fix TERAMATI di atas (nibble skala roda,
  panggilan wheel PreRender, dmgDraw).
- `device-test/proposals/batch60/vehicle.md` --
  file ini.

Tidak ada file bersama (`cases.inc`, CMake,
ledger, docs, `RESULTS.md`), tidak
commit/push/perangkat. Syntax-check NDK lulus:
test_wave14.cpp + Automobile.cpp
(`aarch64-linux-android26-clang++ -std=c++17
-fsyntax-only -Isource -Idevice-test/native`,
NDK 26.2.11394342, exit 0; warning pre-existing
saja).

Risiko regresi: nibble/PreRender menyentuh
UpdateWheelMatrix e66 (lane skala nol `_af`:
factor kini 1 bukan 1.25, tetap skala nol) dan
keluarga PreRender Automobile (belum pass);
dmgDraw hanya e68 (belum pass). Device lane
`_al` hanya mode 17, tidak menyentuh klaim
pass mode<17.
