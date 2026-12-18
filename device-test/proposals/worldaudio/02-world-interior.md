# 02 — WORLD-INTERIOR: draft adapter A/B (worker 2/10)

Slice: 121 fungsi `World/Streaming`, status != verified, kelas
Interior_c(34) InteriorGroup_c(15) InteriorManager_c(8)
FurnitureGroup_c(6) FurnitureManager_c(5) FurnitureSubGroup_c(3)
CScriptedEffectPairs(6) CScriptedEffectPair(5) CScripted2dEffects(5)
C2dEffect(4) CGlass(14) CFallingGlassPane(2) CEscalator(3)
CEscalators(1) CMirrors(10). Dihitung ulang dari
`ledger/functions-arm64.csv`: tepat 121. (Di luar slice tapi terkait:
FurnitureManager_c::GetFurniture/GetRandomId + ctor/dtor ada di
Game/Other; CScripted2dEffects::Save/Load di SaveLoad — adapter di
bawah tetap memakainya sebagai helper, jangan klaim verified dari
slice ini.)

Draft kode: `02-world-interior.cpp` di folder ini (belum di-wire ke
cases.inc/CMake; integrator yang memindah ke `native/tests/`).

## Ringkasan klasifikasi

Definisi: **langsung** = adapter buffer/global sintetis dengan pola
seeding yang sudah terbukti di harness (gpair/gsync, pwSeedPlayer,
pwFakeModelInfos, pwSetupPools/RwEngineFull, srand per sisi),
mencakup logika utama fungsi. **Parsial** = A/B mungkin tapi hanya
jalur terbatas, atau butuh spike seeding yang belum terbukti
(pool+world sector+entity creation, audio, RW raster/render-state,
file IO), atau side-effect tak teramati penuh. **Tidak-bisa** =
butuh live render scene / spawn ped + streaming model asli;
early-out saja tidak dihitung sebagai bukti berarti.

| Kelas | Langsung | Parsial | Tidak |
|---|---:|---:|---:|
| Interior_c | 5 | 29 | 0 |
| InteriorGroup_c | 5 | 8 | 2 |
| InteriorManager_c | 4 | 4 | 0 |
| FurnitureGroup_c | 6 | 0 | 0 |
| FurnitureManager_c | 3 | 2 | 0 |
| FurnitureSubGroup_c | 3 | 0 | 0 |
| CScriptedEffectPairs | 6 | 0 | 0 |
| CScriptedEffectPair | 5 | 0 | 0 |
| CScripted2dEffects | 5 | 0 | 0 |
| C2dEffect | 3 | 1 | 0 |
| CGlass | 4 | 10 | 0 |
| CFallingGlassPane | 1 | 1 | 0 |
| CEscalator | 0 | 3 | 0 |
| CEscalators | 0 | 1 | 0 |
| CMirrors | 3 | 5 | 2 |
| **Total** | **53** | **64** | **4** |

## Pola umum (dari adapter existing)

- `dt::Ctx::pair(mangled)` original vs `rev_`; buffer `this`
  terpisah per sisi, di-poison identik, dibandingkan
  `expectMem` (toleransi float framework) dengan mask pad yang
  memang tak ditulis original (mis. CScriptedEffectPair 0x21..0x23).
- Global per sisi (`g_furnitureMan`, `g_interiorMan`, `TheCamera`,
  `CModelInfo::ms_modelInfoPtrs`, statics kelas) di-seed identik
  lewat pola `gpair/gsync/gput` di test_platform_world.cpp; hasil
  pointer dibandingkan sebagai offset/null-ness, bukan alamat mentah.
- **`rand()` libc dipakai bersama kedua sisi** (Furniture pick,
  Place*, Furnish*, GeneratePanes, WasGlassHitByBullet,
  Shop_AddShelfInfo): wajib `std::srand(seed)` tepat sebelum call
  tiap sisi (pola test_events/test_audio_util). Tanpa ini urutan
  rand bergeser dan A/B gagal palsu.
- Interior tile helpers + pool + GetTileCentre sudah verified
  (run_interior_tiles/ipl_store di test_platform_world.cpp,
  `pwSetupRwEngineFull` untuk RwV3dTransformPoints) — seeding
  Interior_c 0x840 + CInteriorAttr 0x24 + m_mat identik dipakai lagi.
- Fork-per-case: crash satu case tidak menjatuhkan case lain;
  jalur crash-by-design original (GetRandomId rating 0xFF list
  kosong, AddPair count negatif tanpa guard buffer, Get2dEffect
  geometry null) jangan dimasukkan sebagai check lulus.

## Per kelas

### CScriptedEffectPair (5L) / CScriptedEffectPairs (6L)
Murni buffer, tanpa external call. Pair 0x24, Pairs 0x94
(m_iNoOfPairs@0, m_pairs@4). Ctor/Flush byte-identik, dtor bare ret.
AddPair: count>3 ditolak; count negatif menulis sebelum m_pairs
(quirk) — uji aman dengan objek ditaruh di offset +0x24 dalam
buffer lebih besar + canary, bandingkan canary kedua sisi.
Pad tak disalin: poison identik dulu.

### CScripted2dEffects (5L)
Statics per sisi di-seed poison identik lalu Init/Add dibandingkan
penuh (ms_effects sengaja tak disentuh Init — buktikan tetap
poison; ScriptReferenceIndex=1 quirk; ms_radii=-1). Add: slot
pertama bebas, penuh=64 -> -1. GetIndex tak-ditemukan -> 0 (bukan
-1); GetEffectPairs tak-ditemukan -> &ms_effectPairs[-1],
bandingkan offset -0x94 dari base tiap sisi. ReturnScripted2DEffect:
`GetPedAttractorManager()` singleton zeroed per sisi,
RemoveEffect switch subtype `attr.q.m_type` — seed subtype 0..9
(array kosong) dan >9 (nullptr) di ms_effects[i]; yang teramati
ms_activated[i]=false. Tanpa cache.

### C2dEffect (3L + 1P)
Roadsign_* murni bitfield CRoadsignAttrFlags (2+2+2 bit): sapu
semua 64 kombinasi. PluginAttach parsial: registrasi plugin RW
(g2dEffectPluginOffset global per sisi, id 0x253F2F8) butuh
RwEngine terbuka kedua sisi (pwSetupRwEngineFull) dan hanya aman
sekali per child (registri plugin persisten dalam child); bandingkan
bool + offset. Urutan case harus sebelum case lain yang mengandalkan
offset plugin 2dfx geometry.

### FurnitureSubGroup_c (3L) / FurnitureGroup_c (6L) / FurnitureManager_c (3L+2P)
List sintetis (List_c head/tail/count, ListItem_c prev/next),
Furniture_c 0x20 (model@0x10 ref@0x12 w/d@0x14/15 rating@0x16/17
flags@0x18..0x1A maxAngle@0x1B), SubGroup 0x38, Group 0x18,
Manager 0x40F0 (groups[9]@0, entities[512]@0xD8, pool@0x40D8).
- GetFurniture id>=0: match refId uint16 pertama, rating diabaikan.
  id<0: pick acak; rating 0xFF = any, selain itu filter
  ratingMin<=r<=ratingMax; srand per sisi; hasil = indeks item.
- GetRandomId: sama; hindari (kosong,0xFF)=crash original;
  (kosong,rating lain)=-1.
- AddFurniture (SubGroup/Group): pool global `g_furnitureStore[256]`
  + `g_currFurnitureId` per sisi di-seed (termasuk cap >0xFF -> 0);
  `ms_modelInfoPtrs[model]+0x30` -> col model palsu, box
  min@0/max@0xC; width/depth dihitung (stealable: extent penuh,
  lain: max+0.5; trunc +1 bila fraksi>=0.02). Group::AddFurniture
  memanggil SEMUA subgroup id cocok, selalu return 1.
- AddSubGroup: `g_subGroupStore[128]`+`g_currSubGroupId`, cap
  >0x7F -> 0, slot tak di-reset (poison pool identik, bandingkan
  field tertulis + list). Group::Init return 1, this tak disentuh.
  Exit/Manager::Exit: RemoveAll berjenjang, bandingkan head/tail/
  count semua list.
- GetGroupId/GetSubGroupId: strcmp murni; sapu semua nama valid
  (6 grup, IT_MISC=8; 51 subgroup) + unknown/kosong/case-salah.
- **Init/LoadFurniture parsial (file IO)**: LoadFurniture membuka
  `data\furnitur.dat` via CFileMgr::OpenFile (ms_dirName per sisi)
  + CFileLoader::LoadLine + CModelInfo::GetModelInfo(name) (hash
  scan ms_modelInfoPtrs). Lihat kebutuhan cache di bawah. Tanpa
  file: OpenFile return 0 lalu LoadLine(0)/CloseFile(0) — perilaku
  belum terbukti, jangan klaim.

### Interior_c (5L + 29P)
Langsung: CalcExitPts (m_box+m_mat+m_gotoPts sintetis, 4 sisi pintu,
RwEngineFull; termasuk quirk baca gotoPts[num] di sisi kanan),
GetBoundingBox (type gate 0x43, tile status-5 flood via
FindBoundingBox verified, seed `CPedGeometryAnalyser::
ms_fPedNominalRadius` kedua sisi), Lounge_AddSofaInfo/
Lounge_AddChairInfo (hanya AddInteriorInfo), Shop_AddShelfInfo
(static lastPlacement per sisi: urutan call tetap dalam satu child,
srand per call; tak bisa di-reset antar iterasi — desain sekuens
sekali jalan).
Parsial (29): Furnish (dispatch; type>4 no-op langsung, sisanya
ikut furnisher), AddPickups (seed CTimer + MI_MONEY +
g_interiorMan+0x533C; CPickups::GenerateNewOne[_WeaponType]
menciptakan object pool — pola seeding pickups existing ada,
observable = array pickup), Exit/Unfurnish (RemovePickUpsInArea +
CWorld::Remove + deleting-dtor vtable slot1; fake entity bervtable
penghitung bisa mengamati dtor, tapi Remove dari sector belum
terbukti untuk entity tak terdaftar), PlaceFurniture/OnWall/
InCorner/PlaceObject dan semua Furnish*/Place*/AddTV/AddHifi/
Bedroom_AddTableItem (29-? termasuk di hitungan ini): rantai
g_furnitureMan.GetFurniture -> new CBuilding/CObject (pool) ->
SetModelIndexNoCreate (ms_modelInfoPtrs palsu) -> CWorld::Add
(sector ptr-list) -> tile marking. Spike yang dibutuhkan sekali:
pwSetupPools + CWorld sector BSS kosong + furniture store sintetis
penuh (semua grup 0..8 x subgroup 0..14 terisi, karena
PlaceCentrePiece/PlaceClutter deref furn unchecked) + srand;
observable dinormalisasi = tiles, interiorInfos, jumlah+field
furnitureEntityList (model/tile/matrix entity), bukan pointer.
Kalau spike lulus, kelompok ini naik kelas massal; kalau CWorld::Add
crash, tetap parsial dengan alasan itu. PlaceObject stealable juga
menulis g_interiorMan steal table (+0x4F0C/+0x4F10) — bandingkan.

### InteriorGroup_c (5L + 8P + 2T)
Langsung: CalcIsVisible (interior sintetis + TheCamera seed;
m_numInteriors slot null = crash, hindari), FindClosestInteriorInfo
(IsPtInside + infos; out pointer = offset), DereferenceAnims/
ReferenceAnims/Setup (seed ms_aAnimBlocks nama+loaded kedua sisi;
Add/RemoveAnimBlockRef = refcount; jalur RequestModel seed
ms_aInfoForModel seperti adapter IPL; groupType di luar 0..2 =
register tak terinisialisasi di original — jangan uji).
Parsial: Exit (interior Exit + ped IsPointerValid/IsAlive +
CPopulation::RemovePed + ThePaths.RemoveInterior + DerefAnims;
grup kosong pun menyentuh ThePaths), Update (orkestrasi
paths/peds/anims; seed m_pathsSetup/m_pedsSetup/entryExit/
g_interiorMan+0x533A untuk jalur terbatas), SetupPaths
(ArePathsLoaded gate; jalur penuh menulis graph ThePaths —
observable = node/link ThePaths per sisi, butuh seeding path
store), SetupPeds/UpdatePeds (dispatch + RemovePed),
SetupOfficePeds (StreamPedsForInterior+LoadAllRequestedModels,
m_numPeds=0; streaming globals), RemovePed (CPopulation::RemovePed
pada ped palsu), UpdateOfficePeds (jalur invisible/clock-gate
parsial; spawn tidak).
Tidak-bisa: SetupHousePeds, SetupShopPeds — StreamPedsForInterior
+ LoadAllRequestedModels + CPopulation::AddPed + task interior +
script brain "house"; butuh model ped ter-stream + pool ped hidup,
bukan sekadar file cache.

### InteriorManager_c (4L + 4P)
Langsung: PruneVisibleEffects (TheCamera seed, entity m_pMat
palsu, effect pos; sort distSq 2D + culled; total<=max = no-op),
GetBoundingBox (grup/interior/furnitureEntity sintetis),
IsInteriorEffectVisible (col box via ms_modelInfoPtrs+0x30,
matrix entity, TheCamera, pwSeedPlayer untuk FindPlayerPed(0),
Players[1]=nullptr; argumen effect diabaikan), AddSameGroupEffectInfos
(model palsu: m_num2dEffects@0x27, Get2dEffect jalur store —
seed 2dEffect store + m_n2dEffects; jalur geometry-plugin crash
bila geometry null, hindari).
Parsial: Exit (grup Exit + g_furnitureMan.Exit), Update
(m_freeze=1 -> false langsung; penuh: player+task vtable+
GetVisibleEffects+pool grup/interior+Setup+CTimer), GetVisibleEffects
(CWorld::FindObjectsInRange atas sector lists — seed sector dengan
entity palsu ber-2dfx type5; currArea/areaCode 13; duplikat grup),
Init (mengembalikan interior ke pool GLOBAL g_interiorMan — panggil
pada global itu sendiri; lalu g_furnitureMan.Init -> LoadFurniture
file IO).

### CGlass (4L + 10P) / CFallingGlassPane (1L + 1P)
Statics: aGlassPanes[45] (pane 0x78), NumGlassEntities,
apEntitiesToBeRendered[32], CentersWithTriangle[10] (isi via
CGlass::Init verified atau seed langsung), TempVertexBuffer/
TempBufferRenderIndexList + 6 counter TempBuffer*Stored*.
Langsung: AskForObjectToBeRenderedInGlass (cap <=30),
GeneratePanesForWindow (srand, CTimer seed, FindGroundZFor3DCoord
atas sector kosong -> groundFound=false -> groundZ=pos.z-2;
bandingkan pane terisi), FindWindowSectorList (CPtrList sintetis,
entity kaca palsu: type4 + atomic model flags 0x2800 mask,
scanCode global seed), Update (pane aktif tak menyentuh tanah),
CFallingGlassPane::Render jalur non-flush (counter di bawah ambang
flush; TheCamera pos+up@0x980 seed; observable = temp buffer
vertex/index + counter kedua sisi).
Parsial: Render/RenderHiLight/Shattered/ReflectionPolys
(RwRenderStateSet + RwIm3DTransform/RenderIndexedPrimitive;
counter kosong = no-op teramati, flush butuh RW camera/engine),
CFallingGlassPane::Update jalur tanah (ReportGlassCollisionEvent
audio + g_fx.AddGlass), WindowRespondsToCollision/SoftCollision/
WasGlassHitByBullet(jalur rand)/Explosion/CarWindscreenShatters/
BreakGlassPhysically — semua menyentuh reportGlass (AudioEngine
belum terinisialisasi: spike sekali, panggil
ReportGlassCollisionEvent kedua sisi di fork dan bandingkan byte
AudioEngine ternormalisasi) dan/atau col data palsu
(m_pColData, 2 segitiga, surfaceInfos IsGlass, CalculateTrianglePlanes,
object pool palsu untuk BreakGlass + static LastTimeGlassBroken
per sisi yang tak bisa di-reset — sekuens waktu tetap).

### CEscalator (3P) / CEscalators (1P)
AddThisOne: hitungan step/matrix murni, tapi owner->
RegisterReference butuh CReferences free-list seeding +
ms_modelInfoPtrs[MI_ESCALATORSTEP] col box. Update: gate kamera
jauh/pool penuh parsial; jalur aktif menciptakan CObject step
(pool+ctor+model MI_ESCALATORSTEP[8]+CWorld::Add+UpdateRwFrame+
RemoveAndAdd) — spike sama seperti PlaceFurniture. SwitchOff:
bActive=0/null-step terbatas; hapus step asli = CWorld::Remove +
deleting dtor. CEscalators::Update delegasi aArray[32] bUsed.

### CMirrors (3L + 5P + 2T)
Langsung: Init (TypeOfMirror/MirrorFlags=0), BuildCamMatrix,
BuildCameraMatrixForScreens (seed CTimer::m_snTimeInMilliseconds;
sapu detik 0..31 + ms; jalur default spin tanpa FinishCamMatrix).
Parsial: ShutDown (buffer null no-op; non-null RwRasterDestroy
raster asli), BeforeConstructRenderList (tanpa kendaraan +
CCullZones kosong -> TypeOfMirror none + DealWithMirror TheCamera;
jalur zona/screens parsial), CreateBuffer (Scene.camera palsu,
Fx_c::GetFxQuality, MobileSettings[7], RwRasterCreate = raster GL
asli), RenderReflBuffer/RenderMirrorBuffer (early-out + quad:
MirrorVertex/temp buffer teramati, tapi RwRenderStateSet/Im2D
butuh RW; RenderMirrorBuffer arg/flags quirk state tertinggal).
Tidak-bisa: BeforeMainRender, RenderReflections — RenderScene
live + RsCameraBeginUpdate pada raster cermin; hanya early-out
yang bisa di-A/B, itu tidak membuktikan badan fungsi.

## Kebutuhan data cache /sdcard/GTASA

Prinsip README device-test: cache read-only, salin subset ke
external files dir app dulu, jangan ubah cache.

1. **Wajib untuk jalur penuh LoadFurniture/InteriorManager::Init/
   FurnitureManager::Init**: `data/furnitur.dat` (path persis di
   kode: `data\furnitur.dat`). Salin ke
   `<external>/data/furnitur.dat`, seed `CFileMgr::ms_dirName` +
   `ms_rootDirName` kedua sisi ke `<external>\` (periksa translasi
   backslash OS_FileOpen area 0 — spike; BELUM TERBUKTI di harness).
   Alternatif tanpa cache: furnitur.dat sintetis kecil
   (GROUP/SUBGROUP/ITEM) — lebih deterministik, disarankan untuk
   A/B; file asli hanya untuk uji cakupan parse nyata.
2. **Model furniture**: ITEM di furnitur.dat dirujuk nama;
   GetModelInfo hash-scan `ms_modelInfoPtrs` dan AddFurniture
   membaca col box model. Dengan file asli perlu model store terisi
   dari IDE interior (data/maps/.../*.ide yang mendefinisikan model
   furniture) + col modelnya; tanpa itu semua ITEM di-skip
   ("Cannot find model"). Untuk A/B cukup ms_modelInfoPtrs palsu
   dengan m_hashKey = GetUppercaseKey(nama) + col box sintetis —
   tanpa cache. Cache penuh (IDE+IMG) hanya bila mau membuktikan
   rantai streaming model asli, di luar cakupan adapter ini.
3. **2dfx interior (type 5)**: GetVisibleEffects/AddSameGroup/
   IsInteriorEffectVisible jalur asli butuh building model dengan
   C2dEffect type5 + CInteriorAttr (dari DFF geometry plugin /
   IDE 2dfx di IMG). Untuk A/B cukup store 2dfx sintetis
   (Get2dEffect jalur store) — tanpa cache. Jangan pakai jalur
   geometry-plugin sebelum PluginAttach + geometry asli ada.
4. **Tidak butuh cache**: scripted effects, roadsign, furniture
   lookup/add sintetis, interior tile/exit/bbox, glass pane,
   escalator hitungan, mirrors matrix. SetupHouse/ShopPeds dan
   RenderScene mirrors tidak tertolong cache saja (butuh state
   game hidup), jadi tidak ada permintaan cache untuknya.
5. Opsional bila spike PlaceFurniture memakai model asli:
   col box furniture dari IDE/IMG — tidak disarankan; sintetis
   lebih terkendali dan deterministik.

## Urutan integrasi yang disarankan

1. Draft .cpp (langsung, tanpa cache): scripted pair/pairs/effects,
   roadsign, furniture lookup/add/group/manager-id, mirrors
   init/matrix, glass ask. Target +~35 fungsi.
2. Langsung sisanya (seeding kamera/player/model palsu): interior
   CalcExitPts/GetBoundingBox/sofa/chair/shelf, grup
   CalcIsVisible/FindClosest/anims/Setup, manager
   Prune/GetBoundingBox/IsVisible/AddSameGroup, glass
   GeneratePanes/FindWindow/Update, pane Render non-flush.
3. Spike parsial berurutan: (a) ReportGlassCollisionEvent audio
   kosong; (b) pools+CWorld::Add+CBuilding (membuka Place*/Furnish*/
   escalator step); (c) furnitur.dat sintetis + ms_dirName;
   (d) RW render-state/flush + raster; (e) sector seeding
   GetVisibleEffects/SetupPaths.
4. Tidak-bisa dicatat apa adanya di RESULTS.md: SetupHousePeds,
   SetupShopPeds, CMirrors::BeforeMainRender, RenderReflections.
