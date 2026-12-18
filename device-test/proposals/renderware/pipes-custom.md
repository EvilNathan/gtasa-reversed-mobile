# pipes-custom — RenderWare `Pipes/` (185 fungsi belum-verified)

Worker 7/10 slice RENDERWARE. Sumber: `ledger/functions-arm64.csv`
(subsystem=`RenderWare`, status!=`verified`, `source_file_dwarf`
diawali `Pipes/` = **185 baris**, dihitung via python csv; semua
status `reversed`, 172 alamat unik — 13 baris ekstra adalah alias
C1/C2 dan D1/D2 berbagi badan, plus 2 `__cxx_global_array_dtor`).
Implementasi: `source/game/Renderer/{CustomCarEnvMapPipeline,
CustomBuildingDNPipeline,CustomBuildingPipeline,
CustomBuildingRenderer,CarFXRenderer,GrassRenderer,
PPTriPlantBuffer,PlantMgr,PlantSurfPropMgr,PlantColEntEntry,
PlantLocTri,PCPlantsMgrFree}.cpp`. Pola adapter:
`device-test/native/tests/test_rwcore.cpp` (buffer fabrikasi, tanpa
engine) dan `test_rw2.cpp` (fake `RwGlobals` per sisi + recording
stub, pointer dinormalisasi). Draft kode: `pipes-custom.cpp` di
folder ini (62 mangled kelas A terimplementasi, lolos
`g++ -fsyntax-only`; belum di-wire ke CMake/cases.inc).

Di luar slice (jangan ikut klaim): `_GLOBAL__sub_I_PC_GrassRenderer.cpp`
(subsystem Library/CRT), `CCarFXRenderer::Set/GetFxEnvMapLightMult`,
`CCustomBuildingRenderer::Update/UpdateDayNightBalanceParam`,
`CCustomCarEnvMapPipeline::SetCustomEnvMapPipeMaterialDataDefaults`
— ketiganya `source_file_dwarf` header `AndNSight/...`, bukan `Pipes/`.

## Hitungan

| Kelas | Arti | Jumlah |
|---|---|---|
| A bisa-A/B-langsung | fixture fabrikasi (material/atomic/pool/list/stream) + global ter-seed kedua sisi; jalur utama terjangkau, tanpa GL/device/file game | **137** |
| B parsial | hanya subset cabang jujur (early-return/kosong/null) atau fixture tambahan belum terbukti (F-PIPE, sektor CWorld, flush-draw); subset TIDAK boleh menaikkan `verified` sendirian | **42** |
| C tidak-bisa (terisolasi) | butuh TXD/raster/GL-matrix/TXD-database nyata, atau simbol lokal duplikat ambigu | **6** |
| Total | | **185** |

Per file: CustomCarEnvMapPipeline 45 (A39/B5/C1),
CustomBuildingDNPipeline 35 (A26/B7/C2), PC_PlantsMgr 32
(A17/B13/C2), PC_GrassRenderer 25 (A17/B8), CustomBuildingPipeline
20 (A16/B4), CarFXRenderer 13 (A9/B3/C1), CustomBuildingRenderer 9
(A7/B2), PC_PlantsMgr_overlay 6 (A6).

Kejujuran klaim: kelas A di sini bukan "murni tanpa state" — banyak
yang bergantung fixture F-MAT/F-POOL/F-ATM/F-PLUGIN di bawah yang
belum terbukti di perangkat untuk slice ini. Bila satu fixture
gagal di perangkat (mis. registrasi plugin urutan module-open),
fungsi terkait turun ke B, bukan dipaksa. Kelas B yang fixture-nya
lengkap dan terbukti (F-PIPE untuk CreatePipe, sektor+entity untuk
cache-update) bisa naik A sesudahnya.

## Fixture yang dibutuhkan

### F-MAT — material fabrikasi + offset seed
Buffer material 0x80 per sisi (RpMaterial asli 0x28: texture +0,
color +8, pipeline +0x10, surfaceProps +0x18/+0x1C/+0x20 — **+0x1C
dipakai ulang sebagai flags pipeline** oleh CustomPipeMaterialSetup,
refCount +0x24; plugin data sesudahnya). Seed kedua sisi:
`ms_envMapPluginOffset=0x40`, `ms_specularMapPluginOffset=0x48`,
`ms_envMapAtmPluginOffset=0x40` (di atomic), `MatFXMaterialDataOffset=0x50`
(data MatFX fabrikasi 0x58: texture env +0x08, flags +0x50; nilai 2 =
rpMATFXEFFECTENVMAP). Env data 0x10 (int8 scale/trans fixed-point
x8, uint8 shininess /255, frame +6, texture +8), spec data 0x10
(float +0, texture +8). Nilai tepi wajib: scale/trans trunc toward
zero + wrap int8 (20.0, -20.0, ±0.0624), shininess 0/0.5/1/1.5/-0.25
(wrap uint8), slot null/fake/pooled, texture sentinel 0xCCCC… pada
car MaterialSetup (flags=1 tanpa tes byte nama), byte nama +0x20
`0x78` ('x') → flags 2.

### F-POOL — pool CPool fabrikasi (pengganti CreatePipe)
`CustomCarEnvMapPool<T>` 0x20 (objects +0, flags +8, size +0x10,
freeIndex +0x14 init -1, ownsArrays +0x18). Adapter alokasi
objects+flags sendiri (mis. 16 slot, flags 0x80 = bebas gen 0),
tulis pointer ke `m_gEnvMapPipeMatDataPool` /
`m_gEnvMapPipeAtmDataPool` / `m_gSpecMapPipeMatDataPool` kedua sisi,
seed `fakeEnvMapPipeMatData` defaults (8,8,8,8,0xFF,frame 0,tex
null; `__pad0` +5 tidak ditulis defaults asli — seed 0 agar
snapshot bersih). Bandingkan: slot ternormalisasi
(null/fake/indeks pool), isi data, flags pool (generation low-7-bit
naik saat alloc, bit7 bebas), freeIndex. Kasus pool-penuh: size
kecil (2) → Duplicate menyimpan null, copy-CB env-material fallback
fake, copy-CB atomic/spec menyimpan null. Ini yang membuat
setter/getter/plugin-CB kelas A tanpa Rx pipeline sama sekali.

### F-ATM — atomic/geometry/matlist fabrikasi
Atomic 0xA8 (frame +8, geometry +0x30, renderCallBack +0x70,
pipeline +0xA0, parent/clump +0x58), geometry (flags +0x10,
lockedSinceLastInst +0x14, numVertices +0x1C, numTexCoordSets
+0x24, matList materials +0x28/num +0x30, preLitLum +0x40,
vertexBuffer +0x88, morphTarget +0xA0), matlist array pointer ke
material F-MAT. Seed `ObjPipeline` ketiga pipeline ke sentinel
adapter yang sama kedua sisi; bandingkan atomic+0xA0 == sentinel.
`SetPipelineID/GetPipelineID` membaca offset file-static
`gPluginOffset` (init -1 → deref atomic-1): wajib panggil
`PipelinePluginAttach()` (di luar slice) dulu di fake-engine, atau
AtomicSetup/Is*Attached turun B. `RpGeometryForAllMaterials` dan
`RpClumpForAllAtomics` asli jalan di atas matlist/atomic-list
fabrikasi (preseden rw2 clump: RpClumpCreate+AddAtomic, atau list
manual). HasDayNightData: flags geometry bit 0x208 keduanya →
DN; selain itu extra-colour ptr + preLitLum keduanya non-null.

### F-PLUGIN — fake-engine rw2 (register/stream)
`openEngine` test_rw2 (RwGlobals fabrikasi per sisi, memory/string/
file table libc, stdFunc recording stub) + module-open berurutan:
plugin registry → register plugin slice → stream/texture/raster/
material/geometry/clump module-open (preseden rw2 material/clump:
registrasi sebelum module-open agar freelist entry size memuat
plugin data). Untuk RegisterPlugin (car: env-mat 0x253F2FC,
env-atm 0x253F2F4, spec-mat 0x253F2F6, slot 8 byte) dan
ExtraVertColourPluginAttach (geometry 0x253F2F9, data 0x18):
bandingkan offset hasil + fake defaults; panggilan kedua dalam
case yang sama = duplikat id, perilaku error dibandingkan apa
adanya (fork-per-case menjaga registry bersih antar case).
**Catatan integrator:** `openEngine`/`memStreamWrite/Read` masih
anonymous-namespace di test_rw2.cpp — ekstrak ke header bersama
atau duplikasi; draft .cpp slice ini sengaja tidak memakainya.

### F-STREAM — memory stream rw2
Stream CB env-mat (0x20: 5 float + texture pointer mentah;
shininess hanya fraksi; data == fake defaults tidak di-pool;
`__pad0` pooled = sampah stack — mask byte +5; write: pad +0x14
tak terinisialisasi — mask), spec-mat write (0x1C: float + nama
24 byte dari texture+0x20, buffer nol), extra-vert-colour
(hasColours + day colours numVertices*4, night = salinan preLit;
write quirk: header 8 byte = 8 byte pertama array warna itu
sendiri — jangan uji colours null, itu baca null 8 byte di asli;
getSize numVertices*4+4 / 0; read hasColours=0 length<5 dan
length kelipatan 4 saja — length lain loop tak berhenti di asli).
Alokasi warna via `CMemoryMgr::Malloc` (= malloc) kedua sisi.

### F-TEX — texture fabrikasi
Buffer 0x68 (raster +0, name +0x20, filterAddressing +0x60 —
setter menulis uint16 0x1102, refCount +0x64). Seed refCount ≥3
agar `RwTextureDestroy` hanya decrement (refCount turun ke 1 +
raster dbEntry menyentuh raster DB; ke 0 = annihilate/freelist
texture module). Dirt: seed `ms_aDirtTextures[16]` sentinel,
`RwEngineInstance+0x210` = strcmp adapter kedua sisi,
modelInfo dirt array 64 pointer di +0x438, level sebagai integer
mentah di slot `void* data` (tanpa bounds check — uji 0..15 saja).

### F-LIST / F-SURF — plant list & surface table
Node LocTri 0x60 (V1/V2/V3 +0/+0xC/+0x18, center +0x24, radius
+0x30, seed[3] +0x34, maxPlants[3] +0x40, surface +0x46, lighting
+0x47, bitfield +0x48, next +0x50, prev +0x58), ColEntEntry 0x28
(entity +0, locTriArray +8, numTris +0x10, next +0x18, prev +0x20).
Pointer dinormalisasi ke indeks node; head global
(`m_Close/UnusedColEntListHead`, `m_UnusedLocTriListHead`,
`m_CloseLocTriListHead[4]`) di-seed per sisi. SurfProp: tabel
`m_SurfPropTab[57]` stride 0x7C (slotID +0, plantData[3] stride
0x28: modelID +0, textureID +2, color +4, intensity +8, scaleXY
+0xC, scaleZ +0x10, density +0x1C), `m_SurfPropPtrTab[178]`,
`m_countSurfPropsAllocated` — seed ketiganya kedua sisi; padding
plantData di-mask saat snapshot Initialise. ReloadConfig:
normalisasi 256 LocTri + 40 ColEnt ke indeks, periksa quirk
m_nLighting/bit creates* tidak dibersihkan.

### F-GLOB — global seed kedua sisi (dan yang shared)
Seed kedua sisi via data symbol (orig + rev_): plugin offset,
pool pointer, fake data, ObjPipeline x3, `m_fDNBalanceParam`,
`ms_aDirtTextures`, grass `m_vecCameraPos/m_closeDist/m_farDist`
(init 10.0)/`m_windBending`, plant list head/scanCode/ambient,
surfprop tabel/count, `MatFXMaterialDataOffset`, `CWeather::Wind`,
`CTimer::m_snTimeInMilliseconds`, `CTimeCycle::m_CurrentColours`,
`CGame::currArea`, `CWorld::ms_aSectors/ms_nCurrentScanCode`,
`CModelInfo::ms_modelInfoPtrs`, `_rwOpenGLLightingEnabled/
ColorMaterialEnabled/OpaqueBlack`, `RasterExtOffset`, `g_fx`
(FxQuality), `MobileSettings::settings` (+0x128), `CMirrors::
TypeOfMirror/reflBuffer`, `pDirect` (+2 bit0).
**Shared (tidak terdefinisi di libdtrev, mengikat original
RTLD_GLOBAL — seed sekali via origFn, restore sesudah case,
urutan orig→rev tidak boleh saling mengotori):** `WindTabel[16]`,
`gfLaRiotsLightMult`, `g_surfaceInfos` (m_surfaceInfos +0x90,
createsPlants/createsObjects per surfaceId), `g_procObjMan`
(m_numProcSurfaceInfos=0 → ProcessTriangleAdded=0/Removed no-op),
`carLodLerp`, `g_realTimeShadowMan` (+0x148 shadow byte),
`RwHackNoCompressedTexCoords`. Verifikasi nm atas
`device-test/build/libgtarev_prefixed.a`: nama-nama itu `U` tanpa
prefix rev_, sisanya `B/D rev_…`.

### F-PIPE — Rx pipeline (belum terbukti, kunci B→A)
CreatePipe/CreateCustomObjPipe x3 + Initialise/Shutdown pembungkus:
`RxPipelineCreate` butuh pipe-globals module (`_rxPipelineGlobalsOffset`,
pipesFreeList) yang belum dibuka rw2; node definition OpenGL
all-in-one statik, lock/add-fragment/unlock, find-node-by-name,
set instance/render callback, id +0x40/+0x44 (car 0x53F2009A,
DN 0x53F20098, plain 0x53F2009C). Bila pipe module bisa dibuka di
fake-engine tanpa device, bandingkan non-null + id + callback
terpasang (baca node), lalu DestroyPipe. Sampai itu terbukti di
perangkat: B, subset ObjPipeline/pool null saja yang aman.

## Temuan yang memengaruhi desain tes

- **Helper komputasi murni yang benar-benar bebas state sedikit:**
  getter/setter fixed-point env (x8 /255), MoveLocTri/MoveColEnt,
  FindInCache, Dbg* return-1, AllocSurfProperties, tab grass,
  SwapColors, GetExtra*Ptr, UsesThisPipeline. Sisanya kelas A
  karena fixture, bukan karena murni. Math piksel dirt
  (`add + level*byte/16`), fade alpha grass, barycentric
  GenPointInTriangle, triCloseToCamera, ambientByte, balance
  day/night — semua inline tanpa simbol sendiri, hanya teruji
  lewat fungsi induknya (dirt = C, jadi math-nya tak terjangkau).
- **Render/instance CB tidak bisa di-stub:** emu_*/_rwOpenGL*/
  DrawStored adalah panggilan langsung (bukan tabel stdFunc rw2),
  jadi recording-stub rw2 tidak berlaku. Subset B yang jujur:
  count=0, alpha=0 skip, geometry-flag return, reinstance
  lockedSinceLastInst, vertexBuffer path. DN RenderCB count=0 pun
  tetap memanggil emu_SetSecondVertexColor dua kali. Car RenderCB
  membaca GetAtomicId dua kali, pDirect, shadow byte, mobile
  settings, carLodLerp (shared), frame LTM untuk translasi env —
  seed semua itu pun mesh loop tetap GL nyata.
- **State global env-map:** fakeEnvMapPipeMatData bersama
  (copy-on-write Duplicate), tiga pool, ObjPipeline per pipeline,
  doPop file-static DN (tak ada simbol — hanya teramati lewat
  urutan SetEnvMapTexture/ResetEnvMap/SetReflMap), m_fDNBalanceParam
  (di luar slice penulisnya: Update clock), m_EnvMapLightingMult
  (penulis di luar slice). Urutan case dalam satu fork harus
  deterministik; jangan andalkan state sisa case lain.
- **State plant/grass:** PPTriPlantBuffer file-static di Grass TU
  (AddTriPlant tak teramati langsung — hanya lewat flush),
  _pPlantTexture file-static, function-local static
  RandomSeed (CalculateWindBending; srand sebelum first-call tiap
  sisi), nUpdateEntCache/nLocTriSkipCounter (Update; desain urutan
  panggilan identik, termasuk wrap &0x1F/&7), m_scanCode naik tiap
  Update/PreUpdate. rand/srand libc bersama kedua sisi: srand(seed)
  ulang persis sebelum panggilan orig dan rev (DrawTriPlants
  srand(plant.seed) sendiri; FlushBuffer menyimpan+memulihkan
  seed — bandingkan urutan rand sesudah flush).
- **Quirk yang wajib jadi kasus, bukan dihindari:** setter
  SetFxEnvTexture null menyalin MatFX texture (car: pooled copy
  dibebaskan + slot balik fake bila tex null/shininess 0);
  pluginSpec CB mengabaikan argumen offset (pakai global);
  extra-vert ctor offset <1 (termasuk 0 valid) melewatkan zeroing;
  stream-write extra-vert header = data warna; AllocSurfProperties
  flag nonzero hanya reset count, surfaceId tanpa bounds check
  (uji dalam rentang saja); GetPPTriPlantPtr return unchecked
  (count negatif termasuk); AddTriPlant menyalin 0x64 dari 0x68;
  ReloadConfig tidak membersihkan lighting/creates bit;
  LocTri::Add objects-only (bits==2) seed/count basi, total==0
  demote/return null dengan tri termutasi di unused list;
  Release head-tri dengan prop null = deref (jangan uji);
  RemapDirt/MaterialRemapDirtCB level tanpa bounds check.
- **_ZL tidak diklaim** (kebijakan test_rw2: statik TU bisa
  resolve ke badan TU lain karena --allow-multiple-definition):
  customCarPipelineSetupAtomicCB, setMatColourAndTextureCB,
  _CalcDistanceSqrToEntity = B indirek lewat pemanggil publik.
  Dua __cxx_global_array_dtor = C: nama sama 32x/3x di ledger,
  OrigSym fallback mengambil entri ledger pertama, rev tidak
  uniq-globalize di build_apk.sh — identitas TU tidak bisa
  dibuktikan walau badannya bare ret.
- **DrawTriPlants B-kuat:** atomic/frame/geometry/material
  fabrikasi + renderCallBack recording di atomic+0x70 +
  RpGeometryForAllMaterials asli + RwFrameTranslate (butuh frame
  module fake-engine) + g_fx quality seed (farDist separuh bila
  quality ≤1) bisa menguji dist/fade alpha/warna/barycentric/
  scale/wind matrix sampai callback. Callback render pipeline
  asli tidak jalan, jadi tetap B sampai integrator memutuskan
  recording-callback cukup untuk klaim (preseden vtable slice lain
  bilang cukup — keputusan integrator, bukan worker ini).
- **Plant cache/process B:** _ColEntityCache_Update memindai
  sektor CWorld 120x120 (CSector 0x10, building list +0) di
  sekitar kamera ±340, entity (modelIndex +0x32, scanCode +0x48,
  areaCode +0x4B, flag proc-object), modelInfo (flags +0x2C bit
  0x200 plant-friendly, colModel +0x30, GetModelType virtual),
  colModel sphere (centre +0x18, radius +0x24) untuk
  _CalcDistanceSqrToEntity (radius hanya dikurang bila dist >
  radius). Sektor kosong + close-list fabrikasi menguji
  keep/release + scan-code wrap 0xFFFF; AddEntry/ReleaseEntry
  menyentuh pool reference entity (RegisterReference/
  CleanUpOldReference) — subset colData null/numTris<1 aman,
  jalur penuh B. ProcessSections: section record 0x1C sebelum
  count word m_modelSec, TransformPoints + TestSphereBox asli.
- **Shutdown/Initialise pembungkus mengikuti kelas anaknya:**
  CarFX Initialise/RegisterPlugins/PreRenderUpdate =
  CreatePipe/RegisterPlugin/PreRenderUpdate car; BuildingRenderer
  Initialise = plain lalu DN CreatePipe (short-circuit), Shutdown
  = DestroyPipe x2, PluginAttach = ExtraVertColourPluginAttach.

## Risiko

1. Fixture F-PLUGIN/F-PIPE belum terbukti untuk slice ini; urutan
   module-open yang salah = offset plugin bergeser/freelist salah
   ukuran di kedua sisi secara sama (lolos palsu) atau crash satu
   sisi. Mitigasi: bandingkan offset absolut, bukan hanya sama.
2. Global shared (WindTabel, g_surfaceInfos, g_procObjMan, dll.)
   mengotori sisi rev bila urutan orig mengubahnya; seed+restore
   wajib, dan case yang memutasi proc-obj nyata tidak boleh jalan.
3. Pool fabrikasi ownsArrays=false: DestroyPipe atas pool adapter
   = operator delete atas memori adapter — jangan panggil
   DestroyPipe sesudah F-POOL kecuali subset null.
4. Texture refCount seed <3 atau raster non-null dbEntry →
   RwTextureDestroy masuk jalur annihilate/DB yang tidak
   dibandingkan; jaga refCount ≥3 dan raster null/sentinel aman.
5. Float: sin/sqrt libm sama, tapi original memakai tabel aproksimasi
   di jalur lain; pakai expectF32/expectMem toleransi framework,
   sentinel pad besar (preseden rwcore) agar pad tak lolos toleransi.
6. Alias C1/C2/D1/D2: klaim DT_TEST harus menyebut kedua mangled
   bila keduanya mau naik verified; satu badan, dua baris ledger.

## Klasifikasi per fungsi (185)

### Pipes/PC_PlantsMgr.cpp (32: A17/B13/C2)

| Alamat | Fungsi | Kelas | Alasan / fixture |
|---|---|---|---|
| 0x232E00 | `__cxx_global_array_dtor` | C | simbol lokal duplikat 32x di ledger; rev tidak uniq-globalize, identitas TU ambigu |
| 0x232E04 | `__cxx_global_array_dtor.3` | C | simbol lokal duplikat 3x di ledger; identitas TU ambigu |

### Pipes/CarFXRenderer.cpp (13: A9/B3/C1)

| Alamat | Fungsi | Kelas | Alasan / fixture |
|---|---|---|---|
| 0x38B080 | `CCarFXRenderer::Initialise()` | B | CreatePipe Rx (F-PIPE belum terbukti) |
| 0x38B09C | `CCarFXRenderer::Shutdown()` | B | subset dirt null+ObjPipeline null; destroy tekstur/pipe nyata dikecualikan |
| 0x38B1BC | `CCarFXRenderer::RegisterPlugins()` | A | F-PLUGIN fake-engine rw2, offset+fake-defaults dibandingkan |
| 0x38B1D8 | `CCarFXRenderer::PreRenderUpdate()` | A | F-EMPTY badan kosong/return konstan |
| 0x38B1DC | `CCarFXRenderer::CustomCarPipeAtomicSetup(RpAtomic*)` | A | F-ATM atomic/geometry/matlist+ObjPipeline sentinel+PipelinePluginAttach |
| 0x38B1E0 | `CCarFXRenderer::CustomCarPipeClumpSetup(RpClump*)` | A | F-ATM atomic/geometry/matlist+ObjPipeline sentinel+PipelinePluginAttach |
| 0x38B210 | `customCarPipelineSetupAtomicCB(RpAtomic*, void*)` | B | _ZL: hanya indirek via ClumpSetup, jangan klaim (kebijakan rw2) |
| 0x38B214 | `CCarFXRenderer::SetCustomFXAtomicRenderPipelinesVMICB(RpAtomic*, void*)` | A | F-ATM atomic/geometry/matlist+ObjPipeline sentinel+PipelinePluginAttach |
| 0x38B238 | `CCarFXRenderer::IsCCPCPipelineAttached(RpAtomic*)` | A | F-ATM atomic/geometry/matlist+ObjPipeline sentinel+PipelinePluginAttach |
| 0x38B27C | `CCarFXRenderer::InitialiseDirtTexture()` | C | butuh TXD vehicle+vehiclegrunge256+raster lock/CopyTexture nyata; math piksel inline tanpa simbol sendiri |
| 0x38B408 | `CCarFXRenderer::MaterialRemapDirtCB(RpMaterial*, void*)` | A | F-TEX dirt tab seed+texture name/refcount, RwEngineInstance+0x210=strcmp |
| 0x38B46C | `CCarFXRenderer::AtomicRemapDirtCB(RpAtomic*, void*)` | A | F-TEX dirt tab seed+texture name/refcount, RwEngineInstance+0x210=strcmp |
| 0x38B4A4 | `CCarFXRenderer::RemapDirt(CVehicleModelInfo*, unsigned int)` | A | F-TEX dirt tab seed+texture name/refcount, RwEngineInstance+0x210=strcmp |

### Pipes/CustomBuildingRenderer.cpp (9: A7/B2/C0)

| Alamat | Fungsi | Kelas | Alasan / fixture |
|---|---|---|---|
| 0x38B4F4 | `CCustomBuildingRenderer::CCustomBuildingRenderer()` | A | F-EMPTY buffer this sentinel |
| 0x38B4F4 | `CCustomBuildingRenderer::CCustomBuildingRenderer()` | A | F-EMPTY buffer this sentinel |
| 0x38B4F8 | `CCustomBuildingRenderer::~CCustomBuildingRenderer()` | A | F-EMPTY buffer this sentinel |
| 0x38B4F8 | `CCustomBuildingRenderer::~CCustomBuildingRenderer()` | A | F-EMPTY buffer this sentinel |
| 0x38B4FC | `CCustomBuildingRenderer::Initialise()` | B | CreatePipe plain+DN (F-PIPE) |
| 0x38B520 | `CCustomBuildingRenderer::Shutdown()` | B | DestroyPipe x2; subset ObjPipeline null |
| 0x38B534 | `CCustomBuildingRenderer::PluginAttach()` | A | F-PLUGIN fake-engine rw2, offset+fake-defaults dibandingkan |
| 0x38B550 | `CCustomBuildingRenderer::AtomicSetup(RpAtomic*)` | A | F-ATM atomic/geometry/matlist+ObjPipeline sentinel+PipelinePluginAttach |
| 0x38B5A8 | `CCustomBuildingRenderer::IsCBPCPipelineAttached(RpAtomic*)` | A | F-ATM atomic/geometry/matlist+ObjPipeline sentinel+PipelinePluginAttach |

### Pipes/MBR/CustomBuildingDNPipeline.cpp (35: A26/B7/C2)

| Alamat | Fungsi | Kelas | Alasan / fixture |
|---|---|---|---|
| 0x38B7A8 | `CCustomBuildingDNPipeline::CCustomBuildingDNPipeline()` | A | F-EMPTY buffer this sentinel |
| 0x38B7A8 | `CCustomBuildingDNPipeline::CCustomBuildingDNPipeline()` | A | F-EMPTY buffer this sentinel |
| 0x38B7AC | `CCustomBuildingDNPipeline::~CCustomBuildingDNPipeline()` | A | F-EMPTY buffer this sentinel |
| 0x38B7AC | `CCustomBuildingDNPipeline::~CCustomBuildingDNPipeline()` | A | F-EMPTY buffer this sentinel |
| 0x38B7B0 | `CCustomBuildingDNPipeline::CreatePipe()` | B | F-PIPE: Rx create/lock/fragment/node-callback |
| 0x38B7DC | `CCustomBuildingDNPipeline::CreateCustomObjPipe()` | B | F-PIPE |
| 0x38B8A0 | `CCustomBuildingDNPipeline::DestroyPipe()` | B | subset null; _rxPipelineDestroy nyata dikecualikan |
| 0x38B8D0 | `CCustomBuildingDNPipeline::CustomPipeMaterialSetup(RpMaterial*, void*)` | A | F-MAT + MatFXMaterialDataOffset seed (flags 0/2, shininess, spec) |
| 0x38B990 | `CCustomBuildingDNPipeline::SetFxEnvTexture(RpMaterial*, RwTexture*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38BA04 | `CCustomBuildingDNPipeline::GetFxEnvShininess(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38BA38 | `CCustomBuildingDNPipeline::GetFxEnvTexture(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38BA5C | `CCustomBuildingDNPipeline::CustomPipeAtomicSetup(RpAtomic*)` | A | F-ATM atomic/geometry/matlist+ObjPipeline sentinel+PipelinePluginAttach |
| 0x38BAB0 | `CCustomBuildingDNPipeline::UsesThisPipeline(RpAtomic*)` | A | F-ATM atomic/geometry/matlist+ObjPipeline sentinel+PipelinePluginAttach |
| 0x38BACC | `CCustomBuildingDNPipeline::CustomPipeInstanceCB(void*, RxOpenGLMeshInstanceData*, int, int)` | B | subset early-return (reinstance/vertexBuffer); jalur penuh emu_Arrays+instance vertex GL |
| 0x38BCF8 | `CCustomBuildingDNPipeline::CustomPipeRenderCB(RwResEntry*, void*, unsigned char, unsigned int)` | B | subset count=0/alpha=0; mesh loop emu/render-state/DrawStored nyata |
| 0x38BF50 | `SetEnvMapTexture(RwTexture*, float, float, float, RwV2d)` | C | emu_SetEnvMap+SetNormalMatrix GL nyata, tak ada subset aman teramati |
| 0x38BFC8 | `ResetEnvMap()` | B | subset doPop; emu_ResetEnvMap+glPopMatrix nyata, doPop file-static tak teramati langsung |
| 0x38BFF8 | `CCustomBuildingDNPipeline::ExtraVertColourPluginAttach()` | A | F-PLUGIN fake-engine rw2, offset+fake-defaults dibandingkan |
| 0x38C09C | `CCustomBuildingDNPipeline::pluginExtraVertColourConstructorCB(void*, int, int)` | A | F-POOL pool fabrikasi + slot material/atomic/geometry |
| 0x38C0C0 | `CCustomBuildingDNPipeline::pluginExtraVertColourDestructorCB(void*, int, int)` | A | F-POOL pool fabrikasi + slot material/atomic/geometry |
| 0x38C11C | `CCustomBuildingDNPipeline::pluginExtraVertColourStreamReadCB(RwStream*, int, void*, int, int)` | A | F-STREAM mem-stream rw2 + F-MAT/F-POOL, pad tak-terinisialisasi di-mask |
| 0x38C2C4 | `CCustomBuildingDNPipeline::pluginExtraVertColourStreamWriteCB(RwStream*, int, void const*, int, int)` | A | F-STREAM mem-stream rw2 + F-MAT/F-POOL, pad tak-terinisialisasi di-mask |
| 0x38C324 | `CCustomBuildingDNPipeline::pluginExtraVertColourStreamGetSizeCB(void const*, int, int)` | A | F-STREAM mem-stream rw2 + F-MAT/F-POOL, pad tak-terinisialisasi di-mask |
| 0x38C354 | `SwapColors(RpAtomic*)` | A | F-ATM geometry+extra-colour offset seed, array warna fabrikasi |
| 0x38C3AC | `CCustomBuildingDNPipeline::GetExtraVertColourPtr(RpGeometry*)` | A | F-ATM geometry+extra-colour offset seed, array warna fabrikasi |
| 0x38C3C0 | `GetExtraColorPtr(RpGeometry*)` | A | F-ATM geometry+extra-colour offset seed, array warna fabrikasi |
| 0x38C3D4 | `CCustomBuildingDNPipeline::SetFxEnvScale(RpMaterial*, float, float)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38C41C | `CCustomBuildingDNPipeline::GetFxEnvScaleX(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38C44C | `CCustomBuildingDNPipeline::GetFxEnvScaleY(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38C47C | `CCustomBuildingDNPipeline::SetFxEnvTransScl(RpMaterial*, float, float)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38C4C4 | `CCustomBuildingDNPipeline::GetFxEnvTransSclX(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38C4F4 | `CCustomBuildingDNPipeline::GetFxEnvTransSclY(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38C524 | `CCustomBuildingDNPipeline::SetFxEnvShininess(RpMaterial*, float)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38C56C | `SetNormalMatrix(float, float, RwV2d)` | C | camera frame RwEngineInstance+RwMatrixCreate+emu_gl matrix nyata |
| 0x38C650 | `SetReflMap(float)` | B | subset reflBuffer null (doPop=true); emu_SetEnvMap nyata dikecualikan |

### Pipes/MBR/CustomBuildingPipeline.cpp (20: A16/B4/C0)

| Alamat | Fungsi | Kelas | Alasan / fixture |
|---|---|---|---|
| 0x38C69C | `CCustomBuildingPipeline::CCustomBuildingPipeline()` | A | F-EMPTY buffer this sentinel |
| 0x38C69C | `CCustomBuildingPipeline::CCustomBuildingPipeline()` | A | F-EMPTY buffer this sentinel |
| 0x38C6A0 | `CCustomBuildingPipeline::~CCustomBuildingPipeline()` | A | F-EMPTY buffer this sentinel |
| 0x38C6A0 | `CCustomBuildingPipeline::~CCustomBuildingPipeline()` | A | F-EMPTY buffer this sentinel |
| 0x38C6A4 | `CCustomBuildingPipeline::CreatePipe()` | B | F-PIPE |
| 0x38C6D0 | `CCustomBuildingPipeline::CreateCustomObjPipe()` | B | F-PIPE |
| 0x38C780 | `CCustomBuildingPipeline::DestroyPipe()` | B | subset null; destroy nyata dikecualikan |
| 0x38C7B0 | `CCustomBuildingPipeline::CustomPipeMaterialSetup(RpMaterial*, void*)` | A | F-MAT + MatFXMaterialDataOffset seed (flags 0/2, shininess, spec) |
| 0x38C870 | `CCustomBuildingPipeline::SetFxEnvTexture(RpMaterial*, RwTexture*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38C8E4 | `CCustomBuildingPipeline::GetFxEnvShininess(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38C918 | `CCustomBuildingPipeline::GetFxEnvTexture(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38C93C | `CCustomBuildingPipeline::CustomPipeAtomicSetup(RpAtomic*)` | A | F-ATM atomic/geometry/matlist+ObjPipeline sentinel+PipelinePluginAttach |
| 0x38C990 | `CCustomBuildingPipeline::CustomPipeRenderCB(RwResEntry*, void*, unsigned char, unsigned int)` | B | subset count=0/alpha=0; mesh loop emu/render-state/DrawStored |
| 0x38CB0C | `CCustomBuildingPipeline::SetFxEnvScale(RpMaterial*, float, float)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38CB54 | `CCustomBuildingPipeline::GetFxEnvScaleX(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38CB84 | `CCustomBuildingPipeline::GetFxEnvScaleY(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38CBB4 | `CCustomBuildingPipeline::SetFxEnvTransScl(RpMaterial*, float, float)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38CBFC | `CCustomBuildingPipeline::GetFxEnvTransSclX(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38CC2C | `CCustomBuildingPipeline::GetFxEnvTransSclY(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38CC5C | `CCustomBuildingPipeline::SetFxEnvShininess(RpMaterial*, float)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |

### Pipes/MBR/CustomCarEnvMapPipeline.cpp (45: A39/B5/C1)

| Alamat | Fungsi | Kelas | Alasan / fixture |
|---|---|---|---|
| 0x38CCA4 | `CCustomCarEnvMapPipeline::CCustomCarEnvMapPipeline()` | A | F-EMPTY buffer this sentinel |
| 0x38CCA4 | `CCustomCarEnvMapPipeline::CCustomCarEnvMapPipeline()` | A | F-EMPTY buffer this sentinel |
| 0x38CCA8 | `CCustomCarEnvMapPipeline::~CCustomCarEnvMapPipeline()` | A | F-EMPTY buffer this sentinel |
| 0x38CCA8 | `CCustomCarEnvMapPipeline::~CCustomCarEnvMapPipeline()` | A | F-EMPTY buffer this sentinel |
| 0x38CCAC | `CCustomCarEnvMapPipeline::CustomPipeMaterialSetup(RpMaterial*, void*)` | A | F-MAT + MatFXMaterialDataOffset seed (flags 0/2, shininess, spec) |
| 0x38CD8C | `CCustomCarEnvMapPipeline::SetFxEnvTexture(RpMaterial*, RwTexture*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38CEDC | `CCustomCarEnvMapPipeline::GetFxEnvShininess(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38CF10 | `CCustomCarEnvMapPipeline::GetFxEnvTexture(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38CF34 | `CCustomCarEnvMapPipeline::GetFxSpecSpecularity(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38CF58 | `CCustomCarEnvMapPipeline::GetFxSpecTexture(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38CF7C | `CCustomCarEnvMapPipeline::CustomPipeAtomicSetup(RpAtomic*)` | A | F-ATM atomic/geometry/matlist+ObjPipeline sentinel+PipelinePluginAttach |
| 0x38CFD4 | `CCustomCarEnvMapPipeline::CustomPipeInstanceCB(void*, RxOpenGLMeshInstanceData*, int, int)` | B | subset early-return; jalur penuh emu_Arrays+instance vertex GL |
| 0x38D1CC | `CCustomCarEnvMapPipeline::PreRenderUpdate()` | A | F-EMPTY badan kosong/return konstan |
| 0x38D1D0 | `CCustomCarEnvMapPipeline::CustomPipeRenderCB(RwResEntry*, void*, unsigned char, unsigned int)` | B | subset geom-flag/count=0/alpha=0; mesh loop env/reflection/shadow/DrawStored nyata |
| 0x38D7D0 | `CCustomCarEnvMapPipeline::CreateCustomOpenGLObjPipe()` | B | F-PIPE |
| 0x38D88C | `CCustomCarEnvMapPipeline::CreatePipe()` | B | F-PIPE + pool 4096/1024/4096 (pool saja bisa F-POOL) |
| 0x38DA78 | `CCustomCarEnvMapPipeline::DestroyPipe()` | B | subset pool/pipe null; PoolDestroy operator-delete + pipeline destroy dikecualikan |
| 0x38DBC4 | `CCustomCarEnvMapPipeline::DuplicateCustomEnvMapPipeMaterialData(CustomEnvMapPipeMaterialData**)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38DC74 | `CCustomCarEnvMapPipeline::SetFxEnvScale(RpMaterial*, float, float)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38DD40 | `CCustomCarEnvMapPipeline::GetFxEnvScaleX(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38DD70 | `CCustomCarEnvMapPipeline::GetFxEnvScaleY(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38DDA0 | `CCustomCarEnvMapPipeline::SetFxEnvTransScl(RpMaterial*, float, float)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38DE6C | `CCustomCarEnvMapPipeline::GetFxEnvTransSclX(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38DE9C | `CCustomCarEnvMapPipeline::GetFxEnvTransSclY(RpMaterial*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38DECC | `CCustomCarEnvMapPipeline::SetFxEnvShininess(RpMaterial*, float)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38DF9C | `CCustomCarEnvMapPipeline::SetFxSpecTexture(RpMaterial*, RwTexture*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38E000 | `CCustomCarEnvMapPipeline::SetFxSpecSpecularity(RpMaterial*, float)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38E01C | `CCustomCarEnvMapPipeline::RegisterPlugin()` | A | F-PLUGIN fake-engine rw2, offset+fake-defaults dibandingkan |
| 0x38E180 | `CCustomCarEnvMapPipeline::pluginEnvMatConstructorCB(void*, int, int)` | A | F-POOL pool fabrikasi + slot material/atomic/geometry |
| 0x38E190 | `CCustomCarEnvMapPipeline::pluginEnvMatDestructorCB(void*, int, int)` | A | F-POOL pool fabrikasi + slot material/atomic/geometry |
| 0x38E1EC | `CCustomCarEnvMapPipeline::pluginEnvMatCopyConstructorCB(void*, void const*, int, int)` | A | F-POOL pool fabrikasi + slot material/atomic/geometry |
| 0x38E2B8 | `CCustomCarEnvMapPipeline::pluginEnvMatStreamReadCB(RwStream*, int, void*, int, int)` | A | F-STREAM mem-stream rw2 + F-MAT/F-POOL, pad tak-terinisialisasi di-mask |
| 0x38E418 | `CCustomCarEnvMapPipeline::pluginEnvMatStreamWriteCB(RwStream*, int, void const*, int, int)` | A | F-STREAM mem-stream rw2 + F-MAT/F-POOL, pad tak-terinisialisasi di-mask |
| 0x38E4B8 | `CCustomCarEnvMapPipeline::pluginEnvMatStreamGetSizeCB(void const*, int, int)` | A | F-STREAM mem-stream rw2 + F-MAT/F-POOL, pad tak-terinisialisasi di-mask |
| 0x38E4E4 | `CCustomCarEnvMapPipeline::pluginEnvAtmConstructorCB(void*, int, int)` | A | F-POOL pool fabrikasi + slot material/atomic/geometry |
| 0x38E4EC | `CCustomCarEnvMapPipeline::pluginEnvAtmDestructorCB(void*, int, int)` | A | F-POOL pool fabrikasi + slot material/atomic/geometry |
| 0x38E544 | `CCustomCarEnvMapPipeline::pluginEnvAtmCopyConstructorCB(void*, void const*, int, int)` | A | F-POOL pool fabrikasi + slot material/atomic/geometry |
| 0x38E608 | `CCustomCarEnvMapPipeline::pluginSpecMatConstructorCB(void*, int, int)` | A | F-POOL pool fabrikasi + slot material/atomic/geometry |
| 0x38E61C | `CCustomCarEnvMapPipeline::pluginSpecMatDestructorCB(void*, int, int)` | A | F-POOL pool fabrikasi + slot material/atomic/geometry |
| 0x38E6A4 | `CCustomCarEnvMapPipeline::pluginSpecMatCopyConstructorCB(void*, void const*, int, int)` | A | F-POOL pool fabrikasi + slot material/atomic/geometry |
| 0x38E768 | `CCustomCarEnvMapPipeline::pluginSpecMatStreamReadCB(RwStream*, int, void*, int, int)` | C | TextureDatabaseRuntime txd+RwTextureRead file/TXD; subset specularity=0 pun Register(GetDatabase) jalan |
| 0x38E8A0 | `CCustomCarEnvMapPipeline::pluginSpecMatStreamWriteCB(RwStream*, int, void const*, int, int)` | A | F-STREAM mem-stream rw2 + F-MAT/F-POOL, pad tak-terinisialisasi di-mask |
| 0x38E948 | `CCustomCarEnvMapPipeline::pluginSpecMatStreamGetSizeCB(void const*, int, int)` | A | F-STREAM mem-stream rw2 + F-MAT/F-POOL, pad tak-terinisialisasi di-mask |
| 0x38E964 | `CCustomCarEnvMapPipeline::SetCustomEnvMapPipeAtomicDataDefaults(CustomEnvMapPipeAtomicData*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |
| 0x38E970 | `CCustomCarEnvMapPipeline::AllocEnvMapPipeAtomicData(RpAtomic*)` | A | F-MAT material buffer+offset seed+F-POOL (fake/pooled/null) |

### Pipes/PC_GrassRenderer.cpp (25: A17/B8/C0)

| Alamat | Fungsi | Kelas | Alasan / fixture |
|---|---|---|---|
| 0x38EA2C | `CGrassRenderer::CGrassRenderer()` | A | F-EMPTY buffer this sentinel |
| 0x38EA2C | `CGrassRenderer::CGrassRenderer()` | A | F-EMPTY buffer this sentinel |
| 0x38EA30 | `CGrassRenderer::~CGrassRenderer()` | A | F-EMPTY buffer this sentinel |
| 0x38EA30 | `CGrassRenderer::~CGrassRenderer()` | A | F-EMPTY buffer this sentinel |
| 0x38EA34 | `CGrassRenderer::Shutdown()` | A | F-EMPTY badan kosong/return konstan |
| 0x38EA38 | `CGrassRenderer::SetCurrentScanCode(unsigned short)` | A | F-EMPTY badan kosong/return konstan |
| 0x38EA3C | `CGrassRenderer::AddTriPlant(PPTriPlant*, unsigned int)` | B | buffer file-static tak teramati; subset <32 tanpa flush, flush=DrawTriPlants |
| 0x38EBA8 | `CPPTriPlantBuffer::ChangeCurrentPlantModelsSet(int)` | B | subset set sama/kosong; ganti set+isi=flush draw |
| 0x38EC2C | `CPPTriPlantBuffer::GetPPTriPlantPtr(int)` | B | subset tanpa flush; flush draw dikecualikan, return unchecked |
| 0x38ECBC | `CPPTriPlantBuffer::IncreaseBufferIndex(int, int)` | B | subset <32/set beda; >=32 flush draw |
| 0x38ED4C | `CGrassRenderer::FlushTriPlantBuffer()` | B | subset kosong; isi=DrawTriPlants+rand reseed |
| 0x38EDD0 | `CPPTriPlantBuffer::Flush()` | B | subset kosong; isi=DrawTriPlants+rand reseed |
| 0x38EE50 | `CGrassRenderer::SetPlantModelsTab(unsigned int, RpAtomic**)` | A | F-GLOB tab roundtrip, set 0..3/>3 |
| 0x38EE78 | `CPPTriPlantBuffer::SetPlantModelsTab(unsigned int, RpAtomic**)` | A | F-GLOB tab roundtrip, set 0..3/>3 |
| 0x38EE98 | `CGrassRenderer::GetPlantModelsTab(unsigned int)` | A | F-GLOB tab roundtrip, set 0..3/>3 |
| 0x38EEBC | `CPPTriPlantBuffer::GetPlantModelsTab(unsigned int)` | A | F-GLOB tab roundtrip, set 0..3/>3 |
| 0x38EED8 | `CGrassRenderer::SetGlobalCameraPos(CVector const&)` | A | F-GLOB seed+readback global kedua sisi |
| 0x38EEF4 | `CGrassRenderer::SetCloseFarAlphaDist(float, float)` | A | F-GLOB seed+readback global kedua sisi |
| 0x38EF10 | `CGrassRenderer::SetGlobalWindBending(float)` | A | F-GLOB seed+readback global kedua sisi |
| 0x38EF20 | `CGrassRenderer::DrawTriPlants(PPTriPlant*, int, RpAtomic**, RwMatrixTag*)` | B | fixture atomic/frame/material+recording renderCallBack; callback render pipeline asli tidak jalan |
| 0x38F308 | `CPPTriPlantBuffer::CPPTriPlantBuffer()` | A | F-EMPTY buffer this sentinel |
| 0x38F308 | `CPPTriPlantBuffer::CPPTriPlantBuffer()` | A | F-EMPTY buffer this sentinel |
| 0x38F320 | `CPPTriPlantBuffer::~CPPTriPlantBuffer()` | A | F-EMPTY buffer this sentinel |
| 0x38F320 | `CPPTriPlantBuffer::~CPPTriPlantBuffer()` | A | F-EMPTY buffer this sentinel |
| 0x38F324 | `setMatColourAndTextureCB(RpMaterial*, void*)` | B | _ZL: indirek via DrawTriPlants, jangan klaim |

### Pipes/PC_PlantsMgr.cpp (32: A17/B13/C2)

| Alamat | Fungsi | Kelas | Alasan / fixture |
|---|---|---|---|
| 0x38F368 | `CPlantMgr::CPlantMgr()` | A | F-EMPTY buffer this sentinel |
| 0x38F368 | `CPlantMgr::CPlantMgr()` | A | F-EMPTY buffer this sentinel |
| 0x38F36C | `CPlantMgr::~CPlantMgr()` | A | F-EMPTY buffer this sentinel |
| 0x38F36C | `CPlantMgr::~CPlantMgr()` | A | F-EMPTY buffer this sentinel |
| 0x38F370 | `CPlantMgr::Shutdown()` | B | subset list/tab kosong+TXD slot -1; destroy atomic/texture/frame nyata dikecualikan |
| 0x38F5E0 | `CPlantColEntEntry::ReleaseEntry()` | B | entity reference pool + LocTri Release + free array; subset array/entity null |
| 0x38F6B0 | `CPlantMgr::PreUpdateOnceForNewCameraPos(CVector const&)` | B | subset close-list+sektor kosong; cache/process penuh = B di bawah |
| 0x38F7C0 | `CPlantMgr::UpdateAmbientColor()` | A | F-GLOB CTimeCycle colours+gfLaRiotsLightMult (shared) seed |
| 0x38F860 | `CPlantMgr::CalculateWindBending()` | A | F-GLOB weather/time/WindTabel(shared) seed, srand sebelum first-call |
| 0x38F97C | `CPlantMgr::_ColEntityCache_Update(CVector const&, unsigned char)` | B | sektor CWorld+entity+modelinfo+colmodel fabrikasi; scan 120x120 & AddEntry |
| 0x38FCA0 | `CPlantMgr::_UpdateLocTris(CVector const&, int)` | B | iterasi close-list ke ProcessSections (B) |
| 0x38FCF4 | `CPlantMgr::Update(CVector const&)` | B | subset kosong + urutan static counter; cache/process penuh B |
| 0x38FE80 | `CPlantMgr::Render()` | A | F-EMPTY badan kosong/return konstan |
| 0x38FE84 | `_CalcDistanceSqrToEntity(CEntity*, CVector const&)` | B | _ZL: indirek via cache-update, jangan klaim; entity/colmodel/matrix fabrikasi |
| 0x38FF3C | `CPlantMgr::_ColEntityCache_FindInCache(CEntity*)` | A | F-LIST linked-list fabrikasi, pointer dinormalisasi ke indeks |
| 0x38FF68 | `CPlantMgr::_ColEntityCache_Add(CEntity*, unsigned char)` | B | AddEntry (reference+malloc col tris) |
| 0x38FFD8 | `CPlantColEntEntry::AddEntry(CEntity*)` | B | RegisterReference+GetColModel+malloc; subset colData null/numTris<1 |
| 0x3900B4 | `CPlantMgr::_ColEntityCache_Remove(CEntity*)` | B | FindInCache+ReleaseEntry (B) |
| 0x3900E4 | `CPlantMgr::_ProcessEntryCollisionDataSections(CPlantColEntEntry*, CVector const&, int)` | B | colData/sections/TransformPoints/TestSphereBox fabrikasi; Add/Remove B |
| 0x39029C | `CPlantMgr::_ProcessEntryCollisionDataSections_RemoveLocTris(CPlantColEntEntry*, CVector const&, int, int, int)` | B | triClose murni + Release; proc-obj manager dikosongkan (shared global) |
| 0x3904C0 | `CPlantMgr::_ProcessEntryCollisionDataSections_AddLocTris(CPlantColEntEntry*, CVector const&, int, int, int)` | B | col tris+surface-infos+LocTri::Add; proc-obj dikosongkan |
| 0x390888 | `CPlantLocTri::Release()` | A | F-LIST+F-SURF density/slot seed, srand ulang, proc-obj kosong |
| 0x390994 | `CPlantLocTri::Add(RwV3d const&, RwV3d const&, RwV3d const&, unsigned char, unsigned char, unsigned char, unsigned char)` | A | F-LIST+F-SURF density/slot seed, srand ulang, proc-obj kosong |
| 0x390C50 | `CPlantMgr::DbgRenderLocTris()` | A | F-EMPTY return 1, out sentinel tak ditulis |
| 0x390C58 | `CPlantMgr::DbgRenderCachedEntities(unsigned int*)` | A | F-EMPTY return 1, out sentinel tak ditulis |
| 0x390C60 | `CPlantMgr::DbgCountLocTrisAndPlants(unsigned int, unsigned int*, unsigned int*)` | A | F-EMPTY return 1, out sentinel tak ditulis |
| 0x390C68 | `CPlantMgr::DbgCountCachedEntities(unsigned int*)` | A | F-EMPTY return 1, out sentinel tak ditulis |
| 0x390C70 | `CPlantMgr::MoveLocTriToList(CPlantLocTri**, CPlantLocTri**, CPlantLocTri*)` | A | F-LIST linked-list fabrikasi, pointer dinormalisasi ke indeks |
| 0x390CB8 | `CPlantMgr::MoveColEntToList(CPlantColEntEntry**, CPlantColEntEntry**, CPlantColEntEntry*)` | A | F-LIST linked-list fabrikasi, pointer dinormalisasi ke indeks |
| 0x390D00 | `CPlantMgr::SetPlantFriendlyFlagInAtomicMI(CAtomicModelInfo*)` | A | F-GLOB modelinfo/coldata fabrikasi+g_surfaceInfos(shared) seed |

### Pipes/PC_PlantsMgr_overlay.cpp (6: A6/B0/C0)

| Alamat | Fungsi | Kelas | Alasan / fixture |
|---|---|---|---|
| 0x390DC0 | `CPlantMgr::Initialise()` | A | F-SURF+F-LIST pool 256/40 dinormalisasi ke indeks, quirk bit tak dibersihkan |
| 0x390DD8 | `CPlantMgr::ReloadConfig()` | A | F-SURF+F-LIST pool 256/40 dinormalisasi ke indeks, quirk bit tak dibersihkan |
| 0x390F1C | `CPlantSurfPropMgr::Initialise()` | A | F-SURF tabel global kedua sisi, padding di-mask |
| 0x391028 | `CPlantSurfPropMgr::AllocSurfProperties(unsigned short, unsigned char)` | A | F-SURF tabel global kedua sisi, padding di-mask |
| 0x39108C | `CPlantSurfPropMgr::LoadPlantsDat(char const*)` | A | F-EMPTY badan kosong/return konstan |
| 0x391094 | `CGrassRenderer::Initialise()` | A | F-EMPTY badan kosong/return konstan |
