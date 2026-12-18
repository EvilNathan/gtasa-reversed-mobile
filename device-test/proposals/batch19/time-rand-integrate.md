# Integrasi perekam waktu/rand batch17 → header-only (batch19)

HEAD 4cdb8f4, host saja (ADB mati). **Tidak ada case didaftarkan,
tidak ada klaim verified, tidak ada commit.** Ini langkah 1
"Integrasi yang diusulkan" di
`proposals/batch17/time-rand-recorder.md`; prasyarat perangkat di
dokumen itu (run wave26 lulus, cek slot impor kedua DSO) **tetap
berlaku** sebelum case pertama memakai header ini — integrasi
header bukan bukti perilaku di perangkat (BELUM TERBUKTI).

## Perubahan (2 file + laporan ini)

1. **`device-test/native/time_rand.h`** (baru, header-only,
   `#pragma once`, namespace `dt::timerand`): badan kode identik
   draft `proposals/batch17/time-rand-recorder-draft.cpp` sesudah
   normalisasi transformasi berikut (terverifikasi diff mekanis,
   lihat Verifikasi):
   - namespace `batch17_time_rand` → `dt::timerand`;
   - keenam perekam `extern "C"` → `extern "C" inline` — wajib
     untuk header-only: tanpa `inline`, dua adapter yang
     meng-include header ini = definisi ganda saat link
     libdtrev. Dengan `inline` (vague linkage) alamat perekam
     satu lintas TU dan state `inline` variable `g` tetap satu
     instans; simbol `tr_*` tetap local (exports.map hanya
     mengekspor `rev_*`/`dtcase_*`/`dt_noop`);
   - makro selftest `BATCH17_TR_SELFTEST` →
     `DT_TIMERAND_SELFTEST` (nama lama tetap diterima sebagai
     alias), perintah selftest ditulis di header;
   - komentar kepala diperbarui: status integrasi, larangan
     klaim, prasyarat wave26, cara include dari `native/tests/`
     (`#include "../time_rand.h"`; link libdtrev sudah `-ldl`,
     jadi tidak ada perubahan link), dan `_GNU_SOURCE` kini
     di-guard `#ifndef` (di host glibc include header ini
     sebelum `<dlfcn.h>` agar `dladdr` terdeklarasi).
   - Semantik tidak diubah sama sekali: enam perekam
     (`clock_gettime/gettimeofday/time/clock/rand/srand`), satu
     garis waktu virtual + satu PRNG skrip, skenario
     `kFrozen/kAdvance16ms/kJump`, hitungan per jenis + hash
     FNV-1a urutan + log cap 512, `GotSet::Install/Restore`
     fail-closed, `Compare()`. Risiko/batas di
     `time-rand-recorder.md` (jalur tak ter-patch, adapter ikut
     terintersep, errno/clockid tak dimodelkan, satu thread,
     log cap) berlaku apa adanya.
2. **`device-test/build_apk.sh`** (+1 baris): cek stale adapter
   kini juga `native/time_rand.h -nt "$obj"`, sejajar
   `framework.h`/`cases.inc`/`ledger.inc` — tanpa ini perubahan
   header tak ter-build ulang diam-diam. Konsekuensi sekali
   jalan: header baru lebih baru dari semua `.o` cache yang ada,
   jadi build berikutnya mengompilasi ulang semua adapter sekali
   (sesudah itu normal lagi).

Tidak disentuh: `native/tests/*`, `cases.inc`, `ledger.inc`,
`framework.h`, `loader.cpp`, ledger/status. Grep membuktikan
belum ada adapter/case yang meng-include `time_rand.h`.

## Verifikasi (host saja, TERAMATI)

- Selftest ulang: `g++ -std=c++17 -Wall -Wextra
  -DDT_TIMERAND_SELFTEST` (wrapper TU) → **10/10 LULUS**, exit 0,
  tanpa warning: urutan identik 2 sisi di `kAdvance16ms`+`kJump`,
  hitungan per jenis, beda jumlah/urutan tertukar/arg `srand`
  beda terdeteksi, delta 16 ms persis, beku diam, rand melewati
  `0x7FFF`.
- Syntax NDK: `aarch64-linux-android26-clang++ -std=c++17 -Wall
  -Wextra -fsyntax-only` bersih.
- Header-only multi-TU (bukti transformasi `inline`): dua TU
  host yang sama-sama meng-include header — `BeginSide`+rand di
  TU A, rand+`EndSide` di TU B → hitungan rand=2/total=2 (state
  bersama) dan alamat `RecorderPtr(kRand)` identik antar TU,
  exit 0. Link shared NDK dua TU dengan version-script pola
  exports.map sukses; `llvm-nm -D` hanya menampilkan `dt_noop`
  (`tr_*` local, tidak ter-export).
- Diff mekanis badan header vs draft batch17 sesudah normalisasi
  namespace/`inline`/makro: **identik** (tidak ada perubahan
  semantik tersembunyi).
- `bash -n build_apk.sh` bersih; predikat stale yang ditambah
  diuji dua arah (header lebih baru dari `.o` → stale; `.o`
  lebih baru → fresh).
- BELUM TERBUKTI: semua perilaku di perangkat (GOT patch,
  mprotect RELRO, slot keenam fungsi di kedua DSO, SELinux) —
  menunggu prasyarat batch17. Build APK penuh tidak dijalankan
  (tidak ada case yang memakai header; stale-check membuat
  build berikutnya recompile semua adapter sekali).

## Langkah berikutnya (bukan batch ini)

Sesudah prasyarat batch17 terpenuhi: case diagnostik tanpa klaim
dulu (fungsi pemanggil `gettimeofday` 2× ala Telemetry, uji
sensitivitas `kAdvance16ms` vs `kJump`), baru adapter per target
dengan ≥2 skenario maju dan notes klaim "waktu+rand skrip GOT
(skenario X+Y), hitungan panggilan sama" — persis urutan di
`time-rand-recorder.md` §Integrasi butir 2–4.
