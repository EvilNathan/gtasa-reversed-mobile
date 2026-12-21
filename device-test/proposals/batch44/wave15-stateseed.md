# Batch44 slice WAVE15-STATESEED — triase divergensi state-seed wave15

HEAD `fada80a`, verified 14.679/18.265. Host saja, tanpa ADB/run baru,
tanpa commit/push. Sumber: `wave15`/`core15`/`platform15`/
`animation_wave15`/`wave15al|png|jpg|mpg` 2026-12-19-58cd5be,
`wave15png` 2026-12-21-batch40, `platform15`/`libalc`/`save_wave15`
2026-12-21-batch42, batch43 `gl2` 11/11 + `emuimm` 10/10 hijau
(frontier pindah ke state-seed). Catatan penting: diag s20 +
label buffer batch43 BELUM pernah jalan (batch43 tidak memuat grup
wave15), jadi atribusi buffer klaster rw masih dari pola byte +
pembacaan kode. Label: TERAMATI / INFERENSI / BELUM TERBUKTI.

## 1. Klaster + akar

### rw (492 case: 159 pass = 152 diag + 7 PluginAttach, 298 fail, 34 crash)
Semua entry non-attach fail; firstFail mengelompok di offset tetap
tanpa peduli entry/family (TERAMATI):

- `@32 orig=a4 rev=bc` ×169 (matfx/multitex/skin/hanim/uvanim),
  `@56 orig=94 rev=04` ×18 (world): low byte lane ≡4 mod 8 di
  KEDUA sisi. `normBytes` hanya menormalisasi lane `ptrLike`
  (nilai 8-aligned), jadi lane pointer ke objek fixture yang
  duduk tak-aligned (freelist/plugin-extension +4) dibandingkan
  mentah per sisi — alamat heap, bukan identitas. Akar sama
  persis dengan anim `@140 f0/b4` ×273 yang difix batch37
  (known-buffer bypass), belum pernah diterapkan ke rw
  (TERAMATI pola byte + kode; buffer persisnya BELUM TERBUKTI
  sampai s20 berlabel jalan).
- `@48 orig=04 rev=03` ×45 (txd/hanim-anim/handy/world): selisih
  integer kecil, bukan lane pointer — divergensi state nyata
  (count/refcount/offset plugin) atau seeding asimetris.
  BELUM TERBUKTI; s20 berlabel yang menamai buffer-nya.
- `@7 orig=41 rev=00` ×38 (handy/world): byte teratas lane 0,
  low byte sama — pointer bertag (0x41…) vs null/untagged.
  Bukan pola known-buffer; kandidat seeding pipeline world
  (rev WorldOpen null, diag s19 batch43) yang menyimpan lane
  di satu sisi saja. BELUM TERBUKTI, tunggu s20.
- Crash 34 (render/stream/destroy) tetap per case sesudah
  klaster seed teratribusi.

Fix `test_wave15_rw.cpp` (fixture saja, semantik klaim tak berubah):
1. `knownTag()` dipisah dari `ptrClass()`; `normBytes` +
   `appendHeap` menormalisasi lane ke known buffer walau target
   tak-aligned (tag tetap buffer+offset eksak, jadi objek salah
   tetap tertangkap). Lane foreign tetap dijaga `ptrLike`
   aligned agar lane skalar/pasangan float tetap eksak.
2. Known buffer ditambah blok engine (`fx.eng`, diisi
   `seedFixture` dari `Side.eng`, 0x4000) + raster/sphere/bbox/
   verts/indices/out/fout — lane pipeline dari globals engine
   dan out-param stack kini ternormalisasi per offset, bukan
   runtuh ke kelas foreign / mentah.
Pool perkiraan: s/d 187 case (@32+@56) bila lane-nya memang ke
known buffer; bila ternyata heap-extension foreign, s20 berlabel
menamai buffer+lane untuk lapis berikut. @48/@7 tidak diklaim
terfix oleh perubahan ini.

### core15 (339: 316 pass, 22 crash, 1 fail) + platform15 batch42 (451: 303 pass, 142 crash, 6 fail)
`normValue` di kedua file identik dan punya bug asimetri
TERAMATI dari kode: cek range known-buffer memakai lane mentah
(mungkin bertag MTE) melawan base untagged, untag baru dilakukan
sesudahnya. Pointer bertag ke known buffer jatuh ke marker
foreign `0xF000…`, pointer sama untagged di sisi lain dapat
marker eksak buffer+offset — divergensi seeding per-sisi, bukan
badan. Fix kedua file: untag di pintu masuk `normValue`.
Pool tak terukur dari jsonl (fail platform tersisa —
pathfind/setpiece `@7/@15 f0/00`, `@6 20/00`, `@2 c0/00` —
adalah marker-foreign-vs-null / nilai kecil, divergensi nyata
kandidat badan/seeding path-node, BUKAN pola ini; crash
platform 142 + core 22 tetap triase per keluarga).

### lib (png batch40: 206 pass, 9 fail, 1 crash; jpg 44/12; alc lama 87 crash)
- png push_a ×9: `progressive last row first diff @64
  orig=01 rev=7c` — TERAMATI akar fixture: `progRow[256]` +
  callback memcpy 256 byte dari row libpng yang sah hanya
  `kPngW*4=64` byte (16px RGBA8, tanpa transform); @64 persis
  byte overread pertama, row-nya sendiri identik. Fix
  `test_wave15_lib.cpp`: `progRow` + `rowSnap` 256→64.
  Pool: 9 case png_process_data dkk.
- jpeg compress ×6 size 673 vs 625 + decompress ×6 maxDiff=10:
  bukan seeding yang terbukti; kandidat default badan rev
  (sampling/DCT). Tidak disentuh slice ini.
- alc crash 87 di run 19 Des sudah tersalip fix libalc
  batch37–42 (batch42 libalc 9 pass/4 fail, grup kecil);
  jangan pakai angka lama.

### anim (636: 276 pass, 281 fail, 79 crash) — tanpa edit
- `@140 f0/b4` ×273 sudah difix batch37 (known-buffer bypass)
  + label buffer batch36, belum rerun sejak 58cd5be. Rerun
  `animation_wave15` adalah bukti yang ditunggu, bukan fix baru.
- Sisa fail kecil kandidat badan rev, bukan seeding terbukti:
  ctor CCutsceneObject `@445 40/00` ×4, IKChainManager ctor
  `_v` `@96 00/03` ×2, BoneNodeManager ctor `_v` `@96 03/00`
  ×2 (cermin; enrich `_v` men-seed pool lalu ctor jalan di
  atasnya — perlu disasm ctor/List_c sebelum menyentuh source).
- Crash 79 terkonsentrasi cutscene 35 / ikmanager 14 /
  manager 13 / heap 12.

### save/audio (di luar file slice ini, catatan saja)
save batch42: 309 pass / 151 crash / 35 fail (26 di antaranya
diag_e21_o) — frontier-nya crash+diag, bukan pola norm di atas.
audio15 lama (19 Des) 117 crash sudah tersalip batch audio
berikutnya; tidak diatribusi ulang di sini.

## 2. Yang diubah slice ini

- `device-test/native/tests/test_wave15_rw.cpp` — knownTag +
  known-buffer bypass normBytes/appendHeap + eng/stack known
  buffers.
- `device-test/native/tests/test_wave15_core.cpp` +
  `test_wave15_platform.cpp` — normValue untag-first.
- `device-test/native/tests/test_wave15_lib.cpp` — progRow/
  rowSnap 64 byte.
- File ini. Tanpa adapter/klaim baru, tanpa source reversed
  (tak ada bug badan yang terbukti dari jsonl/disasm slice ini),
  tanpa file bersama, tanpa commit/push/ADB. test_wave15_anim
  tidak diubah (fix-nya menunggu rerun).

Syntax-check host (g++ -fsyntax-only -std=c++17
-I device-test/native): keempat TU bersih. NDK clang arm64
tidak tersedia di VM ini — BELUM TERBUKTI di toolchain perangkat.

## 3. Rerun yang diminta (integrator, sesudah regen cases.inc)

1. `wave15` diag s20 ×8 dulu (buffer @48/@7 + konfirmasi @32/@56
   hilang), baru subset entry per keluarga.
2. `animation_wave15` apa adanya (bukti fix batch36/37 @140).
3. `wave15png` push_a ×9; `platform15` + `core15` subset
   fail/crash (untag-first + sisa nyata).

Verified hanya naik dari pass A/B perangkat; tidak ada angka
kenaikan yang diklaim dari slice host ini.
