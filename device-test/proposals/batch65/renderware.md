# Batch65 RENDERWARE — snap unaligned, payload RQ, preset, fault script

HEAD `5343bed`, bukti batch64: `renderware` 18 pass/
22 fail/9 crash/2 timeout (51 case); `rw2` 77/77,
`rwstuff_vis` 58/58, `rqtexdb` 39/39 tuntas, tidak
disentuh. Edit slice ini HANYA
`test_batch_renderware.cpp`, source
`source/game/Renderer/TexCreate.cpp` (§6), dan file
ini. File batch2/3/4/5 renderware di luar scope tugas
ini — akar yang sama di sana dicatat §7 untuk
integrator/worker pemiliknya, tidak diedit diam-diam.
Tanpa perangkat/build/commit/file bersama/samptest.
Tidak ada klaim verified.

## 1. Akar snapdiff: pointer tak-sejajar lolos hashNorm

TERAMATI pola batch64: log arg sama, `snapdiff=f*/g*`
di baris pertama (texturedb f2, pipe_init_term g0 di
file ini; plant f6, ba g7, world f26, custom f1,
barstate/texworld/plant/clump f0 di batch2-4).
`hashNorm` lama hanya scan offset kelipatan 8.
Fabrikasi texturedb: entry stride 31, pointer
instance di `+0x17` — kata pointer terbelah antar
offset sejajar, tidak ternormalisasi, hash beda antar
sisi walau state ekuivalen.

Fix `normBuf()`: scan semua offset byte, deteksi dari
salinan asli, kode tag ditulis ke buffer hash; saring
cepat pointer kanonis (>4GB, <2^48), fabrikasi dicek
sebagai satu rentang kontigu 32x0x800. Diag baru
`snapx=<seg>@<off>:<orig>/<rev>`: snap orig
ternormalisasi disimpan per urutan panggilan (cap
128), snap rev yang beda menamai byte pertama yang
beda sesudah kurung snap (stripSnap mempertahankannya
di firstFail). Snap sama formatnya tidak berubah.
Ini mode diag untuk sisa snapdiff yang bukan pointer
(mis. pipe g0 bila masih beda: byte tabel prim-conv
yang beda langsung terbaca).

## 2. Fault guard tingkat script (crash ES2)

`brw_es2shader`/`brw_es2texture` crash agregat
batch64 tanpa baris FAULT: fault guard batch64 hanya
membungkus `invokeClaim`, crash di seed/script/
recorder-mutasi antar-claim lolos. `runGuarded()`
membungkus seluruh `fn(side)` di `script()` (depth
berikutnya untuk invokeClaim bersarang): fault di
luar claim jadi `FAULT script=<what> side=<n> sig=
addr=`, script wajib fail (cek `FAULT ` diperluas),
sisi berikutnya tetap jalan. Breadcrumb `b65crumb`.
BELUM TERBUKTI akar crash ES2-nya sendiri; batch65
mengubahnya jadi fail yang menamai script/side/signal
bila masih crash, bukan verified.

## 3. Timeout rq_shader_texture: payload desync

TERAMATI dari source `RQ_Command_rqSelectShader`
vs builder payload adapter, dua desync:

- type0: builder menulis 12 byte (8 float + pad 4),
  claim maju 8. Pad dihapus.
- type6 (bones): claim `data=Align8(countPtr+11)`
  = type6+16; builder menaruh data di +8, terminator
  8 terlewat, loop sub=0 membaca nol sampai timeout
  10s. Builder kini pad 8 sesudah align.
- Indeks binding matrix 4/5 di luar `mBindings[4]`
  (loc terbaca bonesLocation/sampah, want 204/205
  tak terjangkau): indeks 0/1, want loc=200/201.

Preset `kGetTextureSize` diisi semua indeks
(exact/near/gen tiga panggilan; indeks 1-2 lama
default 7).

## 4. Preset callIdx kumulatif (model hilang)

Log kedua sisi sama, want hilang, akar sama seperti
lights batch64 — preset hanya indeks 0, panggilan
berikutnya membaca default:

| case | fix |
|---|---|
| brw_stalac_pipe | retInt PipelineOpen semua indeks 1 lalu 0 (open-fail kedua lama truthy 7, ret=F2 bukan NULL) |
| brw_p2core | retTag HeapCreate/FreeListCreate semua indeks per skenario (heapfail/freelistfail lama sukses) |
| brw_texturedb | retTag/retInt PngRead/ImageFindFormat/RasterCreate/TextureCreate semua indeks (reuse = panggilan kedua) |

## 5. Want/tag salah (log sama)

- brw_misc: want fmt printf `...%s\n` literal;
  `strTag` memetakan newline ke `?`. Want diperbaiki
  ke `%s?"`.
- brw_rq_draw: indices = curCPUBuffer+offset16,
  quad = indices+count9; want `F10+0x0` diperbaiki
  `F10+0x16` / `F10+0x25` (offset desimal di ptrTag),
  attrib ptr index1 `F11+0x4`.
- brw_renderstate: out state invalid tak ditulis,
  sentinel `0xA5A5A5A5` ditag `asing`. `ptrTag` kini
  menag nilai <4GB sebagai `int` (pointer A/B 64-bit
  kanonis selalu di atasnya).

## 6. Source: D3D9 raster format alpha terbalik

Batch64 brw3_native @30 TERAMATI: RwRasterCreate
w=4 h=2 d=32, orig f=1540 (0x604), rev f=1284
(0x504), seed d3dFormat=0/flags=0 (tanpa alpha).
888=0x600, 8888=0x500; mapping rev di
`TexCreate.cpp` `_rwOpenGLNativeTextureReadD3D9`
terbalik (`hasAlpha ? 0x600 : 0x500`). Diperbaiki
`hasAlpha ? 0x500 : 0x600` + komentar, sama seperti
ReadTextureDataRaster. Satu-satunya edit source.

## 7. Di luar scope file ini (untuk integrator)

Case batch2/3/4/5 tidak diedit tugas ini. Akar yang
sudah teridentifikasi dari firstFail batch64:

- snapdiff batch2-4 (plant/ba/world/custom/barstate/
  texworld/clump): pola §1, port `normBuf`+`snapx`
  ke hashNorm file-file itu.
- brw3_image: PngCreateWrite `a=` adalah low32
  pointer string versi "1.6.34" (orig/rev beda base),
  recorder harus ptrTag, bukan int.
- brw3_buildrq: snprintf format konstan di-inline
  compiler rev (orig PLT), asimetri sink seperti
  memcmp rq_draw batch64; lepas sink snprintf atau
  model ulang di adapter batch3.
- brw2_sprite/brw2_wrapped/brw2_emu `asing`: pointer
  di luar fabrikasi/global/stack/DSO (heap/callback);
  perlu tag/diag alamat seperti snapx.
- brw2_node sudah FAULT claim=0 sig=11 addr=NULL
  (diag batch64 bekerja); crash texdb/misc/matfx/
  emu/buildrq-texdb/emu_rq/chase_heap dan timeout
  graphics_thread masih agregat di file batch2-4 —
  port guard §2 ke sana.

## 8. Rerun batch65

1. **renderware** — §1-§6 sekaligus. Prediksi
   INFERENSI: misc/stalac/p2core/rq_draw/renderstate
   berpeluang pass (want/preset/tag), rq_shader
   tidak timeout lagi, texturedb snapdiff sembuh
   (§1+§4), es2shader/es2texture jadi FAULT diag
   bila akar crash-nya belum sembuh, pipe_init_term
   menamai byte via snapx bila masih beda.
2. rw2/rwstuff_vis/rqtexdb tidak perlu rerun untuk
   slice ini (tuntas, file-nya tidak disentuh).

Yang tidak boleh: klaim verified dari dokumen ini;
mengembalikan scan hashNorm kelipatan 8; melepas cek
FAULT; memensiunkan case dengan #if 0.

## Verifikasi slice ini

`g++ -std=c++17 -fsyntax-only` lolos untuk
`test_batch_renderware.cpp` dan `TexCreate.cpp`.
aarch64 clang tidak ditemukan di VM ini saat cek
(BELUM TERBUKTI syntax arm64; perubahan hanya C++
portabel + sigaction yang sudah dipakai file ini).
Tanpa perangkat/build APK/commit/push, tanpa edit
file bersama/samptest/lib/aset/TARGET.md. File lain
yang berubah di working tree adalah worker paralel,
bukan slice ini.
