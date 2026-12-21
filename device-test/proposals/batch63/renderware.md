# Batch63 RENDERWARE — akar adapter GOT-libc, descriptor, regresi rqtexdb

HEAD `88871f5`, bukti batch62 (`~/workspace/gtasa-results/
2026-12-22-batch62/`): `renderware` 4 pass/32 fail/15 crash
(9/131/55 simbol, pool reversed fail+crash 181); `rwstuff_vis`
58/59 (dot fix batch62 TERBUKTI: b60_dot_basis 42/42, 14 split
b61, dot individual 214/214; satu-satunya fail agregat pensiun
w19_c "case symbol missing"); `rqtexdb` 38/39 (crash signal 6
`atc_dxt_convert`, regresi dari 39/39 batch61); `rw2` 77/77
bersih, tidak disentuh.

Edit slice ini HANYA adapter rw: `test_batch_renderware.cpp`,
`test_batch2/3/4/5_renderware.cpp`, `test_batch9_rasterfast.cpp`,
`test_wave18.cpp` (atc), `test_wave19.cpp` (pensiun w19_c) +
file ini. Tidak ada edit source, tidak ada klaim verified;
verified hanya dari pass A/B perangkat rerun batch63.

## 1. Akar terbesar: GOT libc sink mem-patch adapter sendiri

TERAMATI dari struktur build: adapter test dan source rev
berada di DSO yang sama (libdtrev), jadi setup yang mem-patch
slot GOT `strcpy/memcpy/memset/strcmp/...` di DSO rev juga
mem-patch panggilan libc adapter sendiri. Recorder lama
batch1-4/9 memanggil `std::strcpy/memcpy/...` untuk semantik
nyata (rekursi ke recorder sendiri) dan jalur `!recActive()`
return tanpa semantik. Akibat berantai yang terbaca dari data:

- `findGotSlots` memakai `std::strcmp(symName, name)`; sesudah
  sink `strcmp` ter-patch, strcmp adapter return 0 untuk semua
  nama, semua slot GOT cocok dan ikut ter-patch, cek
  origTarget gagal. Itu akar setup#6 `brw2_es2` + `brw3_texdb`
  (kedua sd memuat strcmp di tengah daftar sink).
- `hashNorm` menormalisasi kata pointer dengan `std::memcpy`;
  selama logSink (`g_inRecorder`) memcpy itu no-op, hash snap
  memuat alamat mentah fab/global/DSO. Itu akar log beda @0
  yang flaky antar-batch (brw_emu_target/brw_lighting_callbacks
  fail batch59, pass 60/61, fail 62) dan sebagian log beda lain.
- Seed `std::strcpy/std::memset` (seedAll string fab28-31,
  zeroFab/zeroGlob) no-op bila sink-nya terdeklarasi case itu.
- Recorder libc yang terpanggil dari claim rekursi/no-op:
  kandidat akar sebagian crash agregat 15 case/55 simbol dan
  model absen "asing" (brw2_wrapped/brw2_p2).

Fix diterapkan di kelima file batch + rasterfast (pola
batch5 yang sudah manual): semantik manual `realStrcpy/
realStrncat/realStrcat/realMemcpy/realMemmove/realMemset/
realStrlen/realStrcmp/realStrncmp/realStrstr/realStrchr/
realMemcmp/realAtoi` dengan `RecGuard` (matikan perekam
selama semantik nyata, loop-idiom compiler tidak bisa bocor
jadi log memmove semu), dan jalur `!recActive()` menjalankan
semantik nyata tanpa log. Di batch5 guard yang sama dipasang
di real* yang sudah ada (akar memmove n=1 vs n=21
brw5_buildshader patch).

BELUM TERBUKTI berapa case log/crash yang sembuh oleh akar
ini; jangan kutip pool 181 sebagai kenaikan. Yang pasti
secara konstruksi: setup#6 dua case di atas tidak lagi
merusak patching-nya sendiri, dan hash snap ternormalisasi
lagi.

## 2. Fortify _chk: alias sink strcpy/strncat/memcpy/memmove

TERAMATI disasm libdtrev: `ES2Shader::CheckCompile` rev
memanggil `__strcpy_chk/__strncat_chk` (dest `line[512]`
diketahui compiler), orig memanggil `strcpy/strncat` polos.
Sink polos saja membuat panggilan rev lolos perekam dan log
asimetris (brw5_buildshader patch, kandidat brw_es2shader
crash). Setup batch1/2/3/5 kini mem-patch alias
`__<sink>_chk` di sisi mana pun yang punya slotnya, hanya
untuk sink polos yang dideklarasikan case itu; recorder _chk
mendelegasikan ke recorder polos (log identik, destlen
diabaikan). Orig tidak punya slot _chk, jadi alias tidak
mengubah sisi orig.

## 3. Descriptor setup: 14/14 case setup diperbaiki namanya

Audit host descriptor vs `llvm-nm` orig+rev dan relokasi GOT
kedua DSO (libGTASA/libdtrev di device-test/build): semua
setup#3/#4/#5 adalah salah nama/alamat descriptor, bukan
body. Sesudah fix audit bersih (0 masalah gd, 0 sink tanpa
GOT, 0 target mismatch):

| stage | case | akar TERAMATI |
|---|---|---|
| #4 (6/37) | brw2_plant | nama bare `PC_PlantTextureTab0/ModelsTab0`, asli mangled `_ZN9CPlantMgr19/18...E` |
| #4 | brw2_texdb | `11texelOverrun`, asli 12 |
| #4 | brw2_misc | rev heap di anon-namespace `_ZN12_GLOBAL__N_1...E`, bukan `_ZL...` |
| #4 | brw3_ba | rev projMat = `parallelMatrix` anon-namespace |
| #4 | brw3_matfx | rev lastBumpUVDataSize di fungsi anon-namespace |
| #4 | brw4_texdb_world_node | `11storedTexels`, asli 12 |
| #3 (4/11) | brw_stalac_pipe | gMemoryLimits terbelah `.0/.1` kedua DSO, pakai `.0` size 16 |
| #3 | brw_p2core | `_ZL24/29_rxPipes...`, asli 25/30 |
| #3 | brw_pipe_init_term | `_ZL24openglAllInOneInitRefCount`, asli 26 |
| #3 | brw4_graphics_thread | RenderQueue::Reset plt=true tapi orig direct-bl tanpa GOT; plt=false |
| #5 (2/13) | brw3_custom | alamat m_CloseLocTriListHead disalin dari CloseColEnt 0x8F19C0, asli 0x8EB998 |
| #5 | brw_baim2d | target emu_glPushMatrix 0x24DAAC, asli 0x24D908 |
| #6 (2/9) | brw2_es2, brw3_texdb | akar strcmp §1 |

Prediksi INFERENSI: 14 case ini mencapai entry untuk pertama
kali; pass/fail/crash sesudah entry belum terbukti.

## 4. Model hilang + sink asimetris + mutasi

- `brw2_handles`: log orig=rev, model mengharap
  `emu_glDisable(a=3040)`; TERAMATI disasm
  HandleTextureEnhancements `mov w0,#0xBC0` = 3008. Model
  diperbaiki ke a=3008 (satu-satunya failure case itu).
- `brw5_checkerror`: mutasi mode=2 tidak pernah terpicu
  karena `setMutate` kedua tidak me-reset `g_mutated`.
  `setMutate` kini arm ulang (reset) di keenam file adapter.
- `brw_es2texture` crash: sink ES2TextureD2 hanya ada GOT-nya
  di orig; rev D0 memanggil D2 direct. Sink dihapus (D2 jalan
  nyata kedua sisi, juga klaim case), want EmuShaderD1
  dihapus, jumlah sd 7->6.

## 5. Pensiun w19_c: #if 0 tidak memensiunkan apa pun

TERAMATI: `gen_includes.py` memindai DT_TEST dengan regex
tanpa peduli `#if 0`, jadi pensiun batch62 tetap mendaftarkan
case-nya tetapi fungsinya tidak terkompilasi ->
"case symbol missing", rwstuff_vis 58/59. Macro
`plugin_accessors_w19_c` kini DIHAPUS dari test_wave19.cpp
(komentar penjelas tanpa teks macro). Simulasi regex
gen_includes di host: w19_c tidak terdaftar, rwstuff_vis 58
case, 0 nama case duplikat. Integrator wajib regen
cases.inc lewat gen_includes.py seperti biasa; jangan edit
cases.inc tangan. Prediksi 58/58 bila tidak ada regresi;
pool simbol baru 0 (dot sudah terhitung batch62).

## 6. Regresi rqtexdb atc_dxt_convert: dimensi di luar domain

TERAMATI: crash signal 6 flaky (pass 59/60/61, crash
59-dormant/62) tanpa perubahan source. Akarnya input adapter
13x7 untuk format DXT: CreateUncompressed orig 0x2447F4
(stride=max(w,4), temp stride*max(h,4), disasm TERAMATI)
mendecode blok 4x4 penuh pada stride w, jadi 13x7 menulis
melewati buffer temp heap di orig DAN rev (host ASan:
heap-buffer-overflow AssignBlockToPixels,
DXTTextureSwizzler.cpp, ConvertToRaw32 fmt DXT 13x7).
Abort heap flaky tergantung layout. Fix adapter saja
(source quirk dipertahankan): format DXT memakai dimensi
16x8 (selaras blok) plus varian padded-aman 4x3 dan 3x8
(ceil(w/4)*4<=stride dan ceil(h/4)*4<=tinggi temp); format
non-DXT tetap 13x7. Host ASan keenam kombinasi fmt7-10 x
tiga dimensi bersih. Prediksi rqtexdb 39/39; simbolnya
sudah pernah pass, ini memulihkan veto crash, bukan pool
baru.

## 7. Diag varian baru (0 klaim baru)

- `script()` di keenam file: pesan log beda kini membuang
  hash snap dari kutipan orig/rev (firstFail 511 char tidak
  lagi menelan sisi rev) dan menambah `snapdiff=g<i>/f<i>/
  none` (indeks global/fab pertama yang hash-nya beda);
  pesan model absen menyertakan baris pelanggar pertama
  (strip snap, maks 160 char) agar "asing" menamai sink-nya.
- `invokeClaim` batch1-5: breadcrumb stderr ter-flush
  `b63crumb claim=<idx> side=<0/1>` sebelum tiap entry;
  baris terakhir logcat menamai entry+side yang fault pada
  crash agregat, sebelum split per-entry diputuskan.

## 8. Urutan rerun batch63

1. **renderware** — menguji §1-§4+§7 sekaligus: 14 case
   setup mencapai entry, handles/checkerror model, dan
   berapa log/crash yang sembuh oleh akar GOT-libc.
2. **rwstuff_vis** — pensiun w19_c tuntas (58 case).
3. **rqtexdb** — regresi atc pulih (39 case).
4. rw2 tidak perlu rerun untuk slice ini (77/77).

Yang tidak boleh: klaim verified dari dokumen ini; mengutip
pool 181 sebagai kenaikan pasti; mengembalikan dimensi DXT
13x7; memensiunkan case dengan #if 0; mengubah source
CreateUncompressed/OutputShaderCode untuk menutupi quirk
orig yang sudah terbukti sama di kedua sisi.

## Verifikasi slice ini

Host: `g++ -std=c++17 -fsyntax-only` lolos untuk kedelapan
file adapter yang diubah. Audit descriptor/sink vs nm+
relokasi orig/rev bersih sesudah fix (§3). Simulasi regex
gen_includes: w19_c hilang, rwstuff_vis 58, renderware 51,
rqtexdb 39, rw2 77, 0 duplikat. ASan host: overflow 13x7
terbukti, dimensi baru bersih (§6). Disasm orig
CreateUncompressedTexture32 0x2447F4, HandleTexture-
Enhancements 0x241688, CheckCompile rev __strcpy_chk dibaca
dari lib di device-test/build. Tanpa perangkat, tanpa
commit/push, tanpa edit file bersama/samptest/lib/aset/
docs/TARGET.md.
