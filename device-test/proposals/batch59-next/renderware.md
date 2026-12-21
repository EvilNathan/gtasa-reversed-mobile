# Batch59-next RENDERWARE — peta sisa 491: rerun basi dulu, pipe crash, setup gate, veto duplikat

HEAD `6a89b52`, verified total 15.566/18.265; RenderWare
1.850/2.341, sisa **491** (semua `reversed`, scope game).
Pemetaan host read-only: ledger + klaim `DT_TEST` (regex
`tools/gen_includes.py`, klaim qualified `mangled@0xADDR`
dicocokkan per alamat) + arsip `~/workspace/gtasa-results/`
(23 direktori, hasil terakhir per simbol) + `RESULTS.md` +
`proposals/renderware/` (10 file, era sisa 1.713) +
`proposals/batch38/renderware.md` (era sisa 972) +
`proposals/batch43/rw-wave15.md`. Tanpa edit source/test/file
bersama, tanpa commit, tanpa perangkat. Tidak ada klaim
verified dari dokumen ini.

## Kesimpulan utama (TERAMATI)

**491/491 sudah terklaim adapter — adapter baru = duplikasi.**
495 pasangan case-simbol dalam 149 case; hanya 4 simbol
diklaim >1 case (semua `rwstuff_vis`, lihat veto). Sejak
batch38 (972) sisa turun 481: wave15 (324), emuimm, gl2
habis; yang tertinggal inti keras non-wave15. Komposisi
hasil terakhir per simbol: **fail 302, crash 187, pass 2**
(pass = 2 `__cxx_global_array_dtor` qualified, terblokir
veto nama, lihat bawah). Pernah-pass tapi kini fail: 3
(veto duplikat). Tidak ada simbol tanpa hasil sama sekali.

**Bukti terakhir sangat basi.** 325 simbol terakhir jalan
di run penuh 2026-12-19 `58cd5be`, 10 di `batch34`
(19 Des), hanya 156 di rerun 2026-12-21 `a61c600`
(batch35–37). Sejak itu masuk fix yang belum pernah dibaca
grup-grup ini: batch36 vis gate flags+2 + tanda dot,
RpSkin legacy-skip, dxtSwizzler format 3, TextureDatabase
streamMode; batch37 w24 mangled-typo, CurrRasterTarget
by-address, ES2 fclose; batch43 label `setup#N` kelima
file `test_batch*_renderware.cpp` + fix gl2 NaN→SPOT +
emuimm snap; batch47 polaritas `_rxChaseDependencies`
(pipeline rev null selama ini — simbolnya sendiri termasuk
491, `p2dep.cpp`); wave15 tuntas 503/503 batch53 sesudah
perbaikan seed/pipeline. Slice ini juga disjoint dari
working tree batch58 (hud/vehicle/ped/coremath/library;
tidak ada file Renderer/test-RW yang disentuh batch58).

Jadi langkah bernilai tertinggi batch59 bukan kode:
**rerun grup basi apa adanya**, baru triase dari firstFail
segar. Angka kenaikan dari rerun BELUM TERBUKTI — jangan
kutip pool sebagai janji.

## Cluster per keluarga DWARF (TERAMATI)

| keluarga | n | fail/crash/pass terakhir | run terakhir | `_ZL` |
|---|---:|---|---|---:|
| `src/pipe` (p2define 23, p2core 21, baim3d 8, p2heap 7) | 75 | 26/49/0 | a61c600 47, 58cd5be 20, batch34 8 | 3 |
| `world` (baworobj 37, bameshop 8, babinwor/baworld 5+5) | 57 | 20/37/0 | 58cd5be 28, a61c600 29 | 57 |
| `driver/mbr` (barstate 12, baintogl 10, basprigl 7) | 54 | 29/25/0 | 58cd5be 47, a61c600 7 | 6 |
| `world/pipe` (bapipew 9, native 9, wrldpipe 7, lights/pipe 6+6) | 45 | 26/19/0 | a61c600 25, 58cd5be 19, batch34 1 | 8 |
| `rq/es2` (RQES2Shader 14, RQES2Texture 12, Buffer 5) | 44 | 25/19/0 | 58cd5be 44 | 0 |
| `RwStuff` (VisibilityPlugins 21, MemoryMgr 9, handy 6) | 42 | 39/3/0 | 58cd5be 32, a61c600 10 | 9 |
| `Pipes` (PC_PlantsMgr 15, Grass 8, CustomCar 6, Building 4+2) | 36 | 32/2/2 | 58cd5be 36 | 3 |
| `src` lain (badevice 8, bacamera/baframe/basync 3+3+3) | 34 | 19/15/0 | a61c600 21, 58cd5be 13 | 24 |
| `src/texdb` (batexdb_runtime 23, batexdb 8) | 31 | 31/0/0 | 58cd5be 31 | 0 |
| `gl2toes2` (ImplShader 11, EmuRenderTarget 6) | 25 | 14/11/0 | 58cd5be 24, a61c600 1 | 0 |
| `plugin` (multiTex 8, effectPipes 4, skin/hanim/matfx/uvanim sisa) | 18 | 18/0/0 | a61c600 10, 58cd5be 8 | 18 |
| `tool` (rtpng 7, bmp/tilerd 2+2) | 15 | 8/7/0 | campuran | 7 |
| `rq` (RenderQueue 5, RQBuffer 3, RQTexture 2) | 15 | 15/0/0 | 58cd5be 15 | 0 |

`_ZL` total 135/491, semua terklaim bare, 0 nama duplikat
di ledger — resolusi bukan blocker (`ZL-ALIAS.md`: orig
by-address ledger, rev ter-globalize bila 1 definisi).
Risiko `_ZL` yang nyata hanya fixture state hidup
(world 57/57 `_ZL`, plugin 18/18) dan poke global data
TU-static (pola CurrRasterTarget; wave72/81 di bawah).

Ukuran fungsi: ≤32B 74, 33–128B 128, 129–512B 185,
513–2048B 96, >2048B 8 (terbesar TriStripMeshGenerate
4108B, `_rpGeometryNativeWrite` 3800B, BuildVertexSource
3728B, `_rxChaseDependencies` 3604B) — ekor besar ini
jangan jadi target awal.

## Cluster per grup pengklaim + pola firstFail (TERAMATI)

| grup | simbol | case | terakhir | catatan |
|---|---:|---:|---|---|
| `renderware` (batch1–5) | 181 | 45 | 58cd5be: fail 126/crash 55 | 30 fail + 15 crash case; belum rerun sejak label setup#N batch43 |
| `wave24` | 73 | 6 | a61c600: crash 50/fail 23 | w24_worldobj 24 + w24_pure_misc 19 crash |
| `w22pipe` | 47 | 7 | a61c600: crash 47 | semua crash; pra-fix polaritas chase batch47 |
| `wave28` | 31 | 5 | a61c600: fail 21/crash 10 | worldpipe 13 fail rets@31, geometry_native 10 crash |
| `w22rq` | 27 | 3 | 58cd5be: fail 27 | rq_pure 17 rets@0 orig=3 rev=4; rq_shader 6; vertex_state 4 |
| `wave27` | 25 | 6 | 58cd5be: fail 14/crash 11 | tristrip/mesh/native stream |
| `w22vis` | 13 | 1 | 58cd5be: fail 13 | vis_render_vehicle rets@256 + vals@138; pra-fix gate/dot batch36 |
| ekor kecil (wave46 10, rwstuff 8, wave45 8, rqtexdb 7, wave100 6, w22core 5, rwstuff_vis 4, wave99/43/72 3+3+3, sisanya grup 1–2) | 94 | 76 | mayoritas 58cd5be | singleton terukur, lihat urutan 4 |

Pola firstFail case fail (109 case, 302 simbol; kebanyakan
`checks=1` agregat rets/bytes/vals/log sehingga
"failures=1" bukan near-miss — diff pertama saja yang
terbaca): rets diff 74 simbol/12 case, **setup gate
70/14** (tahap tak terbaca di bukti lama; label setup#N
sudah terpasang batch43, tinggal rerun), log beda
recorder/sink 40/21, model hilang 36/27, bytes diff
23/3, model absen dilanggar 21/7, sisanya singleton
terukur. Crash: 36 case/187 simbol, terkonsentrasi —
6 case teratas (w24_worldobj 24, w24_pure_misc 19,
w22_pipe_build 11, w22_pipe_node_ops 11,
w28_geometry_native 10, w22_pipe_cluster_data 8) =
83 simbol; 73 case hanya mengklaim 1 simbol RW.

## Risiko veto (TERAMATI dari `apply_verified.py`)

Veto hanya lahir di dalam satu agregat apply: pass di satu
case vs fail/crash/timeout simbol sama (exact, atau
name-only antar klaim qualified/bare nama sama) di file
mana pun dalam agregat yang sama. Simbol already-verified
yang kini nonpass hanya dilaporkan, tidak diturunkan.

1. **Duplikat agregat `rwstuff_vis` (pool 3+1).**
   `plugin_accessors_w19_c` (test_wave19.cpp) mengklaim
   persis 4 simbol yang juga punya case individual
   (test_wave18.cpp): SetAtomicRenderCallback, SetAlphaCB,
   GetDistanceSquaredFromCamera lulus individual tapi
   w19_c fail → ketiganya vetoed; GetDotProduct fail di
   dua-duanya (orig=-32,11 rev=+32,11 — tanda dot, fix
   batch36 belum terbaca grup ini). Ini satu-satunya
   multi-claim di 491. Fix: pensiunkan klaim w19_c
   (pola pensiun varian superseded batch43/47 — case
   agregat murni duplikat case individual, bukan
   menyembunyikan fail unik), atau perbaiki w19_c sampai
   lulus; jangan apply agregat yang memuat dua-duanya
   sebelum salah satu jalan.
2. **`__cxx_global_array_dtor` qualified (pool 2).**
   `wave30/w30_array_dtor_bare_ret` pass untuk
   `@0x232E00` + `.3@0x232E04` (PC_PlantsMgr), tapi
   name-only conflict dengan klaim qualified saudara TU
   lain yang fail (mis. `gameother/bgo_gdtor_a/b`) dalam
   agregat yang sama memblokirnya — 32 baris nama sama di
   ledger. Klaim qualified-nya sendiri sah dan persis.
   Pilihan koordinator, jangan diam-diam: apply file
   wave30 dalam agregat terpisah tanpa file saudara yang
   fail, atau tunggu saudara lulus. Jangan pernah klaim
   bare nama ini.
3. **Komposisi agregat rerun.** Grup RW juga mengklaim
   banyak simbol already-verified; fail/crash mereka di
   rerun akan muncul sebagai veto-candidate laporan saja.
   Yang berbahaya hanya pass-baru yang juga nonpass di
   case lain dalam agregat — selain 2 pola di atas tidak
   ada multi-claim, jadi risiko veto rerun RW rendah
   asal w19_c ditangani dan wave30 dipisah.
4. Case agregat multi-simbol bukan risiko veto tapi
   risiko penutup: 1 crash/fail menahan semua simbol
   case itu (83 simbol di 6 case crash teratas).

## Urutan nilai batch59 (adapter/fix berikutnya)

1. **Rerun nol-kode grup basi (pool terbaca 335 simbol:
   325 @58cd5be + 10 @batch34).** `renderware`, `w22rq`,
   `w22vis`, `wave27`, `rwstuff`, `rwstuff_vis` (sesudah
   keputusan w19_c), `rqtexdb`, `wave46`, `wave100`,
   `wave45`, `wave99/43/72` + ekor 1–2 simbol, apa
   adanya. Ini membaca fix batch36/37/43/47 + label
   setup#N untuk pertama kali. Diag dulu bila ada
   (`w22_diag_heap/pipe_*`, 0 klaim) sebelum grup pipe.
   Apply `--veto` satu agregat RW; wave30 terpisah.
2. **Akar pipe/world crash (pool 118: w22pipe 47 +
   w24_worldobj 24 + w24_pure_misc 19 +
   w28_geometry_native 10 + w28_worldpipe 13 fail +
   module_opens 5).** Rerun sesudah polaritas chase
   batch47 + seed wave15 — INFERENSI satu rantai
   RxHeap→RxPipelineCreate/Lock/AddFragment/Unlock→
   WorldOpen/createSector (batch38/43). Bila masih
   crash: split per-entry case crash terbesar (pola
   varian mode hud/vehicle/ped) sebelum triase —
   crash 1 entri tidak boleh menutupi 23 lainnya;
   checkpoint per langkah CreatePlatformPipeline rev
   vs orig, jangan tebak/mask.
3. **Setup gate + model renderware (pool 181 grup,
   70 di antaranya setup).** Dari firstFail setup#N
   rerun langkah 1: perbaiki tahap yang ditunjuk
   (klaim resolve/alamat ledger/GOT-globals/patch sink)
   per file batch1–5, lalu model hilang/absen/log beda
   per case (brw2_emu log@19 RenderQueueFlush,
   brw2_handles emu_glDisable, dst — baca ulang sesudah
   rerun, bukti lama pra-fix). Bukan adapter baru.
4. **Singleton terukur satu-akar (pool ±35, murah).**
   wave46 10 case fail identik resolve
   `_rwStreamModuleOpen` (satu akar adapter);
   rqtexdb mip/listing 5 + ctor pixelShader
   (GetMipDimensions h orig=1 rev=-2^31, listing
   total/mip size 8 vs 12 — kandidat bug rev nyata,
   cek disasm dulu); wave72/81 slot GOT data global
   `_ZL` 4 (buktikan slot rev dari setter, pola
   CurrRasterTarget); rwstuff memory_tracking 8
   (orig=1480 rev=1328); w24 handy bytes@2 / multitex
   bytes@9 / bintex bytes@64; w22_rq_* rets diff
   (checkpoint per tahap 0-klaim dulu, akar BELUM
   TERBUKTI). Sebagian mungkin sudah flip di langkah 1.
5. **Fail agregat terukur (pool ±85).** w22rq 27,
   w22vis 13, w28_worldpipe 13, w27 mesh/tristrip,
   texdb 31 (semua fail, file/cache — butuh fixture
   file sintetis simetris, bukan tebakan). Tambah
   checkpoint rets/bytes per tahap agar diff kedua
   terbaca; putuskan rev-vs-fixture dari situ.
6. **Ekor keras terakhir (pool sisa).** driver
   barstate/baintogl/basprigl, rq/es2 shader+texture,
   gl2toes2 ImplShader/EmuRenderTarget, native
   stream/geometry, plant/grass/custom pipes, tool
   rtpng/bmp/tile: state GL/EGL hidup, lifecycle
   global, thread graphics. Split per-entry + seed
   simetris; jangan klaim subset parsial sebagai
   verified penuh, jangan mask lane tanpa atribusi.

Yang tidak boleh: adapter RW baru untuk simbol terklaim
(491/491); mengutip pool rerun sebagai kenaikan pasti;
apply agregat memuat w19_c + case individualnya bersamaan;
klaim bare `__cxx_global_array_dtor`; pensiun case
nonpass yang bukan duplikat/superseded hanya untuk
melewati veto.

## Verifikasi pemetaan

Dihitung host dari ledger HEAD `6a89b52` + regex klaim
gen_includes + arsip hasil per simbol: RW 2.341 =
1.850 verified + 491 reversed; terklaim 491/491, 495
pasangan, 149 case, multi-claim 4, `_ZL` 135 (0 duplikat
nama), hasil terakhir fail 302/crash 187/pass 2, run
terakhir 58cd5be 325 / a61c600 156 / batch34 10.
Proposal lama `proposals/renderware/` sudah ter-wire
semua (batch38); tidak ada plafon tier-A tersisa untuk
dikutip. Verified hanya naik dari pass A/B perangkat
integrator sesudah rerun di atas.
