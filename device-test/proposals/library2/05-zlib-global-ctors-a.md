# Proposal adapter A/B — library2 slice 05: zlib sisa + global ctors paruh pertama

Status: DRAFT proposal. Belum diintegrasikan ke `device-test/native/tests/`,
belum di-build APK, belum dijalankan di perangkat. Draft kode:
`05-zlib-global-ctors-a.cpp` di direktori yang sama (lolos
`g++ -std=c++17 -fsyntax-only -Wall -Wextra` di host; itu bukan bukti
perangkat). Tidak ada file bersama yang diubah, tidak ada commit/push.

## Scope & hitungan (dari ledger/functions-arm64.csv)

- zlib: `scope=library`, `status!=verified`, notes menyebut zlib =
  **32 fungsi** (semua `reversed`). Per file DWARF: trees.c 10,
  infblock.c 6, deflate.c 5, inftrees.c 4, infcodes.c 3, gzio.c 2,
  inffast.c 1, infutil.c 1. Per source reversed: L47Zlib.cpp 17,
  L48ZlibInf.cpp 15.
- Global ctors: `demangled` berawalan `_GLOBAL__sub_I_`,
  `status!=verified` = **147 fungsi**, bukan ±142. Selisihnya: angka
  143 di docs/PROGRESS.md ("global ctors / other") hanya menghitung
  chunk L03–L06 (45+45+45+8); 4 ctor lain ada di os_base
  (HID, HIDKeyboard, native, OSWrapperInt). Slice ini mengambil
  **paruh pertama urut demangled = 73 fungsi**
  (`_GLOBAL__sub_I_2dEffect.cpp` s.d. `_GLOBAL__sub_I_RQES2Texture.cpp`);
  sisanya 74 mulai `_GLOBAL__sub_I_Radar.cpp`. Integrator/koordinator
  harus memastikan slice paruh kedua memakai batas yang sama agar
  tidak ada celah/tumpang tindih di RQES2Shader/RQES2Texture/Radar.
  Per source: L04 30, L05 21, L03 17, L06 2, L43LibInputZip 2,
  L44LibStringUtils 1.
- Total slice: **105 fungsi**. Klasifikasi: zlib bisa 15 / parsial 14 /
  tidak 3; ctors bisa 0 / parsial 50 / tidak 23.

## Pola adapter existing yang diikuti

- `device-test/native/framework.h`: `DT_TEST(group, name, "mangled", ...)`
  — daftar mangled = fungsi yang di-A/B langsung; case lulus menaikkan
  tepat fungsi itu ke verified. Case tanpa simbol diperbolehkan
  (preseden `mpg123_diag_*`) dan tidak mengklaim apa pun.
- `c.pair(mangled, o, r)`: asli dari libGTASA.so (dlsym, fallback
  base+alamat ledger), reversed `rev_<mangled>` dari libdtrev.so
  (prefix objcopy + alias `gen_aliases.py` untuk simbol namespace —
  mis. `rev_deflate_stored` adalah trampoline ke
  `rev__ZN5gtasa3lib7zlib11314deflate_stored...`).
- Satu case = satu fork child (loader.cpp), crash tercatat per case.
  Timeout 25 dtk per case.
- `test_lib_compress.cpp`: z_stream 0x70 dengan static_assert offset;
  byte kompresi tidak pernah di-memcmp antar sisi (delegasi platform),
  yang dibandingkan return code, panjang, dan data hasil cross-roundtrip.
  `test_lib2.cpp` zlib_advance_gz sudah memverifikasi API publik/gz —
  slice ini hanya fungsi internal yang tersisa, tidak mengulang klaim itu.
- `neuter_init.py`: semua `.init_array` libdtrev diarahkan ke dt_noop,
  jadi global reversed TIDAK ter-konstruk saat dlopen. Sebaliknya
  libGTASA.so di-dlopen normal: semua ctor asli SUDAH jalan sebelum
  case pertama. Ini akar masalah A/B global ctors (di bawah).

## zlib (32)

### Kenapa terbelah dua

Sisi inflate (L48, 15 fungsi) layout-nya ABI-kompatibel dengan asli:
z_stream 0x70, inflate_blocks_state 0x70, inflate_codes_state 0x30,
huft 8 byte dengan quirk `v.n` = offset sub-tabel (bukan pointer) —
semua offset TERAMATI di L48ZlibInf.h. Implementasinya port 1.1.3
sungguhan. Maka A/B langsung bisa: seed state identik, panggil kedua
sisi, bandingkan return, field state, output, dan urutan alokasi.

Sisi deflate/trees/gz (L47, 17 fungsi) layout-nya TIDAK kompatibel,
shortcut terdokumentasi di L47Zlib.h: `DeflateState`/`CtData`/`GzStream`
adalah layout sendiri (stride ct_data asli 4 byte), API publik
didelegasikan ke zlib platform, `deflate_fast/slow` didelegasikan ke
raw-deflate platform (`deflate_delegate`), `destroy` = gzclose platform.
Tidak ada dokumentasi offset `deflate_state` asli di repo, jadi state
asli tidak bisa di-seed field-per-field. Roundtrip API publik yang
sudah verified TIDAK melatih fungsi internal reversed ini (sisi rev
masuk platform zlib), jadi mengklaimnya verified dari roundtrip adalah
klaim palsu.

### Desain adapter (draft .cpp, 3 case bisa)

1. `zlib_inflate_trees_internal` — huft_build, inflate_trees_bits,
   inflate_trees_dynamic, inflate_trees_fixed.
   - trees_fixed: bl/bd + isi penuh fixed_tl[512]/fixed_td[32]
     field-per-field (e/b/n; pad tidak ditulis kedua sisi).
   - huft_build: set panjang kode kosong/komplit/inkomplit/
     oversubscribed/simbol tunggal/panjang tetap; preset `z_used=1439`
     untuk jalur budget 1440 terlampaui. Bandingkan ret, `*m`, `z_used`,
     offset tabel di pool, entri huft yang tertulis. Batasan keras:
     `b[i] <= 15` saja — lebih besar meng-overflow `c[16]` asli.
   - trees_bits/dynamic: ret, bl/bd, string `z->msg`, isi tabel,
     log alokasi; injeksi gagal-alokasi (workspace 19/288 uInt).
2. `zlib_inflate_blocks_state_internal` — inflate_blocks_new/reset/free,
   inflate_set_dictionary, inflate_blocks_sync_point, inflate_flush,
   inflate_codes_new/free (+ trees_fixed sebagai fixture yang memang
   dipanggil kedua sisi).
   - Allocator perekam yang sama untuk kedua sisi: mencatat
     (items,size) tiap alloc + jumlah free, poison 0xA5, bisa
     menggagalkan alloc ke-N. Ini menguji ukuran alokasi TERAMATI
     (state 0x70, hufts 8×0x5A0, window w, codes 0x30) dan urutan
     unwind saat gagal, bukan sekadar ret.
   - Field yang sengaja tidak diinisialisasi sumber (blocks_new:
     sub/last; codes_new: len/sub) TIDAK dibandingkan.
   - flush: window kecil 64B, read/write wrap, avail_out terbatas,
     r ∈ {-5,0,-3}, checkfn FNV yang sama untuk kedua sisi + varian
     checkfn di blocks_new (FnvCheck/nullptr).
   - reset: mode 4 (blens dibebaskan) dan mode 6 (codes dibebaskan),
     `*c` keluar, log alokasi.
   - sync_point: sweep mode -1..10 di state stack. set_dictionary:
     n <= window saja (asli tanpa bounds check; n>window = overflow,
     jangan diuji).
3. `zlib_inflate_decode_internal` — inflate_blocks, inflate_codes,
   inflate_fast (+ new/free/codes_new/trees_fixed fixture).
   - Stream fixture: fixed-Huffman buatan tangan (literal A,B,C +
     match len10/dist3 + end), raw deflate asli level 0/1/6/9
     (stored/fast/dynamic, payload 64 KiB campuran), BTYPE invalid,
     korup 1 byte, terpotong. Generator fixture memakai API publik
     asli yang sudah verified dan tidak diklaim di case ini.
   - inflate_blocks diberi makan chunk avail_in 7B / avail_out 13B;
     yang dibandingkan urutan return code, output, dan state akhir
     penuh: mode, last, bitk, bitb (termasuk byte push-back quirk
     inflate_fast), offset read/write, isi window 32 KiB, check,
     total_in/out, avail_in, adler, msg, log alokasi.
   - inflate_codes/inflate_fast dipanggil langsung: seed blocks+codes
     dengan fixed tree masing-masing sisi, preload bitb/bitk melewati
     header 3 bit. inflate_fast wajib kontrak masuknya: avail_in>=10
     (stream di-pad 16B nol), ruang window>=258.

### Parsial (14) — desain rev-only + roundtrip, tanpa klaim verified

Untuk deflate_stored, fill_window, longest_match, 10 fungsi trees.c,
check_header: bangun `DeflateState` reversed (salin definisi struct
dari L47Zlib.h ke adapter dengan static_assert ukuran — risiko drift
dicatat), isi window/pending/l_buf/dist_buf, panggil fungsi rev,
lalu buktikan hasilnya: pending raw-deflate di-inflate oleh sisi ASLI
(inflateInit2_ windowBits=-15) harus mengembalikan data persis;
freq/len/code dyn tree, heap property pqdownheap, match_start/
longest_match len, dan transisi strstart/lookahead dibandingkan
terhadap nilai harapan dari fixture (pola tests/test_lib_l47_zlib.cpp).
check_header: GzStream rev di atas FILE* tmpfile berisi header gzip
asli (semua flag FEXTRA/FNAME/FCOMMENT/FHCRC), transparan, dan rusak;
bandingkan ret + posisi file (ftell) + flag transparent/eof terhadap
harapan format; sisi asli hanya bisa lewat gzopen/gzread publik
(sudah verified) sebagai pembanding perilaku, bukan panggilan
check_header asli (layout gz_stream asli tak terdokumentasi).
Semua case ini DT_TEST tanpa simbol.

Prasyarat naik kelas ke bisa: reverse offset deflate_state asli dari
DWARF (pending/pending_count/bi_buf/bi_valid, window, prev/head,
strstart/lookahead, dyn_ltree stride 4, heap/depth/bl_count, l_buf/
dist_buf), seed state asli dari deflateInit_ asli lalu poke field,
panggil internal asli, tangkap pending. Untuk trees/stored byte
pending seharusnya deterministik dan bisa di-memcmp; untuk
fast/slow tetap tidak (delegasi platform).

### Tidak (3)

- deflate_fast, deflate_slow: byte dan state-machine LZ77 1.1.3 tidak
  ditiru (delegasi platform eksplisit). Hanya validitas roundtrip
  rev-only yang masuk akal; A/B ekuivalensi tidak.
- destroy: divergensi shortcut yang diketahui — rev menutup fd
  (gzclose), asli hanya membebaskan state. A/B jujur akan GAGAL;
  jangan dimasukkan case klaim. Uji diagnostik opsional: fd sesudah
  destroy (fcntl F_GETFD) untuk mendokumentasikan divergensi.

### Risiko zlib

- Allocator perekam: fungsi internal memanggil `z->zalloc/zfree`
  tanpa cek null — z_stream fixture wajib selalu mengisinya.
- Poison 0xA5 membuat field tak-terinisialisasi deterministik tetapi
  juga bisa menyembunyikan bacaan uninit yang di asli membaca sisa
  heap; karena itu field tersebut tidak dibandingkan, dan jalur yang
  membacanya (mode di luar 0..9 dsb.) tidak di-seed.
- bitb akhir bisa berbeda sah bila satu sisi mendorong balik byte
  berbeda — justru itu yang ingin ditangkap; bila gagal, periksa
  quirk push-back inflate_fast sebelum menyimpulkan bug port.
- Stream korup/terpotong: pastikan loop chunk punya guard dan kondisi
  berhenti "kedua sisi macet identik" agar tidak timeout 25 dtk.
- huft_build dengan panjang kode acak mudah oversubscribed; set di
  draft dipilih deterministik. Jangan fuzz b[i]>15.

| Fungsi | Alamat | Ukuran | DWARF | Kelas | Alasan |
|---|---|---:|---|---|---|
| `deflate_fast` | 0x2AF270 | 1192 | deflate.c | tidak | delegasi raw-deflate platform (deflate_delegate), byte/state LZ77 1.1.3 tidak ditiru; layout DeflateState tak kompatibel |
| `deflate_slow` | 0x2AF718 | 1576 | deflate.c | tidak | idem deflate_fast |
| `deflate_stored` | 0x2AEF44 | 812 | deflate.c | parsial | layout DeflateState rev sendiri; rev-only: hasil stored di-inflate asli (roundtrip), bukan A/B state |
| `fill_window` | 0x2AFD40 | 832 | deflate.c | parsial | layout state tak kompatibel; rev-only window/head/prev + roundtrip |
| `longest_match` | 0x2B0080 | 536 | deflate.c | parsial | layout state tak kompatibel; rev-only match_start/len vs fixture |
| `check_header` | 0x2B0C44 | 1520 | gzio.c | parsial | GzStream rev {FILE*,transparent,mode,eof} bukan layout gz_stream asli; hanya ret+posisi file yang bisa dibandingkan |
| `destroy` | 0x2B1A00 | 212 | gzio.c | tidak | divergensi shortcut terdokumentasi: rev=gzclose (tutup fd), asli hanya bebaskan state |
| `inflate_blocks` | 0x2B1D3C | 3060 | infblock.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_blocks_free` | 0x2B2930 | 176 | infblock.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_blocks_new` | 0x2B1C64 | 216 | infblock.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_blocks_reset` | 0x2B1BD0 | 148 | infblock.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_blocks_sync_point` | 0x2B2A18 | 16 | infblock.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_set_dictionary` | 0x2B29E0 | 56 | infblock.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_codes` | 0x2B2A84 | 1740 | infcodes.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_codes_free` | 0x2B3150 | 20 | infcodes.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_codes_new` | 0x2B2A28 | 92 | infcodes.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_fast` | 0x2B3164 | 1272 | inffast.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `huft_build` | 0x2B4124 | 1504 | inftrees.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_trees_bits` | 0x2B4040 | 228 | inftrees.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_trees_dynamic` | 0x2B4704 | 432 | inftrees.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_trees_fixed` | 0x2B48B4 | 48 | inftrees.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `inflate_flush` | 0x2B48E4 | 352 | infutil.c | bisa | layout L48 ABI-kompatibel (offset TERAMATI); seed identik kedua sisi, banding ret/state/output/alloc-log |
| `_tr_align` | 0x2B4CF0 | 676 | trees.c | parsial | layout DeflateState/CtData rev sendiri (stride ct_data asli 4B); rev-only tally/build/send + pending di-inflate asli |
| `_tr_flush_block` | 0x2B4F94 | 2172 | trees.c | parsial | layout DeflateState/CtData rev sendiri (stride ct_data asli 4B); rev-only tally/build/send + pending di-inflate asli |
| `_tr_init` | 0x2B4A44 | 80 | trees.c | parsial | layout DeflateState/CtData rev sendiri (stride ct_data asli 4B); rev-only tally/build/send + pending di-inflate asli |
| `_tr_stored_block` | 0x2B4B90 | 352 | trees.c | parsial | layout DeflateState/CtData rev sendiri (stride ct_data asli 4B); rev-only tally/build/send + pending di-inflate asli |
| `_tr_tally` | 0x2B6158 | 168 | trees.c | parsial | layout DeflateState/CtData rev sendiri (stride ct_data asli 4B); rev-only tally/build/send + pending di-inflate asli |
| `build_tree` | 0x2B5810 | 1436 | trees.c | parsial | layout DeflateState/CtData rev sendiri (stride ct_data asli 4B); rev-only tally/build/send + pending di-inflate asli |
| `compress_block` | 0x2B5DAC | 940 | trees.c | parsial | layout DeflateState/CtData rev sendiri (stride ct_data asli 4B); rev-only tally/build/send + pending di-inflate asli |
| `init_block` | 0x2B4A94 | 252 | trees.c | parsial | layout DeflateState/CtData rev sendiri (stride ct_data asli 4B); rev-only tally/build/send + pending di-inflate asli |
| `pqdownheap` | 0x2B6200 | 240 | trees.c | parsial | layout DeflateState/CtData rev sendiri (stride ct_data asli 4B); rev-only tally/build/send + pending di-inflate asli |
| `send_tree` | 0x2B62F0 | 1152 | trees.c | parsial | layout DeflateState/CtData rev sendiri (stride ct_data asli 4B); rev-only tally/build/send + pending di-inflate asli |


## Global ctors paruh pertama (73)

### Kenapa tidak ada yang "bisa" A/B penuh

1. Asimetri first-run vs re-run. Ctor asli sudah jalan saat
   dlopen(libGTASA.so); memanggil `_GLOBAL__sub_I_X` asli lagi di fork
   child adalah run KEDUA di atas global yang sudah ter-konstruk
   (dan mungkin sudah dimutasi case sebelumnya dalam proses yang sama
   sebelum fork — fork mewarisi keadaan itu). Ctor rev belum pernah
   jalan (init_array di-neuter), jadi panggilan rev adalah run
   PERTAMA. Keduanya bukan eksperimen yang sama: container yang
   di-nol-kan, array yang di-ctor ulang, registrasi atexit ganda,
   alokasi bocor, dan InitGameVars/rand/thread tidak idempoten.
2. Storage tidak sebanding. L03 menulis ke `g_globals` miliknya
   sendiri dengan Hooks yang default-nya null (ctor eksternal,
   vtable, atexit dilewati diam-diam bila tak di-bind). L04/L06
   menulis storage extern ber-nama mangled persis (di libdtrev
   ter-resolve ke definisi rev_ chunk game atau stub .comm
   gen_stubs). L05 storage extern + registrasi lewat hook
   `L05RegisterAtexit`. Global asli banyak yang file-local (_ZL*,
   mis. COLMISSION* per-TU) dan tidak bisa di-dlsym; loader hanya
   punya fallback alamat untuk fungsi ledger, bukan data. Jadi
   snapshot global asli per-ctor tidak tersedia generik.
3. Registrasi __cxa_atexit tidak teramati. Child berakhir _exit,
   destruktor tak pernah jalan, loader tak punya hook hitung.
   Interposisi __cxa_atexit di adapter akan mengikat seluruh
   libdtrev (termasuk libc++_shared statis) — terlalu invasif dan
   tetap hanya menghitung sisi rev, karena libGTASA sudah terikat
   ke libc-nya sendiri.

Kesimpulan jujur: bukti terkuat yang tersedia tanpa mengubah loader/
source adalah parsial (smoke rev + efek teramati + harapan dari
source), dan itu TIDAK menaikkan status ke verified menurut aturan
evidence device-test/README.md (A/B direct saja yang boleh).

### Efek global yang bisa diamati (desain parsial)

- L03 (17 di slice): paling teramati. Bind Hooks rev lewat
  `revFn("_ZN13gtasa_lib_l037g_hooksE")` dengan perekam
  cxaAtexit(DtorId,obj)/crgbaCtor + vtable sentinel, poison
  `g_globals` (`rev__ZN13gtasa_lib_l039g_globalsE`) 0xA5, panggil
  ctor rev, periksa store skalar persis (mis. globalColor={1,1,1,1}
  di offset 0x8C, lampu EmuLighting, matriks identitas EmuMatrices,
  container 16B ter-nol) dan urutan/jumlah registrasi hook.
  Draft .cpp mengimplementasikan subset ini. Perhatian: offset
  g_globals harus diverifikasi ulang terhadap L03GlobalCtors.h saat
  integrasi; bound poison 0x600 di draft adalah perkiraan dari
  layout header, bukan ukuran Globals terverifikasi.
- L05 (21): adapter mendefinisikan `L05RegisterAtexit` perekam.
  Ini sekaligus memperbaiki jebakan nyata: tanpa definisi itu,
  gen_stubs.py mengeluarkan `.comm L05RegisterAtexit,64,16` (karena
  simbol tak ada di symtab asli) dan panggilan rev akan melompat ke
  BSS nol = crash. Definisi harus ada di tepat SATU file adapter
  se-build. Yang teramati: nama destruktor yang diregistrasi +
  store skalar ke storage rev_/.comm. Pointer objek dinormalisasi
  sebagai offset terhadap storage-nya bila simbolnya ter-resolve;
  bila tidak, hanya jumlah/nama registrasi.
- L04 (30) + L06 (2): ctor eksternal adalah versi rev_ dan
  __cxa_atexit asli libc (registrasi tak terhitung, destruktor
  terdaftar di DSO libdtrev; child _exit jadi tak jalan). Teramati:
  tidak crash + store skalar ke storage rev_ yang ter-resolve +
  warna COLMISSION lewat hook/ctor rev bila storage-nya ter-resolve
  (nama duplikat antar-TU tetap lokal, sering tidak ter-resolve).
- os_base (3): HID/HIDKeyboard = memset 16B + atexit; OSWrapperInt
  = nol/tulis Points/queries/pointers/keys/gamepads/assetsFiles.
  Re-run asli HID/OSWrapperInt akan menolkan array input/OS yang
  hidup — hanya aman karena fork child, dan tetap bukan A/B.
- Sisi asli, bila tetap ingin disentuh: hanya cek idempotensi
  re-run untuk ctor skalar murni (snapshot global ter-ekspor
  sebelum/sesudah di fork child harus sama), diberi label
  idempotensi, bukan ekuivalensi first-run.

### Klasifikasi ctors

Parsial (50): badan ctor hanya store skalar/memset/container-nol/
warna CRGBA/vec — smoke rev + efek teramati di atas masuk akal.
Tidak (23): ctor eksternal ber-state, alokasi, thread, rand,
InitGameVars, registrasi container, atau penulisan destruktif besar:
AEAudioHardwarePC (thread), AEDataStream (Initialise),
AEStreamingChannel (malloc), AEWeatherAudioEntity, AnimManager,
AudioEngine, BoneNode, Camera (rand + CPad::GetPad), ClothesBuilder,
ControllerConfig (InitDefaultControlConfiguration), CutsceneMgr_overlay,
Frontend (CMenuManager ctor), FurnitureManager, IKChain,
InteriorManager, MemoryMgr (CMemoryHeap ctor), MobileMenu
(InitGameVars), ModelInfo, OSWrapperInt, PedGroup, PedIntelligence,
Placeable, ProcObjects. Untuk kelompok tidak, bahkan smoke rev
berisiko (ctor rev_ eksternal bisa mengasumsikan game state; preseden
crash FxManager_c di neuter_init.py) — bila integrator tetap
menjalankannya, satu ctor per case agar crash terisolasi dan tercatat,
tanpa simbol klaim.

### Risiko ctors

- Memanggil ctor rev mengotori global rev untuk case berikutnya
  dalam fork yang sama; urutan case dan pengulangan panggilan harus
  dianggap stateful (draft memanggil tiap ctor sekali per case).
- Hooks L03 yang di-bind adapter mengubah perilaku rev dibanding
  default null; catat binding-nya, jangan bandingkan dengan asli.
- Storage .comm stub ukurannya dari symtab asli; menulis di luar
  ukuran itu (objek rev lebih besar) mengkorupsi BSS tetangga.
- Registrasi atexit rev menumpuk di DSO; proses runner tidak pernah
  dlclose libdtrev, jadi destruktor tidak jalan — aman, tetapi
  jangan menambahkan dlclose.
- Batas slice: lihat catatan 147 vs 143 di atas.

| Fungsi | Alamat | Ukuran | Source | Kelas | Alasan |
|---|---|---:|---|---|---|
| `_GLOBAL__sub_I_2dEffect.cpp` | 0x2385F0 | 1872 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_AEAudioHardwarePC.cpp` | 0x234528 | 324 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_AEDataStream.cpp` | 0x23466C | 12 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_AEMP3BankLoader.cpp` | 0x232850 | 112 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_AEPedSpeechAudioEntity.cpp` | 0x23467C | 24 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_AESoundManager.cpp` | 0x234694 | 64 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_AEStreamingChannel.cpp` | 0x2346D4 | 32 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_AEWeatherAudioEntity.cpp` | 0x2346F4 | 128 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_AnimManager.cpp` | 0x2344A4 | 132 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_AudioEngine.cpp` | 0x234774 | 272 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_Automobile.cpp` | 0x237BC0 | 296 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Bike.cpp` | 0x237CE8 | 320 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_BoneNode.cpp` | 0x2373EC | 92 | L05GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_BreakObject.cpp` | 0x2366B4 | 64 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Camera.cpp` | 0x2348D4 | 940 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_ClothesBuilder.cpp` | 0x236884 | 100 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_ControllerConfig.cpp` | 0x234C80 | 84 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_Coronas.cpp` | 0x238E38 | 124 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_CustomBuildingDNPipeline.cpp` | 0x232CE8 | 124 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_CustomCarEnvMapPipeline.cpp` | 0x232D64 | 124 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_CutsceneMgr_overlay.cpp` | 0x23690C | 60 | L05GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_EmuImmRendering.cpp` | 0x231AAC | 56 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_EmuLighting.cpp` | 0x231AE4 | 472 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_EmuMatrices.cpp` | 0x231CBC | 1484 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Entity.cpp` | 0x234CD4 | 124 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Events.cpp` | 0x234054 | 248 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Explosion.cpp` | 0x239D90 | 52 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Fire.cpp` | 0x234D50 | 200 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Floater.cpp` | 0x237E50 | 36 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Frontend.cpp` | 0x235D00 | 88 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_FurnitureManager.cpp` | 0x2364C8 | 184 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_Game.cpp` | 0x234E18 | 124 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Gangs.cpp` | 0x236B84 | 156 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_GenericGameStorage_overlap.cpp` | 0x2369C4 | 124 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_HID.cpp` | 0x232914 | 32 | L43LibInputZip.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_HIDKeyboard.cpp` | 0x232934 | 32 | L43LibInputZip.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_HandObject.cpp` | 0x2366F4 | 124 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Heli.cpp` | 0x237EC0 | 36 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_IKChain.cpp` | 0x237448 | 60 | L05GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_ImplArrays.cpp` | 0x232288 | 68 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Init_overlay.cpp` | 0x236948 | 124 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_InteriorManager.cpp` | 0x236580 | 60 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_LoadMonitor.cpp` | 0x234E94 | 112 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Main.cpp` | 0x234F04 | 124 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_MemoryMgr.cpp` | 0x239D50 | 64 | L06GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_MobileMenu.cpp` | 0x232954 | 112 | L03GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_ModelInfo.cpp` | 0x23414C | 740 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_ModelInfoAccel.cpp` | 0x234430 | 28 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_NetMessages.cpp` | 0x2365BC | 124 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_OALManagement.cpp` | 0x2328C0 | 84 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_OSWrapperInt.cpp` | 0x232564 | 748 | L44LibStringUtils.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_Object.cpp` | 0x236770 | 124 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_OctTree.cpp` | 0x2368E8 | 36 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_PC_GrassRenderer.cpp` | 0x232DE0 | 32 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_PC_PlantsMgr.cpp` | 0x232E08 | 96 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Pad.cpp` | 0x234F84 | 404 | L04GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Ped.cpp` | 0x236C20 | 488 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_PedAttractor.cpp` | 0x236E08 | 84 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_PedFight.cpp` | 0x236E5C | 124 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_PedGroup.cpp` | 0x236F94 | 848 | L05GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_PedIntelligence.cpp` | 0x2372E4 | 60 | L05GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_PedTaskRecord.cpp` | 0x237324 | 76 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Placeable.cpp` | 0x235118 | 152 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_Planes.cpp` | 0x237EE4 | 152 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_PlantSurfPropMgr.cpp` | 0x2385D4 | 20 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_Population.cpp` | 0x237370 | 124 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_PostEffects.cpp` | 0x239574 | 472 | L05GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_ProcObjects.cpp` | 0x2367EC | 132 | L04GlobalCtors.cpp | tidak | ctor eksternal/state/alloc/thread/rand/InitGameVars — re-run asli tak setara first-run rev, efek tak teramati generik |
| `_GLOBAL__sub_I_ProjectileInfo.cpp` | 0x239DC4 | 124 | L06GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_RQBuffer.cpp` | 0x2323AC | 40 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_RQES2Buffer.cpp` | 0x2322CC | 40 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_RQES2Shader.cpp` | 0x2322F4 | 108 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |
| `_GLOBAL__sub_I_RQES2Texture.cpp` | 0x232360 | 76 | L03GlobalCtors.cpp | parsial | skalar/memset/container-nol/warna saja — rev-only smoke + store/registrasi teramati, tanpa klaim verified |


## Checklist integrasi (untuk integrator, bukan dikerjakan di sini)

1. Salin 3 case zlib + case smoke ctor dari draft .cpp ke
   `device-test/native/tests/` (file baru atau test_lib2.cpp),
   perbaiki include framework, pastikan nama case unik
   (gen_includes.py menolak duplikat).
2. Pastikan `L05RegisterAtexit` didefinisikan tepat sekali se-build
   dan tidak ada adapter lain yang mendefinisikannya.
3. Verifikasi offset/ukuran g_globals L03 dan bound poison terhadap
   header sebelum menjalankan; sesuaikan cek store per ctor.
4. Build APK + jalankan filter case baru di perangkat; hanya 15
   fungsi zlib L48 yang boleh naik verified bila case-nya lulus.
   Case parsial/tidak tidak mencantumkan simbol apa pun.
5. Konfirmasi batas paruh ctors (73/74, mulai Radar) dengan slice
   paruh kedua sebelum ada yang mengklaim cakupan ctors.

## Ringkasan hitungan

| Kelompok | Bisa | Parsial | Tidak | Total |
|---|---:|---:|---:|---:|
| zlib internal | 15 | 14 | 3 | 32 |
| global ctors paruh pertama | 0 | 50 | 23 | 73 |
| **Total** | **15** | **64** | **26** | **105** |
