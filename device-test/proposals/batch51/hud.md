# Batch51 HUD — mode-13 `_ah`: tabrakan callback txd + stub CRGBA/BUGFIX

HEAD `004e8bc`, verified 15.345/18.265.
Input: `~/workspace/gtasa-results/2026-12-21-batch50/hud_wave15.jsonl`
(2.300 case = 866 pass / 18 fail / 1.416 crash).

## TERAMATI: hasil `_ag`

- Mode-12 `_ag`: 77 case = **1 pass / 0 fail / 76 crash**
  (44 signal 11 + 32 signal 6).
- Satu-satunya pass: `hud_w15_e331_ag`
  `CMenuManager::CheckCodesForControls(int)` (28 checks, 0 fail).
- Per simbol `_af` → `_ag`: **hanya CheckCodesForControls berubah**
  (fail → pass). 76 simbol lain status + signal persis sama.
- Signal-6 tetap **32**. Fix batch50 (heap widget 0x2400, heap
  screen 0x400, stream queue heap) tidak mengubah satu pun crash;
  yang terbukti membuka hanya seed-25 settings untuk CheckCodes.
- `CMenuManager::CurrentScreen` self sudah disemai 34 sejak mode ≥2
  di `runEntry`; mode-12 hanya menambah `MenuIsAbleToQuit = 1`.

## Diagnosis signal-6 (TERAMATI source+disasm, INFERENSI rantai abort)

1. `seedVariant2`: fake engine di `aux+0x2200`, semua slot
   `fakeGeneric`; `eng+0x30` = `fpRenderStateSet`,
   `eng+0x28` lane render-state lain.
2. `seedVariant8` (mode ≥8) memanggil `CTxdStore::Initialise()`,
   yang memanggil `RwTextureSetFindCallBack(&TxdStoreFindCB)` +
   `RwTextureSetReadCallBack(&TxdStoreLoadCB)`.
3. Disasm orig: setter menulis callback ke
   `RwEngineInstance + textureModule.globalsOffset + 0x30` (find)
   dan `+ 0x28` (read). `globalsOffset` = 0 karena
   `RwEngineOpen`/registrasi module tidak pernah jalan di harness.
   Jadi `eng+0x30` tertimpa alamat `TxdStoreFindCB`.
4. Disasm orig `RwRenderStateSet` (0x27D668): cek `curCamera`,
   lompat ke function pointer `[engine+0x30]`, argumen diteruskan
   (`w0=state`, `x1=value`). `RwRenderStateSet(1, nullptr)` sejak
   mode-8 = `TxdStoreFindCB((char*)1)`.
5. `TxdStoreFindCB`: `GetDatabase("gta_int")` miss (fixture hanya
   `mobile/txd/menu/gta3`) → `nullptr` → `Register(nullptr)` →
   `registered` penuh 4/4 → grow → `free(dataPtr lama)` dengan
   dataPtr = `aux+0x8D00` (bukan heap) → abort bionic signal 6.
   Disasm `TextureDatabaseRuntime::Register` (0x2865D8)
   mengonfirmasi malloc/memmove/free lama.
6. Bukti pola: body render signal 11 mode 0–7 berubah signal 6
   tepat mode-8 `_ac`, tetap 6 mode 9–12; dari 23 pass `_ac`,
   **0** memanggil langsung `CSprite2d::DrawRect`/`RwRenderStateSet`;
   closure depth-3 disasm: 30/32 simbol signal-6 `_ag` mencapai
   `RwRenderStateSet`. Pengecualian: `CRadar::LoadTextures`
   (Delete fake texture aux = free non-heap) dan
   `CTouchInterface::DebugReload` (akar BELUM TERBUKTI).
7. Anomali `RenderArmorBar` pass `_ac`: lane armour
   `aux+0x10B4` tertimpa byte tinggi pointer slot argumen,
   armour terbaca ≤1, early-return, tidak menggambar.

JSONL hanya memberi signal, tanpa backtrace: rantai abort di atas
INFERENSI sangat kuat, bukan TERAMATI langsung di perangkat.

## Diagnosis signal-11 (TERAMATI di build lokal)

- `MenuManager.h`, `MenuSystem.cpp`, `HIDKeyboard.cpp`,
  `HIDJoystick.cpp` mendeklarasikan `~CRGBA()` external.
  Orig tidak punya simbol `_ZN5CRGBAD1Ev` (dtor inlined kosong).
- `gen_stubs.py` membuat stub `.comm _ZN5CRGBAD1Ev,64,16` (data
  BSS). Disasm `libdtrev.so` build lokal: rev
  `CMenuManager::DisplaySlider` memanggil `_ZN5CRGBAD1Ev` di BSS
  (`b` symbol) = execute BSS = signal 11 sisi rev. Ini menjelaskan
  DisplaySlider signal 11 mode 0–7 lalu signal 6 mode ≥8 (sisi
  orig abort lebih dulu lewat tabrakan callback).
- `Radar.cpp` `extern "C"` `RwIm2DRenderPrimitive_BUGFIX`,
  `RwIm2DRenderIndexedPrimitive_BUGFIX`, `RwIm2DGetFarScreenZ` +
  `extern fanIndices[]`: semua stub BSS yang sama; rev
  DrawRadarMask/DrawAreaOnRadar/DrawRadarSection memanggilnya.
  Orig simbolnya C++-mangled (`_Z28...`, `_Z35...`, `_Z19...`).
  `extern void* maVertices` juga salah: plain `maVertices` orig
  array 0x70 byte, rev membaca isi vertex pertama sebagai pointer.
- Nilai `fanIndices` (0x889CA2, .data lokal) dibaca dari target:
  pola fan `0,1,2, 0,2,3, 0,3,4, ...`.

Catatan: disasm lokal memakai lib samptest yang hash-nya bukan
target terkunci; alamat fungsi cocok ledger, byte-identity
BELUM TERBUKTI.

## Fix batch51

Fixture (`test_wave15_hud.cpp`), mode-13 `_ah` untuk 76 simbol
crash `_ag` (`runCase(c, idx, 1, 13)`, indeks/simbol cocok persis
JSONL, terverifikasi script):

- `seedVariant13` sesudah mode-12: isi ulang semua slot fake
  engine `fakeGeneric` + lane malloc/free/realloc/calloc
  (memulihkan `eng+0x28/+0x30` dari timpaan callback txd),
  arahkan ulang `RwEngineInstance` per sisi.
- `registered`/`loaded`: array heap kapasitas 16, entri disalin;
  `Register(nullptr)`/Add tidak lagi `free(aux)`.
- Lane tekstur `RadarBlipSprites[64]` + `circleTex` di-null-kan:
  `LoadTextures` Delete null aman; Draw null mengambil
  `RwRenderStateSet(1, nullptr)`, aman dua sisi.

Source HUD (bug rev terbukti, bukan tambal fixture):

- `~CRGBA() {}` inline di `MenuManager.h`, `MenuSystem.cpp`,
  `HIDKeyboard.cpp`, `HIDJoystick.cpp` (pola Widget.h/Font.h).
- `Radar.cpp`: BUGFIX/GetFarScreenZ asm mangled, definisi
  `fanIndices` dari nilai target, `maVertices` array extern.

Pensiun veto: 12 case non-pass `CheckCodesForControls` dihapus
(base, `_v`, `_v_w`, `_x`–`_af`), pass `_ag` tetap. Case file
2.300 → **2.364** (+76 `_ah`, −12 pensiun). Varian lain utuh.
`Menu_RateGame` + `CHIDJoystick::InternalIsPressed` tetap di luar
pool (akar library/JNI).

## Verifikasi lokal

- Script JSONL × DT_TEST: 76 `_ah` unik, indeks/simbol = 76 crash
  `_ag` persis, mode 13 semua; CheckCodes tersisa hanya `_ag`;
  total 2.364 case, tanpa nama duplikat.
- Syntax-check host g++ + NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC -Wall
  -Wextra -fsyntax-only`: test file + 5 source HUD OK
  (3 warning unused-const lama di test file).
- Object HUD terkompilasi: tidak ada lagi undefined
  `_ZN5CRGBAD1Ev`/BUGFIX plain; BUGFIX mangled undefined
  (bind orig), `fanIndices` defined.
- Tanpa commit/push/perangkat/file bersama; `cases.inc` tidak
  disentuh.

## Potensi + risiko (BELUM TERBUKTI sampai rerun)

- Plafon: 1 klaim pensiun veto + 76 `_ah`. Realistis: subset
  signal-6 (32) yang akarnya tabrakan callback + subset signal-11
  keluarga CRGBA/BUGFIX stub; sisanya dapat jatuh ke akar lanjutan
  (audio/input/font/file, `DebugReload`, ctor MenuManager) yang
  belum terbukti.
- Risiko false-fail: callback texture asli tidak aktif sesudah
  restore engine (kontrak fake engine lama); array db heap +
  lane sprite null dapat mengubah snapshot/mutasi dua sisi.
- Verified tidak naik dari kerja lokal.

## Permintaan integrator

1. Regen `cases.inc` (2.364 case).
2. Rerun grup HUD / subset `_ah` + `_ag` CheckCodes di perangkat.
3. Apply veto pensiun CheckCodes; klaim hanya dari A/B pass.
