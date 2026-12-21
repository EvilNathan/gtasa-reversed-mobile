# Batch54 HUD — mode-16 `_ak`: sink render/audio GOT-patch + seed-28 + fix FillGrid

HEAD `65cd788`, verified 15.452/18.265.
Input: `~/workspace/gtasa-results/2026-12-21-batch53/hud_wave15.jsonl`
(2.412 case = 975 pass / 43 fail / 1.394 crash; 656 simbol,
598 pernah pass, 58 belum pernah pass).

## TERAMATI: hasil `_aj` (mode-15)

- 61 case = **3 pass / 4 fail / 54 crash**.
- 3 pass baru: `Menu_SwitchOffToGame`,
  `MainMenuScreen::OnResume`, `MobileMenu::Exit`.
  Ketiganya crash di 15 case mode rendah, jadi masih
  ter-veto. Pensiun veto: **0** — seed-27, by-address
  statik, dan koreksi mangling berubah bersamaan di
  batch53, akar per simbol belum terbukti terpisah.
- Fail `_aj`: `Menu_RateGame`,
  `OS_ApplicationPreinit`,
  `CHIDJoystick::InternalIsPressed` (jni-log) dan
  `FillGridWithCarColours` (diff @6657 orig=01
  rev=7f, sama persis `_ai`).
- Tidak ada regresi pass mode rendah: case bersama
  batch52→53 hanya berubah 9 crash→fail
  (`OS_ApplicationPreinit`, fix SetJNEEnvFunc bekerja),
  pass tetap 972 di case lama + 3 `_aj` = 975.

## Diagnosis

1. **JNI fail = definisi library, bukan HUD
   (TERAMATI source).** Rev `Menu_RateGame` memanggil
   `OS_ServiceRateApp` dan rev
   `OS_ApplicationPreinit`/`InternalIsPressed`
   memanggil `OS_GetDeviceInfo(1)`; definisi rev
   keduanya di `source/library/os_android/`
   (L40/L41) yang tidak menghasilkan log JNI yang
   sama dengan orig. Triase slice library; tidak
   disentuh di sini.
2. **FillGrid: INFERENSI batch53 tidak terbukti +
   bug rev nyata (TERAMATI disasm lib lokal
   `ab39a4ce…`, bukan target terkunci).**
   By-address tabel warna mode-15 tidak mengubah
   hasil (orig tetap 01, rev 7f), jadi "tabel orig
   tidak ter-seed" BELUM TERBUKTI; simulasi pola
   seed-14 pada algoritma orig maupun rev sama-sama
   menghasilkan CarColsNum[1]=127, jadi tabel efektif
   orig di perangkat bukan pola itu (mekanisme
   pastinya BELUM TERBUKTI). Disasm ulang
   0x5215A0–0x521654 menemukan beda nyata rev:
   gerbang luar scan hanya memeriksa kanal r/g
   (`b.ge` skip), dan rantai `ccmp`/`csinc` membuat
   `used++` juga bila `other.b-15 >= col.b`; rev lama
   tidak mengubah `used` pada kasus itu. Selain itu
   accept-overflow orig menyet `colour =
   int8(colour+1)` (negatif, indeks tabel berikutnya
   `colour & 0xFF >= 128`), rev lama me-reset ke 0.
   Fix di `source/game/HUD/MenuSystem.cpp`.
3. **54 crash: closure GOT (TERAMATI decoder
   adrp/ldr + relokasi, lib lokal).** Global langsung
   badan crash hampir semua sudah di kGlobs; sisa
   vtable/func-ptr plus
   `WaitingForScreenRecordingResponse` (statik
   SettingSelection::HandleInput) dan
   `m_pszWidgetPositionNames`. Callee langsung
   teratas: `CRGBA` ctor 17, `CText::Get` 9,
   `CHID::Implements` 9, `CSprite2d::DrawRect` 7,
   `CFont::SetScale` 7,
   `CAudioEngine::ReportFrontendAudioEvent` 7,
   `CFont::PrintString` 6, `RwRenderStateSet` 6,
   `DefinedState2d` 4; depth-1 `RwRenderStateSet`
   18, `RwTextureDestroy` 11,
   `RwIm2DRenderPrimitive_BUGFIX` 10,
   `CSprite2d::DrawRect` 11. Keluarga sink
   render/audio yang butuh state GL/engine/bank
   hidup yang fixture tidak punya; rantai pastinya
   per simbol BELUM TERBUKTI (JSONL tanpa backtrace).
   Global depth-1 belum di-reset mode 0..15:
   `AmazonDownloadFilenames` (6 badan),
   `ms_pTxdPool`, `bGangWarsActive`,
   `bShowUpdateStats`, `CDraw::ms_fFOV/ms_fAspectRatio`,
   `IsJapanese`, `NumberOfIntroTextLinesThisFrame`,
   timer `CHud`, `usingSexCheat`, `bDisplayHud`.

## Fix batch54

- `device-test/native/tests/test_wave15_hud.cpp`:
  - Mode-16 `_ak`: **58 case** `runCase(c, idx, 1, 16)`
    = semua simbol belum pernah pass.
  - Seed 28 kGlobs (mode≥16, seed-only, 15 entri di
    (3)); total kGlobs 234 entri = 0x15EF8 ≤ 0x16000.
  - `WaitingForScreenRecordingResponse` orig
    by-address 0x8BE8F0 dari anchor `TheCamera`
    (mode≥16 saja; statik rev tidak di dynsym
    libdtrev, jadi salinan rev BELUM TERBUKTI
    ter-seed — preseden statik `_ZL`).
  - `seedVariant16`: nilai init .data
    (`bShowUpdateStats=1`, FOV 70, aspect 16/9,
    `bDisplayHud=1`); tabel warna entry-0 saja
    (simulasi rev [0,1,1,…], cocok slot-1 orig
    teramati); `m_pszWidgetPositionNames` 138
    pointer ke string aux; `AmazonDownloadFilenames`
    12 entri nama/ukuran .data rev; objek
    `ms_pTxdPool` nol; lane ped pemain
    (`Players[0].pPed` heap, weapon type 22
    clip 12/total 60, intelligence +0x538,
    playerData +0x540 energi 100); stack
    `gMobileMenu` 2 heap screen untuk semua badan;
    lane tekstur `FrontEndMenuManager` +0xD0.
  - `installMode16`: GOT-patch sink render/audio di
    kedua DSO (nama rev berawalan `rev_` di libdtrev,
    TERAMATI relokasi) dengan fake pencatat argumen
    ke jniLog yang dibandingkan: `RwRenderStateSet`,
    `CSprite2d::DrawRect` (2 overload) +
    `DrawRectXLU`, `CFont::PrintString`,
    `CAudioEngine::ReportFrontendAudioEvent`,
    `DefinedState2d`, `DoRWStuffStartOfFrame/EndOfFrame`,
    `RwIm2DRenderPrimitive_BUGFIX`,
    `RwTextureDestroy`, `RwCameraEndUpdate`,
    `RsCameraShowRaster`. Float dikuantisasi ×1000,
    lane pointer hanya null/non-null. Ini kontrak
    sink ciptaan seperti fake JNI (mode-6) dan fake
    cloud (mode-8): ekuivalensi urutan + argumen
    panggilan sink, **bukan** bukti GL/audio nyata.
  - Case file 2.412 → **2.470** (+58, pensiun 0).
- `source/game/HUD/MenuSystem.cpp`:
  `FillGridWithCarColours` gerbang kanal-b +
  colour overflow literal sesuai disasm (2).

## Verifikasi lokal

- Script JSONL × DT_TEST: 58 `_ak` unik, pool = 58
  simbol belum pernah pass persis, indeks kEntries
  cocok, mode 16 semua; total 2.470 case tanpa nama
  duplikat; kGlobs 0x15EF8 ≤ 0x16000.
- Syntax-check host g++ + NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17
  -fPIC -Wall -Wextra -Idevice-test/native
  -fsyntax-only`: exit 0 keduanya (3 warning
  unused-const lama); `MenuSystem.cpp` NDK
  syntax-only exit 0.
- Tanpa commit/push/perangkat/file bersama;
  `cases.inc` tidak disentuh. File kotor lain di
  tree milik worker slice lain, tidak disentuh.

## Potensi + risiko (BELUM TERBUKTI sampai rerun)

- Plafon: 58 `_ak`. Keluarga render/menu/loading/
  radar paling terbantu sink fake; badan yang crash
  di logika sendiri (CreateAll, LoadFromFile,
  StreamRadarSections, Save/ConfirmSave) dapat
  tetap crash di akar berikutnya. 3 fail jni-log
  kemungkinan tetap fail sampai slice library fix.
  FillGrid: pass hanya bila tabel efektif orig
  memang entry-0-saja; bila tidak, diff berpindah
  slot (tetap fail, bukan regresi).
- Risiko: GOT-patch sink mengubah semantik case
  mode-16 saja (mode rendah tidak disentuh, jadi
  tidak ada risiko regresi pass lama); jniLog
  16 KB/sisi/iter dapat terpotong pada badan render
  yang sangat cerewet (guard berhenti mencatat,
  dapat menyamarkan/menimbulkan diff). Heap ped/
  screen/pool bocor per iterasi (fork-per-case).
  Klaim pass `_ak` adalah ekuivalensi modulo sink
  fake — integrator yang menilai bobotnya untuk
  verified, sama seperti preseden fake JNI/cloud.
- Verified tidak naik dari kerja lokal.

## Permintaan integrator

1. Regen `cases.inc` (2.470 case).
2. Rerun grup HUD / subset `_ak` di perangkat.
3. Klaim hanya dari A/B pass; triase
   `Menu_RateGame` + `OS_ApplicationPreinit` +
   `InternalIsPressed` ke slice library/JNI;
   3 pass `_aj` masih ter-veto case mode rendah.
