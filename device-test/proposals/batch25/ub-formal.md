# Batch25 S9: UB formal sanitizer (Script9Free + mpg123)

HEAD `828ef6c`, host saja, tanpa commit. Basis:
`proposals/batch24/remaining-queue.md` S9 +
`proposals/batch22/asan-ubsan.md` §3 (3 UB formal).
`IKChain` null-this TIDAK diubah (perilaku asli terdokumentasi,
tetap suppression). Verified tidak berubah (host bukan bukti
perangkat). Label TERAMATI / INFERENSI / BELUM TERBUKTI.

## Perubahan (2 file source)

1. `source/game/Core/Script9Free.cpp` — helper baru
   `ZeroField64(base, off)` sesudah template `Field`
   (`memcpy` 8 byte nol), dipakai di 3 situs misaligned
   4-mod-8 (nomor baris sesudah edit):
   - `:1432` `ZeroField64(task, 0x44)` (case 1704, seek entity)
   - `:1631` `ZeroField64(entry, 0x34)` (case 1717, searchlight;
     stride entry `0x98`, kelipatan 8, jadi `0x34` selalu
     4-mod-8 terhadap basis 8-aligned)
   - `:1959` `ZeroField64(task, 0x44)` (case 1762, seek object)

   Situs `Field<uint64>` lain TIDAK disentuh: offset
   `0x38/0x28/0x30/0x568` kelipatan 8 (aligned terhadap basis
   8-aligned dari `operator new`/array). `<cstring>` sudah
   ter-include; tidak ada include baru.

2. `source/library/mpg123/L25MpgParse.cpp:154-157`
   `mpg123_copy_string`: `memcpy` kini di-guard `fill != 0`.
   Saat `fill==0` (`from==nullptr` atau kosong), `text==nullptr`
   dan `mpg123_resize_string(to, 0)` juga menyetel
   `to->p==nullptr`, jadi bentuk lama adalah
   `memcpy(nullptr, nullptr, 0)` — formal UB (nonnull).
   Semantik: 0 byte tersalin di kedua bentuk; `to->fill=0`,
   return 1, tidak berubah.

## Bukti byte-identical / codegen (TERAMATI)

Objek sebelum/sesudah dikompilasi terpisah di
`~/tmp-big/ub25/{before,after}/` (di luar repo):

```
host : g++ -O3 -DNDEBUG -std=c++17 -Isource -c <file>
arm64: NDK 26.2 clang++ --target=aarch64-linux-android26
       -O2 -DNDEBUG -std=c++17 -Isource -c <file>
```

### Script9Free.cpp

- **arm64 (target): objek utuh byte-identical** — `cmp`
  before/after `Script9Free.arm64.o` (53.320 byte) tidak ada
  beda; `llvm-objdump -d` diff hanya baris nama file. Ketiga
  situs tetap satu store 64-bit nol yang sama.
- **host x86-64 -O3: tidak byte-identical, tapi setara.**
  Ukuran objek sama persis (63.984 byte), hanya 1 dari 4 fungsi
  berubah (`ProcessCommands1700To1799`), jumlah instruksi sama
  (2.300 → 2.300, disasm ternormalisasi tanpa alamat/target
  branch). Beda isinya hanya: (a) urutan scheduling store-store
  di sekitar situs (mis. `movq $0,0x44(%rbp)` berpindah posisi,
  store-nya sendiri identik), (b) permutasi slot stack 3 spill
  float (`0x14/0x18/0x1c(%rsp)`) sebagai efek scheduling.
  Tidak ada store yang hilang/bertambah; byte yang ditulis ke
  memori objek sama. Varian formulasi lain yang dicoba
  (`memset` helper, pasangan `Field<uint32>`, `memcpy` inline
  di situs) semuanya juga beda-scheduling di host -O3 dengan
  ukuran sama — jadi beda ini sifat analisis alias
  memcpy-vs-typed-store GCC, bukan pilihan formulasi.
  Host -O2: ukuran 63.952 → 63.944 (−8 byte).
- Kesimpulan: di arsitektur target nol perubahan codegen;
  di host hanya penjadwalan. INFERENSI: tidak ada perubahan
  perilaku teramati di arsitektur mana pun.

### L25MpgParse.cpp (mpg123_copy_string)

Guard memang mengubah codegen fungsi itu sendiri (itu
tujuannya — jalur null tidak lagi memanggil memcpy), jadi
klaimnya bukan byte-identical melainkan terkurung:

- `nm -S` sebelum/sesudah: **hanya** `mpg123_copy_string`
  yang berubah ukuran di antara semua simbol TU
  (host `0xbe → 0xc6`, +8 byte; arm64 `0xb4 → 0xa8`,
  −12 byte — clang membuang jalur null yang kini tak
  terjangkau). Disasm ternormalisasi per fungsi: arm64
  48 fungsi, yang berubah hanya `mpg123_copy_string`
  (45 → 42 instruksi); host 46 fungsi, yang berubah hanya
  `mpg123_copy_string` (64 → 63 instruksi).

## Bukti sanitizer (TERAMATI)

- mpg123: `test_lib_l25_mpg123` dibangun standalone
  `-O1 -g -fsanitize=address,undefined
  -fno-sanitize-recover=all`:
  - source lama: **gagal** —
    `L25MpgParse.cpp:154: runtime error: null pointer passed
    as argument 1, which is declared to never be null`
    (test memang memanggil `mpg123_copy_string(nullptr, …)`).
  - source baru: **lulus penuh** (`all L25 mpg123 tests
    passed`, exit 0, `ASAN_OPTIONS=detect_leaks=0`).
- Script9Free: suite penuh di bawah sanitizer tidak dijalankan
  (butuh lib sanitizer 1.322 TU; itu S3). Bukti pola:
  probe kecil persis pola lama vs `ZeroField64` di buffer
  8-aligned offset `0x44/0x34` di bawah UBSan
  `-fno-sanitize-recover=all`: pola lama
  `Field<uint64>(buf,0x44)=0` → `runtime error: reference
  binding to misaligned address … requires 8 byte alignment`;
  `ZeroField64` kedua offset lulus dan menulis tepat 8 byte
  nol (byte tetangga `0x43/0x4C` tetap `0xFF`). Ditambah objek
  arm64 byte-identical di atas, situs nyata menulis byte yang
  sama tanpa reference misaligned. BELUM TERBUKTI: run
  `test_script9_free` di bawah ASan/UBSan penuh (menunggu S3);
  batch22 mencatat kegagalannya persis kelas alignment ini.

## Uji subset (TERAMATI)

```
cmake --build build-host -j4 --target test_script9_free test_lib_l25_mpg123
./build-host/test_script9_free    # all ok, exit 0
./build-host/test_lib_l25_mpg123  # all L25 mpg123 tests passed, exit 0
```

Kompilasi arm64 kedua file bersih (perintah di atas, tanpa
warning baru yang teramati). Tes host penuh tidak dijalankan
(subset terkait saja, sesuai tugas).

## Yang tidak dikerjakan

- `IKChain` null-this: tidak disentuh (suppression tetap).
- Ledger/`docs/TARGET.md`: tidak diubah. Tanpa commit.
- File kotor lain di tree saat kerja (test_wave19/20,
  decision-package, apply_verified.py) adalah milik worker
  paralel, tidak disentuh slice ini.
