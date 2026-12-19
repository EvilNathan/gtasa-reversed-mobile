# Batch33 host — weak vs strong (5 simbol) + desain cek nm duplikat strong=0

HEAD `58cd5be`, verified 12.710/18.265, ADB offline. READ-ONLY
source; laporan ini saja, tidak ada script dibuat, tidak ada
commit. Lanjutan temuan batch30 (`bug-audit.md`): 5 simbol
weak-vs-strong beda ukuran dinyatakan "strong menang
deterministik — bukan bug". Slice ini memverifikasi klaim itu
dan merancang pagar `nm`-nya (rekomendasi 5 batch30).

Catatan arsip: `build-host/libgtarev.a` dibangun 2026-12-19
03:19 UTC (sesudah batch31, sebelum commit batch32 03:39;
batch32 hanya menyentuh ScriptFree/Timer, TERAMATI
`git show --stat`), jadi untuk 5 simbol ini isi arsip = HEAD.
`build-android/libgtarev.a` + `libdtrev.so` lebih basi
(00:25 / 02:26 UTC, sebelum batch31/32), tetapi batch31/32
tidak menyentuh TU kelima simbol ini (TERAMATI daftar file
kedua commit), jadi pola weak/strong-nya tetap mewakili HEAD;
angka duplikat total android di bawah TIDAK mewakili HEAD.

## 1. Lima simbol: strong menang deterministik — TERBUKTI

TERAMATI (`nm -A -g --defined-only -S` kedua arsip):

| Simbol | Weak | Strong |
|---|---|---|
| `_ZN10SaveScreenD0Ev` | SaveScreen.cpp.o, host 37 B / arm64 36 B | SaveScreenDtor.cpp.o, host 22 B / arm64 36 B |
| `_ZN7_JNIEnv13CallIntMethodEP8_jobjectP10_jmethodIDz` | L40AndMainService.cpp.o, host 177 B / arm64 152 B | JniEnvFree.cpp.o, host 180 B / arm64 156 B |
| `_ZN7_JNIEnv14CallVoidMethodEP8_jobjectP10_jmethodIDz` | idem | idem |
| `_ZN7_JNIEnv16CallObjectMethodEP8_jobjectP10_jmethodIDz` | idem | idem |
| `_ZN7_JNIEnv17CallBooleanMethodEP8_jobjectP10_jmethodIDz` | idem | idem |

Urutan arsip host: JniEnvFree 31, SaveScreenDtor 263,
SaveScreen 592, L40 1292 (TERAMATI `ar t`) — strong kebetulan
juga duluan, jadi urutan saja tidak membuktikan apa-apa.
Bukti deterministiknya tiga lapis:

1. **Uji link empiris, kedua urutan** (TERAMATI): keempat
   `.o` diekstrak dari arsip host ke /tmp, di-link relocatable
   (`ld -r` dan `ld.lld -r`), urutan weak-dulu dan
   strong-dulu, dengan dan tanpa `--allow-multiple-definition`
   — 8/8 kombinasi menghasilkan satu definisi `T` per simbol
   berukuran strong (D0 22 B, Call* 180 B). Weak D1/D2
   SaveScreen (19 B, satu-satunya definisi) ikut bertahan.
   Ini memang aturan ELF: definisi strong selalu mengalahkan
   weak tanpa peduli urutan; `--allow-multiple-definition`
   hanya mengubah nasib strong-vs-strong (yang pertama
   menang), bukan weak-vs-strong (INFERENSI dari aturan
   linker, konsisten dengan 8/8 hasil uji).
2. **Link android nyata** (TERAMATI): di `libdtrev.so` yang
   ada (link `--whole-archive` + `--allow-multiple-definition`
   via clang/lld, `device-test/build_apk.sh`), simbol
   ter-prefix `rev__ZN10SaveScreenD0Ev` = 36 B dan keempat
   `rev__ZN7_JNIEnv*Call*Method*` = 156 B = ukuran strong
   arm64, bukan weak (36 B D0 kebetulan sama ukuran dengan
   weak-nya; Call* 156 ≠ 152 yang membedakan).
3. **Call-site tidak ter-inline** (TERAMATI): panggilan di
   L40AndMainService.cpp.o adalah relokasi ke simbol
   (host `R_X86_64_PLT32`, arm64 23× `R_AARCH64_CALL26`),
   bukan badan inline yang tertanam di pemanggil. Jadi
   resolusi simbol di atas benar-benar menentukan badan yang
   jalan, termasuk di build Release arm64. (Variadic +
   `va_start` membuat inline praktis tidak terjadi;
   INFERENSI penyebabnya, TERAMATI hasil relokasinya.)

Kesimpulan: klaim batch30 benar. Kelima weak tidak pernah
jalan selama strong-nya ikut ter-link, di urutan arsip apa
pun, host maupun android. Ini beda kelas dari 48 duplikat
strong tersisa, yang pemenangnya ditentukan urutan arsip.

## 2. Apakah weak-nya aman dihapus? Tidak — keduanya load-bearing

### 2a. `_ZN10SaveScreenD0Ev` weak — JANGAN hapus

- Asal weak: destruktor implisit SaveScreen (SaveScreen.h
  tidak mendeklarasikan `~SaveScreen`), ter-emit karena
  anchor `EmitSaveScreenVTable()` (`new SaveScreen`,
  SaveScreen.cpp:166) memaksa emisi weak vtable
  `_ZTV10SaveScreen` di TU pemilik — meniru vtable weak asli
  (terdokumentasi SaveScreen.cpp:155-164, SaveScreenDtor.h).
- Anchor itu satu-satunya emisi `_ZTV10SaveScreen` di arsip
  (TERAMATI nm: satu definisi `V`, di SaveScreen.cpp.o),
  padahal MobileMenu.cpp:129 mereferensikannya sebagai
  extern asm. Menghapus anchor/weak = vtable + typeinfo
  hilang = link gagal. Weak D1/D2 host juga satu-satunya
  definisi D1/D2 (arm64 clang tidak meng-emit D1/D2 sama
  sekali, TERAMATI nm member android).
- Badan weak ≠ strong secara semantik (TERAMATI disasm
  host): weak memasang vptr, memanggil rantai destruktor
  perantara SaveSelectScreen→…, lalu sized `operator delete`
  0x68; strong (asm-label, SaveScreenDtor.cpp:33) memanggil
  `SelectScreen::~SelectScreen` D2 langsung + `operator
  delete` biasa = bentuk asli 0x366F14 (SaveScreenDtor.h).
  Karena strong selalu menang, D0 yang jalan adalah bentuk
  asli; divergensi weak hanya hidup di D1 host (rantai
  perantara vs D1 asli = SelectScreen D2) — sudah
  terdokumentasi sebagai trade-off, bukan temuan baru.
- Menghilangkan weak D0 secara tuntas tidak bisa dari sisi
  C++ biasa: mendeklarasikan `~SaveScreen` + definisi
  out-of-line membuat D0/D1/D2 tetap weak (vague linkage,
  key function) dan mengubah rantai destruktor menjauhi
  asli (SaveScreenDtor.h:44-50). Jadi bentuk sekarang —
  strong asm D0 + weak implisit — adalah bentuk yang benar;
  masuk whitelist permanen.

### 2b. 4× `_JNIEnv::Call*Method` weak — JANGAN hapus sendirian

- Asal weak: definisi inline di dalam class `_JNIEnv` versi
  L40 (L40AndMainService.h:67-91, "host shortcut" tanpa
  jni.h). Header `_JNIEnv` lain (L28/L30/L41) hanya
  mendeklarasikan, jadi hanya TU L40 yang meng-emit weak
  (TERAMATI nm). Strong-nya definisi out-of-line JniEnvFree
  (JniEnvFree.cpp:20-51), badan reversed dari disasm
  (slot *V 0x118/0x130/0x190/0x1F0).
- **Layout env kedua sisi beda ABI** (TERAMATI source):
  L40 `_JNIEnv { void* functions[256]; }` — `fn(idx)` =
  `*(env + idx*8)`; JniEnvFree `_JNIEnv { JNINativeInterface_*
  functions; }` — `functions->Call*MethodV` =
  `*(*(env) + offset)`, sesuai JNI asli. Slotnya sama
  (35/38/50/62 ↔ 0x118/0x130/0x190/0x1F0), cara mencapai
  slotnya beda. Artinya badan weak hanya benar untuk env
  layout-array, badan strong hanya benar untuk env JNI
  asli. Strong menang di link penuh = perilaku benar untuk
  env asli dari `NVThreadGetCurrentJNIEnv`/entry `Java_*`.
- Weak-nya yang membuat test standalone L40 jalan:
  `test_lib_l40_os_android` mengompilasi L40 sendirian
  (CMakeLists.txt:5282, + `--unresolved-symbols=
  ignore-in-object-files`), dan fake env-nya layout-array
  (`g_env.functions[35/38/50/62] = FakeCall*V`,
  tests/test_lib_l40_os_android.cpp:173-178). Di target itu
  weak adalah satu-satunya definisi dan yang dieksekusi.
- Menghapus inline L40 (jadi deklarasi saja) tanpa kerja
  lain: link penuh tetap benar (strong memenuhi referensi),
  tetapi test standalone L40 langsung gagal link / fake
  env-nya tidak cocok dengan badan strong. Penghapusan yang
  aman adalah paket terkoordinasi: (1) `_JNIEnv` L40
  diubah ke layout pointer seperti JniEnvFree.h (termasuk
  inline FindClass/NewGlobalRef/dll di header yang sama —
  mereka juga layout-array), (2) fake env test diubah ke
  layout pointer-ke-tabel, (3) JniEnvFree.cpp ditambahkan
  ke target test L40 atau inline dihapus sekalian. Itu
  dedupe header `_JNIEnv` yang memang sudah ditandai
  "coordinator dedupe" (L40AndMainService.h:16) — di luar
  slice ini. Sampai paket itu dikerjakan: whitelist.

## 3. Desain cek nm: duplikat strong = 0 (script tools/, belum dibuat)

### 3a. Aturan dan perintah persis

Satu script Python stdlib saja (pola `tools/generate_ledger.py`):
`tools/check_duplicate_symbols.py`. Inti perintahnya persis
yang dipakai audit ini, per arsip:

```sh
# host
nm -A -g --defined-only -S build-host/libgtarev.a
# android (llvm-nm dari NDK yang sama dengan build_apk.sh)
$HOME/Android/Sdk/ndk/26.2.11394342/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-nm \
    -A -g --defined-only -S build-android/libgtarev.a
```

Klasifikasi per nama simbol (kunci = nama persis, JANGAN
potong di `@`: 27 simbol `e843419@...` di arsip host adalah
nama asm-label yang memang berbeda satu sama lain, TERAMATI;
memotong `@` membuat 27 false positive):

- **strong**: tipe `T D B R S G` (global terdefinisi biasa).
- **weak**: tipe `W V` (+ `w v` bila muncul), dan `u`
  (STB_GNU_UNIQUE, 12 di arsip host) diperlakukan sekelas
  weak. Common `C` saat ini nol; bila muncul, perlakukan
  sekelas weak tapi laporkan (linker menggabung common
  dengan mengambil ukuran terbesar — INFERENSI aturan ELF,
  BELUM TERBUKTI ada kasusnya di repo ini).
- **GAGAL** bila satu nama punya ≥2 definisi strong. Itu
  satu-satunya kondisi gagal; target akhirnya nol nama
  seperti itu di kedua arsip.
- **LOLOS selalu**: weak-only berapa pun banyaknya (vague
  linkage C++: inline/template/vtable/typeinfo —
  `DW.ref.__gxx_personality_v0` saja 664 definisi `V` di
  arsip host, TERAMATI; typeinfo `FxInfo_c` 32×, dst), dan
  tepat 1 strong + weak berapa pun (strong menang
  deterministik, §1).
- Simbol lokal tidak ikut (`-g`): lokal-vs-global senama
  adalah kelas lain yang sudah ditangani aturan globalize
  di build_apk.sh; di luar cek ini. Opsi `--include-locals`
  report-only boleh ditambah nanti, bukan syarat.

Parsing: format GNU nm `arsip:member.o:alamat ukuran T nama`
vs llvm-nm `arsip:member.o: alamat ukuran T nama` (spasi
ekstra sesudah member) — parser harus mengambil token
terakhir = nama, token kedua terakhir = tipe, dan member
dari prefiks sebelum alamat; jangan asumsikan jumlah kolom
tetap. Baris tanpa definisi (member tanpa simbol global)
dilewati. Nama member tidak mengandung spasi di repo ini
(TERAMATI pola `*.cpp.o`), jadi split whitespace aman.

### 3b. Whitelist weak yang sah

Whitelist berbasis aturan (§3a), bukan daftar nama: semua
weak-only dan 1-strong+weak lolos tanpa perlu didaftar.
Supaya pasangan 1-strong+weak BARU tidak muncul diam-diam,
script mencetak daftarnya sebagai peringatan (bukan gagal)
dan baseline (§3c) mematok daftar yang dikenal. Daftar
host saat ini 13 nama (TERAMATI nm arsip host di atas):

- 5 slice ini: `_ZN10SaveScreenD0Ev` + 4 `_JNIEnv::Call*Method`
  (§2: whitelist permanen sampai dedupe header L40).
- `_ZN15CTaskSimpleAnimD0Ev/D1Ev/D2Ev` (strong
  TaskSimpleAnim.cpp.o, weak 2 TU RunAnim) dan
  `_ZN11CTaskSimpleD0Ev/D1Ev/D2Ev` (strong TaskSimple.cpp.o,
  weak RunningScript.cpp.o) — pola destruktor yang sama
  seperti SaveScreen; BELUM diaudit badannya di slice ini.
- `gCrossHair` (strong `B` WeaponEffects.cpp.o, weak `V`
  Cam.cpp:113 — pola placeholder terdokumentasi) dan
  `L41_appDenied` (strong `B` L41, weak `V`
  L40AndMainService.cpp — terdokumentasi di source-nya agar
  TU L40 link standalone; pola yang sama dengan §2b).

Android basi menunjukkan 19 nama 1-strong+weak (clang
meng-emit weak destruktor di lebih banyak TU, TERAMATI nm
arsip android 00:25) — karena itu baseline per arsip,
bukan satu daftar bersama (§3c).

### 3c. Baseline ratchet, supaya bisa dipasang sebelum dedupe selesai

Hari ini duplikat strong host = 48 nama (TERAMATI nm arsip
host; cocok angka batch32 "52->48"), android basi = 56
(sebelum fix batch31/32; angka HEAD android BELUM TERBUKTI
sampai build-android dibangun ulang). Cek yang langsung
menuntut 0 akan merah terus dan diabaikan, jadi:

- `tools/duplicate-symbols-baseline-host.txt` dan
  `...-baseline-android.txt`: satu nama per baris (nama
  duplikat strong yang dikenal + seksi terpisah daftar
  1-strong+weak yang dikenal), di-generate sekali dengan
  `--write-baseline`, sesudah itu hanya menyusut lewat
  review.
- Mode default (ratchet): GAGAL bila ada duplikat strong di
  luar baseline (regresi baru), GAGAL juga bila entri
  baseline sudah tidak duplikat lagi (baseline basi —
  memaksa penghapusan entri saat dedupe mendarat, supaya
  angka tidak bisa naik lagi diam-diam). Pasangan
  1-strong+weak di luar baseline = peringatan keras di
  output, bukan gagal (keputusan integrator bila mau
  dinaikkan jadi gagal).
- Mode `--strict`: tanpa baseline, gagal bila duplikat
  strong > 0. Ini mode target akhir; dipakai manual/CI
  sesudah baseline kosong, lalu baseline dihapus.
- Output: ringkasan satu baris (arsip, total nama, duplikat
  strong, 1-strong+weak) + daftar nama yang melanggar
  beserta member + tipe + ukuran tiap definisi (ukuran
  membantu membedakan divergen vs jinak seperti batch30).
  Exit 0 lolos, 1 pelanggaran, 2 error pemakaian/nm gagal.
- Antarmuka: `check_duplicate_symbols.py [--nm PATH]
  [--baseline FILE] [--strict] [--write-baseline] ARSIP...`
  — `--nm` wajib ada karena android memakai llvm-nm NDK,
  host memakai nm sistem.

### 3d. Cara jalan di host + android build

Host (sesudah build biasa; script hanya membaca arsip):

```sh
cmake -S . -B build-host && cmake --build build-host
python3 tools/check_duplicate_symbols.py \
    --baseline tools/duplicate-symbols-baseline-host.txt \
    build-host/libgtarev.a
```

Integrasi yang disarankan (keputusan integrator, bukan
slice ini): daftarkan sebagai test ctest tersendiri
(`add_test(NAME duplicate_symbols COMMAND python3
tools/check_duplicate_symbols.py ...)` di cabang host
CMakeLists, dekat `add_link_options(-Wl,--allow-multiple-
definition)` baris 1362 yang menjadi alasan cek ini ada),
supaya ikut suite 1313 test dan merahnya terlihat. Selama
`--allow-multiple-definition` masih ada di host (CMakeLists
1362) dan android (build_apk.sh DTREV_LINK), cek ini
satu-satunya pagar; tujuan akhirnya flag itu bisa dicabut
sesudah `--strict` hijau di kedua arsip (BELUM TERBUKTI
tidak ada duplikat lain yang disembunyikan flag itu di
luar libgtarev.a, mis. gtarev_test_stubs).

Android: jalankan atas `build-android/libgtarev.a` SEBELUM
langkah prefix `rev_` di build_apk.sh (arsip ter-prefix
men-strip simbol `@` dan mengganti nama, struktur
duplikatnya sama tetapi namanya tidak lagi cocok baseline):

```sh
TC=$HOME/Android/Sdk/ndk/26.2.11394342/toolchains/llvm/prebuilt/linux-x86_64/bin
python3 tools/check_duplicate_symbols.py --nm $TC/llvm-nm \
    --baseline tools/duplicate-symbols-baseline-android.txt \
    build-android/libgtarev.a
```

Integrasi yang disarankan: satu baris di build_apk.sh tepat
sesudah `cmake --build ... --target gtarev` dan sebelum
prefixing, dengan baseline android yang di-generate dari
build segar pertama (bukan dari arsip basi 00:25). Baseline
android dan host boleh beda isi (19 vs 13 pasangan weak;
duplikat strong bisa beda karena TU android-only/host-only
dan emisi clang vs GCC).

## Ringkasan untuk integrator

1. Strong menang deterministik untuk kelima simbol:
   TERBUKTI (uji link 8/8 kedua urutan + ukuran strong di
   libdtrev.so + call-site berelokasi, tidak ter-inline).
   Bukan bug, tidak tergantung urutan arsip.
2. Weak kelimanya JANGAN dihapus sebagai dedupe mekanis:
   SaveScreen weak menopang vtable/D1/D2 dan bentuk C++-nya
   memang begitu; Call* weak menopang test standalone L40
   dengan fake env layout-array, penghapusannya satu paket
   dengan dedupe header `_JNIEnv` L40.
3. Cek nm dirancang di §3: gagal hanya pada ≥2 strong,
   weak sah lewat aturan (bukan daftar nama), baseline
   ratchet per arsip (host 48, android tunggu build segar),
   `--strict` = target 0, jalan sebagai ctest host + langkah
   build_apk.sh sebelum prefix. Script belum dibuat sesuai
   batas slice.
