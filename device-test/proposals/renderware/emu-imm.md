# Proposal A/B device-test — RenderWare emu-imm (EmuImmRendering + EmuMatrices + ImplArrays)

Status: DRAFT proposal. Belum diintegrasikan, belum dijalankan di perangkat.
Klaim layout/perilaku TERAMATI dari source reversed
`source/game/Renderer/{EmuImmRendering,EmuMatrices,ImplArrays,ArrayState,
SharedGPUResource,PreallocatedBuffers}.{h,cpp}` dan pola adapter
`device-test/native/tests/test_rwcore.cpp` + `test_rw2.cpp` + proposal
`rq-texdb.md` (producer queue), kecuali ditandai INFERENSI / BELUM TERBUKTI.
Draft adapter pendamping: `emu-imm.cpp` di folder ini (syntax-check host
saja, belum di perangkat).

## 1. Slice (dihitung via python csv dari ledger/functions-arm64.csv)

Filter: `subsystem=RenderWare AND status!=verified AND
source_file_dwarf IN (RWMBR/SDK/gl2toes2/EmuImmRendering.cpp,
RWMBR/SDK/gl2toes2/ImplArrays.cpp, RWMBR/SDK/gl2toes2/EmuMatrices.cpp)`.

**Total 134 baris ledger, semuanya status `reversed`, 132 alamat unik**
(`ArrayState` C1/C2 berbagi 0x2506B8, D1/D2 berbagi 0x2508E0 — dua baris
alias per badan yang sama). **Tidak ada fungsi `_ZL*` (TU-static) di slice
ini** (dicek via python: 0), jadi aturan "statik tidak diklaim langsung"
tidak mengurangi hitungan; helper inline (`PushSlot`, `SetGlobalIfChanged`,
`Rotate/Scale/Translate`, `EmulatedMatrixStack::Push/PopMatrix`, dst) bukan
baris ledger dan hanya terlatih lewat caller publiknya.

| DWARF file | n | source reversed |
|---|---:|---|
| EmuImmRendering.cpp | 86 | Renderer/EmuImmRendering.cpp |
| EmuMatrices.cpp | 19 | Renderer/EmuMatrices.cpp |
| ImplArrays.cpp | 29 | Renderer/ImplArrays.cpp (17 free) + ArrayState.cpp (8) + SharedGPUResource.cpp (3) + PreallocatedBuffers.cpp (1) |

Belum ada satu pun dari 134 ini di `test_rwcore.cpp`/`test_rw2.cpp`
(dicek grep nama fungsi; tidak ada adapter emu/array-state yang ada).

## 2. Ringkasan klasifikasi

Definisi (sama seperti proposal renderware lain):
- **Bisa-A/B** — non-statik, dipanggil langsung `c.pair(mangled)` dengan
  state global di-seed identik per sisi (dan queue fabrikasi bila perlu),
  jalur utama fungsi itu sendiri ter-cover, layak claim `verified` bila
  lulus di perangkat.
- **Parsial** — bisa dilatih dan dibandingkan state/stream-nya, tapi ada
  cabang/callee yang sengaja di-gate atau tidak bisa dijalankan aman di
  harness, jadi tidak layak claim.
- **Tidak bisa** — butuh GL context / thread graphics nyata.

| File | Bisa | Parsial | Tidak | Total |
|---|---:|---:|---:|---:|
| EmuImmRendering.cpp | 85 | 1 | 0 | 86 |
| EmuMatrices.cpp | 19 | 0 | 0 | 19 |
| ImplArrays.cpp | 22 | 7 | 0 | 29 |
| **Total** | **126** | **8** | **0** | **134** |

Temuan kunci: **tidak ada fungsi slice ini yang butuh GL context.**
Immediate-mode dan array-state adalah *producer*: mereka menulis state
lokal (`Imm`, `staticState`, matrix stack) dan/atau mengantre command
`{opcode, payload}` ke `renderQueue->mainWorkPointer` (+0x420). Handler
yang memanggil `gl*` ada di slice rq (thread graphics), bukan di sini.
Dengan queue fabrikasi pola rq-texdb (objek 0x430, `multiThread=1`,
`useMutex=0`, `queueEnd` jauh sehingga `Flush`/`Process` tidak pernah
jalan), stream byte + state dibandingkan persis tanpa GL. Yang membuat
8 fungsi parsial bukan GL, melainkan callee yang di-gate (AssignShader,
Flush semaphore, shader Select asli) atau efek yang hanya terbaca lewat
global tanpa reader di slice (`emu_ArraysSetUseGPU`).

Parsial (8), disebut eksplisit:
`emu_glEndInternal`, `ArrayState::SetupDrawState`, `ArrayState::Draw`,
`ArrayState::DrawWithIndex`, `emu_ArraysDrawStored`,
`emu_ArraysDrawStoredSeparate`, `emu_ArraysDrawCurrent`,
`emu_ArraysSetUseGPU`. Alasan per fungsi di §5.

Seluruh klasifikasi "bisa" yang menyentuh queue/global eksternal bergantung
pada **probe prasyarat** §3: simbol data asli harus resolve via `dlsym`.
Bila probe gagal untuk satu global, fungsi yang bergantung padanya turun
kelas (dicatat per kelompok), bukan diam-diam dilewati.

## 3. Fondasi bersama: state per sisi, probe global, queue fabrikasi

Loader fork per case, jadi global bersih tiap case; di dalam satu case
adapter menjalankan skrip identik ke sisi orig lalu rev (atau sebaliknya)
dan membandingkan snapshot state ternormalisasi sesudah tiap langkah.
Input edge+random digenerate sekali, di-replay identik (pola rw2).

### Akses global per sisi

Sisi rev: setiap simbol terdefinisi di arsip reversed di-prefix `rev_`
(objcopy `--redefine-syms`), termasuk referensi eksternal dari kode rev —
jadi global yang tidak terdefinisi di source reversed (mis. `renderQueue`,
`curEmulatorStateFlags`) menjadi `rev_renderQueue` dst yang disediakan
`gen_stubs.py` sebagai `.comm` nol / stub `ret` di libdtrev. Adapter
mengaksesnya lewat `c.revFn("<nama>")`. Sisi orig: `c.origFn("<nama>")`
hanya berhasil bila simbol data itu ada di dynsym `libGTASA.so`
(fallback ledger di loader hanya untuk fungsi). **Probe dulu di perangkat**
daftar ini; kegagalan harus membuat case gagal keras (tercatat), bukan skip:

- Slice sendiri (rev_ pasti ada, orig perlu probe): `Imm`, `storageInited`,
  `ImmArrayMode`, `desc`, `GlobalColor`, `GlobalColorDirty`,
  `ModelViewStack`, `ViewStack`, `ProjectionStack`, `TextureStack`,
  `curStack`, `staticState`, `curGPUResource`, `curPreallocSource`,
  `sharingGPUResource`, `useGPUForArrays`.
- Eksternal producer: `renderQueue`, `curEmulatorStateFlags`,
  `curShaderStateFlags`, `RQCaps`, `cachedDescription`, `bufferChanged`,
  `_ZN9EmuShader17curSelectedShaderE`, `_ZN9EmuShader15curCustomShaderE`,
  `_ZN14RQVertexBuffer9curBufferE`, `_ZN13RQIndexBuffer9curBufferE`,
  `_ZN13RQVertexState8curStateE`, `_ZN8RQMatrix8IdentityE`.

Catatan per global:
- `curEmulatorStateFlags` bit 0x40000000 = "di dalam Begin". Bila tidak
  ter-dlsym di orig, bit itu tetap teramati tidak langsung: `emu_glColor4*`
  sesudah `emu_glBegin` append, sesudah `emu_glEndInternal` menulis
  `GlobalColor`. Urutan skrip draft memakai itu sebagai bukti, dan hanya
  memoke flag bila simbolnya ada. Awal fork flag = 0 di kedua sisi
  (.bss orig, .comm stub rev) — BELUM TERBUKTI di perangkat, probe.
- `curShaderStateFlags` adalah satu-satunya keluaran teramati
  `SetupDrawState` selain gate AssignShader; bila tidak ter-dlsym di orig,
  `SetupDrawState` + keluarga Draw turun dari parsial menjadi tidak bisa
  dibuktikan (stream draw saja tidak membuktikan komputasi flag).
- `RQMatrix::Identity` di sisi rev adalah stub .comm **nol** (tidak
  terdefinisi di source reversed): adapter wajib men-seed
  `rev__ZN8RQMatrix8IdentityE` dengan arr identitas + `dirty=true` sebelum
  `emu_glLoadIdentity`/operator*= jalur identitas, kalau tidak sisi rev
  menyalin nol dan diff-nya palsu. Sisi orig jangan diubah.
- `neuter_init.py` mematikan semua global ctor libdtrev: stack matriks rev
  mulai dari nol (bukan identitas `dirty=true` seperti ctor asli),
  `staticState` rev nol. Orig menjalankan ctor-nya saat dlopen.
  Karena itu adapter **selalu men-seed kedua sisi eksplisit identik**,
  tidak pernah mengandalkan nilai awal. Pengecualian yang memang .data:
  `GlobalColorDirty=true`, `bufferChanged=true` — tetap di-seed ulang.

### Queue fabrikasi (producer)

Per sisi satu objek queue 0x430 (layout rq-texdb: `queueEnd` +0x400,
`mainPointer` +0x418, `mainWorkPointer` +0x420, `curQueueingCommand`
+0x428, `multiThread` +0x3E8, `useMutex` +0x3E9) + buffer stream besar
diisi sentinel 0xA5, dipasang ke global `renderQueue` sisi itu, disimpan
dan dipulihkan sesudahnya. Default `multiThread=1, useMutex=0,
queueEnd` jauh: commit tidak memanggil `Process`, `PrepareFor` tidak
memanggil `Flush`. Bandingkan: byte stream `[queueStart, mainWorkPointer)`
sesudah masking slot pointer (this/data/shader/callback — alamat fungsi
`QueueImmCPUData` berbeda per sisi dan memang harus dimask, tapi
keberadaannya sebagai callback terbukti dari byte data imm yang menyusul),
delta `mainPointer`/`mainWorkPointer`, `curQueueingCommand`.
`curBuffer` vertex/index dan `RQVertexState::curState` di-seed per sisi
(null atau sentinel) karena producer membacanya untuk keputusan
select/deselect dan `UnapplyVertexState`; `cachedDescription` +
`bufferChanged` di-seed karena `RQSetDescription` bisa no-op bila desc
sama dan tidak dirty — itu sendiri cabang yang harus diuji dua-duanya.
Shader palsu: objek dengan vtable[6] = perekam adapter (slot `Select()`
yang dipanggil `RQDrawIndexed/NonIndexed`), dipasang ke
`curSelectedShader` per sisi; perekam menghitung panggilan di field objek
palsu itu sendiri agar tidak tercampur antar sisi.

Cabang `Flush` (hanya `emu_glEndInternal` di slice ini): dengan
`multiThread=1`, `Flush` menunggu `GraphicsFlushSemaphore` — **jangan
pernah** memicunya (hang di fork anak). Dengan `multiThread=0`, `Flush`
= rewind pointer (aman) tapi `ApplyQueued` memanggil `Process`, yang
mengeksekusi `commands[opcode]` dari tabel queue fabrikasi: isi tabel itu
dengan perekam adapter yang memajukan `renderPointer` ke `mainPointer`.
Sub-case itu membuktikan cabang rewind, bukan jalur semaphore asli —
salah satu alasan `emu_glEndInternal` parsial. BELUM TERBUKTI di perangkat.

### Normalisasi snapshot

Pointer tidak pernah dibandingkan mentah: null/non-null, offset relatif
terhadap global/objek pemiliknya (mis. `GetImmediateColorArray() - &Imm
== 0x60`, `GetCurrentObjectMatrix()` di dalam `ModelViewStack` pada
`curDepth*0x44`), atau identitas relatif (handle `emu_ArraysStore` =
objek yang sama yang kemudian di-`Lock`/`Delete`). Data imm/array
dibandingkan **memcmp eksak**, bukan `expectMem` toleransi float:
konversi append (double→float, bagi 127/255/32677/65535) deterministik
IEEE dan byte integer yang dibaca sebagai lane float bisa lolos toleransi
NearF (pelajaran test_rwcore). Matriks dibandingkan `expectMem` (sin/cos
rotate bisa beda ~1 ULP antar libm/PLT) dengan `dirty`/`curDepth` eksak;
sentinel pad harus magnitudo float besar agar tidak lolos toleransi.
Field pad yang tidak pernah disentuh fungsi (`ImmArray.pad1C`,
`RQMatrix` pad 0x41..0x43, pad `ArrayState` 0x14/0x2D) di-seed sentinel
dan dibandingkan hanya untuk membuktikan tidak disentuh, atau dimask —
pilih satu dan konsisten.

## 4. Layout sintetis (TERAMATI dari header reversed)

- `ImmArray` 0x20 {data 0x00, capacity 0x08, used 0x0C, count 0x10,
  stride 0x14, format 0x18}; `Imm` 0x80 = vertex 0x00, texCoord 0x20,
  normal 0x40, color 0x60. `desc` 0x8C = 7 × `RQVertexAttributeDescription`
  0x14 {enabled 0x00, normalized 0x01, count 0x04, stride 0x08, offset
  0x0C, format 0x10}. `GlobalColor` float[4], `GlobalColorDirty` bool.
- `RQMatrix` 0x44 {arr[16] column-major 0x00, dirty 0x40};
  `EmulatedMatrixStack` 0x224 {mat[8] 0x00, curDepth 0x220}.
- `ArrayState` 0xE0 {indexPtr 0x00, indexType 0x08, indexCount 0x0C,
  indexSize 0x10, vertexPtr 0x18, vertexBuffSize 0x20, vertexCount 0x24,
  vertexStride 0x28, isCopy 0x2C, GPUresource 0x30, nextGPUArray 0x38,
  indexGPUOffset 0x40, desc 0x48, state 0xD8}.
- `SharedGPUResource` 0x28 {referenceCount 0x00, bufferSource 0x08,
  vertexGPU 0x10, indexGPU 0x18, firstArray 0x20};
  `PreallocatedBuffers` 0x110 {indexBuffers[16] 0x00, vertexBuffers[16]
  0x80, vertexBuffersUsed/curVHandout 0x100, indexBuffersUsed/curIHandout
  0x104, numDeallocated 0x108}.

Objek palsu yang hanya disimpan/diantre sebagai pointer (buffer GPU
sentinel, `state` sentinel, `GPUresource` sentinel) aman: producer tidak
men-deref field-nya. Yang di-deref harus nyata: node list
`firstArray/nextGPUArray`, `desc`, data vertex/index yang di-memcpy.

## 5. Klasifikasi per file

### EmuImmRendering.cpp — 85 bisa / 1 parsial

- **Bisa — getter (6)**: `GetGlobalColor`, `GetGlobalColorDirty`,
  `GetImmediateVertexArray`, `GetImmediateColorArray`,
  `GetImmediateTexCoordArray`, `GetImmediateNormalArray`. Bukti = offset
  relatif terhadap `Imm`/`GlobalColor` + isi yang di-seed terbaca lewat
  pointer hasil. Bergantung probe global slice; bila `Imm` orig tidak
  ter-dlsym, offset antar getter sendiri (color−vertex=0x60 dst) masih
  membuktikan layout, tapi seeding append jadi tidak bisa — turun parsial.
- **Bisa — `emu_glBegin`**: dua jalur `storageInited` (pertama: `Imm`
  di-memset — seed sentinel dulu untuk membuktikan; berikutnya: hanya
  used/stride/format=0 yang di-reset, count/capacity/data bertahan),
  `ImmArrayMode` = mode apa adanya (termasuk mode tak dikenal), bit Begin
  teramati lewat Color4 sesudahnya.
- **Bisa — append (74)**: Color3 (12), Color4 (12), TexCoord1–4 (24),
  Vertex2–4 (18), Normal3 (8); tiap keluarga b/d/f/s/ub/us + varian `v`.
  Skrip per sisi: (a) Color4 **di luar** Begin dulu — menulis
  `GlobalColor` terkonversi float (pembagi 127, 32677 bukan 32767 untuk
  short, 255, 65535; d/f tanpa skala), `GlobalColorDirty` hanya bila nilai
  berubah (panggilan identik kedua tidak men-dirty; NaN dihitung berubah);
  Color3 tidak punya jalur global — selalu append walau di luar Begin
  (quirk, uji eksplisit); TexCoord/Vertex/Normal juga append di luar
  Begin. (b) `emu_glBegin` lalu semua append: count/stride/format hanya
  diinisialisasi saat stride masih 0, append sebesar stride lama —
  **campur tipe dalam satu Begin** (mis. Color3ub stride 4 lalu Color3f
  menulis 12 byte ke slot 4 byte) adalah quirk yang wajib diuji, tapi
  hanya dengan buffer pra-alokasi besar (seed data=malloc 8192,
  capacity=8192) agar tidak heap-overflow. Integer Color3 append alpha
  tipe-max dengan count 4, float/double Color3 count 3. (c) Jalur growth
  terpisah: data=null, capacity=0, append se-tipe berulang — capacity
  persis `(3*needed)/2`, isi lama ter-memcpy. Snapshot sesudah tiap
  panggilan: 4 ImmArray (field + byte data), GlobalColor, dirty, mode.
  Input: nilai ekstrem tipe (min/max/−0/NaN/Inf untuk float/double,
  0x80/0x7F signed byte), vektor `v` dengan sentinel sesudah komponen
  terakhir untuk membuktikan tidak dibaca lebih.
- **Bisa — `QueueImmCPUData`**: queue fabrikasi, kursor `mainWorkPointer`
  sengaja tak selaras (offset ganjil): align8 awal, tiap array aktif
  (stride≠0 dan used/stride≥1) di-memcpy lalu kursor maju align4(used),
  align8 akhir. Uji array kosong/stride 0/used<stride (dilewati),
  urutan vertex→texCoord→normal→color. Tidak ada callee sama sekali.
- **Parsial — `emu_glEndInternal`**: desc diisi dari Imm (enabled,
  normalized hanya format Byte/UByte, count/stride/offset kumulatif;
  array nonaktif hanya `enabled=false`, field lain basi — quirk), bit
  Begin dibersihkan, lalu producer `RQVertexBuffer::Set(nullptr,total,
  &QueueImmCPUData)` (callback benar-benar mengisi stream dengan data
  imm), `RQSetDescription(desc)`, `RQDrawNonIndexed(curSelectedShader,
  GLDrawModeToRQ(ImmArrayMode), 0, vertexCount)`. Semua itu teramati di
  stream fabrikasi. Parsial karena: cabang Flush jalur `multiThread=1`
  (semaphore graphics thread) tidak bisa dijalankan, dan `Select()` shader
  asli (compile/GL) diganti perekam vtable. Jangan claim.
- **Bisa — `GLTypeToRQ`** murni: 0x1400..0x1403 → 1..4, selain itu
  (termasuk GL_FLOAT 0x1406, 0, 0xFFFFFFFF, nilai yang `>>2==0x500` tapi
  di luar rentang) → 0. Sweep semua nilai 0x13F0..0x1410 + random.
- **Bisa — `emu_glColorMaterial`** no-op 4 byte: panggil dengan beberapa
  pasangan enum, snapshot state luas (Imm/GlobalColor/flags/mode) tidak
  berubah. Bukti memang hanya ketiadaan efek; dicatat apa adanya.
- **Bisa — `emu_ShutdownImm`**: data tiap array di-free + null,
  used/stride/format reset, **capacity/count/storageInited tidak di-reset**
  (quirk). Uji data null, shutdown dua kali. Jangan append sesudah
  shutdown tanpa men-seed capacity=0: capacity basi + data null membuat
  append berikutnya menulis ke null (quirk asli, crash identik bukan
  bukti — hindari).

### EmuMatrices.cpp — 19 bisa

Semua state lokal murni, tanpa GL/queue. Seed 4 stack identik (arr pola
berbeda per stack/depth, dirty pola, pad sentinel, curDepth berbeda),
`curStack` menunjuk stack pilihan per sisi, seed Identity rev (§3).
Snapshot 4 stack penuh sesudah tiap langkah membuktikan stack lain tidak
tersentuh.

- Getter (4) `GetCurrentObject/View/Projection/TextureMatrix`: offset
  `curDepth*0x44` di stack masing-masing, berubah sesudah push/pop.
- `emu_glMatrixMode`: 0x1700 modelview, 0x1701 projection, 0x1702
  texture, 0x1703 view (nonstandar); nilai lain (0, 0x1704, 0xFFFFFFFF)
  diabaikan — buktikan dengan mutator sesudahnya mendarat di stack lama.
- `emu_glPushMatrix`/`emu_glPopMatrix`/`emu_glPushAndLoadMatrix`:
  depth naik/turun, hanya 16 float tersalin (pad tujuan utuh), dirty=true,
  PushAndLoad memaksa arr[3/7/11]=0, arr[15]=1. **Tanpa bounds check**:
  batasi depth 0..7; push di depth 7 / pop di depth 0 adalah UB keluar
  stack, bukan bahan A/B. Input PushAndLoad aliasing ke arr matriks
  aktif dan ke stack lain.
- `emu_glLoadIdentity`, `emu_glMultMatrixf/d` (d dikonversi float dulu;
  aliasing input = arr aktif aman karena temp), jalur operator*= identitas
  (cur identitas → salin RHS) vs non-identitas (produk penuh; RHS
  identitas tetap mengalikan — quirk).
- `emu_glRotatef/d`: sudut 0/90/180/−270/360+random, sumbu satuan/miring/
  tak ternormalisasi/negatif; sumbu nol → invLen Inf → arr NaN/Inf
  dibandingkan NearF (NaN==NaN), jangan dihindari karena itu perilaku
  asli tanpa guard. d hanya konversi float.
- `emu_glScalef/d`: hanya baris 0..2 diskala in-place, baris w
  arr[3/7/11/15] utuh (quirk, seed w non-nol untuk membuktikan); faktor
  0/negatif/Inf.
- `emu_glTranslatef/d`: kolom 3 += x·kol0+y·kol1+z·kol2 urutan jumlah
  y,x,z; seed matriks non-identitas penuh.
- `emu_glFrustum`/`emu_glOrtho`: nilai wajar, asimetris, near/far negatif,
  penyebut nol (l==r, t==b, near==far → Inf/NaN), Frustum quirk
  `1/(far-near)` dihitung double dari argumen asli. Keduanya mengalikan
  cur (seed non-identitas) bukan mengganti.
- Setiap mutator: dirty=true teramati; matriks depth lain tidak berubah.

### ImplArrays.cpp — 22 bisa / 7 parsial

- **Bisa — murni/state**: `GLDrawModeToRQ` (mode 1..7 → {4,0,5,0,1,2,3},
  GL_LINE_LOOP dan di luar rentang → 0 RDM_Tris; sweep 0..16+random),
  `emu_ArraysProcessQueue` no-op (snapshot staticState/global utuh),
  `emu_ArraysReset` (staticState 0xE0 nol; seed sentinel + pointer palsu
  untuk membuktikan memset, jangan seed pointer milik yang harus di-free —
  Reset memang membocorkannya), `emu_ArraysIndices` (indexSize
  count/count<<1/count<<2 untuk 0x1401/0x1403/0x1405, tipe tak dikenal
  mempertahankan indexSize lama, shift wrap uint32 dengan count besar —
  tanpa deref indexPtr), `emu_ArraysVertex` (jalur simpan field; jalur
  isCopy memcpy buffSize ke vertexPtr lama tanpa update field — quirk,
  buffer tujuan cukup besar), `emu_ArraysVertexAttrib` (index 0..6,
  format via GLTypeToRQ, normalized 0/1 ketat dari nilai byte apa pun,
  count = size bit-for-bit termasuk negatif, stride dibersihkan;
  index ≥7 menulis keluar desc — index 7 masih di dalam objek menimpa
  `state`, di luar itu UB; batasi 0..6, index 7 opsional terisolasi),
  `emu_ArraysLock`/`emu_ArraysUnlock` (salin 0xE0 utuh dua arah termasuk
  pad sentinel, Lock return vertexPtr hasil salinan; handle null crash —
  jangan), `emu_ArraysGetID` (field GPUresource apa adanya; null crash —
  jangan), `emu_ArraysGetShareResource` (byte global apa adanya,
  termasuk nilai >1 yang di-seed).
- **Parsial — `emu_ArraysSetUseGPU`**: hanya menulis byte
  `useGPUForArrays`; tidak ada reader di slice ini, jadi bukti hanya
  byte global itu sendiri dan bergantung probe dlsym orig. Latih +
  bandingkan byte, jangan claim.
- **Bisa — `emu_ArraysStore` + copy ctor C1/C2**: skipGPU=1 semua
  kombinasi shareVertex: salinan 0xD8 + isCopy=1, state/GPUresource/
  nextGPUArray null, index disalin (GL_UNSIGNED_INT dikonversi ke uint16
  dan indexType **tidak** diperbarui — quirk; tipe lain memcpy
  indexSize), vertex disalin kecuali shareVertex. skipGPU=0:
  sharing=1 → terhubung ke list `curGPUResource` (buat baru bila null,
  referenceCount), tanpa Construct; sharing=0 → Construct producer +
  curGPUResource dibersihkan. Objek hasil di-snapshot ternormalisasi
  lalu dibersihkan lewat `emu_ArraysDelete` sisi yang sama. C1 dan C2
  dipanggil masing-masing sekali (badan sama; bukti duplikat dicatat,
  claim kedua baris hanya bila integrator menerima alias).
- **Bisa — dtor D1/D2 + `emu_ArraysDelete`**: isCopy=0 → tidak melakukan
  apa pun (bahkan tidak unlink — quirk); isCopy=1 → free index/vertex,
  GPUresource refcount turun, nol → ForceDeallocate producer +
  bufferSource di-delete + curPreallocSource dibersihkan bila sama,
  `state` → RQVertexState::Delete producer, unlink dari list
  curGPUResource (head/tengah/tidak ada). D1/D2 dipanggil langsung pada
  objek alokasi adapter lalu memori dibebaskan manual; Delete diuji
  null (no-op) dan objek dari Store. **Jangan** refcount→0 dengan
  bufferSource null: ForceDeallocate(null) men-deref this+0x108, crash
  di kedua sisi bukan bukti.
- **Bisa — `ArrayState::SetupVertexState`**: stride atribut 0 diuji lalu
  semua stride ditimpa vertexStride (quirk; seed stride atribut lain
  non-nol), vertex GPU (sentinel) vs CPU (vertexPtr+size), index dari
  other (null/GPU/CPU, selalu 2 byte/index) vs dari this, return selalu
  false. Semua producer queue + desc di stream.
- **Parsial — `ArrayState::SetupDrawState`**: komputasi flag-nya sendiri
  penuh teramati bila `curShaderStateFlags`/`curEmulatorStateFlags`
  ter-dlsym (texCoord enabled count4/format Short, normal UByte, color
  enabled → bit emulator 0x800000, bone weight/indices count4 vs lain,
  bit 0x180 selalu dibersihkan), tapi ekornya `EmuShader::AssignShader`
  di-gate: seed `curCustomShader` non-null + `RQCaps[0xB]==0` membuat
  AssignShader return segera. Jalur asli (shader closet, lighting,
  compile, GL) slice lain dan tidak dijalankan. Jangan claim.
- **Parsial — `Draw`/`DrawWithIndex` + `emu_ArraysDrawStored`/
  `emu_ArraysDrawStoredSeparate`/`emu_ArraysDrawCurrent`**: cabang
  sharingGPUResource → return segera (stream kosong), indexed vs
  non-indexed, offset GPUresource vs null, DrawWithIndex other null
  (count diabaikan, vertexCount digambar — quirk), handle tertukar di
  DrawStoredSeparate. Stream + flag dibandingkan, tapi mewarisi gate
  AssignShader di atas dan Select shader palsu. Jangan claim kelimanya.
- **Bisa — `emu_ArraysShareResource`**: share=1 hanya menyimpan byte;
  share=0 dengan curGPUResource null / firstArray null / ukuran
  ≤0x4000 (termasuk tepat 0x4000) → tidak Construct, pointer bertahan
  (quirk); ukuran >0x4000 → Construct producer + curGPUResource null.
  Ukuran dihitung GetCurrentSize: atur vertexBuffSize/indexCount node
  palsu untuk menyentuh batas persis.
- **Bisa — `SharedGPUResource::GetCurrentSize`**: list kosong 0, jumlah
  align16(vertexBuffSize)+2·indexCount, node vertexCount=0 tetap
  menyumbang, wrap uint32→int32 negatif dengan nilai besar tanpa deref
  data. List siklik jangan (loop tak berujung).
- **Bisa — `SharedGPUResource::Construct`**: packing back-to-front
  (node pertama offset tertinggi), offset atribut di-rebase, index
  di-reserve walau indexPtr null (indexGPUOffset utuh — quirk), node
  vertexCount=0 dihitung total tapi tidak disalin/direbase (celah nol di
  awal buffer — quirk, sentinel stream membuktikannya), stride atribut
  ditimpa bila atribut0 nol, GPUresource=this, isCopy free index/vertex,
  Update index lalu vertex di stream (isi staging persis), firstArray
  null di akhir; list kosong tetap Update ukuran 0. Buffer GPU sentinel
  pointer cukup (producer). Total ukuran moderat saja: total ≥2^31
  meminta malloc raksasa (quirk, jangan).
- **Bisa — `SharedGPUResource` ctor C2**: curPreallocSource null →
  pool baru 16 pasang Create index/vertex producer di stream (urutan
  interleaved), slot 0 diambil, counter=1, pool jadi curPreallocSource;
  pool ada → slot berikutnya tanpa Create; counter mencapai 16 → pool
  pensiun (curPreallocSource null). referenceCount/firstArray **tidak**
  diinisialisasi (seed sentinel, buktikan utuh). Counter sudah 16 →
  baca keluar array, UB, jangan.
- **Bisa — `PreallocatedBuffers::ForceDeallocate`**: numDeallocated naik
  dulu; sama dengan vertexBuffersUsed (indexBuffersUsed tidak dibaca —
  quirk, seed berbeda untuk membuktikan) → purge semua slot non-null
  interleaved index/vertex, argumen diabaikan, return true; tidak sama →
  slot yang sama dengan argumen di-Delete producer + null, return false,
  termasuk argumen null yang cocok dengan slot null (Delete(nullptr)
  terantre per slot — quirk) dan pointer duplikat di dua slot (Delete
  dua kali). Sesudah purge counter terus naik, panggilan berikut tidak
  purge lagi.

## 6. Rencana case (urutan integrasi disarankan)

Draft `emu-imm.cpp` mengimplementasikan case 1–4 di bawah (claim hanya
fungsi yang benar-benar dipanggil di draft); case 5–6 dirancang di sini
tapi belum didraftkan.

1. `emuimm_matrices` — 19 claim EmuMatrices. Risiko terendah, mulai di
   sini. Butuh seed Identity rev + 4 stack + curStack.
2. `emuimm_append` — 84 claim: 6 getter + Begin + 74 append +
   GLTypeToRQ + ColorMaterial + ShutdownImm. Skrip snapshot per langkah
   (§5), tabel per signature agar 74 append tidak ditulis satu-satu.
3. `emuimm_queue` — 1 claim `QueueImmCPUData` (didraftkan).
   `emu_glEndInternal` dilatih tanpa claim (parsial) menyusul di case
   yang sama, termasuk sub-case Flush rewind multiThread=0 bila perekam
   Process siap; bagian EndInternal itu belum didraftkan.
4. `emuimm_impl_state` — claim murni/state ImplArrays: GLDrawModeToRQ,
   ProcessQueue, Reset, Indices, Vertex, VertexAttrib, Lock, Unlock,
   GetID, GetShareResource (10) + Store/C1/C2 skipGPU + Delete/D1/D2
   jalur sederhana + GetCurrentSize. `SetUseGPU` dilatih tanpa claim.
5. `emuimm_impl_queue` — producer: SetupVertexState, ShareResource,
   Construct, SharedGPUResource ctor, ForceDeallocate, Store skipGPU=0,
   Delete jalur GPUresource/state (sisa bisa ImplArrays sampai total 22).
6. `emuimm_draw` — parsial tanpa claim: SetupDrawState, Draw,
   DrawWithIndex, DrawStored, DrawStoredSeparate, DrawCurrent dengan
   gate AssignShader; bukti stream+flag dicatat, ledger tetap reversed.

Setiap case: seed eksplisit kedua sisi, skrip identik, snapshot
ternormalisasi dibandingkan; kegagalan probe global = check gagal keras
dengan nama simbol, bukan skip. Pisahkan case per kelompok state
(imm/matriks/staticState/queue) agar crash satu kelompok tidak
menyembunyikan hasil kelompok lain (fork per case sudah ada).

## 7. Risiko / state global

- **Probe global orig** (§3) adalah risiko nomor satu: tanpa
  `Imm`/`staticState`/stack orig yang bisa di-seed, append/matriks turun
  parsial; tanpa `renderQueue` orig, semua producer tidak bisa; tanpa
  `curShaderStateFlags`, keluarga Draw tidak terbukti. Rev selalu bisa
  lewat `rev_`/stub.
- **Stub rev yang harus di-seed**: `RQMatrix::Identity` (nol), semua
  global eksternal .comm nol (`renderQueue` harus dipasangi queue
  fabrikasi sebelum fungsi producer rev apa pun, `curSelectedShader`,
  `curCustomShader`, `RQCaps`, flags). Lupa satu = crash/diff palsu di
  sisi rev saja.
- **Ctor neutered** (§3): jangan bandingkan nilai awal orig vs rev;
  seed dulu. `GlobalColor` orig mulai (0,0,0,0) .bss dan
  `GlobalColorDirty` true .data — seed eksplisit tetap.
- **Heap**: append campur tipe menulis melewati stride slot — hanya
  buffer pra-alokasi besar; growth hanya se-tipe. Shutdown→append tanpa
  seed capacity=0 crash. `emu_ArraysVertex` isCopy memcpy buffSize
  argumen — batasi ke ukuran buffer tujuan. Copy ctor malloc tak dicek —
  ukuran moderat. Setiap objek Store/Delete dan data Imm punya pemilik
  tunggal per sisi; jangan free pointer sisi lain; snapshot data sesudah
  free dilarang (baca field saja).
- **Tanpa bounds check** (semua UB, jangan diuji sebagai quirk):
  matrix depth keluar 0..7, VertexAttrib index ≥8, counter pool ≥16,
  GetID/Lock/Unlock/DrawStored handle null, list GPU siklik,
  Construct/GetCurrentSize total raksasa yang memicu malloc besar di
  Construct (GetCurrentSize sendiri aman tanpa deref).
- **Hang**: Flush multiThread=1 (semaphore), Process dengan tabel
  command fabrikasi yang tidak memajukan renderPointer, AssignShader
  tanpa gate (InitShaderCache/lighting/compile), Draw dengan
  curSelectedShader null (Select men-deref vtable). Gate/perekam §3 wajib.
- **Urutan dalam case**: Color4 luar-Begin harus sebelum Begin pertama
  bila flag tidak bisa di-seed; sesudah EndInternal flag bersih lagi.
  Skrip yang sama dijalankan ke kedua sisi — jangan selingi panggilan
  yang mengubah state bersama adapter (perekam Select/Process di-reset
  per sisi, rng digenerate di muka).
- **Alias C1/C2, D1/D2**: satu badan, dua baris ledger. Claim keduanya
  hanya bila kedua simbol benar-benar dipanggil; catat bukti duplikat
  agar integrator tidak mengira dua badan terpisah terverifikasi.
- **Float**: matriks expectMem toleransi, imm/GlobalColor memcmp eksak
  (§3). NaN rotate/frustum: NearF menganggap NaN sama; tanda Inf dan
  −0 tetap membedakan lewat expectMem lane float — periksa hasil pertama
  di perangkat sebelum melonggarkan.

## 8. Yang belum terbukti

- BELUM TERBUKTI: daftar probe global §3 resolve di dynsym orig
  (terutama `renderQueue`, `curEmulatorStateFlags`,
  `curShaderStateFlags`, `Imm`, `staticState`, stack matriks).
  Klasifikasi 126 bisa bergantung padanya; yang gagal probe turun kelas
  sesuai catatan per kelompok.
- BELUM TERBUKTI: sub-case Flush rewind multiThread=0 + perekam Process
  berjalan bersih di perangkat (baru dirancang, belum didraftkan).
- BELUM TERBUKTI: gate AssignShader (`curCustomShader` non-null +
  `RQCaps[0xB]==0`) benar-benar return segera di orig maupun rev di
  harness; dibaca dari source reversed EmuShader.cpp, belum dijalankan.
- INFERENSI: nama field queue/global eksternal mengikuti header reversed
  dan proposal rq-texdb; offset yang dipakai adapter (+0x400/+0x418/
  +0x420/+0x428) TERAMATI dari source slice ini sendiri.
- Draft `emu-imm.cpp` hanya syntax-check host; tidak ada hasil perangkat,
  tidak ada fungsi yang naik ke `verified` dari proposal ini.
