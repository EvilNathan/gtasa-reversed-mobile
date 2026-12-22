# Batch66 RENDERWARE — port normBuf/snapx/guard, 2 bug source, asing

HEAD `cbe3621`, bukti batch65: `renderware` 21 pass/
20 fail/9 crash/1 timeout (51 case). Edit slice ini
HANYA `test_batch_renderware.cpp`,
`test_batch2_renderware.cpp`,
`test_batch3_renderware.cpp`,
`test_batch4_renderware.cpp`, source
`source/game/Renderer/OpenGLPipe.cpp` (§3),
`source/game/Renderer/RQES2ShaderFree.cpp` (§4), dan
file ini. Tanpa perangkat/build APK/commit/push/file
bersama/samptest. Tidak ada klaim verified.

## 1. Port normBuf + snapx ke batch2/3/4 (fail terbesar)

TERAMATI batch65 snapdiff log-arg-sama di file yang
belum dapat port batch65: `brw3_ba` g7, `brw3_world`
f26, `brw3_custom` f1, `brw4_barstate` f0,
`brw4_texdb_world_node` f0, `brw4_plant` f0,
`brw4_clump` f0 (7 case). `hashNorm`/`hashTag` lama
di ketiga file hanya scan offset kelipatan 8.

Port persis mekanisme batch65 file utama: `normBuf()`
scan semua offset byte (deteksi dari salinan asli,
saring pointer kanonis >4GB/<2^48, fabrikasi satu
rentang kontigu), `snapx=<seg>@<off>:<orig>/<rev>`
untuk byte pertama beda, `g_snapSeq`/`g_origSnaps`
direset per script. Batch4 mempertahankan rentang
fabrikasi diperluas `0x200000` dari hashTag lamanya
(queueEnd di luar array fabrikasi). `ptrTag` ketiga
file ikut port batch65: nilai <4GB ditag `int`, bukan
`asing`. Batch5 (4/4 pass) tidak disentuh.

## 2. Port fault guard tingkat script ke batch2/3/4

Crash agregat batch65 di file-file itu: `brw2_texdb`,
`brw2_misc`, `brw3_matfx`, `brw3_emu`, `brw3_texdb`,
`brw4_emu_rq`, `brw4_chase_heap` (7 case) +
`brw4_graphics_thread` timeout (thread, guard tidak
menolong). `runGuarded()` batch65 diport: membungkus
`seedAll`+`fn(side)`, fault di luar claim jadi
`FAULT script=<what> side=<n> sig= addr=`, cek
`FAULT ` diperluas dari `FAULT claim=`. Di file utama
`seedAll` yang tadinya di luar guard kini ikut masuk
(`brw_es2shader`/`brw_es2texture` tetap crash agregat
batch65 walau script ter-guard; akar BELUM TERBUKTI,
batch66 mengubahnya jadi FAULT bernama bila crash di
seed/script, atau membuktikan crash-nya di
setup/teardown bila tetap agregat).

## 3. Source: _rwOpenGLPrimConvTbl[4] = 5, bukan 0

Batch65 `brw_pipe_init_term` snapx `g0@16:05/00`:
g0 = `_rwOpenGLPrimConvTbl`, byte 16 = indeks 4,
orig 5 rev 0. `OpenGLPipe.cpp` PipelineInit menulis
`[4]=0`; tabel kembar `openGLPrimConvTbl` di
`NodeOpenGLSubmitNoLight.cpp` menulis `[4]=5`
(GL_TRIANGLE_STRIP). Diperbaiki `[4]=5` + komentar.
Kedua script pipe (dasar+mutasi, failures=2) akar
yang sama.

## 4. Source: SelectShader type1 maju 8, bukan 16

Batch65 `brw_rq_shader_texture` @4: orig FAULT
asing, rev `glUniform3fv loc=102`. Producer
`ES2VectorBinding::Apply` numVals=2 menulis slot
payload 8 byte (TERAMATI `ES2VectorBinding.cpp`
case 2 `Cursor() = payload + 8`); consumer rev
`RQ_Command_rqSelectShader` case 1 maju `next+0x10`
dan builder payload adapter menulis 16 byte, jadi
orig membaca float data sebagai subcommand/index
sampah lalu fault. Fix dua sisi: source case 1
`p = next + 8`, builder `bytes = type<=1 ? 8 : ...`.

## 5. Asing: VirtCb slot6, heap px, PNG versi

- `brw2_sprite` (absent `asing`) + `brw2_emu` (log
  beda `b=asing` vs `b=DSO`): VirtCb slot6 =
  `RQTexture::Select(uint32 stage)` (vtable: D1,D0,
  SetAniso,SetWrap,SetMipMode,UploadMip,Select);
  `a` adalah stage int, `b` register sampah.
  `rec_Virt` batch2/3/4 kini slot6 log
  `stage=<a>` tanpa `b`; slot lain tidak berubah.
- `brw2_wrapped` px=asing: px glTexImage2D adalah
  heap hasil dekompresi DXT di dalam claim. Recorder
  batch2/3 `pxTag()`: fab/global tetap ptrTag, heap
  di-hash isi piksel `HEAP:<hash>` sebesar w*h*bpp
  (bpp dari type/format, cap 4096, w/h 1..2048).
- `brw3_image` PngCreateWrite `a=` low32 pointer
  string versi: recorder baru `rec_PngCreate<S>`
  untuk `png_create_write/read_struct_2`, log
  `ver="1.6.34"` via strTag, bukan recPU uint32.
- `brw3_buildrq` snprintf asimetris (format konstan
  di-inline rev, orig PLT): sink `snprintf` dilepas
  di case buildrq saja; isi pixelSrc/vertexSrc tetap
  dibandingkan lewat snap global + snapx.

## 6. Want/preset salah (log orig=rev)

- `brw_p2core` model hilang NodeBodyCb: param =
  `&_rxExecCtxGlobal.param` offset 0x18 = 24 desimal
  di ptrTag, want `param=G4+0x24` (lama G4+0x0).
  Preset NodeBody semua indeks: valid 1, invalid 0
  (panggilan kedua callIdx=1 lama default 7 truthy,
  ret bukan NULL).
- `brw_rq_draw` model hilang attrib index1: seed
  count=2, format=1 (GL_BYTE 5120), norm=1,
  offset=4; want lama size=3/type=5126/norm=0 adalah
  jalur tri-strip fixup DrawIndexed. Want diperbaiki
  `size=2,type=5120,norm=1,stride=32,ptr=F11+0x4`.

## 7. Diag texturedb (akar BELUM TERBUKTI)

`brw_texturedb` @23 orig `call DeleteTextures
ret=2048` (queue tersisa 1) vs rev
`TextureAnnihilate F10` snapx `f1@220:01/00`:
INFERENSI rev meng-annihilate F10 dua kali sampai
queue 0, orig berhenti sesudah budget 2048>=1000.
Source rev DeleteTextures tampak benar (pop
belakang, refCount!=1 skip, deleted>=maxTexels
break) dan EntryDelete jalur yang sama ret=2048
kedua sisi, jadi akar tidak diklaim. Ditambah baris
`state DeleteTextures queue=<n> entry0/1/2=<tag>`
sesudah panggilan kedua agar rerun menamai entry
yang tersisa. Bukan fix; case ini diperkirakan
tetap fail batch66 dengan diag lebih tajam.

Sisa fail yang tidak disentuh: `brw2_node` FAULT
NULL, `brw2_plant` FAULT DSO, `brw3_native` FAULT
int16 (seed/model dalam, butuh bedah layout
tersendiri), timeout graphics_thread.

## 8. Rerun batch66

1. **renderware** — §1-§7 sekaligus. Prediksi
   INFERENSI: pipe_init_term, rq_shader_texture,
   p2core, rq_draw berpeluang pass (bug source/
   want/preset); sprite/emu/wrapped/image/buildrq
   berpeluang pass (asing/recorder); 7 snapdiff
   batch3/4 sembuh bila akarnya pointer tak-sejajar,
   selain itu snapx menamai byte-nya; 7 crash
   batch2-4 + es2 jadi FAULT bernama bila crash di
   seed/script/claim.
2. rw2/rwstuff_vis/rqtexdb tidak perlu rerun untuk
   slice ini (tuntas, file-nya tidak disentuh).
   Catatan: OpenGLPipe/RQES2ShaderFree adalah source
   bersama libdtrev; case lain yang memakai
   PipelineInit/SelectShader ikut berubah perilakunya
   ke arah orig.

Yang tidak boleh: klaim verified dari dokumen ini;
mengembalikan scan kelipatan 8; melepas cek FAULT;
memensiunkan case dengan #if 0.

## Verifikasi slice ini

`g++ -std=c++17 -fsyntax-only` lolos untuk keempat
file test renderware + `OpenGLPipe.cpp` +
`RQES2ShaderFree.cpp` (warning offsetof lama di
ES2Shader.h, bukan dari edit ini). aarch64 clang
tidak ditemukan di VM ini saat cek (BELUM TERBUKTI
syntax arm64; perubahan C++ portabel + sigaction
yang sudah dipakai file-file ini). Tanpa
perangkat/build APK/commit/push, tanpa edit file
bersama/samptest/lib/aset/TARGET.md. File lain yang
berubah di working tree adalah worker paralel,
bukan slice ini.
