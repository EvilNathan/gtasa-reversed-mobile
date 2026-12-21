# Batch63 — COREMATH/WORLD (triase batch62)

- Basis TERAMATI: HEAD `88871f5`, verified
  15.864/18.265, hasil
  `~/workspace/gtasa-results/2026-12-22-batch62/`:
  wave30 15/15 tuntas, batch5_coremath 12/12,
  batch3world 39/39, world 9/9,
  batch2_coremath 9/10 (init crash sig11,
  diag_init_setup lulus), batch3_coremath 6/8
  (renderer crash kedua sisi last=CALL ScanWorld,
  loaders 1 fail fabdiff), batch4_coremath 3/9
  (render kini lulus; cam 33/45, camdw 12/42,
  camera 30/42, worldphys 11/24, firerope 3/21,
  loaders 24/33 fail), wave55 6/8
  (restore/setup_mirror crash sig11).
  world2 124/131 di luar izin edit slice ini
  (test_platform_world.cpp), tidak disentuh.
- Tanpa commit/push/ADB/build APK. Syntax-check host
  `g++ -fsyntax-only -std=c++17` bersih:
  test_batch2/3/4_coremath.cpp, test_wave55.cpp.
  **Tidak ada klaim verified dari batch ini**;
  verified hanya sesudah rerun A/B perangkat.
- Diff file lain di working tree (wave15_audio/hud/
  save, proposals/batch63/{audio,hud}.md) bukan
  milik slice ini.

## Fix batch63 (per firstFail batch62)

1. **batch3 renderer scan** (crash kedua sisi
   sig11, last=CALL CRenderer::ScanWorld,
   want-missing CWorldScan::ScanWorld[sink] dst):
   TERAMATI ScanWorld membaca RwCamera dari
   TheCamera+0x930 (Renderer.cpp `RwCamera()`) lalu
   farClip+0xAC sebelum sink pertama; field +0x930
   tidak ter-seed (nol) -> deref null kedua sisi.
   Seed hanya skrip scan: `gptr("TheCamera",0x930,4)`
   — fab4 sudah RwCamera fabrikasi commonSeed
   (farClip 300@+0xAC, frame+8=fab4, matriks+0x20,
   viewX/Y nol -> polygon (60,60)/(15,15) sesuai
   want callback-literal). BELUM TERBUKTI sampai
   rerun; Construct/Request sesudahnya belum pernah
   teramati jalan di skrip ini.
2. **batch4 loaders #2 LoadScene** (asing-orig
   `CColAccel::cacheIPLSection[sink](asing,0)`):
   TERAMATI arg1 = array statis `gpLoadedBuildings`
   (FileLoader.cpp:1541, kelas sama SetupRelatedIpls
   batch62). Spec cacheIPLSection `pi`->`bi` dan
   tetangganya addIPLEntity `pii`->`bii` (argumen
   sama, FileLoader.cpp:1510); isi array tetap
   teramati lewat CWorld::Add per entitas. 24 fail
   loaders tidak diklaim tertutup; firstFail
   berikutnya yang menentukan.
3. **batch4 camera #3 CamControl** (logdiff@6 orig
   CycleWeaponLeftJustDown(G:Pads+0,ret=0) vs rev
   IsCoop): TERAMATI rev CamControl source tidak
   memanggil CycleWeapon* (inline/absen, kelas
   GetPad batch62). Sink 332/334
   (CycleWeaponLeft/RightJustDown) dikeluarkan dari
   sinkIds camera (153->151), badan asli kedua sisi:
   Pads ter-seed nol + widget null -> false, sama
   ret preset 0. INFERENSI aman di seed ini; bila
   widget hidup cabang beda tetap teramati
   state/log, jadi bukan normalisasi buta.
4. **batch4 worldphys #0 ProcessCollision**
   (logdiff@3/644,9 orig operator*(mat,vec) vs rev
   ApplyTurnSpeed): INFERENSI kuat rev meng-inline
   operator* CMatrix*CVector, pola CrossProduct/
   Multiply3x3/GetBoundCentre batch56-60. Sink 602
   dikeluarkan dari sinkIds worldphys (70->69),
   badan asli menghitung hasil sama kedua sisi.
5. **batch4 cam/camdw GetTaskClimb/Swim** (cam #0
   logdiff@2 orig GetTaskClimb(null,ret=F22) vs rev
   GetCameraTargetPos; camdw #0 orig
   GetTaskSwim(null) vs rev Normalise): langkah
   yang disyaratkan batch62 dijalankan — seed intel
   valid + sink dilepas. `g_seedIntel` (hanya case
   cam/camdw): CPedIntelligence fab21 nol 0x440
   (m_pPed=fab15, m_taskManager+0x08 slot nol),
   ped fab15+0x538=fab21; sink 580/581 dikeluarkan
   dari sinkIds cam (109->107) dan camdw (72->70).
   Badan asli GetTask* return null kedua sisi
   (bukan preset fab22 non-null palsu). BELUM
   TERBUKTI: urutan JetPack/Duck/Fighting sesudah
   swim/climb null belum teramati; case lain tidak
   kena seed ini (flag per case, fork per case).
6. **batch3 loaders** (1 fail fabdiff F5+0x6a8 ptr
   heap beda, F22+0x7f98 pola 0x80 orig vs ptr heap
   rev, +58 kata): script gabungan
   setupcommon+objectdata+cddirectory+mutasi
   dipecah tiga script (seed/baris sama) agar
   penulis arena/alloc terlokalisasi per klaim,
   tanpa normalisasi asing global. Ini diag
   struktural, bukan klaim fix: script yang fail
   di rerun menunjuk akar berikutnya.
7. **wave55 mirror crash**: TERAMATI script mirror
   baru pertama kali jalan batch62 (sebelumnya
   setup gagal slot GOT), jadi crash bisa di
   badan/fixture, bukan otomatis entry-hook rev.
   Diag baru 0 klaim: w55_diag_mirror_setup
   (setup+teardown saja), w55_diag_restore_{orig,
   rev}, w55_diag_setup_{orig,rev} (satu sisi per
   case, fork loader mengisolasi). Hasil rerun
   menentukan sisi/tahap sebelum fix apa pun.
8. **batch2 init crash**: TERAMATI diag_init_setup
   lulus (setup/teardown bersih) tapi init tetap
   crash sig11 utuh tanpa nama skrip meski guard
   per skrip terpasang. INFERENSI handler di stack
   yang rusak/penuh ikut crash sebelum siglongjmp.
   crashInstall kini memasang altstack statis
   64 KB + SA_ONSTACK (test_batch2_coremath.cpp
   saja); crash tetap fail bernama per skrip,
   bukan lulus diam-diam. BELUM TERBUKTI akar
   crash-nya; nama skrip dari rerun yang menentukan.

## Sisa belum disentuh (akar berlabel)

- **batch4 firerope** (3/21 fail, beda float
  CRope::Update F22+0x808 dst, +62 kata): urutan
  aritmetika per disasm, di luar bukti batch62;
  tidak dinormalisasi (melemahkan oracle float).
- **batch4 cam/camera/worldphys/loaders sisa**:
  firstFail baru sesudah fix 2-5 di atas yang
  menentukan; log total masih jauh beda
  (cam 44 vs 24, worldphys 644 vs 9) jadi satu
  sink dilepas tidak diklaim menutup case.
- **world2** (streaming Init crash, glass crash,
  sprite_gxt IsPointInsideLine 53/275): file di
  luar izin edit slice ini.

## Delta / plafon

- Simbol di case gagal slice ini: 94 (batch2 init
  4, batch3 renderer 14 + loaders 11, batch4 cam
  14 + camdw 13 + camera 13 + worldphys 7 +
  firerope 6 + loaders 10, wave55 mirror 2).
- Kandidat terdekat bila rerun bersih: batch3
  renderer 14 (akar null-deref teridentifikasi
  persis). Sisanya membuka firstFail berikutnya,
  bukan delta yang dijanjikan. Plafon slice ini
  +94 -> 15958 bila semua case gagal lulus.
- Rerun diminta integrator: `wave55 batch2_coremath
  batch3_coremath batch4_coremath`. Baca diag
  mirror (sisi/tahap crash), nama skrip init,
  script loaders batch3 yang fail, dan firstFail
  baru cam/camdw/camera/worldphys/loaders batch4.
