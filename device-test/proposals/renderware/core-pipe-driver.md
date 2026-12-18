# Proposal A/B device-test — RenderWare core-pipe-driver (worker 10/10)

Status: **DRAFT proposal, belum ada adapter yang dijalankan di perangkat.**
Draft adapter subset murni: `core-pipe-driver.cpp` di folder ini
(lolos `g++ -fsyntax-only` di host; itu bukan bukti perangkat).
Tidak ada file bersama yang diubah, tidak ada commit/push, tidak ada
perangkat/ADB yang disentuh.

## 1. Kelompok: predikat persis dan total

Predikat yang dipakai (dihitung via python `csv` atas
`ledger/functions-arm64.csv`, 18.265 baris data):

```python
subsystem == 'RenderWare' and status != 'verified' and (
    source_file_dwarf.startswith('RWMBR/SDK/driver/')
    or (source_file_dwarf.startswith('RWMBR/SDK/src/')
        and not source_file_dwarf.startswith('RWMBR/SDK/src/texdb/')))
```

Hasil: **288 fungsi**, semuanya `status=reversed` (tidak ada status
lain di subsystem RenderWare yang belum verified: total RenderWare
belum verified = 1.713).

Catatan selisih dari brief: brief menyebut "±190 fungsi", predikat
literal di atas memberi 288. Selisihnya bukan tumpang tindih:
predikat ini **nol tumpang tindih** dengan tujuh kelompok lain yang
disebut brief — RwStuff (252), gl2toes2 (259), plugin (254),
Pipes (185), world (190), rq (162), texdb (62) — karena semua awalan
itu disjoint dari `driver/` dan `src/`-non-texdb. Yang tersisa di
luar kedelapan kelompok itu: 61 fungsi `RWMBR/SDK/tool/*` (60) +
`RWMBR/SDK/os/mbr/osintf.cpp` (1), bukan kelompok ini.
288 + 252 + 259 + 254 + 185 + 190 + 162 + 62 + 61 = 1.713. ✔
Kalau koordinator sebenarnya bermaksud ±190 (mis. hanya
pipe+plcore+sebagian driver), predikat harus dipersempit eksplisit;
proposal ini mengklasifikasi seluruh 288 agar tidak ada yang hilang.

Cek tambahan TERAMATI: **0 dari 288** mangled name muncul di
`device-test/native/cases.inc` maupun di semua
`device-test/native/tests/*.cpp` — jadi belum ada yang diklaim
adapter mana pun; fungsi publik tetangganya di TU yang sama
(mis. `_rwPalQuant*`, `RwMatrixMultiply`, stream texture/frame)
sudah diklaim `test_rw2.cpp`, yang tersisa di kelompok ini memang
sisa internal/driver-nya.

Komposisi: 219 simbol extern + **69 static TU (`_ZL…`)**.
Mengikuti aturan yang sudah tertulis di header `test_rw2.cpp`
(static tidak pernah diklaim karena `libdtrev` link dengan
`--allow-multiple-definition`, `rev_` static bisa ter-resolve ke
badan TU lain), static di proposal ini **tidak pernah kelas A**.

## 2. Kelas dan hitungan

- **A — bisa A/B langsung**: extern, jalur sukses + edge deterministik
  dengan buffer caller-owned dan/atau engine fabrikasi pola rw2
  (blok `RwGlobals` per sisi + stub perekam), tanpa GL/EGL/RQ-flush/
  file nyata. Layak masuk daftar mangled `DT_TEST` dan, bila lolos
  di perangkat, naik `verified`.
- **P — parsial**: hanya subset jalur yang aman (guard/error/degenerate/
  dispatch-stub/jalur CPU dari fungsi yang jalur GL-nya tidak
  teramati), **atau** static `_ZL` yang hanya bisa dilatih tidak
  langsung lewat pemanggil publiknya. Adapter tetap berguna sebagai
  bukti perilaku, tapi **jangan diklaim `verified`** kecuali
  koordinator eksplisit menerima cakupan parsial itu (preseden rw2
  memang mengklaim beberapa dispatch-stub; keputusan itu di
  koordinator, bukan di proposal ini).
- **X — tidak bisa isolated**: butuh konteks GL/EGL/render-target/
  antrean RQ nyata, lifecycle device utuh, atau ada deviasi
  disengaja yang membuat A/B pasti beda. Tetap `reversed` dengan
  alasan tercatat.

| Area | Total | A | P | X |
|---|---:|---:|---:|---:|
| `driver/common` (cpuext/datblkcb/palquant) | 16 | 10 | 6 | 0 |
| `driver/mbr` (GL driver) | 90 | 40 | 41 | 9 |
| `src/` non-texdb di luar pipe/plcore | 44 | 5 | 35 | 4 |
| `src/pipe/p2` (+`mbr`) | 99 | 68 | 30 | 1 |
| `src/plcore` | 39 | 11 | 28 | 0 |
| **Total** | **288** | **134** | **140** | **14** |

P terbagi: 68 static indirect-only + 72 extern subset-jalur.
X = 14: `SetupScreenSpaceProjection`, `_rwOpenGLCameraBeginUpdate/
EndUpdate/Clear`, `_rwOpenGLSetInitialRenderState`,
`_rwOpenGLApplyRwMatrix`, `_rwOpenGLRasterShowRaster`,
2× `wrapped_glCompressedTexImage2D`, `_rwCameraValRender`,
`RwEngineOpen/Close/Init`, `openGLSubmitNoLightNode` (satu-satunya
static kelas X). Rincian per fungsi: Lampiran.

## 3. Pola adapter yang diasumsikan (dari test_rwcore/test_rw2)

1. `dt::Ctx::pair(mangled)` per fungsi; input edge+random dibuat
   sekali, di-replay identik ke orig dan rev; float lewat
   `expectMem/expectF32` (toleransi tabel sqrt/acos orig).
2. Engine fabrikasi rw2: blok `RwGlobals` 0x1000 per sisi,
   `RwEngineInstance` diarahkan ke blok itu, tabel memory/string/file
   ke libc, `stdFunc[29]`/`fpSystem`/render-state/Im2D ke stub
   perekam, modul dibuka per sisi di offset tetap. Kelompok ini
   butuh tambahan offset modul: pipe-globals (`rwPipeGlobals` 0x98,
   `defaultRenderState` +0x08), im3d pool, dan — di luar blok —
   global plain per sisi (lihat §5).
3. Normalisasi: pointer → null/non-null, offset ke objek pemilik
   (arena/superBlock/paket), identitas function-pointer → indeks
   slot yang dikenal per sisi (resolve mangled yang sama di sisi
   itu), urutan callback, refcount. Pointer mentah tidak pernah
   dibandingkan antar-sisi.
4. Setiap case jalan di child fork (framework), jadi mutasi global
   satu case tidak bocor ke case lain; **di dalam** satu case,
   urutan panggilan orig vs rev harus simetris persis karena banyak
   fungsi di sini membaca global yang ditulis panggilan sebelumnya.
5. Sentinel pad: pola rwcore — pad matrix diisi float besar
   (0x40490FDB dst), bukan pola kecil yang lolos toleransi
   near-float; bandingkan field terdefinisi saja bila orig
   membiarkan pad tak terinisialisasi.

## 4. Rencana case per subkelompok

### 4.1 Sudah didraft (`core-pipe-driver.cpp`, 7 case, 41 fungsi A)

`cpu_ext` (5), `empty_stubs` (13: badan kosong/konstan termasuk
`_rxNotAFunction17`), `mip_math` (6), `pixel_format` (3, termasuk
`GetRQFormatForRaster` atas raster fabrikasi 0x48, cFormat +0x2E),
`resort_sort` (2), `resmem_heap` (7, arena caller-owned, banding
offset+stats), `datablock_mgr` (5, `dgGGlobals.memFuncs`
difabrikasi per sisi, callback perekam, FIFO vs non-FIFO).
Jebakan yang sudah dijaga di draft: `DetermineMaxMipLevel` dimensi
negatif = loop tak berujung di kedua sisi (jangan diuji);
`DescribeMipLevel` level dimask &31; `GetStencilBufferDepth` hanya
menulis 1 byte; blok datablock ukuran 0 tetap makan 8 byte.

### 4.2 RxPipeline core (p2core/p2define/p2dep/p2altmdl, 57 A)

Ini daging terbesar kelas A: seluruh mesin definisi pipeline itu
CPU murni. Adapter butuh fabrikasi `RxNodeDefinition` palsu
(nama, `nodeBody` perekam yang mengembalikan true/false sesuai
skrip, `io` dengan cluster definition fabrikasi) lalu urutan:
`RxPipelineCreate` → `RxPipelineLock` →
`RxLockedPipeAddFragment/AddPath` → `RxLockedPipeUnlock`
(yang menjalankan `_rxChaseDependencies` + topSort + stalac) →
`RxPipelineClone/FindNodeByName/ByIndex` → execute dengan node
perekam (P, lihat di bawah) → destroy. Yang dibandingkan:
`numNodes`, urutan node (nama), `outputs[]`, slot cluster
(`slotClusterRefs` dinormalisasi ke indeks cluster definition),
`inputRequirements`, kode error `_rwerror` untuk jalur gagal
(cluster tak ditemukan, node tak ada, lock ganda).
Quirk TERAMATI yang wajib jadi input edge: `FindNodeByName`
menyimpan countdown bukan indeks; `RxPipelineExecute` selalu
menjalankan `nodes[0]` (entryPoint diabaikan) — itu sebabnya
execute kelas P (node GL nyata tidak, node perekam membuktikan
dispatch + packet lifecycle saja); `_rxPacketDestroy` dengan
`numClusters==0` runaway (jangan diuji); `StalacTite/MiteAlloc`
bergantung pointer stalac global yang diset Unlock (P, hanya
lewat urutan lock/unlock utuh); `_rxPipelineOpen/Close` state
instanced global + `allPipelines` tidak self-linked (P, urutan
open→open→close→close simetris, dan harus memulihkan state agar
case pipe lain tidak keracunan — fork per case menolong, tapi
orig/rev di child yang sama berbagi urutan).
Cluster (`RxClusterSetData/InitializeData/ResizeData/LockWrite/
DestroyData`, atribut/stride) bisa case sendiri di atas
`RxHeap` fabrikasi: flag bit0/bit1 (external) tidak pernah
dibersihkan SetData (quirk), LockWrite menyalin data eksternal.
`p2heap` (6 A): heap caller-owned; alokasi scan dari entri
terakhir, split hanya bila sisa >0xFF, `RxHeapRealloc`
mengabaikan `allowCopy`; jalur tumbuh memanggil sprintf engine
(fabrikasi stringFuncs rw2 sudah menyediakan). Bandingkan offset
blok dari superblock + isi + `entriesUsed`.

### 4.3 Driver GL (driver/mbr, 40 A / 41 P / 9 X)

Yang A umumnya bukan jalur gambar: konstanta, tabel format,
konversi piksel CPU (`baconvgl` RGB↔pixel, `d3d8tex`,
`xboxtex` decode, `bautilgl` mip), getter cache render-state,
`_rwOpenGLSetStandards` (banding pola slot: 27 entri, slot 0 dan
22 tetap NullStandard; identitas fn dinormalisasi per sisi),
`_rwOpenGLIm2DOpen/SetSubmitFuncs` (PrimLookup + slot device,
tanpa GL), native-texture size/type-global.
Yang P: semua yang menyentuh antrean RQ/emu (`barstate`
SetRenderState & kawan-kawan, `basprigl` render/clear,
`baintogl` raster create/lock/unlock/destroy, `bawines2`
`_rwOpenGLSystem` subset request murni 5/7/8/9/10/15/18/19/22 +
request tak dikenal → 0). Untuk P ini adapter yang jujur adalah:
jalankan subset CPU/cache-nya, catat bahwa efek antrean tidak
teramati — **jangan** menginisialisasi RenderQueue sungguhan dari
adapter kelompok ini (itu wilayah kelompok rq; antrean yang
setengah terinisialisasi adalah sumber crash/flake, dan flush-nya
butuh konteks GL). `RwRasterSetKeepCPU` P karena efeknya hanya
teramati lewat RasterCreate. `_rwOpenGLInvalidateRStateCachedTexture`
P karena `texRaster` null sebelum SetInitialRenderState (X) —
memanggilnya duluan crash di kedua sisi, bukan bukti.
Native texture read/write (bantexgl/d3d8/d3d9/xbox/texcreate) P:
decode stream CPU bisa dibandingkan byte-per-byte di atas stream
memori rw2, tapi raster-create/upload lewat dispatch stub;
`NativeTextureWrite` men-serialisasi nilai pointer
`allPixelData` + kata `unused[4]` tak terinisialisasi — wajib
di-mask sebelum banding byte (pola maskMaterialUnusedNested rw2).

### 4.4 plcore (39: 11 A / 28 P)

A: `resmem` (sudah didraft) + `babinmtx` stream matrix (4) di
atas stream memori rw2 — perhatikan Write meng-ortho-normalize
salinan hanya bila kedua bit flag bawah set, `GetSize` selalu
0x40 (quirk), ChunkInfoRead skip underflow untuk chunk pendek
(jangan beri chunk lebih pendek dari 0x34 kecuali siap crash
simetris — lebih baik tidak).
P: 28 sisanya hampir semua static indirect (`rwstring` 5 lewat
slot stringFuncs sesudah `_rwStringOpen` — adapter bisa memanggil
slot kedua sisi langsung dan membandingkan perilaku penuh, tapi
tetap tidak diklaim; `bavector` 4 lewat `RwV3dTransform*` dengan
multFn default — pastikan rw2 math case memang tidak mengganti
multFn sebelum mengklaim cakupan tidak langsung ini;
`bamatrix` 2, `bamemory` 2, `batkreg` 4 serupa) dan shim file
ES2 (11): butuh file temp nyata di external-files-dir app
(bukan cache game), handle OS_File buram dari `rwES2fopen`,
dan `lastError` global membuat `feof` bergantung urutan panggilan
sebelumnya — urutan harus identik dan file per sisi terpisah
(orig dan rev membuka path yang sama bergantian akan saling
mengganggu posisi; pakai dua path atau buka-tutup per sisi).

### 4.5 src/ lain + im3d (44 + 22)

A hanya 5+7: dispatch image↔raster (`baimras` 3, pola stub rw2),
resample CPU (2), get/set pipeline im3d + pool (5, sesudah
`_rwIm3DOpen`), definisi node OpenGL (2, banding nama +
identitas method), stub pipe (2).
P dominan karena static (frame/texture/image/async/camera-default)
dan lifecycle: `RwEngineStart/Stop/Term` hanya jalur guard +
fpSystem stub; `Open/Close/Init` X (membuka/menutup semua modul
+ device, destruktif terhadap engine fabrikasi case lain dan
rw2 sudah mengecualikannya eksplisit). `_rwCameraValOpen/Close`
P, `Render` X: LogoData 32 KiB sengaja nol di rev (aset tidak
direproduksi, AGENTS.md) sehingga piksel pasti beda — A/B di sini
akan "gagal" karena deviasi yang diketahui, bukan bug; jangan
dijalankan sampai koordinator memutuskan sumber asetnya.
Im3D transform/render P: pool dan error path (prim-type 6 ditolak
render tapi diterima get/set, numVertices 0x10000 terpotong jadi
0) bisa diuji dengan pipeline perekam terpasang sebagai
transform/render pipeline; execute node GL aslinya tidak.
`im3dpipe` create/destroy platform pipeline P: bangun pipeline
nyata berisi node GL tapi jangan execute; bandingkan struktur
ternormalisasi + slot pointList yang tidak pernah ditulis (quirk).

## 5. State global yang harus dikelola adapter

| Global | Pemilik | Risiko / penanganan |
|---|---|---|
| `RwEngineInstance` → blok fabrikasi | rw2 pattern | semua modul pipe/plcore membaca offset modul dari sini; offset pipe-globals & im3d harus ditambah ke peta `ModOff` rw2 tanpa tabrakan |
| `dgGGlobals` (curCamera +0x00, memFuncs +0x08), `RasterExtOffset`, `keepingCPU` | baintogl | plain symbol per sisi; set memFuncs fabrikasi sebelum datablock/render-state-close, pulihkan sesudah; RasterExtOffset menentukan letak `_rwGlRasterExt` di raster fabrikasi — raster uji harus dialokasikan sebesar 0x48+ext dan offset diset sama di kedua sisi |
| `RenderState` cache (static TU barstate) | barstate | tak bisa di-poke dari adapter; hanya lewat mutator publik → getter A hanya untuk nilai awal + mutator cache murni |
| `GlobalDevice`, `PrimLookup` | baim2dgl | render sebelum Im2DOpen memakai mode GL 0 (quirk); urutan open harus eksplisit |
| `CurrRasterTarget` | basprigl | deref tanpa cek di mana-mana; set lewat `_rwOpenGLSetRasterContext` sebelum case sprite, jangan biarkan null |
| `es2TextureType/UncompressedRead/ClearAfterSwap` (.data) | bantexgl | nilai awal sama di kedua sisi, tapi `_rwSetES2TextureType` mengabaikan argumen (quirk); urutan set/get simetris |
| stalac tite/mite + `gMemoryLimits` | p2define | diset selama Unlock; jangan panggil StalacAlloc di luar urutan lock/unlock |
| `allPipelines`, instanced flag, global heap | p2core | open/close tidak idempoten; satu case = satu urutan simetris penuh |
| `openGLImmPool`, `openGLPrimConvTbl` | nodeOpenGLSubmitNoLight | submit membaca pool dari imm-instance terakhir, bukan params-nya; alasan lain execute GL tidak diuji |
| `lastError` | es2bafsys | `feof` membaca ini, bukan stream; urutan panggilan menentukan hasil |
| `engineInstancesOpened`, `staticGlobals` | badevice | alasan lifecycle engine kelas X/P-guard saja |
| `LogoRaster` | bacamval | sekali bangun; deviasi LogoData (lihat §4.5) |

## 6. Risiko dan jebakan

1. **Klaim static**: 69 `_ZL` — mengklaimnya di `DT_TEST` bisa
   menaikkan fungsi yang salah ke `verified` (badan TU lain).
   Mitigasi: lampiran menandai semua static; integrator memeriksa
   tidak ada `_ZL` di daftar klaim.
2. **Normalisasi pointer superBlock**: pipeline locked menyimpan
   array node/output/topSort dalam satu blok; membandingkan byte
   mentah pasti beda alamat. Bandingkan field semantik
   ternormalisasi, atau relokasi pointer di salinan sebelum
   banding (pola fixMorphPointers rw2).
3. **Crash simetris bukan bukti**: beberapa quirk memang crash
   (packet 0 cluster, DetermineMaxMipLevel negatif, Invalidate
   sebelum init, parent chain raster null). Fork framework
   mencatat crash per case, tapi case yang crash di kedua sisi
   tidak membuktikan apa-apa — hindari input itu, catat sebagai
   batas cakupan.
4. **Antrean RQ setengah hidup**: memanggil SetRenderState/
   sprite/camera-clear tanpa RenderQueue terinisialisasi bisa
   menulis ring buffer global kelompok rq. Subset P harus dipilih
   yang terbukti tidak enqueue (dari source: shade/alpha-test
   return 1 tanpa kerja, beberapa state return 0, fog colour
   hanya disimpan) — verifikasi per state di `RwRenderState.cpp`
   sebelum menulis adapter, jangan menebak dari nama.
5. **Urutan global**: .data awal sama, tapi case yang sama
   menjalankan orig lalu rev di child yang sama; global per sisi
   terpisah (lib berbeda) jadi aman selama urutan panggilan per
   sisi identik. Yang berbahaya hanya global bersama adapter
   (log callback, file temp) — reset di antara sisi.
6. **Float**: resample/matrix-stream/konversi memakai float;
   pakai toleransi framework, sentinel pad besar (§3.5).
7. **Hash target**: beberapa header source mencatat salinan
   samptest di disk ber-hash `ab39a4ce…` vs target terkunci
   `12527bfd…` dengan badan fungsi di alamat ledger yang sama.
   A/B di perangkat membandingkan terhadap lib yang dibundel ke
   APK test; integrator memastikan lib itu yang terkunci sebelum
   menafsirkan kegagalan sebagai bug rev.

## 7. Urutan implementasi yang disarankan

1. Draft yang sudah ada (41 A, tanpa engine) — validasi jalur
   registrasi case + hasil perangkat pertama.
2. `babinmtx` stream + `p2heap` + cluster (engine fabrikasi rw2
   apa adanya).
3. Pipeline define/core/dep dengan node fabrikasi (57 A) — nilai
   terbesar, risiko normalisasi tertinggi; pecah jadi case
   lock/unlock, clone/find, cluster, execute-perekam (P).
4. Driver CPU/cache (format, standar, im2d-open, render-state
   cache, native size/type) + subset P yang terbukti tidak enqueue.
5. Shim file ES2 + native-texture stream (P) dengan file temp
   per sisi dan masking byte tak terinisialisasi.
6. Static indirect: perkuat case rw2 yang sudah ada (varian
   callback default kamera, slot stringFuncs) sebagai bukti
   perilaku, tanpa klaim baru.

## Lampiran — klasifikasi 288 fungsi

Kelas A/P/X per §2. "Case usulan" adalah nama case yang
direncanakan (belum tentu sudah ditulis; yang sudah didraft
ditandai di §4.1). Static `_ZL` selalu P/X dan casenya
"(indirect …)" atau subset-jalur.

| Alamat | Fungsi (demangled) | DWARF | Kelas | Case usulan | Alasan |
|---|---|---|---|---|---|
| 0x239F98 | `_rwCPUGetCPUName(char*)` | driver/common/cpuext.cpp | A | corepipe_pure/cpu_ext | konstanta murni, tanpa state |
| 0x239FA0 | `_rwCPUHaveMMX()` | driver/common/cpuext.cpp | A | corepipe_pure/cpu_ext | konstanta murni, tanpa state |
| 0x239FA8 | `_rwCPUHaveSSE()` | driver/common/cpuext.cpp | A | corepipe_pure/cpu_ext | konstanta murni, tanpa state |
| 0x239FB0 | `_rwCPUHaveSSE2()` | driver/common/cpuext.cpp | A | corepipe_pure/cpu_ext | konstanta murni, tanpa state |
| 0x239FB8 | `_rwCPUHave3DNow()` | driver/common/cpuext.cpp | A | corepipe_pure/cpu_ext | konstanta murni, tanpa state |
| 0x239FC0 | `_rwDataBlockMgrCreate()` | driver/common/datblkcb.cpp | A | corepipe_mem/datablock | arena caller + dgGGlobals.memFuncs fabrikasi + callback perekam |
| 0x23A028 | `_rwDataBlockMgrDestroy(RwDataBlockMgr*)` | driver/common/datblkcb.cpp | A | corepipe_mem/datablock | arena caller + dgGGlobals.memFuncs fabrikasi + callback perekam |
| 0x23A0A8 | `_rwDataBlockMgrCreateBlock(RwDataBlockMgr*, unsigned int, void (*)(void*))` | driver/common/datblkcb.cpp | A | corepipe_mem/datablock | arena caller + dgGGlobals.memFuncs fabrikasi + callback perekam |
| 0x23A1F4 | `_rwDataBlockMgrRecallBlocks(RwDataBlockMgr*, RwRecallDirection)` | driver/common/datblkcb.cpp | A | corepipe_mem/datablock | arena caller + dgGGlobals.memFuncs fabrikasi + callback perekam |
| 0x23A278 | `_rwDataBlockMgrEmptyBlocks(RwDataBlockMgr*)` | driver/common/datblkcb.cpp | A | corepipe_mem/datablock | arena caller + dgGGlobals.memFuncs fabrikasi + callback perekam |
| 0x23C58C | `CountLeafs(OctNode*, int)` | driver/common/palquant.cpp | P | (indirect rw2 palquant) | static _ZL: hanya via _rwPalQuant* publik, tak bisa diklaim |
| 0x23C700 | `ExtractNodes(OctNode*, RwRGBA*, int, int)` | driver/common/palquant.cpp | P | (indirect rw2 palquant) | static _ZL: hanya via _rwPalQuant* publik, tak bisa diklaim |
| 0x23CE14 | `DeleteOctTree(rwPalQuant*, OctNode*, int)` | driver/common/palquant.cpp | P | (indirect rw2 palquant) | static _ZL: hanya via _rwPalQuant* publik, tak bisa diklaim |
| 0x23CF70 | `nMaximize(OctNode*, box*, int, int*, LeafNode*)` | driver/common/palquant.cpp | P | (indirect rw2 palquant) | static _ZL: hanya via _rwPalQuant* publik, tak bisa diklaim |
| 0x23D39C | `assignindex(OctNode*, RwRGBA*, int, box*, int)` | driver/common/palquant.cpp | P | (indirect rw2 palquant) | static _ZL: hanya via _rwPalQuant* publik, tak bisa diklaim |
| 0x23D53C | `addvolume(OctNode*, RwRGBA*, int, box*, LeafNode*)` | driver/common/palquant.cpp | P | (indirect rw2 palquant) | static _ZL: hanya via _rwPalQuant* publik, tak bisa diklaim |
| 0x23D72C | `_rwOpenGLImageSetRaster(void*, void*, int)` | driver/mbr/baconvgl.cpp | P | corepipe_conv/image_raster_lock | konversi CPU bisa, lock/unlock palette dispatch stub |
| 0x23E0AC | `_rwOpenGLRasterSetImage(void*, void*, int)` | driver/mbr/baconvgl.cpp | P | corepipe_conv/image_raster_lock | konversi CPU bisa, lock mode-5 dispatch stub |
| 0x23E684 | `_rwOpenGLRGBToPixel(void*, void*, int)` | driver/mbr/baconvgl.cpp | A | corepipe_conv/pixel_format | konversi piksel/format CPU murni |
| 0x23E708 | `_rwOpenGLPixelToRGB(void*, void*, int)` | driver/mbr/baconvgl.cpp | A | corepipe_conv/pixel_format | konversi piksel/format CPU murni |
| 0x23E7A0 | `_rwOpenGLImageFindRasterFormat(void*, void*, int)` | driver/mbr/baconvgl.cpp | A | corepipe_conv/pixel_format | konversi piksel/format CPU murni |
| 0x23E9A0 | `_rwOpenGLIm2DSetSubmitFuncs()` | driver/mbr/baim2dgl.cpp | A | corepipe_gl/im2d_open | isi 2 slot GlobalDevice; normalisasi identitas fn |
| 0x23E9C0 | `OpenGLIm2DRenderPrimitive(RwPrimitiveType, RwOpenGLVertex*, int)` | driver/mbr/baim2dgl.cpp | P | corepipe_gl/im2d_open | slot device/GlobalDevice; jalur render = emu GL |
| 0x23EA8C | `OpenGLIm2DRenderIndexedPrimitive(RwPrimitiveType, RwOpenGLVertex*, int, unsigned short*, int)` | driver/mbr/baim2dgl.cpp | P | corepipe_gl/im2d_open | slot device/GlobalDevice; jalur render = emu GL |
| 0x23EB78 | `_rwOpenGLIm2DSetVertexFuncs(int, int, int)` | driver/mbr/baim2dgl.cpp | A | corepipe_pure/empty_stubs | badan kosong |
| 0x23EB7C | `_rwOpenGLIm2DOpen(RwDevice*)` | driver/mbr/baim2dgl.cpp | A | corepipe_gl/im2d_open | PrimLookup + slot device, tanpa GL |
| 0x23EBD4 | `OpenGLIm2DRenderLine(RwOpenGLVertex*, int, int, int)` | driver/mbr/baim2dgl.cpp | P | corepipe_gl/im2d_open | slot device/GlobalDevice; jalur render = emu GL |
| 0x23EC24 | `OpenGLIm2DRenderTriangle(RwOpenGLVertex*, int, int, int, int)` | driver/mbr/baim2dgl.cpp | P | corepipe_gl/im2d_open | slot device/GlobalDevice; jalur render = emu GL |
| 0x23EC78 | `_rwOpenGLIm2DClose()` | driver/mbr/baim2dgl.cpp | A | corepipe_pure/empty_stubs | badan kosong |
| 0x23EC7C | `SetupScreenSpaceProjection()` | driver/mbr/baim2dgl.cpp | X | - | emu matrix/proyeksi + dgGGlobals.curCamera nyata |
| 0x23ED58 | `GetRQFormatForRaster(RwRaster*)` | driver/mbr/baintogl.cpp | A | corepipe_pure/raster_format | tabel format dari cFormat murni |
| 0x23ED8C | `_rwDeviceGetHandle()` | driver/mbr/baintogl.cpp | A | corepipe_gl/device_handle | &device statik; banding non-null + isi awal |
| 0x23ED98 | `_rwOpenGLCameraBeginUpdate(void*, void*, int)` | driver/mbr/baintogl.cpp | X | - | RQTexture/render-target/GL nyata |
| 0x23F008 | `_rwOpenGLCameraEndUpdate(void*, void*, int)` | driver/mbr/baintogl.cpp | X | - | RQTexture/render-target/GL nyata |
| 0x23F03C | `_rwOpenGLCameraClear(void*, void*, int)` | driver/mbr/baintogl.cpp | X | - | RQTexture/render-target/GL nyata |
| 0x23F3A0 | `_rwOpenGLRasterLock(void*, void*, int)` | driver/mbr/baintogl.cpp | P | corepipe_gl/raster_lock_cpu | jalur CPU/cpPixels bisa; jalur rt/RQ tidak |
| 0x23F6C8 | `_rwOpenGLRasterUnlock(void*, void*, int)` | driver/mbr/baintogl.cpp | P | corepipe_gl/raster_lock_cpu | tanpa-tex bisa; upload mip RQ tidak |
| 0x23FB90 | `_rwOpenGLRasterLockPalette(void*, void*, int)` | driver/mbr/baintogl.cpp | A | corepipe_pure/empty_stubs | return 0 konstan |
| 0x23FB98 | `_rwOpenGLRasterUnlockPalette(void*, void*, int)` | driver/mbr/baintogl.cpp | A | corepipe_pure/empty_stubs | return 1 konstan |
| 0x23FBA0 | `_rwOpenGLRasterGetMipLevels(void*, void*, int)` | driver/mbr/baintogl.cpp | A | corepipe_pure/mip_math | DetermineMaxMipLevel atas w/h raster fabrikasi |
| 0x23FBD4 | `_rwOpenGLGetRasterFormat(void*, void*, int)` | driver/mbr/baintogl.cpp | A | corepipe_pure/raster_format | validasi type/format/depth CPU murni |
| 0x23FD00 | `_rwOpenGLNextPowerOf2(unsigned int)` | driver/mbr/baintogl.cpp | A | corepipe_pure/mip_math | bit-math murni |
| 0x23FD20 | `RwRasterSetKeepCPU(bool)` | driver/mbr/baintogl.cpp | P | corepipe_gl/keep_cpu | tulis bool global; efek tak teramati langsung (cek via RasterCreate parsial) |
| 0x23FD34 | `_rwOpenGLRasterCreate(void*, void*, int)` | driver/mbr/baintogl.cpp | P | corepipe_gl/raster_create_destroy | format/field bisa; alokasi RQTexture/rt tidak |
| 0x23FEB4 | `_rwOpenGLRasterDestroy(void*, void*, int)` | driver/mbr/baintogl.cpp | P | corepipe_gl/raster_create_destroy | bebas CPU bisa; hapus RQTexture/rt tidak |
| 0x23FF80 | `_rwOpenGLTextureSetRaster(void*, void*, int)` | driver/mbr/baintogl.cpp | A | corepipe_pure/empty_stubs | *out=in, return 1 |
| 0x23FF90 | `_rwOpenGLRasterSubRaster(void*, void*, int)` | driver/mbr/baintogl.cpp | P | corepipe_gl/subraster | salin field CPU bisa; cType-0 lock/unlock dispatch |
| 0x23FFF4 | `_rwOpenGLOpen()` | driver/mbr/baintogl.cpp | A | corepipe_pure/empty_stubs | return 1 konstan |
| 0x23FFFC | `_rwOpenGLClose()` | driver/mbr/baintogl.cpp | A | corepipe_pure/empty_stubs | badan kosong |
| 0x240000 | `_rwOpenGLNativeTextureGetSize(void*, void*, int)` | driver/mbr/bantexgl.cpp | A | corepipe_tex/native_size | hitung ukuran mip CPU (GetNumLevels dispatch stub) |
| 0x240094 | `_rwSetES2TextureType(RwPlatformID)` | driver/mbr/bantexgl.cpp | A | corepipe_tex/es2_type_globals | global .data; argumen diabaikan (quirk) |
| 0x2400C4 | `_rwGetES2TextureType()` | driver/mbr/bantexgl.cpp | A | corepipe_tex/es2_type_globals | baca global .data |
| 0x2400D4 | `_rwOpenGLNativeTextureWrite(void*, void*, int)` | driver/mbr/bantexgl.cpp | P | corepipe_tex/native_rw | stream CPU bisa, upload/raster-create dispatch stub |
| 0x24022C | `_rwOpenGLNativeTextureRead(void*, void*, int)` | driver/mbr/bantexgl.cpp | P | corepipe_tex/native_rw | stream CPU bisa, upload/raster-create dispatch stub |
| 0x2403B4 | `rwIsDepthWriteOn()` | driver/mbr/barstate.cpp | A | corepipe_gl/render_state_cache | baca cache RenderState global |
| 0x2403CC | `rwIsAlphaBlendOn()` | driver/mbr/barstate.cpp | A | corepipe_gl/render_state_cache | baca cache RenderState global |
| 0x2403E4 | `_rwOpenGLRenderStateClose()` | driver/mbr/barstate.cpp | P | corepipe_gl/render_state_cache | bebas texRaster via dgGGlobals.memFuncs fabrikasi |
| 0x240484 | `_rwOpenGLInvalidateRStateCachedTexture()` | driver/mbr/barstate.cpp | P | corepipe_gl/render_state_cache | nol-kan slot cache (butuh texRaster teralokasi dulu) |
| 0x24049C | `_rwOpenGLSetActiveTextureUnit(unsigned char)` | driver/mbr/barstate.cpp | A | corepipe_gl/render_state_cache | argumen diabaikan, unit=0 (quirk) |
| 0x2404B0 | `_rwOpenGLGetActiveTextureUnit()` | driver/mbr/barstate.cpp | A | corepipe_gl/render_state_cache | baca cache |
| 0x2404C0 | `_rwGLHandleBlend(RwRaster*)` | driver/mbr/barstate.cpp | P | corepipe_gl/render_state | cache state CPU bisa, antrean RQ/emu tak teramati isolated |
| 0x2405B8 | `_rwOpenGLSetRenderStateNoExtras(RwRenderState, void*)` | driver/mbr/barstate.cpp | P | corepipe_gl/render_state | cache state CPU bisa, antrean RQ/emu tak teramati isolated |
| 0x2406E8 | `ResetBlend()` | driver/mbr/barstate.cpp | P | corepipe_gl/render_state_cache | reset 2 field cache, tanpa antrean |
| 0x2406FC | `_rwOpenGLSetRenderState(RwRenderState, void*)` | driver/mbr/barstate.cpp | P | corepipe_gl/render_state | cache state CPU bisa, antrean RQ/emu tak teramati isolated |
| 0x240E68 | `_rwOpenGLGetRenderState(RwRenderState, void*)` | driver/mbr/barstate.cpp | P | corepipe_gl/render_state_cache | baca cache per state |
| 0x240F98 | `_rwOpenGLSetInitialRenderState()` | driver/mbr/barstate.cpp | X | - | antre puluhan state RQ/emu; hasil akhir tak teramati isolated |
| 0x241658 | `RwOpenGLSetStencilClear(unsigned int)` | driver/mbr/barstate.cpp | P | corepipe_gl/render_state_cache | cache bisa; emu_glClearStencil tak teramati |
| 0x241678 | `RwOpenGLGetStencilClear()` | driver/mbr/barstate.cpp | A | corepipe_gl/render_state_cache | baca cache |
| 0x241688 | `HandleTextureEnhancements(RwRaster*)` | driver/mbr/barstate.cpp | P | corepipe_gl/render_state | cache state CPU bisa, antrean RQ/emu tak teramati isolated |
| 0x24191C | `HandleForceZOff(unsigned short)` | driver/mbr/barstate.cpp | P | corepipe_gl/render_state | cache state CPU bisa, antrean RQ/emu tak teramati isolated |
| 0x241AE0 | `HandleDecalZ(unsigned short)` | driver/mbr/barstate.cpp | P | corepipe_gl/render_state | cache state CPU bisa, antrean RQ/emu tak teramati isolated |
| 0x241DF8 | `_rwOpenGLRasterRenderScaled(void*, void*, int)` | driver/mbr/basprigl.cpp | P | corepipe_gl/sprite_cpu | wrapper CPU-copy bisa; quad RQ tidak |
| 0x241E10 | `OpenGLRasterRenderFunc(RwRaster*, RwRect*, int, int)` | driver/mbr/basprigl.cpp | P | corepipe_gl/sprite_cpu | jalur salin CPU bisa, jalur quad RQ/GL tidak |
| 0x2423C4 | `_rwOpenGLRasterRender(void*, void*, int)` | driver/mbr/basprigl.cpp | P | corepipe_gl/sprite_cpu | wrapper CPU-copy bisa; quad RQ tidak |
| 0x2423DC | `_rwOpenGLRasterRenderFast(void*, void*, int)` | driver/mbr/basprigl.cpp | P | corepipe_gl/sprite_cpu | wrapper CPU-copy bisa; quad RQ tidak |
| 0x2423E8 | `_rwOpenGLRasterClearRect(void*, void*, int)` | driver/mbr/basprigl.cpp | P | corepipe_gl/sprite_cpu | jalur salin CPU bisa, jalur quad RQ/GL tidak |
| 0x242A5C | `_rwOpenGLRasterClear(void*, void*, int)` | driver/mbr/basprigl.cpp | P | corepipe_gl/sprite_cpu | jalur salin CPU bisa, jalur quad RQ/GL tidak |
| 0x242A90 | `_rwOpenGLSetRasterContext(void*, void*, int)` | driver/mbr/basprigl.cpp | A | corepipe_gl/sprite_context | tulis CurrRasterTarget global |
| 0x242AA0 | `OpenGLLockAndCopyRasters(RwRaster*, RwRect*, int, int)` | driver/mbr/basprigl.cpp | P | corepipe_gl/sprite_cpu | jalur salin CPU bisa, jalur quad RQ/GL tidak |
| 0x242CCC | `_rwOpenGLSetStandards(int (**)(void*, void*, int), int)` | driver/mbr/bastdogl.cpp | A | corepipe_gl/standards_table | isi tabel fn; normalisasi identitas slot per sisi |
| 0x242D74 | `OpenGLNullStandard(void*, void*, int)` | driver/mbr/bastdogl.cpp | P | corepipe_gl/standards_table | isi tabel fn; normalisasi identitas slot per sisi; static _ZL tak bisa diklaim |
| 0x242D7C | `_rwOpenGLGetMaxSupportedTextureSize()` | driver/mbr/bautilgl.cpp | A | corepipe_pure/mip_math | matematika mip/konstanta murni |
| 0x242D98 | `_rwOpenGLGetMaxSupportedHardwareLights()` | driver/mbr/bautilgl.cpp | A | corepipe_pure/mip_math | matematika mip/konstanta murni |
| 0x242DB4 | `_rwOpenGLApplyRwMatrix(RwMatrixTag*)` | driver/mbr/bautilgl.cpp | X | - | emu_glMultMatrixf (antrean RQ/emu, kelompok gl2toes2) |
| 0x242E38 | `_rwOpenGLMatrixToRwMatrix(void*)` | driver/mbr/bautilgl.cpp | A | corepipe_pure/matrix_convert | salin 3x4 + RwMatrixCreate engine fabrikasi |
| 0x242EB8 | `_rwOpenGLDescribeMipLevel(int, int, int, int, int*, int*, int*)` | driver/mbr/bautilgl.cpp | A | corepipe_pure/mip_math | matematika mip/konstanta murni |
| 0x242F14 | `_rwOpenGLDetermineMaxMipLevel(int, int)` | driver/mbr/bautilgl.cpp | A | corepipe_pure/mip_math | matematika mip/konstanta murni |
| 0x242F2C | `_rwDeviceRegisterPlugin()` | driver/mbr/bawines2.cpp | P | corepipe_gl/system_req | subset request murni; sisanya device/OS-screen |
| 0x242F70 | `_rwGLRasterContextCtor(void*, int, int)` | driver/mbr/bawines2.cpp | P | corepipe_gl/system_req | subset request murni; sisanya device/OS-screen |
| 0x242F74 | `_rwOpenGLSystem(int, void*, void*, int)` | driver/mbr/bawines2.cpp | P | corepipe_gl/system_req | subset request murni; sisanya device/OS-screen |
| 0x2430B0 | `_rwOpenGLRasterShowRaster(void*, void*, int)` | driver/mbr/bawines2.cpp | X | - | present/swap render-target nyata |
| 0x2431B8 | `_rwOpenGLGetEngineWindowHeight()` | driver/mbr/bawines2.cpp | P | corepipe_gl/system_req | OS_ScreenGetHeight: nilai layar nyata, hanya banding antar-sisi sesaat |
| 0x2431BC | `_rwOpenGLGetEngineZBufferDepth()` | driver/mbr/bawines2.cpp | A | corepipe_pure/empty_stubs | return 16 konstan |
| 0x2431C4 | `_rwOpenGLSelectStencilBufferDepth(unsigned char)` | driver/mbr/bawines2.cpp | A | corepipe_pure/empty_stubs | argumen diabaikan, return 1 |
| 0x2431CC | `_rwOpenGLGetStencilBufferDepth(unsigned char*)` | driver/mbr/bawines2.cpp | A | corepipe_pure/empty_stubs | tulis 1 byte = 8 |
| 0x2431E0 | `_rwD3D8FindCorrectRasterFormat(RwRasterType, int)` | driver/mbr/d3d8tex.cpp | A | corepipe_tex/d3d8_format | peta format + konversi piksel CPU |
| 0x2432BC | `_rwD3D8PixelToRGB(void*, void*, int)` | driver/mbr/d3d8tex.cpp | A | corepipe_tex/d3d8_format | peta format + konversi piksel CPU |
| 0x243444 | `_rwOpenGLNativeTextureReadD3D8(void*, void*)` | driver/mbr/d3d8tex.cpp | P | corepipe_tex/native_read | decode stream CPU bisa; raster-create/upload dispatch |
| 0x2451D4 | `wrapped_glCompressedTexImage2D(RQTexture*&, int, unsigned int, int, int, int, void const*, bool)` | driver/mbr/DXTTextureSwizzler.cpp | X | - | upload glCompressedTexImage2D/RQ nyata (rw2: tidak dicakup) |
| 0x245440 | `wrapped_glCompressedTexImage2D(unsigned int, int, unsigned int, int, int, int, void const*)` | driver/mbr/DXTTextureSwizzler.cpp | X | - | upload glCompressedTexImage2D/RQ nyata (rw2: tidak dicakup) |
| 0x2466D8 | `CreateTextureData(RwPlatformID, RwRaster*)` | driver/mbr/texcreate.cpp | A | corepipe_tex/texcreate | argumen diabaikan, struct nol |
| 0x2466E4 | `ReadTextureDataRaster(unsigned int, RwStream*, int)` | driver/mbr/texcreate.cpp | P | corepipe_tex/native_read | baca stream CPU bisa; upload mip RQ tidak |
| 0x2469A8 | `_rwOpenGLNativeTextureReadD3D9(void*, void*)` | driver/mbr/texcreate.cpp | P | corepipe_tex/native_read | decode stream CPU bisa; raster-create/upload dispatch |
| 0x246F44 | `GetMipSize(RwRaster const*, int, unsigned char, unsigned int, unsigned int)` | driver/mbr/xboxtex.cpp | A | corepipe_tex/xbox_decode | ukuran mip + decode CPU |
| 0x246F80 | `CreateUncompressedImage(unsigned char*, unsigned char, unsigned int, unsigned int, unsigned char)` | driver/mbr/xboxtex.cpp | A | corepipe_tex/xbox_decode | decode CPU + alokasi engine fabrikasi |
| 0x2476A0 | `_rwOpenGLNativeTextureReadXBOX(void*, void*)` | driver/mbr/xboxtex.cpp | P | corepipe_tex/native_read | decode stream CPU bisa; raster-create/upload dispatch |
| 0x26B97C | `rwFrameListMakeBreadthFirst(RwFrame***, RwFrame*)` | src/babinfrm.cpp | P | (indirect rw2 frame) | static _ZL via stream frame-list publik |
| 0x26C8F8 | `addNativeTextureSize(RwTexture*, void*)` | src/babintex.cpp | P | (indirect rw2 texture) | static _ZL via stream tex-dictionary publik |
| 0x26CAC0 | `countTexturesInDictionary(RwTexture*, void*)` | src/babintex.cpp | P | (indirect rw2 texture) | static _ZL via stream tex-dictionary publik |
| 0x26CAD0 | `writeNativeTexture(RwTexture*, void*)` | src/babintex.cpp | P | (indirect rw2 texture) | static _ZL via stream tex-dictionary publik |
| 0x26CD74 | `destroyTexture(RwTexture*, void*)` | src/babintex.cpp | P | (indirect rw2 texture) | static _ZL via stream tex-dictionary publik |
| 0x26D57C | `CameraSync(RwObjectHasFrame*)` | src/bacamera.cpp | P | corepipe_cam/default_cb | static _ZL; perlu varian callback default (bukan stub) |
| 0x26E0D8 | `CameraBeginUpdate(RwCamera*)` | src/bacamera.cpp | P | corepipe_cam/default_cb | static _ZL; perlu varian callback default (bukan stub) |
| 0x26E138 | `CameraEndUpdate(RwCamera*)` | src/bacamera.cpp | P | corepipe_cam/default_cb | static _ZL; perlu varian callback default (bukan stub) |
| 0x26E2C0 | `_rwCameraValOpen()` | src/bacamval.cpp | P | corepipe_cam/logo_lifecycle | bangun raster via dispatch stub; piksel LogoData beda disengaja |
| 0x26E42C | `_rwCameraValClose()` | src/bacamval.cpp | P | corepipe_cam/logo_lifecycle | hancur raster dispatch; state LogoRaster global |
| 0x26E458 | `_rwCameraValRender(RwCamera*)` | src/bacamval.cpp | X | - | LogoData 32KiB sengaja tak direproduksi di rev + render Im2D |
| 0x26ED28 | `RwEngineStop()` | src/badevice.cpp | P | corepipe_engine/lifecycle_guards | jalur guard/fpSystem stub saja; stop nyata = device |
| 0x26EDC8 | `RwEngineStart()` | src/badevice.cpp | P | corepipe_engine/lifecycle_guards | jalur guard/fpSystem stub saja; start nyata = device+pipe |
| 0x26EEB0 | `RwEngineClose()` | src/badevice.cpp | X | - | lifecycle engine/device utuh, destruktif global (rw2: dikecualikan) |
| 0x26EF70 | `RwEngineOpen(RwEngineOpenParams*)` | src/badevice.cpp | X | - | lifecycle engine/device utuh, destruktif global (rw2: dikecualikan) |
| 0x26F150 | `RwEngineTerm()` | src/badevice.cpp | P | corepipe_engine/lifecycle_guards | jalur guard saja; term nyata menutup semua modul |
| 0x26F19C | `RwEngineInit(RwMemoryFunctions const*, unsigned int, unsigned int)` | src/badevice.cpp | X | - | lifecycle engine/device utuh, destruktif global (rw2: dikecualikan) |
| 0x26F498 | `MallocWrapper(RwFreeList*)` | src/badevice.cpp | P | (indirect rw2 lists) | static _ZL via freelist alloc engine |
| 0x26F4B0 | `FreeWrapper(RwFreeList*, void*)` | src/badevice.cpp | P | (indirect rw2 lists) | static _ZL via freelist free engine |
| 0x26F698 | `rwFrameCloneRecurse(RwFrame*, RwFrame*)` | src/baframe.cpp | P | (indirect rw2 frame) | static _ZL via clone/destroy hierarchy publik |
| 0x26F85C | `rwSetHierarchyRoot(RwFrame*, RwFrame*)` | src/baframe.cpp | P | (indirect rw2 frame) | static _ZL via clone/destroy hierarchy publik |
| 0x26FD80 | `rwFrameDestroyRecurse(RwFrame*)` | src/baframe.cpp | P | (indirect rw2 frame) | static _ZL via clone/destroy hierarchy publik |
| 0x271758 | `ImagePathForAllFullNames(char const*, int, char* (*)(char*, void*), void*)` | src/baimage.cpp | P | (indirect rw2 image) | static _ZL via RwImageRead/format palsu |
| 0x2719E8 | `ImageAttempRead(char*, void*)` | src/baimage.cpp | P | (indirect rw2 image) | static _ZL via RwImageRead/format palsu |
| 0x271A70 | `ImageDetermineExtender(char*, void*)` | src/baimage.cpp | P | (indirect rw2 image) | static _ZL via RwImageRead/format palsu |
| 0x272568 | `RwImageSetFromRaster(RwImage*, RwRaster*)` | src/baimras.cpp | A | corepipe_conv/image_raster_dispatch | dispatch stdFunc stub (pola rw2) + baca piksel CPU |
| 0x2725A4 | `RwRasterSetFromImage(RwRaster*, RwImage*)` | src/baimras.cpp | A | corepipe_conv/image_raster_dispatch | dispatch stdFunc stub (pola rw2) + baca piksel CPU |
| 0x2725E0 | `RwImageFindRasterFormat(RwImage*, int, int*, int*, int*, int*)` | src/baimras.cpp | A | corepipe_conv/image_raster_dispatch | dispatch stdFunc stub (pola rw2) + baca piksel CPU |
| 0x272680 | `RwRGBAGetRasterPixel(RwRGBA*, RwRaster*, int, int)` | src/baimras.cpp | P | corepipe_conv/image_raster_lock | baca piksel CPU bisa; lock dispatch stub |
| 0x27275C | `RwRasterRead(char const*)` | src/baimras.cpp | P | corepipe_conv/raster_read | pencarian file via format palsu; raster-create dispatch |
| 0x27285C | `RwRasterReadMaskedRaster(char const*, char const*)` | src/baimras.cpp | P | corepipe_conv/raster_read | pencarian file via format palsu; raster-create dispatch |
| 0x273110 | `RwImageResample(RwImage*, RwImage const*)` | src/baresamp.cpp | A | corepipe_conv/resample | resample CPU, alokasi engine fabrikasi |
| 0x27343C | `RwImageCreateResample(RwImage const*, int, int)` | src/baresamp.cpp | A | corepipe_conv/resample | resample CPU, alokasi engine fabrikasi |
| 0x273528 | `ImageResampleGetSpan(RwImage const*, long, long, long, RwRGBAReal*)` | src/baresamp.cpp | P | corepipe_conv/resample | resample CPU, alokasi engine fabrikasi; static _ZL tak bisa diklaim |
| 0x27389C | `FrameSyncHierarchyLTMRecurse(RwFrame*, int)` | src/basync.cpp | P | (indirect rw2 frame) | static _ZL via _rwFrameSyncHierarchy* publik |
| 0x27390C | `FrameSyncHierarchyRecurse(RwFrame*, int)` | src/basync.cpp | P | (indirect rw2 frame) | static _ZL via _rwFrameSyncHierarchy* publik |
| 0x2739AC | `FrameSyncHierarchyRecurseNoLTM(RwFrame*)` | src/basync.cpp | P | (indirect rw2 frame) | static _ZL via _rwFrameSyncHierarchy* publik |
| 0x274910 | `TextureDefaultFind(char const*)` | src/batextur.cpp | P | (indirect rw2 texture) | static _ZL via callback default texture/mipmap |
| 0x274A58 | `TextureDefaultRead(char const*, char const*)` | src/batextur.cpp | P | (indirect rw2 texture) | static _ZL via callback default texture/mipmap |
| 0x275400 | `TextureRasterDefaultBuildMipmaps(RwRaster*, RwImage*)` | src/batextur.cpp | P | (indirect rw2 texture) | static _ZL via callback default texture/mipmap |
| 0x2756B0 | `TextureDefaultMipmapName(char*, char*, unsigned char, int)` | src/batextur.cpp | P | (indirect rw2 texture) | static _ZL via callback default texture/mipmap |
| 0x275748 | `TextureImageReadAndSize(char const*, char const*, int, int*, int*, int*, int*)` | src/batextur.cpp | P | (indirect rw2 texture) | static _ZL via callback default texture/mipmap |
| 0x275A64 | `PalettizeMipmaps(RwRGBA*, RwImage*, RwImage**, int, int)` | src/batextur.cpp | P | (indirect rw2 texture) | static _ZL via callback default texture/mipmap |
| 0x275C2C | `PalettizeImage(RwImage**, int)` | src/batextur.cpp | P | (indirect rw2 texture) | static _ZL via callback default texture/mipmap |
| 0x275D54 | `RwIm3DTransform(RxObjSpace3DVertex*, unsigned int, RwMatrixTag*, unsigned int)` | src/pipe/p2/baim3d.cpp | P | corepipe_pipe/im3d_pool | pool/state bisa; execute pipeline GL-node tidak |
| 0x275E20 | `RwIm3DEnd()` | src/pipe/p2/baim3d.cpp | P | corepipe_pipe/im3d_pool | reset pool bisa; tanpa transform aktif = guard saja |
| 0x275E70 | `RwIm3DRenderIndexedPrimitive(RwPrimitiveType, unsigned short*, int)` | src/pipe/p2/baim3d.cpp | P | corepipe_pipe/im3d_pool | pool/state bisa; execute pipeline GL-node tidak |
| 0x275FD8 | `RwIm3DRenderPrimitive(RwPrimitiveType)` | src/pipe/p2/baim3d.cpp | P | corepipe_pipe/im3d_pool | pool/state bisa; execute pipeline GL-node tidak |
| 0x27613C | `RwIm3DRenderTriangle(int, int, int)` | src/pipe/p2/baim3d.cpp | P | corepipe_pipe/im3d_pool | pool/state bisa; execute pipeline GL-node tidak |
| 0x276238 | `RwIm3DRenderLine(int, int)` | src/pipe/p2/baim3d.cpp | P | corepipe_pipe/im3d_pool | pool/state bisa; execute pipeline GL-node tidak |
| 0x276324 | `RwIm3DGetTransformPipeline()` | src/pipe/p2/baim3d.cpp | A | corepipe_pipe/im3d_pipelines | baca slot modul im3d |
| 0x276344 | `RwIm3DGetRenderPipeline(RwPrimitiveType)` | src/pipe/p2/baim3d.cpp | A | corepipe_pipe/im3d_pipelines | baca slot per prim-type |
| 0x276478 | `RwIm3DSetTransformPipeline(RxPipeline*)` | src/pipe/p2/baim3d.cpp | A | corepipe_pipe/im3d_pipelines | tulis slot + return lama |
| 0x2764B0 | `RwIm3DSetRenderPipeline(RxPipeline*, RwPrimitiveType)` | src/pipe/p2/baim3d.cpp | A | corepipe_pipe/im3d_pipelines | tulis slot per prim-type + return lama |
| 0x276748 | `_rwIm3DGetPool()` | src/pipe/p2/baim3d.cpp | A | corepipe_pipe/im3d_pipelines | &curPool modul |
| 0x27676C | `_rwIm3DClose(void*, int, int)` | src/pipe/p2/baim3d.cpp | P | corepipe_pipe/im3d_pool | pool/state bisa; execute pipeline GL-node tidak |
| 0x2767D8 | `_rwIm3DOpen(void*, int, int)` | src/pipe/p2/baim3d.cpp | P | corepipe_pipe/im3d_pool | pool/state bisa; execute pipeline GL-node tidak |
| 0x2768A4 | `_rwRenderPipelineOpen(void*, int, int)` | src/pipe/p2/bapipe.cpp | P | corepipe_pipe/pipe_open | state pipeline global; stub attach/init murni |
| 0x2768D8 | `_rwRenderPipelineClose(void*, int, int)` | src/pipe/p2/bapipe.cpp | P | corepipe_pipe/pipe_open | state pipeline global; stub attach/init murni |
| 0x2768FC | `_rwPipeAttach()` | src/pipe/p2/bapipe.cpp | A | corepipe_pure/empty_stubs | return 1 konstan |
| 0x276904 | `_rwPipeInitForCamera(RwCamera const*)` | src/pipe/p2/bapipe.cpp | A | corepipe_pure/empty_stubs | badan kosong |
| 0x276908 | `_rwIm3DCreatePlatformTransformPipeline(RxPipeline**)` | src/pipe/p2/mbr/im3dpipe.cpp | P | corepipe_pipe/im3d_platform_pipe | bangun/hancur pipeline CPU, node GL tak dieksekusi |
| 0x276990 | `_rwIm3DCreatePlatformRenderPipelines(rwIm3DRenderPipelines*)` | src/pipe/p2/mbr/im3dpipe.cpp | P | corepipe_pipe/im3d_platform_pipe | bangun/hancur pipeline CPU, node GL tak dieksekusi |
| 0x276A5C | `_rwIm3DDestroyPlatformTransformPipeline(RxPipeline**)` | src/pipe/p2/mbr/im3dpipe.cpp | P | corepipe_pipe/im3d_platform_pipe | bangun/hancur pipeline CPU, node GL tak dieksekusi |
| 0x276A90 | `_rwIm3DDestroyPlatformRenderPipelines(rwIm3DRenderPipelines*)` | src/pipe/p2/mbr/im3dpipe.cpp | P | corepipe_pipe/im3d_platform_pipe | bangun/hancur pipeline CPU, node GL tak dieksekusi |
| 0x276B00 | `RxNodeDefinitionGetOpenGLImmInstance()` | src/pipe/p2/mbr/nodeOpenGLSubmitNoLight.cpp | A | corepipe_pipe/node_def | &definisi statik; banding nama + identitas method |
| 0x276B0C | `openGLImmInstanceNode(RxPipelineNode*, RxPipelineNodeParam const*)` | src/pipe/p2/mbr/nodeOpenGLSubmitNoLight.cpp | P | corepipe_pipe/node_def | definisi node bisa; body submit = emu GL |
| 0x276B20 | `RxNodeDefinitionGetOpenGLSubmitNoLight()` | src/pipe/p2/mbr/nodeOpenGLSubmitNoLight.cpp | A | corepipe_pipe/node_def | &definisi statik; banding nama + identitas method |
| 0x276B2C | `openGLSubmitNoLightNode(RxPipelineNode*, RxPipelineNodeParam const*)` | src/pipe/p2/mbr/nodeOpenGLSubmitNoLight.cpp | X | - | body node = draw emu GL atas pool global |
| 0x27703C | `openGLSubmitNoLightNodeInit(RxNodeDefinition*)` | src/pipe/p2/mbr/nodeOpenGLSubmitNoLight.cpp | P | corepipe_pipe/node_def | static _ZL; isi openGLPrimConvTbl via lock pipeline |
| 0x277068 | `_rxEmbeddedPacketBetweenPipelines(RxPipeline*, RxPipeline*)` | src/pipe/p2/p2altmdl.cpp | A | corepipe_pipe/packet | paket/cluster fabrikasi, CPU murni |
| 0x27720C | `_rxPacketDestroy(RxPacket*)` | src/pipe/p2/p2altmdl.cpp | A | corepipe_pipe/packet | paket/cluster fabrikasi, CPU murni |
| 0x27728C | `_rxEmbeddedPacketBetweenNodes(RxPipeline*, RxPipelineNode*, unsigned int)` | src/pipe/p2/p2altmdl.cpp | A | corepipe_pipe/packet | paket/cluster fabrikasi, CPU murni |
| 0x2773C4 | `_rxPipelineClose()` | src/pipe/p2/p2core.cpp | P | corepipe_pipe/pipeline_open_close | state instanced global; urutan open/close harus simetris |
| 0x27743C | `RxPipelineSetFreeListCreateParams(int, int)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277450 | `_rxPipelineOpen()` | src/pipe/p2/p2core.cpp | P | corepipe_pipe/pipeline_open_close | state instanced global; allPipelines tak self-linked (quirk) |
| 0x27755C | `PipelineNodeDestroy(RxPipelineNode*, RxPipeline*)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277864 | `RxHeapGetGlobalHeap()` | src/pipe/p2/p2core.cpp | P | corepipe_pipe/pipeline_open_close | heap global modul; hanya sesudah pipeline-open |
| 0x277874 | `RxPacketCreate(RxPipelineNode*)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x2778AC | `RxClusterSetStride(RxCluster*, int)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x2778B4 | `RxClusterSetExternalData(RxCluster*, void*, int, int)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277930 | `RxClusterSetData(RxCluster*, void*, int, int)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x2779AC | `RxClusterInitializeData(RxCluster*, unsigned int, unsigned short)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277A30 | `RxClusterResizeData(RxCluster*, unsigned int)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277A9C | `RxClusterDestroyData(RxCluster*)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277AE4 | `RxClusterLockWrite(RxPacket*, unsigned int, RxPipelineNode*)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277C00 | `RxClusterUnlock(RxCluster*)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277C04 | `RxPipelineNodeSendConfigMsg(RxPipelineNode*, unsigned int, unsigned int, void*)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277C28 | `RxPipelineNodeForAllConnectedOutputs(RxPipelineNode*, RxPipeline*, RxPipelineNode* (*)(RxPipelineNode*, RxPipelineNode*, void*), void*)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277CF0 | `_rwPipelineCheckForTramplingOfNodePrivateSpace(RxPipeline*)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277CF4 | `RxPipelineNodeGetPipelineCluster(RxPipelineNode*, unsigned int)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277D34 | `RxPipelineClusterGetCreationAttributes(RxPipelineCluster*)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277D48 | `RxPipelineClusterSetCreationAttributes(RxPipelineCluster*, unsigned int)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277D54 | `RxClusterGetAttributes(RxCluster*)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277D68 | `RxClusterSetAttributes(RxCluster*, unsigned int)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277D74 | `RxPipelineExecute(RxPipeline*, void*, int)` | src/pipe/p2/p2core.cpp | P | corepipe_pipe/pipeline_execute_fake | node body perekam palsu; node GL nyata tidak |
| 0x277E30 | `RxPipelineCreate()` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277EAC | `_rxPipelineDestroy(RxPipeline*)` | src/pipe/p2/p2core.cpp | A | corepipe_pipe/pipeline_core | RxPipeline/cluster CPU + engine fabrikasi |
| 0x277F44 | `StalacTiteAlloc(unsigned int)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x277FA8 | `StalacMiteAlloc(unsigned int)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x278010 | `PipelineCalcNumUniqueClusters(RxPipeline*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x278090 | `RxPipelineNodeCloneDefinition(RxPipelineNode*, RxClusterDefinition*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x2780D8 | `_NodeClone(RxPipelineNode*, RxClusterDefinition*)` | src/pipe/p2/p2define.cpp | P | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock; static _ZL tak bisa diklaim |
| 0x278430 | `RxPipelineNodeFindOutputByName(RxPipelineNode*, char const*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x2784D8 | `RxPipelineNodeFindOutputByIndex(RxPipelineNode*, unsigned int)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x27850C | `RxPipelineNodeFindInput(RxPipelineNode*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x278524 | `RxPipelineNodeRequestCluster(RxPipeline*, RxPipelineNode*, RxClusterDefinition*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x2785C0 | `RxPipelineNodeReplaceCluster(RxPipeline*, RxPipelineNode*, RxClusterDefinition*, RxClusterDefinition*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x27867C | `RxPipelineNodeCreateInitData(RxPipelineNode*, unsigned int)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x278714 | `RxPipelineNodeGetInitData(RxPipelineNode*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x27871C | `RxLockedPipeUnlock(RxPipeline*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x278DF8 | `ReallocAndFixupSuperBlock(RxPipeline*, unsigned int)` | src/pipe/p2/p2define.cpp | P | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock; static _ZL tak bisa diklaim |
| 0x278F50 | `RxPipelineLock(RxPipeline*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x27918C | `RxPipelineClone(RxPipeline*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x279410 | `RxPipelineFindNodeByName(RxPipeline*, char const*, RxPipelineNode*, int*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x2794E8 | `RxPipelineFindNodeByIndex(RxPipeline*, unsigned int)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x279510 | `RxLockedPipeAddFragment(RxPipeline*, unsigned int*, RxNodeDefinition*, ...)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x279814 | `_NodeCreate(RxPipeline*, RxPipelineNode*, RxNodeDefinition*)` | src/pipe/p2/p2define.cpp | P | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock; static _ZL tak bisa diklaim |
| 0x279994 | `RxLockedPipeAddPath(RxPipeline*, unsigned int*, RxPipelineNode*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x279A30 | `RxLockedPipeReplaceNode(RxPipeline*, RxPipelineNode*, RxNodeDefinition*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x279BB0 | `RxLockedPipeDeleteNode(RxPipeline*, RxPipelineNode*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x279C00 | `RxLockedPipeSetEntryPoint(RxPipeline*, RxPipelineNode*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x279C88 | `RxLockedPipeGetEntryPoint(RxPipeline*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x279CD4 | `RxLockedPipeDeletePath(RxPipeline*, unsigned int*, RxPipelineNode*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x279D24 | `RxPipelineInsertDebugNode(RxPipeline*, RxPipelineNode*, RxPipelineNode*, RxNodeDefinition*)` | src/pipe/p2/p2define.cpp | A | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock |
| 0x27A238 | `PipelineTopSort(tagTopSortData*, unsigned int)` | src/pipe/p2/p2define.cpp | P | corepipe_pipe/pipeline_define | definisi pipeline CPU, normalisasi pointer superBlock; static _ZL tak bisa diklaim |
| 0x27A540 | `_rxChaseDependencies(RxPipeline*)` | src/pipe/p2/p2dep.cpp | A | corepipe_pipe/chase_deps | chase dependency CPU di pipeline fabrikasi |
| 0x27B354 | `_PropDownElimPath(RxPipeline*, RxPipelineNode*, RxClusterDefinition*)` | src/pipe/p2/p2dep.cpp | P | corepipe_pipe/chase_deps | chase dependency CPU di pipeline fabrikasi; static _ZL tak bisa diklaim |
| 0x27B4E0 | `RxHeapFree(RxHeap*, void*)` | src/pipe/p2/p2heap.cpp | A | corepipe_mem/rxheap | heap caller-owned + malloc/sprintf engine fabrikasi |
| 0x27B670 | `HeapFreeBlocksNewEntry(RxHeap*)` | src/pipe/p2/p2heap.cpp | P | corepipe_mem/rxheap | heap caller-owned + malloc/sprintf engine fabrikasi; static _ZL tak bisa diklaim |
| 0x27B74C | `RxHeapAlloc(RxHeap*, unsigned int)` | src/pipe/p2/p2heap.cpp | A | corepipe_mem/rxheap | heap caller-owned + malloc/sprintf engine fabrikasi |
| 0x27BA5C | `RxHeapRealloc(RxHeap*, void*, unsigned int, int)` | src/pipe/p2/p2heap.cpp | A | corepipe_mem/rxheap | heap caller-owned + malloc/sprintf engine fabrikasi |
| 0x27BC24 | `_rxHeapReset(RxHeap*)` | src/pipe/p2/p2heap.cpp | A | corepipe_mem/rxheap | heap caller-owned + malloc/sprintf engine fabrikasi |
| 0x27BDA8 | `RxHeapDestroy(RxHeap*)` | src/pipe/p2/p2heap.cpp | A | corepipe_mem/rxheap | heap caller-owned + malloc/sprintf engine fabrikasi |
| 0x27BE3C | `RxHeapCreate(unsigned int)` | src/pipe/p2/p2heap.cpp | A | corepipe_mem/rxheap | heap caller-owned + malloc/sprintf engine fabrikasi |
| 0x27BF14 | `_rxNotAFunction17(int)` | src/pipe/p2/p2macros.cpp | A | corepipe_pure/not_a_function | kuadrat int murni |
| 0x27BF1C | `RxRenderStateVectorSetDefaultRenderStateVector(RxRenderStateVector*)` | src/pipe/p2/p2renderstate.cpp | P | corepipe_pipe/render_state_vector | gate engineStatus + RwRenderStateGet dispatch stub |
| 0x27C014 | `RxRenderStateVectorGetDefaultRenderStateVector()` | src/pipe/p2/p2renderstate.cpp | P | corepipe_pipe/render_state_vector | alamat di blok pipe-globals engine fabrikasi |
| 0x27C07C | `RxRenderStateVectorCreate(int)` | src/pipe/p2/p2renderstate.cpp | P | corepipe_pipe/render_state_vector | gate engineStatus + RwRenderStateGet dispatch stub |
| 0x27C16C | `RxRenderStateVectorLoadDriverState(RxRenderStateVector*)` | src/pipe/p2/p2renderstate.cpp | P | corepipe_pipe/render_state_vector | gate engineStatus + RwRenderStateGet dispatch stub |
| 0x27C2B4 | `RxRenderStateVectorDestroy(RxRenderStateVector*)` | src/pipe/p2/p2renderstate.cpp | A | corepipe_pipe/render_state_vector | bebas blok engine fabrikasi |
| 0x27C300 | `_rx_rxRadixExchangeSort(void*, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int)` | src/pipe/p2/p2resort.cpp | A | corepipe_pure/resort | sort CPU murni |
| 0x27C76C | `_rxSelectionSort(void*, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int)` | src/pipe/p2/p2resort.cpp | A | corepipe_pure/resort | sort CPU murni |
| 0x27CDC8 | `RwMatrixStreamGetSize(RwMatrixTag const*)` | src/plcore/babinmtx.cpp | A | corepipe_stream/matrix_stream | stream memori (pola rw2) |
| 0x27CDD0 | `RwMatrixStreamWrite(RwMatrixTag const*, RwStream*)` | src/plcore/babinmtx.cpp | A | corepipe_stream/matrix_stream | stream memori (pola rw2) |
| 0x27CF74 | `RwMatrixChunkInfoRead(RwStream*, rwStreamMatrix*, int*)` | src/plcore/babinmtx.cpp | A | corepipe_stream/matrix_stream | stream memori (pola rw2) |
| 0x27D060 | `RwMatrixStreamRead(RwStream*, RwMatrixTag*)` | src/plcore/babinmtx.cpp | A | corepipe_stream/matrix_stream | stream memori (pola rw2) |
| 0x27D348 | `_rwES2fclose(void*)` | src/plcore/es2bafsys.inl | P | corepipe_file/es2_shims | shim OS_File: perlu file temp nyata + lastError global |
| 0x27D364 | `_rwES2fread(void*, unsigned long, unsigned long, void*)` | src/plcore/es2bafsys.inl | P | corepipe_file/es2_shims | shim OS_File: perlu file temp nyata + lastError global |
| 0x27D3A8 | `_rwES2fwrite(void const*, unsigned long, unsigned long, void*)` | src/plcore/es2bafsys.inl | P | corepipe_file/es2_shims | shim OS_File: perlu file temp nyata + lastError global |
| 0x27D3E0 | `_rwES2fgets(char*, int, void*)` | src/plcore/es2bafsys.inl | P | corepipe_file/es2_shims | shim OS_File: perlu file temp nyata + lastError global |
| 0x27D484 | `_rwES2fputs(char const*, void*)` | src/plcore/es2bafsys.inl | P | corepipe_file/es2_shims | shim OS_File: perlu file temp nyata + lastError global |
| 0x27D48C | `_rwES2feof(void*)` | src/plcore/es2bafsys.inl | P | corepipe_file/es2_shims | shim OS_File: perlu file temp nyata + lastError global |
| 0x27D4A0 | `_rwES2fseek(void*, long, int)` | src/plcore/es2bafsys.inl | P | corepipe_file/es2_shims | shim OS_File: perlu file temp nyata + lastError global |
| 0x27D4FC | `_rwES2ftell(void*)` | src/plcore/es2bafsys.inl | P | corepipe_file/es2_shims | shim OS_File: perlu file temp nyata + lastError global |
| 0x27D500 | `_rwES2fflush(void*)` | src/plcore/es2bafsys.inl | P | corepipe_file/es2_shims | shim OS_File: perlu file temp nyata + lastError global |
| 0x27D59C | `rwfexist(char const*)` | src/plcore/bafsys.cpp | P | corepipe_file/es2_shims | static _ZL via slot fileFuncs; OS_File nyata |
| 0x27D5EC | `rwES2fopen(char const*, char const*)` | src/plcore/es2bafsys.inl | P | corepipe_file/es2_shims | shim OS_File: perlu file temp nyata + lastError global |
| 0x27DBD4 | `MatrixMultiply(RwMatrixTag*, RwMatrixTag const*, RwMatrixTag const*)` | src/plcore/bamatrix.cpp | P | (indirect rw2 math) | static _ZL via RwMatrixMultiply/Invert publik |
| 0x27E8FC | `MatrixInvertGeneric(RwMatrixTag*, RwMatrixTag const*)` | src/plcore/bamatrix.cpp | P | (indirect rw2 math) | static _ZL via RwMatrixMultiply/Invert publik |
| 0x27F2D8 | `FreeListCreate(unsigned int, unsigned int, unsigned int, unsigned int, RwFreeList*)` | src/plcore/bamemory.cpp | P | (indirect rw2 lists) | static _ZL via RwFreeListCreate/memory-open |
| 0x27FE8C | `FakeCalloc(unsigned long, unsigned long)` | src/plcore/bamemory.cpp | P | (indirect rw2 lists) | static _ZL via RwFreeListCreate/memory-open |
| 0x2814C4 | `rwDestroyEntry(void*, void*)` | src/plcore/batkreg.cpp | P | (indirect rw2 plugin) | static _ZL via callback default registry |
| 0x28184C | `PluginDefaultConstructor(void*, int, int)` | src/plcore/batkreg.cpp | P | (indirect rw2 plugin) | static _ZL via callback default registry |
| 0x281850 | `PluginDefaultDestructor(void*, int, int)` | src/plcore/batkreg.cpp | P | (indirect rw2 plugin) | static _ZL via callback default registry |
| 0x281854 | `PluginDefaultCopy(void*, void const*, int, int)` | src/plcore/batkreg.cpp | P | (indirect rw2 plugin) | static _ZL via callback default registry |
| 0x2819F4 | `VectorMultPoint(RwV3d*, RwV3d const*, RwMatrixTag const*)` | src/plcore/bavector.cpp | P | (indirect rw2 math) | static _ZL via RwV3dTransform* (multFn default) |
| 0x281A60 | `VectorMultPoints(RwV3d*, RwV3d const*, int, RwMatrixTag const*)` | src/plcore/bavector.cpp | P | (indirect rw2 math) | static _ZL via RwV3dTransform* (multFn default) |
| 0x281C48 | `VectorMultVector(RwV3d*, RwV3d const*, RwMatrixTag const*)` | src/plcore/bavector.cpp | P | (indirect rw2 math) | static _ZL via RwV3dTransform* (multFn default) |
| 0x281CA0 | `VectorMultVectors(RwV3d*, RwV3d const*, int, RwMatrixTag const*)` | src/plcore/bavector.cpp | P | (indirect rw2 math) | static _ZL via RwV3dTransform* (multFn default) |
| 0x2826E4 | `_rwResHeapInit(void*, unsigned int)` | src/plcore/resmem.cpp | A | corepipe_mem/resmem | arena caller-owned murni |
| 0x282728 | `_rwResHeapClose(void*)` | src/plcore/resmem.cpp | A | corepipe_mem/resmem | arena caller-owned murni |
| 0x282730 | `_rwResHeapFree(void*)` | src/plcore/resmem.cpp | A | corepipe_mem/resmem | arena caller-owned murni |
| 0x2827BC | `_rwResHeapAlloc(void*, unsigned int)` | src/plcore/resmem.cpp | A | corepipe_mem/resmem | arena caller-owned murni |
| 0x2828C8 | `_rwResHeapCalloc(void*, unsigned int, unsigned int)` | src/plcore/resmem.cpp | A | corepipe_mem/resmem | arena caller-owned murni |
| 0x282908 | `_rwResHeapRealloc(void*, unsigned int)` | src/plcore/resmem.cpp | A | corepipe_mem/resmem | arena caller-owned murni |
| 0x282BE0 | `_rwResHeapGetStats(void*, unsigned int*, unsigned int*, unsigned int*, unsigned int*, unsigned int*, unsigned int*)` | src/plcore/resmem.cpp | A | corepipe_mem/resmem | arena caller-owned murni |
| 0x282D5C | `StrRChr(char const*, int)` | src/plcore/rwstring.cpp | P | (indirect rw2 string slots) | static _ZL via slot stringFuncs sesudah _rwStringOpen |
| 0x282D80 | `StrChr(char const*, int)` | src/plcore/rwstring.cpp | P | (indirect rw2 string slots) | static _ZL via slot stringFuncs sesudah _rwStringOpen |
| 0x282D9C | `StrICmp(char const*, char const*)` | src/plcore/rwstring.cpp | P | (indirect rw2 string slots) | static _ZL via slot stringFuncs sesudah _rwStringOpen |
| 0x282DF4 | `StrUpr(char*)` | src/plcore/rwstring.cpp | P | (indirect rw2 string slots) | static _ZL via slot stringFuncs sesudah _rwStringOpen |
| 0x282E28 | `StrLwr(char*)` | src/plcore/rwstring.cpp | P | (indirect rw2 string slots) | static _ZL via slot stringFuncs sesudah _rwStringOpen |
