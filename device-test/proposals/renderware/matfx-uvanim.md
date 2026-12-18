# Proposal A/B device-test — RenderWare matfx + uvanim (worker 5/10)

Status: DRAFT proposal. Belum diintegrasikan, belum dijalankan di perangkat.
Semua klaim layout/perilaku di bawah TERAMATI dari header/source reversed
(`source/game/Renderer/{RpMatFx,MultiTex,MultiTexEffect,EffectPipesMBR}.{h,cpp}`,
`source/game/Animation/{RpUvAnim,UvAnimLinear,UvAnimParam,UvAnimStdKey}.{h,cpp}`)
dan pola adapter `device-test/native/tests/test_rw2.cpp` + `test_rwcore.cpp`,
kecuali ditandai INFERENSI / BELUM TERBUKTI.

## 1. Slice (dihitung via python csv dari ledger/functions-arm64.csv)

Filter: `subsystem=RenderWare AND status!=verified AND
source_file_dwarf startswith RWMBR/SDK/plugin/matfx/ atau .../uvanim/`.

**Total 164 fungsi, semuanya status `reversed`, class kosong semua.**

| DWARF file | n | source reversed |
|---|---:|---|
| matfx/rpmatfx.cpp | 57 | Renderer/RpMatFx.cpp |
| matfx/multiTexEffect.cpp | 29 | Renderer/MultiTexEffect.cpp |
| matfx/multiTex.cpp | 21 | Renderer/MultiTex.cpp |
| matfx/mbr/effectPipesMBR.cpp | 14 | Renderer/EffectPipesMBR.cpp |
| uvanim/rpuvanim.cpp | 27 | Animation/RpUvAnim.cpp |
| uvanim/linear.cpp | 6 | Animation/UvAnimLinear.cpp |
| uvanim/param.cpp | 6 | Animation/UvAnimParam.cpp |
| uvanim/stdkey.cpp | 4 | Animation/UvAnimStdKey.cpp |

43 dari 164 adalah TU-static (mangled `_ZL*`): 4 render effectPipesMBR,
8 multiTex, 21 rpmatfx, 10 rpuvanim. Sesuai aturan test_rw2.cpp
("TU-static symbols are never claimed"), statik **tidak boleh** masuk
daftar claim DT_TEST; hanya bisa dilatih tidak langsung lewat callback
registry / caller publiknya. Itu alasan utama kategori "parsial" besar.

## 2. Ringkasan klasifikasi

Definisi:
- **Bisa-A/B** — non-statik, bisa dipanggil langsung `c.pair(mangled)`
  dengan struktur sintetis / engine fabrikasi pola rw2, jalur utama
  ter-cover, layak claim verified bila lulus.
- **Parsial** — bisa dilatih tapi tidak layak claim: statik tidak
  langsung, hanya jalur gagal/trivial/dispatch, atau butuh modul slice
  lain (p2 pipeline, raster/image nyata, filesystem).
- **Tidak bisa** — butuh GL/render-queue/emu nyata; di harness fabrikasi
  akan crash atau tidak bermakna.

| File | Bisa | Parsial | Tidak | Total |
|---|---:|---:|---:|---:|
| effectPipesMBR.cpp | 4 | 5 | 5 | 14 |
| multiTex.cpp | 13 | 8 | 0 | 21 |
| multiTexEffect.cpp | 27 | 2 | 0 | 29 |
| rpmatfx.cpp | 33 | 24 | 0 | 57 |
| rpuvanim.cpp | 17 | 10 | 0 | 27 |
| linear.cpp | 6 | 0 | 0 | 6 |
| param.cpp | 6 | 0 | 0 | 6 |
| stdkey.cpp | 4 | 0 | 0 | 4 |
| **Total** | **110** | **49** | **5** | **164** |

Tidak ada fungsi di slice ini yang butuh clump/geometry nyata secara
langsung. Atomic/world-sector cukup buffer palsu (lihat §4); jalur
clone/stream atomic/world-sector yang butuh lifecycle objek nyata hanya
untuk melatih statiknya (parsial).

## 3. Fondasi bersama (pola rw2, wajib diekstrak / diduplikasi)

`openEngine`/`Side`/`memStream*` di test_rw2.cpp ada di anonymous
namespace TU itu — tidak bisa dipakai ulang dari file test baru.
Integrator harus mengekstrak helper engine-fabrikasi ke header bersama
atau menduplikasinya (draft .cpp di folder ini menduplikasi versi ringkas).
Isi minimum per sisi (orig/rev terpisah, `RwEngineInstance` per sisi):

- Blok RwGlobals fabrikasi 0x1000; memoryFuncs +0x248..+0x260 = libc,
  freeListAlloc/Free +0x268/+0x270 = simbol sisi itu sendiri.
- `_rwMemoryOpen`, `_rwErrorOpen`, `_rwVectorOpen` (tabel sqrt),
  `_rwMatrixOpen` (multFn — wajib untuk param Apply/DataInit,
  ApplyUpdate, RwMatrixTransform PRECONCAT), `_rwStringOpen`
  (string fn table +0x1E0..+0x220 dipakai multiTexEffect),
  `_rwFileSystemOpen` lalu timpa fileFuncs dengan libc (pola rw2),
  `_rwPluginRegistryOpen`.
- Modul dibuka per case dengan offset tetap ala `ModOff` rw2
  (stream 0x470, texture 0x490, raster 0x740, material 0x810, dst).
- **Urutan registrasi plugin sebelum modul dibuka**: entry freelist
  RpMaterial (0x28 + ekstensi) dihitung saat `_rpMaterialOpen`, jadi
  semua `*PluginAttach`/`_rpMaterialRegisterMultiTexturePlugin` harus
  jalan sebelum open material. Sama untuk atomic/world-sector.
- Loader fork per case (loader.cpp), jadi registry/global bersih tiap
  case; tapi di dalam satu case `run(orig)` lalu `run(rev)` berurutan —
  jangan registrasi dua kali di sisi yang sama, reset log adapter.
- Global per sisi diakses via `c.origFn/revFn("<nama>")` (rev_ prefix
  otomatis): `MatFXInfo`, `MatFXMaterialDataOffset`, `RegEntries`,
  `_rpMultiTextureModule`, `RpUVAnimMaterialGlobals`, `rpUVAnimModule`,
  `_rpUVAnimDictSchema`, `_rpUVAnimLinearInterpolatorInfo`,
  `_rpUVAnimParamInterpolatorInfo`, `_rpMatFXOpenGL{EnvMap,BumpMap,Dual,UVAnim}Render`,
  `engineTKList` (untuk InitObject, lihat §5).

### Jebakan urutan open (penting)

`_rwPluginRegistryInitObject(&engineTKList, eng)` memanggil callback
open **semua** engine plugin yang terdaftar. `MatFXOpen` (statik)
memanggil `_rpMatFXPipelinesCreate` → `RxPipelineCreate` → PipeGlobals
modul p2 yang tidak dibuka di harness ini → crash/UB. Jadi:

1. Attach uvanim + multitex dulu, `InitObject` (menjalankan
   `UVAnimOpen`: freelist customData + RtDictSchemaInit + register
   2 interpolation scheme; dan `MultiTextureOpen` → `_rpMTEffectOpen`).
2. Baru `RpMatFXPluginAttach` (registrasi saja, aman).
3. `MatFXOpen` **tidak pernah** dipanggil; sebagai gantinya pasang
   manual per sisi: `MatFXInfo.MaterialData =
   RwFreeListCreateAndPreallocateSpace(0x58, blockSize, 4, prealloc,
   &storagePalsu)` dan `MatFXInfo.numInstances = 1`. Semua akses
   material MatFX hanya butuh freelist itu + `MatFXMaterialDataOffset`.
4. Buka modul material/atomic/world-sector sesudah semua attach.

`DeInitObject` di akhir case juga berbahaya simetris (`MatFXClose`
menghancurkan freelist tiap close + PipelinesDestroy); lewati, atau
panggil hanya di case yang memang menguji close uvanim/multitex
sebelum matfx di-attach. Case terpisah per plugin lebih aman.

## 4. Konstruksi struktur sintetis

### RpMaterial + ekstensi MatFX (rpmatfx)
- Nyata: `RpMaterialCreate()` sesudah attach+open; konstruktor plugin
  mengosongkan slot di `mat + MatFXMaterialDataOffset` (pointer ke
  `rpMatFXMaterialData` 0x58: `data[2]` 0x28/slot {union 0x00, flag
  0x20}, `flags` 0x50). `RpMatFXMaterialSetEffects` mengalokasi blok
  dari freelist manual di atas.
- Palsu (untuk getter/quirk SlotFast): buffer material 0x28+offset+8,
  poke pointer ke blok `rpMatFXMaterialData` 0x58 buatan adapter dengan
  flag/union diisi tangan. Ini satu-satunya cara menguji slot yang
  tidak konsisten (mis. data[0].flag != tipe yang diminta → SlotFast
  membaca slot 1 membabi buta) tanpa crash. Bandingkan field terdefinisi
  saja; pad 0x24/0x54 jangan dibandingkan.
- Texture: `RwTextureCreate(dummyRaster)` pola rw2 (raster 0x48 nol,
  cType +0x2C). Layout texture: raster 0x00, name[32] 0x20, mask 0x40,
  filterAddressing 0x60, refCount 0x64. Perhatikan refcount dance:
  StoreTexture ref++ baru lalu destroy lama; setter env/dual tidak
  men-destroy argumen sesudahnya (net +1), jalur stream/copy destroy
  lagi (net 0). Adapter harus menghitung refCount eksplisit per langkah
  dan men-destroy sisa di akhir agar tidak double-free antar segmen.
- Frame: pointer palsu non-null cukup (hanya disimpan/dibandingkan,
  tidak di-deref oleh accessor MatFX). Matrix UV: buffer 0x40 pola rwcore.

### RpMultiTexture (multiTex)
- `RpMaterialCreateMultiTexture(mat, platform, numTextures)` dengan
  platform 1..8 saja (RegEntries[9]; ID ES2 10..13 overrun ke
  `_rpMultiTextureModule` — jangan diuji, itu UB bukan quirk yang aman).
  Register dulu: `_rpMaterialRegisterMultiTexturePlugin(2, pluginID,
  extensionSize)` mis. extensionSize 0x10 untuk menguji `extension`
  menunjuk tepat sesudah struct 0x68.
- Struct 0x68: regEntry 0x00, numTextures 0x08, textures[8] 0x10,
  coordMap[8] 0x50, effect 0x58, extension 0x60. Index tekstur/coord
  hanya 0..7 dan numTextures ≤ 8 (tanpa bounds check di aslinya).
- Effect: `RpMTEffectCreateDummy()` (platform 0, refCount 1) cukup
  untuk SetEffect/GetEffect; destroy-nya engine-free biasa.

### RpMTEffect / dict (multiTexEffect)
- Globals di `eng + _rpMultiTextureModule.globalsOffset` (0x30:
  dictList 0x00, currentDict 0x10, pathSize 0x18, path 0x20,
  scratchMem 0x28), terisi oleh `_rpMTEffectOpen` (langsung atau via
  MultiTextureOpen). Tanpa open, Globals() menunjuk offset 0 = awal
  blok engine → korup. Attach multitex wajib sebelum fungsi MTEffect
  apa pun yang menyentuh Globals.
- Effect 0x38 {platformID 0x00, refCount 0x04, name[32] 0x08, dictLink
  0x28}, dict 0x20 {effectList 0x00, dictListLink 0x10}. Buat via
  CreateDummy + poke platformID, atau `_rpMTEffectInit` di buffer
  malloc engine. Untuk stream getSize/write, platform harus terdaftar
  dengan callback palsu perekam (`_rpMTEffectRegisterPlatform`):
  platform 0 / tak terdaftar = callback null dipanggil tanpa cek →
  crash. Callback adapter yang sama dipakai kedua sisi; bedakan sisi
  lewat pointer Side global yang diset sebelum run (callback read harus
  mengalokasi + `_rpMTEffectInit` memakai fungsi sisi yang sedang jalan).
- Normalisasi: urutan list (head-insert), refCount, nama, isi stream
  byte-per-byte; pointer hanya null/non-null/identitas relatif.

### RpUVAnim / RtAnimAnimation / interpolator (uvanim)
- Animasi nyata: `RpUVAnimCreate(name, numNodes≤8, numFrames, duration,
  map, type)` sesudah UVAnimOpen (scheme terdaftar + freelist
  customData). Layout: RtAnimAnimation 0x28 {interpInfo 0x00, numFrames
  0x08, flags 0x0C, duration 0x10, pFrames 0x18, customData 0x20};
  customData 0x44 {name[32] 0x00, nodeToUVChannelMap[8] 0x20, refCount
  0x40}; keyframe anim 0x28 {prevFrame 0x00, time 0x08, data[6] float
  0x0C, pad 0x24}; keyframe interp 0x28 {kf1 0x00, kf2 0x08, data 0x10}.
- Isi frame via `RpUVAnimKeyFrameInit` (selalu return nullptr — quirk)
  atau poke langsung. Poke langsung lebih deterministik untuk
  Interpolate/Blend/Add/MulRecip; ingat quirk layout: linear MulRecip
  dan param Apply membaca data di +0x0C (anim layout) walau diberi
  interp frame — adapter harus mengisi kedua layout dengan sentinel
  berbeda agar pergeseran satu float terlihat, bukan tertutup toleransi.
- Ekstensi material 0x50 di `mat + RpUVAnimMaterialGlobals.engineOffset`
  {uv[2] matrix* 0x00, interp[8] 0x10}. `RpMaterialSetUVAnim` membuat
  interpolator nyata (0x80 + 0x28/node) + matriks uv via
  CreateConsistantMatrices (statik, terlatih tidak langsung).
  `RpMaterialUVAnimApplyUpdate` diakhiri
  `RpMatFXMaterialSetUVTransformMatrices` → butuh slot MatFX material
  yang valid (SetEffects UVTRANSFORM dulu / poke data), jadi case
  ApplyUpdate wajib setup matfx §3 juga. Cabang applyCB ditentukan oleh
  perbandingan pointer dengan fungsi sisi itu sendiri; interpolator
  palsu harus diisi `+0x60` = simbol apply sisi yang sedang jalan,
  `+0x44` interpKeyFrameSize, `+0x4C` numNodes, `+0x00` animation.
- Time setters: pakai interpolator nyata dari SetUVAnim (fake interp
  akan di-deref RtAnimInterpolatorSetCurrentTime/Add/SubAnimTime);
  ekstensi kosong untuk jalur trivial.

### Atomic / world-sector / resEntry (effectPipesMBR + enable/query)
- Buffer palsu cukup: RpAtomic 0xA8 (pipeline +0xA0), RpWorldSector
  0xE8 (pipeline +0xD8), ditambah ruang ekstensi plugin di offset dari
  `RpAtomicGetPluginOffset(0x120)` / world-sector equivalent.
  Enable/Query/Setup hanya menulis int32 flag + pointer pipeline global
  (null selama PipelinesCreate tidak jalan — itu sendiri hasil yang
  dibandingkan).
- AllInOneRenderCB (parsial): RwResEntry 0x30 + header 0x04
  {serial 0x00, numMeshes 0x02} + instanceData[] 0x58 {material 0x48,
  vertexAlpha 0x50, numVertices 0x0C}. Timpa 4 global
  `_rpMatFXOpenGL*Render` per sisi dengan perekam adapter → dispatch
  per effectType (termasuk DUALUVTRANSFORM jatuh ke default, alpha 0
  skip) teramati penuh. Batasi ke vertexAlpha=0, matAlpha=0xFF,
  `_rwOpenGLLightingEnabled=0`, `_rwOpenGLColorMaterialEnabled=0`,
  flags&0x08 agar tidak menyentuh render-state/emu. Cabang lighting
  dan alpha-blend tidak ter-cover → parsial, jangan claim.

## 5. Klasifikasi per file

### effectPipesMBR.cpp — 4 bisa / 5 parsial / 5 tidak
- Bisa: `_rpMatFXPipelineAtomicSetup`, `_rpMatFXPipelineWorldSectorSetup`
  (buffer palsu, pipeline global null), `_rpMatFXSetupDualRenderState`
  (abaikan argumen, return 1; uji null), `RpMatFXGetOpenGLPipeline`
  (0/1/2/3/-1 sebelum create → semua null kecuali pemetaan switch).
- Parsial: `_rpMatFXPipelinesCreate`, `_rpMatFXOpenGLAtomicPipelineCreate`
  (butuh modul p2 PipeGlobals + node definition OpenGLAllInOne dari
  slice lain; return 1 walau gagal, 4 global CB terisi — hanya layak
  bila integrator membuka modul pipe), `_rpMatFXPipelinesDestroy`
  (jalur null trivial; jalur nyata butuh pipeline + quirk
  lastBumpUVDataSize tak di-reset), `_rpMatFXSetupBumpMapTexture`
  (tail-call MaskCreate, lihat rpmatfx), `_rpMatFXOpenGLAllInOneRenderCB`
  (dispatch saja, §4).
- Tidak: `openglMatFXEnvMapRenderMP`, `openglMatFXBumpMapRenderMP`,
  `openglMatFXDualRenderMP`, `openglUVAnimRender` (statik + emu GL +
  `_rwOpenGLSetRenderState` → RenderQueue null dan
  `RenderState.texRaster` null di harness fabrikasi; DrawStored bisa
  di-gate skipBlendRender/emu_InternalBlendEnabled tapi render-state
  tidak bisa), `_rpMatFXOpenGLDefaultRender` (alasan sama:
  SetBaseRaster menyentuh render-state walau raster null).

### multiTex.cpp — 13 bisa / 8 parsial
- Bisa: `_rpMultiTexturePluginAttach`,
  `_rpMaterialRegisterMultiTexturePlugin`, 7 accessor
  (`GetNumTextures/SetEffect/GetEffect/SetTexture/GetTexture/SetCoords/
  GetCoords`), `RpMaterialCreateMultiTexture`,
  `RpMaterialDestroyMultiTexture`, `RpMaterialGetMultiTexture`,
  `RpMaterialQueryMultiTexturePlatform` (termasuk sebelum register →
  pluginID 0 → null/0; sesudah register → slot).
- Parsial (statik, tidak langsung): `MultiTextureOpen/Close` via
  InitObject/DeInitObject engineTKList; `Constructor/Destructor` via
  RpMaterialCreate/Destroy; `Copy` via RpMaterialClone;
  `StreamRead/StreamWrite/StreamGetSize` via RpMaterialStreamWrite/Read
  roundtrip mem-stream (header platform byte ≤8, numTextures ≤8,
  effect name → RpMTEffectFind/CreateDummy; bandingkan byte stream +
  isi slot hasil baca). Bukti perilaku ada, claim tidak.

### multiTexEffect.cpp — 27 bisa / 2 parsial
- Bisa: `_rpMTEffectSystemInit`, `_rpMTEffectRegisterPlatform`,
  `_rpMTEffectOpen`, `RpMTEffectDictCreate/Destroy`, `_rpMTEffectClose`,
  `_rpMTEffectInit`, `RpMTEffectDictAddEffect` (reparent hanya dengan
  refCount ≥2; jalur refCount→0 adalah UAF quirk — jangan dilatih),
  `RpMTEffectSetPath/GetPath` (termasuk growth realloc + quirk pathSize),
  `RpMTEffectDictStreamGetSize`, `RpMTEffectStreamGetSize`,
  `RpMTEffectDictStreamWrite`, `RpMTEffectStreamWrite`,
  `RpMTEffectDictStreamRead`, `RpMTEffectStreamRead` (callback platform
  palsu; chunk 0x20/0x21/1/3), `RpMTEffectDestroy`,
  `RpMTEffectDictRemoveEffect` (sekali saja; remove kedua = unlink ulang
  + refCount wrap, jangan), `RpMTEffectDictForAllDictionaries`,
  `RpMTEffectDictForAllEffects` (urutan + early-stop),
  `RpMTEffectAddRef`, `RpMTEffectDictFindNamedEffect`,
  `RpMTEffectDictSetCurrent/GetCurrent`, `RpMTEffectCreateDummy`,
  `RpMTEffectSetName/GetName` (nama >31 char: strncpy 31 tanpa terminator
  eksplisit — buffer nama adapter harus di-nol-kan dulu).
- Parsial: `RpMTEffectFind` (ketemu di currentDict / semua dict = bisa;
  miss membuka file `<path><name>` — batasi ke path tak-ada → null,
  jalur load sukses butuh file game), `RpMTEffectWrite` (hanya jalur
  gagal-buka: nama = path tak bisa ditulis → return effect; jalur
  sukses menulis file nyata ke cwd perangkat — jangan).

### rpmatfx.cpp — 33 bisa / 24 parsial
- Bisa: `RpMatFXMaterialDataSetFreeListCreateParams` (efek teramati
  lewat ukuran blok freelist manual/Open tidak langsung),
  `_rpMatFXStreamWriteTexture` (null + tekstur nyata),
  `_rpMatFXStreamReadTexture` (hasTexture 0 + roundtrip; jalur
  forgiveness error 0x80000000/22 parsial di dalam case),
  `_rpMatFXStreamSizeTexture`, `RpMatFXPluginAttach`,
  `RpMatFXAtomicEnableEffects/QueryEffects`,
  `RpMatFXWorldSectorEnableEffects/QueryEffects`,
  `RpMatFXMaterialSetEffects` (semua flag 0..6 + nilai invalid;
  clean hanya saat berubah/ke NULL), `RpMatFXMaterialSetDualBlendModes`,
  `RpMatFXMaterialSetBumpMapFrame`, `RpMatFXMaterialSetBumpMapCoefficient`
  (negasi), `RpMatFXMaterialSetupEnvMap`, `RpMatFXMaterialSetEnvMapTexture`
  (tekstur non-null saja; null = deref StoreTexture),
  `SetEnvMapFrame/SetEnvMapFrameBufferAlpha/SetEnvMapCoefficient`,
  `RpMatFXMaterialSetupDualTexture`, `RpMatFXMaterialSetDualTexture`
  (non-null), dan 13 getter (`GetEffects`, `GetBumpMapBumpedTexture`
  +0x08 / `GetBumpMapTexture` +0x10 — nama tertukar, `GetBumpMapFrame`,
  `GetBumpMapCoefficient`, `GetEnvMapTexture/Frame/FrameBufferAlpha/
  Coefficient`, `GetDualTexture`, `GetDualBlendModes`,
  `SetUVTransformMatrices`, `GetUVTransformMatrices` termasuk argumen
  out null). Getter fast-slot diuji di slot 0 dan slot 1 (BUMPENVMAP).
- Parsial: `_rpMatFXTextureMaskCreate`, `RpMatFXMaterialSetupBumpMap`,
  `RpMatFXMaterialSetBumpMapTexture` — jalur null-texture, width 0, dan
  dict-hit (merged name ada di current tex dictionary) sintetis;
  jalur mask-create butuh raster ber-pixel + RwImage/RwRasterCreate
  (stdFunc raster di rw2 adalah stub) → hasil tekstur tidak bermakna
  penuh. 21 statik tidak langsung: `MatFXOpen` (lihat jebakan §3 —
  praktis tidak dilatih), `MatFXClose` (DeInitObject; freelist hancur
  tiap close), material `Constructor/Destructor/Copy/StreamRead/
  StreamWrite/StreamGetSize` via create/destroy/clone/stream material
  (stream tanpa tekstur + dengan tekstur; UVTRANSFORM tidak di-stream),
  atomic & world-sector 6+6 via clone/stream objek nyata (butuh modul
  clump/world dibuka — slice lain), `MatFXMaterialDataClean` via
  SetEffects berubah/NULL + destructor.

### rpuvanim.cpp — 17 bisa / 10 parsial
- Bisa: `RpUVAnimAddRef`, `RpUVAnimDestroy` (refCount >1 dan =1 dari
  animasi RpUVAnimCreate), `RpUVAnimGetName`, `RpUVAnimPluginAttach`,
  `RpUVAnimSetFreeListCreateParams`, `_rpUVAnimCustomDataStreamRead/
  Write/GetSize` (mem-stream; Read butuh freelist UVAnimOpen),
  `RpUVAnimCreate` (linear/param/tipe invalid; nama panjang; map),
  `RpMaterialUVAnimApplyUpdate` (linear + param, channel 0/1/>1,
  uv null; setup matfx §3), `RpMaterialSetUVAnim`,
  `RpMaterialUVAnimGetInterpolator/SetInterpolator`,
  `RpMaterialUVAnimSetCurrentTime/AddAnimTime/SubAnimTime`,
  `RpMaterialUVAnimExists`.
- Parsial (statik): `UVAnimOpen/Close` via InitObject/DeInitObject,
  `UVAnimConstructor/Destructor/Copy` via material create/destroy/clone
  (copy men-AddRef animasi, uv matrix dibagi pointer — jangan destroy
  dua-duanya), `UVAnimRead/Write/Size` via stream material (channel
  mask, nama 32 byte; miss di dict → CreateDummyAnim; hit → AddRef),
  `_rpUVAnimCreateConsistantMatrices` via SetUVAnim/UVAnimRead,
  `CreateDummyAnim` via UVAnimRead miss.

### linear.cpp / param.cpp / stdkey.cpp — 16 bisa
- Semua buffer murni: Interpolate (alpha di luar [0,1], waktu sama →
  div-by-zero menghasilkan inf/NaN yang dibandingkan NearF; customData
  diabaikan), Blend (theta wrap param tepat ±pi dan NaN), Add/MulRecip
  (linear: det 0, aliasing out=in; param: kosong — sentinel utuh),
  DataInitFromMatrix, Apply (linear: at=(0,0,0) quirk, flags hanya
  dibersihkan RwMatrixUpdate; param: layout +0x0C, pivot rotate —
  butuh matrix module terbuka), `RpUVAnimKeyFrameInit`
  (linear/param/typeID tak dikenal, selalu nullptr),
  `RpUVAnimKeyFrameStreamRead/Write/GetSize` (prevFrame index dalam
  array; index luar array = pointer sampah deterministik, jangan
  di-deref sesudahnya; numFrames 0; stream terpotong → null).

## 6. Rencana case (urutan integrasi disarankan)

1. `matfxuv_keyframes` — linear+param+stdkey Init/GetSize murni (16
   claim dikurangi stream stdkey bila freelist belum siap). Tanpa engine
   kecuali matrix module untuk param. Risiko terendah, mulai di sini.
   Draft di `matfx-uvanim.cpp` folder ini.
2. `matfxuv_multitex` — attach+register+accessor+create/destroy/get/
   query (13 claim) + clone/stream tidak langsung. Draft sebagian.
3. `matfxuv_mteffect` — open/dict/effect/path/stream callback palsu
   (27 claim; Find/Write hanya jalur parsial, jangan claim keduanya).
4. `matfxuv_matfx` — attach + freelist manual + SetEffects/accessor/
   getter/stream-texture/enable-query (33 claim; bump-texture parsial).
5. `matfxuv_uvanim` — attach+InitObject sebelum matfx, create/set/
   applyupdate/time/stream customData+stdkey (17 claim + stdkey stream).
6. `matfxuv_dispatch` — AllInOneRenderCB dispatch + pipeline setup/get
   (4 claim effectPipesMBR; dispatch tanpa claim).

Setiap case: input edge+random digenerate sekali, di-replay identik ke
kedua sisi, output dinormalisasi (pointer→identitas/null, refCount,
urutan callback, byte stream) pola rw2 `Out{rets,vals,bytes}`.
Float dibandingkan expectMem/expectF32 (toleransi NearF) — hati-hati
sentinel pad harus magnitudo besar agar tidak lolos toleransi (pelajaran
test_rwcore).

## 7. Risiko / state global plugin registry

- Plugin ID tetap: MatFX 0x120 (engine+material+atomic+world-sector),
  MultiTexture engine 0x12C + pluginID pilihan adapter per platform,
  UVAnim 0x135. Registrasi kedua di sisi yang sama dalam satu case
  mengembalikan offset lama/gagal — satu attach per sisi per case.
- `RegEntries[9]` dan `EffectRegEntries[9]` diindeks platformID tanpa
  bounds check di semua jalur termasuk byte header stream: batasi
  platform 1..8 di semua input, termasuk stream yang dibuat adapter.
- Index tanpa bounds check: tekstur/coord ≥8, channel interp ≥8,
  numTextures >8 (stream read menulis coordMap meluber), node map
  melebihi numNodes. Semua di luar itu UB, bukan bahan A/B.
- SlotFast/SlotChecked: accessor pada material tanpa data = deref null;
  tanpa tipe yang cocok = slot 1 membabi buta / deref nullptr hasil
  SlotChecked. Uji hanya dengan data terpasang (SetEffects dulu atau
  poke blok), dan dokumentasikan sebagai quirk, bukan crash case.
- StoreTexture men-deref tekstur baru sebelum cek null: setter
  env/dual/SetupEnvMap dengan tekstur null crash di kedua sisi —
  jangan dimasukkan (crash identik bukan bukti perilaku).
- Refcount: double-destroy tekstur/effect/animasi dan freelist entry
  yang dipakai ulang membuat diff palsu. Setiap objek punya pemilik
  tunggal yang jelas di adapter; catat refCount sesudah tiap langkah.
- Quirk UAF yang sengaja tidak dilatih: AddEffect refCount→0,
  DictRemoveEffect kedua, MatFXClose berulang, PipelinesDestroy lalu
  bump mesh kecil (buffer UV null), UVAnimCopy lalu destroy dua
  material (uv matrix dibagi), SetUVAnim menimpa slot (interpolator
  lama bocor, pointer gagal tertinggal).
- Nama 32 byte tanpa terminator terjamin (MTEffectSetName, stream read
  effect, UVAnim channel name): nol-kan buffer adapter, bandingkan
  32 byte penuh, jangan perlakukan sebagai C-string bebas.
- Stream: byte yang tidak diinisialisasi (pad keyframe 0x24, unused
  material chunk) harus dimask sebelum banding byte, pola
  maskMaterialUnusedNested rw2.
- Filesystem: RpMTEffectFind miss dan RpMTEffectWrite menyentuh file
  nyata lewat fileFuncs libc; batasi ke path yang pasti gagal dan
  jangan menulis ke direktori aplikasi.
- Render: jangan panggil render CB / DefaultRender / PipelinesCreate
  di harness fabrikasi (RenderQueue + RenderState.texRaster null,
  emu GL tanpa konteks). Dispatch AllInOne hanya dengan global CB
  ditimpa perekam dan cabang render-state dihindari (§4).

## 8. Yang belum terbukti

- BELUM TERBUKTI: `_rpMatFXPipelinesCreate` bisa jalan bila modul p2
  dibuka fabrikasi (PipeGlobals + node definition) — belum dicoba;
  klasifikasi parsial bergantung padanya.
- BELUM TERBUKTI: MaskCreate dengan raster sintetis ber-pixel
  (RwRasterCreate lewat stdFunc stub rw2) menghasilkan tekstur yang
  bisa dibandingkan bermakna.
- INFERENSI: nama field RwGlobals +0x248.. dan offset modul rw2 cukup
  untuk semua modul yang dibutuhkan case di atas (material/atomic/
  world-sector/texture/raster/stream) — mengikuti pola rw2 yang sudah
  jalan untuk material/clump.
