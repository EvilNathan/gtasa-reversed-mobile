# Batch65 — COREMATH/WORLD (triase batch64)

- Basis TERAMATI: HEAD `5343bed`, verified
  15.979/18.265, hasil
  `~/workspace/gtasa-results/2026-12-22-batch64/`:
  batch2_coremath 9/10 (init #1 PedStats log
  502 vs 0), batch3_coremath 6/8 (renderer
  logdiff@78 RwMatrixRotate, loaders logdiff@35
  AddRemap vs GetModelInfo), batch4_coremath 3/9
  (cam/camdw/camera/worldphys/firerope/loaders;
  loaders maju ke #4 Init2 crash kedua sisi),
  batch5_coremath 12/12, batch3world 39/39,
  world 9/9, wave55 9/13 (mirror + diag rev
  crash, diag setup/orig lulus). world2 124/131
  di luar izin edit slice ini, tidak disentuh.
- Tanpa perangkat/build APK/commit. Syntax-check
  host `g++ -fsyntax-only -std=c++17` bersih:
  test_batch2/3/4_coremath.cpp, test_wave55.cpp,
  VehicleModelInfo.cpp. **Tidak ada klaim verified
  dari batch ini**; verified hanya sesudah rerun
  A/B perangkat.
- Diff file lain di working tree bukan milik
  slice ini.

## Fix batch65 (per firstFail batch64)

1. **batch2 init #1 CPedStats::Initialise**
   (logdiff@0/502,0, fabdiff F15 pola -1 rev,
   absent-hit asing CDecision::From): dua akar.
   (a) Exclude lama
   `_ZN9CPedStats25LoadDefaultDecisionMakerEv`
   salah kelas — simbol nyata
   `CDecisionMakerTypesFileLoader::
   LoadDefaultDecisionMaker` (0x560780) — sehingga
   badan asli jalan asimetris: orig via PLT
   tercatat 502 sink, rev direct/internal tak
   tercatat. (b) Badan rev mengalokasi
   CDecisionMakerTypes 0xF1C0 ke arena alloc
   fab15 0x8000, overflow mengorupsi `g_out`
   rev (log rev 0 termasuk CALL) dan menulis
   pola -1 ke F15. LoadPedStats (0x5605F8) +
   LoadDefaultDecisionMaker kini sink baru
   147/148 di-entry-hook kedua sisi selalu
   (pola batch3 AddRemap); klaim Initialise
   teramati alloc 0x8BC + default 43 entri + 2
   panggilan callee (want ditambah). Callee
   diklaim case lain, tidak diklaim di sini.
2. **batch3 renderer scan+construct+request**
   (logdiff@78/89,89 RwMatrixRotate mat hash
   beda, t/axis/angle sama; statefields guard
   oldCameraPosn beda): (a) `matTag` meng-hash
   0x50 untuk RwMatrixTag yang hanya 0x40 —
   16 byte stack sesudah struct ikut hash dan
   beda per sisi. Spec baru `n` = rwMatTag
   persis 0x40 + 16 field float (RwMatrixRotate/
   Update/Translate), agar beda isi matriks
   asli terlihat di firstFail rerun, bukan hash
   buta. (b) oldCameraPosn/View write-only
   (header file: rev dioptimasi hilang) tapi
   guard+storage tetap di-seed/snapshot pair/
   shared sehingga selalu beda tanpa perilaku
   teramati; 4 entri kini `keep` (tak di-seed/
   snapshot, pola tabel konstan).
3. **batch3 loaders setupcommon+mutasi**
   (logdiff@35/106,70 orig AddRemap[sink]
   "blade92body256a" vs rev GetModelInfo#range
   "blade"; fabdiff F5+0x6a8, F22/F23 pola 0x80):
   (a) AddRemap rev ter-inline ke SetupCommonData
   (satu TU VehicleModelInfo.cpp) sehingga
   entry-hook batch64 tak pernah kena di rev;
   orig memanggil out-of-line x36. Source
   AddRemap kini `__attribute__((noinline))`
   (perilaku sama, struktur panggilan orig
   dipertahankan). (b) Arena alloc fab23 0x8000
   tak muat storage pool SetupCommonData 0xA8C0
   — overflow ke fab tetangga (F22/F23). kFabSize
   batch3 0x8000 -> 0x10000.
4. **batch4 cam #0 Process** (logdiff@9/39,22
   orig FindPlayerVehicle(-1,0,ret=F16 preset)
   vs rev GetUsingParachute(F21,ret=F22 preset)):
   sink 40 FindPlayerVehicle + 585
   GetUsingParachute dilepas di cam. Rev inline
   FindPlayerVehicle (m_pVehicle nol -> null,
   cabang beda dari preset fab16); badan asli
   vehicle null + intel fab21 nol -> parachute
   null, sama kedua sisi (pola GetTask*).
5. **batch4 camdw #0 TwoPlayer** (logdiff@1/29,13
   orig FindPlayerVehicle ret=F16 vs rev
   Normalise): sink 40+585 dilepas di camdw,
   pola cam.
6. **batch4 camera #3 CamControl** (logdiff@6/8,7
   orig RegisterReference(F15,F0+880) vs rev
   FindPlayerPed(-1,ret=F15); fab F0+0xd8 float
   + F0+0x370 beda): sink 14 FindPlayerPed +
   444 RegisterReference dilepas di camera.
   Badan asli: Players pPed fab15;
   RegisterReference pReferences/pEmptyList nol
   -> tanpa tulis, sama kedua sisi. Beda float
   F0+0xd8 BELUM TERBUKTI ikut sembuh; rerun
   yang menentukan.
7. **batch4 worldphys #0 ProcessCollision**
   (logdiff@3/36,6 orig CMatrix::operator=
   (F9,stack) vs rev ApplyTurnSpeed): sink 459
   operator= dilepas. Rev inline copy 0x40;
   perekam lama menyalin 0x50 termasuk
   m_pRwMat/owner stack — asimetris sendiri.
   Badan asli copy 0x40 + RwMat null ter-seed.
8. **batch4 loaders #4 CStreaming::Init2**
   (crash kedua sisi, last=CALL Init2; #3
   Load2dEffect batch64 kini lulus): Init2
   membaca `CTxdStore::ms_pTxdPool` ter-seed nol
   lalu deref pool null di loop 5000 entri TXD.
   Script #4 utama/varian/mutasi men-seed pool
   fab11/storage fab12/flags fab13 semua 0x80
   (slot kosong, pola poolSeed). Sekalian
   kFabSize batch4 0x8000 -> 0x10000: alloc
   Init2 CLink[1498] ~0x8C40 overflow arena
   lama mengorupsi fab/global tetangga.
9. **wave55 mirror** (diag setup+orig lulus,
   diag rev crash sesudah syncMirror batch64):
   INFERENSI slot GOT rev Copy/Frustum yang
   ketemu milik TU lain sedangkan panggilan
   se-TU Camera rev direct-bl ke badan asli
   (deref RwCamera fixture) — entry-hook lama
   hanya dipasang bila slot hilang. CopyCamera-
   MatrixToRWCam + CalculateFrustumPlanes kini
   SELALU entry-hook kedua sisi di case mirror
   (dedup target; jalur GOT tetap perekam sama).
   Diag baru `w55_diag_mirror_sync_rev` (sync
   global rev saja, 0 klaim) memisah crash
   sync vs badan/hook. BELUM TERBUKTI sampai
   rerun.

## Sisa belum disentuh (akar berlabel)

- **batch4 firerope** (3/21 fail, beda float
  CRope::Update F22+0x808 dst beberapa ULP,
  +58 kata): urutan aritmetika per disasm, di
  luar bukti batch64; tidak dinormalisasi
  (melemahkan oracle float).
- **batch4 cam/camdw/camera/worldphys/loaders
  sisa**: log total masih jauh beda (cam 39 vs
  22, worldphys 36 vs 6); pelepasan sink/seed
  tidak diklaim menutup case. firstFail rerun
  yang menentukan.
- **batch3 renderer isi matriks** sesudah
  rwMatTag: bila field float tetap beda, itu
  beda source RequestObjectsInDirection yang
  kini terbaca persis di firstFail.
- **world2** (streaming Init crash, glass
  crash, sprite_gxt IsPointInsideLine 53/275
  orig=0 rev=1): file di luar izin edit slice
  ini.

## Delta / plafon

- Simbol di case gagal slice ini: 94 (batch2
  init 4, batch3 renderer 14 + loaders 11,
  batch4 cam 14 + camdw 13 + camera 13 +
  worldphys 7 + firerope 6 + loaders 10,
  wave55 mirror 2). Batch64 delta slice ini 0
  (firstFail bergeser, belum ada case lulus).
- Kandidat terdekat bila rerun bersih: batch2
  init 4 (entry-hook callee + akar overflow
  arena), batch3 loaders 11 (noinline AddRemap
  + arena), batch4 loaders 10 (seed txdPool +
  arena), wave55 mirror 2 (hook paksa).
  Sisanya membuka firstFail berikutnya, bukan
  delta yang dijanjikan. Plafon slice ini +94
  -> 16073 bila semua case gagal lulus.
- Rerun diminta integrator: `wave55
  batch2_coremath batch3_coremath
  batch4_coremath` (kFabSize batch3/4 berubah,
  jadi grup penuh, bukan case tunggal). Baca
  diag mirror sync rev vs diag rev, field
  rwmat renderer, dan firstFail baru
  cam/camdw/camera/worldphys/loaders batch4.
