# Batch37 — RW/Renderer lapis4 (host saja)

HEAD 032e613, ADB offline, verified tidak naik dari kerja
host. Bukti: `~/workspace/gtasa-results/2026-12-19-58cd5be/`
(w22*/wave24/wave28) + `2026-12-19-batch34/` (wave34/36
rerun sesudah batch34; w22/24/28 belum rerun sesudah
batch35/36). Disasm orig dari lib samptest ab39a4ce
(read-only), rev dari `device-test/build/.../libdtrev.so`
build batch36.

## Cluster nonpass slice (angka konkret, run terakhir)

Total 48 case / 359 simbol klaim nonpass:

| cluster | case | simbol | status |
|---|---|---|---|
| w22 core | 2 | 11 | 1 fail render_state, 1 crash d3d8_xbox |
| w22 pipe | 7 | 47 | crash heap/build/clone/node_ops/cluster_data/cluster_attrs/packet (lifecycle pass) |
| w22 rq | 3 | 27 | fail pure/vertex_state/shader |
| w22 texdb | 1 | 1 | fail load |
| w22 vis | 3 | 32 | fail basic/vehicle + timeout lists (fix batch36, belum rerun) |
| w24 | 9 | 103 | crash pure_misc19/opengl_lights3/frame_async7/clump11/worldobj24; fail bintex10/handy6/multitex7/skin16 (skin fix batch36) |
| w28 | 6 | 54 | crash lights23 (fix batch36)/geometry_native10/camera2; fail worldpipe13/module_opens5/emu_cursource1 |
| w34 (batch34 rerun) | 10 | 52 | fail semua kecuali notify_achievements; fix storage batch35 + diag batch36 belum rerun |
| w36 (batch34 rerun) | 7 | 32 | fail s_initEGL; fix batch35/36 belum rerun |

RenderWare sisa 972 belum verified (subsistem terbesar,
dari tugas koordinator).

## Bug rev nyata (terbukti disasm, sudah difix)

### 1. dxtSwizzler_GetNativeFormat no-cap 4 → 3 — TERAMATI
`w22_rq_pure` rets@0 orig=3 rev=4 (RQCaps[3]=RQCaps[4]=0).
Orig 0x243AF0: caps[3]→0; else caps[4] csinc 3/1
(0x243B10 `orr w8,#3`, eq→3). Rev
`RenderQueueFree.cpp` menyimpan 4. Fix 3 (STF_UNC);
host test `test_render_queue_free.cpp` 4→3. Catatan
konflik dedupe di DXTTextureSwizzler.h sudah menyebut
nilai 3 ini.

### 2. TextureDatabase LoadEntry streamMode force terbalik — TERAMATI
`w22_texdb_load` rets@78 (entry pertama, u16@+0xC)
orig=2 rev=258 (0x0102: format2+streamMode1).
Orig 0x284114-24: `and w8,w21,#0xfffff0ff; orr w9,w8,#0x100;
tst w27(flags),#0x10; csel w24,w21,w9,eq` — eq
(flags&0x10==0, non-detail) memilih packed tak-dipaksa,
ne (detail) memilih streamMode=1 dipaksa. Rev
`TextureDatabase.cpp` memaksa pada `!(flags&0x10)`,
persis terbalik. Fix `if (flags & 0x10)`; host test
`test_texture_database.cpp`: wheel streamMode 2
(default kategori), detail streamMode 1 (dipaksa,
mengabaikan streammode=2). Bytes diff @91
(quoted-name, sizes 140/133) BELUM TERBUKTI akar —
parsing quote orig 0x283A44-90 sama bentuknya dengan
rev; rerun sesudah fix ini yang membacanya.

## Crash/fail fixture lapis berikutnya (terbukti pola, sudah difix)

### 3. w24: 3 mangled typo panjang nama → panggil nullptr — TERAMATI
Audit semua literal `_Z...` slice vs dynsym orig +
ledger (loader: _ZL unik via ledger) + `rev_` libdtrev:
hanya 3 nama tidak resolve di mana pun, semuanya typo
panjang di test_wave24.cpp, dan `Side::fn` mengembalikan
nullptr yang langsung dipanggil:
- `_Z25_rpOpenGLLightPluginAttachv` → `_Z26_...`
  (setupWorld w24_opengl_lights, crash)
- `_Z24_rpClumpRegisterExtensionsv` → `_Z26_...`
  (w24_clump, crash)
- `_Z14RpClumpGetWorldPK7RpClump` ×2 → `_Z15_...`
  (w24_worldobj; ini crash berikutnya sesudah fix
  oldSync batch36)
Nama benar TERAMATI di symtab orig (0x2CC614/0x2B9F50/
0x2C82F0) dan ledger. Audit yang sama: w22/w28/w34
bersih; w36 sisa miss semuanya sudah ditangani
by-address/plain (s_initEGL dkk, s_event_globalThiz,
L41_KeyboardWasVisible fallback batch36).

### 4. w22_core_render_state: CurrRasterTarget tak resolve dua sisi — TERAMATI
firstFail `CurrRasterTarget`, failures=2 (satu per sisi,
cmpOut sendiri lulus). Global TU-static dua sisi: orig
`_ZL16CurrRasterTarget` 0x8901B8 (bukan dynsym, bukan
baris ledger), rev salinan anon-namespace BaSpriteGl
`rev__ZN12_GLOBAL__N_116CurrRasterTargetE` — terbukti
slot yang ditulis rev SetRasterContext (disasm libdtrev
0xd7671c str ke 0x3d8e9e8; salinan `rev__ZL16...` milik
BaSpriteGlFree2, bukan ini). Fix fixture: orig
by-address via anchor TheCamera 0xBBA8D0, rev revNamed.

### 5. w28_camera: frame dipoke, lFrame nol — TERAMATI mekanisme
Pola sama w28_lights batch36: fixture poke frame ke
camera+8; CameraDestroy orig 0x6F80E8 memanggil
`_rwObjectHasFrameSetFrame(camera,nullptr)` yang
release-nya berjalan di lFrame+0x10 (nol) → store null.
Fix: `_rwObjectHasFrameSetFrame(camera,frame)`.
Poke frame lain di slice (w22 atomic, w24 cam/light,
w28 shadow light) tidak diubah: tidak ada destroy/
release terbukti di case-nya (shadow pass).

### 6. w24_pure_misc: fclose pada handle OS — TERAMATI tipe, INFERENSI titik crash
`rwES2fopen` mengembalikan handle OS_FileOpen
(Es2BaFsys.cpp, orig 0x27D5EC), bukan FILE*; fixture
memanggil `std::fclose((FILE*)fh)`. Fix tutup via
`_rwES2fclose` (orig 0x27D348, rev ada). Apakah fh
non-null untuk /dev/null di perangkat BELUM TERBUKTI;
bila null, crash pure_misc ada di tempat lain.

## Diag baru (0 klaim, tanpa klaim akar)

`w22_diag_heap_{orig,rev}` + `w22_diag_pipe_{orig,rev}`
di test_wave22.cpp: satu sisi per case, checkpoint
sebelum/sesudah RxHeapCreate/Alloc/Free/Destroy dan
_rxPipelineOpen/_rxHeapGlobal/nodeDef sector+atomic/
RxPipelineCreate/Lock/AddFragment(sector)/Unlock.
Membelah cluster pipe crash (47 simbol) dan akar
bersama w28_worldpipe createSector (rets@28 orig1
rev0) + w28_module_opens WorldOpen (rets@0 orig1
rev0; WorldOpen rev gagal di _rpWorldPipelineOpen
atau freeList — INFERENSI rantai yang sama).
Integrator: regen cases.inc untuk 4 case diag ini
(file bersama tidak disentuh).

## Audit tanpa fix (jujur BELUM TERBUKTI)

- `w22_rq_vertex_state` rets@9 orig0 rev1
  (vertexCur==-1 sesudah Apply): disasm orig Apply
  0x267FD8 memang menyimpan -1 ke kedua curBuffer
  (0x2680DC/E0, GOT ke 0x89A240/0x89A250) dan rev
  sama; cachedDesc+4 @8 sama. Akar selisih BELUM
  TERBUKTI (slot fixture terbukti benar di case RQ
  lain yang pass) — rev tidak diubah.
- `w22_rq_shader` rets@238 orig0 rev-1, bytes@28
  orig00 revA5; `w28_emu_cursource` rets@2 orig89
  rev0 (dedupe pixelSrc/vertexSrc yang sudah dicatat
  di fixture); `w24_bintex` bytes@64 (cam+0x100)
  orig58 rev35; `w24_handy` bytes@2 orig80 rev30;
  `w24_multitex` bytes@9 orig60 rev00: belum
  dilokalisasi ke instruksi; tidak ditebak.
- Crash w22_core_d3d8_xbox, w24_frame_async,
  w28_geometry_native: nama resolve bersih, tidak ada
  pola nullptr-call terbukti statis; butuh checkpoint
  rerun/diag split berikutnya.
- w34/w36: audit nama storage/slot vs libdtrev bersih
  (31 slot s_* + service/class/ctor + achievements/
  queries dua sisi ada; seedGlobal w36 plain ada).
  Lapis berikutnya hanya terbaca sesudah rerun
  batch35/36; diag w34 batch36 sudah terpasang.
- vis_render_lists split batch36: belum rerun; tidak
  ada titik gagal statis baru yang terbukti.

## Verifikasi host
Syntax aarch64-linux-android26-clang++ `-O2 -std=c++17
-fPIC -fsyntax-only`: test_wave22/24/28/34/36.cpp +
RenderQueueFree.cpp + TextureDatabase.cpp (`-Isource`)
semua OK. Host test target terkait: build +
`test_render_queue_free` all pass,
`test_texture_database` all pass. Tidak ada ctest
penuh/APK/run perangkat (ADB offline).

## File diubah (slice ini saja)
- source/game/Renderer/RenderQueueFree.cpp (NativeFormat 3)
- source/game/Renderer/TextureDatabase.cpp (streamMode force)
- tests/test_render_queue_free.cpp, tests/test_texture_database.cpp
- device-test/native/tests/test_wave22.cpp (CurrRasterTarget, diag pipe/heap)
- device-test/native/tests/test_wave24.cpp (3 mangled typo, _rwES2fclose)
- device-test/native/tests/test_wave28.cpp (camera SetFrame)
- device-test/proposals/batch37/rw-render.md (file ini)

## Rerun diminta (sesudah ADB pulih, regen cases.inc)
w22core/w22pipe(+diag)/w22rq/w22texdb/w22vis, wave24,
wave28, wave34(+diag), wave36. Verified hanya naik
dari A/B lulus di perangkat.
