# Batch66 LIBRARY — storage tunggal thiz/LoadedHrtfs, memcpy comp/vram, gz NULL, read-tail

HEAD `cbe3621`, library verified 1726/2108 sisa 382.
Input rerun batch65: batch2 dsp_eax 17c/4f; batch3
png_colormapped 23c/4f, png_andmap 20c/2f, jpeg
raster 17c/1f, jpeg_mcu 15c/1f; batch5 gz_chk
16c/1f, alc_deinit 38c/1f, echo0-4 crash sig11
(kind4 numChan=0 ikut crash -> akar di luar
ComputeAngleGains), and 27c/2f, jpeg_read 31c/2f,
jpeg_comp0/1/2 masing-masing 1f, jpeg_vram1 28c/1f.
Host saja: tanpa perangkat/build APK/commit/push,
tanpa klaim verified. Tak ada DT_TEST baru, cases.inc
tak perlu regen.

## Fix source library (storage terpisah = akar)

1. AND thiz storage tunggal
   (`L41AndSystemInput.cpp`): TERAMATI orig
   s_event_globalThiz satu storage 0x8b60c0;
   fixture men-seed rev anon-namespace L28, tapi L41
   membaca salinannya sendiri `L41_s_event_globalThiz`
   yang selalu null -> batch65 CallIntMethod
   obj=NULL vs orig obj=A+1904 @43 (+ FetchBuildinfo
   obj sama, 2 failures). Kini L41 alias asm ke
   `_ZN12_GLOBAL__N_118s_event_globalThizE` (pola
   s_vm batch27). Salinan L39 (polos) + L42 masih
   terpisah, follow-up di luar case ini.
2. LoadedHrtfs storage tunggal (`L32Alc.cpp` +
   `L37AlBackends.cpp`): TERAMATI orig satu list
   0x8b4640, node free +0x10/+0x18/+0x20/+0x28/+0x30
   next (disasm alc_deinit 0x2f9684-0x2f96c4).
   Rev: `LoadedHrtfs` tak terdefinisi di source
   (stub build lokal), L37 `gHrtfList` anon adalah
   list yang sama tapi storage lain; fixture
   men-seed gHrtfList sehingga rev alc_deinit tak
   pernah free node (batch65 @14 free thunk A+408
   vs orig free node-field A+376, selisih tepat 5
   free node). Kini L32 mendefinisikan
   `LoadedHrtfs`, L37 `gHrtfList` alias asm ke
   simbol itu. Layout L37Hrtf 0x38/next+0x30 cocok.

## Fixture (slice library saja)

3. Comp memcpy8 normalisasi sempit
   (`test_batch5_library.cpp`): orig
   jcopy_sample_rows memcpy PLT n=8 (0x574014,
   expand_bottom_edge num_cols=8) sebelum
   dest.term/Write; rev copy sama di-inline.
   Output len=625/hash akhir sudah cocok batch65.
   Flag g_skipMemcpy8 hanya selama compScript,
   hanya n=8. Target comp0/1/2 (1f masing-masing).
4. Vram memcpy256 normalisasi sempit: vram1
   mencapai get_dht yang sama seperti read_markers
   (orig memcpy dst=H+801 n=256 @4 huffval
   0x56f62c, rev inlined lalu malloc56). Flag
   g_skipMemcpy256 kini juga selama vramScript;
   isi tercakup bufHash akhir. Memcpy 0x32000
   BufferFill/JPegDecompress tak tersentuh.
5. gz_chk nextOff NULL: kind5 file kosong,
   next_in tetap NULL kedua sisi; nextOff mentah
   beda tepat 2097152 = selisih basis arena
   antar-sisi (artefak fixture). Kini next NULL
   dicetak "NULL", offset non-null apa adanya.
6. jpeg_read diagnostik ekor: kind1 (len100,
   err=1 kedua sisi) diff di ekor jpegSnap yang
   terpotong firstFail. Baris pendek `readm-tail`
   (unread/sawSOI/sawSOF/nextRestart/srcAvail/
   srcOff/cinfoHash/markerHash) sesudah baris
   utama. Akar BELUM TERBUKTI.

## Host test library (stub storage)

7. `tests/test_lib_l41_os_android.cpp`: stub
   storage thiz anon-namespace (L41 standalone).
   `tests/test_lib_l37_openal.cpp`: stub
   LoadedHrtfs (L37 standalone).
   `tests/test_lib_l32_openal.cpp`: stub
   LoadedHrtfs dihapus (kini definisi L32,
   duplikat = multiple-definition).

## Belum disentuh (tetap terbuka)

Echo0-4 crash (kind4 ikut crash), dsp_eax,
png colormapped/andmap (buf16: colormapped
43/59 orig vs 42/58 rev; andmap 217 vs 229),
jpeg raster/mcu (IDCT/blok terakhir), jpeg_read
akar. Tak ada konstanta diubah tanpa bukti disasm.

## Potensi klaim (bukan verified)

Bila rerun lolos: AND_SystemInitialize, alc_deinit,
JPegCompressScreen/ToBuffer/ToFile (+HDSkipInputData
di comp2), JPegDecompressToVramFromBuffer,
check_header. Tujuh case, masing-masing sisa
1-2 failure batch65.

## Compile-check

NDK aarch64-linux-android26-clang++ -std=c++17
-fPIC -O2 -fsyntax-only -Wall -Wextra bersih:
L41AndSystemInput.cpp, L32Alc.cpp,
L37AlBackends.cpp, test_batch5_library.cpp.
Simbol objek terverifikasi llvm-nm: L41 U
_ZN12_GLOBAL__N_118s_event_globalThizE, L37 U
LoadedHrtfs, L32 B LoadedHrtfs. Host g++
-fsyntax-only bersih: test_lib_l32/l37/l41.

## Rerun diminta

batch5 apa adanya (and/alc_deinit/comp0-2/vram1/
gz_chk + read-tail diagnostik); batch2/batch3
regresi bila integrator mau (tak ada perubahan
batch2/3). Risiko: alias thiz/LoadedHrtfs mengubah
binding global rev — bila ada TU lain yang
mengandalkan salinan terpisah, case lain bisa
bergeser; pantau batch3 alc/android + batch5
backend/opensl/osnv.
