# Batch67 LIBRARY — envKey seed, LoadedHrtfs batch3, memcpy128, diagnostik echo/mcu/comp/png

HEAD `a91f7cb`, verified 16.079/18.265, library sisa 380.
Input rerun batch66 (hanya simbol library di
batch2/3/4/5.jsonl): batch2 dsp_eax 17c/4f (lain PASS);
batch3 png_colormapped 23c/4f, png_andmap 20c/2f,
alc 38c/1f (regresi, simbol sudah verified),
jpeg raster 17c/1f, jpeg_mcu 15c/1f; batch4 library
semua PASS; batch5 echo0-4 crash sig11, and 27c/2f,
jpeg_read 31c/2f, jpeg_comp0/1/2 masing-masing 1f,
jpeg_vram1 28c/1f (gz_chk + alc_deinit kini PASS =
fix batch66 terbukti; vram0 PASS).
Host saja: tanpa device/ADB/build APK/commit/push,
tanpa klaim verified. cases.inc PERLU regen integrator
(DT_TEST baru echo5/6/7).

## Fix fixture (akar teramati)

1. AND s_envKey seed (`test_batch5_library.cpp`
   case system): batch66 and maju ke @45,
   pthread_getspecific key orig 2147483663 vs rev
   2147483664 — kunci pthread proses beda 1 antar-DSO.
   Seed envKey 0xB2 batch63 hanya ada di case osnv,
   bukan system/andScript. Kini resolveGlobal
   0x8BD528/`rev__ZN12_GLOBAL__N_18s_envKeyE` + seed
   0xB2 kedua sisi di andScript (pola osnv).
2. batch3 alc LoadedHrtfs (`test_batch3_library.cpp`):
   regresi batch66 — alias asm L37 `gHrtfList` ->
   `LoadedHrtfs` mengganti nama simbol rev, tapi
   resolveGlobal batch3 hanya mencari
   `rev__ZN12_GLOBAL__N_19gHrtfListE` (batch5 sudah
   dua kandidat) -> check "global LoadedHrtfs" 1f.
   Kini kandidat `rev_LoadedHrtfs` ditambah di depan.
3. Vram/read memcpy128 normalisasi sempit
   (`test_batch5_library.cpp`): vram1 @4 orig
   memcpy(dst=H+3704,src=H+2680,n=128) vs rev
   malloc56 — get_dqt quantval 64xuint16=128B via
   PLT orig, rev inlined (pola get_dht memcpy256
   batch65/66). Flag `g_skipMemcpy128` hanya selama
   readScript + vramScript, hanya n=128; isi
   tercakup bufHash/scanHash/cinfoHash akhir.

## Diagnostik (akar BELUM TERBUKTI)

4. Echo crash isolasi sisi: kind5 tanpa call
   (fixture/patch/claim saja), kind6 orig saja,
   kind7 rev saja (log sengaja beda = fail bila sisi
   yang dipanggil selamat; crash menunjuk sisi itu).
   DT_TEST case_batch5_echo5/6/7 baru. Layout
   state/device/props sudah cocok disasm dan kind4
   numChan=0 ikut crash, jadi crash di luar
   ComputeAngleGains; sisi penyebab belum diketahui.
5. jpeg_read tail di depan: baris `readm-tail`
   batch66 sesudah baris utama tak pernah terlihat
   di firstFail (kind1 @26 utama terpotong). Kini
   tail SEBELUM utama; field ekor beda langsung
   terbaca rerun berikut.
6. decode_mcu koefisien blok terakhir: batch66
   hanya hash blok6 (Cr) beda, 5 blok pertama sama.
   Dump 64 koefisien blok terakhir di baris mcu i=0
   agar pola beda (DC/AC/insufficient) terlihat.
7. Comp head48: len orig 663 vs rev 625 kini
   terbuka sesudah memcpy8 batch66 (dulu tertutup
   log memcpy). Head 48 byte output (DQT/SOF) di
   baris comp kind0 membedakan quality/dimensi/
   sampling vs entropi FDCT-float (forward_DCT_float
   masih reversed; fdct_float sendiri verified).
   Konstanta tak diubah tanpa bukti disasm.
8. Png snap buf32 (dari buf16): colormapped kind1
   buf orig 28,43,59 vs rev 28,42,58; andmap kind1
   orig 217 vs rev 229. Dump 32 byte agar pola
   gamma/compose (colormapped processing0) dan
   indeks alpha case4 (andmap) bisa dilokalisasi.
   Rumus case4 rev (bit red saja) dan rounding
   compose BELUM TERBUKTI salah tanpa disasm;
   tak diubah.

## Belum disentuh (tetap terbuka)

dsp_eax 4f (chanHead one orig sum=-0.211463206 rev
-0.224776011, sama seperti batch65/66), png
colormapped/andmap akar, jpeg raster scanbytes
beda 1-2 (IDCT float, jpeg_idct_float reversed),
jpeg comp len, echo crash akar. Tak ada source
library diubah batch ini: tak ada bug source yang
terbukti disasm dari hasil batch66.

## Potensi klaim (bukan verified)

Bila rerun lolos: AND_SystemInitialize,
JPegDecompressToVramFromBuffer (vram0+vram1).
batch3 alc kembali PASS = regresi fixture tertutup
(simbolnya sudah verified, bukan klaim baru).

## Compile-check

Host g++ -std=c++17 -fPIC -O2 -fsyntax-only
-Wall -Wextra bersih: test_batch3_library.cpp,
test_batch5_library.cpp. (NDK clang tak ada di VM
ini; integrator build APK yang membuktikan arm64.)

## Rerun diminta

batch3 + batch5 apa adanya sesudah regen cases.inc
(echo5/6/7 baru); batch2 regresi bila integrator
mau (tak ada perubahan batch2). Risiko: echo6/7
sengaja fail-beda-log bila tak crash — jangan
dianggap regresi; baca crash/fail-nya sebagai
penunjuk sisi. g_skipMemcpy128 sempit per-script;
memcpy128 sah lain di jalur read/vram tak ada
yang tercatat batch66 selain get_dqt ini.
