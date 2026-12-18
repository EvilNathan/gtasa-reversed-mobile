# Proposal adapter A/B — mpg123 FORMAT/PARSE/MISC+SYNTH (worker 8/10, library1)

Draft: `mpg123-format-synth.cpp` di direktori ini (14 kasus `DT_TEST`,
lolos `g++ -std=c++17 -fsyntax-only -Wall -Wextra` di host; belum
dijalankan di perangkat, belum terintegrasi). Integrasi: salin ke
`device-test/native/tests/test_lib_mpg123_fmt.cpp`, ubah include
menjadi `../framework.h`, regenerasi `cases.inc` dengan tool yang
sudah ada. Tidak ada file bersama yang disentuh proposal ini.

## Cakupan dan hitungan (TERAMATI dari ledger)

mpg123 total 272, verified 88, belum-verified 184
(`docs/PROGRESS.md`, `ledger/functions-arm64.csv` kolom notes →
file source). Slice saya = belum-verified dari empat file:

| File | Total | Verified | Belum |
|---|---:|---:|---:|
| L21Mpg123 | 55 | 51 | 4 |
| L24MpgFormat | 52 | 9 | 43 |
| L25MpgParse | 46 | 24 | 22 |
| L26MpgMisc | 28 | 4 | 24 |
| **Slice** | | | **93** |

Di luar slice (worker lain): L22MpgReaders 41 belum, L23MpgFrame 50
belum — termasuk synth mono/m2s non-ntom (`INT123_synth_1to1_mono`
dst. di L23) yang pola adapter-nya sama persis dengan kasus synth di
draft ini dan bisa memakai `seedSynth/cloneSynth/expectSynthOut`
yang sama.

Klasifikasi 93 fungsi:

| Kelas | Jumlah | Arti |
|---|---:|---|
| **Bisa** (direct A/B) | 80 | Dipanggil langsung kedua sisi di draft; terdaftar di `DT_TEST` |
| **Parsial** (indirect saja) | 11 | Hanya teruji lewat decode/seek publik; **tidak** didaftarkan, tidak naik verified |
| **Tidak-bisa** (standalone) | 2 | Hanya menulis tabel global; tidak ada output teramati |

Prinsip ledger yang dipakai (dari `device-test/native/framework.h`):
daftar simbol `DT_TEST` = fungsi yang di-A/B **langsung**; kasus lulus
menaikkan tepat simbol itu. Karena itu kasus indirect di draft hanya
mendaftarkan API publik yang benar-benar dipanggil. Menaikkan fungsi
internal dari bukti indirect adalah perubahan kebijakan, bukan
keputusan adapter — kalau parent mau, itu harus diputuskan eksplisit
dan dilabeli parsial di ledger, bukan diam-diam didaftarkan.

## Yang sudah teruji sebelumnya (jangan duplikasi)

- `test_lib_media.cpp`: `mpg123_tables` (encsize/rates/encodings/
  feature/decoders), `mpg123_header_parse` (decode_header + freq/
  bitrate/tpf/bpf pada handle mentah 0xc000, offset sama kedua sisi),
  `mpg123_synth_helpers` (dct64/dct36/dct12/equalizer/
  prepare_decode_tables), `mpg123_string_id3` (stringbuf + konversi
  teks ID3). Pola yang saya ikuti: typedef lokal, tanpa include header
  source, handle mentah, `expectMemDouble` untuk double.
- `test_lib2.cpp`: lifecycle handle publik (`mpg123_new/delete/param/
  getparam/eq/id3/icy/index/...`) dan feed/decode satu konfigurasi
  default (MPEG1 L3 128k 44.1kHz stereo, payload nol, format default
  s16) + garbage + satu frame. `mpg123_format*` **belum pernah**
  dipanggil adapter mana pun — itu lubang terbesar slice ini.
- `test_audio_util.cpp`: tidak menyentuh mpg123; relevan hanya sebagai
  pola adapter struct fabrikasi + pengecualian eksplisit fungsi
  file/OS/global.
- `device-test/RESULTS.md` wave 13: 9.510/18.265 verified; float
  tolerance rel 2e-5, near-miss dicatat terpisah, fork-per-case,
  simbol verified bila satu varian lulus. Catatan wave 9–11 relevan:
  layout handle mpg123 pernah salah (stereo orig=2 rev=0), readers
  table, `decoder_change` — seeding offset harus dari header terkini
  (0xb820 byte-identical), bukan ingatan lama.

## Kelas BISA — 80 fungsi, per kasus draft

### 1. `mpg123_format_api` (4) — negosiasi format publik
`mpg123_format_none/all/format/format_support` pada handle asli
`mpg123_new` kedua sisi. Sweep: none→support semua rate×encoding,
nyalakan satu-satu (9 rate × chan {1,2,3} × 12 encoding), mask
gabungan, chan/rate invalid, custom rate lewat
`mpg123_param(FORCE_RATE=3, 12345)` (slot rate_idx 9), lalu all.
Quirk yang harus terlihat, bukan dianggap bug (TERAMATI di L24):
float32 (0x200) tidak pernah bisa diaktifkan lewat format/format_all
(baris allowed idx 6 selalu 0) walau encsize/support mengenalnya;
`format_*` null → -1, `format_support` null → 0.

### 2. `mpg123_fmt_raw` (4) — varian pars mentah
`mpg123_fmt_none/all/fmt/fmt_support` pada buffer pars 0x150
(verbose +0, flags +8, force_rate +0x10, allowed +0x38). Seluruh
buffer dibandingkan byte-per-byte (tidak ada pointer di pars), allowed
diisi pola dulu agar penghapusan/penimpaan terlihat. Asimetri ret
null: fmt_* → 25 (BAD_PARS) vs format_* → -1. Plus 500 operasi acak
dengan state dibandingkan tiap langkah.

### 3. `mpg123_output_format` (2) — inti negosiasi
`INT123_frame_output_format` + `freq_fit` pada handle mentah: pola
allowed {kosong, semua-kecuali-f32, hanya s16 stereo 44100, hanya f64
mono, hanya u8 rate/4} × flags {mono bits 1/2/3/7, force-stereo 8,
force-8bit 0x10, force-float 0x400, gabungan} × force_rate
{0,44100,22050,12345,8000} × stereo {1,2} × sampling_frequency
{0..3}, af awal sebagian cocok (jalur unchanged ret 0), panggilan
kedua (stabil). Bandingkan ret + af.encoding/encsize/channels/rate +
err. `freq_fit` langsung dengan af lokal, rentang encoding
[0,2)/[2,12)/[6,8)/[8,12)/[0,12), down_sample pars 0..2 — ini yang
memutuskan downmix/resample: freq_fit mencoba rate, rate/2, rate/4,
lalu (tanpa force_rate & down_sample 0) rate tetangga terdekat.

### 4. `mpg123_postprocess` (5) — konversi encoding pasca-synth
`postprocess_buffer`, `samples_to_storage`, `INT123_samples_to_bytes`,
`INT123_bytes_to_samples`, `INT123_invalidate_format`. Encoding sweep
termasuk 24-bit: encsize 3 tapi storage 4 byte/sample, postprocess
mengompaksi 4→3 byte dan fill menyusut 3/4; u16 +0x8000; u24/u32 flip
sign-bit. Fill ganjil/kecil {0..5,12,100,4096} dan panggilan kedua
(tidak idempoten untuk u16/u32 — yang dibandingkan kesamaan antar
sisi, bukan idempotensi). `bytes_to_samples` membagi encsize×chan:
div-by-zero **tidak** diuji (crash kedua sisi bukan bukti).
Catatan signature: L21 mendeklarasikan `postprocess_buffer` return
`int` (tail-call dari decode_the_frame), L24 `void`. Draft tidak
membandingkan return-nya; nilai register sisa orig BELUM TERBUKTI
diabaikan semua pemanggil, tapi decode_the_frame meneruskannya dan
pemanggilnya mengabaikan (TERAMATI di L21).

### 5. `mpg123_synth_{s16,8bit,real,s32}` (24) — synth direct
`INT123_synth_{1to1,2to1,4to1,ntom,ntom_mono,ntom_m2s}` ×
{plain(s16), _8bit, _real(f64), _s32}. Ini jawaban untuk "synth
hanya teruji lewat decode publik": sebenarnya bisa direct dengan
handle fabrikasi per sisi — buffer.data/fill (0xb458/0xb468),
buffs[2][2] (0x4830), bo (0x485c), decwin (0x4870), have_eq/eq
(0x4878/0x4880), conv16to8 (0x4ab0, indeks [-4096,4096)),
ntom_phase/step (0x91c0/0x91d0). Semua pointer menunjuk buffer sisi
masing-masing; state acak disalin lalu pointer diperbaiki
(`cloneSynth`). **Jangan** menyalin handle orig ke rev: pointer
synth/do_layer/reader/decwin akan membuat rev memanggil kode orig.

decwin acak (bukan tabel asli) sah dan lebih kuat: rumus synth linear
terhadap decwin+buff, kedua sisi menerima nilai identik; yang diuji
rumus/stride/clip/fill/bo/phase/eq, bukan isi tabel (itu
`make_decode_tables`). Skala band {0, 0.01, 1, 100, 1e5} untuk
silence/normal/clip; bo {0,1,2,15}; eq on/off; channel 0 (final=0)
lalu 1 (final=1) seperti `synth_stereo_wrap`; ntom step
{8000,16384,32768,44100,65536,262144} × phase {0,16384,32767};
mono/m2s. Bandingkan clip count, fill, bo, phase, band sesudah eq,
buffs sesudah dct64, dan output.

**Near-miss float yang wajar** (kebijakan draft, lebih ketat dari
framework): urutan penjumlahan double orig (unrolled) vs rev (loop)
berbeda, jadi:
- real/f64: rel 1e-9 (framework expectMem float-lane tidak cocok
  untuk double; `expectF64` exact terlalu ketat);
- s16/u16: beda ≤1 LSB (batas pembulatan/clip);
- s32/u32/s24-storage: beda ≤65536 (= 1 LSB s16, karena skala ×65536);
- 8bit: beda ≤1 langkah tabel conv;
- clip count: beda ≤1.
Beda di dalam toleransi dihitung `nearMisses`, bukan fail. Bug
sistematis (tanda/indeks/stride salah) menghasilkan beda jauh di atas
ini pada input acak — toleransi tidak menelaninya. Kalau near-miss
meledak jumlahnya di run pertama, itu sinyal urutan FP memang beda,
bukan alasan melonggarkan diam-diam: laporkan angkanya.

### 6. `mpg123_synth_wrap` (4)
`synth_stereo_wrap` (L25) + `INT123_synth_1to1_8bit_wrap{,_mono,_m2s}`
(L26). Pointer `fr->synth` (0x93f0) / `synths.plain[0][0]` (0x91d8)
diisi fungsi s16 sisi masing-masing. Return wrap 8bit tidak
dibandingkan (L26: nilai register sisa, dimodelkan void; L25
mendeklarasikan int — BELUM TERBUKTI pemanggil mengabaikannya, tapi
jalur set_synth_functions tidak pernah memasang wrap ini untuk tabel
generic, TERAMATI di L25).

### 7. `mpg123_id3_parse` (5) — ID3v2 direct, ID3v1 parsial
`INT123_init_id3/exit_id3/reset_id3/id3_link/parse_new_id3` dengan
fake reader: vtable di fr+0xb4c8, skip +0x28, read +0x30 (slot
fullread +0x10 diisi fungsi yang sama untuk aman), state kursor
dikunci pointer fr, callback adapter yang sama melayani kedua sisi.
Stream dibangun sesudah `"ID3"+major` dikonsumsi pemanggil:
rev/flags/synchsafe-size + frame.
**Jebakan signature**: argumen kedua `parse_new_id3` adalah newhead
32-bit `0x49443300|major` (pemanggil `INT123_read_frame` di L25),
bukan major saja; header L24 menulis `unsigned char major`. ABI
register sama (byte rendah = major) sehingga rev tetap jalan, tapi
adapter wajib mengirim newhead penuh agar orig tidak salah tafsir.
Cakupan: v2.3 lengkap (TIT2 latin1, TPE1 utf8, TALB utf16-BOM, TYER,
TCON, COMM, TXXX replaygain_track_gain → rva, RVA2 album, APIC
dilewati, encoding rusak 9), plain-id3text (flag 0x800), skip-id3v2
(0x2000), v2.4 synchsafe frame size + footer, v2.2 id 3 huruf
(TT2/TP1/COM diterjemahkan), synchsafe buruk, major 5, tag kosong,
revisi 0xff, major 0xff, unsynchronisation 0x80, frame melebihi tag,
stream terpotong, extended header v2.3. Bandingkan ret, posisi
kursor, id3_changed, array comments/texts/extras (lang/id/description/
text per entri), field rva 0x94e0..0x94f8, lalu `id3_link` (pointer
title/album/artist/year/genre/comment dibandingkan sebagai offset
relatif ke array masing-masing, bukan alamat heap), lalu reset →
id3v2 0x60 nol.
Shortcut rev yang akan ketahuan di sini bila salah: RVA2 hanya
pasangan pertama, unsync hanya flag tag (bukan flag frame), pesan
verbose dipendekkan (tidak dibandingkan; QUIET dipasang).
**ID3v1**: tidak ada parser v1 tersendiri di slice ini — v1 hanya
dikenali `read_frame` (TAG 128 byte → id3buf + metaflags) dan reader
L22 (cek TAG di akhir file seekable). Jadi ID3v1 = parsial indirect:
tmpfile fd + `mpg123_open_fd` + stream ber-ID3v2 di awal, frame,
TAG di akhir; bandingkan `mpg123_meta_check`, `mpg123_id3` v1 128
byte + v2 deep-compare, `mpg123_length/tell`. Belum di draft cpp
(butuh keputusan integrator soal tmpfile di sandbox APK; preseden
/dev/null + file hilang sudah ada di test_lib2).

### 8. `mpg123_ntom_math` (10)
`INT123_ntom_val/set_ntom/frame_outsamples/frmouts/ins2outs/frameoff/
synth_ntom_set_step`, `INT123_set_pointer`, `mpg123_position`,
`INT123_get_songlen`. Murni aritmetika integer/double dari field
lay/lsf/mpeg25 (spf), ntom_step/val, af.rate vs frame freq (termasuk
rate ilegal 0/-1/96001 → err BAD_RATE), set_pointer dengan
bsbuf/bsbufold sendiri (quirk TERAMATI: bitindex hanya direset bila
backstep≠0 — diuji eksplisit), position/get_songlen dengan fake tell
(slot +0x48), track_frames/filelen/mean_framesize kombinasi, out
pointer null. Double position dibandingkan exact (`expectF64`):
operasi sama, libm tidak terlibat; kalau ternyata near-miss, itu
temuan, bukan toleransi baru.

### 9. `mpg123_cpu_opt_synth` (2) — bisa, risiko seeding tertinggi
`INT123_frame_cpu_opt`: cpu {null,"",auto,generic,junk,NEON} →
ret, cpu_opts.type/class, pola null tabel synths 0x200.
`INT123_set_synth_functions`: encoding × down_sample {0,1,2,3,4,-1} ×
chan {1,2} sesudah cpu_opt; ret/err, nullness synth/stereo/mono,
decwin hasil make_decode_tables. Risiko: ia memanggil
`INT123_frame_buffers` (L23, alokasi rawbuffs/decwin/hybrid) +
init_layer3/12_stuff + make_conv16to8; handle fabrikasi mungkin
kurang field (buffer/outblock) dan crash di run pertama. Mitigasi:
fork-per-case sudah mengisolasi; saat integrasi pecah per
encoding×down_sample (varian per-entri seperti wave 11+) agar satu
crash tidak memblokir dua simbol, dan jangan free pointer hasil
frame_buffers (kepemilikan tak jelas, child fork membuangnya).
Identitas pointer synth persis (orig=simbol orig, rev=simbol rev)
belum dicek di draft — hanya nullness; penguatan yang disarankan:
resolusi 24+24 simbol synth dan cocokkan alamat terpilih.

### 10. `mpg123_misc_direct` (20)
`INT123_safe_realloc`, `strdup`, `INT123_compat_open/close`,
`INT123_init/clear/reset_icy`, `INT123_icy2utf8` (force 0/1, utf8
valid/invalid, quirk lead byte 0xc2/0xef/0xfc), `INT123_fi_*` (6;
add sampai jalur shrink, resize kecil, set, reset, exit),
`INT123_make_conv16to8_table` (enc u8/s8/ulaw/alaw/s16/0 — alaw dan
lainnya menghasilkan tabel nol, quirk TERAMATI; panggilan kedua
reuse buffer), `INT123_make_decode_tables` (maxoutburst ±/0,
outscale), `INT123_init_layer3_gainpow2` (exp2, toleransi double),
`INT123_init_layer3_stuff` (callback gainpow2 sisi masing-masing;
bandingkan region longLimit/shortLimit/gainpow2 0x4ab8..0x5bc0),
`INT123_init_layer12_stuff/table` (callback sisi masing-masing;
muls 27×64, ret table+63).
Peringatan integrasi: 20 simbol satu kasus — pecah jadi ≥3 kasus
(compat+icy, fi, tables+stuff) sebelum run pertama agar crash tidak
memblokir semuanya. `strdup`: resolusi nama "strdup" orig vs
`rev_strdup`; pastikan adapter sendiri tidak memanggil strdup libc
yang terinterposisi (draft tidak). `compat_open` mode 0666 selalu
(TERAMATI) — hanya diuji /dev/null + path hilang, tidak membuat file.

## Kelas PARSIAL — 11 fungsi (indirect, tanpa kredit verified)

Kasus draft `mpg123_fmt_decode_matrix_partial` mendaftarkan hanya
API publik. Matriks: stream L3 stereo/mono × payload {nol, pola}
× 26 konfigurasi {default; s16 stereo/mono-downmix; u16; s32; u32;
s24; u24; f64; f32-quirk; u8; s8; ulaw; alaw; 2to1 22050; 4to1
11025; ntom 48000; ntom f64 32000; ntom mono u8 16000; force_rate
custom 12345; force_rate 22050; force-mono left/mix; force-stereo;
force-8bit; force-float}. Urutan wajib: new → param QUIET →
[force_rate/flags] → format_none+format → open_feed → decode loop,
tangani NEW_FORMAT (-11) dengan getformat. Bandingkan ret, done,
rate/chan/enc, dan byte output dengan toleransi per encoding sama
seperti synth direct. Payload nol = silence: membuktikan plumbing
pemilihan format, konversi encoding (termasuk postprocess 24-bit/u16
di jalur nyata), downmix, 2to1/4to1/ntom, dan kegagalan f32-only —
**bukan** aritmetika synth (direct di atas) dan **bukan**
dequantize/Huffman. Payload pola (side-info 36 byte pertama tetap
nol agar part2_3_length tidak gila) memberi sinyal tambahan; cakupan
layer3-nya BELUM TERBUKTI dan tidak boleh diklaim.

Fungsi parsial dan jalur indirect-nya:

| Fungsi | Jalur | Bukti yang didapat | Yang tidak terbukti |
|---|---|---|---|
| `INT123_decode_update` (L21) | frame pertama / decoder_change | output_format+down_sample+sblimit+outblock+single+set_synth+rva terangkai benar per konfigurasi | cabang num<0, ntom sblimit ekstrem |
| `decode_the_frame` (L21) | decode/decode_frame | expected bytes, broken-frame zero-fill, postprocess tail | down_sample>3, fill 8bit conv[0] |
| `get_next_frame` (L21) | decode/read/framebyframe | header_change/decoder_change, NEW_FORMAT | doublespeed skip, ignore-range reservoir |
| `do_the_seek` (L21) | seek/feedseek/seek_frame (sudah ada di test_lib2 feed) + tmpfile seekable | reset state + seek_frame reader | target di firstframe/ignoreframe edge |
| `INT123_read_frame` (L25) | semua decode; ID3v2/ID3v1/RIFF junk-skip via stream ber-tag | resync, parse ID3 terpicu, Xing/LAME tag inlined | freeformat guess, CRC, resync_limit |
| `INT123_do_layer3` (L25) | decode L3 payload pola | hybrid/dct36/dct12 terangkai, output sama | i_stereo/antialias/scalefactor penuh |
| `III_get_scale_factors_1/2` (L25) | do_layer3 | — (side-info nol) | slen/scfsi/short-block |
| `III_dequantize_sample` (L25) | do_layer3 | — | Huffman region/count1, requantize |
| `INT123_do_layer1` (L26) | decode stream L1 (belum di draft) | synth+allocation terangkai | allocation/scalefactor ekstrem |
| `INT123_do_layer2` (L26) | decode stream L2 (belum di draft) | idem | tabel allocation per bitrate/mode |
| (+ ID3v1, bukan fungsi) | tmpfile open_fd | id3buf/metaflags | — |

Stream L1/L2 untuk melengkapi: header L1 `0xFFFF`+bitrate/sr/mode,
framesize `(12*br/rate+pad)*4`; L2 `0xFFFD`+…, framesize
`144*br/rate+pad`. Payload pola deterministik; allocation bits acak
bisa menghasilkan sblimit/jsbound beragam — bandingkan ret/done/output
saja, label parsial. Crafting frame L3 yang benar-benar valid
(side-info + scalefactor + Huffman konsisten) tanpa encoder adalah
pekerjaan tersendiri; jangan mengklaim cakupan III_* dari payload
acak. Alternatif direct-with-fakes untuk L21 (do_layer/reader
callback adapter) mungkin, tapi itu menguji logika rangka dengan
stub bersama — tetap parsial, prioritas rendah.

## Kelas TIDAK-BISA standalone — 2 fungsi

- `INT123_init_layer3` (L25): mengisi tabel global ispow/aa_*/n_slen2.
  Tidak ada output teramati; memanggilnya hanya membuktikan tidak
  crash. Bukti tidak langsungnya lewat do_layer3 (parsial di atas).
  Jangan didaftarkan di DT_TEST.
- `INT123_init_layer12` (L26): mengisi grp_3/5/9tab global. Idem,
  lewat do_layer1/2.

Keduanya juga prasyarat seeding yang sudah dilakukan mpg123_init/new
di jalur publik; adapter direct tidak perlu memanggilnya sebelum
kasus synth/format.

## Risiko integrasi (urutan run pertama yang disarankan)

1. `mpg123_fmt_raw`, `mpg123_format_api`, `mpg123_postprocess`,
   `mpg123_ntom_math`, `mpg123_misc_direct` (dipecah) — murni,
   risiko rendah.
2. `mpg123_output_format`, `mpg123_id3_parse` — handle mentah +
   fake reader; perhatikan newhead dan slot vtable.
3. `mpg123_synth_*` + wrap — seeding pointer paling banyak; kalau
   crash, curigai buffs/decwin/conv offset dulu, bukan rumusnya.
   Pecah per fungsi (varian) bila satu format crash.
4. `mpg123_cpu_opt_synth` — frame_buffers alokasi; pecah per
   encoding×down_sample.
5. `mpg123_fmt_decode_matrix_partial` — 26 konfigurasi × 4 stream;
   kegagalan di sini adalah temuan plumbing nyata (mis. f32, alaw
   tabel nol, ntom), bukan kegagalan adapter, selama ret/done kedua
   sisi dibandingkan apa adanya. Pecah per konfigurasi bila crash.
6. Stderr: semua kasus memasang QUIET (0x20) atau verbose 0; jalur
   error format/id3 tanpa QUIET akan membanjiri log child — jangan
   diuji tanpa QUIET kecuali memang menguji pesan (tidak dibandingkan).
7. Alokasi yang sengaja bocor di child (frame_buffers, conv table,
   id3 arrays sesudah reset sudah dibebaskan): diterima pola
   fork-per-case yang ada; jangan free pointer tak jelas.

## Ringkasan untuk parent

93 belum-verified slice ini: **80 bisa direct** (draft cpp lengkap,
14 kasus, syntax-check host lolos, belum run perangkat), **11 parsial
indirect** (matriks decode 26 konfigurasi di draft + L1/L2/tmpfile
ID3v1 diusulkan di catatan, tanpa kredit verified), **2 tidak-bisa
standalone** (init tabel global). Temuan yang perlu dijaga integrator:
newhead 32-bit untuk parse_new_id3, float32 tidak bisa diaktifkan,
alaw conv table nol, asimetri ret null fmt vs format, toleransi
near-miss per encoding (s16 1 LSB, s32 65536, f64 rel 1e-9), dan
larangan menyalin handle antar sisi.
