# Batch66 — COREMATH/WORLD (triase batch65)

- Basis TERAMATI: HEAD `cbe3621`, verified
  16.029/18.265, hasil
  `~/workspace/gtasa-results/2026-12-22-batch65/`:
  batch2_coremath 9/10 (init userdisplay+hud #0),
  batch3_coremath 6/8 (renderer scan, loaders
  setupcommon), batch4_coremath 3/9 (cam/camdw/
  camera/worldphys/firerope/loaders), batch5 12/12,
  batch3world 39/39, world 9/9, wave55 10/14
  (restore/setup mirror + diag rev crash; diag
  mirror sync rev batch65 LULUS). world2 124/131
  di luar izin edit slice ini, tidak disentuh.
- Tanpa perangkat/build APK/commit. Syntax-check
  host `g++ -fsyntax-only -std=c++17` bersih:
  test_batch2/3/4_coremath.cpp, Camera.cpp,
  Streaming.cpp, VehicleModelInfo.cpp (warning
  offsetof lama saja). **Tidak ada klaim verified
  dari batch ini**; verified hanya sesudah rerun
  A/B perangkat.
- Diff file lain di working tree bukan milik
  slice ini.

## Fix batch66 (per firstFail batch65)

1. **batch2 init userdisplay+hud #0** (logdiff@1/7,8
   orig FindSmallestZoneForPosition(pos=10,20,5)
   vs rev GetPositionRelativeToOutsideWorld lalu
   Find): pola sama wave74 w74_place_proc sejak
   19 Des — orig tidak tercatat memanggil
   GetPositionRelativeToOutsideWorld di
   CPlaceName::Process (inline/tidak dipanggil),
   rev PLT sink. Sink itu kini exclude simetris
   di case init: badan asli kedua sisi, stack
   entry-exit kosong sehingga pos utuh dan arg
   Find sama. Risiko: bila rev memang salah
   memanggilnya (orig tidak), offset outside-world
   tak teruji di script ini; wave74 tetap
   menangkapnya (di luar slice).
2. **batch3 renderer scan+construct+request**
   (logdiff@78/89,89 RwMatrixRotate rwmat field
   semantik identik, beda pad word 7/11/15 orig
   0000007e/e88c0000/0000007c vs rev 0): pad
   RwMatrixTag sisa stack tak terinisialisasi di
   RequestObjectsInDirection orig, rev `{}`
   nol. `rwMatTag` kini menol-kan word 7/11/15 di
   salinan hash+field; word 3 (flags -1 kedua
   sisi) tetap dibandingkan.
3. **batch3 loaders setupcommon+mutasi** (log
   sudah sama; statefields F23, fabdiff
   F23+0x18 orig c7b6a59483726101 vs rev 1):
   byte +0x18 = m_bOwnsArrays=1 kedua sisi, sisa
   orig pola arena tak tersentuh (m_bDealWith-
   NoMemory + padding tak terinisialisasi, quirk
   yang memang dicatat source), rev nol karena
   `new CVehicleStructurePool()` value-init.
   Source kini default-init
   `new CVehicleStructurePool`; semua field lain
   di-assign sebelum dipakai.
4. **batch4 cam #0 Process** (logdiff@7/34,19 orig
   Normalise(0,0,0) vs rev GetTaskDuck(F21,1,
   ret=F22 preset)): sink 465 Normalise + 578
   GetTaskDuck dilepas di cam (102 sink). Badan
   asli: Normalise nol -> x=1; intel fab21 nol
   -> duck null, sama kedua sisi (pola GetTask*
   batch63-65). State bCamCollideWithPeds yang
   beda diharapkan ikut sembuh bila akarnya
   cabang duck preset; BELUM TERBUKTI.
5. **batch4 camdw #0 TwoPlayer** (logdiff@1/26,13
   orig Normalise(0,0,0) vs rev
   Normalise(-0.77,-0.66,0)): sink 465+578
   dilepas di camdw (65 sink). INFERENSI
   panggilan Normalise pertama rev inline/tak
   tercatat sehingga yang tercatat panggilan
   berikutnya; badan asli sama kedua sisi.
6. **batch4 worldphys #0 ProcessCollision**
   (logdiff@3/5,5 orig Reorthogonalise(F9) vs rev
   ApplyTurnSpeed(F1)): sink 454 Reorthogonalise
   dilepas (66 sink), pola CrossProduct/
   Multiply3x3/operator=/operator* batch56-65.
   Badan asli menormalisasi basis F9 ter-seed;
   perekam lama tidak menulis matriks sehingga
   state F9 ikut beda.
7. **batch4 loaders #4 CStreaming::Init2** (rev
   crash sig11 sebelum sink pertama, orig log 10
   Clear@1): bug source TERAMATI —
   `txdPool = *reinterpret_cast<void**>(
   CTxdStore_ms_pTxdPool)` deref berlebih:
   variabel itu sendiri pointer pool, deref
   pertama membaca pool->m_pObjects sebagai pool,
   lalu entry 0 di-deref sebagai m_pObjects/
   m_byteMap. Kini `txdPool =
   CTxdStore_ms_pTxdPool`. Dua pemakaian lain di
   Streaming.cpp deref sekali untuk mencapai
   entri m_pObjects dan benar untuk indeksnya,
   tidak diubah. Sesudah fix, loop TXD membaca
   flags fab13 0x80 (slot kosong, short-circuit)
   dan Clear sink diharapkan tercatat rev.
8. **wave55 mirror** (restore/setup + diag rev
   crash, diag sync rev lulus, diag orig lulus):
   INFERENSI kuat dari disasm libdtrev lokal +
   source — compiler rev meng-inline
   CopyCameraMatrixToRWCam/CalculateFrustumPlanes
   (se-TU, IPA) ke Set/RestoreCameraAfterMirror,
   sehingga entry-hook batch65 tak pernah kena
   rev dan Copy inline men-deref frame RwCamera
   fabrikasi (rwcam+8 = pola 0x5A). Orig memanggil
   out-of-line ke entry ter-hook. Kedua fungsi
   kini `__attribute__((noinline))` di Camera.cpp
   (pola AddRemap batch65, perilaku sama).
9. **batch4 camera #3 CamControl** (log sama;
   fabdiff F0+0xd8 m_fPedZoomSmoothed orig 1.94
   vs rev 1.975, F0+0x370 Cams[0].CamTargetEntity
   orig kata asing vs rev 0): konstanta
   SmoothZoom TIDAK diubah dari satu titik data —
   delta orig 0.06 (smoothed 2.0, target 0, step
   0.5) cocok tiga keluarga: 0.12*step,
   proporsional 3%, 0.05*1.2. Seed utama #3 kini
   smoothed=4.0 diskriminatif: konstan-step orig
   3.94, proporsional 3.88, rev 3.975. Rerun
   menentukan keluarga sebelum source diubah.
   Beda CamTargetEntity BELUM TERBUKTI akarnya.

## Sisa belum disentuh (akar berlabel)

- **batch4 firerope** (beda float CRope::Update
  beberapa ULP, +60 kata): urutan aritmetika per
  disasm, di luar bukti batch65; tidak
  dinormalisasi (melemahkan oracle float).
- **batch4 cam/camdw/camera/worldphys/loaders
  sisa**: pelepasan sink/seed tidak diklaim
  menutup case; log total cam 34 vs 19, camdw
  26 vs 13 masih jauh. firstFail rerun yang
  menentukan.
- **world2** (streaming Init crash, glass crash,
  sprite_gxt IsPointInsideLine 53/275): file di
  luar izin edit slice ini. Catatan: fix Init2
  di Streaming.cpp menyentuh file yang juga
  relevan world2; integrator periksa konflik
  dengan slice pemilik world2.

## Delta / plafon

- Simbol di case gagal slice ini: 94 (batch2
  init 4, batch3 renderer 14 + loaders 11,
  batch4 cam 14 + camdw 13 + camera 13 +
  worldphys 7 + firerope 6 + loaders 10,
  wave55 mirror 2). Batch65 delta slice ini:
  wave55 +1 case diag (0 simbol), firstFail
  lain bergeser/menyempit (loaders batch3 log
  sama, worldphys log 5=5, camera log sama).
- Kandidat terdekat bila rerun bersih: batch2
  init 4 (exclude GetPosRel), batch3 renderer
  14 (mask pad) + loaders 11 (pool default-init),
  wave55 mirror 2 (noinline Copy/Frustum),
  batch4 loaders 10 (deref txdPool). Sisanya
  membuka firstFail berikutnya, bukan delta yang
  dijanjikan. Plafon slice ini +94 -> 16123 bila
  semua case gagal lulus.
- Rerun diminta integrator: `wave55
  batch2_coremath batch3_coremath
  batch4_coremath` (grup penuh). Baca: diag rev
  mirror vs mirror utama, fabdiff F0+0xd8 camera
  utama #3 (3.94 vs 3.88), Clear sink loaders
  #4 rev, dan firstFail baru cam/camdw/worldphys.
