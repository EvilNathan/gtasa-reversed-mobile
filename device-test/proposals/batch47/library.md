# Batch47 LIBRARY — alc refcount error, mpg123 jsbound, png big_row +49, nv ekor event, globalctor atexit elisi, zlib node internal mati

HEAD `d24b0ec`, verified 15.039/18.265, library
1.619/2.108 (sisa 489, semua `reversed` di ledger dan
sudah terklaim case — audit batch46). Hasil batch46:
`batch_audio` 28/37, `batch2` 6 pass/10 fail/12 crash,
`batch3` 9/22/21, `batch4` 17/8/9. Host saja: tanpa
run perangkat, tanpa commit/push, tanpa klaim kenaikan
verified. Label TERAMATI / INFERENSI / BELUM TERBUKTI.
Tidak ada registrasi case baru; semua case di bawah
sudah terdaftar di cases.inc.

## Fix source library (akar dari log batch46)

1. ALC `alcGetDeviceReferenceCount` (case_batch2_alc
   c55/f1, 7 simbol): refcount playback 4,2 dan stray -1
   sudah cocok; satu-satunya beda `lastNull` orig
   `0000a001` rev `00000000`. Batch45 strayErr yang
   dibaca adalah LastError device (+0x50), bukan error
   null global. Rev kini `SetNullError(ALC_INVALID_DEVICE)`
   bila tidak ketemu/capture, return -1 tetap.
   `source/library/openal/L32Alc.cpp`.
2. mpg123 `INT123_frame_init_par` (case_batch3_mpg123
   c66/f2, 7 simbol): mh-pre sesudah get_next_frame
   layer1 orig jsbound=0 rev 32. Bukan do_layer1 yang
   menulis (batch46 sudah lokal); jsbound tidak
   diinisialisasi frame_init_par rev, jadi warisan blok
   malloc passthrough recorder handle layer2 sebelumnya
   yang ter-free. Kini jsbound (0x9414) dinolkan di
   init_par. `source/library/mpg123/L23MpgFrame.cpp`.
3. libpng `png_read_start_row` (case_batch3_png c43/f18,
   6 simbol): direct0 4x3 RGBA malloc orig 85 rev 84
   @8. Satu-satunya formula alokasi 84 di jalur itu
   big_row_buf (row_bytes 32 + depth-byte 4 + 48).
   Konstanta diubah +48 -> +49. INFERENSI konstanta
   dari selisih 1 byte; 18 failure konsisten pola
   malloc sama. `source/library/libpng/L14PngRutil.cpp`.
4. Global ctor array dtor kosong (case_batch4_globalctor
   c34/f4, 2 simbol): orig mencatat `__cxa_atexit`
   arrayDtorCamColVars, rev tidak. Akar TERAMATI host
   clang -O2: registrasi __cxa_atexit dtor kosong/trivial
   dielisi compiler (reg_empty jadi ret polos, bahkan
   lewat wrapper noinline), dtor opaque tetap call.
   Badan 6 dtor array kosong terdaftar diberi
   `asm volatile("" ::: "memory")` — tanpa instruksi,
   tetap bare ret seperti orig, registrasi tidak
   terelisi (terverifikasi objdump NDK: call
   __cxa_atexit ter-emit, dtor `ret`).
   `L04GlobalCtors.cpp` (AEPedSpeech, Camera_camColVars,
   Pad, Radar_trivial), `L06GlobalCtors.cpp`
   (WeaponEffects, WeaponInfo — ctor-nya hanya
   registrasi itu).

## Fix fixture (state tak tentu / mati, bukan masking perilaku)

5. NV `snapQueue` (case_batch2_nv c90/f6, 9 simbol):
   key down-repeat-up next/head sama, eventsHash beda.
   Orig membangun NVEvent 24 byte di stack tanpa
   inisialisasi penuh lalu menyalin utuh; rev
   `NVEvent ev{}` ternolkan. Ekor di luar data tipe
   (key/touch/accel 12, char 4, multi 20, size 8,
   quit/dll 0 byte di +4) adalah sampah stack tak
   tentu. snapQueue kini mask ekor itu per tipe sebelum
   hash; type+data terpakai dibandingkan penuh.
   `test_batch2_library.cpp`.
6. zlib `zSnap` flush (case_batch4_zlib_trees c21/f4,
   10 simbol): kind5 orig pending=256, pendHash,
   bi=f92/12, eob=5, heapLen/heapMax/lmax/dmax/blmax,
   bl, blCount semua sama dengan simulasi rev host
   (pending identik byte-per-byte); dynL/dynD hash beda.
   Node internal dyn tree (>=elems) sesudah
   flush+init_block adalah state mati (build_tree
   berikut menimpa dari node=elems). Snap flush kini
   mask node internal saja; daun freq/len, pending,
   heap, depth tetap penuh, snap build_tree kind3/4
   tetap tanpa mask. `test_batch4_library.cpp`.
   Risiko: bila beda sebenarnya di heap/depth/lbuf,
   failure berikutnya akan menunjukkannya.
7. mpg123 `stream_seek_frame` toc-eof (case_batch2_mpg123
   c52/f8, 6 simbol): model `cb.skip_bytes` hilang,
   log kedua sisi sama. Seed frame=5 -> tocpos=0,
   framepos=0, num=2>=framepos, jalur read_frame
   langsung. Kini frame=500 (tocpos=50, framepos=500,
   bytepos=81445, skipRet=81445) agar jalur toc+skip
   benar-benar terlatih. `test_batch2_library.cpp`.
   7 failure lain case ini belum terlokalisasi
   (firstFail saja tercatat).
8. Audio `b4_mp3_load_sound` utama (c8/f1, 1 simbol):
   model GetBankLookup hilang batch45/46. Akar bukan
   slot Bank tapi guard bank>m_nBankCount (seed
   bankCount=20, arg bank=30) return di kedua sisi.
   Fixture kini bankCount=40 + slot Bank=29 agar
   GetBankLookup->LoadRequest terlatih.
   `test_batch4_audioweap.cpp`. Risiko lapis berikut
   di LoadRequest BELUM TERBUKTI.

## Potensi klaim (BELUM TERBUKTI, rerun menentukan)

Pool case disentuh: alc 7 + mpg123 batch3 7 + png 6 +
globalctor 2 + nv 9 + zlib trees 10 + mpg123 batch2 6
+ mp3_load_sound 1 = 48 simbol, semua `reversed`
belum verified di ledger. Paling dekat: alc (1 failure
sudah tertutup persis), mpg123 batch3 (2 failure satu
akar), globalctor (4 failure satu akar, registrasi
terbukti ter-emit). Tidak ada kenaikan diklaim dari
pekerjaan host ini; parsial/empty-state tidak dihitung.

## Sisa triase (belum difix)

- Crash library batch46: batch2 dsp/png sig6/11,
  batch3 alc/nvos/jpeg/android, batch4 zlib_deflate/
  alc/nv. Belum terlokalisasi sisi/penyebab.
- Audio perilaku nyata (bukan fixture, di luar batas
  source library slice ini): ba_vehicle_update f1
  (SetPosition ekstra orig), ba_speech_play_loaded f2
  (CAESound D1 ekstra orig), b3_veh_just_got_in f1
  state hash, bicycle/train_brakes log beda.
- batch2_mpg123 7 failure lain, png bila +49 bukan
  konstanta (mis. suku depth), zlib bila beda di
  heap/depth bukan node internal.

## Compile-check (TERAMATI)

NDK 26.2 `aarch64-linux-android26-clang++ -std=c++17
-fPIC -O2 -fsyntax-only`, source `-Isource`, test
`-Idevice-test/native -Isource`. Semua exit 0:
L32Alc, L23MpgFrame, L14PngRutil, L04GlobalCtors,
L06GlobalCtors, test_batch2_library,
test_batch4_library, test_batch4_audioweap.
Objdump L04/L06: registrasi __cxa_atexit dtor kosong
ter-emit, badan dtor bare `ret`.

File bersama (cases.inc, CMakeLists, ledger/*, docs/*,
RESULTS.md) tidak disentuh; tidak commit/push/ADB/APK.
Dirty file coremath/world/hud/rw/FileLoader di tree
adalah milik slice paralel.

Rerun yang diminta integrator: batch2, batch3, batch4
apa adanya (batch_audio tidak berubah slice ini).
