# Batch37 — Platform/CoreMath/GamePlatform lapis4

HEAD 032e613, verified 14.098/18.265. ADB offline, kerja
HOST saja: audit statis ELF `device-test/build/lib/arm64-v8a/`
(libGTASA.so ab39a4ce = samptest, libdtrev.so build
19 Des 10:27 WIB) — dynsym, reloc JUMP_SLOT/GLOB_DAT,
segmen/RELRO writable, ukuran simbol, disasm titik
tertentu — vs hasil `2026-12-19-58cd5be/` +
`2026-12-19-batch34/`. Tidak commit/push, tidak sentuh
file bersama/samptest/TARGET.md. Verified tidak naik.

Cluster acuan (batch34 rerun): batch_platform 31 crash,
batch_coremath 6 crash (58cd5be), batch2_coremath 8,
batch3_coremath 7, batch4_coremath 8, batch5_coremath 6,
batch2+3_gameplatform 85 fail, batch4_gameplatform 2 fail,
wave35 5 crash+4 pass, wave47 macet di w47_app_tick
(9 case selesai), oswrapper_file_tmpfile crash 11.

## Ringkasan temuan → fix

| # | Grup | Temuan (label) | Fix |
|---|---|---|---|
| 1 | batch3_coremath 7 crash | 6 sink tanpa slot GOT rev hanya di-exclude case loaders; 6 case lain pasti fail setup `slot sink rev=0` sesudah fix batch35 (TERAMATI reloc audit) | exclude simetris di setupCase + diag setup |
| 2 | batch4_coremath 8 crash | 16 sink tanpa slot rev (daftar batch5) masuk subset cam/camdw/camera/loaders; 4/8 case pasti fail setup (TERAMATI pemetaan indeks subset). Batch5 subset bersih (TERAMATI, konfirmasi batch36) | skip simetris di setupCase + diag setup subset cam |
| 3 | batch2_coremath diag | diag batch36 klaim `_ZN6CRope6RenderEv` typo; simbol asli `_ZN5CRope6RenderEv` 0x4F93B8 (TERAMATI dynsym) — diag akan fail bersih menyesatkan | nama diperbaiki |
| 4 | batch2+3_gameplatform 85 fail | lapis sesudah RO-keep batch36: 7 sink (batch2) / 10 sink (batch3) tanpa slot rev hanya orig direkam, rev badan asli = asimetri log/preset (TERAMATI reloc; preset FindX/Y/Link, FewerCars, FindPoliceBike hanya berlaku orig) | skip patch kedua sisi bila slot rev kosong |
| 5 | oswrapper_file_tmpfile crash 11 | divergensi rev NYATA: OS_FileFromApk rev deref `nv->type`, orig quirk low32 pointer nv (TERAMATI disasm dua sisi). Plus fixture sub-read fp-langsung crash kedua sisi (TERAMATI disasm orig Read) | fix source rev quirk-exact + host test + guard fixture + 2 diag |
| 6 | wave35 billing 2 crash | audit nama/storage bersih sesudah batch36 (TERAMATI); titik sesudah submit pertama belum terbelah | 4 diag script/request per sisi checkpoint per tahap |
| 7 | wave47 app_tick macet | cap IsRunning batch36 menutup loop tick (TERAMATI disasm orig+source rev sama); loop MainGameFunc/DoGameState belum ber-cap | cap DoGameState >64 + diag tick orig/rev + rs_key |
| 8 | batch5 crash sisa | semua 6 case di file slice ini; audit global/sink/subset bersih (TERAMATI), titik crash BELUM TERBUKTI | 5 diag setup per case (entity sudah batch36) |
| 9 | batch_platform/batch_coremath | audit ulang bersih: 15+20 global writable/ukuran/slot persis, 51 sink platform slot kedua sisi + alamat orig persis, 86 sink batch_coremath slot kedua sisi (TERAMATI) | tanpa perubahan; diag batch36 yang membelah |

## Detail

### 1–2. Sink tanpa slot rev — batch3/4_coremath (fixture)

Pola sama persis CDecisionMakerC2 batch2 yang difix
batch36, belum diterapkan di batch3/4:

- batch3: GetCdPosnAndSize, SetCdPosnAndSize,
  AddWheelUpgrade, AddUpgradeLink, LoadEnvironmentMaps,
  AddRemap — orig JUMP_SLOT 1 / rev 0. Header file sudah
  menyatakan callee ini tidak dipatch dan case loaders
  meng-exclude-nya, tetapi setupCase mewajibkan
  found>=1 kedua sisi untuk semua sink non-exclude, jadi
  renderer/world/entity/physical/firerope/playercam
  berhenti di setup sebelum script. Fix: daftar exclude
  simetris di setupCase (kedua sisi badan asli; tidak
  ada want untuk label ini). Risiko dinyatakan: badan
  asli jalan di fabrikasi kedua sisi, state dibandingkan
  apa adanya.
- batch4: 16 sink daftar batch36 (SetEffectsFader,
  CStreamingInfo x3, GetCameraStickModifier x2,
  cHandlingDataMgr x2, CVehicleModelInfo x4, CPad x2,
  CPed CanWeRunAndFire, CZoneDef FindCenter) masuk
  subset cam (239,271), camdw (239,271), camera
  (183,239,271,318,337,350,510), loaders
  (212,213,214,243,247,252,253,254,255); worldphys/
  player/firerope/render bersih. Skip simetris di
  setupCase; tidak ada want/preset label ini di file.
- Global batch2/3/4/5 diaudit ulang (70/236/669/670
  entri): tidak ada non-keep RO, tidak ada ukuran
  melebihi simbol orig/rev, tidak ada shared dengan
  slot rev_ menggantung (TERAMATI parser tabel vs ELF).

### 3. Diag batch2 typo

`batch2_coremath_diag_setup` batch36 memakai
`_ZN6CRope6RenderEv` (tidak ada di DSO mana pun);
klaim misc aslinya `_ZN5CRope6RenderEv`. Diperbaiki
agar diag benar-benar menguji setup, bukan fail resolve.

### 4. Gameplatform — asimetri sink (fixture)

96 global kedua file bersih (writable/ukuran/revOptional/
keep batch36, TERAMATI). Sink: setupCase tidak mewajibkan
slot, ia mem-patch yang ada — jadi sink tanpa slot rev
direkam di orig saja. Daftar TERAMATI reloc audit:
StopPlaybackWithIndex, WeaveForObject,
FindXCoorsForRegion, FindYCoorsForRegion,
FindLinkBetweenNodes, ThisNodeWillLeadIntoADeadEnd,
isprint (kedua file) + FewerCars, SetRandomDamage,
FindPoliceBikeMissionForWantedLevel (batch3 saja).
Preset base untuk FindX/Y/Link (kedua file) dan
FewerCars/FindPoliceBike (batch3) hanya mengendalikan
sisi orig; rev menjalankan badan asli di atas fabrikasi
ThePaths dsb. Fix: bila slot rev (plain+rev_) kosong dan
slot orig ada, skip patch kedua sisi — badan asli
simetris, sink seberangnya tetap direkam dua sisi.
Tidak ada want untuk label sink ini (TERAMATI grep).
BELUM TERBUKTI: badan asli sink ini di fabrikasi bisa
crash/fail log baru; itu hasil jujur lapis berikutnya,
bukan asimetri fixture.

### 5. oswrapper_file_tmpfile — divergensi rev + fixture

- OS_FileFromApk orig 0x31B7A8 (20 B): `ldr x8,[x0];
  ldr w8,[x8]; cmp w8,#1; cset ne` — membandingkan
  low32 pointer `nv` di AndroidFile+0, bukan `nv->type`
  (NvFIsApkFile 0x31B7BC satu deref lebih dalam).
  Rev lama `file->nv->type != 1` (disasm libdtrev
  0x1171E0C: tiga ldr) crash signal 11 pada handle
  fp-langsung nv=nullptr — iterasi pertama case
  (useNv=0), sebelum tmpfile lain. Ini akar crash
  INFERENSI kuat dari disasm dua sisi + urutan case.
  Fix source rev quirk-exact
  `(uint32_t)(uintptr_t)file->nv != 1` + komentar;
  host test L39 disesuaikan (nv type=1 pun true).
- Fixture lapis berikutnya: OS_FileRead jalur
  subSize>=0 deref nv tanpa cek null di kedua sisi
  (orig 0x31C1E8). Sub-handle hanya sah untuk handle
  nv/apk; baca sub fp-langsung crash orig juga. Guard:
  baca sub hanya useNv, field subSize/subOffset tetap
  dibandingkan kedua iterasi.
- CreateDirectory 8 B (tail ret 0) + SetNoBackup 4 B
  (ret) tidak menyentuh BasePath/StorageRootBuffer/JNI
  (TERAMATI ukuran+disasm): seed storage root tidak
  diperlukan untuk 12 simbol case ini, rekomendasi
  batch36 library §6 gugur untuk titik ini.
- Diag 0 klaim: `oswrapper_diag_dir_nobackup`,
  `oswrapper_diag_tmpfile_fp` (FromApk fp-langsung
  checkpoint sebelum/sesudah).

### 6. Wave35 billing

Audit semua nama c.orig/c.rev/c.pair vs dynsym: bersih
kecuali 4 fallback mangled opsional batch36
(windowSize/priceBuffer/billingMutex/currentLoops).
Disasm orig SubmitPurchaseIDs 0x322D4C: malloc(n*16),
items stride 16, appUsesBilling 0x8B4F7D, loop AddSKU
JNI (NewStringUTF vtable+0x538, CallVoidMethod,
DeleteLocalRef +0xB8), tail InitBilling CallBoolean.
AND_BillingUpdate 0x31FB34: mutex lock/unlock PLT,
event OS_ApplicationEvent(11) per item hasEvent.
Tidak ada kandidat statis sekuat itu untuk crash;
diag batch36 hanya membelah submit pertama. Ditambah
4 diag 0 klaim checkpoint per tahap:
`w35_diag_billing_script_orig/rev` (status0→submit3→
skuChange→andUpdate→osUpdate→connChange→warConn→
submit0/1) dan `w35_diag_billing_request_orig/rev`
(reqPre→setKey→submit→request→price). Titik gagal
berikutnya BELUM TERBUKTI sampai rerun.

### 7. Wave47 app_tick

Disasm orig OS_ApplicationTick 0x70AF48 = source rev
Osw.cpp: mainThread ada→IsRunning/Sleep5000 atau
Close+mpg123_exit; null→UnmakeCurrent+Launch+
`while(!IsRunning) Sleep(1000)`. Cap IsRunning
batch36 (>16→true+log CAP, reset di resetRun per sisi)
menutup satu-satunya loop tick; 43 sink slot GOT kedua
DSO ada (TERAMATI), findGotSlot tanpa filter reloc
aman di sini (JMPREL discan dulu, EnterGameFromSCFunc
GLOB_DAT tunggal, tidak ada ABS64 sink). Penyebab
macet run parsial BELUM TERBUKTI statis.
Hardening tambahan: cap recDoGameState >64 → paksa
RsGlobal.quit + log CAP (loop MainGameFunc sebelumnya
hanya keluar lewat preset quitAfterDoGame).
Diag 0 klaim: `w47_diag_tick_orig/rev` (launch
queue {0,1}, checkpoint + log sink sebagai check),
`w47_diag_rs_key` (8 kunci sampel orig=rev).

### 8. Batch5 crash sisa — pemilik

entity/fileplugin/maininit/render2d/pump/frontend
semuanya case di test_batch5_coremath.cpp (slice ini),
bukan worker lain. Audit bersih seperti §1–2; diag
entity batch36 sudah ada, ditambah diag setup 5 case
lainnya dengan claims+sinkIds persis case masing-masing
+ resetScript + destruktor:
`batch5_coremath_diag_{fileplugin,maininit,render2d,
pump,frontend}`. Diag lulus + case crash = titiknya
script/badan klaim per case.

### 9. Platform/batch_coremath audit bersih

Platform: 15 global (13 RW persis ukuran, 2 vtable
RELRO keep), 51 sink slot kedua sisi + origTarget
persis dynsym, klaim alamat persis. Batch_coremath:
20 global RW persis, 86 sink slot kedua sisi (2 alias
salah panjang batch36 bukan pemblokir). Tanpa
perubahan; diag batch36 (bp_diag_setup,
batch_coremath_diag_setup) yang membelah rerun.

## File diubah

- device-test/native/tests/test_batch2_coremath.cpp (typo diag)
- device-test/native/tests/test_batch3_coremath.cpp (exclude + diag)
- device-test/native/tests/test_batch4_coremath.cpp (skip + diag)
- device-test/native/tests/test_batch5_coremath.cpp (5 diag)
- device-test/native/tests/test_batch2_gameplatform.cpp (skip simetris)
- device-test/native/tests/test_batch3_gameplatform.cpp (skip simetris)
- device-test/native/tests/test_wave25.cpp (guard sub + 2 diag)
- device-test/native/tests/test_wave35.cpp (4 diag billing)
- device-test/native/tests/test_wave47.cpp (cap DoGameState + 3 diag)
- source/library/os_android/L39AndFileThread.cpp (FromApk quirk)
- tests/test_lib_l39_os_android.cpp (ekspektasi quirk)

16 case diag baru 0 klaim: batch3_coremath_diag_setup,
batch4_coremath_diag_setup, batch5_coremath_diag_
{fileplugin,maininit,render2d,pump,frontend},
oswrapper_diag_{dir_nobackup,tmpfile_fp},
w35_diag_billing_{script,request}_{orig,rev},
w47_diag_{tick_orig,tick_rev,rs_key}.
Integrator: regen cases.inc/ledger.inc.

## Kompilasi cek

NDK aarch64-linux-android26-clang++ -std=c++17 -O1
-fsyntax-only: 10/10 file berubah lulus tanpa error
(9 test + L39AndFileThread.cpp).
Host: `cmake --build build-host --target
test_lib_l39_os_android` + run = ALL PASS.
APK tidak dibangun (integrator).

## Urutan rerun yang diusulkan

1. Diag dulu satu grup: batch3/4/5_coremath diag,
   oswrapper diag, w35 diag billing, w47 diag tick —
   melokalisasi sisa crash per tahap/sisi.
2. oswrapper_file_tmpfile: prediksi lulus/fail log
   bersih sesudah fix FromApk + guard sub (bukan crash
   di FromApk fp-langsung).
3. batch3/4_coremath + gameplatform: setup diprediksi
   lolos; hasil berikutnya script/badan asli sink
   simetris, dinyatakan apa adanya.
4. wave47 app_tick + rs_key: cap membuat macet jadi
   fail berlog CAP bila loop masih berputar.
