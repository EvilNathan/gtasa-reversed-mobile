# Batch43 slice RW-WAVE15 — triase emu-imm/gl2toes2 + wave15 + renderware

HEAD `78365c3`, verified 14.496/18.265. Host saja, tanpa ADB/run baru,
tanpa commit/push, tanpa adapter baru. Sumber pola: arsip
`~/workspace/gtasa-results/` run terakhir per grup — `emuimm`+`gl2`
2026-12-21-a61c600, `wave15`+`renderware` 2026-12-19-58cd5be.
Label: TERAMATI / INFERENSI / BELUM TERBUKTI.

## 1. Klaster akar (TERAMATI dari firstFail arsip)

### gl2 (34 simbol, 4 case prefix) — satu akar, rev bug terbukti
`gl2_light_getters/light_model/render_state/rt_clear` semua fail di
titik identik: `lighting_state rets diff@45 -1/4`. rets[45] =
`AssignedLights[12]` = `AssignedLights[ELT_POINT][4]`: orig null,
rev menunjuk light 4 — lampu `position.w=1, spotCutoff=NaN` di script
klasifikasi. Rev mengklasifikasi `cutoff < 180 ? SPOT : POINT`
sehingga NaN → POINT; orig tidak mengisi slot POINT (TERAMATI), jadi
perbandingan aslinya `cutoff >= 180 ? POINT : SPOT` dan NaN → SPOT
(INFERENSI: fungsi selalu mengisi satu slot; slot SPOT adalah satu-
satunya alternatif, firstFail hanya membuktikan bukan-POINT).

Fix rev (dua tempat pola yang sama):
- `source/game/Renderer/MiscEmuFree.cpp` `SetLightToTypeIndex`
  (0x24CEA8): `>= 180 ? 1 (POINT) : 2 (SPOT)`.
- `source/game/Renderer/EmuLighting.cpp` `LightType` (inlined di
  `emu_glLightfv`): pola sama, agar recompute tipe konsisten.

Sesudah fix, rerun gl2 bisa membuka diff berikutnya di segmen yang
sama (vals/bytes belum terbaca karena cmpOut berhenti di rets) —
BELUM TERBUKTI sampai rerun. Pool langsung: 34 simbol gl2.

### emuimm (10 case) — 9 pass, 1 fixture bug
Hanya `append_w19_f` fail: `imm snapshot #99 first diff @108:
65 vs 66`. Snapshot #99 = growth-path `emu_glVertex3f` i=1
(used=24, capacity hasil grow 36); byte 108 di ImmSnap =
`vertex.bytes[24]` = tepat `vertex[used]` — ekor malloc tak
terinisialisasi di `[used, capacity)`. `snapImm` menyalin seluruh
capacity: di jalur big-buffer ekor itu seed 0xA5 deterministik, di
jalur growth sampah malloc yang beda antar sisi. Bukan rev bug.

Fix fixture `test_wave19.cpp` `snapImm`: salin hanya `[0, used)`.
Overhang mixed-type melewati used ter-cover lagi saat append berikut
memajukan used di atasnya; capacity tetap dibandingkan di header
snapshot. Pool: 3 simbol append_w19_f (GLTypeToRQ,
emu_glColorMaterial, emu_ShutdownImm).

### wave15 (324 sisa, 492 case) — divergensi state seed, bukan entry
Run terakhir: 159 pass (152 diag + 7 PluginAttach), 290 fail,
34 crash, 1 timeout. Fail mengelompok di offset tetap per keluarga
tanpa peduli entry: `@32 a4/bc` ×169 (matfx/multitex/skin/hanim/
uvanim), `@48 04/03` ×45 (txd/hanim/handy/world), `@7 41/00` ×38
(handy/world), `@56 94/04` ×18 (world), sisanya ekor kecil.
Semua label expect adalah nama simbol polos, jadi buffer yang
divergen (aux vs mat vs world head) tidak terbaca dari jsonl —
itu sendiri cacat triase fixture.

Akar bersama yang sudah terbukti: diag `s19` fail
`diag-worldopen-ret-rev` di kedelapan keluarga — rev `WorldOpen`
return null (rantai `_rpWorldPipelineOpen` →
`CreatePlatformPipeline` → RxPipelineCreate/Lock/AddFragment/
Unlock, akar yang sama dengan w22pipe), `ensureWorldGlobals`
memfabrikasi world globals, sedangkan orig WorldOpen sukses dan
membuat platform pipeline. State seed kedua sisi karena itu beda
sebelum entry jalan (INFERENSI kuat untuk klaster offset-tetap;
buffer persisnya BELUM TERBUKTI).

Fix fixture `test_wave15_rw.cpp` (tanpa mengubah klaim/semantik):
1. Semua perbandingan buffer di `runEntry` berlabel
   `<simbol>:<buffer>` (aux/mat/atomic/geom/clump/frame/tex/dict/
   cam/light/world/sector/mat2/tex2/dict2/mat4/.../probeHead/
   heapHead/cbCount/streamPos).
2. Diag baru `rw15diag_<fam>_s20` (8 case, 0 klaim): seed kedua
   sisi, tanpa entry, bandingkan head fixture per buffer berlabel
   `diag-seed:<buffer>`. Run berikutnya menamai buffer+offset
   divergensi seed sebelum entry apa pun; sesudah itu baru
   diputuskan mask-lane vs seed simetris vs rev pipe bug.
   Memperbaiki rantai pipe rev sendiri di luar slice ini
   (w22pipe); jangan mask membabi buta sebelum s20 terbaca.

Crash wave15 (34) terkonsentrasi render/stream/destroy
(matfx render CB ×2, skin prepare/split ×6, hanim stream/destroy,
world tristrip ×7 + render/tie, txd caps/screen) — lokalisasi sisi
crash sesudah klaster seed; sebagian jujur butuh state GL/pipeline
hidup.

### renderware batch1–5 (181 sisa, 51 case) — setup tak terbaca
Run terakhir: 6 pass, 30 fail, 15 crash. 13 fail berlabel persis
`<case> setup`: `setup()` punya 5–6 tahap check (klaim resolve →
alamat ledger orig → callee asli/GOT → globals/overlap →
GOT-globals → patch GOT sink) dengan satu label yang sama, jadi
tahap gagalnya tidak terbaca. Fail lain sudah terbaca (log beda /
model hilang / model absen dilanggar per case, mis. brw2_emu log
beda @19 RenderQueueFlush, brw2_handles model hilang
emu_glDisable, brw5_checkerror mutasi-reentransi).

Fix fixture kelima file `test_batch{,2,3,4,5}_renderware.cpp`:
check setup berlabel `<case> setup#N` (N urutan tahap di file itu;
1=klaim resolve, 2=alamat ledger, terakhir=patch GOT sink).
Semantik check tidak berubah.

## 2. Yang diubah slice ini

- `source/game/Renderer/EmuLighting.cpp` — LightType NaN→SPOT.
- `source/game/Renderer/MiscEmuFree.cpp` — SetLightToTypeIndex
  NaN→SPOT.
- `device-test/native/tests/test_wave19.cpp` — snapImm salin
  `[0, used)` saja.
- `device-test/native/tests/test_wave15_rw.cpp` — label buffer
  runEntry + diag s20 seed-compare ×8 (0 klaim baru).
- `device-test/native/tests/test_batch{,2,3,4,5}_renderware.cpp`
  — label tahap setup#N.
- File ini. Tanpa adapter/klaim baru, tanpa file bersama,
  tanpa docs/TARGET.md, tanpa commit/push/ADB.

Compile-check host (g++ -fsyntax-only -std=c++17): ketujuh TU test
di atas bersih; EmuLighting.cpp + MiscEmuFree.cpp bersih dengan
`-I source` (warning offsetof lama saja). NDK clang arm64 tidak
tersedia di VM ini — BELUM TERBUKTI di toolchain perangkat.

## 3. Rerun yang diminta (integrator, sesudah regen cases.inc)

1. `emuimm` (append_w19_f) + `gl2` (4 case lighting) — fix
   langsung, pool 37 simbol.
2. `wave15` diag s20 ×8 dulu (baca buffer divergensi seed),
   baru subset entry per keluarga; jangan apply massal sebelum
   klaster seed teratribusi.
3. `renderware` apa adanya — firstFail setup#N menamai tahap
   untuk triase lapis berikut; crash 15 case tetap per case.

Verified hanya naik dari pass A/B perangkat; tidak ada angka
kenaikan yang diklaim dari slice host ini.
