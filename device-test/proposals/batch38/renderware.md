# Batch38 slice B — RenderWare/RW: sisa unverified & peluang wire proposal lama

HEAD `a61c600`, verified 14.098/18.265 (77,19%). Analisis host saja:
ledger + `device-test/RESULTS.md` (tail batch34–37) +
`proposals/renderware/` (10 file) + `proposals/batch37/rw-render.md` +
`AUDIT-SISA.md` + `ZL-ALIAS.md` + `hostaudit-renderware.md`.
Tidak ada file bersama/source disentuh, tidak commit/push, tidak ADB.
Angka di bawah dihitung ulang dari ledger + klaim `DT_TEST`
(regex sama dengan `tools/gen_includes.py`) pada HEAD ini.

## Kesimpulan utama (TERAMATI)

**Plafon 1.147 itu sudah ter-wire; peluangnya bukan adapter baru.**
10 proposal renderware memetakan 1.712 fungsi (era RW unverified
1.713), tier A/bisa-A/B = **1.147** persis
(134+126+119+110+137+133+96+120+92+80). Sejak itu RW naik
628 → 1.369 verified (+741). Sisa RW unverified kini **972**
dari 2.341, dan **972/972 sudah terklaim** `DT_TEST` dalam
**499 case** (1.013 pasangan case-simbol; 8 simbol diklaim >1 case).
Tidak ada satu pun sisa RW tanpa adapter. Jadi "wire proposal lama"
sudah tuntas — yang tersisa murni (1) rerun sesudah fix
batch35–37, (2) triase fixture/rev cluster nonpass, (3) penguatan
case lemah sebelum klaimnya di-apply. Menulis adapter RW baru
sekarang = duplikasi klaim, bukan kenaikan.

Komposisi pengklaim sisa 972: `test_wave15_rw.cpp` 324 case
1-simbol/324 klaim; tulisan tangan multi-simbol: wave22 118,
wave24 103, wave19 95 (emuimm/gl2/rwstuff), batch_renderware 60,
wave28 54, batch3 53, batch2 42, wave27 25, batch4 24, sisanya
≤14 per file. Case terbesar yang masih memblokir banyak simbol:
w24_worldobj 24, w28_lights 23, append_w19_e 20, w24_pure_misc 19,
w22_rq_pure 17, w24_skin 16, w22_vis_render_basic 14.

## Per slice proposal: dulu vs kini

| slice | terpetakan | tier A | unver kini | _ZL unver kini |
|---|---:|---:|---:|---:|
| core-pipe-driver | 288 | 134 | 169 | 33 |
| emu-imm | 134 | 126 | 46 | 0 |
| gl2toes2-rest | 125 | 119 | 58 | 0 |
| matfx-uvanim | 164 | 110 | 132 | 14 |
| pipes-custom | 185 | 137 | 36 | 3 |
| rq-texdb | 224 | 133 | 90 | 0 |
| rwstuff-rest | 119 | 96 | 80 | 1 |
| rwstuff-visibility | 133 | 120 | 85 | 8 |
| skin-hanim-tools | 150 | 92 | 121 | 27 |
| world | 190 | 80 | 155 | 79 |
| **total** | **1.712** | **1.147** | **972** | **165** |

Catatan kejujuran: kenaikan per slice tidak sama dengan tier A yang
lulus — gelombang sesudah proposal juga mengklaim tier P/X dan
`_ZL` (infra alias, lihat bawah), jadi sisa 972 adalah campuran
A belum-lulus + P/X yang sudah diklaim. Untuk 5 slice yang
lampiran proposalnya beralamat+tier, sisa tier A terukur persis:
core-pipe-driver A64/P93/X12, rq-texdb A35/X3 (P tak berformat
alamat), rwstuff-visibility A73/P4/X8, skin-hanim-tools A82/P39,
pipes-custom A **0** (123 alamat A unik semua verified; sisa
B33/C3). Empat slice tanpa lampiran alamat (emu-imm, gl2toes2-rest,
matfx-uvanim, rwstuff-rest, world) tier A sisanya BELUM TERBUKTI
per baris — jangan kutip angka A sisa untuk slice itu tanpa
memetakan ulang alamatnya.

Bacaan per slice (INFERENSI dari angka di atas + batch37):
- **pipes-custom hampir habis** (36 sisa, semua tier B/C): jangan
  investasi adapter; sisa bergerak hanya lewat fixture F-PIPE/
  sektor/flush-draw atau kebijakan parsial.
- **emu-imm + gl2toes2-rest** (104 sisa, 0 _ZL): pool A murni
  terbesar yang bersih dari risiko static; blocker-nya state
  queue/GL-emu, bukan resolusi simbol.
- **matfx-uvanim + skin-hanim-tools + world** (408 sisa):
  kenaikan historis paling lambat (gain 32/29/35 dari terpetakan);
  world didominasi _ZL (79/155) dan plugin-attach lifecycle.
- **rwstuff-visibility** (85 sisa, A73): fix batch36 (gate flags+2,
  tanda dot) + split lists belum rerun — kandidat kenaikan
  termurah per simbol.

## Urutan integrasi/rerun termurah (untuk integrator, sesudah ADB pulih)

1. **Rerun nol-kode cluster yang fix-nya sudah masuk batch35–37.**
   Batch37 mencatat 48 case/359 simbol nonpass RW; fix yang belum
   pernah dibaca perangkat: vis gate/dot + split lists (32 simbol),
   skin legacy-skip (16), texdb streamMode + rq NativeFormat,
   3 mangled-typo wave24 (clump/worldobj/opengl_lights),
   w28 lights/camera SetFrame, CurrRasterTarget by-address,
   worldobj old-callback stub. Jalankan diag dulu
   (`w22_diag_heap/pipe_{orig,rev}`, 0 klaim) sebelum grup pipe.
   Ini satu-satunya langkah yang bisa menaikkan verified tanpa
   menulis kode apa pun.
2. **Akar bersama pipe/heap** (w22pipe 47 + w28_worldpipe 13 +
   w28_module_opens 5 = 65 simbol, satu rantai INFERENSI:
   `_rxHeapGlobal`/pipesFreeList → RxPipelineCreate/Lock/
   AddFragment/Unlock → createSector/WorldOpen gagal di rev).
   Fix konkret: baca rets diag heap/pipe; bila heap null di rev,
   seed `RxHeapCreate(0x10000)` kedua sisi sudah dipasang batch36 —
   bila masih gagal, checkpoint per langkah di
   `CreatePlatformPipeline` rev vs orig 0x2CDB54, jangan tebak.
   Satu akar ini membuka 3 grup sekaligus; urutan di atas diag
   karena diag-nya sudah ada.
3. **wave15_rw 324 case 1-simbol: rerun apa adanya dulu, apply
   selektif.** Sudah ter-split per simbol (crash memblokir 1),
   jadi rerun-nya murah dan memberi peta pass/fail/crash persis.
   Tapi audit host (sampel 30 case) menemukan wave15 0 kuat/
   7 sedang/9 lemah dan mengestimasi ±56% klaim wave15 lemah
   (empty-state, non-null saja, input identik 2 iterasi, efek di
   heap/global tak ter-snapshot). Fix konkret sebelum apply massal:
   (a) isi list/dict sebelum ForAll, matriks berbeda untuk dua
   argumen setter, seed tekstur untuk lookup TXD; (b) snapshot
   isi heap/global hasil create; (c) model substring anti-vakum
   ala `script()` di `runEntry`. Alternatif kebijakan termurah:
   apply hanya case sedang/kuat, catat tier bukti di notes ledger
   untuk sisanya. Lulus lemah yang di-apply = inflasi ±180 simbol
   (estimasi audit, bukan teramati).
4. **Split per-entry case multi-simbol yang masih crash** sesudah
   langkah 1–2, pola yang sudah terbukti (vis lists, wave5/6):
   w24_worldobj (24), w24_pure_misc (19), w22_pipe_* sisa,
   w28_geometry_native (10), w24_frame_async. Split dulu, triase
   sesudahnya — crash satu entri tidak boleh menutupi 23 lainnya.
5. **Sisa fail terukur batch37 yang belum terlokalisasi** — butuh
   checkpoint/diag, bukan fix tebakan: w22_rq_vertex_state
   rets@9 (curBuffer -1 dua sisi sama di disasm; akar BELUM
   TERBUKTI), w22_rq_shader rets@238 + bytes@28, w28_emu_cursource
   (dedupe pixelSrc/vertexSrc), w24_bintex bytes@64 (cam+0x100),
   w24_handy bytes@2, w24_multitex bytes@9, crash
   w22_core_d3d8_xbox. Fix konkret: tambah checkpoint rets per
   tahap di case-case itu (0 klaim baru), rerun, baru putuskan
   rev-vs-fixture dari firstFail.
6. **Terakhir: tier P/X murni** (GL-emu nyata, texdb file/cache,
   thread graphics, lifecycle global). Ini butuh infra/kebijakan
   koordinator (EGL bersama, file sintetis, pembekuan waktu),
   bukan gelombang adapter rutin. Jangan klaim subset parsial
   sebagai verified penuh.

## Risiko static `_ZL` (165 dari 972 sisa)

- **Risiko resolusi sudah terbukti rendah di perangkat**: 96 `_ZL`
  RW sudah verified lewat jalur alias (orig by-address dari ledger
  karena dynsym 0 `_ZL`; rev `rev__ZL…` ter-globalize hanya bila
  tepat 1 definisi di arsip — `ZL-ALIAS.md`). 165 sisa semuanya
  terklaim bare by-name, 0 nama duplikat di ledger, jadi
  `gen_includes.py` tidak menolaknya dan `OrigSym` tidak
  fail-closed untuk mereka. Asumsi proposal lama "static tidak
  boleh diklaim" sudah kedaluwarsa; jangan pakai lagi untuk
  memotong daftar.
- **Risiko yang masih nyata, per pola:**
  1. Nama `T`+`t` (salinan asm-label global + static TU asal):
     `BMPImageSetSpan`, `ClumpAtomicCloneAndAttach`,
     `MoveTexturesCB` — globalize kini deterministik memilih
     salinan `T`, tapi kesetaraan perilaku `T` vs `t` BELUM
     TERBUKTI A/B. Fix konkret: audit `nm` libdtrev untuk 165
     nama sisa; yang punya >1 definisi rev dipindah ke
     `pairAt(addr, revName)` + klaim qualified `mangled@0xADDR`,
     bukan bare.
  2. Global data TU-static (bukan fungsi): pola CurrRasterTarget
     batch37 — slot orig `_ZL16CurrRasterTarget` bukan baris
     ledger, rev punya dua salinan anon-namespace dan yang benar
     adalah yang ditulis setter-nya. Fix konkret: untuk setiap
     poke global static, buktikan slot rev dari disasm setter
     (str target), bukan dari nama; orig by-address via anchor.
  3. `__cxx_global_array_dtor` ×2 di pipes-custom (0x232E00/
     0x232E04) sudah diklaim qualified di wave30 — jalur sah;
     jangan pernah klaim bare (32 baris nama sama di ledger,
     apply by-name akan menaikkan TU yang tidak diuji).
  4. State hidup di balik `_ZL` world (79 sisa, terbesar):
     resolusi aman, fixture-nya yang berisiko — callback plugin
     dan sektor butuh world-globals fabrikasi simetris; kegagalan
     di sini adalah crash fixture, bukan salah simbol. Perlakukan
     sebagai langkah 4/6, bukan blocker _ZL.

## Yang tidak boleh dilakukan

- Adapter RW baru untuk simbol yang sudah terklaim (972/972) —
  klaim duplikat tidak saling menguatkan; case terlemah yang lulus
  yang menentukan apply.
- Mengutip plafon 1.147 sebagai potensi kenaikan dari sekarang:
  plafon realistis dari posisi ini adalah sisa 972, dan itu pun
  menuntut semua never-pass akhirnya lulus termasuk tier P/X.
- Apply pass wave15 lemah tanpa penguatan/tier-note (langkah 3).
- Klaim bare nama duplikat / subset parsial sebagai verified penuh.

## Verifikasi analisis ini

Dihitung ulang host dari `ledger/functions-arm64.csv` +
`device-test/native/tests/*.cpp` pada HEAD a61c600: RW 2.341,
verified 1.369, unverified 972, terklaim 972/972 dalam 499 case,
_ZL sisa 165 (0 duplikat nama), wave15 324 klaim. Tier A proposal
dijumlah dari ringkasan 10 file `proposals/renderware/` = 1.147
dari 1.712 terpetakan; sisa tier A per alamat hanya untuk 5 slice
berlampiran alamat (angka di atas). Tidak ada build/run perangkat
di slice ini; verified hanya naik dari A/B lulus di perangkat.
