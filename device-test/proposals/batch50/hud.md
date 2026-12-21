# Batch50 HUD — mode-12 `_ag`, pensiun veto 0

HEAD 1e15657, verified 15.271/18.265. Input:
`~/workspace/gtasa-results/2026-12-21-batch49/hud_wave15.jsonl`
(2.223 case = 868 pass / 18 fail / 1.337 crash; 656 simbol
= 577 verified + 79 reversed). Mode-11 `_af` **0/77 pass**:
76 crash (44 signal 11 + 32 signal 6) + 1 fail
`CMenuManager::CheckCodesForControls` (crash→fail — akar
pControlEdit batch49 terbukti sebagian, badan kini jalan
sampai cleanup/Menu_SaveSettings). Edit hanya slice HUD:
`device-test/native/tests/test_wave15_hud.cpp` + catatan
ini. Tidak commit/push, tidak run perangkat, tidak file
bersama. Verified tidak diklaim naik — kenaikan hanya
rerun A/B perangkat koordinator; `cases.inc` wajib regen
integrator.

## Cluster crash/fail (TERAMATI JSONL × ledger)

- 79 reversed = persis 79 simbol belum pernah pass;
  77 di antaranya non-pass `_af`, 2 sisanya
  (`Menu_RateGame`, `CHIDJoystick::InternalIsPressed`)
  fail jni-log akar library (`OS_ServiceRateApp`/
  `OS_GetDeviceInfo` di source/library, di luar slice
  HUD) — tetap dikecualikan dari `_ag`, pola batch47-49.
- Keluarga `_af`: CMenuManager 17, free Menu_*/OS_* 11,
  CLoadingScreen 7, CRadar 6 (+CHud::DrawRadar),
  CMenuSystem 5, SelectScreen 5, CWidgetPlayerInfo 4,
  CTouchInterface/MobileMenu/SaveScreen 3+3+3, sisanya
  screen/widget 1–2.
- Signal-6 tetap **32**, persis `_ae` dan `_ad` (45→44
  signal-11 hanya karena CheckCodes jadi fail). Semaphore
  POSIX + GOT-patch sem_wait mode-11 tidak mengubah satu
  pun hasil signal-6: hipotesis batch49 "sem_wait(nullptr)
  akar tunggal signal-6" **GUGUR** sebagai akar tunggal
  (TERAMATI hitungan; bisa saja Flush memang tidak pernah
  tercapai, atau abort di tempat lain sebelum/sesudahnya —
  JSONL hanya `signal 6`, tidak bisa dibedakan).
- **Pensiun veto: 0.** Tidak ada simbol reversed yang
  pass di satu varian + crash di varian lain (79 reversed
  semuanya belum pernah pass). 189 simbol pass+crash lain
  di grup ini sudah verified — case crash lamanya tidak
  memveto klaim apa pun, jadi tidak dihapus (menghapusnya
  hanya mengurangi cakupan regresi tanpa potensi klaim).

## Akar batch50 (TERAMATI source; dampak INFERENSI)

1. **Heap widget fixture terlalu kecil.** Mode-8
   mengalokasikan 190 heap widget 0x400, padahal
   `CWidgetHelpText` berukuran 0x20D8 dengan
   `m_messages[10]` di +0xCC (WidgetHelpText.h:89,134).
   `SettingsBeforeStartingGame` memanggil
   `ClearQueue(true)` pada widget 162 → menulis
   m_messages[1..9].Clear() jauh melewati blok 0x400 =
   heap corruption (abort signal-6 / segfault signal-11
   tergantung layout heap). Keluarga terdampak langsung:
   SettingsBeforeStartingGame, Menu_NewGame,
   Menu_RetryMission(+Wrapped), Menu_SwitchOff/On,
   MobileMenu::Exit/InitForPause (DeleteWidget/stack).
   Heap screen mode-5 juga hanya 0x100 untuk turunan
   SelectScreen.
2. **Stream render-queue menabrak tabel entri tekstur.**
   Mode-5: stream aux+0xA500, queueEnd aux+0x10000 —
   persis awal tabel entri mode-5/8/9/10. `Flush()`
   multiThread hanya set flag + sem_wait, tidak
   me-rewind pointer (RenderQueue.cpp:370-378); tanpa
   thread grafis mainWorkPointer terus tumbuh melewati
   queueEnd ke tabel entri lalu aux. INFERENSI akar
   sebagian signal-6 render berat (DrawFrontEnd,
   DrawMap, DrawRadarMap, PrepareToRender); BELUM
   TERBUKTI per simbol — badan ringan seperti
   DisplaySlider (32 DrawRect, semua lewat fake engine
   slot) juga signal-6, jadi ini bukan akar tunggal.
3. **CheckCodes fail = global Menu_SaveSettings tidak
   di-reset.** Cleanup memanggil Menu_SaveSettings yang
   menulis gta_sa.set (167 byte kedua sisi, isi beda)
   dari `CCamera::m_fMouseAccelHorzntl`,
   `MousePointerStateHelper+1`,
   `CVehicle::m_bEnableMouseSteering/Flying`, dan
   `g_fx.GetFxQuality()` (m_fxQuality +0xA4) — tidak
   satu pun ada di kGlobs, jadi sisa iterasi/sisi
   sebelumnya bocor (MobileMenuImplFree.cpp:209-233).
   MobileSettings::settings sudah disemai (seed 12).
4. **Statik tidak di-reset:** `CStats::StatTypesFloat[82]`
   /`StatTypesInt[223]` (RenderHealthBar
   GetStatValue(24), RenderBreathBar
   GetFatAndMuscleModifier) dan
   `CSprite2d::maVertices[8]` (staging semua DrawRect/
   Draw sprite; nextBufferVertex/Index sudah seed 20).
5. **Self CMenuManager CurrentScreen=0** sedangkan
   mirror FrontEndMenuManager 34 (seedVariant9): badan
   yang membaca `this` (DrawStandardMenus, DrawFrontEnd,
   CheckMissionPackValidMenu) melihat aScreens[0],
   badan yang membaca global melihat aScreens[34].

Akar spesifik sisa (screen HandleInput/Render,
CMenuSystem Display/CreateNewMenu, CRadar
LoadTextures/StreamRadarSections, CTouchInterface
CreateAll/LoadFromFile/DebugReload, OS_ApplicationPreinit,
Save/ConfirmSave, CLoadingScreen RenderSplash/Update,
Menu_Map*) BELUM TERBUKTI per simbol — mode-12 batas atas
jangkauan fixture, bukan bukti semua terbuka. Plafon
jujur: keluarga frontend render kemungkinan masih
menabrak state yang belum disemai (TXD/streaming asli,
font buffer penuh, pure-virtual di vtable turunan) dan
signal-6 bisa tetap 32 bila akarnya bukan 1/2.

## Fix mode-12 (`_ag`, 77 case), pensiun 0

- 77 case `hud_w15_e<idx>_ag` = `runCase(c, idx, 1, 12)`
  untuk 77 simbol non-pass `_af` (indeks/simbol cocok
  JSONL, cek script 0 mismatch). Case file
  2.223 → 2.300 (+77, -0).
- `kGlobs` seed 25 (seed-only, mode≥12): 8 entri akar
  3–4. Total kGlobs 192 entri = 0x15598 byte ≤ buffer
  0x16000 (cek script).
- `seedVariant12`: mouse accel 0.0025 + fx quality 2
  (nilai ctor CMenuManager), stat init 569/100
  (Stats.cpp Initialise); heap widget diganti blok
  0x2400 (lane 0x400 tersemai disalin, blok lama leak
  fork-per-case); heap screen stack gMobileMenu
  diganti blok 0x400 (pendingScreen alias mengikuti);
  stream render-queue dipindah ke heap 0x40000
  (queueEnd jauh, handler/objek queue sama).
- Self seeding mode-12 CMenuManager:
  CurrentScreen/PreviousScreen=34, MenuIsAbleToQuit=1.

## Verifikasi lokal

- Parse jsonl × DT_TEST: 77 `_ag` unik, indeks/simbol
  cocok `_af`; 0 nama case duplikat (2.300 DT_TEST);
  veto reversed pass+non-pass = 0 (ledger × jsonl).
- `kGlobs` 192 entri, 0x15598 ≤ 0x16000 (cek script).
- Compile-check NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Idevice-test/native -fsyntax-only
  test_wave15_hud.cpp` exit 0 (3 warning lama
  kPrefsLanguage/kReloadGxt/kOffFirstNum); host g++
  syntax-only juga exit 0.
- Tidak commit/push/run perangkat. File worker lain di
  tree (test_batch*_library, source/library/*) bukan
  slice ini, tidak disentuh.

## Potensi klaim naik + risiko veto

Maksimum **77 simbol** `_ag` pass pertama kali, 0 dari
pensiun. Subset paling terbukti: CheckCodesForControls
(akar 3, satu-satunya fail `_af` — tinggal isi file
gta_sa.set yang harus kini sama) + keluarga
SettingsBeforeStartingGame/Menu_NewGame/Retry/Switch
(akar 1, overflow heap pasti secara ukuran). Risiko:
(1) simbol `_ag` yang pass masih kena veto dari 11-12
case crash varian lamanya — pensiun batch berikutnya
sesudah pass terbukti, pola batch43/47/48/49; (2) bila
signal-6 bukan heap-overflow/queue-overflow melainkan
pure-virtual/FORTIFY/free aux lain, `_ag` render tetap
crash signal 6 — terlihat jelas di rerun, varian lama
tidak tersentuh; (3) heap widget/screen/stream yang
lebih besar mengubah layout heap kedua sisi sama rata,
tapi pointer lane heap di snapshot dinormalisasi
(ptrClass -1), jadi bukan sumber false-fail baru yang
diketahui; (4) `Menu_RateGame`/`InternalIsPressed`
tetap di luar pool sampai akar library-nya difix slice
library.

## Minta integrator

1. Regen `cases.inc` (+77 `_ag`; net hud_wave15
   2.223 → 2.300 case).
2. Rerun grup `hud_wave15` penuh di perangkat (subset
   77 `_ag` cukup untuk pool ini; penuh untuk regresi).
3. Apply multi-file `--veto`.
