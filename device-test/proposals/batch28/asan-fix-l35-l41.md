# Batch28: fix artefak harness ASan L35 + L41

HEAD `87966e1`, host saja, hanya 2 file test diubah, `source/`
tidak disentuh, tidak commit/push, verified tidak naik. Basis:
`proposals/batch27/asan-rest.md` §2–§3 (0 bug reversed terbukti).

## 1. test_lib_l35_openal — Release dipindah ke akhir main

TERAMATI: blok Gen+`ReleaseALAuxiliaryEffectSlots` semula di
tengah main; sesudahnya test masih memakai ctx untuk State dan
`alDeferUpdatesSOFT`/`alProcessUpdatesSOFT`, padahal Release
(teardown, batch27 §2) membebaskan slot tanpa membersihkan
`ActiveEffectSlots` → Defer menulis `NeedsUpdate` slot yang
sudah bebas (heap-UAF `L35AlHelpers.cpp:1001`).

INFERENSI: CHECK sesudah Release tidak menguji perilaku
sesudah-release yang asli — semuanya menguji state/defer ctx
yang masih hidup (enable/doppler/string/Defer-Process tanpa
slot aktif). Jadi fixture baru tidak perlu; cukup urutan:
blok Gen+Release dipindah utuh ke akhir main, sesudah semua
pemakaian ctx, dengan komentar alasan di lokasi lama dan baru.
Satu assert ditambah sebelum Release
(`ActiveEffectSlotCount == 1`) untuk mengunci prasyarat yang
dulu memicu UAF; assert lama
(`EffectSlotMap.array[0].value == nullptr`) dipertahankan.
`ResetUIntMap` sesudah Release dipertahankan sebagai cleanup
fixture (membebaskan array map, tidak menyentuh slot bebas).

## 2. test_lib_l41_os_android — callback baca payload per tipe

TERAMATI: kedua hook perekam membaca `v[0],v[1],v[2]` untuk
semua event. Payload asli per tipe di
`L41AndSystemInput.cpp`: keyboard lib 1/2 = `int ev[2]`
{kk,ch} (batch27 §3: disasm asli tepat 2 int, tidak ada int
ketiga); tombol gamepad lib 6/7 dan koneksi gamepad app 5 =
`int ev[3]`; visibilitas keyboard app 10 = `int ev` tunggal.
Jadi over-read bukan hanya `v[2]` keyboard — app 10 juga
over-read `v[1]`. Membatasi semua callback ke 2 int akan
tetap over-read app 10 dan membuang cakupan CHECK field
ketiga app 5 (`appEv[0][3] == 1`).

Fix: helper `record(out,t,p,n)` membaca tepat n int sesuai
tipe (lib 6/7→3, lib 1/2→2, selainnya 1; app 5→3, selainnya
1); elemen vektor di luar payload diisi 0 tanpa dibaca dari
event, sehingga indeks semua CHECK lama tidak berubah.

## Verifikasi

TERAMATI: `cmake --build build-host -j4 --target
test_lib_l35_openal test_lib_l41_os_android` sukses;
`./build-host/test_lib_l35_openal` → `L35 OK decRef=65`,
rc 0; `./build-host/test_lib_l41_os_android` →
`test_lib_l41_os_android OK`, rc 0. Ctest penuh tidak
dijalankan sesuai batas tugas.

BELUM TERBUKTI: rerun ASan (termasuk link GNU ld untuk L41,
satu-satunya link yang memperlihatkan over-read itu per
batch27 §3) belum dilakukan di slice ini; hilangnya temuan
disimpulkan dari jalur kode di atas (INFERENSI), bukan dari
run sanitizer baru.

## Sisa risiko

- INFERENSI: ukuran payload gamepad/visibilitas diambil dari
  source rev `L41AndSystemInput.cpp`, bukan disasm baru;
  hanya keyboard 2 int yang terbukti disasm (batch27 §3).
  Tipe event tak dikenal di masa depan dibaca 1 int (aman
  dari over-read, tapi field tambahannya tidak tercatat
  sampai tabel ukuran diperbarui).
- L35: `ActiveEffectSlots` sesudah Release tetap menunjuk
  slot bebas (quirk asli setia, batch27 §2); test sekarang
  tidak memakainya lagi, tetapi kode lain yang memakai ctx
  sesudah Release akan tetap UAF — itu perilaku asli, bukan
  untuk di-fix di source.
