# Batch62 — COREMATH/WORLD (triase batch61)

- Basis TERAMATI: HEAD `67acde9`, hasil
  `~/workspace/gtasa-results/2026-12-22-batch61/`:
  batch2_coremath 8/9 (init crash sig11),
  batch3_coremath 6/8 (renderer, loaders),
  batch4_coremath 2/9 (cam 33/45, camdw 12/42,
  camera 30/42, worldphys 11/24, firerope 3/21,
  loaders 24/33, render 3/33 fail),
  batch5_coremath 13/13, batch3world 39/39,
  world 9/9, world2 124/131, wave30 13/15,
  wave55 6/8.
- Tanpa commit/push/ADB/build APK. Syntax-check host
  `g++ -fsyntax-only -std=c++17` OK: test_batch2/3/4_
  coremath.cpp, test_wave30.cpp, test_wave55.cpp,
  source/library/jpeg/L09Jpeg.cpp,
  source/game/Core/MainFree.cpp (warning offsetof
  lama saja). **Tidak ada klaim verified dari batch
  ini**; verified hanya sesudah rerun A/B perangkat.
- Diff file lain di working tree (wave15_*,
  batch61_unclaimed, FlowScreen, Object,
  VisibilityPlugins, proposals/batch62/{hud,
  platform,renderware}.md) bukan milik slice ini.

## Fix batch62 (per firstFail batch61)

1. **wave55 restore/setup_mirror** (2 fail, hanya
   `w55 slot GOT rev CalculateFrustumPlanes`):
   TERAMATI entry-hook orig batch61 lulus, kini slot
   rev yang hilang (self-call satu TU di rev juga).
   Fallback entry-hook di test_wave55.cpp dibuat
   simetris: sisi rev memakai
   `revNamed("rev_"+mangled)`. BELUM TERBUKTI sampai
   rerun (simbol rev harus ter-ekspor).
2. **wave30 jccoefct compress_output scen2**
   (logsize orig 20 vs rev 24, diag co2 sama):
   INFERENSI kuat aritmetika lane — selisih tepat 4
   = satu log `access_virt_barray` (4 lane); scen2
   satu-satunya rowsPer=2, jadi orig meng-hoist
   akses buffer keluar loop vert (pola varian trans
   L10 di binary sama). Fix source
   `source/library/jpeg/L09Jpeg.cpp` compress_output
   0x5638E0: akses buffer sebelum loop vert.
3. **batch3 renderer scan+construct+request**
   (crash kedua sisi sig11, last VIRT@16(F5,ret=1),
   want-missing ScanBigBuildingList dst): TERAMATI
   slot2 = AsAtomicModelInfoPtr (BaseModelInfo.h),
   hasil preset allVirt=1 di-deref
   Renderer.cpp:1158 `At<uint16>(atomic,0x2C)` di
   ScanSectorList. Preset slot2/3 ke fab5 hanya di
   skrip scan (pola loaders batch48; render/
   visibility yang sudah lulus tidak disentuh).
4. **batch4 render #3 NewTileRendererCB** (3 fail:
   logdiff DrawRect#2 rect bottom orig +0 vs rev
   -0/0x80000000, asing RwRenderStateSet(int15,
   asing)): (a) INFERENSI kuat source — height=0,
   type=1: orig +0 berarti negasi int dulu baru
   konversi float, rev `-height` float memberi -0.
   Fix `source/game/Core/MainFree.cpp`:
   `static_cast<float>(-RsGlobal.maximumHeight)`.
   (b) TERAMATI spec sink salah kelas: state enum +
   nilai void* berisi fogColour 0xFFxxxxxx. Spec
   baru `iu` di test_batch4_coremath.cpp — `u`:
   nilai <=32-bit dibandingkan sebagai nilai,
   pointer asli sebagai ptrTag (tekstur fab tetap
   terbedakan).
5. **batch4 loaders #2 LoadScene** (asing
   `CIplStore::SetupRelatedIpls[sink](asing,-1,
   asing)`): TERAMATI spec `pip` salah kelas —
   arg1 nama string, arg3 `&gpLoadedBuildings[n]`
   array global DSO (FileLoader.cpp:1488). Spec
   diganti `sib` (isi string + buffer out-param,
   pola `b` batch61). 24 fail loaders tidak
   diklaim tertutup oleh ini; firstFail berikutnya
   yang menentukan.
6. **batch4 camera #3 CamControl** (logdiff@7 orig
   GetPad(0,F14) vs rev IsCoop): TERAMATI kelas
   sama batch56 cam — rev meng-inline GetPad
   (array Pads), orig PLT; sink 338 masih dipatch
   di camera. Sink 338 dikeluarkan dari sinkIds
   camera (154->153), badan asli `&Pads[0]`, global
   Pads ter-seed nol kedua sisi. 30 fail camera
   tidak diklaim tertutup.
7. **batch2 init** (crash sig11 utuh tanpa nama
   skrip, guard per skrip + teardown sudah ada):
   diag baru `batch2_coremath_diag_init_setup`
   (0 klaim) — setupCase init persis + resetScript
   + destruktor, tanpa script. Lulus = crash di
   script yang lolos guard; crash = setup/teardown.

## Sisa belum disentuh (akar berlabel)

- **batch3 loaders** (1 fail, fabdiff F5+0x6a8 ptr
  heap beda + F23 arena 0x80 rev): INFERENSI
  0x80 = memset flags pool SetupCommonData
  (VehicleModelInfo.cpp:1772, 50 byte) yang di
  orig tidak mendarat di offset arena yang sama
  meski log alloc kedua sisi sama; F5+0x6a8 ptr
  asing mentah (kemungkinan alokasi AddRemap di
  luar sink). BELUM TERBUKTI siapa menulis apa —
  perlu log alloc per panggilan / split skrip
  setupcommon vs objectdata vs cddirectory, bukan
  normalisasi asing global (melemahkan oracle).
- **batch4 cam/camdw** (logdiff GetTaskClimb/
  GetTaskSwim ekstra orig, rev langsung
  GetCameraTargetPos/Normalise): INFERENSI rev
  meng-inline GetTask* (LTO), orig PLT — kelas
  GetPad, tetapi melepas sink berbahaya: arg intel
  null di fixture, badan asli men-deref null.
  Perlu seed intel+task-manager valid dulu
  (fab baru, task list kosong/berisi) sebelum
  sink 580/581 dilepas dari cam/camdw.
- **batch4 worldphys** (log orig 708 vs rev 9,
  rev ApplyTurnSpeed dini), **firerope** (beda
  float 1-ulp CRope::Update, +62 kata): urutan
  panggilan/aritmetika per disasm, di luar bukti
  batch61.
- **world2** (streaming Init crash, glass crash,
  sprite_gxt IsPointInsideLine 53/275): file
  test_platform_world.cpp di luar izin edit slice
  ini. batch3world/world/batch5 sudah 100%.

## Delta / plafon

- Simbol di case gagal slice ini: 105 (batch2
  init 4, batch3 renderer 14 + loaders 11, batch4
  cam 14 + camdw 13 + camera 13 + worldphys 7 +
  firerope 6 + loaders 10 + render 10, wave30
  jccoefct 1, wave55 mirror 2).
- Delta realistis batch62 bila rerun bersih:
  wave55 2 + wave30 1 + batch3 renderer 14 +
  batch4 render 10 = **+27** (15821 -> 15848/
  18265). Plafon slice ini +105 -> 15926 bila
  semua case gagal lulus; loaders/camera hanya
  membuka firstFail berikutnya.
- Rerun diminta integrator: `wave55 wave30
  batch2_coremath batch3_coremath batch4_coremath`.
  Baca firstFail baru per case; diag_init_setup
  dan diag jcc co2 menentukan apakah crash/hoist
  benar tertutup.
