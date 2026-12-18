# Proposal A/B — RenderWare `rq-texdb` (worker 9/10)

Status: **DRAFT proposal saja.** Tidak ada file bersama yang diubah,
tidak commit/push, tidak perangkat/ADB, `source/` tidak disentuh.
Draft adapter pendamping: `rq-texdb.cpp` di direktori yang sama
(6 case, 44 simbol slice diklaim, lolos `g++ -fsyntax-only -Wall`
di host; belum di-wire ke `native/tests/`, belum jalan di perangkat).

## 1. Slice persis (dihitung ulang, bukan ±203)

Kriteria: `subsystem=RenderWare`, `status!=verified`,
`source_file_dwarf` diawali `RWMBR/SDK/rq/` atau
`RWMBR/SDK/src/texdb/`, dari `ledger/functions-arm64.csv`
(python `csv`, 2026-12-18).

- **Total: 224 fungsi, semuanya `reversed`** (bukan ±203 seperti
  perkiraan tugas; selisih +21).
- Belum ada satu pun dari 224 yang mangled-nya muncul di
  `device-test/native/tests/*.cpp` (dicek grep semua adapter,
  termasuk `test_rwcore.cpp`/`test_rw2.cpp`) — slice ini utuh
  belum ter-cover adapter.
- Per file DWARF terbesar: `batexdb_runtime.cpp` 36,
  `RQES2Texture.cpp` 30, `RQES2Buffer.cpp` 20, `RQES2Shader.cpp` 20,
  `RenderQueue.h` 19, `batexdb.cpp` 19, `RenderQueue.cpp` 13,
  `RQTexture.cpp` 12, `RQBuffer.cpp` 11, sisanya ≤7 per file
  (23 file total; rincian per fungsi di Lampiran).

## 2. Hasil klasifikasi

| Kategori | Jumlah | Arti |
|---|---:|---|
| **A — bisa A/B langsung** | **133** | Adapter terisolasi ala `test_rwcore`/`test_rw2`: komputasi murni, objek fabrikasi, atau producer yang hanya menulis stream antrean. Tanpa GL context, tanpa file game, tanpa thread. |
| **P — parsial** | **86** | Hanya subset jalur yang aman teramati, atau butuh prasyarat tambahan: EGL context bersama + query state GL (P-GL), file texdb sintetis/cache salinan (P-FILE), atau objek RW nyata (raster/texture). Bukti subset ≠ bukti penuh; jangan naikkan `verified` dari subset saja tanpa keputusan koordinator. |
| **X — tidak bisa** | **5** | Thread graphics, lifecycle global+swap surface, output tak teramati, atau trap yang memang menyimpang. Tetap `reversed` + alasan. |
| Total | **224** | |

Kunci yang membuat 133 bisa: arsitektur RenderQueue terbelah dua.

- **Producer** (`RQTexture/RQBuffer/RQDraw/ES2Shader::Select` dll)
  hanya menulis `{opcode, payload}` ke `renderQueue->mainWorkPointer`
  (+0x420), commit atomik `mainPointer` (+0x418), `Process` hanya
  bila `!multiThread`, `Flush` hanya bila dekat `queueEnd` (+0x400).
  Pasang queue fabrikasi 0x430 byte (`multiThread=1, useMutex=0`,
  `queueEnd` jauh) ke global `renderQueue` kedua sisi → stream
  byte dibandingkan sesudah masking slot pointer `this`/data.
  Ini membuktikan opcode, layout payload, alignment, delta commit,
  `curQueueingCommand` (+0x428), dan side-global — tanpa GL sama
  sekali. Pola ini sudah didraftkan di `rq-texdb.cpp` case
  `producer_stream`.
- **Handler** (`RQ_Command_*`) membaca payload lalu memanggil
  `gl*`. Tanpa context, yang teramati hanya gerak cursor + field
  objek; argumen GL tidak terbukti. Karena itu handler masuk P-GL,
  bukan A — mengklaimnya dari cursor saja akan mengulang kesalahan
  "dispatch stub = bukti perilaku" yang sudah diperingatkan
  `test_rw2.cpp`.

## 3. Kelompok A (133) — desain adapter per subkelompok

### A1. Konversi format murni (11)
`ATCConvertFromDXT1/1A/3/5`, `RQTexture::ConvertToRaw32/16`,
`GetTextureSize`, `GetMipOffset`, `GetMipSize`(RQ), `GetNumComponents`,
`GetMipDimensions`. Input: dimensi 0/1/3/4/5/17/64/255/1024 +
`0x80000000/0xFFFFFFFF` (wrap uint32, clamp PVR signed), format
-2..21 (di luar 0..18), mip 0/1/5/31/32/63 (shift termask 5 bit di
sebagian jalur). Buffer sumber acak + guard byte: quirk
`ConvertToRaw32` 4444/5551 membaca `src[2]` piksel terakhir (1 byte
lewat akhir) — alokasikan +8 byte supaya tidak crash dan byte
guard ikut dibandingkan. DXT1A: alokasi baru 16 B/blok, bandingkan
isi bukan alamat, `free` kedua sisi; dimensi negatif/0 → blok <1,
in-place no-op tapi DXT1A tetap malloc (cek non-null saja).
Convert DXT mendelegasi `ConvertDXTToRaw8888/16` (di luar slice,
murni di kedua lib) — tetap A/B sah, tapi kegagalan di jalur itu
bisa berasal dari fungsi delegasi, catat di triase.

### A2. Texdb lookup/ukuran/parser murni (25)
`TextureListing::{GetTotalSize,GetMipCount,GetMipSize,GetRLESegSize,
GetRQFormat}` (struct 8 B; format GL-style 0x1401..0x8D64 + tak
dikenal; quirk dimensi `raw>1 ? raw+1 : 1`), `TextureDatabaseEntry::
operator==` (packed 0x1F; status termask, affiliate banding
`matchingName`), `EntryIndex::sort` (subtraksi wrap, termasuk
`INT32_MAX-(-1)`), `textureCompare` (seed global `staticOffsets`
kedua sisi; tak pernah 0), `TextureDatabase::LoadEntry` (parser
baris `.txt`: kategori `cat=`, semua `key=value`, quoted token;
objek db fabrikasi 0xA8 + array kategori; **hindari** kategori
tanpa `onfoot=` — `onFootPriority` tak terinisialisasi di asli,
stack garbage tak bisa dibandingkan), `GetPNGFilename`,
`TextureDatabaseRuntime::GetEntry` (hash-only, affiliate restart;
`numHashes=1` satu bucket atau hashOffsets hasil `SortEntries`;
nama hash dihitung via `HashString` kedua sisi — di luar slice,
hanya generator input), `GetDatabaseFor` (seed `loaded`),
`GetDatabase` (seed `loaded`; cabang `"player"`→`UseHiDetailPlayer`
dibandingkan apa adanya), `SortEntries` (lihat risiko qsort §6),
antrean streaming `StreamFullTexture/CancelDeletion/
MarkTexturesAsUnrendered/SetAsRendered/StopStreaming/
QueueForDeletion` (db fabrikasi 0x118, bandingkan isi 4 antrean +
status packed; duplikat tanpa dedupe adalah quirk yang harus
terlihat), `Register/Unregister` (seed `registered`),
`RenderingTextureEntry/CanUnloadTextureEntry` (seed `loaded` +
`pumpHack`; jalur db-null crash adalah input tak valid, dikecualikan
dan dicatat), `SetWriteMode` (seed `isWriteMode`).

### A3. Producer stream (34)
Semua enqueue-only: `RQVertexBuffer::{Create,Update,Set,Set(CPU),
Delete}`, `RQIndexBuffer::{Create,Update,Set,Set(CPU),Delete}`,
`RQVertexState::{Create,Apply,Delete}`, `RQSetDescription`
(seed `cachedDescription`/`bufferChanged`/`curState`),
`RQDrawIndexed/NonIndexed` (shader palsu, vtable slot 6 = stub
pencatat), `RQTexture::{Create,Delete,SetAniso,SetWrap,SetMipMode}`
(seed `selected[4]`, `RQCaps[7]`), `ES2Texture::{UploadMip,Select}`
(stage <4; jalur inline-copy **dan** jalur pointer saat queue
hampir penuh — atur `queueEnd` dekat untuk memaksa marker 0),
`RQRenderTarget::{Create,Create(shared),Select,Delete,Viewport,
Clear}` (seed `selected`), `ES2Shader::{SetBonesConstant,Select}`,
`ES2VectorBinding::Apply` (quirk payload numVals 2/3 tak menulis
`arr[1]` — buffer stream diisi sentinel 0xA5 dulu supaya byte tak
tertulis ikut terbukti), `RQCreateShader/RQDeleteShader`.
Seed tambahan per fungsi: `curBuffer` vertex/index, `curState`,
`bufferChanged`. Objek hasil `Create` dibandingkan field
terdefinisinya (vtable dinormalisasi non-null/identitas slot),
lalu dibebaskan manual (handler delete tidak dijalankan).
Callback `RQVertexBuffer::Set(CPU)` = stub pencatat yang juga
menulis cursor seperti kontrak inferensinya — catat bahwa kontrak
callback itu INFERENSI di source.

### A4. RenderQueue core + handler non-GL (16)
`RenderQueue::{C1,C2,D1,D2,ProcessCommand,Process,Reset}`
(tabel handler diganti stub pencatat di kedua sisi: urutan, payload,
cursor, opcode u16 dengan byte atas diabaikan; ctor: `commandSizes`
+ `commandNames` dibandingkan persis, handler non-null per slot —
identitas per slot bisa diperketat dengan `pair()` per handler,
queue 1 MiB karena `IsLowSpecDevice()=false`, mutex non-null;
dtor men-null-kan start/end), handler murni
`rqVertexBufferCPU/rqIndexBufferCPU` (seed `curCPUBuffer/curCPUSize`,
alignment payload), `rqVertexStateCreate/rqVertexStateApply`
(skip cursor 0xA4/8), `rqVertexStateDelete` (vtable palsu slot 1),
`rqSelectTexture` (seed `activeTextures`, stage <3),
`rqFree/rqCopy`, `RQ_CheckThread` (no-op; hanya membuktikan return).

### A5. Shader source + binding (8)
`RQShader::BuildSource` (sweep 32 bit tunggal + 0 + 0xFFFFFFFF +
300 acak × `RQCaps` 0/1, seed `RQMaxBones`; bandingkan string
pixel/vertex persis — ini juga akan menangkap konflik dedupe
`pixelSrc/vertexSrc` ganda antara `RQShader.cpp` dan
`RQES2ShaderBuilderFree.cpp` yang dicatat di header: di rev,
`BuildSource` me-reset buffernya sendiri sedangkan builder
menulis buffer TU lain, jadi string keluar berpotensi kosong.
Itu temuan source, bukan kegagalan adapter), `strreplace`
(hanya replacement sama-panjang yang aman), 
`GetCompiledShaderWithCode` (cache fabrikasi, first-match),
`ES2Shader::{C2,SetVectorConstant,SetMatrixConstant,
SetColorAttribute}` (objek mentah 0x3F8; bandingkan field
terdefinisi saja — `owns*/flags`/pad tak terinisialisasi quirk;
`aBindings` static di-seed/dibandingkan), `TDBArray<RQCompiledShader>
::~TDBArray`.

### A6. State global kecil + container + dtor murni (39)
`dxtSwizzler_GetNativeFormat` (seed `RQCaps[3,4]`, baca
`NativeFormat`), `SetGlobalColor`, `emu_SetAltRTContrast`
(seed `GlobalColor/GlobalColorDirty/contrastMult/contrastAdd/
usingGrading`; NaN = berubah, -0 = tak berubah),
`RQMatrix::operator*=`, `operator==/!=` RQMatrix,
`RQVertexAttrFormatToGL`, `GLFactorFromRQFactor`,
`GLDepthFuncFromRQ`, `GLWOFromRQ`, `GetGLErrorString`,
`GetES2TargetFormat`, `RQGetVendor/RQGetRenderer` (seed
`rqVendor/rqRenderer`), `ES2InitTextures` (baca `es2TexPool+0x18`),
`ES2ResourceContainer::{C2,D2,PutResource,Cleanup}` (vtable palsu
dengan `DeleteResource` pencatat; eviksi `rand()` — `srand(seed)`
sama sebelum tiap sisi, libc bersama jadi deterministik),
`RQVertexBuffer/RQIndexBuffer::SetSafe` (seed
`curCPUBuffer/curCPUSize/safeCPUBuffer/safeCPUSize`; pertumbuhan
4/3, aliasing sesudahnya; hindari ukuran raksasa wrap),
dtor kosong/deleting murni: `RQVertexBuffer D2`,
`ES2VertexBuffer D0`, `RQIndexBuffer D2`, `ES2IndexBuffer D0`,
`ES2VertexState D0`, `RQVertexState D2`, `RQTexture D2`,
`TextureListingContainer D1/D2` (ownsData true/false),
`TextureDatabase D1/D2/D0` (objek fabrikasi berisi nama/array
malloc — semua ter-free, bandingkan tak crash + array ter-null),
`TDBArray<TextureDatabaseRuntime*>::~`, `TDBArray<RwTexture*>::~`,
`StartTexdbThread/StopTexdbThread/IsLowSpecDevice/GetMaxStorage`
(konstanta/no-op quirk).

## 4. Kelompok P (86)

### P-GL — butuh EGL context bersama (55)
Handler/state/shader/texture yang memanggil `gl*`:
buffer create/update/delete/select (6), `rqSetVertexDescription`,
`rqDrawIndexed/NonIndexed` handler, state handler
(`rqSetWindingOrder/rqEnableBlend/rqEnableDepthRead/
rqEnableDepthWrite/rqSetZBias/rqBlendFunc/rqDepthFunc/es2SetCull/
rqSetCull/rqDisableCull/rqSetAlphaTest`), misc
(`rqInit/rqReadPixels/rqDebugMarker/RQ_CheckError` jalur no-error),
shader (`ES2RQShaderBinding::Setup`, `ES2Shader::{CheckCompile,
InitializeAfterCompile,SetActive,Build,D1,D2,D0}`,
`rqBuildShader/rqSelectShader/rqDeleteShader`),
texture/target (`rqCleanup`, `ES2BindActiveTextures`,
`rqInitTexture/rqDeleteTexture/rqTextureMipMode/rqTextureAniso/
rqTextureWrap/rqTextureMip`, `rqTargetCreate/rqTargetSelect/
rqTargetDelete/rqTargetViewport/rqTargetScissor/rqTargetClear`,
`ES2Texture::{BindActiveTextures,D2,D0}`,
`ES2TextureContainer::DeleteResource`).

Rancangan yang jujur: satu EGL pbuffer/surfaceless context di
adapter, dipakai bergantian orig→rev dengan reset state penuh di
antaranya (bind 0, program 0, viewport/scissor/clear default,
hapus objek GL buatan sisi sebelumnya). Bukti dari query, bukan
dari tidak-crash: `glGetIntegerv` binding/viewport/scissor,
`glIsEnabled`, `glGetTexParameteriv`, `glGetBufferParameteriv` +
`glMapBufferRange`/readback via FBO+`glReadPixels` untuk upload
tekstur, `glGetProgramiv/glGetUniformLocation` relatif (lokasi
absolut boleh beda antar program — bandingkan pola -1/non--1 dan
nilai uniform via `glGetUniformfv`), status compile/link.
ID GL (buffer/texture/program) dinormalisasi non-nol + pola
reuse pool (`es2TexPool` di-seed entri yang sama).
Risiko khusus: format terkompresi (DXT/ATC/PVR/ETC1) mungkin tak
didukung GPU perangkat → `GL_INVALID_ENUM/OPERATION` di kedua sisi
adalah hasil yang sah untuk dibandingkan, tapi upload piksel
sebenarnya tak terbukti; `rqSetAlphaTest` memanggil
`eglGetProcAddress("glAlphaFuncQCOM")` yang bisa null di non-QCOM
→ probe dulu, jalur itu bisa crash asli maupun rev;
`rqInit` membaca `glGetString` (null tanpa context → `strdup(null)`
crash) dan menulis `RQCaps/RQMaxBones/rqVendor/rqRenderer` —
seed/simpan-pulihkan semua; `OS_SystemChip` ikut menentukan caps.
Tanpa EGL, kelompok ini hanya membuktikan parse/cursor/field —
labeli parsial, jangan klaim `verified`.

### P-FILE — butuh file texdb sintetis / salinan cache (17)
`HashFile`, `FileWriteEndian`, `LoadEntries`, `LoadDataFile`,
`LoadThumbs`, `LoadDataOffsets`, `TextureDatabaseRuntime::{Load,
ReloadEntries,LoadFullTexture,FullyLoad}`, `LoadInstance`,
`LoadPNG`, `CreateRaster`, `GetRWTexture`, `GetTexture`,
`UpdateTextureStreaming`, `UpdateStreaming` (sebagian; antrean
kosong + budget bisa fabrikasi, jalur load-nya file).
Format file sudah jelas dari source: `texdb/<name>/<name>.txt`,
`.unc/.dxt/.360/.ps3/.pvr/.etc.tmb`, `.<ext>.dat/.toc`,
`texdb/<name>/src/<entry>.png`; record = listing 8 B +
storedSize + segCount + payload RLE. Jadi file sintetis kecil
(2–3 entry, satu affiliate, satu RLE, satu tanpa RLE) cukup dan
lebih deterministik daripada cache GTASA asli; cache asli boleh
sebagai input tambahan **salinan subset ke external files dir app,
read-only, tidak pernah dimodifikasi** (aturan README device-test).
Dua prasyarat belum terbukti (BELUM TERBUKTI): (1) root path
`OS_FileOpen(area 0, "texdb/...")` di APK tes — apakah relatif ke
cwd, data dir game, atau global yang belum di-set; harus diprobe
dengan file sintetis sebelum mengklaim apa pun, jalur gagal-open
saja yang pasti bisa diuji sekarang. (2) `RwRasterCreate/
RwTextureCreate/TextureAnnihilate` tanpa RW engine terbuka —
`CreateRaster/LoadInstance` juga enqueue `RQTexture::Create/
UploadMip` (stream-nya teramati ala A3), tapi raster-nya sendiri
butuh engine/freelist. `LoadDataOffsets` hanya `writeToc=false`
(menulis `.toc` ke cache dilarang); jalur tulis hanya ke salinan
sintetis milik app. `HashFile` tak memeriksa hasil open — hanya
file yang pasti ada.

### P-SUBSET — subset aman saja (14)
`rqShutdown` (seed strdup; yang teramati hanya tak crash),
`BuildPixelSource/BuildVertexSource` (buffer static `_ZL8pixelSrc/
_ZL9vertexSrc` tak teralamat via dlsym; terbukti tak langsung
lewat `BuildSource` A5 — klaim simbolnya sendiri parsial),
`RenderQueue::Flush/Finish` (jalur `!multiThread` saja; jalur MT
menunggu semaphore graphics thread), `RenderQueue::Kill`
(seed `renderQueue` fabrikasi `multiThread=false` saja),
`CheckForPump` (jendela <34 ms no-op tak teramati; jalur pump =
swap/loading screen), `TextureDatabaseEntry::Delete`
(`refCount!=1` saja), `DeleteTextures` (queue kosong/
`maxTexels=0`/`refCount!=1`), `Unload` (instance null/affiliate),
`TextureDatabaseRuntime::{D1,D2,D0}` (streamFile null, tanpa
detail texture, deletion queue kosong, seed `loaded`),
`ListOverrun` (tanpa output teramati; hanya tak-crash + hash
bucket valid).

## 5. Kelompok X — tidak bisa (5)

| Fungsi | Alasan |
|---|---|
| `GraphicsThread` | Loop thread: `OS_ThreadMakeCurrent`, Process/Flush/Finish semaphore, sleep, `IsAndroidPaused`. Butuh lifecycle thread+GL nyata; menjalankan di fork anak akan menggantung/mengubah global kedua lib. |
| `RenderQueue::Initialize` | Mengalokasi global `renderQueue`, semaphore, meluncurkan `GraphicsThread` (yang lalu memproses `rqInit` GL). Efek samping global+thread tak terisolasi. |
| `RQ_Command_rqSwapBuffers` | `OS_ScreenSwapBuffers` — surface nyata; tak ada yang teramati di harness. |
| `OutputShaderCode` | Satu-satunya efek `OS_DebugOut` per baris; tak bisa diintersep per sisi (panggilan internal), logcat bukan bukti A/B terstruktur. |
| `RQTexture::~RQTexture` D0 | Asli = `brk #1` trap; rev = operator delete (deviasi tercatat di source, kelas abstrak jadi tak terjangkau). Memanggilnya hanya membuktikan deviasi itu, bukan verifikasi. |

## 6. State global, risiko, prasyarat probe

Global yang harus di-seed/disimpan-pulihkan per sisi (nama data
symbol; rev = `rev_` + nama): `renderQueue`, `RQCaps[16]`,
`NativeFormat`, `curMode/cullDisabled/cullEnabled`, `GlobalColor/
GlobalColorDirty/contrastMult/contrastAdd/usingGrading`,
`rqVendor/rqRenderer/RQMaxBones`, `pixelShaders/vertexShaders`,
`es2TexPool`, `formatTable` (hanya dibaca), `activeDesc/
invalidateActiveAttribs/cachedDescription/bufferChanged`,
`_ZN9RQTexture8selectedE`, `_ZN10ES2Texture{16curActiveTexture,
13boundTextures,14activeTextures}E`, `curBuffer/curState` buffer/
state, `curCPUBuffer/curCPUSize/safeCPUBuffer/safeCPUSize` ×2,
`_ZN9ES2Shader{9aBindings,12activeShader}E`,
`_ZN14RQRenderTarget8selectedE`, statics runtime
`registered/loaded/storedTexels/curParentName/detailTextures/
isWriteMode`, `pumpHack`, `staticOffsets`, `RasterExtOffset`.
**Probe pertama sebelum menulis adapter penuh:** pastikan semua
nama itu resolve via `dlsym` di lib asli perangkat. `OrigSym`
hanya fallback ke alamat ledger untuk *fungsi*; data symbol yang
tak diekspor = case harus gagal tercatat, dan kelompok A3/A6 yang
bergantung padanya turun ke P sampai loader diperluas (mis.
base+offset DWARF — tapi hati-hati: RESULTS.md mencatat lib
perangkat `ab39a4ce…` sedangkan source dikunci ke `12527bfd…`,
offset global dari build terkunci belum tentu sama).

Risiko lain:
- **Pad/uninit:** ctor RenderQueue tak menginisialisasi
  `curQueueingCommand`+pad; ES2Shader ctor tak menginisialisasi
  `owns*/flags`; RQTexture `hasMips` pad; binding `isDirty` pad.
  Bandingkan field terdefinisi saja (pola `expectMatDefined`
  test_rwcore), sentinel besar untuk pad yang ikut tercopy.
- **qsort tak stabil** di `SortEntries`: entry se-bucket bisa
  tertukar beda antar lib. Bandingkan `numHashes`, `hashOffsets`,
  kontiguitas bucket, dan multiset entry; urutan persis hanya
  untuk bucket berbeda.
- **Alignment stream:** payload producer tak selalu 8-aligned
  (`RQVertexState::Create` description di offset 28,
  `RQCreateShader` pointer di cursor mentah). Masking pointer di
  draft memindai kelipatan 4 — cukup untuk slot yang memang
  ditulis, tapi verifikasi tak ada false-positive dari data acak
  yang kebetulan sama dengan alamat `this`.
- **Overflow antrean:** `PrepareFor`/reserve memanggil `Flush`
  saat dekat `queueEnd`; dengan queue fabrikasi `multiThread=1`
  Flush menunggu semaphore → gantung. Jaga stream jauh dari
  ujung, kecuali case khusus jalur pointer `UploadMip` yang
  mengatur `queueEnd` tanpa memicu Flush sesudah commit
  (`mainPointer+0x400 > queueEnd` juga memicu Flush — hitung
  persis sebelum menulis case itu).
- **Stage/index tak tercek:** `Select(stage>=4)` menulis lewat
  `selected[4]`, `SetVectorConstant(id>=24)`, handler
  `rqSelectShader` index tak tercek — batasi input valid, quirk
  OOB dicatat bukan diuji.
- **`rand()` bersama:** `PutResource` eviksi memakai libc `rand`
  global proses; `srand` ulang sebelum tiap sisi dan jangan
  selingi panggilan rand lain (termasuk `c.irand` — itu mt19937
  terpisah, aman).
- **Fork per case** sudah mengisolasi crash; global yang diubah
  adapter (renderQueue dll) tetap harus dipulihkan dalam case
  supaya sub-case berikutnya bersih.

## 7. Urutan implementasi yang disarankan

1. Probe data-symbol (§6) — satu case kecil yang hanya resolve
   semua global dan melaporkan yang hilang.
2. A1+A2+A5+A6 murni (draft case 1,2,6 sudah mencakup sebagian
   besar) — tanpa global kecuali seed caps/bones/aBindings.
3. A3+A4 producer/queue (draft case 3,4) sesudah probe lolos.
4. P-SUBSET yang murah, dilabeli parsial di nama case.
5. P-GL dengan EGL context bersama (keputusan koordinator:
   infrastruktur baru di harness, dipakai juga slice RenderWare
   lain), lalu P-FILE dengan texdb sintetis sesudah probe root
   `OS_FileOpen`.
6. X tetap `reversed` + alasan di notes ledger.

Integrasi draft: pindahkan `rq-texdb.cpp` ke
`native/tests/test_rqtexdb.cpp`, sesuaikan include framework
(`../framework.h`), regenerasi `cases.inc` via
`tools/gen_includes.py`, build APK, jalan filter `rqtexdb`.
Draft saat ini mengklaim 44 simbol; sisanya dari 133 A mengikuti
pola yang sama per subkelompok §3.

## Lampiran — klasifikasi per fungsi (224)

Kolom: kategori A/P/X, alamat, ukuran, file DWARF, demangled.
Diurutkan alamat. P-GL/P-FILE/P-SUBSET dirinci di §4.

| Kat | Alamat | Ukuran | File DWARF | Fungsi |
|---|---|---:|---|---|
| A | 0x243AF0 | 56 | RWMBR/SDK/rq/RenderQueue.h | dxtSwizzler_GetNativeFormat() |
| A | 0x248260 | 88 | RWMBR/SDK/rq/RQVector.h | SetGlobalColor(float, float, float, float) |
| A | 0x24E184 | 488 | RWMBR/SDK/rq/RQMatrix.h | RQMatrix::operator*=(RQMatrix const&) |
| A | 0x24FC04 | 164 | RWMBR/SDK/rq/RQVector.h | emu_SetAltRTContrast(float, float, float, float, float, float) |
| A | 0x25FD80 | 332 | RWMBR/SDK/rq/es2/RQES2ATCConversion.cpp | ATCConvertFromDXT1(int, int, void*) |
| A | 0x25FECC | 668 | RWMBR/SDK/rq/es2/RQES2ATCConversion.cpp | ATCConvertFromDXT1A(int, int, void*) |
| A | 0x260168 | 332 | RWMBR/SDK/rq/es2/RQES2ATCConversion.cpp | ATCConvertFromDXT3(int, int, void*) |
| A | 0x2602B4 | 332 | RWMBR/SDK/rq/es2/RQES2ATCConversion.cpp | ATCConvertFromDXT5(int, int, void*) |
| A | 0x260400 | 32 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQVertexAttrFormatToGL(RQVertexAttributeFormat) |
| A | 0x260420 | 276 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQVertexBuffer::Create(void const*, unsigned int) |
| A | 0x260534 | 168 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQVertexBuffer::SetSafe() |
| P-GL | 0x2605DC | 56 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQ_Command_rqVertexBufferCreate(char*&) |
| P-GL | 0x260614 | 68 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqVertexBufferSelect(char*&) |
| P-GL | 0x260658 | 88 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQ_Command_rqVertexBufferUpdate(char*&) |
| A | 0x2606B0 | 64 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqVertexBufferCPU(char*&) |
| P-GL | 0x2606F0 | 80 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQ_Command_rqVertexBufferDelete(char*&) |
| A | 0x260740 | 288 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQIndexBuffer::Create(RQIndexBufferFormat, void const*, unsigned int) |
| A | 0x260860 | 168 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQIndexBuffer::SetSafe() |
| P-GL | 0x260908 | 56 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQ_Command_rqIndexBufferCreate(char*&) |
| P-GL | 0x260940 | 68 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQ_Command_rqIndexBufferSelect(char*&) |
| P-GL | 0x260984 | 88 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQ_Command_rqIndexBufferUpdate(char*&) |
| A | 0x2609DC | 64 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqIndexBufferCPU(char*&) |
| P-GL | 0x260A1C | 80 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQ_Command_rqIndexBufferDelete(char*&) |
| A | 0x260A6C | 344 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQVertexState::Create(RQVertexBuffer*, RQIndexBuffer*, RQVertexBufferDescription*) |
| A | 0x260BC4 | 16 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqVertexStateCreate(char*&) |
| A | 0x260BD4 | 16 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqVertexStateApply(char*&) |
| A | 0x260BE4 | 36 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQ_Command_rqVertexStateDelete(char*&) |
| P-GL | 0x260C08 | 332 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQ_Command_rqSetVertexDescription(char*&) |
| P-GL | 0x260D54 | 660 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQ_Command_rqDrawIndexed(char*&) |
| P-GL | 0x260FE8 | 200 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | RQ_Command_rqDrawNonIndexed(char*&) |
| A | 0x2610B0 | 4 | RWMBR/SDK/rq/RQBuffer.h | RQVertexBuffer::~RQVertexBuffer() |
| A | 0x2610B4 | 4 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | ES2VertexBuffer::~ES2VertexBuffer() |
| A | 0x2610B8 | 4 | RWMBR/SDK/rq/RQBuffer.h | RQIndexBuffer::~RQIndexBuffer() |
| A | 0x2610BC | 4 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | ES2IndexBuffer::~ES2IndexBuffer() |
| A | 0x2610C0 | 4 | RWMBR/SDK/rq/es2/RQES2Buffer.cpp | ES2VertexState::~ES2VertexState() |
| A | 0x2610C4 | 4 | RWMBR/SDK/rq/RQBuffer.h | RQVertexState::~RQVertexState() |
| A | 0x2610C8 | 108 | RWMBR/SDK/rq/es2/RQES2Debug.cpp | GetGLErrorString(unsigned int) |
| P-GL | 0x261134 | 32 | RWMBR/SDK/rq/es2/RQES2Debug.cpp | RQ_CheckError(char const*, char const*, int) |
| P-GL | 0x261154 | 796 | RWMBR/SDK/rq/es2/RQES2Misc.cpp | RQ_Command_rqInit(char*&) |
| P-SUBSET | 0x261470 | 44 | RWMBR/SDK/rq/es2/RQES2Misc.cpp | RQ_Command_rqShutdown(char*&) |
| A | 0x26149C | 16 | RWMBR/SDK/rq/es2/RQES2Misc.cpp | RQGetVendor() |
| A | 0x2614AC | 16 | RWMBR/SDK/rq/es2/RQES2Misc.cpp | RQGetRenderer() |
| P-GL | 0x2614BC | 80 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqReadPixels(char*&) |
| X | 0x26150C | 4 | RWMBR/SDK/rq/es2/RQES2Misc.cpp | RQ_Command_rqSwapBuffers(char*&) |
| P-GL | 0x261510 | 12 | RWMBR/SDK/rq/es2/RQES2Misc.cpp | RQ_Command_rqDebugMarker(char*&) |
| P-GL | 0x26151C | 44 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | ES2RQShaderBinding::Setup(unsigned int, char const*) |
| A | 0x261548 | 84 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | GetCompiledShaderWithCode(char const*, TDBArray<RQCompiledShader>&) |
| X | 0x26159C | 260 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | OutputShaderCode(char const*) |
| P-GL | 0x2616A0 | 324 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | ES2Shader::CheckCompile(unsigned int, unsigned int, char const*) |
| P-GL | 0x2617E4 | 832 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | ES2Shader::InitializeAfterCompile() |
| P-GL | 0x261B24 | 72 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | ES2Shader::SetActive() |
| P-GL | 0x261B6C | 124 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | ES2Shader::~ES2Shader() |
| P-GL | 0x261B6C | 124 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | ES2Shader::~ES2Shader() |
| P-GL | 0x261BE8 | 120 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | ES2Shader::~ES2Shader() |
| P-GL | 0x261C60 | 1304 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | ES2Shader::Build(char const*, char const*) |
| A | 0x262178 | 472 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | ES2Shader::SetVectorConstant(RQShaderVectorConstantID, float const*, int) |
| A | 0x262350 | 28 | RWMBR/SDK/rq/es2/RQES2.h | ES2Shader::SetColorAttribute(float const*) |
| A | 0x26236C | 132 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | ES2Shader::SetMatrixConstant(RQShaderMatrixConstantID, float const*) |
| A | 0x2623F0 | 416 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | ES2Shader::SetBonesConstant(int, float const*) |
| A | 0x262590 | 1292 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | ES2Shader::Select() |
| A | 0x262A9C | 312 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | RQCreateShader(char const*, char const*, unsigned int) |
| A | 0x262BD4 | 208 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | RQDeleteShader(RQShader*) |
| A | 0x262CA4 | 100 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | strreplace(char*, char const*, char const*) |
| P-GL | 0x262D08 | 368 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | RQ_Command_rqBuildShader(char*&) |
| P-GL | 0x262E78 | 680 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | RQ_Command_rqSelectShader(char*&) |
| P-GL | 0x263120 | 36 | RWMBR/SDK/rq/es2/RQES2Shader.cpp | RQ_Command_rqDeleteShader(char*&) |
| A | 0x263144 | 52 | RWMBR/SDK/src/texdb/batexdb.h | TDBArray<RQCompiledShader>::~TDBArray() |
| A | 0x263178 | 472 | RWMBR/SDK/rq/es2/RQES2.h | ES2VectorBinding::Apply(unsigned int) |
| A | 0x263350 | 712 | RWMBR/SDK/rq/es2/RQES2.h | ES2Shader::ES2Shader() |
| P-SUBSET | 0x263618 | 1956 | RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp | BuildPixelSource(unsigned int) |
| P-SUBSET | 0x263DBC | 3728 | RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp | BuildVertexSource(unsigned int) |
| A | 0x264C4C | 100 | RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp | RQShader::BuildSource(unsigned int, char const**, char const**) |
| A | 0x264CB0 | 32 | RWMBR/SDK/rq/es2/RQES2State.cpp | GLFactorFromRQFactor(RQBlendFactor) |
| A | 0x264CD0 | 24 | RWMBR/SDK/rq/es2/RQES2State.cpp | GLDepthFuncFromRQ(RQDepthFunc) |
| A | 0x264CE8 | 28 | RWMBR/SDK/rq/es2/RQES2State.cpp | GLWOFromRQ(RQWindingOrder) |
| P-GL | 0x264D04 | 44 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqSetWindingOrder(char*&) |
| P-GL | 0x264D30 | 28 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqEnableBlend(char*&) |
| P-GL | 0x264D4C | 28 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqEnableDepthRead(char*&) |
| P-GL | 0x264D68 | 32 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqEnableDepthWrite(char*&) |
| P-GL | 0x264D88 | 28 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqSetZBias(char*&) |
| P-GL | 0x264DA4 | 184 | RWMBR/SDK/rq/es2/RQES2State.cpp | RQ_Command_rqBlendFunc(char*&) |
| P-GL | 0x264E5C | 36 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqDepthFunc(char*&) |
| P-GL | 0x264E80 | 188 | RWMBR/SDK/rq/es2/RQES2State.cpp | es2SetCull(RQCullMode) |
| P-GL | 0x264F3C | 20 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqSetCull(char*&) |
| P-GL | 0x264F50 | 76 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqDisableCull(char*&) |
| P-GL | 0x264F9C | 216 | RWMBR/SDK/rq/es2/RQES2State.cpp | RQ_Command_rqSetAlphaTest(char*&) |
| A | 0x26515C | 420 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | ES2ResourceContainer::PutResource(unsigned int, unsigned int) |
| A | 0x265300 | 104 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | ES2ResourceContainer::Cleanup() |
| A | 0x265368 | 28 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | ES2ResourceContainer::ES2ResourceContainer(unsigned int) |
| A | 0x265384 | 48 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | ES2InitTextures() |
| P-GL | 0x2653B4 | 108 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQ_Command_rqCleanup(char*&) |
| A | 0x265420 | 20 | RWMBR/SDK/rq/RQRenderTarget.h | GetES2TargetFormat(RQRenderTarget*) |
| P-GL | 0x265434 | 4 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | ES2BindActiveTextures() |
| A | 0x265438 | 300 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQTexture::Create(RQTextureFormat, unsigned int, unsigned int, bool) |
| A | 0x265564 | 280 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQTexture::Delete(RQTexture*) |
| P-GL | 0x26567C | 400 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQ_Command_rqInitTexture(char*&) |
| P-GL | 0x26580C | 36 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQ_Command_rqDeleteTexture(char*&) |
| A | 0x265830 | 48 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqSelectTexture(char*&) |
| P-GL | 0x265860 | 220 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQ_Command_rqTextureMipMode(char*&) |
| P-GL | 0x26593C | 172 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQ_Command_rqTextureAniso(char*&) |
| P-GL | 0x2659E8 | 236 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQ_Command_rqTextureWrap(char*&) |
| P-GL | 0x265AD4 | 692 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQ_Command_rqTextureMip(char*&) |
| A | 0x265D88 | 332 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQRenderTarget::Create(unsigned int, unsigned int, RQTargetColorType, RQTargetDepthType) |
| A | 0x265ED4 | 336 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQRenderTarget::Create(unsigned int, unsigned int, RQTargetColorType, RQRenderTarget*) |
| A | 0x266024 | 556 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQRenderTarget::Select(RQRenderTarget*, bool) |
| A | 0x266250 | 424 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQRenderTarget::Delete(RQRenderTarget*) |
| P-GL | 0x2663F8 | 676 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQ_Command_rqTargetCreate(char*&) |
| P-GL | 0x26669C | 168 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQ_Command_rqTargetSelect(char*&) |
| P-GL | 0x266744 | 112 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQ_Command_rqTargetDelete(char*&) |
| P-GL | 0x2667B4 | 60 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqTargetViewport(char*&) |
| P-GL | 0x2667F0 | 176 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQ_Command_rqTargetScissor(char*&) |
| P-GL | 0x2668A0 | 248 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | RQ_Command_rqTargetClear(char*&) |
| A | 0x266998 | 68 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | ES2ResourceContainer::~ES2ResourceContainer() |
| P-GL | 0x2669DC | 256 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | ES2Texture::BindActiveTextures() |
| P-GL | 0x266ADC | 40 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | ES2TextureContainer::DeleteResource(unsigned int) |
| P-GL | 0x266B04 | 288 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | ES2Texture::~ES2Texture() |
| P-GL | 0x266C24 | 36 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | ES2Texture::~ES2Texture() |
| A | 0x266C48 | 600 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | ES2Texture::UploadMip(unsigned int, void const*) |
| A | 0x266EA0 | 244 | RWMBR/SDK/rq/es2/RQES2Texture.cpp | ES2Texture::Select(unsigned int) |
| A | 0x266F94 | 1784 | RWMBR/SDK/rq/RenderQueue.cpp | RenderQueue::RenderQueue() |
| A | 0x266F94 | 1784 | RWMBR/SDK/rq/RenderQueue.cpp | RenderQueue::RenderQueue() |
| A | 0x26768C | 20 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqFree(char*&) |
| A | 0x2676A0 | 48 | RWMBR/SDK/rq/RenderQueue.h | RQ_Command_rqCopy(char*&) |
| A | 0x2676D0 | 48 | RWMBR/SDK/rq/RenderQueue.cpp | RenderQueue::~RenderQueue() |
| A | 0x2676D0 | 48 | RWMBR/SDK/rq/RenderQueue.cpp | RenderQueue::~RenderQueue() |
| A | 0x267700 | 48 | RWMBR/SDK/rq/RenderQueue.cpp | RenderQueue::ProcessCommand(char*) |
| A | 0x267730 | 164 | RWMBR/SDK/rq/RenderQueue.cpp | RenderQueue::Reset() |
| A | 0x2677D4 | 164 | RWMBR/SDK/rq/RenderQueue.cpp | RenderQueue::Process() |
| P-SUBSET | 0x267878 | 204 | RWMBR/SDK/rq/RenderQueue.cpp | RenderQueue::Flush() |
| P-SUBSET | 0x267944 | 36 | RWMBR/SDK/rq/RenderQueue.cpp | RenderQueue::Finish() |
| X | 0x267968 | 732 | RWMBR/SDK/rq/RenderQueue.cpp | GraphicsThread(void*) |
| X | 0x267C44 | 144 | RWMBR/SDK/rq/RenderQueue.cpp | RenderQueue::Initialize() |
| P-SUBSET | 0x267CD4 | 132 | RWMBR/SDK/rq/RenderQueue.cpp | RenderQueue::Kill() |
| A | 0x267D58 | 4 | RWMBR/SDK/rq/RenderQueue.cpp | RQ_CheckThread() |
| A | 0x267D5C | 364 | RWMBR/SDK/rq/RQBuffer.cpp | RQVertexBuffer::Update(void const*, unsigned int) |
| A | 0x267EC8 | 272 | RWMBR/SDK/rq/RQBuffer.cpp | RQVertexBuffer::Set(RQVertexBuffer*) |
| A | 0x267FD8 | 284 | RWMBR/SDK/rq/RQBuffer.cpp | RQVertexState::Apply(RQVertexState*) |
| A | 0x2680F4 | 564 | RWMBR/SDK/rq/RQBuffer.cpp | RQVertexBuffer::Set(void const*, unsigned int, void (*)()) |
| A | 0x268328 | 408 | RWMBR/SDK/rq/RQBuffer.cpp | RQVertexBuffer::Delete(RQVertexBuffer*) |
| A | 0x2684C0 | 388 | RWMBR/SDK/rq/RQBuffer.cpp | RQIndexBuffer::Update(void const*, unsigned int) |
| A | 0x268644 | 260 | RWMBR/SDK/rq/RQBuffer.cpp | RQIndexBuffer::Set(RQIndexBuffer*) |
| A | 0x268748 | 564 | RWMBR/SDK/rq/RQBuffer.cpp | RQIndexBuffer::Set(void const*, unsigned int) |
| A | 0x26897C | 412 | RWMBR/SDK/rq/RQBuffer.cpp | RQIndexBuffer::Delete(RQIndexBuffer*) |
| A | 0x268B18 | 332 | RWMBR/SDK/rq/RQBuffer.cpp | RQSetDescription(RQVertexBufferDescription const&) |
| A | 0x268C64 | 240 | RWMBR/SDK/rq/RQBuffer.cpp | RQVertexState::Delete(RQVertexState*) |
| A | 0x268D54 | 292 | RWMBR/SDK/rq/RQDraw.cpp | RQDrawIndexed(RQShader*, RQDrawMode, unsigned int, void*) |
| A | 0x268E78 | 292 | RWMBR/SDK/rq/RQDraw.cpp | RQDrawNonIndexed(RQShader*, RQDrawMode, unsigned int, unsigned int) |
| A | 0x268F9C | 32 | RWMBR/SDK/rq/RQMath.cpp | operator==(RQMatrix const&, RQMatrix const&) |
| A | 0x268FBC | 32 | RWMBR/SDK/rq/RQMath.cpp | operator!=(RQMatrix const&, RQMatrix const&) |
| A | 0x268FDC | 264 | RWMBR/SDK/rq/RQTexture.cpp | RQTexture::SetAniso(RQAnisoMode) |
| A | 0x2690E4 | 292 | RWMBR/SDK/rq/RQTexture.cpp | RQTexture::SetWrap(RQWrapMode, RQWrapMode) |
| A | 0x269208 | 264 | RWMBR/SDK/rq/RQTexture.cpp | RQTexture::SetMipMode(RQMipMode) |
| A | 0x269310 | 188 | RWMBR/SDK/rq/RQTexture.cpp | RQTexture::GetMipDimensions(unsigned int, int&, int&) const |
| A | 0x2693CC | 216 | RWMBR/SDK/rq/RQTexture.cpp | RQTexture::GetTextureSize(unsigned int, unsigned int, RQTextureFormat) |
| A | 0x2694A4 | 304 | RWMBR/SDK/rq/RQTexture.cpp | RQTexture::GetMipOffset(unsigned int, unsigned int, RQTextureFormat, unsigned int) |
| A | 0x2695D4 | 304 | RWMBR/SDK/rq/RQTexture.cpp | RQTexture::GetMipSize(unsigned int) const |
| A | 0x269704 | 36 | RWMBR/SDK/rq/RQTexture.cpp | RQTexture::GetNumComponents() const |
| A | 0x269728 | 280 | RWMBR/SDK/rq/RQTexture.cpp | RQRenderTarget::Viewport(int, int, unsigned int, unsigned int) |
| A | 0x269840 | 300 | RWMBR/SDK/rq/RQTexture.cpp | RQRenderTarget::Clear(unsigned int, float*, float, int) |
| A | 0x26996C | 1684 | RWMBR/SDK/rq/RQTexture.cpp | RQTexture::ConvertToRaw32(unsigned char*, unsigned char*, unsigned int, unsigned int, RQTextureFormat) |
| A | 0x26A000 | 704 | RWMBR/SDK/rq/RQTexture.cpp | RQTexture::ConvertToRaw16(unsigned char*, unsigned char*, unsigned int, unsigned int, RQTextureFormat) |
| A | 0x26B2C0 | 4 | RWMBR/SDK/rq/RQTexture.h | RQTexture::~RQTexture() |
| X | 0x26B2C4 | 4 | RWMBR/SDK/rq/RQTexture.h | RQTexture::~RQTexture() |
| P-FILE | 0x282F90 | 160 | RWMBR/SDK/src/texdb/batexdb.cpp | HashFile(char const*) |
| P-FILE | 0x2830F8 | 192 | RWMBR/SDK/src/texdb/batexdb.cpp | FileWriteEndian(void*, unsigned char*, unsigned int, unsigned int) |
| A | 0x2831B8 | 148 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureDatabaseEntry::operator==(TextureDatabaseEntry const&) const |
| A | 0x28324C | 520 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureListing::GetTotalSize() const |
| A | 0x283454 | 84 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureListing::GetMipCount() const |
| A | 0x2834A8 | 380 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureListing::GetMipSize(unsigned int) const |
| A | 0x283624 | 128 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureListing::GetRLESegSize() const |
| A | 0x2836A4 | 304 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureListing::GetRQFormat() const |
| A | 0x2837D4 | 52 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureListingContainer::~TextureListingContainer() |
| A | 0x2837D4 | 52 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureListingContainer::~TextureListingContainer() |
| A | 0x283808 | 436 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureDatabase::~TextureDatabase() |
| A | 0x283808 | 436 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureDatabase::~TextureDatabase() |
| A | 0x2839BC | 36 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureDatabase::~TextureDatabase() |
| A | 0x2839E0 | 2084 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureDatabase::LoadEntry(char*, bool) |
| P-FILE | 0x284204 | 944 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureDatabase::LoadEntries(bool, bool) |
| P-FILE | 0x2845B4 | 1256 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureDatabase::LoadDataFile(char const*, TDBArray<TextureListingContainer>&) |
| P-FILE | 0x284A9C | 244 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureDatabase::LoadThumbs(TextureDatabaseFormat, bool) |
| A | 0x284B90 | 40 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureDatabase::GetPNGFilename(char*, char const*) |
| P-FILE | 0x284BB8 | 1392 | RWMBR/SDK/src/texdb/batexdb.cpp | TextureDatabase::LoadDataOffsets(TextureDatabaseFormat, TDBArray<unsigned int>&, void*&, bool) |
| A | 0x285128 | 4 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | StartTexdbThread() |
| A | 0x28512C | 4 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | StopTexdbThread() |
| A | 0x285130 | 8 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | IsLowSpecDevice() |
| A | 0x285138 | 8 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | GetMaxStorage() |
| P-SUBSET | 0x285140 | 156 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | CheckForPump() |
| P-FILE | 0x2851DC | 532 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureListingContainer::CreateRaster(TextureDatabaseEntry const&) const |
| P-FILE | 0x2853F0 | 292 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseEntry::LoadInstance(TextureListingContainer const&) |
| P-FILE | 0x285514 | 184 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseEntry::LoadPNG(char const*) |
| P-SUBSET | 0x2855CC | 100 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseEntry::Delete() |
| A | 0x285630 | 224 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::GetEntry(char const*, bool&) |
| P-FILE | 0x285710 | 284 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::GetRWTexture(int) |
| P-FILE | 0x28582C | 804 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::LoadFullTexture(unsigned int) |
| A | 0x285B50 | 380 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::StreamFullTexture(unsigned int) |
| A | 0x285CCC | 76 | RWMBR/SDK/src/texdb/batexdb.h | TextureDatabaseRuntime::CancelDeletion(unsigned int) |
| P-FILE | 0x285D18 | 164 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::FullyLoad() |
| P-FILE | 0x285DBC | 664 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::UpdateStreaming(float, bool) |
| P-SUBSET | 0x286054 | 244 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::DeleteTextures(unsigned int) |
| P-FILE | 0x286148 | 240 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::UpdateTextureStreaming(unsigned int, unsigned int) |
| A | 0x286238 | 256 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::MarkTexturesAsUnrendered() |
| A | 0x286338 | 40 | RWMBR/SDK/src/texdb/batexdb.h | textureCompare(void const*, void const*) |
| A | 0x286360 | 236 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::SetAsRendered(unsigned int) |
| A | 0x28644C | 236 | RWMBR/SDK/src/texdb/batexdb.h | TextureDatabaseRuntime::StopStreaming(unsigned int) |
| A | 0x286538 | 160 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::QueueForDeletion(unsigned int) |
| A | 0x2865D8 | 204 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::Register(TextureDatabaseRuntime*) |
| A | 0x2866A4 | 116 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::Unregister(TextureDatabaseRuntime*) |
| P-FILE | 0x286718 | 644 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::GetTexture(char const*) |
| A | 0x28699C | 136 | RWMBR/SDK/src/texdb/batexdb.h | TextureDatabaseRuntime::GetDatabaseFor(TextureDatabaseEntry*, unsigned int*) |
| A | 0x286A24 | 160 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::RenderingTextureEntry(TextureDatabaseEntry*) |
| A | 0x286AC4 | 544 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::CanUnloadTextureEntry(TextureDatabaseEntry*) |
| A | 0x286CE4 | 20 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::SetWriteMode(bool) |
| A | 0x286CF8 | 1592 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::SortEntries(bool) |
| P-FILE | 0x287330 | 524 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::ReloadEntries() |
| P-SUBSET | 0x28753C | 444 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::~TextureDatabaseRuntime() |
| P-SUBSET | 0x28753C | 444 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::~TextureDatabaseRuntime() |
| P-SUBSET | 0x2876F8 | 36 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::~TextureDatabaseRuntime() |
| P-FILE | 0x28771C | 888 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::Load(char const*, bool, TextureDatabaseFormat) |
| P-SUBSET | 0x287A94 | 96 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::Unload() |
| A | 0x287AF4 | 152 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::GetDatabase(char const*) |
| P-SUBSET | 0x287B8C | 288 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | TextureDatabaseRuntime::ListOverrun() |
| A | 0x287CAC | 52 | RWMBR/SDK/src/texdb/batexdb.h | TDBArray<TextureDatabaseRuntime*>::~TDBArray() |
| A | 0x287CE0 | 52 | RWMBR/SDK/src/texdb/batexdb.h | TDBArray<RwTexture*>::~TDBArray() |
| A | 0x287D14 | 16 | RWMBR/SDK/src/texdb/batexdb_runtime.cpp | EntryIndex::sort(void const*, void const*) |
