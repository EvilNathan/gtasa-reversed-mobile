# Batch61 — CORE/MATH + dorman kecil (triase batch60)

- Basis TERAMATI: HEAD `cef0446`, hasil
  `~/workspace/gtasa-results/2026-12-22-batch60/`:
  batch2_coremath 8/9 (init crash), batch3_coremath 6/8,
  batch4_coremath 2/9, batch3world 39/39, world 9/9,
  tasks 223/223, wave30 6/15, wave55 5/8, world2 124/131,
  events 54/55, models 17/19.
- Tanpa commit/push/ADB/build APK. Syntax-check host
  `g++ -fsyntax-only -std=c++17` OK: test_batch{3,4,5}_
  coremath.cpp, test_wave30.cpp, test_wave55.cpp,
  source/game/Core/Camera.cpp,
  source/library/jpeg/L10Jpeg.cpp.
  **Tidak ada klaim verified dari batch ini**; verified
  hanya sesudah rerun A/B perangkat koordinator.
- Catatan: diff test_wave15_audio.cpp di working tree
  bukan milik slice ini (sudah ada sebelum worker ini),
  tidak disentuh.

## Fix batch61 (per firstFail batch60)

1. **wave55 draw_borders** (11 checks/2 fail, rect bawah
   orig `(0,525,800,600)` vs rev `(0,600,800,525)`):
   TERAMATI divergensi source. Fix
   `source/game/Core/Camera.cpp` DrawBordersForWideScreen:
   `CRect bottom(0, height-bar, width, height)`.
2. **wave55 restore/setup_mirror** (fail hanya slot GOT
   orig `CalculateFrustumPlanes` hilang, self-call satu
   TU): sink itu ditambah ke allowlist entry-hook orig
   batch60 di test_wave55.cpp. BELUM TERBUKTI sampai rerun.
3. **wave30 jccoefct compress_output crash semua
   skenario** (diag co0..3 crash): TERAMATI bug fixture —
   `whole_image[MAX_COMPONENTS=4]` di coef+0x70..0x90
   (L09Jpeg.h), fixture menulis 10 token sehingga menimpa
   `entropy`/`inputctl` Side; `encode_mcu` (entropy+0x08 =
   coef+0x98) jadi token 16. Fix: tulis 4 token.
4. **wave30 jctrans compress_output** (scen0/1 logdiff@14
   orig blok asli 24 vs rev dummy 9002; scen2 2 field
   coef beda, vert orig 0 vs rev 2): INFERENSI kuat dari
   lane A/B (bukan disasm, .so tidak tersedia di VM):
   (a) dummy baris hanya di iMCU row terakhir — `ylim`
   di-gate `iMCU_row_num < total_iMCU_rows-1`, pola `y_ok`
   jdcoefct di file yang sama; (b) tail selalu reset
   mcu_ctr/MCU_vert_offset + hitung ulang
   MCU_rows_per_iMCU_row (pola NextIMcuRow L09), bukan
   hanya bila iMCU berikutnya ada. Fix di
   `source/library/jpeg/L10Jpeg.cpp` compress_output
   0x56AE54. Jumlah fail scen2 (2) cocok persis dengan
   vert+rows yang beda.
5. **batch3 renderer asing** (`qsort(...,asing)` comparator):
   comparator adalah sortLODs (source Renderer.cpp:762,
   ledger 0x4F5104). Ditambah slot callback ke-4 di
   test_batch3_coremath.cpp (orig base+0x4F5104, rev
   `rev__Z8sortLODsPKvS0_`), tag `CB:sortLODs` kedua sisi.
6. **batch4 render asing** (DrawRect#2): TERAMATI spec sink
   kelebihan satu arg — DrawRect 2 arg spec `ppp`,
   DrawRect#2 5 arg spec `pppppp`; arg ekstra membaca
   register sampah = asing (kelas CheckPeds batch60).
   Spec diganti nilai deref `RC`/`RCCCC` (pola batch5).
7. **batch4 loaders asing** (`ReadLine(0,asing,512)` buffer
   caller stack/statis): spec baru `b` di
   test_batch{3,4,5}_coremath.cpp — log `buf`/`null`,
   identitas ptr tidak dibandingkan (isi ditulis semantik
   readline, teramati lewat parsing berikutnya, diungkap
   di komentar). ReadLine spec `lpi`→`lbi` tiga file.

## Sisa belum disentuh (butuh disasm/bukti rerun)

- **batch2 init** crash sig11 utuh tanpa nama skrip:
  tetap perlu bukti checkpoint perangkat (proposal
  batch60), tidak ditebak.
- **batch3 loaders** state fabdiff F5+0x6a8 ptr beda +
  F23 arena alloc: orig pola fabrikasi utuh, rev byte
  0x80 di +0x8.. — siapa menulis 0x80 (SetupCommonData/
  ObjectData/LoadCdDirectory rev) belum terbukti; perlu
  log alloc per panggilan atau disasm, bukan preset.
- **batch4 cam** (logdiff@2 GetTaskClimb ekstra orig),
  **camdw** (GetTaskSwim/FollowPed TwoPlayer rev
  ringkasan), **camera** (logdiff@7 orig GetPad(0) vs rev
  IsCoopGameGoingOn; rev `currentPad ? currentPad :
  GetPad(0)` — orig tampaknya GetPad tanpa syarat atau
  membaca global lain; jangan ubah source tanpa disasm
  CamControl 0x4B4C48), **worldphys** (log orig 644 vs
  rev 9, rev ApplyTurnSpeed dini), **firerope** (beda
  float 1-ulp CRope::Update): semua urutan panggilan/
  aritmetika per disasm, di luar bukti batch60.
- **world2/events/models**: crash/fail milik
  test_platform_world.cpp (streaming Init, glass,
  sprite_gxt IsPointInsideLine) dan test_wave25.cpp
  (events_compute_simple, models_max_passengers,
  models_material_atomic_cb) — di luar izin edit slice
  ini; rekomendasi split/seed di proposal batch60
  dorman.md tetap berlaku. batch3world/world/tasks
  sudah 100% batch60.

## Rerun yang diminta integrator

`wave55 wave30 batch3_coremath batch4_coremath`
(+ batch5_coremath karena spec ReadLine/`b` menyentuh
file-nya). Baca firstFail baru per case; wave30 diag
co0..3 kedua varian menentukan apakah crash/ylim/tail
benar tertutup.
