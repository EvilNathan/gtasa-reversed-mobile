# Batch64 LIBRARY — rc check_header, p.verbose, caps{}, arena alc, a0 variadic, derived huff, split per-simbol

HEAD `acce3f9`, verified 15890/18265, library
verified 1698 sisa 410. Input rerun batch63:
batch2 10/29 (dsp 39c/4f), batch3 13/53 (png
45c/6f, jpeg 20c/2f), batch4 23/34 (semua library
PASS), batch5 3/15 (backend/opensl/menu PASS —
INFERENSI opensl batch63 TERBUKTI; gz 21c/4f,
decode 8c/3f, alc 44c/2f, echo0/1/2 crash,
osnv 38c/4f, system 29c/2f, jpeg_huff crash,
markers 37c/3f, comp 30c/3f, vram 29c/1f).
Host saja: tanpa perangkat/commit/push, tanpa
klaim verified. cases.inc perlu regen integrator
(split mengubah registrasi DT_TEST).

## Fix source library (TERAMATI disasm orig)

1. zlib check_header rc (`L47Zlib.cpp`): model
   batch63 salah di mismatch. TERAMATI 0x2b0c84
   `ldr w0,[avail]` lalu get_byte inline menyimpan
   avail-1 tanpa mengubah w0; exit mismatch
   0x2b0d24 tidak menyentuh w0. Jadi rc = avail
   SEBELUM byte mismatch dikonsumsi (kind2
   plain-data orig 10 rev lama 9; kind3 prediksi
   1, kind6/EOF 0 = ferror fixture). Kini capture
   availBefore per iterasi magic; EOF return 0.
2. mpg123 decode verbose (`L21Mpg123.cpp`):
   TERAMATI 0x2dd8c0 verbose dibaca dari +0xb578
   (p.verbose), rev lama mh->verbose +0x93e0
   (cpu_opts). Fixture men-seed 0x93e0=2 sehingga
   rev fprintf broken-frame, orig memset dulu
   (firstFail decode kind1). Kini mh->p.verbose;
   fixture seed +0xb578=2.
3. AND_SystemInitialize caps (`L41AndSystemInput.cpp`):
   caps stack orig tak terinisialisasi (0x31f61c
   sp+0x18 langsung ke nvGetSystemCapabilities,
   memset 0x32c di dalam caps 0x3208a8). Rev
   `_NvSysCaps caps{}` menambah memset 812 ekstra
   (firstFail system @1 orig eglGetDisplay rev
   memset). Kini deklarasi tanpa inisialisasi di
   jalur device; cabang host-hook tetap `{}`.

## Fixture (slice library saja)

4. alc arena (`test_batch5_library.cpp`): node
   LoadedHrtfs dialokasi sesudah fabrikasi backend
   rev 5x0x20 ekstra, offset free beda 0xa0
   (firstFail deinit @14 A+408 vs A+568). Kini
   node+field dialokasi sebelum cabang backend.
5. osnv a0 variadic: Make/Unmake/Swap memanggil
   CallBooleanMethod tanpa argumen; recorder
   membaca residu register (orig -1232775560 vs
   rev 329466694). Kini a0 hanya dicatat untuk
   mid Init (argumen nyata 2, di-register seedJni),
   selain itu `asing`.
6. jpeg huff derived: entropy fillPattern membuat
   dc/ac_derived_tbls (+0x38..0x78) berisi pointer
   pola; make_d_derived_tbl hanya alloc bila null,
   lalu menulis lewat pointer pola -> crash sig11
   kedua sisi. Kini slot derived dinolkan sesudah
   fillPattern.
7. echo diagnostik: device diperbesar 0x180 ->
   0x16220 (pelajaran dspDevice batch53) + kind3
   baru mono pan=0 (hwidth=pi, jalur sederhana
   ComputeAngleGains). Akar crash echo0/1/2 tetap
   BELUM TERBUKTI (layout state/dev/props cocok
   disasm 0x3034f8); kind3 mengisolasi apakah
   crash di jalur rotasi ComputeAngleGains.
8. dsp model basi (`test_batch2_library.cpp`):
   script zero masih mencari `eax out=` sesudah
   dump chanHead batch63 -> failure zero palsu
   (model hilang). Kini `eax chanHead=`.

## Split case + pensiun veto gabungan

Case gabungan lama dipensiunkan, diganti split
per-simbol agar simbol cocok tidak terveto simbol
gagal (apply_verified). Tidak ada veto
pass-vs-nonpass library di batch63 selain
gabungan ini; echo0/1/2/3 + vram0/1 tetap klaim
simbol sama (diagnostik, veto tetap berlaku).

- batch2 dsp 1 -> 4: angle (ComputeAngleGains),
  pan (aluInitPanning), rev (ReverbUpdate),
  eax (EAXVerbProcess).
- batch3 png 1 -> 6: direct, colormap,
  colormapped, andmap (row0-2), composite
  (row3), background (row4-6).
- batch5 15 -> 27: gz chk/des, alc
  clean/deinit/ctx, echo0-3, osnv egl/misc/dbg,
  caps/and, jpeg huff/read/restart/consume/
  comp0/comp1/comp2/vram0/vram1 (backend,
  opensl, menu, decode tetap).
- Catatan jujur: comp1 ToBuffer + comp2 ToFile
  tetap menjalankan CompressScreen internal;
  klaim dipersempit ke simbol luar saja.

## Belum teratasi (BELUM TERBUKTI)

- dsp eax one/64/impulse out beda (chanHead
  rerun batch63 belum terbaca dari firstFail;
  zero kini model benar).
- png colormapped kind1 buffer hash beda
  (processing sudah 0=0), kind lain di belakangnya.
- jpeg raster batch3 beda 1-2 (IDCT), markers
  @31 memcpy256 vs emit80, comp malloc
  1304 vs 152, vram malloc16312 vs memcpy.
- gz sisa failure di luar model rc baru (4 total,
  prediksi chk kind2/3/6; 1 lagi BELUM TERBUKTI).
- Crash echo0/1/2: kind3 diagnostik.

## Potensi klaim (tanpa klaim verified)

- Split membuka simbol yang sebelumnya terveto:
  dsp angle/pan/rev (3), png direct/colormap/
  andmap/composite/background (5), gz destroy,
  alc cleanup/ctx (3), osnv dbg + sebagian
  egl/misc (12), caps, jpeg restart/consume/
  comp sebagian (bila script-nya cocok).
- Fix langsung: check_header, decode_the_frame,
  AND_SystemInitialize, alc_deinit,
  start_pass_huff_decoder berpotensi lolos.

## Compile-check

- NDK aarch64-linux-android26-clang++ -std=c++17
  -fPIC -O2 -fsyntax-only -Wall -Wextra bersih:
  L47Zlib.cpp, L21Mpg123.cpp,
  L41AndSystemInput.cpp, test_batch2/3/5_library.cpp.

## Rerun diminta

batch2, batch3, batch5 apa adanya sesudah regen
cases.inc; batch4 regresi bila integrator mau
(tidak ada perubahan batch4).
