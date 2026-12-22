# Batch67 — COREMATH/WORLD (triase batch66)

- Basis TERAMATI: HEAD `a91f7cb`, verified
  16.079/18.265, hasil
  `~/workspace/gtasa-results/2026-12-22-batch66/`:
  batch2_coremath 10/10, batch3_coremath 7/8
  (renderer), wave55 13/14 (setup_mirror),
  world2 129/131 (sprite_gxt_geometry_4 fail
  53/275, glass_shadows_wind_fx_2 crash),
  batch4_coremath 3/9 (cam/camdw/camera/
  worldphys/firerope/loaders).
- Tanpa perangkat/build APK/commit. Syntax-check
  host `g++ -fsyntax-only -std=c++17` bersih:
  test_batch3/4_coremath.cpp, test_wave55.cpp,
  test_platform_world.cpp, OcclusionFree.cpp,
  MiscFree7.cpp, Streaming.cpp, Camera.cpp
  (warning offsetof/extern lama saja). **Tidak
  ada klaim verified dari batch ini**; verified
  hanya sesudah rerun A/B perangkat.
- Diff file lain di working tree bukan milik
  slice ini.

## Fix batch67 (per firstFail batch66)

1. **batch3 renderer** (logdiff@81/89,89
   RwV3dTransformPoints mat hash beda, t sama):
   spec sink itu masih `m` (hash CMatrix 0x50)
   padahal arg RwMatrixTag 0x40 — pola persis
   batch65/66. Semua sink berarg RwMatrixTag
   kini `n` (0x40 + mask pad 7/11/15):
   TransformPoints, FxManager/Fx Create*Fx,
   CMatrix::UpdateMatrix/ctor, UpdateRwMatrix
   x2. Adapter saja.
2. **world2 sprite_gxt_geometry_4** (53/275,
   firstFail IsPointInsideLine orig=0 rev=1):
   bug source TERAMATI dari instruksi tercatat
   di komentar disasm — FNMSUB Sd,Sn,Sm,Sa =
   Sn*Sm-Sa, bukan Sa-Sn*Sm (itu FMSUB).
   IsPointInsideLine (OcclusionFree.cpp) dan
   IsPointWithinArbitraryArea (MiscFree7.cpp)
   keduanya sign-flipped. Prediksi kuantitatif
   cocok: IsPointInsideLine beda ~40/40 sampel
   acak (side std ~9400 >> radius ±100) +
   ArbitraryArea beda ~25% (titik dalam kotak
   ±50 dari sebaran ±100) ≈ 50, teramati 53.
   DoesInfiniteLineCrossFiniteLine/
   TouchScreen tidak diubah (produk dua side,
   invarian tanda). Catatan:
   IsPointWithinOcclusionArea meng-inline
   IsPointInsideLine, ikut terbalik lewat
   panggilan fungsi; uji cull_zones batch66
   tidak diskriminatif (kedua tanda -> false),
   rerun cull_zones untuk memastikan.
3. **world2 glass_shadows_wind_fx_2 crash
   sig11**: adapter men-seed fakeTex hanya ke
   12 global tekstur orig; global rev null ->
   CShadows::Shutdown rev deref refCount null
   di RwTextureDestroy. Kini seed kedua sisi
   (pola escalator/txd di file yang sama).
4. **batch4 cam #0** (logdiff@9/27,16
   AimWeaponUpDown arg orig 1070141184 vs rev
   0): spec `q` membaca int32 di bool* — byte
   atas stack bool orig tak terinisialisasi.
   Spec baru `B` = deref 1 byte, dipakai 4
   sink berarg Pb (AimWeaponUpDown/LeftRight,
   FindRoofZ/FindGroundZFor3DCoord).
5. **batch4 camdw #0** (logdiff@1/19,7 orig
   GetForceCameraBehindPlayer ret=F22 preset
   truthy vs rev ProcessLineOfSight): rev
   meng-inline badan asli (-> false), orig
   tercatat preset. Sink 336 dilepas di
   cam+camdw (se-TU Cam.cpp), sink 295
   CHID::Implements ditambah agar rantai HID
   badan asli (GetInputType 297/Implements
   295/IsPressed 301) tercatat simetris;
   jumlah sinkIds tetap 102/65 (terverifikasi).
   Camera tidak disentuh (log camera sama,
   rev tercatat di TU Camera.cpp).
6. **batch4 camera #3 CamControl** (log sama;
   fabdiff F0+0xd8 orig 3.94 vs rev 3.975,
   F0+0x370 orig pointer vs rev 0): seed
   diskriminatif batch66 menentukan keluarga
   konstan-step. SmoothZoom source 0.05 ->
   0.12 (delta 0.06 = 0.12f*0.5f bit-exact di
   smoothed 2.0 dan 4.0). F0+0x370 =
   Cams[0].CamTargetEntity: StartTransition
   sink tercatat dan log identik, jadi
   assignment polos (tanpa RegisterReference)
   ada di badan CamControl orig; ditambah di
   jalur transisi reqMode!=currentMode
   (INFERENSI, rerun yang membuktikan).
7. **batch4 worldphys #0** (orig crash sig11,
   log 247096 vs rev 5, logdiff@3 orig
   VIRT@128(F1) vs rev ApplyTurnSpeed): dua
   akar adapter. (a) Virtual slot17
   SpecialEntityCalcCollisionSteps preset
   generik fab22 -> orig steps = byte rendah
   alamat fab22 + b1/b2 tak ditulis, loop
   CheckCollision ratusan ribu log; rev
   devirtualisasi base (return 1). Preset
   slot17 kini return 1 + virtStub menulis
   false ke kedua bool&. (b) Slot16
   SpecialEntityPreCollisionStuff base kosong
   devirtualisasi rev, log VIRT@128 hanya
   orig; flag g_dropVirt128Log di worldphys,
   pola VIRT@80 batch59.
8. **batch4 loaders #4 Init2** (logdiff@9/10,10
   operator new[] orig 36000 vs rev 35952):
   35952 = 1498*24, 36000/24 = 1500.
   kNumInstances source 1498 -> 1500.
9. **wave55 setup_mirror** (3/3 script fail,
   log beda @3 state, restore lulus): akar
   BELUM TERBUKTI — firstFail 511 byte
   memotong sisi rev seluruhnya. Adapter:
   pesan diff kini jendela konteks di karakter
   pertama yang beda (wave55 + batch4), dan
   stateLine wave55 menambah matMirInv
   (+0xAB0) + mirAct (+0x968) eksplisit
   (kandidat: assignment m_matMirrorInverse/
   m_bMirrorActive di badan orig yang tak ada
   di rev). Rerun menentukan field-nya.

## Sisa belum disentuh (akar berlabel)

- **batch4 firerope** (beda float CRope::Update
  beberapa ULP, +62 kata): urutan aritmetika/
  FMA per disasm, di luar bukti batch66; tidak
  dinormalisasi (melemahkan oracle float).
- **batch4 cam/camdw/loaders sisa**: pelepasan
  sink/spec tidak diklaim menutup case (cam
  log 27 vs 16, camdw 19 vs 7, loaders
  19 fail/33). firstFail rerun yang menentukan,
  kini dengan jendela konteks.
- **wave55 setup_mirror**: lihat #9, menunggu
  field beda dari rerun.

## Delta / plafon

- Simbol di case gagal slice ini: 90 (batch3
  renderer 14, wave55 setup 1, world2 sprite
  6 + glass 6, batch4 cam 14 + camdw 13 +
  camera 13 + worldphys 7 + firerope 6 +
  loaders 10).
- Kandidat terdekat bila rerun bersih:
  renderer 14 (spec `n`), sprite 6 (tanda
  fnmsub), glass 6 (seed rev), camera 13
  (0.12 + CamTargetEntity), worldphys 7
  (slot17/16). Sisanya membuka firstFail
  berikutnya, bukan delta yang dijanjikan.
  Plafon slice ini +90 -> 16169 bila semua
  case gagal lulus.
- Rerun diminta integrator: `batch3_coremath
  wave55 batch4_coremath` grup penuh + world2
  case sprite_gxt_geometry_4,
  glass_shadows_wind_fx_2, cull_zones_2..4
  (cek flip tanda occlusion). Baca: field
  beda setup_mirror, firstFail baru
  cam/camdw/loaders, log worldphys #0
  (orig tidak lagi ratusan ribu).
