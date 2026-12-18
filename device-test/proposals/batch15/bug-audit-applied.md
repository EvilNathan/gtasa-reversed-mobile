# Batch15 host — audit rekomendasi batch14: diterapkan vs ditunda

HEAD `6715210`, 2026-12-19. Host saja (ADB mati): tidak ada commit/push,
`docs/TARGET.md` tidak disentuh, header Renderer/`Automobile.cpp`/
`AEVehicleAudioEntity.cpp`/`Rope.cpp` tidak disentuh, verified tidak
berubah. Sumber: `batch14/format-overflow.md`,
`batch14/f-bucket-renderware-world.md`, `batch14/extern-init.md`.
Kriteria terapkan: bug/kosmetik terbukti disasm/logika, semantik input
valid identik, tanpa bukti perangkat. Sisanya ditunda di bawah.

## Temuan utama: rekomendasi aman batch14 SUDAH diterapkan di HEAD

TERAMATI (`git show HEAD`): commit `6715210` "extern-init kosmetik 17
+ GGS snprintf cap, ctest 1313/1313" sudah menerapkan dua rekomendasi
yang dinyatakan aman oleh proposalnya:

1. **extern-init 17/17** (`extern-init.md`): bentuk blok
   `extern "C" { T x = …; }` di 17 file persis draft. Grep ulang
   `^\s*extern\b[^;]*=[^=]` di `source/` kini hanya menemukan 17
   bentuk blok itu; tidak ada extern-init bentuk lama tersisa.
2. **`MakeValidSaveName` snprintf+cap** (`format-overflow.md` bagian
   1, "aman diterapkan"): `GenericGameStorage.cpp:729/732` kini
   `snprintf` dengan `tmp[0x101]='\0'` saat trunkasi, cap asli
   257+".b" dipertahankan. Persis draft proposal.

Jadi tidak ada sisa fix semantik aman dari ketiga file untuk
diterapkan ulang; menerapkan lagi = duplikasi.

## Diterapkan batch15 ini (komentar saja, 2 file)

Satu-satunya sisa rekomendasi aman: "catatan samping" `extern-init.md`
— komentar basi, integrator boleh membersihkan terpisah. Dua dari
tiga diterapkan (ketiga di header Renderer, ditunda, lihat bawah):

- `source/game/Core/CutsceneCameraFree2.h:66-68`: "only externed
  here" → definisi rev ada di `CutsceneCameraFree2.cpp:9`
  (`extern "C" { float MAX_CUTJUMP_TIME = 32.0f; }`, TERAMATI).
- `source/library/mpg123/L26MpgMisc.h:199-201`: "the test provides
  it" → definisi ada di `L26MpgMisc.cpp:414`, pre-init ke
  `pnts_storage` (TERAMATI).

Perubahan murni komentar; tidak ada kode/simbol/layout berubah.

Verifikasi (TERAMATI):

- Kompilasi host flag `build-host` (`-O3 -DNDEBUG -std=gnu++17
  -Isource -Wall -Wno-invalid-offsetof`): `CutsceneCameraFree2.cpp`,
  `L26MpgMisc.cpp`, `tests/test_cutscene_camera_free2.cpp`,
  `tests/test_lib_l26_mpg123.cpp` — semua exit 0, tanpa warning baru.
- Kompilasi arm64 clang NDK 26.2.11394342
  (`--target=aarch64-linux-android26`) kedua `.cpp` — exit 0.
- `cmake --build build-host --target test_lib_l26_mpg123` lalu run:
  `ALL TESTS PASSED`, exit 0. `test_cutscene_camera_free2` (binary
  prebuilt; target-nya me-link `gtarev` yang sedang diubah worker
  lain, jadi tidak di-rebuild): `all checks passed`, exit 0.
  Perubahan komentar tidak bisa mengubah perilaku binary; bukti
  kompilasi TU+test di atas yang relevan.
- Ctest penuh tidak dijalankan: tree sedang kotor oleh WIP worker
  lain (Renderer/Automobile/AEVehicleAudioEntity), hasil penuh tidak
  akan mencerminkan perubahan ini. Integrator menjalankan ctest
  penuh sebelum commit (AGENTS.md).

## Bukti disasm baru (menutup dua kandidat, tanpa perubahan source)

Binary yang dibaca: `samptest/.../arm64-v8a/libGTASA.so` SHA-256
`ab39a4ce…` — BUKAN target terkunci `12527bfd…` di `docs/TARGET.md`
(kaveat sama seperti batch14; alamat/simbol/ukuran cocok ledger).
Kesamaan di build terkunci INFERENSI kecuali dinyatakan lain.

1. **`CShadowCamera` D1/D2 bukan bare-ret** (`f-bucket…md` baris
   CShadowCamera: "D1/D2 4-byte bare-ret vs rev Destroy (konflik
   ukuran)"). TERAMATI: D1/D2 di `0x6DB124`, ukuran 4, instruksi
   mentah `0x14000001` = `b 0x6DB128` (branch +1 instruksi) tepat ke
   `Destroy()` di `0x6DB128`. Jadi destructor asli tail-call
   `Destroy()` — persis rev `~CShadowCamera() { Destroy(); }`
   (`ShadowCamera.cpp:139`) dan catatan header-nya ("tail-calls
   Destroy()", dari disasm target terkunci). Konflik ukuran
   terjelaskan: 4 byte = satu branch, bukan `ret` (`0xD65F03C0`).
   **Tidak ada bug, tidak ada fix.** (Header Renderer juga memang
   wilayah worker lain di batch ini.)
2. **Rekursi tak berujung `_LoadDataFromWorkBuffer` adalah quirk
   asli** (`format-overflow.md`: INFERENSI, "jangan diperbaiki tanpa
   bukti disassembly bahwa aslinya beda"). TERAMATI disasm
   `0x575588` (llvm-objdump NDK): `chunk = 0xfde8 - pos`
   (65000−pos, `mov w9,#0xfde8; sub w21,w9,w8` di
   `0x575614-0x575618`) lalu `bl 0x575588` rekursi tanpa guard
   terhadap `ms_WorkBufferSize` parsial — identik rev
   `GenericGameStorage.cpp:349-372`. File terpotong memang rekursi
   tak berujung di aslinya. **Jangan di-patch**; ini perilaku asli,
   bukan bug transkripsi.

## Ditunda + alasan

| Item (sumber) | Alasan tunda |
|---|---|
| `OpenFileForReading` snprintf+`return false` saat trunkasi, 3 lokasi (`format-overflow.md` bagian 2) | Hardening penyimpangan, bukan pemulihan perilaku asli: input overflow (UB asli, file mungkin tetap dibuka via `ms_LoadFileName`) menjadi gagal bersih. Proposal sendiri menyerahkan ke integrator + wajib catatan notes ledger (AGENTS.md: penyimpangan dicatat). Bukan keputusan worker host. |
| Rantai PcSave/`strcpy(ms_LoadFileName,name)` snprintf (`format-overflow.md` "sama kelasnya") | Kelas hardening yang sama; menerapkan sebagian = setengah-setengah (peringatan proposal). Satu keputusan integrator bersama item di atas. |
| Count-dari-file tanpa validasi PathFind/Shopping/GameLogic/Zones (`format-overflow.md`) | Perilaku asli ledger `verified`/`reversed`; clamp mengubah semantik + men-desync stream. Proposal: jangan patch atas nama warning. |
| Work-buffer `size>65000` overflow + rekursi chunk parsial | Quirk asli; rekursi kini TERAMATI identik disasm (di atas). |
| Komentar basi ketiga `RwBinFrame.h:64-67` (`frameTKList` "TU-static", sudah global `extern "C"` di `RwFrame.cpp:91`) (`extern-init.md`) | Header Renderer = wilayah worker lain batch ini (file itu sedang diubah di tree). Isi koreksinya jelas; serahkan ke pemilik Renderer/integrator. |
| Alternatif extern-init berbahaya: hapus initializer/`static`/hapus `extern "C"`/flag penyenyap | Ditolak proposal dengan bukti; tidak diterapkan, tidak diusulkan ulang. |
| `INT123_pnts` pre-init vs nol-init asli | Beda perilaku sudah dicatat batch12/14; menyamakan ke nol membuat pengisi rev menulis lewat null. Bukan kosmetik. |
| Seluruh klasifikasi F RenderWare 296 + World/Streaming 201 (`f-bucket…md`) | Pemetaan tier/klaim, bukan rekomendasi fix source. 496/497 sudah terklaim adapter; 1 belum (`CPlayerSkin::RenderFrontendSkinEdit` 0x6D5A64, parsial render frontend hidup) butuh perangkat/GL live — di luar host. Klaim ≠ verified; tidak ada verified naik dari file ini. |
| Tier parsial/tidak (349+25) | Butuh GL-live/file TXD asli/entity hidup/thread — bukti perangkat, ADB mati. |

## Batas

- Disasm batch15 dari build `ab39a4ce…`, bukan target terkunci
  (lihat kaveat di atas); untuk CShadowCamera header rev menyatakan
  tail-call dari disasm terkunci, konsisten dengan temuan ini.
- Tidak ada klaim verified baru; hijau host bukan verified.
- WIP worker lain di tree (Renderer/*, Automobile.cpp,
  AEVehicleAudioEntity.cpp) tidak disentuh dan tidak dinilai.
