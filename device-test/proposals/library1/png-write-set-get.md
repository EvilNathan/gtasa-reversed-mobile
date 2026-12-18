# Proposal adapter A/B — LIBPNG WRITE + SET/GET (worker 2/10, library1)

Status: DRAFT proposal. Belum diintegrasikan, belum dijalankan di perangkat.
Klaim di bawah: TERAMATI = dari ledger/source/adapter yang dibaca;
INFERENSI = turunan logika; BELUM TERBUKTI = butuh run perangkat.

## 1. Cakupan ledger (TERAMATI, `ledger/functions-arm64.csv`)

libpng total 438 = 196 `verified` + 242 `reversed` (notes
`source/library/libpng/…`). Chunk tugas ini:

| File | Total | Verified | Reversed (belum) |
|---|---:|---:|---:|
| `L16PngWrite.cpp` | 40 | 0 | **40** |
| `L15PngSet.cpp` | 41 | 41 | 0 |
| `L13PngGet.cpp` | 65 | 65 | 0 |

Jadi pekerjaan status baru hanya 40 fungsi L16. L15/L13 sudah verified
lewat `test_lib2.cpp` (`png_get_fields`, `png_get_chunks`,
`png_set_fields`, `png_set_alloc`: struct 0x520/0x168 di-seed identik,
pointer sentinel bersama, alokasi dibandingkan isinya dengan pointer
di-mask, flag benign/app-warning `0x700000` di `png+0x168` agar jalur
error tidak abort). Set→get roundtrip di proposal ini adalah bukti
integrasi + penggerak jalur write, **bukan** klaim verified baru untuk
L15/L13; simbol set/get tidak didaftarkan ulang di `DT_TEST` draft.

### Tumpang tindih wave15 (TERAMATI, file belum ter-commit)

`device-test/native/tests/test_wave15_lib.cpp` (in-flight, untracked saat
proposal ini ditulis; `RESULTS.md` terakhir wave13) sudah mendaftarkan
24 dari 40 fungsi L16: `png_write_info_before_PLTE`,
`write_unknown_chunks`, `png_write_info`, `png_write_end`,
`png_convert_from_time_t`, `png_create_write_struct{,_2}`,
`png_write_rows/row/image`, `png_set_flush`, `png_write_flush`,
`png_destroy_write_struct`, `png_set_filter`, 7 setter kompresi
(level/mem/strategy/window/method + text level/strategy),
`png_set_write_status_fn`, `png_set_write_user_transform_fn`,
`png_write_png`. Draft di folder ini **melengkapi 16 yang belum ada**
dan memperkuat perbandingan encode (lihat §3), bukan menduplikasi 24 itu:

`png_convert_from_struct_tm`, `png_set_filter_heuristics{,_fixed}`,
`png_set_text_compression_{mem_level,window_bits,method}`,
`png_image_write_{to_memory,init,memory,to_stdio,main,to_file}`,
`image_memory_{write,flush}`, `png_write_image_{16bit,8bit}`.

Koordinator: bila wave15 lolos, 24 simbol itu naik dari sana; draft ini
menargetkan sisa 16 + kasus encode/error yang lebih ketat untuk
simbol pipeline yang sama (varian tambahan, pola wave9–13: simbol
verified bila ada varian yang lolos).

## 2. Klasifikasi 40 fungsi L16

Definisi: **langsung** = A/B dengan struct seed/capture IO, deterministik,
tanpa pipeline encode penuh. **Parsial** = bisa A/B tetapi butuh struct
asli hasil create, pipeline encode, filesystem, atau bergantung
transitif pada chunk belum-verified (L17 chunk writer/filter/compress,
L12 create/destroy info, L18 error/safe_execute, L20 set_write_fn/flush;
semuanya `reversed` per ledger) — bukti tetap sah untuk simbol yang
dipanggil langsung, tetapi kegagalan bisa berasal dari dependensi.
**Tidak bisa** = tidak ada jalur A/B yang aman/bermakna.

### Bisa langsung — 20

| Fungsi | Cara |
|---|---|
| `png_convert_from_struct_tm` | `tm` seed (termasuk nilai liar: tahun<1900, bulan 0/11, detik 60/61) → bandingkan `png_time` 8 byte |
| `png_convert_from_time_t` | epoch valid saja (0, negatif pra-1970, 2^31±, 2100) → `png_time`; lihat risiko gmtime NULL §5 |
| `png_set_flush` | seed struct; nrows negatif→0; NULL png |
| `png_set_filter` | seed: `row_buf==NULL` dan `row_buf` terisi (alokasi `filtered_row{,2}` dibandingkan null-ness + byte `do_filter`); method invalid → error capture; filters 5/6/7 → app_error capture |
| `png_set_filter_heuristics{,_fixed}` | bare `ret` 4 byte (TERAMATI di source): panggil NULL/seed, struct tidak berubah |
| 10 setter kompresi (`png_set_compression_{level,mem_level,strategy,window_bits,method}` + `png_set_text_compression_*`) | seed struct + warning capture; window_bits clamp 8..15, method≠8 warning tapi tetap disimpan (quirk); NULL png |
| `png_set_write_status_fn` | seed; fn pointer sama di kedua sisi (sentinel adapter) |
| `png_set_write_user_transform_fn` | seed; cek `transformations |= 0x100000` |
| `image_memory_write` | seed png `io_ptr`→control 0x58; tulis bertahap, buffer penuh (hanya hitung), overflow → error capture |
| `image_memory_flush` | bare `ret`; NULL/seed |

### Parsial — 20

| Fungsi | Alasan parsial |
|---|---|
| `png_create_write_struct{,_2}` | alokasi asli kedua sisi; bandingkan field dengan mask pointer beda-sisi (write/flush default, zalloc/zfree, mem fn); versi salah → NULL + warning; transitif L12 `png_create_png_struct` |
| `png_destroy_write_struct` | create asli lalu destroy; cek pointer di-null-kan, destroy ganda/NULL; transitif L12/L17/L20 |
| `png_write_info_before_PLTE`, `png_write_info`, `write_unknown_chunks`, `png_write_end` | capture IO; isi chunk ditulis L17 (belum verified); urutan/supresi chunk adalah logika L16 yang diuji |
| `png_write_row`, `png_write_rows`, `png_write_image`, `png_write_png`, `png_write_flush` | pipeline penuh: L17 start/find_filter/finish/compress_IDAT + deflate platform (lihat §3); interlace Adam7, transformasi, status fn |
| `png_image_write_init` | alokasi control 0x30 + info; opaque pointer di-mask, `for_write` dicek; transitif L12/L18 |
| `png_image_write_to_memory`, `png_image_write_memory`, `png_image_write_main` | API sederhana format 0x01 alpha/0x02 colour/0x04 linear/0x08 colormap/0x10 BGR/0x20 alpha-first; control 0x58 sebagian INFERENSI layout |
| `png_image_write_to_stdio` | `tmpfile()` kedua sisi, baca balik byte |
| `png_image_write_to_file` | butuh path writable: direktori eksternal app (`/sdcard/Android/data/com.evilnathan.gtasareversed.test/files/`, dari README device-test) + nama unik per sisi, baca balik lalu `remove`; asumsi path = risiko |
| `png_write_image_16bit`, `png_write_image_8bit` | control seed + `png_write_row` transitif; konversi gamma memakai tabel `png_sRGB_base/delta` yang **tidak terdefinisi di reversed** — ter-resolve dari dynsym original (TERAMATI: tidak ada di `build/stubs.S` maupun `defined.txt`), jadi tabelnya sendiri tidak teruji |

### Tidak bisa — 0

Tidak ada fungsi L16 yang mustahil di-A/B. Sub-jalur yang sengaja
**dikeluarkan** (bukan kegagalan): `png_convert_from_time_t` dengan
epoch di luar rentang `gmtime` (deref NULL, crash kedua sisi —
tidak membuktikan apa-apa), `png_write_row` tanpa `png_write_info`
selain sebagai kasus error terkontrol, stride raksasa pada jalur
konversi 16/8-bit (quirk truncasi `row_step` 16-bit TERAMATI di source;
uji hanya stride wajar + satu stride negatif kecil), dan OOM paksa.

## 3. Perbandingan encode: byte, chunk, CRC (inti risiko)

TERAMATI dari `test_lib_compress.cpp`: deflate reversed mendelegasikan
ke zlib platform, jadi **byte terkompresi boleh beda sah** dari original
1.1.3. Konsekuensi untuk PNG:

- Jangan `memcmp` seluruh file PNG pada level kompresi default/1/6/9.
  IDAT, zTXt, iTXt terkompresi, dan profil iCCP akan beda byte
  walau piksel/teks sama. Ini bukan bug reversed.
- Level 0 (stored) *mungkin* byte-identik (wave15 memakai ini), tetapi
  batas blok stored/pecahan IDAT bergantung `zbuffer_size` dan
  implementasi deflate — BELUM TERBUKTI identik; jangan jadikan syarat
  lolos. Perlakukan sama seperti level lain.
- Perbandingan yang benar (diimplementasikan di draft `.cpp`):
  1. signature 8 byte identik;
  2. urutan tipe chunk identik persis (ini menguji logika
     `png_write_info{,_before_PLTE}`/`png_write_end`: urutan,
     supresi gAMA/cHRM/sRGB/iCCP oleh flag `field_7e`+valid bits,
     lokasi unknown chunk 1/2/8, tIME sekali saja, teks -1→-3/-2);
  3. CRC32 tiap chunk dihitung ulang oleh adapter (tabel sendiri)
     dan harus cocok dengan CRC tersimpan di **kedua** sisi;
  4. payload chunk tak-terkompresi (IHDR, PLTE, tRNS, gAMA, cHRM,
     sRGB, sBIT, bKGD, hIST, pHYs, oFFs, tIME, eXIf, sPLT, pCAL,
     sCAL, tEXt, unknown) byte-identik antar sisi;
  5. IDAT digabung lalu di-inflate silang (`uncompress` sisi lawan,
     pola cross-roundtrip zlib yang sudah ada): scanline terfilter
     harus byte-identik — ini membuktikan pilihan filter + piksel sama
     tanpa menuntut byte deflate sama;
  6. zTXt/iCCP: prefix (key/nama + metode) identik, sisa di-inflate
     dan dibandingkan; iTXt tak-terkompresi dibandingkan utuh.
- Panjang total/IDAT hanya dicatat (near-miss), tidak menggagalkan.

Kasus encode draft: RGBA8 13×7 acak deterministik (rng framework),
gray8, palette8+PLTE/tRNS/hIST, RGB16, interlace=1, filter
`png_set_filter` varian, level 0/1/6/9, `png_write_rows` vs
`png_write_image` vs `png_write_png`, flush di tengah
(`png_set_flush`+`png_write_flush`, hitung flush callback).

## 4. Set → encode → get roundtrip + error path

Fixture per sisi: `png_create_write_struct("1.6.34", error_ptr,
err_fn, warn_fn)` (versi lain → NULL, TERAMATI `kLibpngVer`),
`png_create_info_struct`, `png_set_write_fn` capture adapter,
error_fn adapter yang mencatat pesan lalu `longjmp` ke `jmp_buf`
adapter (wajib: `png_error` memanggil error_fn lalu `png_longjmp`;
error_fn yang return tanpa jmp_buf terpasang = abort). Pola sama
dengan `PngSide` wave15.

- Minimal per chunk (hindari supresi): IHDR saja; +PLTE/tRNS
  (palette); +gAMA; +cHRM; +sRGB; +iCCP; +tEXt/zTXt/iTXt;
  lalu kitchen-sink. Sesudah `png_set_*`, baca balik `png_get_*`
  (IHDR/PLTE/tRNS/gAMA/cHRM/sRGB/iCCP/text) dan bandingkan antar sisi
  (pointer hasil get dibandingkan isinya, bukan alamatnya).
  Catatan: `png_set_sRGB` sesudah gAMA/cHRM mengubah flag colorspace;
  urutan set menentukan chunk yang benar-benar ditulis — bandingkan
  urutan chunk hasil encode, jangan asumsikan semua chunk muncul.
- Text compression: -1=tEXt, 0=zTXt, 1=iTXt, 2=iTXt terkompresi
  (TERAMATI `WriteTextEntries` L16; `png_set_text_2` menolak di luar
  -1..2). Nilai -2/-3 = sudah ditulis, dilewati saat write.
- Error parameter invalid (fresh fixture per sub-kasus, bandingkan
  pesan error + jumlah warning + prefix capture):
  `png_set_IHDR` combo invalid (bit_depth/color_type/interlace),
  `png_set_PLTE` num>256, `png_set_tRNS` num_trans>num_palette,
  `png_write_info` color_type 3 tanpa PLTE, `png_write_row` sebelum
  `png_write_info`, `png_write_end` tanpa IDAT, `png_set_filter`
  method invalid, `png_create_write_struct` versi salah,
  `png_image_write_to_memory` version≠1 / buffer NULL /
  memory_bytes NULL / stride terlalu kecil / colormap NULL /
  format bit tak dikenal. Sebagian error ini `png_app_error`/
  benign (tidak longjmp) tergantung flag — catat perilaku apa adanya
  per sisi, jangan paksa simetris di adapter.

## 5. Risiko / catatan integrasi

1. **Transitif belum-verified**: kegagalan kasus pipeline bisa dari
   L17/L12/L18/L20, bukan L16. Split kasus per entry (pola wave5+)
   agar satu crash tidak memblokir 16 simbol; daftarkan hanya simbol
   yang dipanggil langsung di tiap `DT_TEST`.
2. **Byte deflate beda sah** (§3) — risiko false-fail terbesar bila
   koordinator memakai memcmp file utuh dari wave15 pada level 0
   tanpa verifikasi batas blok stored.
3. **Tabel sRGB dari original**: jalur 16→8-bit lolos tidak
   membuktikan tabel reversed (tidak ada); catat sebagai data
   eksternal, bukan verified.
4. **Layout INFERENSI**: `png_image` 0x68, control 0x58/0x30,
   `field_7c/7e`, offset usr_bit_depth 0x2a1/usr_channels 0x2a4
   (L16) vs bit_depth 0x2a0/channels 0x2a3 (L17/L20) — nama beda,
   offset konsisten untuk field usr_*; draft hanya memakai offset
   yang TERAMATI di header.
5. **Mutasi quirk**: `png_write_info` membalik `trans_alpha` in-place
   bila INVERT_ALPHA + palette; teks compression berubah -1→-3/0,1,2→-2.
   Fixture harus fresh per sisi (jangan share array input yang
   dimutasi), dan encode kedua dari info yang sama tidak identik.
6. **`png_convert_from_time_t`** deref hasil `gmtime` tanpa cek
   (TERAMATI); batasi epoch ke rentang aman kedua sisi.
7. **Filesystem** `png_image_write_to_file`: path eksternal app
   diasumsikan writable; bila tidak, kedua sisi gagal simetris dan
   jalur sukses tetap BELUM TERBUKTI (parsial jujur).
8. **Warning capture**: warning_fn di `png+0x120`, error_fn `+0x118`,
   error_ptr `+0x128` (TERAMATI L12/L18 header) untuk struct seed;
   untuk struct asli pasang lewat argumen create.
9. Draft `.cpp` di folder ini memakai include
   `../../native/framework.h`; saat integrasi ke `native/tests/`
   ubah ke `../framework.h`. Syntax-check host
   (`g++ -std=c++17 -fsyntax-only`) lolos dengan warning minor saja;
   belum dikompilasi arm64/dijalankan di perangkat oleh worker ini,
   jadi perilaku runtime draft BELUM TERBUKTI. Satu catatan jujur di
   draft: `png_write_image_{16bit,8bit}` baru terpicu transitif lewat
   `png_image_write_main`, belum dipanggil langsung — koordinator
   harus menambah panggilan control-seed atau melepas keduanya dari
   daftar `DT_TEST` kasus itu sebelum klaim verified.

## 6. Ringkasan angka

- Chunk: 146 fungsi (L16 40 + L15 41 + L13 65); belum-verified 40,
  semuanya L16.
- Klasifikasi L16: **20 langsung, 20 parsial, 0 tidak-bisa**.
- Wave15 in-flight sudah mendaftarkan 24/40; draft ini menargetkan
  16 sisanya + encode chunk/CRC/inflate + error path yang lebih ketat.
- Potensi verified baru bila semua lolos: +40 libpng (196→236 dari 438),
  dengan catatan transitif §5.1 dan tabel sRGB §5.3.
