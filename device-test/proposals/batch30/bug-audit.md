# Batch30 host — audit bug terarah (sudut baru)

HEAD `fb6169a`, verified 12.710/18.265, ADB offline. Host saja:
tidak ada perubahan source, commit, atau ADB. Laporan ini saja.

## Yang sengaja TIDAK diulang (sudah diaudit batch10–29)

Label asm (2 putaran, batch10), warning GCC `-Wall/-Wextra` dan
turunannya (array-bounds, maybe-uninit, strict-aliasing, stringop,
format-overflow, unused, batch10–23), ASan/UBSan penuh
(batch22/25–28), vtable/extern kelas E/F, png noreturn, stub
consistency, array-dtor. Audit ini memakai sudut yang belum
tersentuh daftar itu:

1. Warning khusus Clang (NDK 26.2 clang 17.0.2) atas 1.323
   `source/**/*.cpp`, `-fsyntax-only -std=gnu++17 -Isource`:
   `-Woverloaded-virtual -Wnon-virtual-dtor
   -Wdelete-non-virtual-dtor -Wtautological-compare
   -Wlogical-op-parentheses -Wbitwise-op-parentheses
   -Wshift-op-parentheses -Wcomma -Wunsequenced
   -Winconsistent-missing-override -Wmismatched-tags
   -Wreturn-stack-address -Wvla -Wformat-nonliteral -Wself-assign
   -Wself-move -Warray-bounds-pointer-arithmetic -Wshadow-field
   -Wimplicit-int-conversion -Wshorten-64-to-32`.
2. Simbol terdefinisi ganda di `build-host/libgtarev.a`
   (`nm -g --defined-only`, 21.244 definisi) — relevan karena
   host test (`CMakeLists.txt:1362`) dan libdtrev
   (`device-test/build_apk.sh:94-96`, `--whole-archive` +
   `--allow-multiple-definition`) sama-sama menoleransi duplikat:
   definisi pertama menurut urutan arsip yang menang, diam-diam.
3. Pola manual: truncation pointer→32-bit, signedness `char`
   (arm64 unsigned vs host signed), `sizeof` pada
   memcpy/memset, precedence `&`/`|` vs `==`, TODO/FIXME.

Catatan arsip: `build-host/libgtarev.a` dibangun 2026-12-19
00:26 UTC; dua commit sesudahnya (`4d66f88`, `fb6169a`) tidak
menyentuh `source/` (TERAMATI `git show --stat`), jadi isi
arsip identik source HEAD. Urutan anggota arsip host TERAMATI
(`ar t`); urutan arsip build-android sama-sama mengikuti urutan
`CMakeLists.txt` (INFERENSI, tidak dibangun ulang di audit ini).

## Temuan utama: 56 simbol terdefinisi ganda, 4 divergen nyata

TERAMATI: 56 simbol strong (T/D/B) punya ≥2 definisi di
libgtarev.a. Sebagian besar redundansi jinak (BSS nol ukuran
sama, inisialisasi sama), tetapi empat di bawah ini divergen
secara semantik/ukuran. Ini kelas bug yang tidak tertangkap
warning/ASan: kedua salinan lolos compile dan test, yang jalan
ditentukan urutan arsip.

### 1. `IsVecIn2dAngledArea` — badan yang ter-verified bukan badan yang dikreditkan ledger

- `source/game/Core/ScriptFree.cpp:88`, `t1 = fmaf(vx, dx, vy*dy)`
  (baris 113), `t2 = fmaf(vx, ex, vy*ey)` (baris 130).
- `source/game/Core/Script12Free.cpp:2962`,
  `t1 = fmaf(vy, dy, vx*dx)` (baris 2988),
  `t2 = fmaf(vy, ey, vx*ex)` (baris 3001).
- Ukuran objek host 724 vs 713 byte (TERAMATI `nm -S`).
  Matematis sama, rounding bit-terakhir beda: produk yang
  masuk FMA (eksak) bertukar tempat.
- Ledger (`0x409DD8`, verified, A/B lulus 2026-12-18)
  mengkreditkan `Script12Free.cpp`, tetapi `ScriptFree.cpp.o`
  urutan arsip 43 mendahului `Script12Free.cpp.o` urutan 108,
  jadi badan yang benar-benar ter-link ke libdtrev dan
  ter-A/B adalah salinan ScriptFree (TERAMATI urutan arsip
  host + flag link; INFERENSI urutan yang sama di
  build-android).
- Risiko konkret: dedupe naif yang menghapus salinan
  ScriptFree (karena ledger bilang Script12Free) mengubah
  perilaku bit-eksak fungsi verified tanpa ada yang sadar;
  sebaliknya menghapus salinan Script12Free mempertahankan
  perilaku teruji tetapi membatalkan atribusi ledger.
  Salah satu dari dua ejaan FMA cocok instruksi fmadd asli,
  yang lain tidak — audit ini tidak membaca disasm untuk
  menentukan mana (di luar metode; perlu cek `0x409DD8`).
  Rekomendasi: putuskan dari disasm, hapus salinan lain,
  samakan atribusi ledger; bila yang dipertahankan
  Script12Free, case A/B-nya wajib jalan ulang.

### 2. `StorageRootBuffer` — ukuran definisi beda 512 vs 1024

- `source/library/nv_libs/L30NvMisc.cpp:10`:
  `char StorageRootBuffer[512];` (header
  `L30NvMisc.h:125` mencatat "symtab size 512").
- `source/library/os_android/L39AndFileThread.cpp:18`:
  `char StorageRootBuffer[1024] = {}; // size BELUM TERBUKTI`.
- Di libdtrev yang menang definisi 512 (L30 urutan arsip 1280
  < L39 urutan 1291, TERAMATI). Penulis satu-satunya yang
  ditemukan `L30NvMisc.cpp:175` membatasi 512, pembaca L39
  hanya `strlen`/`sprintf` dari buffer — jadi tidak ada
  overflow terbukti saat ini. Tetapi ini ODR violation
  ukuran: host test `test_lib_l39_os_android` mengompilasi
  L39 sendirian (`CMakeLists.txt:5276`) sehingga di sana
  buffer-nya 1024, beda dari APK; dan penataan ulang
  CMakeLists bisa membalik ukuran efektif diam-diam.
  Rekomendasi: jadikan L39 `extern` saja (512 sesuai symtab).

### 3. `GetTextureCorners` — signed-overflow UB vs wrap unsigned

- `source/game/Core/MiscFree4.cpp:54`: aritmetika `uint32`
  wrap lalu cast ke `int32`→float.
- `source/game/HUD/Radar.cpp:1906`: `x * 500 - 3000` dalam
  `int32` — overflow signed (UB) untuk |x| besar; hasil sama
  untuk rentang tile radar nyata.
- Ledger (`0x5284CC`, verified) mengkreditkan MiscFree4 dan
  MiscFree4 memang yang menang link (urutan 11 < 1216) —
  konsisten, tidak ada risiko atribusi seperti temuan 1.
  Salinan Radar tetap jebakan: host test yang menarik
  Radar.cpp.o tanpa MiscFree4.cpp.o menjalankan badan UB.
  Rekomendasi: hapus salinan Radar, deklarasikan extern.

### 4. `MI_ESCALATORSTEP` — komentar pengecualian bertentangan dengan definisi overlay

- `source/game/Core/InitOverlay.cpp:251-253` menyatakan
  MI_ESCALATORSTEP{,8} dikecualikan karena "sudah terdefinisi
  di Escalator.cpp", tetapi `InitOverlay.cpp:744` tetap
  mendefinisikan `revstor_62_MI_ESCALATORSTEP[2]
  asm("MI_ESCALATORSTEP") = {255,255}`.
- `source/game/Buildings/Escalator.cpp:54`:
  `uint16 MI_ESCALATORSTEP asm("MI_ESCALATORSTEP") = 0xFFFF;`
- Nilai awal sama (0xFFFF), jadi jinak hari ini; yang menang
  link salinan overlay (urutan 148 < 360). MI_ESCALATORSTEP8
  tidak ikut terduplikasi (hanya Escalator) — asimetri ini
  menguatkan dugaan generator overlay melewatkan satu nama
  dari daftar kecualian (INFERENSI). Rekomendasi: keluarkan
  revstor_62 dari overlay atau perbaiki komentarnya.

### Duplikat lain (56 total) — terklasifikasi jinak, tetap utang dedupe

TERAMATI dari `nm -S` + baca source kedua sisi:

- Fungsi identik persis (diff badan ternormalisasi kosong):
  `CorrectAspect` (ScriptFree.cpp:54 = Script10Free.cpp:719),
  `IsVecIn3dAngledArea` (ScriptFree.cpp:142 =
  Script12Free.cpp:3012), `GetOSWPerformanceTime`
  (TimerFree.cpp:25 = Timer.cpp:84). Catatan atribusi:
  ledger mengkreditkan CorrectAspect ke Script10Free dan
  IsVecIn3d ke Script12Free, padahal salinan ScriptFree yang
  menang link — tidak berdampak karena badannya identik,
  tetapi atribusi ledger secara teknis salah alamat.
- `LoadMissionScript` (ScriptFree.cpp:161 vs
  Script6Free.cpp:461): beda ejaan saja — `ext_*` asm-alias
  (Script6Free.cpp:266-273) vs statik `CTheScripts::`/`CGame::`;
  `ext_numExclusiveMissionScripts` int16 vs deklarasi uint16
  di `TheScripts.h:202` dengan cast int16 di ScriptFree —
  ekuivalen. Ledger: reversed, mengkreditkan Script6Free;
  yang menang link ScriptFree. Saat A/B nanti jalan, yang
  teruji salinan ScriptFree.
- `gHCM`/`gIdleCam`: definisi typed ber-ctor
  (`HeliCamSettings.cpp:11` `CHeliCamSettings gHCM`,
  ctor `SetDefault()` di `HeliCamSettings.h:79`;
  `IdleCam.cpp:84` `CIdleCam gIdleCam`, ctor `Init()`)
  vs array byte nol (`Cam.cpp:108-110` `uint8 gIdleCam[0xA8]`,
  `uint8 gHCM[0x9C]`). Yang menang link definisi typed
  (urutan 387 dan 1086 < Cam 1230) dan ctor-nya jalan —
  perilaku benar, dan komentar di HeliCamSettings.cpp:9-10
  sudah mengakui dedupe tertunda. Pola weak yang benar sudah
  ada contohnya di Cam.cpp:112-113 (`gCrossHair`).
- Overlay revstor vs typed, BSS nol ukuran sama:
  `renderQueue` (InitOverlay.cpp:6749 vs RenderQueue.cpp:158),
  `gpShadowCarTex` (InitOverlay.cpp:6669 vs Shadows.cpp:44),
  `_ZN11CAutomobile16m_sAllTaxiLightsE` (InitOverlay.cpp:996
  vs Automobile.cpp:954), `CSpecialFX::bSnapShotActive`
  (SpecialFX.cpp:204 `bool` vs Timer.cpp:34 `uint8`, init
  sama-sama 0).
- Library os_android/war_media/nv_libs (35 simbol): pasangan
  L39/L40/L41/L42/L43/L46 + L01/L30 — `s_*` function pointer,
  `billingMutex`/`fileMutex`/`gameServiceMutex`,
  `ANDThreadStorageKey`, `ANDThread_Initted`,
  `accelerometerValues`, `base_time`, `items`, `numItems`,
  `pointers` (480 B), `priceBuffer`, `lastGamepadAxis`,
  `staticBuildinfo` (768 B), `staticDeviceID`,
  `s_event_globalThiz`, `windowSize` (init sama {1024,600},
  terdokumentasi L40AndMainService.cpp:14). Semua BSS nol
  atau init identik, ukuran sama (TERAMATI `nm -S`).
  `s_GetDeviceType` terdefinisi tiga kali (L40+L41+L46).
- Weak vs strong beda ukuran (5): `_ZN10SaveScreenD0Ev`
  (weak SaveScreen.cpp.o 37 B vs strong SaveScreenDtor.cpp.o
  22 B, pola terdokumentasi SaveScreenDtor.cpp:1-12) dan 4
  `_JNIEnv::Call*Method` (weak L40 177 B vs strong
  JniEnvFree 180 B). Strong menang deterministik — bukan bug.

## Hasil negatif (bersih, jangan diaudit ulang tanpa alasan baru)

- Clang: 0 `-Woverloaded-virtual`, 0 tautological-compare,
  0 parentheses (logical/bitwise/shift), 0 comma, 0
  unsequenced, 0 vla, 0 return-stack-address, 0
  delete-non-virtual-dtor, 0 self-assign/move, 0
  array-bounds-pointer-arithmetic, 0 shorten-64-to-32 di
  1.323 TU. Artinya: tidak ada virtual tersembunyi beda
  signature, perbandingan tautologis, atau precedence
  mencurigakan yang tertangkap kelas warning ini.
- `-Wnon-virtual-dtor` 172 dan `-Wshadow-field` 99: sesudah
  dedupe per header, shadow-field warisan hanya 7 unik dan
  semuanya terdokumentasi DWARF-true + `VALIDATE_OFFSET`
  (CVehicleModelInfo::m_flags/m_animFileIndex,
  CPedModelInfo::m_flags, CAEPedlessSpeechAudioEntity::
  SoundPtrs, CAEStaticChannel::m_bShouldPlay,
  CAEWaveDecoder/CAEMP3Decoder::m_pStream). Pemakaian
  m_bShouldPlay konsisten di sisi derived
  (AEStaticChannel.cpp:71/103/264/277/301).
- `-Wundefined-internal` 31: semua deklarasi asm-label di
  anonymous namespace (Rope.cpp:61-123, Automobile.cpp) —
  pola disengaja, terdokumentasi Rope.cpp:55-59.
- `-Wnew-returns-null` 2: `CPed::operator new`
  (Ped.cpp:1296) dan `CPedIntelligence::operator new`
  (PedIntelligence.cpp:1446) mengembalikan nullptr saat pool
  penuh — perilaku asli pool, bukan bug transkripsi.
- `-Wimplicit-int-conversion` 41: truncation strb asli
  (spot-check Entity.cpp:719, EffectPipesMBR.cpp:321,
  Vehicle.cpp:1638/1666); `-Wformat-nonliteral` 13: format
  dari pemanggil internal; `-Wmismatched-tags` 3 dan
  `-Wreturn-type-c-linkage` 1 (TaskInteriorSitAtDesk.cpp:47):
  kosmetik ABI Itanium.
- Pointer→32-bit: tidak ada `reinterpret_cast<uint32/int32>`
  atas pointer; cast C-style yang ditemukan atas indeks/enum.
- Signedness char: `islower/toupper/isspace` semua menerima
  `uint8`/`unsigned char` (AnimBlendAssocGroup.cpp:133-138,
  KeyGen.cpp:52-60, openal L32/L36/L38). Tidak ada
  `char < 0`.
- `sizeof` pada memcpy/memset: semua array/struct lokal
  (spot-check AnimManager.cpp:907/917, Cheat.cpp:872-874,
  Wanted.cpp:497-498, Pools.cpp:909-912, PathFind.h:237).
- TODO/FIXME/XXX: nol penanda (18 hit semua false positive).

## Rekomendasi urutan perbaikan (untuk integrator, bukan batch ini)

1. `IsVecIn2dAngledArea`: cek fmadd di disasm 0x409DD8,
   pertahankan ejaan yang cocok, hapus salinan lain,
   luruskan atribusi ledger; A/B ulang bila badan berubah.
2. `StorageRootBuffer`: L39 jadi extern (512).
3. `GetTextureCorners`: hapus salinan Radar.cpp:1906.
4. `MI_ESCALATORSTEP`: hapus revstor_62 atau perbaiki
   komentar InitOverlay.cpp:251-253.
5. Sisanya dedupe mekanis (hapus salinan yang kalah link
   agar perilaku tidak berubah), idealnya disertai cek CI
   `nm` duplikat strong = 0 supaya kelas ini tidak tumbuh
   lagi. Selama `--allow-multiple-definition` masih ada,
   cek nm itu satu-satunya pagar.
