# Batch53 HUD — mode-15 `_aj`: koreksi mangling kGlobs + by-address orig + SetJNEEnvFunc

HEAD `5dafaf5`, verified 15.433/18.265.
Input: `~/workspace/gtasa-results/2026-12-21-batch52/hud_wave15.jsonl`
(2.351 case = 972 pass / 30 fail / 1.349 crash; 656 simbol,
595 pernah pass, 61 belum pernah pass).

## TERAMATI: hasil `_ai` (mode-14)

- 78 case = **16 pass / 3 fail / 59 crash, semua signal 11**.
- 16 pass = 16 dari 18 regresi batch51 pulih, dan pulihnya
  juga di mode rendah (mis. `Menu_Resume` pass
  `hud_w15_2_4`): akar di fix library batch52, bukan
  seed-26. Tersisa `Menu_LoadSettings` +
  `CMenuManager::LoadSettings` crash `_ai` tapi pass mode
  rendah — di luar pool mode-15 (sudah pernah pass).
- Pensiun veto: **0**. 16 pass `_ai` sudah `verified` di
  ledger; `CHIDKeyboardPC` C1/C2 crash base/`_v` tapi pass
  `_v_w` + `_ai` tidak memveto (pola batch50).
- Fail `_ai`: `Menu_RateGame` + `CHIDJoystick::
  InternalIsPressed` (jni-log, akar library/JNI, sama
  seperti batch52) dan `FillGridWithCarColours` (bawah).
- Crash `_ai` 59 + 3 fail + `DrawAmmo` (belum pernah pass,
  di luar pool `_ai`) = **61 simbol belum pernah pass**.

## Diagnosis akar mode-15

1. **Mangling kGlobs salah (TERAMATI audit dynsym lib
   lokal `ab39a4ce…`, bukan target terkunci).** 8 entri
   tidak pernah ter-seed sisi mana pun karena nama tidak
   ada di dynsym orig maupun rev: `RadarBlipSprites`
   `17`→`16`, `CStats::StatTypesFloat` `15`→`14`,
   `StatTypesInt` `13`→`12`, dan
   `MenuCounts`/`DailyUse`/`TimeInBackground`/
   `firstStartTime`/`currentDayindex` nama plain di orig
   (fixture memakai mangling `_Z…`). Seeding yang
   dimaksud sejak seed 15/18/25 tidak pernah sampai.
2. **Statik `_ZL` orig tidak di dynsym (TERAMATI):**
   `fontBuffer`, `pFontBufferPosn`, `nSpriteBufferIndex`,
   `currentDownloadFile`, `fLastAnalogTime`,
   `bInputDialogActive` hanya simbol lokal orig; seeding
   orig by-name BELUM TERBUKTI sampai (fallback fixture:
   `po = pr`, hanya salinan rev yang di-reset). Mode-15:
   resolusi orig by-address dari anchor `TheCamera`
   `0xBBA8D0` (preseden `s_event_globalThiz` wave32;
   alamat lib lokal, byte-identity target terkunci
   BELUM TERBUKTI).
3. **FillGrid (TERAMATI + INFERENSI):** fail `_ai` diff
   @0x1A01 = `CarColsNum[1]` menu slot 1, orig=01
   rev=7f. Algoritma rev cocok disasm orig
   (`csinc used` di 0x5215F8: `used=0` bila dekat,
   `used++` bila tidak, scan termasuk slot kosong), dan
   simulasi tabel seed-26 menghasilkan persis 127
   seperti rev. Jadi tabel warna orig tidak ter-seed
   (INFERENSI resolusi simbol orig; mekanisme pastinya
   BELUM TERBUKTI). Mode-15: tabel orig by-address
   `0xB8D818` seperti (2). Bukan bug source HUD.
4. **`OS_ApplicationPreinit` stub (TERAMATI disasm
   libdtrev build):** rev memanggil stub BSS
   `_Z13SetJNEEnvFuncPFPvS_E` karena deklarasi HUD
   `void* (*)(void*)`, sedangkan import orig
   `_Z13SetJNEEnvFuncPFPvvE` = `void* (*)(void)`.
   Execute BSS = signal 11 sisi rev. Fix deklarasi di
   `source/game/HUD/CloudSavesFree.h/.cpp`.
5. Closure GOT badan crash `_ai` (decoder AArch64
   adrp/ldr + PLT, lib lokal): ref global langsung yang
   belum di-reset tinggal statik `Menu_SwitchOffToGame`
   (`oldDisablePlayerControls`, `bInitWidgets`) dan gate
   radar `bPlayerIsOffTheMap`/`HideAllFrontEndMapBlips`
   di depth-1. Callee depth-1 teratas crash/pass `_ai`:
   `CRGBA` ctor 16/0, `CText::Get` 9/1, `CHID::Implements`
   9/0, `CSprite2d::DrawRect` 7/0,
   `CAudioEngine::ReportFrontendAudioEvent` 7/0,
   `CHID::IsReleased` 6/0, `NeedsAmazonDownload` 6/0,
   `RwRenderStateSet` 6/0 — keluarga render/font/audio/
   HID yang sama seperti batch52; rantai pastinya per
   simbol BELUM TERBUKTI (JSONL tanpa backtrace).

## Fix batch53

- `device-test/native/tests/test_wave15_hud.cpp`:
  - Mode-15 `_aj`: **61 case** `runCase(c, idx, 1, 15)` =
    semua simbol belum pernah pass (indeks/simbol cocok
    JSONL + kEntries, terverifikasi script).
  - Seed 27 kGlobs (mode≥15, seed-only, 5 entri di (5));
    total kGlobs 219 entri = 0x15E80 ≤ 0x16000.
  - `seedVariant15`: `bInitWidgets=1` (jalur
    SwitchOffToGame sudah-init; jalur init = CreateAll,
    sendiri badan crash).
  - Koreksi mangling 8 entri kGlobs di (1) + pemanggil
    `globPtr`-nya. **Berlaku semua mode yang memakai seed
    15/18/25**, bukan hanya mode-15: seeding yang memang
    dimaksud kini benar-benar sampai.
  - By-address orig mode≥15 untuk 9 global di (2)+(3)
    (gate mode agar blast radius terbatas).
  - Case file 2.351 → **2.412** (+61, pensiun 0).
- `source/game/HUD/CloudSavesFree.h/.cpp`: deklarasi
  `SetJNEEnvFunc(void* (*)())` + cast pemanggil.

## Verifikasi lokal

- Script JSONL × DT_TEST: 61 `_aj` unik, pool = 61 simbol
  belum pernah pass persis, indeks kEntries cocok, mode
  15 semua; total 2.412 case tanpa nama duplikat; kGlobs
  0x15E80 ≤ 0x16000.
- Syntax-check host g++ + NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Idevice-test/native -fsyntax-only`:
  exit 0 keduanya (3 warning unused-const lama);
  `CloudSavesFree.cpp` NDK syntax-only exit 0.
- Tanpa commit/push/perangkat/file bersama; `cases.inc`
  tidak disentuh. File kotor lain di tree milik worker
  slice lain, tidak disentuh.

## Potensi + risiko (BELUM TERBUKTI sampai rerun)

- Plafon: 61 `_aj`. Paling terbukti: `OS_ApplicationPreinit`
  (stub BSS pasti) + FillGrid (bila INFERENSI tabel orig
  benar). Keluarga render/font/audio/HID dapat jatuh ke
  akar lanjutan yang belum terbukti; `Menu_RateGame` +
  `InternalIsPressed` kemungkinan tetap fail sampai slice
  library/JNI fix.
- Risiko regresi: koreksi mangling mengubah seeding mode
  2/5/12+ untuk semua case HUD (radar blip sprites, stats
  arrays, telemetry arrays kini di-zero orig+rev);
  by-address orig bergantung alamat lib lokal = target
  terkunci (BELUM TERBUKTI) dan anchor `TheCamera`
  ter-resolve benar. Veto melindungi simbol verified,
  tapi pass case bisa turun.
- Verified tidak naik dari kerja lokal.

## Permintaan integrator

1. Regen `cases.inc` (2.412 case).
2. Rerun grup HUD / subset `_aj` di perangkat; perhatikan
   regresi pass mode rendah akibat koreksi mangling.
3. Klaim hanya dari A/B pass; triase `Menu_RateGame` +
   `InternalIsPressed` ke slice library/JNI.
