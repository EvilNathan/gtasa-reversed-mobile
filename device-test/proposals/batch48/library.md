# Batch48 LIBRARY — png expand bit25, mpg123 single/maxoutburst/synth-clip, hash pointer DSO, zlib dead-state, crash-guard library, seed decode_update

HEAD `ada8068`, verified 15.184/18.265, library
1.626/2.108 (sisa 482). Hasil batch47 library:
batch2 alc PASS (7 simbol naik), nv fail 90/1, mpg123
fail 52/7, dsp crash sig11, png crash sig6; batch3 png
fail 43/17, mpg123 fail 66/3, alc crash sig6, nvos
crash sig11, jpeg crash sig6, android crash sig6;
batch4 zlib_trees fail 21/4, zlib_deflate crash sig11,
alc crash sig6, nv crash sig11, globalctor fail 34/4.
Host saja: tanpa perangkat/commit/push, tanpa klaim
kenaikan verified. Label TERAMATI/INFERENSI/BELUM
TERBUKTI. Tidak ada registrasi case baru.

## Fix source library (akar dari log batch47 + simulasi host)

1. libpng expand bit (case_batch3_png c43/f17, 6 simbol):
   direct0 trans orig `02001080` rev `20001080`.
   `png_set_expand/palette_to_rgb/tRNS_to_alpha` rev
   memasang `0x20001000`, padahal konsumen rev sendiri
   menguji `trans & 0x2000000` (L19:630/830/1949) —
   nol ekstra, bit29 tak pernah dibaca, jalur
   tRNS-expand mati. Diubah ke `0x02001000`,
   expand_16 `0x02001200`. `L19PngRtran.cpp` +
   ekspektasi host `tests/test_lib_l19_libpng.cpp`
   (lulus). test_wave20 men-seed `0x20001000` langsung
   kedua sisi (inert), tidak disentuh (slice lain).
2. mpg123 `single` terbalik (case_batch3_mpg123 c66/f3,
   7 simbol): do_layer1 orig rc=183 rev rc=0.
   `INT123_decode_update` rev: output stereo -> single=3
   (SINGLE_MIX), mono -> -1 (SINGLE_STEREO); terbalik.
   Akibatnya do_layer1/2 rev memanggil
   `synth_mono(fraction[3])` di luar array [2][32]
   (simulasi host: single=3, rc sampah, fill separuh).
   Diperbaiki channels==1 ? 3 : -1. `L21Mpg123.cpp`.
3. mpg123 decwin nol: `maxoutburst` (0x94d0) tidak
   pernah diinisialisasi/disimpan rev — handle bersih
   maxoutburst=0, `make_decode_tables` skala
   maxoutburst>=0 -> decwin semua nol -> output synth
   nol, clip 0 (simulasi host L1/L3 outmax=0).
   INFERENSI: `frame_fixed_reset` kini maxoutburst=-1
   (seperti lastscale; make_decode_tables memakai
   p_outscale hanya bila maxoutburst<0) dan
   `INT123_do_rva` menyimpan maxoutburst=reallyscale
   (tanpa ini gain RVA tak masuk decwin).
   `L23MpgFrame.cpp`. Simulasi host sesudah fix:
   decwinmax=37519, do_layer1 rc=314, do_layer2 rc=475
   — BELUM sama dengan orig rc=183, sisa beda clip
   belum terlokalisasi (histori buffs synth/bo dari
   reuse malloc handle, atau skala): doScript batch3
   kini melog `synth decwinmax/maxoutburst/lastscale/
   bo/fill/outmax` agar rerun menunjukkannya.
   do_layer3 host rc=0/outmax=0 juga belum jelas.
4. mpg123 wrapper synth mono/m2s return clip: model
   void lama membuang clip synth dalam, padahal
   `func_synth_mono` int dan do_layer1/2/3 menjumlahkan
   return-nya. 24 wrapper L23 kini return clip.
   `L23MpgFrame.cpp/.h`, host test l23 lulus. Wrapper
   8bit L26 tetap void (komentar lama: return register
   tak diset wrapper, BELUM TERBUKTI).

## Fix fixture (oracle alamat/state mati/seed hilang)

5. Hash pointer DSO (case_batch2_nv c90/f1, 9 simbol;
   case_batch4_globalctor c34/f4, 2 simbol): nv tinggal
   1 failure — memcpy 312 (tabel JNINativeMethod
   13x24) srcHash beda padahal RegisterNatives
   name:sig:fn sesudahnya sama persis; globalctor
   atexit camColVars kini sama (fix batch47 bekerja),
   beda pertama TheCamera hash (vtable). Kata yang
   menunjuk DSO mana pun alamatnya tak pernah sama
   orig vs rev, hash mentah bukan oracle. `hashNorm`
   batch2+batch4 kini menormalisasi kata ber-dladdr ke
   kategori `0xD0000000`; identitas semantik tetap
   dilog sink pemilik (RegisterNatives, ptrTag
   bernama). `rec_memcpy` batch2 memakai hashNorm.
6. zlib flush dead-state (case_batch4_zlib_trees
   c21/f4, 10 simbol): mask node internal batch47
   belum cukup — kind5 dynL/dynD masih beda (orig
   6d4d.../1206... vs simulasi rev host 6479.../
   bc25...) padahal pending byte-per-byte, bl,
   blCount, bi, eob, heapLen/Max, lmax/dmax/blmax
   sama. Yang beda separuh dl (len/dad) daun basi:
   build_tree berikut menimpa len tiap daun sebelum
   dibaca, dan len hasil build terbukti sama lewat
   pending+bl. Snap flush kini mask len-half daun +
   node internal; freq daun (reset init_block, live)
   tetap penuh. Heap/depth sesudah flush juga mati
   (ditulis ulang build_tree; heapLen/Max tetap
   dilog) — hash dinolkan snap flush saja. Snap
   build_tree kind3/4 tanpa mask.
   `test_batch4_library.cpp`.
7. mpg123 decode_update seed hilang (case_batch2_mpg123
   c52/f7, 6 simbol): semua kind rc=-1 kedua sisi,
   model hilang. Seed yang kurang: audio_caps
   0xb5b0 pola fmt_all (kind4 hanya enc idx4 signed24
   agar jalur outblock faktor-4 terlatih),
   p.down_sample 0xb590 half/quarter (freq_fit memilih
   rate dari down_sample, bukan af.rate), force_rate
   0xb588=48000 ntom, tabel synths 0x91d8 dari synth
   plain/s32 kedua sisi (setupFn, identitas ptrTag),
   maxoutburst=-1. Simulasi host rev: semua kind rc=0,
   down/sblimit/outblock/single sesuai model
   (single=3 mono-out, kind5 single=1). Risiko lapis
   berikut: malloc frame_buffers di
   set_synth_functions. `test_batch2_library.cpp`.
8. Crash-guard library (9 case crash, 28 simbol):
   pola coremath batch44-47 dipasang di `script()`
   batch2/3/4 library — crash badan klaim jadi fail
   bernama skrip+sisi+signal+log terakhir, sisi/skrip
   lain tetap jalan; handler hanya selama script(),
   crash di luar armed re-raise default agar record
   crash loader valid. Crash tetap fail/veto, hanya
   terlokalisasi untuk batch berikut. exit() normal
   dari badan klaim belum ditrap (risiko detail {}
   seperti coremath batch46, dinyatakan).

## Potensi klaim (BELUM TERBUKTI, rerun menentukan)

Pool disentuh: nv 9 + globalctor 2 + png 6 + mpg123
batch3 7 + mpg123 batch2 6 + zlib trees 10 = 40
simbol fail; crash-guard melokalisasi 28 simbol crash
(dsp 4, png batch2 7, alc batch3 3, nvos 3, jpeg 2,
android 2, zlib_deflate 5, alc batch4 1, nv batch4 1).
Paling dekat: nv (1 failure oracle alamat tertutup),
globalctor (atexit sama, hash vtable ternormalisasi),
zlib trees (dead-state), decode_update (seed lengkap
simulasi host). mpg123 do_layer clip masih beda dari
orig di simulasi host (314 vs 183) — jangan harap
naik sebelum diagnostik synth rerun terbaca.
Tidak ada kenaikan diklaim dari pekerjaan host ini.

## Compile-check (TERAMATI)

NDK 26.2 `aarch64-linux-android26-clang++ -std=c++17
-fPIC -O2 -fsyntax-only`, source `-Isource`, test
`-Idevice-test/native -Isource`. Semua exit 0:
L19PngRtran, L21Mpg123, L23MpgFrame,
test_batch2/3/4_library. Host: test_lib_l19_libpng
all checks passed, test_lib_l23_mpg123 ALL OK.
Simulasi host mpg123/zlib/decode_update di /tmp
(bukan file repo).

File bersama (cases.inc, CMakeLists, ledger/*, docs/*,
RESULTS.md) tidak disentuh; tidak commit/push/ADB/APK.
Dirty file slice paralel di tree bukan milik slice ini.

Rerun yang diminta integrator: batch2, batch3, batch4
apa adanya.
