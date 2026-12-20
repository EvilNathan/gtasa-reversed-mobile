# Batch38 slice A — library/OpenAL/png/jpeg: sisa unverified + fix siap integrasi

HEAD `a61c600`, verified 14.098/18.265 (library 1.459/2.108,
unverified library 649). Analisis host saja; ADB tidak dipakai
(koordinator sedang run perangkat), tidak ada klaim verified baru.
Acuan hasil: `~/workspace/gtasa-results/2026-12-19-58cd5be/`
(run penuh terakhir) ditimpa per-case oleh `2026-12-19-batch34/`
(rerun subset). Fix batch36+37 sudah terintegrasi di HEAD dan
BELUM rerun saat laporan ini ditulis — jangan terapkan ulang:
passthrough recorder batch2-5, nama sink/global, jpeg zeroing,
png `png_safe_execute` jmp_buf stack + `png_image_free_function`
+ validasi direct, jpeg JDCT_FLOAT/fill fixture, OpenAL
AppendList terminator, MobConfigValue `e[2]`, DecRef
close-by-Type + al_free walk, channel preset 9x-1, wave15al
reset loopback asli, alc1 mob/config/refcount fixture.
Disasm orig read-only dari
`~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`
(SHA-256 `ab39a4ce…`, llvm-objdump-23); TARGET.md tidak disentuh.
Label: TERAMATI = ledger/jsonl/disasm/source/host-repro yang
dibaca; INFERENSI = deduksi; BELUM TERBUKTI = butuh rerun device.

File yang ditulis slice ini: hanya laporan ini. Semua fix di
bawah adalah usulan persis untuk integrator/pemilik file.

## 0. Peta sisa unverified library (TERAMATI, hitung ledger x jsonl)

Kategori per simbol dari case terbaiknya di run acuan:
only-fail 327, only-crash 272, timeout-tanpa-pass 9,
mixed fail/crash 1, pass-tapi-veto/belum-apply 2,
tanpa case di run acuan 37.

| direktori source | unverified | fail | crash | timeout | no-case | pass-veto |
|---|---:|---:|---:|---:|---:|---:|
| openal | 175 | 6 | 126 | 8 | 35 | 0 |
| jpeg | 89 | 42 | 44 | 0 | 2 | 1 mixed |
| mpg123 | 75 | 64 | 11 | 0 | 0 | 0 |
| os_android | 71 | 29 | 42 | 0 | 0 | 0 |
| nv_libs | 71 | 50 | 20 | 1 | 0 | 0 |
| game_service | 60 | 53 | 5 | 0 | 0 | 2 |
| war_media | 41 | 41 | 0 | 0 | 0 | 0 |
| libpng | 25 | 18 | 7 | 0 | 0 | 0 |
| zlib | 20 | 5 | 15 | 0 | 0 | 0 |
| global_ctors | 14 | 14 | 0 | 0 | 0 | 0 |
| os_base | 6 | 5 | 1 | 0 | 0 | 0 |
| lain | 2 | 0 | 1 | 0 | 1 | 0 |

No-case 37 bukan lubang adapter baru: 35 OpenAL adalah case
libalc yang belum jalan karena run macet di
`alc1_append_device_lists` (partial 4 case), 2 jpeg adalah
baris ledger duplikat `compress_output` dua alamat
(0x5638E0/0x56AE54, case-nya memakai sufiks `@alamat`), 1
`__cxx_global_array_dtor` struktural. Rerun libalc utuh
(batch37 §urutan) yang membuktikan 35 itu, bukan adapter baru.

Fokus slice ini OpenAL/png/jpeg. mpg123 (synth fail ribuan
check, id3, readers), war_media/game_service (global/JNI
fixture), nv_libs, os_android diringkas di §6 saja.

## 1. P0 PNG — seed wave15png abort: 64 case write pass vakum, 8 colorspace fail sampah stack

Ini temuan terbesar slice ini; akar TERAMATI penuh, bukan
divergensi rev.

- `w15_png_colorspace_0..7` fail 1/6 check:
  `snapshot diff @8 orig=00 rev=12..19` (naik 1 per entry —
  pola residu stack, bukan field colorspace; `y_red` sah
  33000 = byte `e8`).
- `device-test/native/tests/test_wave15_lib.cpp`
  `pngSeedInfo` memasang teks zTXt dengan
  `texts[1].compression = -2`. Nilai sah libpng ini hanya
  -1 (tEXt), 0 (zTXt), 1/2 (iTXt): orig
  `png_set_text_2` 0x2A4058 memeriksa
  `(unsigned)(compression+1) < 4` (0x2A4144-0x2A414C),
  rev `L15PngSet.cpp:551` sama persis. Jadi -2 ditolak
  kedua sisi dengan `png_chunk_report(...,1)`.
- Di luar chunk-header, `png_chunk_report` error=1 memanggil
  `png_error` (rev `L18PngRead.cpp:368-372`), yang memanggil
  `error_fn` fixture `pngErrFn` = longjmp ke `s.jb` yang
  dipasang `pngWriteSetup` sebelum seed. Akibatnya
  `pngWriteSetup` return false di tengah seed (pCAL/sCAL/
  unknown-chunk sesudah teks tidak pernah terpasang), sesudah
  tepat 2 check tercatat (create_write + create_info non-null).
- `pngWriteEntry` return diam-diam saat setup sisi-0 gagal:
  body tidak jalan sama sekali, case pass dengan checks=2.
  TERAMATI jsonl wave15png: write_struct/chunk_a/b/c/
  pipeline/setters masing-masing 8/8 pass checks=2 (48 case),
  write_setters2 8/8 checks=3 dan write_row_internals 8/8
  checks=4 (check tambahan di luar `pngWriteEntry`) — total
  64 case write yang pass-nya vakum. Simbol yang diklaim
  case-case itu saat ini verified di ledger; bukti A/B-nya
  tidak pernah menjalankan fungsi yang diklaim.
- Body colorspace/icc_gamma/longjmp_safe memakai pola
  `continue` saat setup gagal lalu membandingkan snapshot
  yang tidak pernah ditulis (stack tak terinisialisasi) —
  itulah diff @8 di atas. icc_gamma/longjmp_safe kebetulan
  pass karena snapshot/residu cocok, bukan karena body jalan.
- Bukti host (rev, `build-host/libgtarev.a`, error_fn longjmp
  persis fixture): `png_set_text` comp=-2 ->
  `ERRFN text compression mode is out of range -> longjmp`,
  setup abort; comp=0 -> OK, `num_text=3`. Seed subset
  gAMA/cHRM/sRGB/iCCP rev sehat: gamma=45455, y_red=33000.

Fix persis (fixture, `test_wave15_lib.cpp`):

1. `texts[1] = {0, 0, "Comment", ...}` (zTXt = 0, bukan -2)
   + koreksi komentar di atasnya bila ada yang menyebut -2.
2. Fail-closed agar kelas bug ini tidak terulang diam-diam:
   di `pngWriteEntry`, setup gagal harus
   `c.check(false, "pngWriteSetup failed (seed abort?)")`
   sebelum return; pola yang sama di body colorspace/
   icc_gamma/longjmp_safe (jangan `continue` lalu bandingkan
   snapshot kosong) dan di `pngReadEntry`. Inisialisasi
   `snap`/`infoSnap` dengan pola 0xA5 juga, supaya snapshot
   kosong terlihat sebagai diff pola, bukan residu stack.
3. Sesudah fix, rerun grup `wave15png` UTUH. Ekspektasi
   INFERENSI: checks write naik dari 2 ke belasan per case,
   colorspace snapshot membandingkan struct sungguhan.
   BELUM TERBUKTI: apakah body write/colorspace kemudian
   pass atau membuka divergensi rev lapis berikutnya
   (seed kini memasang teks/pCAL/sCAL/unknown sungguhan).
4. Keputusan integrator (di luar slice): simbol yang
   verified-nya hanya ditopang 64 case vakum itu sebaiknya
   diperlakukan vetoed sampai rerun wave15png sesudah fix
   membuktikan pass sungguhan; jangan naikkan klaim baru
   dari grup ini sebelum rerun itu. Ledger tidak diubah
   slice ini.

Catatan terkait: `w15_png_push_a/b` fail
`progressive last row diff @64 orig=01 rev=7c` (9 case,
1 simbol per case) tidak memakai seed ini (read fixture);
itu divergensi/fixture progressive terpisah, BELUM
TERBUKTI akarnya — jangan dicampur dengan fix di atas.
Diag yang diminta bila bertahan: satu case push_a orig-saja
vs rev-saja dengan row callback dicatat per pass, tanpa klaim.

## 2. P1 OpenAL — `alc_null_probe` global salah + lebar `alc*ListSize` + AppendList nama kosong

Tiga bug rev satu keluarga, semua TERAMATI disasm/nm.

### 2a. alc_null_probe menulis global karangan

- Orig 0x313A4C: `type!=0` return; selain itu realloc
  `alcAllDevicesList` (0x8B40C0) sebesar
  `alcAllDevicesListSize` (0x8B40C8) + 11, tulis
  `"No Output\0"` di offset size, size += 10, byte
  terminator kosong di `list[size]`. Persis pola
  `alc_opensl_probe` rev yang sudah benar.
- Rev `source/library/openal/L37AlBackends.cpp:240-254`
  menulis `L37PlaybackDeviceList/Len`, global yang tidak
  dibaca siapa pun; `alcGetString(ALC_ALL_DEVICES_SPECIFIER)`
  rev tidak akan pernah melihat "No Output" dari probe ini.
  Fixture `alc1_null_probe_list` (test_wave19.cpp) memang
  ditandai "DIPERKIRAKAN GAGAL di rev" — case itu belum
  pernah jalan (libalc macet sebelumnya).
- Fix persis: di `L37AlBackends.cpp` ganti target ke
  `alcAllDevicesList/alcAllDevicesListSize` (extern
  `char*` + `std::size_t`, pola `L36AlConfigListener.h:187-188`),
  hapus definisi `L37PlaybackDeviceList/Len` dan deklarasinya
  di `L37AlBackends.h:76-77` (cek tidak ada pemakai lain:
  grep menunjukkan hanya definisi + probe itu sendiri).
  Log gagal realloc tetap `al_print("(EE)","AppendList",...)`
  tetapi gate-nya samakan dengan opensl probe (`LogLevel`
  plain, bukan `L37AlLogLevel`) — orig membaca LogLevel
  yang sama di 0x313AB4-0x313AC0 (GOT slot LogLevel).
  Komentar fixture "DIPERKIRAKAN GAGAL" dihapus sesudah fix.

### 2b. alcAllDevicesListSize/alcCaptureDeviceListSize rev 4 byte, orig 8 byte

- TERAMATI `llvm-nm -S`: orig kedua size 8 byte
  (0x8B40C8/0x8B40D8, `ldr/str x` di AppendAll/Capture
  0x2F9834/0x2F98F8 dan alc_null_probe); rev
  `build-android/libgtarev.a` keduanya 4 byte karena
  `L32Alc.cpp:23-24` mendefinisikan `ALCsizei` (int) dan
  `L32Alc.h:326` mendeklarasikan sama.
- `L36AlConfigListener` sudah mendeklarasikan
  `std::size_t alcAllDevicesListSize` dan menulis 8 byte
  (opensl_probe) di atas objek 4 byte itu — 4 byte atas
  menimpa global tetangga di .bss rev. INFERENSI kuat ini
  bisa mengkorupsi `alcCaptureDeviceListSize` (definisi
  berikutnya di L32) saat opensl_probe jalan sesudah
  capture append; fixture append memang urutan itu, tetapi
  `alcGetString` capture tidak membaca size selama list
  non-null, jadi belum terlihat sebagai fail.
- Fix persis: `L32Alc.h:326` + `L32Alc.cpp:23-24` ubah ke
  `std::size_t` (tambah `<cstddef>` bila belum ada di
  header), `AppendList` signature `ALCsizei*` ->
  `std::size_t*` dan buang cast `(ALCsizei)len` di
  `L32Alc.cpp:68-86`. Pemakai lain hanya AppendAll/Capture
  + reset di alc_cleanup/ProbePlayback/ProbeCapture
  (penugasan 0, aman). Host test L36 sudah mendefinisikan
  stub `std::size_t`, konsisten.

### 2c. AppendList nama kosong: orig no-op, rev menambah string kosong

- Orig AppendAll 0x2F984C-0x2F9854: `strlen(name)==0` ->
  return tanpa realloc/terminator. AppendCapture sama.
- Rev `AppendList` menambah 1 byte kosong + terminator.
  Belum ada fixture yang meng-append "" (append fixture
  memakai nama unik), jadi BELUM TERBUKTI sebagai fail
  device; ini divergensi statis murni.
- Fix persis: di awal `AppendList` (L32Alc.cpp) tambah
  `if (name[0] == '\0') return;` sesudah hitung len
  (`if (len == 1) return;` dengan len=strlen+1 yang ada).
  Sekalian tambahkan append "" ke `alc1_append_terminator`
  di antara dua nama unik agar oracle mengunci perilaku ini.

Urutan: 2b dulu (tipe), lalu 2a (memakai tipe itu), 2c
sekalian. Rerun `libalc` utuh membuktikan ketiganya +
35 simbol no-case §0.

## 3. P2 JPEG — `jpeg_huffman_dct_helpers` fail sampah malloc, bukan divergensi rev

- Fail 4/1753 check, pertama
  `jpeg_make_c_derived_tbl table diff @44 orig=ff rev=72`.
  Offset 44 = `ehufco[11]`; simbol 0x0B tidak ada di tabel
  AC luminance fixture, jadi entri itu tidak pernah ditulis.
- Orig 0x564834 hanya `memset(dtbl+0x400, 0, 0x100)`
  (ehufsi, 0x5649F0-0x5649FC); ehufco simbol tak terpakai
  adalah isi malloc apa adanya. Rev `L08Jpeg.cpp:421-470`
  sama persis (memset ehufsi saja). Keduanya benar.
- Fixture `test_lib_compress.cpp:137`
  `FakeAllocSmall` = `malloc` polos, lalu `expectMem`
  membandingkan seluruh `CDerivedTbl` 0x500 termasuk
  ehufco tak tertulis — membandingkan sampah heap dua
  alokasi berbeda. Empat fail = c-table AC/DC + d-table
  AC/DC (look_nbits/look_sym tak terpakai, pola sama).
- Fix persis fixture (oracle tidak dilemahkan; field
  tertulis tetap dibandingkan byte-exact, field tak
  tertulis jadi pola deterministik yang juga membuktikan
  tidak ditulis):
  ```cpp
  void* FakeAllocSmall(void*, int, size_t n) {
      void* p = std::malloc(n);
      if (p) std::memset(p, 0xA5, n);
      return p;
  }
  ```
  `FakeAllocSmall` hanya dipakai FakeCinfo case ini
  (grep: definisi + 1 penugasan). Jangan ubah rev untuk
  menolkan ehufco — itu menyimpang dari orig.
- Simbol yang terblokir case ini: jdiv_round_up (mixed
  fail/crash satu-satunya di library), jpeg_make_c/d_
  derived_tbl + fdct/idct/quality_scaling/std_error yang
  belum verified dari case ini. Rerun grup `lib` sesudah fix.

Cluster jpeg lain (BELUM TERBUKTI, jangan fix buta):
`jpegd_mem_mgr` crash 11 (16 simbol), `jpegd_internal_
controllers` crash 11 (3), `w29_jpeg` crash 11 (4),
batch jpeg leaf/main/comp crash 11 (batch36 zeroing +
batch37 audit, belum rerun), `w27_jpeg_huff/coef/master`
fail rets (sizes sama, diff satu lane: huff @155
orig=1659895808 rev=15728640; coef @14 orig=8 rev=0;
master sizes 694/700 diff @311 orig=0 rev=1),
`jpegd_lifecycle/error_mgr/huff_idct` fail kecil.
Diag yang diminta, satu run tanpa klaim, pola batch35:
split per simbol orig-saja/rev-saja untuk mem_mgr
(alloc_small/large/sarray/barray/request/realize/access/
free_pool/self_destruct dengan fabrikasi yang sama) dan
internal_controllers; simbol pertama yang crash di satu
sisi saja melokalisasi fixture vs rev. Untuk w27, lane
diff tunggal dengan bytes/vals/log ok INFERENSI kuat
adalah return-register/sisa struct tak terinisialisasi di
fixture rets, bukan logika — buktikan dengan inisialisasi
pola rets sebelum mengubah rev.

## 4. P3 PNG — `png_create_colormap_entry` encoding tak valid: orig error, rev diam

- `pngread_colormap_entry_direct` fail 177/1764, pertama
  `create_colormap_entry jumped orig=1 rev=0` pada iterasi
  pertama fixture (format 0, encoding 0).
- Orig 0x297988: encoding 3 diselesaikan dulu
  (display->encoding / DetermineEncoding, 0x297A10-0x297A9C),
  lalu switch encoding-1: di luar 1..4 jatuh ke tail
  0x297BE0 yang membandingkan encoding dengan bytes-per-
  channel dan `png_error("bad encoding (internal error)")`
  di 0x297DCC (string 0x7167AA TERAMATI).
- Rev `L18PngRead.cpp:1627-1717`: encoding 3 diselesaikan,
  tetapi tidak ada validasi; encoding 0/5+ jatuh ke
  `default: lin = in*257` dan menulis entri seolah sah.
  `decode_gamma` rev di file yang sama sudah error untuk
  encoding tak dikenal — create_entry yang tertinggal.
- Fix persis rev, sesudah blok `if (encoding == 3) {...}`
  dan sebelum konversi:
  ```cpp
  if (encoding < 1 || encoding > 4)
      png_error(png_ptr, "bad encoding (internal error)");
  ```
  Perhatian: jalur internal sah hanya memakai encoding
  1 (make_ga/rgb) dan 3 (read_colormap) — grep pemanggil
  rev mengkonfirmasi, jadi validasi ini tidak memutus
  jalur simplified. BELUM TERBUKTI apakah 177 fail semua
  dari encoding 0 saja atau ada lapis berikutnya
  (premultiply/format) sesudahnya; rerun
  `libpngread` yang membuktikan.
- `pngread_simplified_colormap` fail 249/480
  (`diff @29 orig=00 rev=01`, iterasi pertama ct0/bd1/
  fmt8/bg0) adalah jalur berbeda (read_colormap ->
  colormapped, processing 0): BELUM TERBUKTI akarnya,
  jangan klaim fix encoding di atas menyelesaikannya.
  INFERENSI awal: indeks buffer baris-1 piksel-8 (stride
  21) rev=1 orig=0 pada gray 1-bit — kandidat packing/
  expand sub-byte atau entries/gray_ramp untuk bd<8.
  Diag yang diminta: case diag satu kombinasi
  (ct0,bd1,fmt8,bg0) dengan buffer+colormap+entries+
  message dicetak kedua sisi, tanpa klaim, sebelum
  mengubah rev. Batch37 safe_execute/direct-validation
  fix juga belum rerun untuk case_batch2_png (crash 6,
  7 simbol write/header) dan case_batch3_png (fail,
  6 simbol direct/colormap/composite/background) —
  rerun batch2/batch3 dulu, baru triase sisa png dari
  hasil baru, bukan dari jsonl lama ini.

## 5. OpenAL crash cluster tersisa (belum terbukti — diag, bukan fix buta)

Di luar libalc/wave15al yang sudah ditangani batch36/37,
crash OpenAL terkonsentrasi di case live-context/fabrikasi
wave20 + batch lama:

| case | status | simbol unverified |
|---|---|---:|
| library/openal_efx_livecontext | crash 6 | 17 |
| libsrcbuf/openal_source_vec_core | crash 6 | 14 |
| libsrcbuf/openal_source_queue_state | crash 6 | 3 |
| libsrcbuf/openal_buffer_data_pcm + delete_release | crash 11/6 | 2 |
| batch/batch_openal_process/release/jni_print/mixdirect | crash 11 | 4+4+5+2 |
| batch/batch_openal_thread_backend | fail assert2 GOT | 8 |
| wave29/w29_openal_misc | crash 11 | 8 |
| batch6/case_batch6_mixer | crash 11 | 5 |

Yang sudah disingkirkan statis: LogFile null bukan akar
efx/source (revAlcInit/OpenSides memanggil alc_init rev,
orig alc_init jalan saat load, LogFile=stderr kedua sisi;
pola config_parse batch37 tidak berlaku di sini).
Kandidat INFERENSI crash 6 (abort): assert mutex rev
(`EnterCS/LeaveCS` L32, helpers L35) atas mutex fabrikasi
FakeWorld, atau `al_print` dari jalur error dengan
LogLevel plain bersama. Kandidat crash 11: fabrikasi
device/context/source (FakeWorld seed limit/map/Funcs)
atau backend thread asli di luar claim (batch36 §5 risiko
yang sama untuk thread_backend).
Tidak ada fix rev yang terbukti statis untuk cluster ini;
mengubah rev/fixture tanpa lokalisasi hanya mengaburkan
oracle. Diag yang diminta, satu run tanpa klaim per grup:
split efx per keluarga (effect/filter/auxslot) dan per
fase (open/create/make-current/gen/set/get/delete/close),
source_vec per tier (A nocontext / B fabrikasi / C wrapper),
masing-masing orig-saja lalu rev-saja; catat fase terakhir
yang selesai. Sesudah lokalisasi baru fix.
`batch_openal_thread_backend` fail `assert2 GOT` adalah
sisa batch36 (passthrough+filter reloc belum rerun) —
rerun grup `batch` dulu sebelum diag baru.

## 6. Sisa library di luar fokus (ringkas, untuk pemilik slice lain)

- mpg123 75 unverified, fail dominan: synth s16/8bit/real/
  s32 ~2000 fail dari 9840 check per case (buffs/out),
  synth_wrap, cpu_opt/misc decwin, id3 v23 diff @0
  orig=02 rev=00, ntom set_pointer bitindex orig=0 rev=99,
  readers feed/stream state, frame_info set_frameseek
  orig=100 rev=99. Pola INFERENSI: satu-dua divergensi
  inti synth/decode-table yang merambat ke ribuan check,
  bukan 75 bug terpisah. Batch36 passthrough menangani
  crash batch2/3 mpg123, belum rerun.
- war_media 41/41 fail, game_service 53 fail + 2 pass-veto:
  firstFail dominan global war_media tak ter-resolve dan
  JNI log NewObject vs CallVoid — fixture/global, bukan
  logika per simbol. Batch37 nama sink/global sebagian
  menangani keluarga ini di batch4/5, belum rerun.
- nv_libs 50 fail (s_initEGL, NVEventPauseEvent, hhdds
  flip diff), os_android 42 crash (oswrapper tmpfile 12
  simbol crash 11 terbesar), zlib 15 crash (deflate/trees
  batch4), global_ctors 14 fail. Semua menunggu rerun
  batch36/37 sebelum triase ulang; jangan triase dari
  jsonl 58cd5be untuk cluster yang sudah disentuh itu.

## 7. Urutan integrasi + rerun yang diminta

1. Fix §1 (teks -2 -> 0 + fail-closed) lalu rerun
   `wave15png` utuh. Ini mengubah bukti 64 case + 8
   colorspace; perlakukan klaim lama grup ini sebagai
   vetoed sampai rerun ini hijau sungguhan.
2. Fix §2 (size_t, alc_null_probe, AppendList kosong)
   lalu rerun `libalc` utuh + `wave15al`.
3. Fix §3 (FakeAllocSmall pola 0xA5) lalu rerun grup `lib`.
4. Fix §4 (validasi encoding) lalu rerun `libpngread`;
   diag simplified_colormap satu kombinasi bila masih fail.
5. Rerun batch2/batch3 (png), batch (jpeg leaf/main/comp +
   openal thread), batch4/5 library — membuktikan
   batch36/37 — baru diag §5/§3-jpeg untuk crash yang
   bertahan, satu run tanpa klaim per grup.

Verifikasi host slice ini: hitung ledger x jsonl (skrip
sekali jalan, angka §0), disasm alc_null_probe/
AppendAll/Capture/png_set_text_2/png_create_colormap_entry/
jpeg_make_c_derived_tbl, `llvm-nm -S` lebar size, repro
host rev png_set_text -2 abort vs 0 OK dan seed colorspace
subset sehat. Tidak ada file source/fixture/ledger yang
diubah; tidak commit/push; samptest/TARGET tidak disentuh.
