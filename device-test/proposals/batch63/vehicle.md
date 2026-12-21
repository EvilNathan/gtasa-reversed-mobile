# Batch63 vehicle

Basis: HEAD `88871f5`, verified 15.864/18.265.
Batch62: `vehicle_wave14` 520 pass / 2 fail /
87 crash / 4 timeout (613 case). Tidak ada klaim
verified di sini; verified hanya dari rerun A/B di
perangkat oleh integrator sesudah regen `cases.inc`.
Tanpa commit/push/perangkat/ADB/file bersama/
samptest/lib/aset. Akar batch ini dari source rev
+ fixture (tanpa disasm orig), label jujur di bawah.

## Triase batch62 (TERAMATI dari jsonl)

- 404 entry + `veh_w14_5`: 399 all-pass, 1
  pass-tapi-terveto, 4 belum pernah pass.
- Fix renderQueue batch62 TERBUKTI:
  AddReplacementUpgrade e219 pass `_am`+`_an`
  (sebelumnya crash semua varian), SearchLightCone
  e127 `_am`/`_an` kini fail bukan crash (checks
  180, failures 4, firstFail aux @514 orig=00
  rev=80, identik kedua varian).
- Sisa crash 87 + timeout 4 seluruhnya dari 5
  simbol: e127 (17 crash + 2 fail), e209 (19
  crash), e219 (17 crash varian lama), e354 (19
  crash), e380 (15 crash + 4 timeout `_ah`..`_ak`).
  Tidak ada crash/timeout di luar kelimanya.
- Pensiun veto: 17 varian non-pass e219
  dipensiunkan, `_am`/`_an` dipertahankan
  (613-17=596).
- 4 belum pass dapat varian mode-20 `_ao`:
  e127/e209/e354/e380. Case 596 -> 600.

## Akar masalah (label jujur)

- TERAMATI (e127 fail @514): aux+0x202 =
  ellipseForward.y byte ke-2 (slot x j=8 di
  aux+0x200). Lane mode>=16 degenerat: source
  (0,0,10), target (10,0,0), radius/startRadius 0
  (gerbang F mode>=12), jadi small.y == large.y
  == 0 untuk semua titik cincin dan parameter
  clip rev `t=(small.y-end.z)/(small.y-large.y)`
  = inf; titik ellipse jadi inf/NaN dan bit
  payload/sign NaN beda orig vs rev. Itu diff
  fixture, bukan bukti bug source. Fix lane
  mode>=20 saja: target (10,10,0) (dir punya
  komponen y), radius 5, brightness 1,
  startRadius 0.05. Host-check rumus rev:
  t ~ -0,029..-0,031 semua titik, ellipseForward
  ~(-13,46,-13,46,13,59), ellipseSide
  ~(-13,33,-13,46,13,40), semua finite dan
  well-conditioned. Seed-32 menolkan
  aCoronas/NumCoronas/gpCoronaTexture per sisi
  (snapshot dibandingkan) agar RegisterCorona
  tidak membawa state antar-iter/sisi.
- INFERENSI (e209 crash sisa): ekor LoadScene
  menderef state yang belum di-seed, urutan rev
  Streaming.cpp: RequestBigBuildings membaca
  pointer TheCamera+0x930 lalu float +0xAC
  (null di seed 10); LoadIpls menderef
  CIplStore::ms_pPool/ms_pQuadTree (null);
  StreamRadarSections memuat tekstur radar
  bagian dalam lalu menderefnya (+0x64);
  LoadSceneForPathNodes -> RequestModel(model
  dat) -> AddToList(ms_pStartRequestedList)
  dengan head null (seed 30) dan
  CStreamingInfo::ms_pArrayBase null. Lane
  mode-20 (fixture empty-state, bukan masking
  fungsi): lane kamera aux+0x3900 dist 100
  (pool building slot 0 entBuf tanpa flag BIG,
  walk no-op), pool IPL palsu semua slot bebas
  + quadtree depth-0 tanpa item, 9 seksi radar
  bagian dalam (x=6,y=5 dari station coors nol)
  dianggap sudah termuat dan seksi luar null,
  sentinel streaming-info di ekor array
  26312..26315 persis layout Init2 dengan entry
  IPL/dat (25255..25574) status LOADED tidak di
  list mana pun (RequestModel lane loaded
  return, LoadAllRequestedModels melihat list
  kosong + channel idle seed-32). Entry info
  yang disentuh disimpan/dipulihkan Guards.
  BELUM TERBUKTI: apakah crash pertama memang
  di salah satu deref ini (tanpa disasm orig/
  crash log perangkat batch ini), dan ekor
  sesudahnya (AddModels/InstanceLoadedModels di
  sektor nol, ClearFlagForAll, PassTime
  clock/pickups nol) dinilai aman dari source
  rev saja.
- INFERENSI (e354/e380 crash sisa): akar pasti
  BELUM TERBUKTI. Yang terbukti dari source:
  FillFrameArray menulis frames[id] tanpa cek
  dan m_aTrainNodes hanya 17, sedangkan
  seedVariant5 membatasi id hierarki hanya untuk
  entry ctor — CreateMissionTrain (bukan ctor)
  menulis id 17..24 melewati array (masih di
  dalam stride pool slot, jadi bukan bukti
  crash, tapi lane kotor). Mode-20 membatasi id
  train <=16 dan menegaskan ulang lane
  CreateInstance clump model-info
  (seedVariant5) untuk kedua simbol generasi.
  Ekor lain yang sudah ditelusur dari source dan
  dinilai bukan deref null: ctor heli/train
  (entry ctor pass), FindGroundZForCoord sektor
  nol, CWorld::Add/Remove ptr-node pool fixture,
  SetUpDriver createdBy 4 return null,
  ProcessControl train gbModelViewer=1 sesudah
  AudioService (dummy slot -1, EnsureDummyBank
  Loaded return false). Sisa ekor
  world/audio/anim BELUM TERBUKTI.
- Tidak ada fix source `source/game/Vehicles/*`:
  tidak ada akar source yang terbukti batch ini;
  e127 terbukti lane fixture degenerat.

## File diubah

- `device-test/native/tests/test_wave14.cpp`:
  header batch63, kGlobs seed-32 (streaming
  scalar/channel, corona, radar; gerbang
  mode>=20 di seed/snapshot), direct-resolve
  streaming-info/IPL di Guards (simpan/pulihkan),
  `seedVariant20` + gerbang mode>=20 di
  runEntry, gerbang argumen F/V mode>=20
  SearchLightCone, pensiun 17 DT_TEST veto e219,
  4 DT_TEST `_ao`. Seeding/argumen mode<20 tidak
  berubah (seed-32 di ekor kGlobs, offset
  snapshot lama tetap).
- `device-test/proposals/batch63/vehicle.md`
  (file ini).

Syntax-check: `aarch64-linux-android26-clang++
-std=c++17 -fsyntax-only -Isource
-Idevice-test/native` (NDK 26.2.11394342) exit 0.

## Delta case & plafon

- Case: 613 -> 600 (-17 pensiun veto, +4 `_ao`).
- Plafon: 404 entry + veh_w14_5; potensi +5
  verified (1 veto terbuka e219 + 4 baru) bila
  semua pass di rerun A/B integrator. Bukan
  klaim verified dari worker ini.
