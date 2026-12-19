# Draft S7 langkah 2a — global bersama ScriptParams + orig-only platform/save

**Status: DRAFT, BELUM DITERAPKAN.** Worker batch26, HEAD `8ca9e6d`.
Tidak ada adapter/source diubah. Sumber: `batch24/remaining-queue.md`
§S7 + `batch21/a2-hud-platform-rw.md` §2.2.3/§4 langkah 2/§5.
Semua estimasi hasil BELUM TERBUKTI; draft ini tebakan pra-run yang
sengaja disimpan terpisah agar siap tempel sesudah hasil `_w`/s19,
bukan integrasi sekarang.

## Pemicu aktivasi (jangan tempel sebelum salah satu terbukti)

1. Run `_w` platform/save menunjukkan fail/crash yang berubah menurut
   urutan case, atau diff hanya di lane global (ScriptParams/tabel
   bersama), atau
2. simbol script/save tetap never-pass sesudah `_w` dan triase run
   menunjuk state bersama, bukan seeding lane (§2.2.1–2 batch21).

Bila `_w` meluluskan klaster ini apa adanya, draft ini diarsipkan —
menambah reset sesudah pass hanya menambah sebab false-fail.

## Keadaan di HEAD ini (TERAMATI, baca kode)

- `test_wave15_save.cpp`: pola seed→orig→snapshot→seed ulang→rev
  **sudah ada** untuk `kGlobs` (`seedGlobals(origSide)` per sisi,
  `snapshotGlobals(origSide)`, banding `globSnap` o vs r).
  `_Z12ScriptParams` (0x200, seed 118, snap=true) dan `_Z8ThePaths`
  (0x4CA8, seed 118) sudah masuk daftar — **tetapi** seed ≥100 hanya
  dijalankan bila `g_variant` (`_v`/`_w`); di mode base keduanya
  tidak di-seed dan tidak di-snapshot (`snapshotGlobals` melewati
  seed ≥100 tanpa variant). Header file masih menyatakan global
  orig-only di luar daftar reset (contoh ScriptParams) dibagi antar
  sisi — untuk mode base itu masih benar secara efektif.
- `installGlobals`/`runEntry` platform: pointer yang hilang di satu
  sisi di-fallback ke salinan sisi lain (`if (!g.po) g.po = g.pr;`)
  → satu salinan bersama; restore hanya menulis salinan kedua bila
  pointer berbeda. Ini benar untuk global bersama, tapi berarti
  mutasi orig terlihat rev bila seed per sisi tidak jalan.
- `test_wave15_platform.cpp`: `kZeroGlobs` (variant) + `kMode2Globs`
  (`_w`) di-save/zero/restore per sisi dengan pola yang sama;
  Shopping prices/StreamingArray sebagian sudah masuk
  (`ms_prices`, `StreamingArray`, `NumPlayBackFiles`).
  Yang belum terdaftar menurut header platform: tabel HID/keyboard,
  flag OSWrapper, sign-in state — state urutan bersama.
- Ukuran/nama di atas dikutip dari kode adapter HEAD ini, bukan
  diverifikasi ulang ke DWARF oleh worker ini.

## Draft patch (tempel hanya sesudah pemicu; varian baru, base utuh)

Prinsip: jangan ubah perilaku mode base/`_v`/`_w` yang sudah/sedang
di-run. Tambah mode/varian berikutnya (mis. `_x` save, mode 3
platform — nama final keputusan integrator) yang mengaktifkan
reset global bersama untuk **semua** mode di varian itu saja.

```cpp
// DRAFT save (test_wave15_save.cpp), varian baru g_mode >= 3:
// 1) ScriptParams + ThePaths ikut di-seed/di-snapshot di varian ini
//    walau tanpa g_variant lama: longgarkan gerbang seed>=100
//    khusus seed 118 menjadi (g_variant || g_mode >= 3), di
//    seedGlobals() DAN snapshotGlobals() (dua tempat, harus sama;
//    gerbang yang tidak sinkron = snapshot membandingkan sisa).
// 2) Inventaris orig-only: sebelum tempel, daftar global yang
//    diakses badan script/save tapi tidak ada di kGlobs (nm kedua
//    .so, selisih simbol data; ukuran dari DWARF/ledger, JANGAN
//    tebak). Tiap baris baru masuk kGlobs dengan seed 118 (zero)
//    atau seed khusus bila nol bukan state sah (sentinel -1 pola
//    _w), snap=true.
//    {"<sym-orig-only>", <size-DWARF>, 118, true},
// 3) Global bersama satu salinan (po == pr sesudah fallback):
//    seed ulang WAJIB sebelum sisi rev (sudah pola seedGlobals
//    per sisi) dan snapshot diambil per sisi sebelum seed ulang
//    berikutnya. Tambahkan crumb("shared-glob", sym) sekali per
//    entry agar log run menandai entry yang menyentuh salinan
//    bersama — hasil entry itu wajib notes di ledger.

// DRAFT platform (test_wave15_platform.cpp), mode baru g_mode >= 3:
// kSharedGlobs[] pola ZeroGlob untuk tabel HID/keyboard, flag
// OSWrapper, sign-in state (nama+ukuran dari nm/DWARF saat tempel,
// bukan dari draft ini). Save sekali, zero sebelum tiap sisi,
// snapshot sesudah tiap sisi, banding snapshot o vs r, restore
// sesudah entry. Mutex game-service/TLS TIDAK ikut pola ini:
// AND_OnSignIn* dan OS_ThreadSetValue/GetValue tetap perlakuan
// khusus yang sudah ada (mutex fabrikasi, TLS proses bersama) —
// me-reset-nya mengukur fixture, bukan kode (batch21 §2.2.4).
```

## Yang sengaja tidak di-draft

- Mengaktifkan seed 118 di mode base: mengubah case yang riwayat
  run-nya sudah tercatat dan bisa menggeser vonis lama.
- Fabrikasi JNIEnv untuk keluarga OSWrapper/sign-in (gerbang
  infra-cd; batch21 §2.2.4).
- Fix kandidat §3 batch21 (CTask::CreateTask static-vs-member,
  ptrLike GxtCharToAsciiForSaveLoad) — itu diskriminasi run,
  bukan seeding.

## Verifikasi wajib sebelum tempel

1. `nm` kedua library: pastikan tiap nama global ada di sisi yang
   diklaim; catat mana yang benar-benar satu salinan bersama
   (fallback po==pr) vs dua salinan.
2. Ukuran tiap global dari DWARF/header reversed, cocokkan dengan
   ukuran di kGlobs/kZeroGlobs yang sudah ada; selisih = berhenti,
   jangan tempel dengan ukuran tebakan (pelajaran overlap modul
   RW batch21 §2.3.2 berlaku umum).
3. Host build + ctest hijau; case base/`_v`/`_w` tidak berubah
   (diff hanya menambah varian).
4. Sesudah run: simbol yang naik lewat varian ini dicatat di notes
   ledger sebagai reset-global-bersama; pass tidak membuktikan
   perilaku di state urutan hidup.

## Risiko

False-fail baru bila nol bukan state sah untuk global yang
ditambah (sentinel/pointer wajib); false-pass bila reset menghapus
mutasi yang seharusnya dibandingkan — karena itu snapshot per sisi
wajib dibandingkan, bukan hanya di-seed. INFERENSI: payoff terbesar
adalah interpretabilitas (hasil per simbol bisa ditafsirkan),
bukan jumlah pass.
