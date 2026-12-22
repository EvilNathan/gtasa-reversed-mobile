# Batch65 LIBRARY — alloc_large coef, warn 122, ntom floor, rc refill, env-null, texel 5551, split jpeg

HEAD `5343bed`, library verified 1718/2108 sisa 390.
Input rerun batch64: batch2 dsp_eax 16c/3f (angle/
pan/rev PASS); batch3 png_colormapped 23c/4f,
png_andmap 20c/2f, jpeg raster 20c/2f (direct/
colormap/composite/background PASS); batch4
library semua PASS; batch5 gz_chk 16c/3f, decode
8c/3f, alc_deinit 38c/2f, echo0-3 crash sig11,
osnv_misc 34c/2f, and 27c/2f, jpeg_huff 29c/1f,
jpeg_read 31c/3f, jpeg_comp0/1/2 masing-masing 1f,
jpeg_vram1 28c/1f (gz_des, alc_clean/ctx, backend,
opensl, osnv_egl/dbg, caps, menu, jpeg_restart/
consume/vram0 PASS).
Host saja: tanpa perangkat/build/commit/push, tanpa
klaim verified. cases.inc perlu regen integrator
(DT_TEST baru echo4 + jpeg_mcu).

## Fix source library (TERAMATI disasm orig)

1. jpeg coef buffer alloc_large (`L09Jpeg.cpp`
   jinit_c_coef_controller): TERAMATI 0x563168
   cabang need_full_buffer=false memakai vtable
   mem+0x8 = alloc_large, ukuran 10*sizeof(JBLOCK)
   =1280, malloc 1304 persis orig comp0/1/2.
   Rev lama alloc_small (dari pool, tanpa malloc
   1304). Kini alloc_large. Klaim comp1/comp2
   tetap dipersempit simbol luar (CompressScreen
   internal).
2. jpeg huff code 122 warning (`L09Jpeg.cpp`
   start_pass_huff_decoder): TERAMATI 0x56d2d8
   Ss/Se/Ah/Al tak standar -> msg_code=122,
   emit_message(-1), LANJUT loop derived table.
   Rev lama ErrExit1 (error_exit longjmp).
   Kini TraceMs1(-1,122,0) lalu lanjut.
3. jpeg get_dht alloc hanya bila null
   (`L07Jpeg.cpp`): TERAMATI 0x56f5f4 cbnz
   melewati alloc bila slot huff terisi; tabel
   lama dipakai ulang. Komentar rev lama "always
   allocate fresh" salah. Kini if (*htblptr==null).
4. jpeg vram bytes_in_buffer (`L07Jpeg.cpp`
   JPegDecompressToVramFromBuffer): orig tak
   menginisialisasi bytes_in_buffer (stack
   garbage cukup besar, tak fill dulu). Rev lama
   =0 memicu BufferFillInputBuffer, memcpy
   204800 ekstra @3 vram1. Kini
   =sizeof(jpegBuffer) (0x32000, seluruh buffer
   baru di-memcpy) — model deterministik jalur
   teramati, shortcut ditandai di kode.
5. zlib check_header rc refill (`L47Zlib.cpp`):
   TERAMATI 0x2b0c84-0x2b0d24 w0 = avail sesudah
   refill fread, sebelum byte mismatch
   dikonsumsi. Batch64 kind2 avail awal 0 ->
   fread 10 -> orig rc10, model availBefore
   pra-get_byte rev rc0. Kini mismatch non-EOF
   return avail_sesudah_konsumsi+1 sebelum
   rewind; EOF tetap 0. Dua failure gz_chk lain
   BELUM TERBUKTI teridentifikasi; jangan anggap
   gz pasti lolos.
6. mpg123 ntom rounding floor (`L21Mpg123.cpp`
   4 situs, `L23MpgFrame.cpp` ratio_step +
   expect_outsamples + frame_offset + set_seek):
   TERAMATI csel lt 0x2dd970/0x2d1c50/0x2d1d7c:
   rounded=(val<0?val+32767:val)&~32767. Rev lama
   terbalik (positif +32767). Fixture decode
   kind1: formula orig ntom=4096 persis orig,
   rev lama -28672. Baris L21 samples rate/freq
   (+32767)>>15 TIDAK diubah (bukan pola csel).
7. AND env-null tanpa guard
   (`L41AndSystemInput.cpp`): TERAMATI 0x31f680
   CallIntMethod PLT tanpa syarat sesudah
   NVThreadGetCurrentJNIEnv (env NULL bila
   JavaVM belum ada, orig tetap panggil, hasil
   &1); FetchBuildinfo CallObjectMethod sama.
   Guard env-null rev melewatkan CallInt @43.
   Kini panggil tanpa guard di jalur non-host;
   cabang host-hook tetap.
8. Texel 5551 blue mask (`L29NvFileLog.cpp`):
   TERAMATI mask pre-shift orig 0x3fff8, bit
   alpha bit0 tak masuk blue. Rev lama
   b=(v<<2)&0xff (0x7c01 -> b=0x04, orig 0x00).
   Kini b=(v<<2)&0xf8. 4444/565/ALPHA/RGB/
   luminance dicek ulang ke disasm, cocok.

## Fixture (slice library saja)

9. alc thunkArray (`test_batch5_library.cpp`):
   batch64 hanya node yang dipindah sebelum
   backend rev; thunkArray masih sesudahnya
   (free A+408 orig vs A+576 rev). Kini thunk
   64B dialokasi sebelum cabang backend, assign
   sesudahnya. Murni arena fixture.
10. read_markers memcpy256 normalisasi sempit:
    orig get_dht memcpy PLT n=256 huffval
    0x56f62c tercatat; rev memcpy sama di-inline
    compiler, tak tercatat (log geser @31).
    Flag g_skipMemcpy256 hanya selama
    readScript, hanya n=256; isi huffval tetap
    tercakup snapshot cinfo. Memcpy256 sah lain
    di batch5 tak ada di jalur ini.
11. echo kind4 diagnostik + DT_TEST
    case_batch5_echo4: numChan=0, pan=0.
    Crash echo0-3 BELUM TERBUKTI (layout
    state/device/props cocok disasm 0x3034f8/
    ComputeAngleGains 0x311b3c). Kind4 pass ->
    akar di jalur channel/gains; crash juga ->
    akar di luar ComputeAngleGains.
12. png snap buf16 (`test_batch3_library.cpp`):
    16 byte pertama buffer di baris snap agar
    hash beda colormapped kind1 (GA processing0,
    validasi orig 0x2972d0 juga menolak
    color_type4, rc sama, buffer beda) dan
    andmap row1 (processing4, rumus case4 rev
    cocok disasm 0x298524-0x2985d0 persis, rowBuf
    hash sama) bisa dilokalisasi rerun berikut.
    Akar png BELUM TERBUKTI; direct/colormap/
    composite/background tak disentuh.
13. dsp eax kind4 one-zero
    (`test_batch2_library.cpp`): 1 sampel input
    nol, isolasi state-driven vs input-driven.
    Akar EAXVerbProcess BELUM TERBUKTI (chanHead
    one orig sum=-0.211463206 rev -0.224776011);
    angle/pan/rev PASS tak disentuh.
14. Split jpeg raster/decode_mcu
    (`test_batch3_library.cpp`): case_batch3_jpeg
    kini klaim JPegDecompressToRaster saja,
    DT_TEST baru case_batch3_jpeg_mcu klaim
    decode_mcu saja. Scanbytes beda 1-2 (IDCT
    float) BELUM TERBUKTI; konstanta IDCT tak
    diubah tanpa bukti disasm. Split agar gagal
    raster tak memveto decode_mcu.

## Potensi klaim (bukan verified)

Bila rerun lolos: jpeg comp/vram/huff/read,
zlib check_header, mpg123 decode_the_frame +
situs ntom L23, alc_deinit, AND_SystemInitialize,
osnv misc (TexelToColor8888), decode_mcu.
Echo/png colormapped/andmap/dsp eax/jpeg raster
tetap terbuka sampai diagnostik rerun.

## Compile-check

NDK aarch64-linux-android26-clang++ -std=c++17
-fPIC -O2 -fsyntax-only -Wall -Wextra bersih:
L07Jpeg.cpp, L09Jpeg.cpp, L47Zlib.cpp,
L21Mpg123.cpp, L23MpgFrame.cpp, L29NvFileLog.cpp,
L41AndSystemInput.cpp, test_batch2/3/5_library.cpp.

## Rerun diminta

batch2, batch3, batch5 apa adanya sesudah regen
cases.inc (echo4 + jpeg_mcu baru); batch4 regresi
bila integrator mau (tak ada perubahan batch4).
