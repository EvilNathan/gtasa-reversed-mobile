# Perekam GL — integrasi header-only (batch19)

HEAD `4cdb8f4`, host saja (ADB mati). **Tidak ada case
didaftarkan, tidak ada klaim/verified, tidak ada perangkat
disentuh, tidak ada commit.** Draft batch18
(`proposals/batch18/gl-recording-prep.md` +
`gl_recorder_gen.py` + `gl-recorder-draft.cpp`, dibiarkan utuh
sebagai riwayat) diintegrasikan jadi modul bersama prasyarat
run wave26 — persis langkah integrasi §"Langkah integrasi"
butir 1 prep batch18, tanpa installer dan tanpa case pertama.

## Yang berubah (TERAMATI di tree)

- **`device-test/native/gl_recorder.h`** (1.026 baris, hasil
  generate, jangan edit tangan) — header-only, `#pragma once`,
  namespace `glrec` (draft: `glrec_draft`). 77 `rec_*` inline
  (74 slot GOT + 3 dinamis `eglGetProcAddress`), tabel
  `kEntryPoints` + `kEntryPointCount=77` /
  `kGotEntryPointCount=74` / `kDynamicEntryPointCount=3`
  (`static_assert` jumlah), `State`/`Scenario`/`ApplyScenario`/
  `Compare` sama seperti draft. Inline (bukan `static` draft)
  agar aman di-include banyak TU adapter tanpa salinan per-TU
  dan tanpa warning unused-function.
- **API adapter kecil ditambahkan**: `Reset(Scenario)`,
  `BeginWindow()`/`EndWindow()`, `Snapshot()` (salinan `State`
  per sisi untuk `Compare`), `RegisterSeed` kini di bawah lock.
  Urutan pakai wave26: `Reset` → `RegisterSeed` →
  `BeginWindow` → panggil fungsi target → `EndWindow` →
  `Snapshot`, ulangi sisi lain, `Compare`.
- **Mutex + flag multi-thread** (risiko 8 prep batch18, syarat
  integrasi di sana): satu `Mutex()` global (di luar `State`
  agar snapshot tetap bisa disalin), `lock_guard` di tiap
  `rec_*`, thread panggilan pertama dicatat di `State`;
  panggilan dari thread lain → `kFlagMultiThread` (baru,
  `1<<8`) sehingga klaim gugur walau log kebetulan sama.
  `rec_*` tidak memanggil `rec_*` lain / callback ke game,
  jadi lock per panggilan tidak deadlock dari dalam perekam.
- **`device-test/tools/gl_recorder_gen.py`** (911 baris) —
  generator batch18 dipindah ke `tools/`; tabel klasifikasi
  77 entry point **tidak berubah** (`--md-table` identik
  byte-per-byte dengan generator batch18). Baru:
  `--emit-header <path>` dan `--check-header <path>`
  (regenerasi di memori, banding byte-per-byte, exit 1 +
  pesan regenerasi bila stale/edit tangan/tidak terbaca).
  `--emit-cpp` dipertahankan sebagai alias, `--check-orig/
  --check-rev/--md-table` seperti batch18.
- **`device-test/build_apk.sh`** — tiga penjaga fail-closed
  (`set -euo pipefail` yang sudah ada):
  1. `--check-header native/gl_recorder.h` di awal, sebelum
     kerja mahal (cmake/link): header stale = build berhenti.
  2. `--check-orig` atas `llvm-nm -D -u` libGTASA.so yang
     disalin, dan `--check-rev` atas libdtrev.so hasil link
     final: import `gl*`/`egl*` baru di DSO mana pun tanpa
     klasifikasi di tabel = build gagal, bukan lolos diam-diam.
  3. `native/gl_recorder.h` masuk **stale-check objek adapter**
     (sebaris `framework.h`/`time_rand.h`/`cases.inc`/
     `ledger.inc`): header berubah → semua objek adapter
     dikompilasi ulang, tidak ada `.o` basi yang memakai
     perekam lama. (Baris `time_rand.h` di blok yang sama
     adalah integrasi paralel batch19 lain, bukan batch ini.)

## Verifikasi host (TERAMATI, 2026-12-19)

- Generator: `--check-header` OK identik; uji negatif header
  ditambah satu baris komentar → exit 1 "STALE/BEDA".
  `--check-orig` + `--check-rev` OK 74/74 terhadap
  `build/lib/arm64-v8a/libGTASA.so` (sha256 `ab39a4ce…`) dan
  `libdtrev.so` (sha256 `cf6961ec…`, build 18 Des yang sudah
  ada — **build_apk.sh tidak dijalankan penuh** batch ini);
  uji negatif membuang `glClear` dari daftar undef → exit 1
  `kurang=['glClear']`.
- Syntax-check host: TU yang hanya meng-include header,
  `g++ -std=c++17 -Wall -Wextra -Werror -fsyntax-only` bersih.
- Syntax-check + compile arm64: NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Werror`, `-fsyntax-only` header dan `-c`
  smoke + TU kedua bersih.
- Smoke host `proposals/batch19/gl-recorder-smoke.cpp`
  (bukan case, di luar `native/tests/`, tidak di-glob build):
  **104/104 lulus**, di-link bersama TU kedua yang juga
  meng-include header (bukti inline/ODR multi-TU) dan
  `framework.h` (include ganda + berdampingan). Cakupan:
  tabel 77/74/3 nama unik; urutan shader+tekstur deterministik
  dua sisi `Compare` lulus flags 0 + seed tampil
  `texture@seedTex`; beda satu argumen terdeteksi dengan
  indeks; flag UNREG, deleted-use, double-delete,
  unknown-proc, stray, multi-thread (log tetap utuh 2 baris);
  `eglGetProcAddress` dinamis dikenal bisa dipanggil, asing
  nullptr; skenario `kProcNull`, `kCompileFail` (status 0 +
  info log), `kErrorOnce` (0x0502 lalu 0);
  `glBufferData` nullptr ≠ buffer kosong; pola byte
  `glReadPixels`.
- Tanpa case/klaim: `grep gl_recorder|glrec::` di
  `native/tests/`, `native/cases.inc`, `loader.cpp`,
  `noop.cpp` kosong; satu-satunya `DT_TEST` di header adalah
  komentar "TANPA DT_TEST". Ledger/status tidak disentuh.

## Yang BELUM ada / BELUM TERBUKTI (sebelum klaim apa pun)

1. **Installer GOT belum ditulis** (langkah wave26
   berikutnya): patch fail-closed 74 slot × 2 DSO = 148 dari
   `kEntryPoints` (pola GotPatch wave26/37 / GotSet batch17),
   satu slot absen = gagal total + patch parsial dipulihkan.
   Header ini sendiri tidak mengintersep apa pun.
2. **Belum pernah jalan di perangkat**: perilaku fork child
   dengan 74 halaman GOT RW, mutex/thread di render thread
   asli, dan urutan panggilan fungsi target nyata semuanya
   BELUM TERBUKTI. Smoke host bukan bukti perangkat.
3. **Hash tertunda vertex-attrib (risiko 4 prep) belum ada**:
   pointer CPU `glVertexAttribPointer` masih token `cpu-ptr`
   tanpa hash isi; fungsi yang esensinya mengisi array vertex
   CPU tidak boleh naik hanya dari perekam ini sampai hash
   saat draw berikutnya ada.
4. Batas klaim prep batch18 tetap berlaku penuh: yang
   terbukti nanti hanya "urutan panggilan GL + argumen
   ternormalisasi + efek CPU setara, di bawah skrip query yang
   dinyatakan", ≥2 skenario (sukses + satu gagal relevan),
   flags 0 kedua sisi; bukan bukti hasil render sama.
   Estimasi terbuka 150–350 tetap INFERENSI.
5. `build_apk.sh` hanya `bash -n` + perintah check-nya
   dijalankan manual terhadap DSO yang sudah ada; run build
   penuh berikutnya yang membuktikan ketiga penjaga di jalur
   aslinya (termasuk `--check-rev` atas libdtrev hasil link
   baru).
