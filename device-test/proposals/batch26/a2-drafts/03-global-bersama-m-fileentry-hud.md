# Draft S7 langkah 2c — global bersama `m_FileEntry` HUD (AssignImage)

**Status: DRAFT, BELUM DITERAPKAN.** Worker batch26, HEAD `8ca9e6d`.
Tidak ada adapter/source diubah. Sumber: `batch24/remaining-queue.md`
§S7 + `batch21/a2-hud-platform-rw.md` §2.1.5/§3/§4 langkah 2/§5.
Akar diff AssignImage BELUM TERBUKTI; draft ini alat diskriminasi,
bukan fix.

## Pemicu aktivasi

Run HUD `_z` (mode-5, 214 case) selesai dan salah satu dari:

1. `CWidgetListShop::AssignImage`/`AssignImages` masih fail di lane
   rectUVs (diff historis @438/@726), atau
2. hasil AssignImage berubah menurut urutan case / case sebelumnya.

Bila `_z` meluluskan AssignImage apa adanya, draft ini diarsipkan
dan mask ItemData `_z` tetap wajib dicatat di notes klaim
(§3 batch21) — jangan tambah reset di atas pass.

## Keadaan di HEAD ini (TERAMATI, baca kode + header fixture)

- `test_wave15_hud.cpp`: `_ZN15CWidgetListShop11m_FileEntryE`
  terdaftar seed 16 (mode-3 `_x` ke atas), seed-only
  (snap=false), ukuran terdaftar `0x580` dengan komentar eksplisit
  "Only the first entries are claimed (size < real array)".
- Seed yang ada: 16 entry pertama, stride `0x58`, nama `"test"` di
  +0x00 dan +0x20, float 0/1/1/0 di +0x40..+0x4C, byte
  255×4 di +0x50..+0x53 (lane match item `"test"`).
- Di luar 16 entry itu, isi array adalah static bersama antar sisi
  dan antar case: mutasi orig (atau sisa case sebelumnya) terlihat
  rev. Header r17/r18 menyatakan akar diff @438/@726 BELUM
  TERBUKTI dan kandidatnya persis state bersama ini.
- Ukuran array sebenarnya **tidak** diketahui worker ini; `0x580`
  = 16×0x58 adalah batas seed sekarang, bukan ukuran array.

## Draft patch (varian baru di atas `_z`; `_z` sendiri utuh)

```cpp
// DRAFT HUD (test_wave15_hud.cpp), mode baru (mis. mode 6) saja:
// 1) Ukuran penuh m_FileEntry dari DWARF/nm saat tempel:
//    kFileEntryBytes = <DWARF>. Bila ukuran penuh tidak bisa
//    dibuktikan, BERHENTI: me-reset 0x580 saja tidak menjawab
//    pertanyaan entry[16..] dan hanya mengulang seed _x.
// 2) Daftarkan ukuran penuh sebagai seed-only mode baru, lalu
//    seed per sisi SEBELUM tiap panggilan (pola seedGlobals
//    per sisi yang sudah ada), bukan sekali per case:
//      seedFileEntry(side):
//        memset(entry, 0, kFileEntryBytes);
//        for j in 0..15: entry[j] = pola "test" yang sudah ada
//                        (stride 0x58, lane sama persis);
//        // entry[16..] nol deterministik kedua sisi.
//      callOrig(); snapO = snapshot(entry, kFileEntryBytes);
//      seedFileEntry(rev);           // seed ulang wajib
//      callRev();  snapR = snapshot(entry, kFileEntryBytes);
//      expectEq(snapO, snapR);       // termasuk entry[16..]:
//                                    // mutasi di luar 16 entry
//                                    // adalah bukti, bukan noise
// 3) Restore isi proses sesudah entry (save sekali di awal case),
//    pola restoreGlobals yang sudah ada, agar case berikutnya
//    tidak mewarisi seed draft ini.
// 4) Varian sweep kedua (hanya bila varian nol masih fail):
//    entry[16..] diisi pola "test" yang sama sampai penuh.
//    Nol vs terisi membedakan "badan membaca entry jauh" dari
//    "badan menulis entry jauh"; satu dimensi per varian.
```

Interpretasi hasil (tulis di triase run, bukan di kode): fail
hilang sesudah seed ulang per sisi → akar state bersama terbukti,
bukan source. Fail tetap di lane sama sesudah seed identik →
kandidat deviasi nyata AssignImage, naik ke §3 batch21 untuk
cek disasm. Fail pindah lane → seed baru membuka jalur lain;
jangan mask, catat apa adanya.

## Yang sengaja tidak di-draft

- Mask byte rectUVs/ItemData tambahan: mask `_z` yang sudah ada
  saja wajib notes; mask baru menyembunyikan diskriminasi yang
  draft ini buat.
- Mengubah seed 16 entry yang sudah ada di `_x`/`_y`/`_z`.
- Fix source AssignImage sebelum hasil diskriminasi ini.

## Verifikasi wajib sebelum tempel

1. Ukuran penuh + stride entry dari DWARF/header reversed
   (`CWidgetListShop`), cocokkan stride 0x58 yang dipakai seed.
2. `nm`: satu salinan bersama atau dua (orig/rev)? Pola seed
   ulang di atas mengasumsikan bersama; bila dua salinan, seed
   per sisi tetap benar tapi restore per sisi wajib terpisah.
3. Host build + ctest hijau; mode ≤5 tidak berubah.
4. Notes ledger bila simbol naik lewat varian ini: seed
   m_FileEntry penuh + snapshot entry[16..].

## Risiko

Array penuh bisa jauh lebih besar dari 0x580; snapshot per entry
menambah biaya case tapi kecil. Risiko utama: nol di entry[16..]
bukan state sah (mis. badan mengasumsikan entry terisi hasil
Load) → crash baru; varian sweep terisi adalah pembandingnya,
dan crash di varian nol saja bukan bukti deviasi.
