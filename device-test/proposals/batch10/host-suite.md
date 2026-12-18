# Host suite — verifikasi ulang di HEAD `7ede7ab`

Tanggal run: 2026-12-19 ±01:14–01:32 WIB (2026-12-18 18:14–18:32 UTC).
Konteks: `device-test/AUDIT-BATCH.md` §10–11 mencatat host suite
1.311/1.313 lalu 1.313/1.313 (`11f1e1d`), dengan `l32` (openal) /
`l47` (zlib) sebagai 2 target terakhir yang ditriase. Run ini
menjalankan ulang suite penuh di HEAD saat ini.

**Hijau host BUKAN verified.** Hasil di bawah tidak menaikkan
verified (tetap 12.636), tidak membuktikan pass-rate perangkat,
dan tidak menggantikan bukti A/B di perangkat (ADB offline,
tidak ada run perangkat di tugas ini).

## Cara menjalankan (TERAMATI dari repo)

- `AGENTS.md` §Tes: `cmake -S . -B build-host && cmake --build build-host`,
  lalu `./build-host/test_foundation`.
- `CMakeLists.txt` cabang non-Android: `enable_testing()` +
  1.313 `add_test(...)` (dihitung `grep -c add_test` = 1313;
  `ctest --test-dir build-host -N` → `Total Tests: 1313`).
  Jadi suite penuh = `ctest --test-dir build-host`.
- `build-host/CMakeCache.txt` yang sudah ada: generator
  `Unix Makefiles`, `CMAKE_BUILD_TYPE=Release`,
  `CMAKE_CXX_COMPILER=/usr/bin/c++`. Configure ulang tanpa
  `-DCMAKE_BUILD_TYPE` mempertahankan `Release` dari cache.

## Perintah persis yang dijalankan

```sh
cd ~/workspace/gtasa-reversed-mobile   # HEAD 7ede7ab
cmake -S . -B build-host               # exit 0, ±12 dtk
cmake --build build-host -j2           # exit 0, 11m50.9s (inkremental, bukan clean build)
ctest --test-dir build-host -j4 --output-on-failure
# exit 8, Total Test time (real) = 12.46 sec
```

Catatan kejujuran build: ini build **inkremental** di atas
`build-host/` yang sudah ada (bukan clean build dari nol), jadi
objek yang tidak berubah tidak dikompilasi ulang. Untuk target
yang jadi fokus (`l32`/`l47`) dan 4 target merah di bawah,
objek + binary-nya dihapus lalu di-build ulang paksa per target
(`cmake --build build-host -j2 --target <target>`) dan hasilnya
sama — jadi merah/hijau target-target itu bukan artefak binary
basi. Log build inkremental memuat 663 baris `warning:` tetapi
0 error kompilasi/link (satu-satunya baris cocok `error:` adalah
nama fungsi `TestErrorAndMem` di `tests/test_lib_l09_jpeg.cpp`).

## Hasil (TERAMATI)

**1.309 hijau / 4 merah dari 1.313 target** (`99% tests passed,
4 tests failed out of 1313`, ctest exit 8). Klaim 1.313/1.313
di §11 **tidak ter-reproduksi** di HEAD ini.

### l32 / l47 — keduanya hijau

| Target | Di ctest | Binary langsung (build ulang paksa) |
|---|---|---|
| `test_lib_l32_openal` (#1307) | Passed 0.02 sec | `test_lib_l32_openal OK`, exit 0 |
| `test_lib_l47_zlib` (#1273) | Passed 0.04 sec | `test_lib_l47_zlib OK`, exit 0 |

Segfault lama `l32` tidak muncul lagi. Penyebab/fix-nya sudah
tercatat di header `tests/test_lib_l32_openal.cpp` (stub duplikat
split-global dihapus; stub `ThunkInit`/`ThunkExit` semantik orig
agar `alc_init` tidak melompat ke alamat 0) dan commit `11f1e1d`
("Host triage l32/l47: kedua hijau, suite 1313/1313 (inferensi)").
Perhatikan kata **(inferensi)** di commit itu: angka suite penuh
1313/1313 adalah inferensi dari fix l32/l47, bukan hasil run
suite penuh yang tercatat.

### 4 target merah (deterministik)

Keempatnya diulang 3× serial di luar ctest dan sekali lagi
sesudah build ulang paksa objek+binary; exit code dan pesan
identik tiap kali — bukan flaky paralel `-j4`:

| # | Target | Mode gagal | Contoh error (persis) |
|---|---|---|---|
| 357 | `test_task_allocator_kill_threats_basic_random_group` | Subprocess aborted, exit 134 | `tests/test_task_allocator_kill_threats_basic_random_group.cpp:385: Assertion 'g_flushOffsets.size() == 2' failed.` |
| 676 | `test_task_allocator_kill_threats_driveby` | SEGFAULT, exit 139 | (tanpa output; segfault sebelum assert tercetak) |
| 677 | `test_task_allocator_kill_threats_basic` | SEGFAULT, exit 139 | (tanpa output; segfault sebelum assert tercetak) |
| 1282 | `test_lib_l29_nv_libs` | Subprocess aborted, exit 134 | `tests/test_lib_l29_nv_libs.cpp:180: Assertion 'findDataString("xneon ", "neon", 6) == nullptr' failed.` |

## Interpretasi (INFERENSI, bukan bukti akar masalah)

- `git diff --stat 11f1e1d..HEAD` (batch6–batch9 + build_apk)
  tidak menyentuh source/test keempat target merah itu (yang
  berubah: adapter device-test, `AEAudioHardware.cpp`,
  `L37AlBackends`, `L38AlEffects2`, `L40AndMainService`,
  test l37/l38). Jadi 4 merah ini **kemungkinan besar sudah
  merah sebelum batch6** dan tertutup klaim inferensi
  1313/1313 — bukan regresi batch6–9. Ini inferensi dari diff,
  bukan hasil checkout+run di `11f1e1d`.
- Akar masalah tiap merah **BELUM TERBUKTI** di tugas ini
  (tidak ada debug/gdb, tidak ada perubahan source/test).
  Tiga dari empat berkumpul di keluarga
  `CTaskAllocatorKillThreats*`; satu di `l29_nv_libs`
  (`findDataString`).
- Karena `AGENTS.md` mensyaratkan "Tes host harus hijau sebelum
  commit", keadaan sekarang adalah **suite host belum hijau**
  (1309/1313) sampai 4 target ini ditriase — terpisah dari soal
  verified perangkat.

## Batas

- Build inkremental, bukan clean build; target di luar
  6 target yang di-build ulang paksa bisa saja memakai objek
  lama yang masih valid menurut dependensi Make.
- Satu konfigurasi saja yang diuji: host x86-64, `Release`,
  `/usr/bin/c++`. Kompilasi arm64 NDK tidak dicek di tugas ini.
- Tidak ada perangkat/ADB, tidak ada commit/push, tidak ada
  file bersama yang diubah; satu-satunya file yang ditulis
  adalah dokumen ini (artefak build di `build-host/` berubah
  karena build itu sendiri).
