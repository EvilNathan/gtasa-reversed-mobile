# Batch14 — Klasifikasi bucket F: RenderWare (296) + World/Streaming (201)

Pemetaan saja (host, ADB mati). **Tidak ada verified yang naik dari file
ini** — verified hanya naik lewat A/B perangkat. Tidak ada file
bersama/source diubah, tidak ada commit, tidak ada perangkat disentuh.

## Koreksi konteks (TERAMATI)

Tugas berangkat dari `device-test/proposals/AUDIT-SISA.md` (snapshot
HEAD `2705d6c`: verified 12.636/18.265, sisa 5.629, F=881 dengan
RenderWare 296 + World/Streaming 201). Di HEAD sekarang `16b9313`
verified **tetap** 12.636/18.265, tetapi pool F ini **sudah
diklasifikasi dan hampir seluruhnya sudah diklaim adapter** sesudah
audit:

- `test_wave27.cpp` mengklaim 29 dari F RenderWare.
- `test_wave28.cpp` mengklasifikasi sisa pool 468 dan mengklaim 94
  langsung; header-nya adalah sumber klasifikasi di file ini.
- Gelombang sesudahnya (wave42+ upgrade parsial GOT-recorder,
  batch1–batch9, wave sampai 17x) mengklaim hampir semua parsial/
  tidak di pool ini. Dari 497 baris pool, **496 kini terklaim**
  `DT_TEST`, 1 belum: `CPlayerSkin::RenderFrontendSkinEdit`
  (`0x6D5A64`, parsial — skin/model render frontend hidup).
  Klaim ≠ verified: semua klaim itu belum tentu pernah lulus run
  perangkat; plafon inventaris global per AUDIT-BATCH §11–12 adalah
  18.228/18.265 terklaim, sisa belum terklaim 37 baris.

Jadi file ini mengkonsolidasikan klasifikasi wave27/28 per class +
kebutuhan state, dengan lampiran per baris (alamat + tier) agar audit
berikutnya bisa menghitung persis, plus kolom klaim sekarang per baris.
Tier di bawah adalah penilaian **pada saat audit/wave28** (infra
harness saat itu), bukan penilaian ulang klaim batch sesudahnya —
klaim batch memakai sudut oracle baru (GOT-recorder sink GL,
direct-bl callee terklaim) yang memang dirancang meng-upgrade parsial;
kualitas per klaim batch ada di header file test masing-masing dan
belum terbukti di perangkat.

## Rekonstruksi pool (TERAMATI, dihitung ulang)

Metode audit direproduksi persis: ledger + klaim `DT_TEST` pada
`2705d6c` (regex `device-test/tools/gen_includes.py`), tier proposal
dari 105 file slice `proposals/{coremath,fclass,gameanim,hudui,
library1,library2,pedvehicle,platform,renderware,saveloadetc,
worldaudio}/*.md` (sel tier persis A/L/bisa/langsung, B/P/parsial/
gate, C/T/tidak — sel `P-GL`/`P-SUBSET`/`X` di lampiran rq-texdb dan
core-pipe-driver **tidak** terdeteksi audit, jadi barisnya masuk F),
pola D (termasuk 4 D0 RenderWare tanpa tier A/B) dikeluarkan.
Hasil: RenderWare **296 persis**, World/Streaming 202 mentah;
selisih 1 adalah `CSpecialFX::Update()` yang masuk bucket C
(draft-no-tier `worldaudio/05` — INFERENSI, draft .cpp sudah tidak
ada di disk; tanpa baris itu total pool dan rincian grup DWARF cocok
persis dengan header wave28).

## Hasil klasifikasi (497)

Definisi tier (wave28, jujur bukan sekadar bisa dipanggil):
**langsung** = fixture fabrikasi menjangkau badan fungsi dan
return/state/stream/log stub teramati penuh (termasuk badan no-op
murni). **parsial** = hanya jalur aman/gate/parse/state teramati
tanpa GL-live, file/cache asli, entity/ped/vehicle hidup,
waktu/random, atau buffer tak ter-seed simetris; mengklaim saat itu
akan menaikkan ledger melebihi buktinya. **tidak** = butuh
thread/draw/readback/swap, lifecycle engine, atau file database
asli; jalur amannya pun tak bermakna sebagai A/B.

| Grup | Total | Langsung | Parsial | Tidak |
|---|---:|---:|---:|---:|
| RenderWare | 296 | 105 (29 wave27 + 76 wave28) | 169 | 22 |
| World/Streaming | 201 | 18 | 180 | 3 |
| **Total** | **497** | **123** | **349** | **25** |

Alasan parsial dominan (wave28): render/GL emu (`RQ_Command_*`, ES2,
node pipeline, matfx, shadow/marker/corona/cloud/glass render),
interior/furniture/ped hidup, texture/TXD/file hidup, queue
RenderQueue, state global file-scope tak ter-seed simetris (texdb
runtime, shader closet). Downgrade jujur tercatat: `emu_SetAltRTGrading`
parsial (grade `_ZL` tak teramati simetris) dan `RpClumpGtaCancelStream`
parsial (list file-static tak bisa di-seed).

Tidak (25): RenderWare `emu_glReadPixels`, `emu_ResolveShadowTarget`,
`emu_FlushAltRenderTarget`, `emu_ShaderListCompile`,
`RQ_Command_rqDrawIndexed/DrawNonIndexed/ReadPixels/SwapBuffers`,
`GraphicsThread`, `RwEngineOpen`, `RwEngineInit`,
`TextureDatabase::LoadEntries/LoadDataFile/LoadThumbs/LoadDataOffsets`,
`TextureListingContainer::CreateRaster`,
`TextureDatabaseEntry::LoadInstance/LoadPNG`,
`TextureDatabaseRuntime::LoadFullTexture/GetTexture/ReloadEntries/Load`;
World `FurnitureManager_c::LoadFurniture`, `CWeather::Update/AddRain`.


## RenderWare per grup DWARF (237 dari 296 tanpa class di ledger)

Class terbesar: TextureDatabaseRuntime 13, EmuShader 12, ES2Shader 6, ArrayState/RenderQueue/TextureDatabase 4, TextureDatabaseEntry/CMemoryMgr 3. Karena mayoritas tanpa class, pembagian jujurnya per file DWARF:

| File DWARF | n | L | P | T | Kebutuhan state |
|---|---:|---:|---:|---:|---|
| `RwStuff/lights.cpp` | 24 | 23 | 1 | 0 | fabrikasi RwLight/world; 1 P: state CTimeCycle/CCoronas hidup |
| `RWMBR/SDK/src/texdb/batexdb_runtime.cpp` | 18 | 0 | 11 | 7 | file database TXD asli + state global texdb/streaming tekstur hidup |
| `RWMBR/SDK/gl2toes2/ImplShader.cpp` | 17 | 2 | 14 | 1 | GL shader compile/link live + closet shader global |
| `RWMBR/SDK/rq/es2/RQES2Texture.cpp` | 16 | 0 | 16 | 0 | GL ES2 texture/target live (handler RQ_Command) |
| `RWMBR/SDK/gl2toes2/EmuRenderTarget.cpp` | 14 | 0 | 12 | 2 | GL render-target live; T: resolve/flush/readback |
| `RWMBR/SDK/world/pipe/p2/mbr/openglpipe.cpp` | 14 | 8 | 6 | 0 | GL pipeline atomic/world-sector live |
| `RWMBR/SDK/world/baworobj.cpp` | 13 | 13 | 0 | 0 | stream/geometry fabrikasi (langsung) |
| `RWMBR/SDK/gl2toes2/ImplArrays.cpp` | 12 | 0 | 12 | 0 | GL array-state emu live |
| `RWMBR/SDK/world/bameshop.cpp` | 12 | 12 | 0 | 0 | mesh tri-strip fabrikasi (langsung, wave27) |
| `RWMBR/SDK/rq/RenderQueue.h` | 11 | 0 | 10 | 1 | queue RenderQueue + handler GL live |
| `RWMBR/SDK/rq/es2/RQES2Shader.cpp` | 11 | 0 | 11 | 0 | GL ES2 shader live (handler RQ_Command) |
| `RWMBR/SDK/world/pipe/p2/mbr/opengllights.cpp` | 11 | 5 | 6 | 0 | GL lights pipeline live (sebagian fabrikasi) |
| `RWMBR/SDK/rq/es2/RQES2Buffer.cpp` | 10 | 0 | 8 | 2 | GL ES2 buffer live; T: draw indexed/non-indexed |
| `RWMBR/SDK/world/pipe/p2/mbr/native.cpp` | 9 | 8 | 1 | 0 | stream native fabrikasi; 1 P: emu array store |
| `RWMBR/SDK/world/pipe/p2/bapipew.cpp` | 8 | 8 | 0 | 0 | pipe fabrikasi (langsung) |
| `RWMBR/SDK/world/pipe/p2/mbr/wrldpipe.cpp` | 7 | 7 | 0 | 0 | pipe fabrikasi (langsung) |
| `RWMBR/SDK/src/texdb/batexdb.cpp` | 6 | 0 | 2 | 4 | file database TXD asli (LoadEntries/DataFile/Thumbs/Offsets = T) |
| `RWMBR/SDK/world/pipe/p2/mbr/nodeOpenGLAtomicAllInOne.cpp` | 6 | 0 | 6 | 0 | GL node pipeline atomic live |
| `RWMBR/SDK/rq/RenderQueue.cpp` | 5 | 0 | 4 | 1 | thread grafis/queue live; T: GraphicsThread |
| `RWMBR/SDK/world/babinwor.cpp` | 5 | 5 | 0 | 0 | stream world fabrikasi (langsung, wave27) |
| `RwStuff/ClumpLoad.cpp` | 5 | 0 | 5 | 0 | stream clump + model-info/file hidup |
| `RWMBR/SDK/plugin/matfx/mbr/effectPipesMBR.cpp` | 4 | 0 | 4 | 0 | GL matfx effect pipe + material hidup |
| `RWMBR/SDK/rq/es2/RQES2Misc.cpp` | 4 | 0 | 3 | 1 | GL ES2 misc live; T: swap buffers |
| `RWMBR/SDK/world/baworld.cpp` | 4 | 1 | 3 | 0 | world/render sector live (1 langsung) |
| `RWMBR/SDK/world/pipe/p2/mbr/nodeOpenGLWorldSectorAllInOne.cpp` | 4 | 0 | 4 | 0 | GL node pipeline world-sector live |
| `RWMBR/SDK/driver/mbr/baintogl.cpp` | 3 | 0 | 3 | 0 | GL camera begin/clear/end live |
| `RWMBR/SDK/gl2toes2/EmuDebug.cpp` | 3 | 3 | 0 | 0 | flag debug emu (langsung) |
| `RWMBR/SDK/rq/es2/RQES2State.cpp` | 3 | 0 | 3 | 0 | GL ES2 state live |
| `RWMBR/SDK/src/badevice.cpp` | 3 | 0 | 1 | 2 | lifecycle engine (RwEngineOpen/Init = T) |
| `RwStuff/MemoryMgr.cpp` | 3 | 0 | 3 | 0 | heap CMemoryMgr hidup/terinisialisasi |
| `RwStuff/PipelinePlugin.cpp` | 3 | 3 | 0 | 0 | plugin attach fabrikasi (langsung) |
| `RWMBR/SDK/driver/mbr/DXTTextureSwizzler.cpp` | 2 | 0 | 2 | 0 | GL compressed-texture upload live |
| `RWMBR/SDK/gl2toes2/EmuCustomShader.cpp` | 2 | 0 | 2 | 0 | GL custom shader live |
| `RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp` | 2 | 0 | 2 | 0 | buffer shader _ZL tak teramati simetris + dedupe src |
| `RwStuff/RwCam.cpp` | 2 | 2 | 0 | 0 | kamera fabrikasi (langsung) |
| `RWMBR/SDK/driver/mbr/baim2dgl.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/driver/mbr/barstate.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/driver/mbr/bautilgl.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/driver/mbr/bawines2.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/gl2toes2/EmuBufferReading.cpp` | 1 | 0 | 0 | 1 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/gl2toes2/EmuImmRendering.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/gl2toes2/EmuLighting.cpp` | 1 | 1 | 0 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/gl2toes2/ImplDebugging.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/gl2toes2/ImplInternal.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/gl2toes2/ImplShaderCache.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/gl2toes2/emutypebuffer.h` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/os/mbr/osintf.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/plugin/matfx/multiTex.cpp` | 1 | 1 | 0 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/plugin/matfx/rpmatfx.cpp` | 1 | 1 | 0 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/plugin/uvanim/rpuvanim.cpp` | 1 | 1 | 0 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/rq/es2/RQES2Debug.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/src/bacamval.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/src/pipe/p2/mbr/nodeOpenGLSubmitNoLight.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RWMBR/SDK/world/basector.cpp` | 1 | 0 | 1 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |
| `RwStuff/NodeNamePlugin.cpp` | 1 | 1 | 0 | 0 | GL/render live atau state global file-scope tak ter-seed simetris |

## World/Streaming per class

| Class | n | L | P | T | Kebutuhan state |
|---|---:|---:|---:|---:|---|
| Interior_c | 34 | 0 | 34 | 0 | interior/furniture/ped hidup + streaming model + render |
| CShadows | 18 | 0 | 18 | 0 | GL shadow render + scene/camera/raster hidup |
| CShadowCamera | 17 | 6 | 11 | 0 | raster/camera shadow hidup; D1/D2 4-byte bare-ret vs rev Destroy (konflik ukuran) |
| InteriorGroup_c | 15 | 0 | 15 | 0 | interior group/furniture/ped hidup |
| CGlass | 13 | 0 | 13 | 0 | entity/physics pecahan + render hidup |
| CRealTimeShadow | 10 | 6 | 4 | 0 | GL realtime shadow render + scene hidup |
| C3dMarkers | 9 | 0 | 9 | 0 | clump/TXD marker + Im3D render + LOS/collision |
| CClouds | 8 | 0 | 8 | 0 | render awan + TXD + waktu |
| CRealTimeShadowManager | 8 | 5 | 3 | 0 | GL shadow manager + scene hidup |
| InteriorManager_c | 8 | 0 | 8 | 0 | interior manager + ped/streaming hidup |
| CMirrors | 7 | 0 | 7 | 0 | render-target/reflection GL live |
| CCoronas | 6 | 0 | 6 | 0 | sprite/TXD + LOS + render |
| CSpecialFX | 5 | 0 | 5 | 0 | komposit render marker/streak/checkpoint + player hidup |
| CWeather | 5 | 0 | 3 | 2 | waktu/random + render hujan (Update/AddRain = T) |
| C3dMarker | 4 | 0 | 4 | 0 | clump/atomic marker + render |
| CBirds | 3 | 0 | 3 | 0 | render + entity hidup |
| CEscalator | 3 | 0 | 3 | 0 | entity/world-sector hidup |
| CLines | 3 | 0 | 3 | 0 | Im3D render buffer |
| CSkidmarks | 3 | 0 | 3 | 0 | TXD + render buffer |
| CBrightLights | 2 | 0 | 2 | 0 | render buffer + rand |
| CFallingGlassPane | 2 | 0 | 2 | 0 | entity/physics pecahan hidup |
| CMovingThings | 2 | 0 | 2 | 0 | trail/escalator/corona state hidup |
| CPointLights | 2 | 0 | 2 | 0 | collision cache/ground-Z hidup |
| CWaterCannon | 2 | 0 | 2 | 0 | ped pool + audio + render |
| FurnitureManager_c | 2 | 0 | 1 | 1 | furniture/model hidup; LoadFurniture = T (file) |
| C2dEffect | 1 | 1 | 0 | 0 | fabrikasi (langsung) |
| CBulletTraces | 1 | 0 | 1 | 0 | render trace + timer |
| CCheckpoint | 1 | 0 | 1 | 0 | marker/sprite/player hidup |
| CCheckpoints | 1 | 0 | 1 | 0 | marker/player hidup |
| CEscalators | 1 | 0 | 1 | 0 | entity/world-sector hidup |
| CPlaneTrail | 1 | 0 | 1 | 0 | render trail + state hidup |
| CPlaneTrails | 1 | 0 | 1 | 0 | render trail + state hidup |
| CPlayerSkin | 1 | 0 | 1 | 0 | skin/model render hidup (frontend) |
| CWaterCannons | 1 | 0 | 1 | 0 | ped pool + audio + render |
| RenderBuffer | 1 | 0 | 1 | 0 | Im3D render buffer |

Catatan World: Interior_c 34 + InteriorGroup_c 15 + InteriorManager_c 8
+ Furniture* 2 = 59 baris interior, **0 langsung** — seluruhnya butuh
interior/furniture/ped hidup dan/atau streaming model (klasifikasi
per-fungsi prose di `worldaudio/02-world-interior.md` memberi
53 langsung/64 parsial/4 tidak untuk slice interior 121 yang lebih
luas, tetapi format tabelnya tanpa alamat/mangled+tier per baris
sehingga audit menghitungnya F; tier wave28 di sini lebih ketat:
hanya jalur yang fixture fabrikasi saat itu benar-benar jangkau).
Shadow keluarga (CShadows 18 + CShadowCamera 17 + CRealTimeShadow 10
+ manager 8 = 53) hanya 17 langsung (RealTimeShadow fabrikasi),
sisanya GL shadow render/scene hidup. Langsung World 18 terkonsentrasi
RealTimeShadow 17 + C2dEffect 1.

## Lampiran — 497 baris (alamat + tier + klaim sekarang)

Tier = klasifikasi wave27/28 atas pool audit. Kolom terakhir = file
test pengklaim di HEAD `16b9313` (klaim pertama yang ditemukan;
`— belum terklaim` hanya RenderFrontendSkinEdit). Klaim sekarang
bukan bukti verified dan bukan penilaian ulang tier.


### RenderWare (296)

| Tier | Alamat | Class | Fungsi | Klaim sekarang |
|---|---|---|---|---|
| parsial | 0x23EC7C | — | `SetupScreenSpaceProjection()` | batch_renderware |
| parsial | 0x23ED98 | — | `_rwOpenGLCameraBeginUpdate(void*, void*, int)` | batch3_renderware |
| parsial | 0x23F008 | — | `_rwOpenGLCameraEndUpdate(void*, void*, int)` | batch_renderware |
| parsial | 0x23F03C | — | `_rwOpenGLCameraClear(void*, void*, int)` | batch3_renderware |
| parsial | 0x240F98 | — | `_rwOpenGLSetInitialRenderState()` | batch3_renderware |
| parsial | 0x242DB4 | — | `_rwOpenGLApplyRwMatrix(RwMatrixTag*)` | wave124 |
| parsial | 0x2430B0 | — | `_rwOpenGLRasterShowRaster(void*, void*, int)` | wave46 |
| parsial | 0x2451D4 | — | `wrapped_glCompressedTexImage2D(RQTexture*&, int, unsigned int, int, int, int, void const*, bool)` | batch2_renderware |
| parsial | 0x245440 | — | `wrapped_glCompressedTexImage2D(unsigned int, int, unsigned int, int, int, int, void const*)` | batch2_renderware |
| tidak | 0x247E98 | — | `emu_glReadPixels(int, int, int, int, unsigned int, unsigned int, void*)` | batch2_renderware |
| parsial | 0x248000 | — | `emu_CustomShaderCreate(char const*, char const*)` | batch_renderware |
| parsial | 0x248044 | — | `emu_CustomShaderDelete(void*)` | batch_renderware |
| langsung | 0x248210 | — | `emu_DebugLightingEnabled(unsigned char)` | wave28 |
| langsung | 0x248220 | — | `emu_DebugTexturingEnabled(unsigned char)` | wave28 |
| langsung | 0x248230 | — | `emu_DebugAlphaTestEnabled(unsigned char)` | wave28 |
| parsial | 0x2484EC | — | `emu_glEndInternal()` | batch2_renderware |
| parsial | 0x248734 | — | `emu_glEnd()` | batch2_renderware |
| langsung | 0x24D7A0 | — | `emu_LightingSetBackLight(unsigned char)` | wave28 |
| parsial | 0x24E9B4 | — | `emu_glViewport(int, int, int, int)` | wave171 |
| parsial | 0x24EB68 | — | `emu_SetAltRenderTarget(int, int)` | batch2_renderware |
| parsial | 0x24ED30 | — | `emu_ClearAltRenderTarget(float, float, float)` | wave167 |
| parsial | 0x24ED9C | — | `SetTargetCoords(bool)` | batch4_renderware |
| parsial | 0x24EE38 | — | `emu_SetAltTargetTexture()` | batch_renderware |
| parsial | 0x24EE58 | — | `emu_SetShadowTargetTexture()` | batch_renderware |
| tidak | 0x24EE78 | — | `emu_ResolveShadowTarget(float)` | batch2_renderware |
| parsial | 0x24F544 | — | `emu_BindAltRenderTarget()` | wave168 |
| tidak | 0x24F5B8 | — | `emu_FlushAltRenderTarget()` | batch2_renderware |
| parsial | 0x24FCA8 | — | `emu_SetAltRTGrading(RQVector const&, RQVector const&, RQVector const&)` | batch_renderware |
| parsial | 0x24FCFC | — | `emu_DropAltRenderTarget()` | batch4_renderware |
| parsial | 0x24FD48 | — | `emu_SwapAltRenderTarget()` | batch2_renderware |
| parsial | 0x24FD78 | — | `emu_BindShadowRenderTarget()` | wave171 |
| parsial | 0x24FE30 | — | `emu_ShutdownAltRenderTarget()` | wave168 |
| parsial | 0x25004C | SharedGPUResource | `SharedGPUResource::Construct()` | wave44 |
| parsial | 0x2503B8 | — | `emu_ArraysDrawStored(unsigned long long, unsigned int)` | wave44 |
| parsial | 0x2503BC | ArrayState | `ArrayState::Draw(unsigned int)` | wave44 |
| parsial | 0x2504A0 | — | `emu_ArraysDrawStoredSeparate(unsigned long long, unsigned long long, unsigned int, unsigned int, unsigned int)` | wave44 |
| parsial | 0x2504B0 | ArrayState | `ArrayState::DrawWithIndex(ArrayState*, unsigned int, unsigned int, unsigned int)` | wave44 |
| parsial | 0x2505C0 | — | `emu_ArraysDrawCurrent(unsigned int)` | wave44 |
| parsial | 0x250618 | — | `emu_ArraysSetUseGPU(unsigned char)` | wave44 |
| parsial | 0x250628 | — | `emu_ArraysShareResource(unsigned char)` | wave44 |
| parsial | 0x2509E4 | ArrayState | `ArrayState::SetupVertexState(ArrayState*, bool)` | wave44 |
| parsial | 0x250AC8 | ArrayState | `ArrayState::SetupDrawState()` | wave44 |
| parsial | 0x250BC0 | SharedGPUResource | `SharedGPUResource::SharedGPUResource()` | wave44 |
| parsial | 0x250CA0 | PreallocatedBuffers | `PreallocatedBuffers::ForceDeallocate(RQIndexBuffer*, RQVertexBuffer*)` | wave44 |
| parsial | 0x250D84 | — | `PerformanceWarning(char const*, int, char const*)` | batch_renderware |
| parsial | 0x252D08 | — | `emu_Shutdown()` | batch_renderware |
| parsial | 0x252D20 | — | `InitializeShaderCloset()` | batch4_renderware |
| parsial | 0x252D60 | EmuShader | `EmuShader::AssignShader(bool)` | batch3_renderware |
| parsial | 0x2531C0 | EmuShader | `EmuShader::ReevaluateLightingFlags(bool)` | batch2_renderware |
| parsial | 0x253368 | EmuShader | `EmuShader::EvaluateRenderFlags()` | batch2_renderware |
| parsial | 0x253578 | EmuShader | `EmuShader::Select(bool)` | batch3_renderware |
| parsial | 0x253D1C | EmuShader | `EmuShader::RecompileShaders()` | batch2_renderware |
| parsial | 0x253DD0 | EmuShader | `EmuShader::Recompile()` | batch_renderware |
| parsial | 0x253E50 | EmuShader | `EmuShader::EmuShader(unsigned int)` | batch2_renderware |
| parsial | 0x253E50 | EmuShader | `EmuShader::EmuShader(unsigned int)` | batch2_renderware |
| parsial | 0x253EEC | EmuShader | `EmuShader::EmuShader(char const*, char const*)` | batch_renderware |
| parsial | 0x253EEC | EmuShader | `EmuShader::EmuShader(char const*, char const*)` | batch_renderware |
| parsial | 0x253F4C | EmuShader | `EmuShader::~EmuShader()` | batch_renderware |
| parsial | 0x253F4C | EmuShader | `EmuShader::~EmuShader()` | batch_renderware |
| langsung | 0x253F54 | — | `emu_ShaderGetCurSource(char*, char*)` | wave28 |
| langsung | 0x253FD8 | — | `emu_ShaderListGetList(unsigned int*)` | wave28 |
| tidak | 0x254060 | — | `emu_ShaderListCompile(unsigned int*, unsigned int)` | batch3_renderware |
| parsial | 0x254798 | — | `emu_ShutdownShaders()` | batch_renderware |
| parsial | 0x2547F8 | — | `InitShaderCache()` | batch3_renderware |
| parsial | 0x254A8C | — | `_rwgetcurrenttime(char*, int)` | wave69 |
| parsial | 0x257260 | — | `openglMatFXEnvMapRenderMP(RxOpenGLMeshInstanceData*, RwTexture*, unsigned int, void const*)` | batch3_renderware |
| parsial | 0x257408 | — | `openglMatFXBumpMapRenderMP(RxOpenGLMeshInstanceData*, RwTexture*, unsigned int, void const*, void const*)` | batch3_renderware |
| parsial | 0x257600 | — | `openglMatFXDualRenderMP(RxOpenGLMeshInstanceData*, RwTexture*, unsigned int, void const*)` | batch3_renderware |
| parsial | 0x257738 | — | `openglUVAnimRender(RxOpenGLMeshInstanceData*, RwTexture*, unsigned int, void const*)` | batch3_renderware |
| langsung | 0x257B70 | — | `MultiTextureOpen(void*, int, int)` | wave28 |
| langsung | 0x259D3C | — | `MatFXOpen(void*, int, int)` | wave28 |
| langsung | 0x25E9B8 | — | `UVAnimOpen(void*, int, int)` | wave28 |
| parsial | 0x2605DC | — | `RQ_Command_rqVertexBufferCreate(char*&)` | wave42 |
| parsial | 0x260614 | — | `RQ_Command_rqVertexBufferSelect(char*&)` | wave42 |
| parsial | 0x260658 | — | `RQ_Command_rqVertexBufferUpdate(char*&)` | wave42 |
| parsial | 0x2606F0 | — | `RQ_Command_rqVertexBufferDelete(char*&)` | wave42 |
| parsial | 0x260908 | — | `RQ_Command_rqIndexBufferCreate(char*&)` | wave42 |
| parsial | 0x260940 | — | `RQ_Command_rqIndexBufferSelect(char*&)` | wave42 |
| parsial | 0x260984 | — | `RQ_Command_rqIndexBufferUpdate(char*&)` | wave42 |
| parsial | 0x260A1C | — | `RQ_Command_rqIndexBufferDelete(char*&)` | wave42 |
| parsial | 0x260C08 | — | `RQ_Command_rqSetVertexDescription(char*&)` | batch_renderware |
| tidak | 0x260D54 | — | `RQ_Command_rqDrawIndexed(char*&)` | batch_renderware |
| tidak | 0x260FE8 | — | `RQ_Command_rqDrawNonIndexed(char*&)` | batch_renderware |
| parsial | 0x261134 | — | `RQ_CheckError(char const*, char const*, int)` | batch5_renderware |
| parsial | 0x261154 | — | `RQ_Command_rqInit(char*&)` | batch2_renderware |
| parsial | 0x261470 | — | `RQ_Command_rqShutdown(char*&)` | wave151 |
| tidak | 0x2614BC | — | `RQ_Command_rqReadPixels(char*&)` | wave42 |
| tidak | 0x26150C | — | `RQ_Command_rqSwapBuffers(char*&)` | batch8_gate |
| parsial | 0x261510 | — | `RQ_Command_rqDebugMarker(char*&)` | batch8_gate |
| parsial | 0x26151C | ES2RQShaderBinding | `ES2RQShaderBinding::Setup(unsigned int, char const*)` | batch8_gate |
| parsial | 0x26159C | — | `OutputShaderCode(char const*)` | wave144 |
| parsial | 0x2616A0 | ES2Shader | `ES2Shader::CheckCompile(unsigned int, unsigned int, char const*)` | batch_renderware |
| parsial | 0x2617E4 | ES2Shader | `ES2Shader::InitializeAfterCompile()` | batch2_renderware |
| parsial | 0x261B24 | ES2Shader | `ES2Shader::SetActive()` | batch_renderware |
| parsial | 0x261B6C | ES2Shader | `ES2Shader::~ES2Shader()` | batch_renderware |
| parsial | 0x261B6C | ES2Shader | `ES2Shader::~ES2Shader()` | batch_renderware |
| parsial | 0x261C60 | ES2Shader | `ES2Shader::Build(char const*, char const*)` | batch2_renderware |
| parsial | 0x262D08 | — | `RQ_Command_rqBuildShader(char*&)` | batch5_renderware |
| parsial | 0x262E78 | — | `RQ_Command_rqSelectShader(char*&)` | batch_renderware |
| parsial | 0x263120 | — | `RQ_Command_rqDeleteShader(char*&)` | wave42 |
| parsial | 0x263618 | — | `BuildPixelSource(unsigned int)` | batch3_renderware |
| parsial | 0x263DBC | — | `BuildVertexSource(unsigned int)` | batch3_renderware |
| parsial | 0x264D04 | — | `RQ_Command_rqSetWindingOrder(char*&)` | wave42 |
| parsial | 0x264D30 | — | `RQ_Command_rqEnableBlend(char*&)` | wave42 |
| parsial | 0x264D4C | — | `RQ_Command_rqEnableDepthRead(char*&)` | wave42 |
| parsial | 0x264D68 | — | `RQ_Command_rqEnableDepthWrite(char*&)` | wave42 |
| parsial | 0x264D88 | — | `RQ_Command_rqSetZBias(char*&)` | wave42 |
| parsial | 0x264DA4 | — | `RQ_Command_rqBlendFunc(char*&)` | wave42 |
| parsial | 0x264E5C | — | `RQ_Command_rqDepthFunc(char*&)` | wave42 |
| parsial | 0x264E80 | — | `es2SetCull(RQCullMode)` | wave42 |
| parsial | 0x264F3C | — | `RQ_Command_rqSetCull(char*&)` | wave42 |
| parsial | 0x264F50 | — | `RQ_Command_rqDisableCull(char*&)` | wave42 |
| parsial | 0x264F9C | — | `RQ_Command_rqSetAlphaTest(char*&)` | wave42 |
| parsial | 0x2653B4 | — | `RQ_Command_rqCleanup(char*&)` | batch4_renderware |
| parsial | 0x265434 | — | `ES2BindActiveTextures()` | batch8_gate |
| parsial | 0x26567C | — | `RQ_Command_rqInitTexture(char*&)` | batch_renderware |
| parsial | 0x26580C | — | `RQ_Command_rqDeleteTexture(char*&)` | wave42 |
| parsial | 0x265860 | — | `RQ_Command_rqTextureMipMode(char*&)` | wave170 |
| parsial | 0x26593C | — | `RQ_Command_rqTextureAniso(char*&)` | wave170 |
| parsial | 0x2659E8 | — | `RQ_Command_rqTextureWrap(char*&)` | wave172 |
| parsial | 0x265AD4 | — | `RQ_Command_rqTextureMip(char*&)` | batch3_renderware |
| parsial | 0x2663F8 | — | `RQ_Command_rqTargetCreate(char*&)` | batch3_renderware |
| parsial | 0x26669C | — | `RQ_Command_rqTargetSelect(char*&)` | wave169 |
| parsial | 0x266744 | — | `RQ_Command_rqTargetDelete(char*&)` | wave167 |
| parsial | 0x2667B4 | — | `RQ_Command_rqTargetViewport(char*&)` | wave42 |
| parsial | 0x2667F0 | — | `RQ_Command_rqTargetScissor(char*&)` | wave169 |
| parsial | 0x2668A0 | — | `RQ_Command_rqTargetClear(char*&)` | wave42 |
| parsial | 0x2669DC | ES2Texture | `ES2Texture::BindActiveTextures()` | batch_renderware |
| parsial | 0x266ADC | ES2TextureContainer | `ES2TextureContainer::DeleteResource(unsigned int)` | wave119 |
| parsial | 0x266B04 | ES2Texture | `ES2Texture::~ES2Texture()` | batch_renderware |
| parsial | 0x267878 | RenderQueue | `RenderQueue::Flush()` | wave139 |
| parsial | 0x267944 | RenderQueue | `RenderQueue::Finish()` | wave139 |
| tidak | 0x267968 | — | `GraphicsThread(void*)` | batch4_renderware |
| parsial | 0x267C44 | RenderQueue | `RenderQueue::Initialize()` | batch4_renderware |
| parsial | 0x267CD4 | RenderQueue | `RenderQueue::Kill()` | wave155 |
| parsial | 0x26E458 | — | `_rwCameraValRender(RwCamera*)` | wave82 |
| parsial | 0x26EEB0 | — | `RwEngineClose()` | wave46 |
| tidak | 0x26EF70 | — | `RwEngineOpen(RwEngineOpenParams*)` | wave46 |
| tidak | 0x26F19C | — | `RwEngineInit(RwMemoryFunctions const*, unsigned int, unsigned int)` | wave46 |
| parsial | 0x276B2C | — | `openGLSubmitNoLightNode(RxPipelineNode*, RxPipelineNodeParam const*)` | batch2_renderware |
| parsial | 0x282F90 | — | `HashFile(char const*)` | wave70 |
| parsial | 0x2830F8 | — | `FileWriteEndian(void*, unsigned char*, unsigned int, unsigned int)` | wave136 |
| tidak | 0x284204 | TextureDatabase | `TextureDatabase::LoadEntries(bool, bool)` | batch3_renderware |
| tidak | 0x2845B4 | TextureDatabase | `TextureDatabase::LoadDataFile(char const*, TDBArray<TextureListingContainer>&)` | batch3_renderware |
| tidak | 0x284A9C | TextureDatabase | `TextureDatabase::LoadThumbs(TextureDatabaseFormat, bool)` | batch3_renderware |
| tidak | 0x284BB8 | TextureDatabase | `TextureDatabase::LoadDataOffsets(TextureDatabaseFormat, TDBArray<unsigned int>&, void*&, bool)` | batch3_renderware |
| parsial | 0x285140 | — | `CheckForPump()` | wave136 |
| tidak | 0x2851DC | TextureListingContainer | `TextureListingContainer::CreateRaster(TextureDatabaseEntry const&) const` | batch2_renderware |
| tidak | 0x2853F0 | TextureDatabaseEntry | `TextureDatabaseEntry::LoadInstance(TextureListingContainer const&)` | batch2_renderware |
| tidak | 0x285514 | TextureDatabaseEntry | `TextureDatabaseEntry::LoadPNG(char const*)` | batch_renderware |
| parsial | 0x2855CC | TextureDatabaseEntry | `TextureDatabaseEntry::Delete()` | batch_renderware |
| parsial | 0x285710 | TextureDatabaseRuntime | `TextureDatabaseRuntime::GetRWTexture(int)` | batch2_renderware |
| tidak | 0x28582C | TextureDatabaseRuntime | `TextureDatabaseRuntime::LoadFullTexture(unsigned int)` | batch2_renderware |
| parsial | 0x285D18 | TextureDatabaseRuntime | `TextureDatabaseRuntime::FullyLoad()` | batch4_renderware |
| parsial | 0x285DBC | TextureDatabaseRuntime | `TextureDatabaseRuntime::UpdateStreaming(float, bool)` | batch2_renderware |
| parsial | 0x286054 | TextureDatabaseRuntime | `TextureDatabaseRuntime::DeleteTextures(unsigned int)` | batch_renderware |
| parsial | 0x286148 | TextureDatabaseRuntime | `TextureDatabaseRuntime::UpdateTextureStreaming(unsigned int, unsigned int)` | batch2_renderware |
| tidak | 0x286718 | TextureDatabaseRuntime | `TextureDatabaseRuntime::GetTexture(char const*)` | batch2_renderware |
| tidak | 0x287330 | TextureDatabaseRuntime | `TextureDatabaseRuntime::ReloadEntries()` | batch3_renderware |
| parsial | 0x28753C | TextureDatabaseRuntime | `TextureDatabaseRuntime::~TextureDatabaseRuntime()` | batch2_renderware |
| parsial | 0x28753C | TextureDatabaseRuntime | `TextureDatabaseRuntime::~TextureDatabaseRuntime()` | batch2_renderware |
| tidak | 0x28771C | TextureDatabaseRuntime | `TextureDatabaseRuntime::Load(char const*, bool, TextureDatabaseFormat)` | batch3_renderware |
| parsial | 0x287A94 | TextureDatabaseRuntime | `TextureDatabaseRuntime::Unload()` | batch_renderware |
| parsial | 0x287B8C | TextureDatabaseRuntime | `TextureDatabaseRuntime::ListOverrun()` | batch2_renderware |
| langsung | 0x2B83BC | — | `PlaneSectorStreamGetSize(RpPlaneSector const*, RpWorld const*, unsigned int)` | wave27 |
| langsung | 0x2B86E4 | — | `WorldSectorStreamWrite(RpWorldSector const*, RwStream*, RpWorld const*, unsigned int)` | wave27 |
| langsung | 0x2B895C | — | `PlaneSectorStreamWrite(RpPlaneSector const*, RwStream*, RpWorld const*, unsigned int)` | wave27 |
| langsung | 0x2B8FF0 | — | `WorldSectorStreamRead(RwStream*, unsigned char**, RpWorld*, unsigned int)` | wave27 |
| langsung | 0x2B949C | — | `PlaneSectorStreamRead(RwStream*, unsigned char**, RpWorld*, unsigned int)` | wave27 |
| langsung | 0x2C03C4 | — | `TriStripMeshGenerate(RpBuildMesh*, int, int)` | wave27 |
| langsung | 0x2C13FC | — | `BuildMeshGenerateExhaustiveTriStrip(RpBuildMesh*, void*, int)` | wave27 |
| langsung | 0x2C333C | — | `_rpTriStripEdgeFindNext(RpTriStripEdge*, RpTriStripPolygon*, unsigned short, unsigned int)` | wave27 |
| langsung | 0x2C38B0 | — | `SortPolygons(void const*, void const*)` | wave27 |
| langsung | 0x2C39F8 | — | `_rpTriStripMeshCreate(RpBuildMeshTriangle**, unsigned int)` | wave27 |
| langsung | 0x2C3D90 | — | `_rpTriStripMeshCreateOutput(RpTriStripMesh*, RpMesh*, RpTriStripData*)` | wave27 |
| langsung | 0x2C4968 | — | `SortPolygonsInTriListMesh(RpMesh*, RpMeshHeader*, void*)` | wave27 |
| langsung | 0x2C4C90 | — | `TriStripJoin(TriStripList*, int)` | wave27 |
| langsung | 0x2C4FAC | — | `TriStripBinEntryArrayCreate(unsigned int, MeshOpFreeLists*, Edge**, RpBuildMeshTriangle*)` | wave27 |
| langsung | 0x2C52A8 | — | `TriStripMarkTriUsed(TriBinEntry*, TriBinList*, int)` | wave27 |
| langsung | 0x2C53CC | — | `TriStripFollow(TriStripListEntry*, Edge*, TriBinList*, RpBuildMeshTriangle*, int)` | wave27 |
| langsung | 0x2C56F0 | — | `_rpTriStripGetStrip(RwLLLink*, RpTriStripPolygon**, RpTriStripPolygon**, RpTriStripPolygon**, unsigned short*, unsigned short*, unsigned short*)` | wave27 |
| parsial | 0x2C59A8 | — | `RpWorldSectorRender(RpWorldSector*)` | wave66 |
| parsial | 0x2C6158 | — | `WorldSectorRender(RpWorldSector*, void*)` | batch4_renderware |
| parsial | 0x2C63A8 | — | `WorldSectorDeinstanceAll(RpSector*)` | batch3_renderware |
| parsial | 0x2C6484 | — | `WorldSectorDestroyRecurse(RpSector*)` | batch3_renderware |
| langsung | 0x2C6D88 | — | `WorldOpen(void*, int, int)` | wave28 |
| langsung | 0x2C7258 | — | `WorldObjectOpen(void*, int, int)` | wave28 |
| langsung | 0x2C7764 | — | `readGeometryMesh(RwStream*, int, void*, int, int)` | wave27 |
| langsung | 0x2C77A0 | — | `writeGeometryMesh(RwStream*, int, void const*, int, int)` | wave27 |
| langsung | 0x2C77BC | — | `sizeGeometryMesh(void const*, int, int)` | wave27 |
| langsung | 0x2C77CC | — | `readSectorMesh(RwStream*, int, void*, int, int)` | wave27 |
| langsung | 0x2C7818 | — | `writeSectorMesh(RwStream*, int, void const*, int, int)` | wave27 |
| langsung | 0x2C7858 | — | `sizeSectorMesh(void const*, int, int)` | wave27 |
| langsung | 0x2C7880 | — | `readGeometryNative(RwStream*, int, void*, int, int)` | wave27 |
| langsung | 0x2C78AC | — | `writeGeometryNative(RwStream*, int, void const*, int, int)` | wave27 |
| langsung | 0x2C78B4 | — | `sizeGeometryNative(void const*, int, int)` | wave27 |
| langsung | 0x2C78B8 | — | `readWorldSectorNative(RwStream*, int, void*, int, int)` | wave27 |
| langsung | 0x2C78E4 | — | `writeWorldSectorNative(RwStream*, int, void const*, int, int)` | wave27 |
| langsung | 0x2C78EC | — | `sizeWorldSectorNative(void const*, int, int)` | wave27 |
| langsung | 0x2C8F00 | — | `RpGeometryIsCorrectlySorted(RpGeometry const*, int*)` | wave28 |
| langsung | 0x2C9124 | — | `RpGeometrySortByMaterial(RpGeometry const*, void (*)(RpGeometry const*, RpGeometry*, unsigned short*, unsigned short))` | wave28 |
| langsung | 0x2C9884 | — | `RpWorldSetDefaultSectorPipeline(RxPipeline*)` | wave28 |
| langsung | 0x2C98B4 | — | `RpAtomicSetDefaultPipeline(RxPipeline*)` | wave28 |
| langsung | 0x2C98E4 | — | `RpMaterialSetDefaultPipeline(RxPipeline*)` | wave28 |
| langsung | 0x2C9914 | — | `_rpWorldPipelineClose()` | wave28 |
| langsung | 0x2C992C | — | `_rpWorldPipelineOpen()` | wave28 |
| langsung | 0x2C9970 | — | `_rpWorldPipeAttach()` | wave28 |
| langsung | 0x2C9978 | — | `RegisterStream(RQVertexAttributeType, unsigned int, RQVertexAttributeFormat, bool, unsigned int, void*, bool)` | wave28 |
| langsung | 0x2C9B24 | — | `_rpGeometryNeedsPreciseSkin(RpGeometry const*, RpSkin*)` | wave28 |
| langsung | 0x2C9C54 | — | `_rpGeometryNativeWrite(RwStream*, RpGeometry const*)` | wave28 |
| parsial | 0x2CAB4C | — | `_rpGeometryNativeRead(RwStream*, RpGeometry*)` | wave89 |
| langsung | 0x2CB2BC | — | `_rpGeometryNativeSize(RpGeometry const*)` | wave28 |
| langsung | 0x2CB47C | — | `_rpWorldSectorNativeWrite(RwStream*, RpWorldSector const*)` | wave28 |
| langsung | 0x2CB4A4 | — | `_rpWorldSectorNativeRead(RwStream*, RpWorldSector*)` | wave28 |
| langsung | 0x2CB4AC | — | `_rpWorldSectorNativeSize(RpWorldSector const*)` | wave28 |
| langsung | 0x2CB4F8 | _rpGeometryStreamBuilder | `_rpGeometryStreamBuilder::WriteStreamInfo(RwStream*) const` | wave28 |
| parsial | 0x2CB5E0 | — | `_rxOpenGLDefaultAtomicAllInOneNode(RxPipelineNode*, RxPipelineNodeParam const*)` | batch3_renderware |
| parsial | 0x2CB7C8 | — | `openglAtomicAllInOnePipelineInit(RxPipelineNode*)` | batch4_renderware |
| parsial | 0x2CB820 | — | `_rxOpenGLAllInOneAtomicInstanceVertexArray(RxOpenGLMeshInstanceData*, RpAtomic const*, RpGeometry const*, RpGeometryFlag, int, int, unsigned char*, RwRGBA*, RwRGBA*)` | batch2_renderware |
| parsial | 0x2CBC2C | — | `_rxOpenGLDefaultAllInOneAtomicLightingCB(void*)` | batch_renderware |
| parsial | 0x2CBD80 | — | `openglDefaultAtomicInstanceCB(void*, RxOpenGLMeshInstanceData*, int, int)` | batch2_renderware |
| parsial | 0x2CBF78 | — | `openglDefaultAtomicReinstanceCB(void*, RwResEntry*, RpMeshHeader const*, int, int (*)(void*, RxOpenGLMeshInstanceData*, int, int))` | batch4_renderware |
| parsial | 0x2CBFC4 | — | `openglWorldSectorAllInOneNode(RxPipelineNode*, RxPipelineNodeParam const*)` | batch3_renderware |
| parsial | 0x2CC144 | — | `openglWorldSectorAllInOnePipelineInit(RxPipelineNode*)` | batch4_renderware |
| parsial | 0x2CC194 | — | `openglDefaultWorldSectorInstanceCB(void*, RxOpenGLMeshInstanceData*, int, int)` | batch3_renderware |
| parsial | 0x2CC4F0 | — | `openglDefaultWorldSectorLightingCB(void*)` | batch_renderware |
| langsung | 0x2CC614 | — | `_rpOpenGLLightPluginAttach()` | wave28 |
| parsial | 0x2CC6A4 | — | `_rwOpenGLLightsOpen()` | batch_renderware |
| parsial | 0x2CC7BC | — | `_rwOpenGLLightsClose()` | batch_renderware |
| parsial | 0x2CC850 | — | `_rwOpenGLLightsEnable(int)` | batch_renderware |
| parsial | 0x2CC8D8 | — | `_rwOpenGLLightsGlobalLightsEnable(RpLightFlag)` | batch_renderware |
| parsial | 0x2CCC48 | — | `_rwOpenGLLightsLocalLightEnable(RpLight const*)` | batch_renderware |
| parsial | 0x2CCED0 | — | `_rwOpenGLLightsSetMaterialProperties(RpMaterial const*, unsigned int)` | batch_renderware |
| langsung | 0x2CD07C | — | `RpOpenGLLightSetAttenuationParams(void*, RpOpenGLLightAttentuation const*)` | wave28 |
| langsung | 0x2CD09C | — | `RpOpenGLLightGetAttenuationParams(void const*)` | wave28 |
| langsung | 0x2CD0B4 | — | `RpOpenGLLightSetSoftSpotExponent(void*, float)` | wave28 |
| langsung | 0x2CD0D0 | — | `RpOpenGLLightGetSoftSpotExponent(void const*)` | wave28 |
| parsial | 0x2CD0F0 | — | `_rxOpenGLInstance(void*, void*, RwResEntry**, RpMeshHeader*, int, int (*)(void*, RxOpenGLMeshInstanceData*, int, int))` | batch3_renderware |
| parsial | 0x2CD634 | RxOpenGLMeshInstanceData | `RxOpenGLMeshInstanceData::DrawStored()` | batch4_renderware |
| langsung | 0x2CD6A8 | — | `_rpSkipBlendRender(bool)` | wave28 |
| langsung | 0x2CD6BC | — | `_rpSkipNonblendRender(bool)` | wave28 |
| parsial | 0x2CD6CC | — | `_rxOpenGLReinstance(void*, RpMeshHeader const*, RxOpenGLMeshInstanceData*, int, int (*)(void*, RxOpenGLMeshInstanceData*, int, int))` | wave69 |
| parsial | 0x2CD73C | — | `_rxOpenGLDefaultAllInOneRenderCB(RwResEntry*, void*, unsigned char, unsigned int)` | batch3_renderware |
| parsial | 0x2CD92C | — | `_rxOpenGLAllInOnePipelineInit(RxPipelineNode*)` | batch_renderware |
| parsial | 0x2CDA24 | — | `_rxOpenGLAllInOnePipelineTerm(RxPipelineNode*)` | batch_renderware |
| langsung | 0x2CDAE4 | — | `RxOpenGLAllInOneSetReinstanceCallBack(RxPipelineNode*, int (*)(void*, RwResEntry*, RpMeshHeader const*, int, int (*)(void*, RxOpenGLMeshInstanceData*, int, int)))` | wave28 |
| langsung | 0x2CDAF0 | — | `RxOpenGLAllInOneGetReinstanceCallBack(RxPipelineNode*)` | wave28 |
| langsung | 0x2CDAFC | — | `RxOpenGLAllInOneSetLightingCallBack(RxPipelineNode*, void (*)(void*))` | wave28 |
| langsung | 0x2CDB08 | — | `RxOpenGLAllInOneGetLightingCallBack(RxPipelineNode*)` | wave28 |
| langsung | 0x2CDB14 | — | `RxOpenGLAllInOneSetRenderCallBack(RxPipelineNode*, void (*)(RwResEntry*, void*, unsigned char, unsigned int))` | wave28 |
| langsung | 0x2CDB20 | — | `RxOpenGLAllInOneGetRenderCallBack(RxPipelineNode*)` | wave28 |
| langsung | 0x2CDB44 | — | `_rxWorldDevicePluginAttach()` | wave28 |
| langsung | 0x2CDB48 | — | `_rpCreatePlatformMaterialPipelines()` | wave28 |
| langsung | 0x2CDB50 | — | `_rpDestroyPlatformMaterialPipelines()` | wave28 |
| langsung | 0x2CDB54 | — | `_rpCreatePlatformWorldSectorPipelines()` | wave28 |
| langsung | 0x2CDBEC | — | `_rpDestroyPlatformWorldSectorPipelines()` | wave28 |
| langsung | 0x2CDC44 | — | `_rpCreatePlatformAtomicPipelines()` | wave28 |
| langsung | 0x2CDCE4 | — | `_rpDestroyPlatformAtomicPipelines()` | wave28 |
| langsung | 0x57405C | — | `NodeNamePluginAttach()` | wave28 |
| langsung | 0x574230 | — | `PipelinePluginAttach()` | wave28 |
| langsung | 0x574380 | — | `GetPipelineID(RpAtomic*)` | wave28 |
| langsung | 0x574390 | — | `SetPipelineID(RpAtomic*, unsigned int)` | wave28 |
| parsial | 0x6F4650 | — | `RpClumpGtaStreamRead(RwStream*)` | wave82 |
| parsial | 0x6F4904 | — | `ClumpAtomicGtaStreamRead(RwStream*, rwFrameList*, rpGeometryList*)` | batch4_renderware |
| parsial | 0x6F4A10 | — | `RpClumpGtaStreamRead1(RwStream*)` | batch2_renderware |
| parsial | 0x6F4BBC | — | `RpClumpGtaStreamRead2(RwStream*)` | wave81 |
| parsial | 0x6F4E38 | — | `RpClumpGtaCancelStream()` | wave138 |
| parsial | 0x6F5DDC | — | `SetLightsWithTimeOfDayColour(RpWorld*)` | wave81 |
| langsung | 0x6F6058 | — | `LightsDestroy(RpWorld*)` | wave28 |
| langsung | 0x6F6150 | — | `WorldReplaceNormalLightsWithScorched(RpWorld*, float)` | wave28 |
| langsung | 0x6F6194 | — | `WorldReplaceScorchedLightsWithNormal(RpWorld*)` | wave28 |
| langsung | 0x6F61D0 | — | `AddAnExtraDirectionalLight(RpWorld*, float, float, float, float, float, float)` | wave28 |
| langsung | 0x6F6300 | — | `RemoveExtraDirectionalLights(RpWorld*)` | wave28 |
| langsung | 0x6F6330 | — | `SetAmbientAndDirectionalColours(float)` | wave28 |
| langsung | 0x6F63C0 | — | `SetFlashyColours(float)` | wave28 |
| langsung | 0x6F64B0 | — | `SetFlashyColours_Mild(float)` | wave28 |
| langsung | 0x6F65B0 | — | `SetBrightMarkerColours(float)` | wave28 |
| langsung | 0x6F6628 | — | `ReSetAmbientAndDirectionalColours()` | wave28 |
| langsung | 0x6F6664 | — | `DeActivateDirectional()` | wave28 |
| langsung | 0x6F6678 | — | `ActivateDirectional()` | wave28 |
| langsung | 0x6F6690 | — | `SetAmbientColoursToIndicateRoadGroup(int)` | wave28 |
| langsung | 0x6F6720 | — | `SetFullAmbient()` | wave28 |
| langsung | 0x6F6738 | — | `SetAmbientColours()` | wave28 |
| langsung | 0x6F6750 | — | `SetAmbientColours(RwRGBAReal*)` | wave28 |
| langsung | 0x6F676C | — | `SetDirectionalColours(RwRGBAReal*)` | wave28 |
| langsung | 0x6F6788 | — | `SetLightColoursForPedsCarsAndObjects(float)` | wave28 |
| langsung | 0x6F686C | — | `SetLightsForInfraredVisionHeatObjects()` | wave28 |
| langsung | 0x6F68B0 | — | `StoreAndSetLightsForInfraredVisionHeatObjects()` | wave28 |
| langsung | 0x6F6924 | — | `RestoreLightsForInfraredVisionHeatObjects()` | wave28 |
| langsung | 0x6F6960 | — | `SetLightsForInfraredVisionDefaultObjects()` | wave28 |
| langsung | 0x6F69B0 | — | `SetLightsForNightVision()` | wave28 |
| parsial | 0x6F7908 | CMemoryMgr | `CMemoryMgr::InternalMalloc(unsigned long)` | wave68 |
| parsial | 0x6F7958 | CMemoryMgr | `CMemoryMgr::InternalRealloc(void*, unsigned long)` | batch2_renderware |
| parsial | 0x6F7CCC | CMemoryMgr | `CMemoryMgr::GetSizeOfHoles()` | wave67 |
| langsung | 0x6F7F84 | — | `CameraSize(RwCamera*, RwRect*, float, float)` | wave28 |
| langsung | 0x6F80C0 | — | `CameraDestroy(RwCamera*)` | wave28 |

### World/Streaming (201)

| Tier | Alamat | Class | Fungsi | Klaim sekarang |
|---|---|---|---|---|
| parsial | 0x52BB88 | Interior_c | `Interior_c::Furnish()` | batch8_gate |
| parsial | 0x52BBC8 | Interior_c | `Interior_c::CalcExitPts()` | batch2_world |
| parsial | 0x52C2CC | Interior_c | `Interior_c::AddPickups()` | batch2_world |
| parsial | 0x52C5A8 | Interior_c | `Interior_c::Exit()` | batch2_world |
| parsial | 0x52C5FC | Interior_c | `Interior_c::Unfurnish()` | batch2_world |
| parsial | 0x52C724 | Interior_c | `Interior_c::GetBoundingBox(FurnitureEntity_c*, CVector*)` | batch2_world |
| parsial | 0x52CFDC | Interior_c | `Interior_c::PlaceFurniture(Furniture_c*, int, int, float, int, int, int*, int*, unsigned char)` | batch3_world |
| parsial | 0x52D810 | Interior_c | `Interior_c::PlaceFurnitureOnWall(int, int, int, float, int, int, int, int, int*, int*, int*, int*, int*, int*)` | batch3_world |
| parsial | 0x52DA70 | Interior_c | `Interior_c::PlaceFurnitureInCorner(int, int, int, float, int, int, int, int*, int*, int*, int*, int*)` | batch3_world |
| parsial | 0x52DC48 | Interior_c | `Interior_c::PlaceObject(unsigned char, Furniture_c*, float, float, float, float)` | batch3_world |
| parsial | 0x52ECCC | Interior_c | `Interior_c::FurnishBedroom()` | batch3_world |
| parsial | 0x52F738 | Interior_c | `Interior_c::Bedroom_AddTableItem(int, int, int, int, int, int)` | batch3_world |
| parsial | 0x52F82C | InteriorGroup_c | `InteriorGroup_c::Exit()` | batch3_world |
| parsial | 0x52F9D4 | InteriorGroup_c | `InteriorGroup_c::DereferenceAnims()` | wave140 |
| parsial | 0x52FA1C | InteriorGroup_c | `InteriorGroup_c::Update()` | batch4_world |
| parsial | 0x52FBF0 | InteriorGroup_c | `InteriorGroup_c::CalcIsVisible()` | wave140 |
| parsial | 0x52FC60 | InteriorGroup_c | `InteriorGroup_c::SetupPaths()` | batch3_world |
| parsial | 0x5308E4 | InteriorGroup_c | `InteriorGroup_c::SetupPeds()` | batch4_world |
| parsial | 0x530968 | InteriorGroup_c | `InteriorGroup_c::UpdatePeds()` | batch2_world |
| parsial | 0x5309EC | InteriorGroup_c | `InteriorGroup_c::ReferenceAnims()` | wave140 |
| parsial | 0x530F30 | InteriorGroup_c | `InteriorGroup_c::FindClosestInteriorInfo(int, CVector, float, InteriorInfo_t**, Interior_c**, float*)` | batch2_world |
| parsial | 0x531218 | InteriorGroup_c | `InteriorGroup_c::Setup()` | batch2_world |
| parsial | 0x531510 | InteriorGroup_c | `InteriorGroup_c::SetupHousePeds()` | batch3_world |
| parsial | 0x531764 | InteriorGroup_c | `InteriorGroup_c::SetupShopPeds()` | batch3_world |
| parsial | 0x531938 | InteriorGroup_c | `InteriorGroup_c::SetupOfficePeds()` | wave140 |
| parsial | 0x531968 | InteriorGroup_c | `InteriorGroup_c::RemovePed(CPed*)` | batch_world |
| parsial | 0x531AE0 | InteriorGroup_c | `InteriorGroup_c::UpdateOfficePeds()` | batch2_world |
| parsial | 0x531DE0 | Interior_c | `Interior_c::FurnishKitchen()` | batch3_world |
| parsial | 0x532014 | Interior_c | `Interior_c::Kitchen_FurnishEdges()` | batch3_world |
| parsial | 0x53288C | Interior_c | `Interior_c::FurnishLounge()` | batch3_world |
| parsial | 0x5333E4 | Interior_c | `Interior_c::Lounge_AddTV(int, int, int, int)` | batch3_world |
| parsial | 0x5335F8 | Interior_c | `Interior_c::Lounge_AddSofaInfo(int, int, CEntity*)` | batch2_world |
| parsial | 0x53377C | Interior_c | `Interior_c::Lounge_AddChairInfo(int, int, CEntity*)` | batch_world |
| parsial | 0x533824 | Interior_c | `Interior_c::Lounge_AddHifi(int, int, int, int)` | batch3_world |
| parsial | 0x5338C0 | InteriorManager_c | `InteriorManager_c::Exit()` | wave48 |
| parsial | 0x53392C | InteriorManager_c | `InteriorManager_c::Update()` | wave48 |
| parsial | 0x533C84 | InteriorManager_c | `InteriorManager_c::GetVisibleEffects(InteriorEffectInfo_t*, int)` | wave48 |
| parsial | 0x533F48 | InteriorManager_c | `InteriorManager_c::PruneVisibleEffects(InteriorEffectInfo_t*, int, int, float)` | wave48 |
| parsial | 0x534250 | InteriorManager_c | `InteriorManager_c::GetBoundingBox(CEntity*, CVector*)` | wave48 |
| parsial | 0x5349B4 | InteriorManager_c | `InteriorManager_c::IsInteriorEffectVisible(C2dEffect*, CEntity*)` | wave48 |
| parsial | 0x534C2C | InteriorManager_c | `InteriorManager_c::AddSameGroupEffectInfos(InteriorEffectInfo_t*, int)` | wave48 |
| parsial | 0x534EEC | Interior_c | `Interior_c::FurnishOffice()` | batch3_world |
| parsial | 0x5350D0 | Interior_c | `Interior_c::Office_FurnishEdges()` | batch3_world |
| parsial | 0x535404 | Interior_c | `Interior_c::Office_FurnishCenter()` | batch3_world |
| parsial | 0x535504 | Interior_c | `Interior_c::Office_PlaceEdgeDesks(int, int, int, int, int)` | batch3_world |
| parsial | 0x5356C4 | Interior_c | `Interior_c::Office_PlaceDesk(int, int, int, int, unsigned char, int)` | batch3_world |
| parsial | 0x5358A8 | Interior_c | `Interior_c::Office_PlaceEdgeFillers(int, int, int, int, int)` | batch3_world |
| parsial | 0x535B20 | Interior_c | `Interior_c::Office_PlaceDeskQuad(int, int, int, int)` | batch3_world |
| parsial | 0x535C44 | Interior_c | `Interior_c::FurnishShop(int)` | batch4_world |
| parsial | 0x535D40 | Interior_c | `Interior_c::Shop_PlaceFixedUnits()` | batch3_world |
| parsial | 0x535E2C | Interior_c | `Interior_c::Shop_FurnishEdges()` | batch3_world |
| parsial | 0x536314 | Interior_c | `Interior_c::Shop_FurnishAisles()` | batch4_world |
| parsial | 0x536668 | Interior_c | `Interior_c::Shop_Place3PieceUnit(int, int, int, int, int)` | batch3_world |
| parsial | 0x53688C | Interior_c | `Interior_c::Shop_PlaceEdgeUnits(int, int, int, int)` | batch3_world |
| parsial | 0x53698C | Interior_c | `Interior_c::Shop_PlaceCounter(unsigned char)` | batch3_world |
| parsial | 0x536BD0 | Interior_c | `Interior_c::Shop_AddShelfInfo(int, int, int)` | batch2_world |
| parsial | 0x561D00 | InteriorManager_c | `InteriorManager_c::Init()` | wave48 |
| parsial | 0x561EDC | FurnitureManager_c | `FurnitureManager_c::Init()` | batch2_world |
| tidak | 0x561F94 | FurnitureManager_c | `FurnitureManager_c::LoadFurniture()` | wave81 |
| langsung | 0x6C0C68 | C2dEffect | `C2dEffect::PluginAttach()` | wave28 |
| parsial | 0x6C13F0 | CBirds | `CBirds::Update()` | wave85 |
| parsial | 0x6C1844 | CBirds | `CBirds::CreateNumberOfBirds(CVector, CVector, int, int, bool)` | wave86 |
| parsial | 0x6C1D6C | CBirds | `CBirds::Render()` | wave87 |
| parsial | 0x6C2710 | CClouds | `CClouds::Init()` | batch2_world |
| parsial | 0x6C2A10 | CClouds | `CClouds::Shutdown()` | wave152 |
| parsial | 0x6C2AF8 | CClouds | `CClouds::Render()` | batch4_world |
| parsial | 0x6C37FC | CClouds | `CClouds::RenderSkyPolys()` | batch4_world |
| parsial | 0x6C3E80 | CClouds | `CClouds::RenderBottomFromHeight()` | batch_world |
| parsial | 0x6C4974 | CClouds | `CClouds::VolumetricCloudsRender()` | batch4_world |
| parsial | 0x6C5384 | CClouds | `CClouds::MovingFog_Update()` | batch2_world |
| parsial | 0x6C552C | CClouds | `CClouds::MovingFogRender()` | batch4_world |
| parsial | 0x6C5CD4 | CCoronas | `CCoronas::Render()` | batch4_world |
| parsial | 0x6C647C | CCoronas | `CCoronas::RenderReflections()` | batch2_world |
| parsial | 0x6C6880 | CCoronas | `CCoronas::RenderOutGeometryBufferForReflections()` | wave165 |
| parsial | 0x6C6958 | CCoronas | `CCoronas::RenderSunReflection()` | batch_world |
| parsial | 0x6C7004 | CCoronas | `CCoronas::Init()` | batch_world |
| parsial | 0x6C75E4 | CCoronas | `CCoronas::DoSunAndMoon()` | batch2_world |
| parsial | 0x6CA130 | CMovingThings | `CMovingThings::Update()` | wave63 |
| parsial | 0x6CA494 | CEscalators | `CEscalators::Update()` | wave63 |
| parsial | 0x6CA4D4 | CMovingThings | `CMovingThings::Render_BeforeClouds()` | batch8_gate |
| parsial | 0x6CA4D8 | CPlaneTrails | `CPlaneTrails::Render()` | batch2_world |
| parsial | 0x6CA5E4 | CPlaneTrail | `CPlaneTrail::Render(float)` | wave74 |
| parsial | 0x6CA8DC | CEscalator | `CEscalator::SwitchOff()` | wave121 |
| parsial | 0x6CAAB4 | CEscalator | `CEscalator::Update()` | batch4_world |
| parsial | 0x6CB2D0 | CEscalator | `CEscalator::AddThisOne(CVector const&, CVector const&, CVector const&, CVector const&, bool, CEntity*)` | wave79 |
| parsial | 0x6D032C | CGlass | `CGlass::Update()` | batch2_world |
| parsial | 0x6D036C | CFallingGlassPane | `CFallingGlassPane::Update()` | batch_world |
| parsial | 0x6D05A0 | CGlass | `CGlass::Render()` | batch2_world |
| parsial | 0x6D06F0 | CFallingGlassPane | `CFallingGlassPane::Render()` | batch2_world |
| parsial | 0x6D0CE0 | CGlass | `CGlass::RenderHiLightPolys()` | wave161 |
| parsial | 0x6D0D84 | CGlass | `CGlass::RenderShatteredPolys()` | wave164 |
| parsial | 0x6D0E44 | CGlass | `CGlass::RenderReflectionPolys()` | wave164 |
| parsial | 0x6D0FB0 | CGlass | `CGlass::GeneratePanesForWindow(unsigned int, CVector, CVector, CVector, CVector, CVector, float, bool, bool, int, bool)` | batch2_world |
| parsial | 0x6D14F4 | CGlass | `CGlass::WindowRespondsToCollision(CEntity*, float, CVector, CVector, bool)` | batch3_world |
| parsial | 0x6D1820 | CGlass | `CGlass::WindowRespondsToSoftCollision(CEntity*, float)` | wave165 |
| parsial | 0x6D188C | CGlass | `CGlass::WasGlassHitByBullet(CEntity*, CVector)` | batch3_world |
| parsial | 0x6D1970 | CGlass | `CGlass::WindowRespondsToExplosion(CEntity*, CVector)` | batch3_world |
| parsial | 0x6D1A00 | CGlass | `CGlass::CarWindscreenShatters(CVehicle*, bool)` | batch3_world |
| parsial | 0x6D2214 | CGlass | `CGlass::FindWindowSectorList(CPtrList&, float*, CEntity**, float, float, float)` | batch_world |
| parsial | 0x6D2328 | CGlass | `CGlass::BreakGlassPhysically(CVector, float)` | batch3_world |
| parsial | 0x6D2A10 | CLines | `CLines::RenderLineNoClipping(float, float, float, float, float, float, unsigned int, unsigned int)` | wave117 |
| parsial | 0x6D2A84 | CLines | `CLines::RenderLineWithClipping(float, float, float, float, float, float, unsigned int, unsigned int)` | wave77 |
| parsial | 0x6D2C48 | CLines | `CLines::ImmediateLine2D(int, int, int, int, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char)` | wave74 |
| parsial | 0x6D5A64 | CPlayerSkin | `CPlayerSkin::RenderFrontendSkinEdit()` | — belum terklaim |
| parsial | 0x6D6068 | CPointLights | `CPointLights::RenderFogEffect()` | wave89 |
| parsial | 0x6D67A0 | CPointLights | `CPointLights::ProcessVerticalLineUsingCache(CVector, float*)` | wave73 |
| parsial | 0x6DB124 | CShadowCamera | `CShadowCamera::~CShadowCamera()` | batch2_world |
| parsial | 0x6DB124 | CShadowCamera | `CShadowCamera::~CShadowCamera()` | batch2_world |
| langsung | 0x6DB128 | CShadowCamera | `CShadowCamera::Destroy()` | wave28 |
| langsung | 0x6DB1A4 | CShadowCamera | `CShadowCamera::Create(int)` | wave28 |
| langsung | 0x6DB25C | CShadowCamera | `CShadowCamera::ReInitRasters()` | wave28 |
| langsung | 0x6DB2B4 | CShadowCamera | `CShadowCamera::SetFrustum(float)` | wave28 |
| langsung | 0x6DB31C | CShadowCamera | `CShadowCamera::SetLight(RpLight*)` | wave28 |
| langsung | 0x6DB388 | CShadowCamera | `CShadowCamera::SetCenter(RwV3d*)` | wave28 |
| parsial | 0x6DB428 | CShadowCamera | `CShadowCamera::Update(RpClump*, bool, CPed*)` | wave106 |
| parsial | 0x6DB6F8 | CShadowCamera | `CShadowCamera::InvertRaster()` | wave106 |
| parsial | 0x6DB81C | CShadowCamera | `CShadowCamera::DrawOutlineBorder(RwRGBA const&)` | wave106 |
| parsial | 0x6DBA20 | CShadowCamera | `CShadowCamera::Update(RpAtomic*)` | wave106 |
| parsial | 0x6DBAD8 | CShadowCamera | `CShadowCamera::MakeGradientRaster()` | wave106 |
| parsial | 0x6DBC84 | CShadowCamera | `CShadowCamera::ApplyAlphaMapToRaster()` | wave106 |
| parsial | 0x6DBD0C | CShadowCamera | `CShadowCamera::ShadowRasterRender(RwV2d*)` | wave106 |
| parsial | 0x6DBEF4 | CShadowCamera | `CShadowCamera::RasterResample(RwRaster*)` | wave106 |
| parsial | 0x6DC04C | CShadowCamera | `CShadowCamera::RasterGradient(RwRaster*)` | wave106 |
| langsung | 0x6DC1B4 | CRealTimeShadow | `CRealTimeShadow::~CRealTimeShadow()` | wave28 |
| langsung | 0x6DC1B4 | CRealTimeShadow | `CRealTimeShadow::~CRealTimeShadow()` | wave28 |
| langsung | 0x6DC220 | CRealTimeShadow | `CRealTimeShadow::Destroy()` | wave28 |
| langsung | 0x6DC28C | CRealTimeShadow | `CRealTimeShadow::Create(int, bool, int, bool)` | wave28 |
| parsial | 0x6DC400 | CRealTimeShadow | `CRealTimeShadow::SetShadowedObject(CPhysical*)` | wave109 |
| langsung | 0x6DC604 | CRealTimeShadow | `CRealTimeShadow::SetLightProperties(float, float, bool)` | wave28 |
| parsial | 0x6DC6F0 | CRealTimeShadow | `CRealTimeShadow::Update()` | wave109 |
| langsung | 0x6DC900 | CRealTimeShadow | `CRealTimeShadow::GetShadowRwTexture()` | wave28 |
| parsial | 0x6DC90C | CRealTimeShadow | `CRealTimeShadow::DrawBorderAroundTexture(RwRGBA const&)` | batch2_world |
| parsial | 0x6DC914 | CRealTimeShadow | `CRealTimeShadow::Render(int, float)` | wave109 |
| langsung | 0x6DC9C8 | CRealTimeShadowManager | `CRealTimeShadowManager::~CRealTimeShadowManager()` | wave28 |
| langsung | 0x6DC9C8 | CRealTimeShadowManager | `CRealTimeShadowManager::~CRealTimeShadowManager()` | wave28 |
| langsung | 0x6DC9F0 | CRealTimeShadowManager | `CRealTimeShadowManager::Init()` | wave28 |
| langsung | 0x6DCAB8 | CRealTimeShadowManager | `CRealTimeShadowManager::Exit()` | wave28 |
| parsial | 0x6DCC30 | CRealTimeShadowManager | `CRealTimeShadowManager::Update()` | wave107 |
| langsung | 0x6DCED0 | CRealTimeShadowManager | `CRealTimeShadowManager::ReInit()` | wave28 |
| parsial | 0x6DCFD8 | CRealTimeShadowManager | `CRealTimeShadowManager::DoShadowThisFrame(CPhysical*)` | wave107 |
| parsial | 0x6DD0C4 | CRealTimeShadowManager | `CRealTimeShadowManager::GetRealTimeShadow(CPhysical*)` | wave107 |
| parsial | 0x6DD170 | CShadows | `CShadows::Init()` | batch_world |
| parsial | 0x6DD6A4 | CShadows | `CShadows::StoreStaticShadow(unsigned long long, unsigned char, RwTexture*, CVector*, float, float, float, float, short, unsigned char, unsigned char, unsigned char, float, float, float, bool, float)` | batch4_world |
| parsial | 0x6DD99C | CShadows | `CShadows::GeneratePolysForStaticShadow(short)` | batch4_world |
| parsial | 0x6DDE2C | CShadows | `CShadows::StoreShadowForVehicle(CVehicle*, VEH_SHD_TYPE)` | batch4_world |
| parsial | 0x6DE444 | CShadows | `CShadows::StoreCarLightShadow(CVehicle*, int, RwTexture*, CVector*, float, float, float, float, unsigned char, unsigned char, unsigned char, float)` | batch4_world |
| parsial | 0x6DE5C4 | CShadows | `CShadows::StoreShadowForPedObject(CEntity*, float, float, float, float, float, float)` | batch_world |
| parsial | 0x6DE7E0 | CShadows | `CShadows::StoreRealTimeShadow(CPhysical*, float, float, float, float, float, float)` | batch2_world |
| parsial | 0x6DEC0C | CShadows | `CShadows::StoreShadowForPole(CEntity*, float, float, float, float, float, unsigned int)` | batch4_world |
| parsial | 0x6DEE7C | CShadows | `CShadows::SetRenderModeForShadowType(unsigned char)` | batch5_world |
| parsial | 0x6DEF10 | CShadows | `CShadows::RenderStoredShadows(bool)` | batch4_world |
| parsial | 0x6DF5E8 | CShadows | `CShadows::CastRealTimeShadowSectorList(CPtrList&, float, float, float, float, CVector*, float, float, float, float, short, unsigned char, unsigned char, unsigned char, float, float, CPolyBunch**, CRealTimeShadow*, unsigned char*)` | batch4_world |
| parsial | 0x6DF7C0 | CShadows | `CShadows::CastPlayerShadowSectorList(CPtrList&, float, float, float, float, CVector*, float, float, float, float, short, unsigned char, unsigned char, unsigned char, float, float, CPolyBunch**, unsigned char*, int)` | batch4_world |
| parsial | 0x6DF9BC | CShadows | `CShadows::CastShadowSectorList(CPtrList&, float, float, float, float, CVector*, float, float, float, float, short, unsigned char, unsigned char, unsigned char, float, float, CPolyBunch**, unsigned char*, int)` | batch4_world |
| parsial | 0x6DFBBC | RenderBuffer | `RenderBuffer::RenderStuffInBuffer()` | batch2_world |
| parsial | 0x6DFC60 | CShadows | `CShadows::RenderStaticShadows(bool)` | batch4_world |
| parsial | 0x6E0514 | CShadows | `CShadows::CastShadowEntityXY(CEntity*, float, float, float, float, CVector*, float, float, float, float, short, unsigned char, unsigned char, unsigned char, float, float, CPolyBunch**, unsigned char*, int)` | batch4_world |
| parsial | 0x6E2204 | CShadows | `CShadows::RenderExtraPlayerShadows()` | batch2_world |
| parsial | 0x6E25F4 | CShadows | `CShadows::RenderIndicatorShadow(unsigned long long, unsigned char, RwTexture*, CVector*, float, float, float, float, short)` | batch_world |
| parsial | 0x6E26E4 | CShadows | `CShadows::CastShadowEntityXYZ(CEntity*, CVector*, float, float, float, float, short, unsigned char, unsigned char, unsigned char, float, float, CPolyBunch**, CRealTimeShadow*, unsigned char*)` | batch4_world |
| parsial | 0x6E2E1C | CSkidmarks | `CSkidmarks::Init()` | wave70 |
| parsial | 0x6E2EBC | CSkidmarks | `CSkidmarks::Shutdown()` | batch5_world |
| parsial | 0x6E2FB4 | CSkidmarks | `CSkidmarks::Render()` | wave84 |
| parsial | 0x6E38AC | C3dMarkers | `C3dMarkers::User3dMarkersDraw()` | batch_world |
| parsial | 0x6E3B84 | C3dMarkers | `C3dMarkers::DirectionArrowsDraw()` | batch_world |
| parsial | 0x6E3F64 | CSpecialFX | `CSpecialFX::Init()` | batch2_world |
| parsial | 0x6E41DC | C3dMarkers | `C3dMarkers::Init()` | batch_world |
| parsial | 0x6E44A0 | CSpecialFX | `CSpecialFX::Shutdown()` | wave115 |
| parsial | 0x6E46B0 | CMirrors | `CMirrors::ShutDown()` | wave152 |
| parsial | 0x6E46F8 | CSpecialFX | `CSpecialFX::AddWeaponStreak(int)` | wave113 |
| parsial | 0x6E504C | C3dMarkers | `C3dMarkers::Update()` | wave142 |
| parsial | 0x6E50CC | CSpecialFX | `CSpecialFX::Render()` | batch4_world |
| parsial | 0x6E5274 | CBulletTraces | `CBulletTraces::Render()` | wave81 |
| parsial | 0x6E5844 | C3dMarkers | `C3dMarkers::Render()` | batch4_world |
| parsial | 0x6E5A30 | CCheckpoints | `CCheckpoints::Render()` | wave63 |
| parsial | 0x6E5A78 | CSpecialFX | `CSpecialFX::Render2DFXs()` | batch4_world |
| parsial | 0x6E6940 | CBrightLights | `CBrightLights::Render()` | batch2_world |
| parsial | 0x6E6FBC | CBrightLights | `CBrightLights::RenderOutGeometryBuffer()` | wave114 |
| parsial | 0x6E72E0 | C3dMarker | `C3dMarker::AddMarker(unsigned long long, unsigned short, float, unsigned char, unsigned char, unsigned char, unsigned char, unsigned short, float, short)` | batch2_world |
| parsial | 0x6E7460 | C3dMarker | `C3dMarker::DeleteMarkerObject()` | wave141 |
| parsial | 0x6E74A4 | C3dMarker | `C3dMarker::Render()` | batch2_world |
| parsial | 0x6E776C | C3dMarker | `C3dMarker::UpdateZCoordinate(CVector, float)` | batch2_world |
| parsial | 0x6E78A8 | C3dMarkers | `C3dMarkers::LoadMarker(char const*)` | batch_world |
| parsial | 0x6E7978 | C3dMarkers | `C3dMarkers::PlaceMarkerCone(unsigned long long, CVector&, float, unsigned char, unsigned char, unsigned char, unsigned char, unsigned short, float, short, unsigned char)` | batch4_world |
| parsial | 0x6E7A50 | C3dMarkers | `C3dMarkers::PlaceMarker(unsigned long long, unsigned short, CVector&, float, unsigned char, unsigned char, unsigned char, unsigned char, unsigned short, float, short, float, float, float, bool)` | batch4_world |
| parsial | 0x6E82CC | C3dMarkers | `C3dMarkers::PlaceMarkerSet(unsigned long long, unsigned short, CVector&, float, unsigned char, unsigned char, unsigned char, unsigned char, unsigned short, float, short)` | batch4_world |
| parsial | 0x6E8314 | CCheckpoint | `CCheckpoint::Render()` | wave86 |
| parsial | 0x6E8B80 | CMirrors | `CMirrors::BeforeConstructRenderList()` | batch4_world |
| parsial | 0x6E8E6C | CMirrors | `CMirrors::CreateBuffer()` | batch2_world |
| parsial | 0x6E9244 | CMirrors | `CMirrors::BeforeMainRender()` | batch4_world |
| parsial | 0x6E9380 | CMirrors | `CMirrors::RenderReflections()` | batch4_world |
| parsial | 0x6E95F4 | CMirrors | `CMirrors::RenderReflBuffer(bool)` | batch2_world |
| parsial | 0x6E974C | CMirrors | `CMirrors::RenderMirrorBuffer(bool)` | batch2_world |
| parsial | 0x6EF6AC | CWaterCannon | `CWaterCannon::PushPeds()` | wave85 |
| parsial | 0x6EFAD8 | CWaterCannon | `CWaterCannon::Render()` | wave89 |
| parsial | 0x6F054C | CWaterCannons | `CWaterCannons::Render()` | wave63 |
| tidak | 0x6F0BD8 | CWeather | `CWeather::Update()` | wave91 |
| tidak | 0x6F1D1C | CWeather | `CWeather::AddRain()` | wave87 |
| parsial | 0x6F2510 | CWeather | `CWeather::SetWeatherToAppropriateTypeNow()` | wave74 |
| parsial | 0x6F2668 | CWeather | `CWeather::AddSandStormParticles()` | wave77 |
| parsial | 0x6F2808 | CWeather | `CWeather::RenderRainStreaks()` | wave88 |
