# Batch63 LIBRARY — check_header/destroy zlib, colormap GA, LateReverb pre3, token ekstensi, normalisasi decode/alc/osnv, patch opensl, split echo/jpeg

HEAD `88871f5`, verified 15864/18265, library
verified 1690/2108 sisa 418. Input rerun batch62:
batch2 10/29 (dsp FAIL 39c/3f eax one/64/impulse;
trio/alc/alsource/nv/mpg123/png PASS), batch3
13/53 (png FAIL 45c/6f colormapped1 setup
processing orig 0 rev 1; jpeg FAIL 20c/2f raster
beda 1-2; mpg123/alc/nvos/android PASS), batch4
23/34 (semua library PASS: zlib trees/deflate,
alc, nv, globalctor — fix LogLevel + veto
TheCamera batch62 bekerja di rerun), batch5
dorman 2/10 (backend/menu PASS; gz 21c/7f,
decode 8c/5f, alc 44c/2f, osnv 37c/5f, system
29c/3f; crash sig11 echo/opensl/jpeg tanpa PC).
Host saja: tanpa perangkat/commit/push, tanpa
klaim verified. cases.inc perlu regen integrator
(split echo/jpeg mengubah registrasi DT_TEST).

## Fix source library (TERAMATI disasm orig)

1. zlib check_header + destroy (`L47Zlib.cpp`):
   check_header orig 0x2b0c44 efektif void; w0
   sisa = avail_in sesudah byte terakhir (common
   exit 0x2b0d74 menyimpan z_err tanpa memindah
   ke w0). Rev lama mengembalikan z_err (kind0
   orig rc 7 = avail, rev 0). Kini mismatch
   mengembalikan avail sebelum rewind,
   method/flags rusak avail terkini, sukses avail
   akhir +1 bila FHCRC (byte kedua 0x2b11ac
   menyimpan avail-1 tanpa mengurangi w0).
   Sudut EOF+ferror (w0 = hasil ferror) BELUM
   TERBUKTI, fixture ferror=0. Prediksi 5 dari 7
   failure gz (chk kind0/1/2/4/5); 2 sisa BELUM
   TERBUKTI. destroy orig 0x2b1a64 csinv eq
   sesudah cmp errno,29: fclose gagal -> err=-1
   hanya bila errno == ESPIPE(29); rev lama
   terbalik (!=). Fixture kind1 tertutup mutasi
   z_err=-9, jadi fix ini dari disasm, bukan
   penjelasan failure teramati.
2. libpng colormap GA/RGB/RGBA (`L18PngRead.cpp`):
   pemetaan processing rev lama terbalik. TERAMATI
   jump table color_type + cabang: GA out_alpha
   -> make_ga processing 1 bg 231 (0x296694/
   0x297018), GA tanpa alpha -> gray ramp 256
   encoding 1 + png_set_background_fixed(bg
   green,1,0,0) processing 0 (0x29610c/0x296684);
   RGB/RGBA tanpa warna -> rgb_to_gray, lalu
   alpha+tRNS/RGBA -> make_ga processing 1,
   selain itu gray ramp + set_background
   processing 0 (0x296030/0x296574/0x296580).
   Ini akar setup colormapped kind1 (GA8 orig 0
   rev 1) dan kind2 (GA9 orig 1 rev 2). Cabang
   GA out_color + background non-abu (komposit
   0x296d7c) BELUM ditranskripsi, masih
   pendekatan processing 0. Eksekusi colormapped
   kind0/3/4/5 di belakang failure setup BELUM
   TERBUKTI.
3. LateReverb pre[3] (`L37AlBackends.cpp`):
   trace disasm 0x316b04-0x316b9c s5=-a[1]
   (fnmadd) lalu s5-=a[0]+a[2]; pre[3]=a[3]+
   coeff*s5 = a[3]-coeff*(a[0]+a[1]+a[2]). Rev
   lama a[3]+coeff*(t[2]-a[0]-a[2]). Bersama
   VerbProcess, bukan EAX saja. Selisih out0
   eax one (orig -0.0205998 rev -0.0210534)
   TIDAK dijelaskan fix ini (out0 memakai
   pre[0] yang cocok trace; pre0 tersirat orig
   beda +0.00056) — akar out0 BELUM TERBUKTI,
   lihat diagnostik fixture di bawah.
4. nv logExtensionsStrings (`L29NvFileLog.cpp`):
   orig 0x331eec menginkremen panjang sebelum
   cek separator, token ter-log ikut memuat
   separator ("..> EGL_KHR_image " spasi akhir;
   firstFail system caps kind1 persis itu).
   Kini token menyertakan separator bila ada,
   token terakhir apa adanya, separator pertama
   jadi token 1 char. Prediksi 3 failure system
   (caps kind1 + and yang memanggil caps).

## Fixture (slice library saja)

5. decode rc relatif (`test_batch5_library.cpp`):
   TERAMATI decode_the_frame orig tail-call
   postprocess_buffer (void); rc sisa w0 turunan
   pointer, selisih antar-sisi 0x200000 = offset
   arena fab, state lain cocok. rc kini
   dinormalisasi relatif ke buf/mh (delta kecil)
   atau mentah bila jauh. Prediksi 5 failure.
6. alc_deinit memset (`L32Alc.cpp` +
   test_batch5): orig memset Playback lalu
   Capture lewat GOT (n=0x90 inline); rev lama
   Capture dulu dan memset 0x20 ter-inline jadi
   store sehingga log hilang (firstFail deinit
   orig memset vs rev backendDeinit[0]). Urutan
   kini Playback/Capture, panggilan lewat pointer
   volatile agar tak ter-inline; rec_memset
   menormalisasi dst backend per urutan
   (backend0/backend1). Divergensi model 0x90 vs
   0x20 tetap diungkap. Prediksi 2 failure alc.
7. osnv seed s_envKey (`test_batch5_library.cpp`):
   kunci pthread NVThreadGetCurrentJNIEnv orig
   .bss 0x8bd528 tak di-seed, alokasi proses beda
   1 antar-DSO (orig key ...663 rev ...664).
   Kini di-seed 0xb2 kedua sisi seperti
   batch2/batch4, GlobalGuard memulihkan.
   Prediksi 5 failure osnv (egl 3 + misc 2).
8. opensl patch fputs/fflush (test_batch5):
   INFERENSI crash: jalur error LogSlError ->
   al_print menulis LogFile fab lewat fputs/
   fflush asli (FILE* palsu); case alc sudah
   mem-patch keduanya, opensl belum. Kini sama.
   Akar crash tanpa PC, jadi INFERENSI.
9. Split echo per-kind + jpeg per-family
   (test_batch5): case gabungan crash sig11
   tanpa PC memveto EchoUpdate / 9 simbol jpeg.
   Kini echo0/1/2 masing-masing klaim EchoUpdate;
   jpeg_huff (start_pass_huff_decoder),
   jpeg_markers (consume/read/restart),
   jpeg_comp (ToBuffer/CompressScreen/HDSkip/
   ToFile), jpeg_vram (DecompressToVram).
   Isolasi saja; akar crash echo/jpeg BELUM
   TERBUKTI (audit layout echo + makeJpegFab tak
   menemukan deref jelas).
10. EAX chanHead diagnostik
    (`test_batch2_library.cpp`): layout out
    stride 2048/kanal, dump lama hanya kanal 0.
    Kepala 9 kanal kini di-log; membedakan efek
    pre[3] (kanal 3) dari selisih out0 yang
    BELUM TERBUKTI pada rerun.
11. Komentar pemetaan png colormapped
    (`test_batch3_library.cpp`) dikoreksi
    GA8->0, GA9->1 sesuai disasm.

## Belum teratasi (BELUM TERBUKTI)

- dsp eax one/64/impulse out0: pre[3] fix tak
  menjelaskan; chanHead rerun yang dicari.
- png colormapped eksekusi kind0/3/4/5 + cabang
  GA out_color background non-abu.
- jpeg raster batch3 kind0/1 beda 1-2: grayscale
  kind1 ikut gagal, akar bukan semata
  upsample/YCC; IDCT persis BELUM TERBUKTI,
  tanpa perubahan spekulatif.
- gz 2 dari 7 failure tak terprediksi model
  check_header/destroy.
- Crash echo/jpeg: split isolasi, akar belum
  ditemukan. Crash opensl: INFERENSI LogFile.

## Potensi klaim (tanpa klaim verified)

- batch5: gz (check_header/destroy), decode
  (decode_the_frame), alc (alc_cleanup/
  alc_deinit/Release/VerifyContext), osnv 12,
  system 2 berpotensi lolos; opensl 3 bila
  INFERENSI benar; echo/jpeg sebagian simbol
  berpotensi lolos per split.
- batch3 png 6 berpotensi maju melewati setup
  kind1/2; jpeg 2 belum diharapkan.
- batch2 dsp 4: kanal 3 berpotensi cocok,
  out0 belum.

## Compile-check

- NDK aarch64-linux-android26-clang++ -std=c++17
  -fPIC -O2 -fsyntax-only -Wall -Wextra bersih:
  L47Zlib.cpp, L32Alc.cpp, L37AlBackends.cpp,
  L29NvFileLog.cpp, L18PngRead.cpp,
  test_batch2/3/5_library.cpp.

## Rerun diminta

batch2, batch3, batch5 apa adanya (sesudah regen
cases.inc untuk split echo/jpeg); batch4 untuk
regresi alc/zlib bersama bila integrator mau.
