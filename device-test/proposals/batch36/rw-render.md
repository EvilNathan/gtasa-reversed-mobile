# Batch36 — RenderWare/render crash+fail (host saja)

HEAD 17e5cb5, verified 14.098/18.265. ADB offline, tidak ada
klaim verified baru. Bukti run:
`~/workspace/gtasa-results/2026-12-19-58cd5be/` +
`.../2026-12-19-batch34/`. Disassembly dari
`~/workspace/samptest/.../libGTASA.so` sha256 ab39a4ce…
(hash terkunci 12527bfd di docs/TARGET.md tidak diubah;
alamat ledger cocok dengan lib ini — TERAMATI).

Status awal slice: crash batch3_coremath_renderer,
batch4_coremath_cam/camdw/camera/render, w24_worldobj,
w28_lights, w22_pipe_node_ops; fail w22_vis_render_basic,
w22_vis_render_vehicle, w24_skin, w28_worldpipe; timeout
w22_vis_render_lists.

## Bug rev nyata (terbukti disassembly, sudah difix)

### 1. RenderAtomicWithAlphaCB gate byte salah — TERAMATI
`w22_vis_render_basic` vals@9 orig=1 rev=0,25098 (=64/255).
Orig 0x6FA144: `ldrb w8,[x19,#2]; tbz w8,#2` — gate
RwObject.flags+0x02 bit2. Rev membaca type+0x00, fixture
memoke type=5, jadi hanya rev yang render+set alpha.
Fix: `source/game/Renderer/VisibilityPlugins.cpp` baca
byte+2; fixture `test_wave22.cpp` poke flags+2 (WithAlphaCB
+ FadingClump), type tetap 1.

### 2. GetDotProductWithCameraVector tanda terbalik — TERAMATI
`w22_vis_render_vehicle` vals@138 orig=-10 rev=+10,
rets sizes 1581/1557 (cull ikut beda). Orig 0x6FA304:
`tst flags,0x24; fneg; fcsel eq` — eq (tidak ada bit
0x24) mempertahankan dot, bit 0x24 terpasang menegasikan.
Rev menegasikan saat `!(flags & 0x24)`, persis terbalik
(flags 0x04, vec·right=10 → orig -10, rev +10; insertDist
dist+dot ikut). Fix: `if (flags & 0x24) dot = -dot;`.

### 3. SkinGeometryRead legacy skip 12 → 4 — TERAMATI
`w24_skin` rets@31 (streamPos sesudah legacy geometry
read) orig=288 rev=312, bytes@278 orig=0x77 rev=00.
Orig 0x25DBA8 loop per bone: `w1=4; RwStreamSkip` lalu
matriks 0x40. Rev skip 12. SkinAtomicRead orig 0x25D734
skip 12 — asimetri itu quirk asli, dipertahankan.
Fix: `source/game/Renderer/RpSkin.cpp` geometry skip 4
saja; fixture gin skip4 0x77 (ain atomic tetap 12).

## Crash fixture (terbukti mekanisme, sudah difix)

### 4. w24_worldobj: init dobel → rekursi oldSync — TERAMATI mekanisme, INFERENSI titik crash persis
Objek dibuat sesudah world attach bisa sudah membawa
ekstensi dunia; fixture memanggil initCam/initAtom/
initLight lagi, sehingga oldSync/oldBeginUpdate yang
tertangkap adalah World*Sync/BeginUpdate itu sendiri.
WorldCameraSync orig 0x2C8778 memanggil ext+0x28
(oldSync) pertama; WorldAtomicSync/WorldLightSync/
BeginUpdate pola sama → rekursi sampai stack overflow
(signal 11). Bila objek belum ter-init, old callback
bawaan juga tidak dijamin aman.
Fix fixture `test_wave24.cpp`: `seedOldCallbacks` memasang
stub identitas ke sync+0x20 (dan begin+0x30/end+0x38
kamera) sebelum setiap init, termasuk cam2/atomic2/
light2. Aman di kedua keadaan.

### 5. w28_lights: frame dipoke, lFrame nol — TERAMATI
LightsDestroy → RpLightDestroy (0x2BE234) →
_rwObjectHasFrameReleaseFrame 0x275D40: frame non-null →
`ldp next,prev,[obj,#0x10]; str next,[prev];
str prev,[next,#8]`. Fixture memoke frame ke ld/le+8
tanpa mengaitkan lFrame+0x10 (nol) → store ke null.
Fix fixture `test_wave28.cpp`: `_rwObjectHasFrameSetFrame`
untuk ld/le. (amb/dir/extra fabrikasi tidak di-destroy,
poke tetap.)

### 6. w22_vis_render_lists: free-list korupsi + split — TERAMATI korupsi, BELUM TERBUKTI titik timeout
`VisEnv::buildList` hanya merangkai used list; link yang
dipakai tetap di free list. Clear() lalu menyisipkan
link0 di kepala free yang next-nya link0 sendiri
(self-loop), dan clear/insert berikutnya berjalan di
free list korup. Itu cacat fixture nyata, tetapi rantai
persis ke timeout belum terlokalisasi (payload timeout
tanpa checkpoint; RenderList sendiri terikat prev-chain
buildList yang benar, disassembly 0x6FC1A8 cocok).
Fix: buildList melepas link terpakai dari free list
(kumpulkan yang tidak terpakai, rangkai ulang, guard
512). Plus split per-entry: case gabungan 5 simbol
menjadi w22_vis_render_lists_{alpha,boat,underwater,
really,fading}, masing-masing 1 simbol yang sama persis
(total klaim tidak berubah), helper `runVisLists`.
Hang/crash satu entri tidak lagi menutupi empat lainnya.
Integrator: regen cases.inc (file bersama, tidak disentuh
di sini).

### 7. w22_pipe_node_ops: guard create/lock/fragment
Seluruh cluster pipe crash (heap/build/clone/node_ops/
cluster_data/cluster_attrs/packet) kecuali lifecycle
pass — TERAMATI dari w22pipe.jsonl. Fixture node_ops
memanggil nodeAt(pipe,0/1) tanpa cek pipe/fragment/
numNodes, jadi kegagalan create/lock/AddFragment
menjadi crash fixture tanpa firstFail. Fix: catat
retPtr(pipe), lock==pipe, indeks fragment, numNodes;
berhenti bersih bila fragment gagal. Ini lokalisasi,
bukan klaim akar: bila crash ada di badan
create/lock/AddFragment/unlock rev atau orig, rerun
berikutnya akan menunjukkannya lewat rets yang tercatat
sebelum titik itu — BELUM TERBUKTI sisi mana.

### 8. w28_worldpipe: heap checkpoint + seeding
rets@28 = createSector orig=1 rev=0 (hitung: 9 setter/
slot + createMat + 2×snap 9). Orig 0x2CDB54:
RxPipelineCreate → Lock → nodeDef sector → AddFragment
→ Unlock (hasil AddFragment tidak dicek, hanya Unlock);
rev `CreatePlatformPipeline` setara. Kegagalan rev ada
di salah satu langkah itu, semuanya butuh
_rxHeapGlobal/pipesFreeList; fixture tidak mencatat
keadaan heap per sisi. Fix fixture: catat heap non-null
+ dirty+0x28 sebelum create, dan bila heap null buat
RxHeapCreate(0x10000) kedua sisi. BELUM TERBUKTI apakah
heap akar atau nodeDef/unlock rev yang gagal; rerun
membacanya dari rets baru.

## Coremath renderer/cam/camdw/camera/render — audit, tanpa fix baru
- Crash kelimanya identik di run awal dan rerun batch34
  (signal 11, tanpa firstFail). Fix batch35 di HEAD
  (skip keep/RO di save/restore + filter reloc
  JUMP_SLOT/GLOB_DAT di findGotSlots, kedua file) belum
  pernah di-rerun — ADB offline. Jadi crash tercatat
  adalah lapis yang sudah ditangani batch35 (cluster
  B/C crash-lapis2), bukan bukti lapis berikutnya.
- Audit host batch36 (TERAMATI): (a) semua global
  keep=false di test_batch3/4_coremath.cpp berada di
  segmen RW orig dan di luar GNU_RELRO
  (0x821958–0x852000); (b) terhadap libdtrev.so build
  batch35, tidak ada global keep=false yang simbol
  rev-nya bertipe R/T (RO) dan tidak ada ukuran adapter
  melebihi ukuran simbol rev; (c) sink strcmp/strlen/
  snprintf/__cxa_guard tidak dipatch di kedua file
  (header + grep), passthrough allocator/libc ada —
  pola self-hijack cluster A tidak ada di sini.
- Global rev hilang (shared storage orig): batch3
  ConnectsToGiven + statik TU CalculateGroundHeight/
  ScanWorld; batch4 18 nama (AIMWEAPON_*, CARCAM_SET,
  PEDCAM_SET, dll). Itu jalur shared yang sudah ada,
  bukan temuan baru.
- Kesimpulan: tidak ada fix host yang jujur bisa
  ditambah sebelum rerun batch35; menebak seeding
  script renderer/cam tanpa checkpoint akan mengarang.
  Sisa blocker: rerun sesudah ADB pulih. Bila masih
  crash, split per-entry berikutnya adalah per script
  (renderer 3 script, cam/camdw/camera/render masing-
  masing scripts0/1/2) — pola sama seperti lists di
  atas, dan payload crash perlu checkpoint tahap
  (usul loader di crash-lapis2).

## Verifikasi host
Kompilasi aarch64-linux-android26-clang++ (NDK
26.2.11394342, flag build_apk.sh `-O2 -std=c++17 -fPIC
-c`, source rev + `-Isource`): test_wave22.cpp,
test_wave24.cpp, test_wave28.cpp, test_batch3_coremath.cpp,
test_batch4_coremath.cpp, VisibilityPlugins.cpp,
RpSkin.cpp — semua OK, tanpa error. Tidak ada build APK
penuh / ctest / run perangkat di slice ini (ADB offline;
file bersama cases.inc/ledger tidak disentuh).

## File diubah (slice ini saja)
- source/game/Renderer/VisibilityPlugins.cpp (2 bug rev)
- source/game/Renderer/RpSkin.cpp (1 bug rev)
- device-test/native/tests/test_wave22.cpp (flags+2,
  buildList free-list, split lists, guard pipe_node_ops)
- device-test/native/tests/test_wave24.cpp (skin skip4,
  worldobj old-callback stub)
- device-test/native/tests/test_wave28.cpp (lights
  SetFrame, worldpipe heap checkpoint/seed)
- device-test/proposals/batch36/rw-render.md (file ini)

Catatan: working tree juga berisi edit worker batch36
lain di file di luar slice ini; tidak disentuh.

## Sisa blocker
1. Rerun perangkat semua case di atas sesudah ADB pulih
   (regen cases.inc untuk split lists). Verified hanya
   naik dari A/B lulus di perangkat.
2. w22_pipe cluster + w28_worldpipe createSector: akar
   persis BELUM TERBUKTI; guard/checkpoint baru
   melokalisasi di rerun.
3. Coremath 5 case: menunggu rerun batch35; split
   per-script hanya bila masih crash.
4. w22_vis_render_lists timeout: split + free-list fix
   masuk; entri yang masih hang akan terisolasi per case.
