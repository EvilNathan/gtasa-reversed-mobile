# Proposal A/B: mpg123 readers + frame (L22 + L23) — worker 7/10 library1

Status: DRAFT proposal, belum dijalankan di perangkat. Tidak ada source/
ledger/file bersama yang disentuh; draft adapter ada di
`mpg123-readers-frame.cpp` di folder yang sama (belum di `native/tests/`,
belum terdaftar di cases.inc).

## 1. Cakupan terverifikasi dari ledger

TERAMATI dari `ledger/status-overrides.csv` (dihitung ulang, bukan dari
brief): mpg123 total 272 fungsi, 88 verified, 184 reversed. Slice ini:

| Chunk | Fungsi | Verified | Belum |
|---|---:|---:|---:|
| `source/library/mpg123/L22MpgReaders.cpp` (readers.c) | 41 | 0 | **41** |
| `source/library/mpg123/L23MpgFrame.cpp` (frame.c + synth_mono.h) | 50 | 0 | **50** |
| Total slice | 91 | 0 | **91** |

Semua 91 nama ada di `device-test/native/ledger.inc` (tanpa duplikat),
jadi `dt::Ctx::pair` bisa me-resolve sisi original lewat fallback
base+addr ledger (loader.cpp `OrigSym`) dan sisi reversed lewat
`rev_<nama>`. Tidak ada DT_TEST existing yang mencantumkan satu pun dari
91 simbol ini (dicek grep `native/tests/*.cpp`): decode publik di
`test_lib2.cpp` (`case_mpg123_feed`, stream sintetis MPEG1 L3 128k
payload nol) sudah verified untuk API publik L21, tetapi fungsi internal
readers/frame yang ikut berjalan di dalamnya **tidak dikreditkan** —
sesuai aturan framework.h, daftar DT_TEST = fungsi yang dipanggil
langsung di kedua sisi. Jadi jalan naik verified untuk 91 ini adalah
adapter direct-call, ditambah matriks decode end-to-end sebagai bukti
perilaku PCM/seek (bukan pengganti direct call).

Pola yang diikuti dari adapter existing:

- `test_lib_media.cpp`: handle mpg123 = buffer mentah 0xb820, field
  dibandingkan pada offset yang sama, fn-ptr milik masing-masing sisi
  (do_layer) sengaja tidak dibandingkan; `p.flags` QUIET (0x20) di
  +0xb580 agar jalur error diam.
- `test_lib2.cpp` `case_mpg123_feed`: handle asli per sisi via
  `mpg123_new` + `mpg123_param(h, 2 /*ADD_FLAGS*/, 0x20 /*QUIET*/, 0)`,
  feed chunked, bandingkan ret/done/audio persis, split seg/sub agar
  satu crash tidak menjatuhkan segmen lain (pelajaran wave 5–13 di
  RESULTS.md: per-entry splitting, simbol terblokir per crash kecil).
- `test_lib2.cpp` gz: memfd via `syscall(SYS_memfd_create)` untuk fd
  seekable tanpa filesystem — kunci untuk readers stream tanpa cache game.
- `test_audio_util.cpp`: struct ABI lokal + static_assert, header source
  tidak di-include, fungsi yang menyentuh state global/file sengaja
  dipisah/dinyatakan tidak diuji.
- Host test `tests/test_lib_l22_mpg123.cpp` / `test_lib_l23_mpg123.cpp`
  sudah membuktikan seeding-nya: scripted byte source, FakeIo callback,
  fake stereo synth untuk 24 synth_mono/m2s, offset field frame. Draft
  adapter di bawah pada dasarnya memporting seeding itu ke A/B dua sisi.

## 2. Klasifikasi: bisa / parsial / tidak-bisa

Ringkasan: **82 bisa direct A/B penuh, 9 parsial (branch/domain
tertentu tidak terjangkau wajar), 0 tidak-bisa total.** Tidak ada fungsi
di slice ini yang butuh state game/render/audio device; semuanya state
handle + fd/buffer yang bisa difabrikasi identik di kedua sisi.

### 2.1 L22 readers (41)

Bisa (36): `INT123_open_feed`, `INT123_feed_more`,
`INT123_feed_set_pos`, `INT123_open_bad`, 11× `bad_*` (`bad_init`,
`bad_close`, `bad_fullread`, `bad_head_read`, `bad_head_shift`,
`bad_skip_bytes`, `bad_read_frame_body`, `bad_back_bytes`,
`bad_seek_frame`, `bad_tell`, `bad_rewind`), `default_init`,
`stream_close`, `plain_fullread`, `generic_head_read`,
`generic_head_shift`, `stream_skip_bytes`, `generic_read_frame_body`,
`stream_back_bytes`, `generic_tell`, `stream_rewind`, `feed_init`,
`feed_read`, `feed_skip_bytes`, `feed_back_bytes`, `feed_seek_frame`,
`buffered_forget`, `plain_read`, `posix_read`, `posix_lseek`,
`nix_lseek`, `INT123_open_stream_handle`.

- `bad_*` trivial: semua set `err=0x18` return -1; `bad_close`/
  `bad_rewind` no-op void — buktikan err/state tidak berubah.
- Feed/buffer-chain: bangun chain lewat `bc_add` sendiri di kedua sisi,
  bandingkan scalar chain (size/pos/firstpos/fileoff, per-buffy
  size/alloc) + isi byte, bukan alamat data. Ukuran melintasi batas
  alloc minimum 4096 dan coalesce ke sisa ruang buffy terakhir;
  `INT123_feed_set_pos` di dalam/di tepi (`pos == fileoff+size`)/di luar
  buffer (quirk return = akhir buffer); `buffered_forget` sebagian/
  penuh/tidak ada; need-more -10 dan reset `pos=firstpos`.
- Stream: twin memfd isi identik → `default_init` seekable, probe
  ID3v1 128 byte di akhir (`TAG` → filelen-128, flag ID3TAG,
  metaflags bit0), file <128 byte, tepat 128, kosong; pipe +
  FORCE_SEEKABLE (0x100) → beralih buffered; callback `r_read`/
  `r_lseek` scripted termasuk lseek gagal (err 0x28 di skip/rewind);
  icy_interval>0 memaksa `nix_lseek`.
- Handle/icy: twin FakeIo (read/lseek/cleanup scripted per sisi) →
  `INT123_open_stream_handle`, `plain_read` mode handle tanpa callback
  (-1), cleanup terpanggil sekali dan iohandle di-null-kan di
  `stream_close`.

Parsial (5):

- `stream_seek_frame` — branch bisa semua dicapai, tetapi loop majunya
  memanggil `INT123_read_frame` asli per sisi (tidak bisa di-stub di
  device; stub hanya ada di host test). Desain: handle asli
  (`mpg123_new` + open memfd stream sintetis), pra-decode 1 frame agar
  format/buffer terinisialisasi, lalu direct-call target
  maju/mundur/nol/melewati akhir, dengan dan tanpa SEEKBUFFER (0x200),
  estimasi mean_framesize, dan estimasi Xing TOC (quirk bytepos tanpa
  audio_start). Bandingkan ret, `num` (+0x9478), tell/filepos,
  accurate/silent_resync, lalu PCM frame berikutnya. Risiko: landing
  di tengah frame → resync scan; deterministik di kedua sisi, tetapi
  varian TOC/mean/no-estimate wajib case terpisah.
- `icy_fullread` — semua branch data bisa (metadata len 0/1..255,
  terpotong di tengah metadata, EOF, count tepat di batas interval —
  quirk metadata tetap dikonsumsi saat done==count, filepos quirk
  hanya chunk terakhir, flag SEEKABLE → -1), kecuali branch
  malloc-gagal yang men-skip metadata: tidak ada interposisi alokator
  di harness.
- `bc_add` — branch malloc-gagal (-2/-3) hanya bisa dipancing ukuran
  raksasa (mis. 1<<40 pada chain kosong → data malloc gagal → -3);
  perilaku malloc Android untuk ukuran itu BELUM TERBUKTI identik,
  jadikan varian terpisah yang boleh gagal tanpa menjatuhkan case
  utama. Quirk chain korup (last==NULL, first!=NULL → buffy baru tidak
  ter-link dari head) bisa difabrikasi, tetapi cleanup-nya bocor —
  aman di fork-per-case, pisahkan variannya.
- `buffered_fullread` — branch bc_add-gagal di tengah fill tidak
  terjangkau tanpa alokator gagal; sisanya bisa: source scripted
  chunk 1/3/4095/4096/4097, short-read = EOF clamp count, error -1,
  count 0/-1/-10 (quirk count==-10 lolos sebagai return).
- `INT123_open_stream` — jalur fd (path=NULL) dan path tidak-ada
  (err 0x16) bisa penuh; path file reguler sukses hanya bisa lewat
  file sistem read-only yang keberadaannya tidak dijamin adapter
  (mis. `/dev/null`: terbuka, tidak seekable normal; atau
  `/system/etc/hosts` bila ada — isi/ukuran tergantung device, yang
  dibandingkan hanya ret/flags/filelen/tell antar sisi pada device
  yang sama). Isi file reguler yang terkontrol penuh sudah dicakup
  jalur fd memfd, jadi ini parsial sempit, bukan penghalang.

Catatan branch mati: `feed_read` return negatif selain -10 tidak
mungkin dari `copy_from_chain` (tidak pernah negatif) — jangan
dipaksakan.

### 2.2 L23 frame (50)

Bisa (46): `INT123_frame_init`, `INT123_frame_init_par`,
`mpg123_reset_eq`, `frame_fixed_reset`, `mpg123_delete_pars`,
`mpg123_replace_buffer`, `INT123_frame_buffers_reset`,
`INT123_frame_reset`, `INT123_frame_exit`,
`INT123_frame_index_find`, `INT123_frame_ins2outs`,
`INT123_frame_outs`, `INT123_frame_expect_outsamples`,
`INT123_frame_offset`, `INT123_frame_set_frameseek`,
`INT123_frame_skip`, `INT123_frame_set_seek`,
`mpg123_volume_change`, `mpg123_volume`, `INT123_do_rva`,
`mpg123_getvolume`, dan 24× `INT123_synth_*_mono/m2s`
(1to1/2to1/4to1 × s16/8bit/real/s32).

- Init/pars/reset: buffer calloc 0xb820 per sisi, seed field scalar
  tertentu, bandingkan whitelist scalar + blok pars 0x150. JANGAN
  sentinel-fill seluruh handle: `frame_fixed_reset`/`INT123_frame_exit`/
  `INT123_frame_reset` men-`free` pointer di +0xb7d0 (icy.data),
  +0x9498 (xing_toc), buffer-buffer, dan memanggil `INT123_exit_id3`
  yang men-free string ID3 di dalam handle — sentinel 0xA5 = free
  alamat sampah, crash dua sisi. Pointer field harus nol/valid.
- Buffers: `mpg123_replace_buffer` batas `(size>>14) <= 8` ditolak
  (0x23fff tolak err 6, 0x24000 terima, buf NULL, size negatif);
  owned=0 sesudah replace → `INT123_frame_exit` tidak boleh men-free
  buffer eksternal; `INT123_frame_buffers` untuk nilai dectype
  (+0x93d8) 0..12 termasuk di luar tabel (clamp 0x2200|0xf), bandingkan
  ukuran, alignment 16, dan offset relatif tabel pointer
  +0x4810..+0x4848 / +0xb7f0..+0xb808, bukan alamat absolut;
  `INT123_frame_buffers_reset` hanya sesudah buffers teralokasi
  (memset lewat pointer +0x4850).
- Info/math murni: seed offset seperti host test (layer +0x9434,
  lsf +0x9424, mpeg25 +0x9428, down_sample +0x942c, bitrate_index
  +0x9444, sampling_frequency +0x9448, mode +0x9454). `mpg123_info`
  juga dipanggil langsung sesudah decode tiap stream matriks (di
  bawah) agar frameinfo asli ikut dibandingkan. `index_find`: tanpa
  flag SEEKBUFFER, jalur TOC, jalur mean, offset negatif (quirk bic →
  idx 0), clamp idx 99. Math down_sample 0/1/2/3/4+; ds=3 ratio
  beberapa nilai, bandingkan juga akumulator residual
  +0x91c0/+0x91c8 sesudah `set_seek`. `frame_skip` layer≠3 no-op,
  layer3 copy 0x200.
- Volume/RVA: mode RVA 0/1/2, gain/peak float seed, clamp peak,
  volume negatif/NaN/inf (NaN → 0 karena `vol>=0` false), callback
  after-change di +0x9408 dipasang fungsi adapter yang sama di kedua
  sisi dengan counter per handle. `pow(10, gain/20)` libm yang sama di
  device yang sama, harap bitwise; framework `expectF64` eksak —
  siapkan fallback toleransi relatif 1e-12 + catat near-miss bila
  ternyata beda 1 ULP (preseden toleransi float RESULTS.md).
- Synth mono/m2s 24: pasang fake stereo synth yang sama (fungsi
  adapter) ke slot fn-ptr handle kedua sisi (offset 0x91d8 + 0x20
  per rasio + 8 per format), pola deterministik per tipe, outbytes
  awal bukan nol. Ini menguji logika wrapper persis (compact
  every-other-sample, duplikasi m2s, restore outbuffer, outchan arg);
  synth stereo aslinya dicakup matriks PCM end-to-end. Pisah 4 case
  per keluarga format (6 simbol/case).

Parsial (4):

- `mpg123_new_pars`, `INT123_frame_outbuffer`,
  `INT123_frame_buffers`, `INT123_frame_fill_toc` — jalur sukses +
  reuse + ganti ukuran bisa penuh; branch malloc-gagal (err 7 / -1 /
  return 0) tidak terjangkau wajar tanpa interposisi alokator.
- `mpg123_info` dihitung bisa di atas, tetapi domain inputnya
  dibatasi: layer di luar 1..3 → `tabsel[layer-1]` baca di luar tabel,
  sampling_frequency >8 → `freqs[]` OOB, bitrate_index >15 OOB.
  Itu baca rodata di luar domain yang dijamin pemanggil asli; jangan
  diuji (hasilnya tergantung layout rodata tiap lib, bukan perilaku
  yang dijanjikan). Mode >3 aman dan justru menarik: field mode di
  info tidak disentuh (preset sentinel di struct info).

## 3. Matriks decode end-to-end (PCM + frameinfo + seek/tell)

Tujuan: membuktikan readers+frame bekerja sebagai decoder asli, bukan
hanya unit. Semua stream digenerate di dalam adapter (lihat §4), di-
decode di kedua sisi dengan urutan operasi identik, dibandingkan:

- urutan return code persis (OK/NEED_MORE -10/NEW_FORMAT -11/DONE -12/
  ERR -1), `done` per panggilan persis;
- PCM: untuk s16 bandingkan per lane, toleransi |diff| ≤ 1 LSB dicatat
  sebagai near-miss dengan max-diff dilaporkan; targetnya bitwise
  (decoder default `generic`, TERAMATI `INT123_defdec` return generic,
  tanpa dither → deterministik; pin eksplisit
  `mpg123_decoder(h, "generic")`). JANGAN pakai `expectMem` framework
  untuk PCM: toleransi lane float32-nya bisa menutupi beda int16 yang
  kebetulan dekat sebagai float. Draft menyediakan `expectPcm16`
  strict + hitung byte beda. Float (real): toleransi relatif; s32:
  toleransi absolut terskala; 8bit: ≤1.
- sanity non-silent: untuk stream payload PRNG/embedded, hitung sample
  bukan-nol > 0 di kedua sisi — payload nol = silence bisa menutupi
  bug synth/readers (kelemahan stream existing di test_lib2).
- sesudah NEW_FORMAT dan di akhir: `mpg123_getformat` (rate/channels/
  encoding), `mpg123_info` langsung (version/layer/rate/mode/mode_ext/
  framesize/flags/emphasis/bitrate/abr_rate/vbr persis),
  `mpg123_tell/tellframe/tell_stream/length`, `mpg123_errcode`.
- chunking feed: whole, 4096, 417, 7, 3, 1 byte untuk satu stream
  acuan; whole untuk sisanya. Drain akhir dengan
  `mpg123_decode(h, nullptr, 0, ...)` (= `mpg123_read`) sampai
  NEED_MORE/DONE stabil, guard iterasi.

Stream yang diusulkan (header builder di draft: bit version/layer/
bitrate/rate/padding/mode dirakit, framesize dari rumus decode_header
L25 — L1 `((12000*br/rate)+pad)*4`, L2 `144000*br/rate+pad`,
L3 `144000*br/(rate<<lsf)+pad`):

| Kelompok | Contoh | Yang dibuktikan |
|---|---|---|
| Layer I | MPEG1 192k/48k stereo, 64k/32k mono; MPEG2 128k/16k | do_layer1, spf 384, synth |
| Layer II | MPEG1 160k/44.1k joint-stereo, 32k/32k mono; MPEG2 80k/24k | do_layer2, allocation/scalefactor |
| Layer III | MPEG1 128k/44.1k stereo (existing), 320k/48k, 64k mono, 32k/32k; MPEG2 64k/22.05k; MPEG2.5 24k/11.025k, 8k/8k mono | side-info, spf 1152/576, lsf/mpeg25 |
| Padding/VBR | padding bergantian 0/1; bitrate berganti 64/128/192k frame-ke-frame rate sama | framesize, mean_framesize, length estimasi |
| Mode | stereo/joint (mode_ext 0..3)/dual/mono | channels, m2s/mono synth |
| CRC | protection bit 0, 2 byte CRC nol/salah | ssize+2, perilaku CRC mismatch apa adanya |
| Freeformat | bitrate_index 0, frame ukuran tetap | guess_freeformat_framesize (parsial, varian sendiri) |
| ID3v2 | v2.3 + v2.4 syncsafe, TIT2, ukuran 0, footer; ID3v2+frames+ID3v1 | skip junk, metaflags, audio_start, id3 text |
| ID3v1 | TAG 128 di akhir via memfd seekable dan via feed | filelen-128 hanya di jalur seekable |
| Xing/Info | frame pertama Xing + flags frames/bytes/TOC 100; varian Info | fill_toc, track_frames, vbr flag, seek estimasi |
| Rusak | garbage prefix, garbage antar-frame, false sync 0xFFFB di garbage, header invalid (bitrate idx 15, rate idx 3, layer reserved, version reserved), frame terakhir terpotong separuh, header terpotong 1–3 byte, ID3v2 terpotong (declared > stream), stream kosong, garbage saja | resync, NEED_MORE/DONE/ERR, tidak hang |
| Payload | nol; PRNG seeded (L1/L2 PCM bukan-nol; L3 PRNG = fuzz side-info, varian sendiri); embedded encoder-generated (§4) | PCM nyata vs silence vs error path |

Format output (varian terpisah, lewat API publik yang sudah ada;
`mpg123_format*` L24 sendiri masih reversed — jangan jadikan daftar
DT_TEST slice ini, cukup dipakai sebagai setup, atau pakai param):
default s16 stereo; force mono (flags bit 0..2) dan force stereo dari
stream mono (m2s); DOWN_SAMPLE 1 dan 2 (synth 2to1/4to1 asli);
encoding s32/float/8bit bila `mpg123_format_support` mengizinkan;
volume/RVA/eq diubah di tengah stream lalu PCM dibandingkan lagi.

Seek/tell (memfd seekable + feed):
`mpg123_scan` lalu `length`; seek sample/frame ke 0, tengah, akhir,
melewati akhir, negatif, whence SET/CUR/END/invalid; `feedseek`
input_offset; sesudah tiap seek: tell/tellframe/tell_stream +
decode frame berikutnya dibandingkan PCM-nya. Direct-call
`stream_seek_frame` + `generic_tell` di case seek agar dua simbol itu
terkredit dari state realistis juga.

Split case (pelajaran wave): matriks di atas jangan satu case raksasa.
Usulan: `decode_layer1`, `decode_layer2`, `decode_layer3`,
`decode_id3_xing`, `decode_broken`, `decode_formats`,
`decode_seek_memfd`, masing-masing dengan sub-varian per stream bila
crash muncul (pola seg/sub test_lib2). Daftar DT_TEST matriks hanya
`mpg123_info` (+ `generic_tell`/`stream_seek_frame` di case seek);
API publik lain sudah verified dari case lib2, mencantumkannya lagi
tidak dilarang tetapi mengaburkan atribusi — keputusan integrator.

## 4. Sumber data uji

1. **Generate sintetis di adapter (utama, cukup untuk hampir semua).**
   Header builder + payload nol/PRNG seeded: tanpa file, tanpa cache
   game, tanpa aset ter-commit. Kelemahan: payload nol = silence;
   payload PRNG L3 mengacak side-info (part2_3_length, big_values,
   Huffman table) sehingga dominan error/resync path — bagus sebagai
   fuzz terpisah, bukan bukti PCM L3. PRNG L1/L2 menghasilkan PCM
   bukan-nol yang deterministik (alokasi/scalefactor acak tetap
   terdekode), cukup untuk synth/readers.
2. **Embedded byte array hasil encode sendiri (direkomendasikan untuk
   PCM L3/MP2 nyata).** Generate offline oleh integrator dari sinyal
   buatan sendiri (sine/chirp/noise deterministik, bukan musik
   berhak cipta), embed sebagai array hex beberapa KB di adapter,
   catat perintah encoder di komentar. Terverifikasi di VM ini:
   ffmpeg tersedia dengan libmp3lame + mp2; contoh 0,25 dtk sine
   128k/44.1k stereo = 5.059 byte (dengan ID3v2.4 + Info header dari
   ffmpeg — sekalian bahan uji ID3/Xing; pakai `-id3v2_version 0`
   untuk varian bersih), 64k/22.05k mono = 2.760 byte, MP2
   192k/48k = 6.336 byte. Tidak ada encoder Layer I di ffmpeg VM ini
   (mp1 tidak terdaftar) → L1 tetap sintetis PRNG/nol. Ini menutup
   Huffman/scalefactor/IMDCT nyata tanpa menyentuh perangkat.
3. **File MP3 asli dari cache game: TIDAK diusulkan.** Aturan
   device-test/README: cache `/sdcard/GTASA` read-only, subset harus
   disalin dulu ke external files dir app; dan AGENTS.md melarang
   commit aset game. Nilai tambahnya di atas opsi 2 kecil (encoder
   nyata yang sama), risikonya besar (akses perangkat, aset). Hanya
   bila Farhan/integrator secara eksplisit mau bukti format file game
   persis, itu keputusan terpisah di luar proposal ini — worker ini
   tidak mengakses perangkat/ADB sama sekali.

## 5. Risiko & jebakan adapter

- **Perbandingan pointer**: `rd` menunjuk tabel di lib masing-masing,
  fn-ptr di rdat (`fdread/read/lseek` diisi `default_init` dengan
  fungsi sisi itu sendiri), outbuffer/buffer chain/toc/icy.data hasil
  malloc, synth fn-ptr di handle. Semua beda alamat secara sah.
  Bandingkan: null/non-null, isi, ukuran, offset relatif, dan pola
  null fn-ptr di tabel reader (mis. `forget` NULL untuk
  bad/default/icy, non-NULL untuk feed/buffered), atau petakan fn-ptr
  reader ke nama dengan membandingkan terhadap simbol yang di-resolve
  per sisi. Jangan `expectMem` seluruh handle 0xb820.
- **Stderr**: teks error original vs reversed sengaja tidak identik
  (shortcut berkomentar di L22/L23: gating + line number sama, teks
  tidak). Selalu QUIET (0x20), verbose 0; jangan bandingkan stderr.
- **errno**: untuk `posix_read/lseek` gagal dan open path tidak-ada,
  bandingkan errno segera sesudah panggilan tiap sisi (libc sama).
- **Hang/timeout**: pipe tanpa EOF memblokir `plain_fullread` (tutup
  write-end dulu, pola host test); `INT123_frame_offset`/`set_seek`
  ds=3 dengan ratio ≤0 tidak pernah maju (loop tak berujung) — batasi
  ratio >0 dan sample wajar; decode drain selalu guard iterasi;
  seek loop berhenti saat read_frame return 0 di EOF.
- **Double-free**: sesudah `mpg123_replace_buffer` owned=0;
  sesudah direct reader ops jangan `mpg123_delete` membabi buta bila
  state reader sudah diganti manual — bocorkan handle/fd di child
  fork-per-case itu aman dan lebih jujur daripada cleanup yang
  menutupi bug, kecuali close/delete memang yang diuji.
- **Callback adapter bersama**: FakeIo/scripted source/fake synth/
  volume callback adalah fungsi adapter yang sama untuk kedua sisi —
  state harus kembar per sisi (struct terpisah, atau keying dari
  pointer handle), urutan panggilan sekuensial orig lalu rev.
- **Synth m2s**: outbytes awal harus ≥ 2*N*elem, kalau tidak wrapper
  menulis sebelum awal buffer. Mono: fake synth menulis 2N sample ke
  temp stack wrapper — pola host test.
- **Determinisme PCM**: decoder generic tanpa dither; tetapi
  kompilasi original vs reversed bisa beda kontraksi FP → beda ±1 LSB
  s16 sesekali mungkin. Toleransi + near-miss dicatat, bukan
  dilonggarkan diam-diam; bila di device ternyata bitwise, ketatkan
  ke memcmp persis.
- **Offset field adalah INFERENSI nama, TERAMATI posisi**: seed hanya
  offset yang dipakai host test/header L22/L23; konflik nama contoh
  +0x94f8 (track_frames di L22, dibaca sebagai filelen oleh
  index_find L23) dan +0xb4d0 (rdat.filelen, dibaca sebagai
  index_fill) — seed sesuai fungsi yang diuji, catat di komentar.
- **Case splitting**: total usulan ±14 case direct + 7 case matriks.
  Satu crash hanya memblokir simbol case itu; varian berisiko
  (bc_add raksasa, chain korup, freeformat, L3 PRNG fuzz, truncated)
  selalu sub-case sendiri.

## 6. Draft adapter

`mpg123-readers-frame.cpp` (folder ini): helper field-access, twin
handle, twin memfd, FakeIo/scripted source, header/frame builder,
ID3v2/Xing builder, PCM compare, dan case:

`mpg123_readers_bad` (12), `mpg123_readers_feed_bc` (14),
`mpg123_readers_stream_memfd` (11), `mpg123_readers_icy_handle` (2,
+plain_read/stream_close ulang), `mpg123_readers_buffered` (1,
+buffered_forget ulang), `mpg123_frame_init_buffers` (13),
`mpg123_frame_info_math` (9), `mpg123_frame_volume` (4),
`mpg123_frame_synth_{s16,8bit,real,s32}` (6×4),
`mpg123_decode_matrix` (mpg123_info), `mpg123_decode_seek_memfd`
(stream_seek_frame, generic_tell). Total atribusi direct = 91/91.

Draft ini BELUM dikompilasi ke libdtrev dan BELUM dijalankan di
perangkat (sesuai aturan worker: tanpa perangkat/commit). Integrator:
pindah ke `native/tests/` (sesuaikan include framework), split matriks
per §3, embed stream encoder-generated per §4 bila disetujui, build,
jalankan filter group, lalu hanya naikkan verified untuk simbol yang
case-nya pass — kegagalan adalah temuan triage berikutnya, bukan
alasan melonggarkan perbandingan.
