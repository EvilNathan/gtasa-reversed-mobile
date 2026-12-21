# Batch49 HUD — mode-11 `_af` + pensiun veto CHud::Shutdown

HEAD ae536c4, verified 15.230/18.265. Input:
`~/workspace/gtasa-results/2026-12-21-batch48/hud_wave15.jsonl`
(2.156 case = 865 pass / 17 fail / 1.274 crash; 656 simbol,
80 belum pernah pass). Mode-10 `_ae` hanya 1/78 pass
(`CHud::Shutdown` — akar slot txd "hud" batch48 terbukti);
77 crash `_ae` = 45 signal 11 + 32 signal 6. Edit hanya
slice HUD: `device-test/native/tests/test_wave15_hud.cpp` +
catatan ini. Tidak commit/push, tidak run perangkat
(ADB offline, host saja), tidak file bersama. Verified
tidak diklaim naik — kenaikan hanya rerun A/B perangkat
koordinator; `cases.inc` wajib regen integrator.

## Cluster crash terbesar (TERAMATI JSONL)

Keluarga `_ae` crash: CMenuManager 17, CLoadingScreen 7,
CRadar 6 (+CHud::DrawRadar), CMenuSystem 5,
CWidgetPlayerInfo 4, CTouchInterface/MobileMenu/
SaveScreen 3+3+3, sisanya screen/Menu_* 1–2. Cluster
frontend/menu render (CMenuManager + CMenuSystem +
MobileMenu + screen + Menu_*) ≈45/77. Signal-6 = 32,
semuanya badan render (Draw*/Render*/LoadTextures/
PrepareToRender/DebugReload/RetryMissionWrapped) dan
muncul pertama kali di mode-8 `_ac` (31; sebelumnya semua
signal 11) — badan render jalan lebih jauh sesudah
seeding mode-8 lalu abort, bukan segfault null biasa.

## Akar batch49 (TERAMATI source; akar abort INFERENSI)

1. **Semaphore render-queue null.** Fixture queue
   mode-5 `multiThread=1` supaya commit tidak Process,
   tapi `RenderQueue::Flush()` multiThread =
   `OS_SemaphoreWait(GraphicsFlushSemaphore)` dan
   `Finish()` menunggu `GraphicsFinishSemaphore`
   (RenderQueue.cpp:370-386); commit memanggil Flush
   saat `mainPointer+0x400 > queueEnd` (pola QueueCommit
   ES2Shader.cpp). Kedua global tidak pernah disemai
   (null sejak load; Initialize tidak pernah dipanggil
   harness) → `sem_wait(nullptr)` abort di bionic.
   INFERENSI kuat untuk signal-6 render-heavy, tapi
   BELUM TERBUKTI per simbol: host-only tanpa ADB,
   abort yang sama bisa dari heap-delete pointer aux
   atau pure-virtual; ketiganya tidak bisa dibedakan
   dari JSONL (hanya `signal 6`).
2. **Statik CSprite tidak di-reset:**
   `nSpriteBufferIndex` (`_ZL18nSpriteBufferIndex`),
   `m_f2DNearScreenZ/m_f2DFarScreenZ/
   m_fRecipNearClipPlane/m_bFlushSpriteBufferSwitchZTest`
   (Sprite.h:62-69). `CSprite::InitSpriteBuffer` (dipanggil
   CFont::InitPerFrame di seedVariant7) hanya mengisi
   near/far dari slot engine fabrikasi; counter buffered
   sprite sisa iterasi/sisi sebelumnya tidak deterministik.
3. **Buffer font/string bersama tidak di-reset:**
   `fontBuffer[0x400]`/`pFontBufferPosn` (Font.cpp:113-117),
   `gString[0x160]`, `gGxtString[1100]`, `gGxtString2[1100]`
   (InitOverlay), `CStats::LastMissionPassedName[8]`
   (dibaca SaveStatsToFile). Sisa case sebelumnya bocor
   antar sisi.
4. **ControlsManager tidak pernah di-zero** (0x4FE4,
   ControllerConfig.h:451): CheckCodesForControls/
   DrawControllerBound membaca binding sisa.
5. **Self CMenuManager:** `pControlEdit` (+0xC8) null →
   CheckCodesForControls code=0 deref `*pControlEdit`
   (MenuManager.cpp:3193); `m_PrefsRadioStation` (+0x35)
   =0 dan `DefaultsFadeCounter` (+0x1B28) =0 di luar
   nilai init ctor (radio 1..13, fade 300).

Akar spesifik sisa (screen HandleInput/Render,
OS_ApplicationPreinit, Save/ConfirmSave serialisasi,
CTouchInterface CreateAll/LoadFromFile, Menu_Switch*)
BELUM TERBUKTI per simbol — mode-11 batas atas
jangkauan fixture, bukan bukti semua terbuka.

## Fix mode-11 (`_af`, 77 case) + pensiun veto

- 77 case `hud_w15_e<idx>_af` = `runCase(c, idx, 1, 11)`
  untuk 77 simbol crash `_ae` (indeks cocok kEntries,
  cek script 0 mismatch).
- `kGlobs` seed 24 (seed-only, mode≥11): 14 statik akar
  1–4 di atas (ControlsManager klaim jendela 8 byte,
  memset penuh 0x4FE4 di seedVariant11, pola
  AESoundManager). Total kGlobs 184 entri ≈0x14708 byte
  ≤ buffer 0x16000 (cek script).
- `seedVariant11`: semaphore POSIX bernilai 100000 di
  aux+0x17800/0x17840 (tabel entri mode-10 berakhir
  ~0x172DC) dipasang ke kedua global — Flush/Finish
  tidak menunggu thread grafis yang tidak ada (kontrak
  karangan, pola fake cloud/JNI); CSprite near/far/recip
  0.5/1000/2; `pFontBufferPosn=fontBuffer`; mirror
  FrontEndMenuManager pControlEdit→lane aux+0x17880
  (key 0), radio=1, fade=300.
- `installMode11`: GOT-patch `sem_wait` kedua DSO —
  null = no-op tercatat di JNI log, semaphore asli
  diteruskan ke sem_wait asli (dlsym RTLD_NEXT).
- Self seeding mode-11 CMenuManager: pControlEdit,
  m_PrefsRadioStation=1, DefaultsFadeCounter=300.
- Pensiun veto: 10 case crash `CHud::Shutdown`
  (base/_v/_w/_x/_y/_z/_aa/_ab/_ac/_ad) dihapus, klaim
  pass `_ae` tetap — pola batch43/47/48. Case file
  2.156 → 2.223 (-10 +77).

## Verifikasi lokal

- Parse jsonl × DT_TEST × kEntries: 77 `_af` unik,
  indeks/simbol cocok; 0 nama case duplikat; total
  hud_wave15 2.223 case; sisa case Shutdown hanya
  `hud_w15_e325_ae`.
- `kGlobs` 184 entri, ≈0x14708 ≤ 0x16000 (cek script).
- Compile-check NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Idevice-test/native -fsyntax-only
  test_wave15_hud.cpp` exit 0 (3 warning lama
  kPrefsLanguage/kReloadGxt/kOffFirstNum); host g++
  syntax-only juga exit 0. PATH jdk17 dipakai.
- Tidak commit/push/run perangkat. File worker lain di
  tree (test_wave13/14/15_rw, library, vehicle, renderer)
  bukan slice ini.

## Potensi klaim naik + risiko veto

Maksimum **1 simbol** dari pensiun (CHud::Shutdown,
klaim pass `_ae` sudah terbukti batch48) + maksimum
**77 simbol** `_af` pass pertama kali. Subset paling
terbukti: CheckCodesForControls (akar 5, deref null
pasti di iterasi code=0) + keluarga render signal-6
bila akar 1 benar. Risiko: (1) simbol `_af` yang pass
masih kena veto dari 10-11 case crash varian lamanya —
pensiun batch berikutnya sesudah pass terbukti, pola
yang sama; (2) bila abort signal-6 bukan sem_wait null
melainkan heap-delete aux/pure-virtual, `_af` render
tetap crash signal 6 dan akar 1 gugur — terlihat jelas
di rerun, varian lama tidak tersentuh; (3) GOT-patch
sem_wait menyentuh semua jalur tunggu semaphore mode-11
(audio thread dsb.) — kesetaraan terhadap kontrak
karangan, bukan bukti perilaku lib asli; (4) statik
TU-local lain (msSlots, MenuIsAbleToQuit,
DisplayWarningScreen*, RedefiningControls) tetap tidak
deterministik untuk sebagian keluarga menu/save.

## Minta integrator

1. Regen `cases.inc` (-10 pensiun, +77 `_af`; net
   hud_wave15 2.156 → 2.223 case).
2. Rerun grup `hud_wave15` penuh di perangkat (subset
   `hud_w15_e325_ae` + 77 `_af` cukup untuk pool ini;
   penuh untuk regresi).
3. Apply multi-file `--veto`.
