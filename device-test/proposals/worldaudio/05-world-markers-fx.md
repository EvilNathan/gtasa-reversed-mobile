# 05 — WORLD-MARKERS-FX: draft adapter A/B differential

Worker 5/10, slice WORLD/STREAMING+AUDIO, harness verified
gtasa-reversed-mobile. DRAFT proposal saja: tidak ada file bersama
yang disentuh, tidak ada commit/push/perangkat. Draft kode pendamping:
`05-world-markers-fx.cpp` (kasus BISA + kerangka fixture F1).

## 0. Koreksi scope (TERAMATI dari ledger)

Tugas menyebut total 72, tetapi hitungan per class yang diberikan
sendiri berjumlah 69, dan verifikasi langsung
`ledger/functions-arm64.csv` (class dalam daftar, `status != verified`,
`subsystem == World/Streaming`) menghasilkan tepat **69**:

C3dMarkers 10, C3dMarker 6, CCoronas 7, CRegisteredCorona 1,
CSpecialFX 6, CMovingThings 5, CWaterCannon 5, CWaterCannons 3,
CWaterLevel 3, CSkidmarks 4, CBrightLights 4, CLines 3,
CCheckpoints 3, CCheckpoint 1, CPointLights 2, CBulletTraces 2,
RenderBuffer 4. Semua status `reversed`.

Di luar scope (class sama, subsistem lain, tidak dihitung):
C3dMarkers::Load/SaveUser3dMarkers (SaveLoad, 2) dan 49 fungsi
CWaterLevel lain (Vehicle). CWaterLevel yang masuk hanya
FindNearestWaterAndItsFlow, SetCameraRange, SyncWater.
Sibling yang sudah `verified` dan jadi pola/penopang: CCoronas
Shutdown/RegisterCorona x2/UpdateCoronaCoors, C3dMarkers
Shutdown/ForceRender/User3dMarker*/DirectionArrow*, CSkidmarks
Clear/RegisterOne x2, CPointLights Init/AddLight/
GenerateLightsAffectingObject/GetLightMultiplier/
RemoveLightsAffectingObject, CCheckpoints Init/Shutdown/UpdatePos/
SetHeading/DeleteCP, CBulletTraces Init/AddTrace x2,
CWaterCannons Init, CEscalators Init/Shutdown/Update,
CSprite::InitSpriteBuffer, RwFrameCreate/Destroy/Translate/
SetIdentity/UpdateObjects/GetLTM, RpAtomicClone/Destroy,
RpClumpForAllAtomics, CWorld::GetIsLineOfSightClear,
CWorld::FindGroundZFor3DCoord, RwTextureRead/Destroy,
RwRasterDestroy, CModelInfo::GetModelInfo, CCamera::GetLookDirection.

## 1. Pola adapter yang dipakai (dari source + tests + RESULTS.md)

- Framework `device-test/native/framework.h`: `c.pair(mangled,o,r)`
  original vs `rev_`, fork-per-case, toleransi float rel 2e-5,
  `expectMem/expectF32/expectEq`. Kasus lulus menaikkan tepat simbol
  di daftar `DT_TEST(...)` ke `verified` (RESULTS.md wave 13:
  9.510/18.265; simbol verified bila ada varian yang lulus).
- Pola `test_platform_world.cpp` (yang sudah memverifikasi sibling
  di atas): statics class di-resolve di KEDUA sisi (`gpair`), di-seed
  byte identik (`gseed/gzero/gsync/gput`), dibandingkan sesudahnya
  (`gcmp`). KRITIS (catatan r8 di file itu): referensi undefined
  bernama sama di libdtrev terikat ke salinan `rev_`, bukan original;
  jadi setiap static class reversed (CTimer, TheCamera, CWorld::Players,
  MobileSettings::settings, TempVertexBuffer, dst.) wajib di-seed/
  snapshot di kedua sisi. Global libdtrev mulai nol (init dineuter),
  original bisa .data-initialised (mis. CCoronas::LightsMult/
  ScreenMult=1, MoonSize=3, SunFlareDef/HeadLightsFlareDef,
  TrafficLightsSide/Up/Indices, LIndices) — `gsync` dari original
  sebelum operasi, jangan asumsi nol.
- `pwSetupRwScene`/`pwSetupRwEngineFull`: fake RwEngineInstance per
  sisi + Scene.camera (frame identitas, near 0.3/far 1000,
  viewWindow 1/1) + modul error/vector/matrix dibuka per sisi.
  `curCamera` (engine+0x00) dibiarkan null: RwRenderStateSet lalu
  mengambil jalur error, bukan lompat lewat stdFunc tak terinisialisasi
  (catatan test_wave5). Jadi urutan render-state set/get TIDAK
  teramati langsung; yang teramati adalah vertex/index buffer,
  slot ms_imf, dan state class sesudahnya. Jangan klaim urutan
  state terverifikasi dari adapter ini.
- Instance class: buffer mirror ABI lokal (ukuran VALIDATE_SIZE:
  C3dMarker 0xB8, CRegisteredCorona 0x50, CCheckpoint 0x38,
  CActiveSkidmark 0x158, CBrightLight 0x38, CRegisteredPointLight
  0x38, CBulletTrace 0x2C, CWaterCannon 0x3F8) diisi identik untuk
  kedua sisi; field pointer diisi alamat berbeda per sisi dan
  dikecualikan dari memcmp (bandingkan offset-atau-null saja).
- `rand()`: kedua sisi berbagi libc yang sama di proses anak yang
  sama, jadi `std::srand(seed)` diulang sebelum panggilan original
  dan sebelum panggilan rev (pola test_audio_util/test_events).
  Wajib untuk CBrightLights::Render, CCoronas::Render (flare),
  CWaterCannon::Render, CSpecialFX::Render2DFXs (lift noise).
- Render path dihindari di wave sebelumnya kecuali vertex/UV writer
  murni (header test_platform_world). Slice ini justru isinya
  render; kuncinya fixture F1 di bawah.

## 2. Fixture bersama yang dibutuhkan (baru, sekali untuk semua)

### F1 — Fake Im3D pipeline recorder (kunci 20+ fungsi render)
TERAMATI dari source/game/Renderer/RwIm3D.cpp: RwIm3DTransform
menulis `Globals()->curPool` (numElements=(uint16)n, elements,
stride 0x24, stash.ltm, stash.flags|=0x18) lalu
`RxPipelineExecute(im3DTransformPipeline,&curPool,1)`; pipeline null
= deref null di P2Core.cpp (`pipeline->nodes`), dan heapReset=1
menderef `_rxHeapGlobal->dirty`. Globals =
`RwEngineInstance + _rwIm3DModule.globalsOffset` (rwImmediGlobals
0xE8: transformPipeline +0x00, renderPipelines +0x08 (triList +0,
triFan +8, triStrip +0x10, lineList +0x18, polyLine +0x20,
pointList +0x28), platform* +0x38/+0x40, curPool +0x70;
rwIm3DPool 0x78: numElements +0, elements +8, stride +0x10,
stash +0x18; stash 0x60: flags +0, ltm +8, pipeline +0x40,
primType +0x48, indices +0x50, numIndices +0x58).
RxPipelineNode.nodeDef +0, RxNodeDefinition.nodeMethods.nodeBody
+0x08 (P2Core.h).

Fixture: per sisi, engine block sendiri; set
`_rwIm3DModule.globalsOffset` (simbol plain, resolve orig/rev)
ke offset bebas di block (mis. 0x400), nolkan globals, pasang
SATU fake pipeline (pipeline+node+nodeDef+heap nol dengan
dirty=0; `_rxHeapGlobal` per sisi diarahkan ke heap itu) ke
transformPipeline dan semua slot renderPipelines.
nodeBody recorder (fungsi adapter yang sama untuk kedua sisi)
mencatat per panggilan: jenis (transform vs render, dibedakan
dataParam == &curPool vs &curPool.stash), numElements/elements
snapshot byte (vertex!), primType, numIndices, snapshot index,
stash.flags/ltm-null-atau-tidak; lalu return 1.
Dengan return 1, RwIm3DTransform mengembalikan vertices sehingga
caller lanjut ke RenderIndexedPrimitive/RenderLine/End — urutan
draw ikut teramati. Varian return 0 menguji cabang transform-gagal
(caller melewati draw; counter RenderBuffer/BrightLights tetap
dinolkan — quirk TERAMATI).
Ini membuat vertex stack-local pun teramati (CBulletTraces::Render
verts[6], CLines v[2]) karena recorder menyalin saat panggilan.
LittleTest hanya menaikkan counter lokal (PadFree.cpp) — abaikan.
BELUM TERBUKTI: offset embeddedPacketState di RxPipeline (recorder
harus memastikan Execute tidak menulis di luar block fake;
alokasikan pipeline 0x100 nol dan periksa P2Core.h saat integrasi).

### F2 — Fake TXD/texture/clump/atomic/material
- TXD: pola fake pool test_wave5 (CTxdStore::ms_pTxdPool palsu:
  objects/byteMap/size/firstFree) agar Push/Find/Set/PopCurrentTxd
  tidak deref pool null. Inilah dugaan penyebab CCoronas::Init,
  CSkidmarks::Init, C3dMarkers::Init belum verified walau pernah
  masuk daftar kasus platform_world (Init marker/skid sengaja
  dikeluarkan dari always-real: "loads clumps via TXD/streaming",
  "RwTextureReads from particle TXD; neither store exists here").
- Texture: RwTextureRead tanpa dictionary kemungkinan return null
  (BELUM TERBUKTI di harness); adapter harus menerima dua hasil:
  bandingkan hanya null-vs-nonnull + state class, bukan alamat.
  Untuk render yang menderef `tex->raster` tanpa cek
  (CSkidmarks::Render gpSkidTex, CCoronas RenderReflections
  gpCoronaTexture[3], RenderSunReflection [4], Render flare [0],
  CPointLights::RenderFogEffect gpCloudTex[0], CCheckpoint::Render
  gpFinishFlagTex), seed pointer tekstur palsu per sisi:
  block 0x40 dengan raster di +0x00 menunjuk block raster palsu
  terpisah; render-state set(1, raster) masuk jalur error
  curCamera-null sehingga nilai raster tidak pernah dipakai GL.
- Clump/atomic: fabricate rantai pointer yang dibaca source:
  clump+0x08=frame (frame+0x20 RwMatrix 0x40), atomic+0x30=
  geometry, geometry+0x28=materialList*, materialList[0]=material,
  material+0x08=colour, atomic+0x70=renderCB (recorder adapter),
  atomic+0x08=frame. RpClumpForAllAtomics/RpAtomicClone/
  RwFrameCreate sudah verified, jadi AddMarker/DeleteMarkerObject
  bisa memakai objek RW asli hasil clone/create di atas fake
  engine; RpClumpRender masih reversed — dengan atomic ber-renderCB
  recorder ia teramati sebagai hitungan callback + frame matrix.
  emu_Enable/DisableAlphaModulate, SetBrightMarkerColours,
  ReSetAmbientAndDirectionalColours, ActivateDirectional,
  SetAmbient/DirectionalColours: semua reversed, efeknya global
  lighting/emu; seed globalnya bila resolve, kalau tidak cukup
  pastikan tidak crash dengan fake engine dan catat sebagai
  cabang tak-teramati (parsial, bukan bisa).

### F3 — Fake sprite/camera-screen
CSprite::CalcScreenCoors membaca TheCamera.m_viewMatrix
(+0xA60 dipakai C3dMarkers::Render untuk transformPoints),
CDraw::ms_fNearClipZ/ms_fFarClipZ/ms_fFOV, RsGlobal width/height.
Seed: TheCamera kedua sisi (matriks pandang identitas-ish yang
memetakan titik uji ke z>near, ActiveCam +0x5F, cam bytes
+0x17F..0x181 per stride 0x228, LODDistMultiplier +0xF4,
m_cameraMatrix untuk up/right/at, distanceToWater +0xE8),
Scene.camera raster width/height (Scene+0x08 -> +0x80 -> +0x18/
0x1C), RsGlobal 640x448, CDraw clip/FOV. Buffered sprite menulis
TempVertexBuffer+0x12000 + TempBufferRenderIndexList dan counter
file-local Sprite.cpp; FlushSpriteBuffer menggambar via Im3D/Im2D.
Observable: snapshot TempVertexBuffer wilayah sprite + counter
sebelum/sesudah flush, OffScreen/SunScreenX/Y, aCoronas.
InitSpriteBuffer sudah verified (butuh engine zBufferNear/Far).
RenderOneXLUSprite (immediate, CCheckpoint flag) menggambar
langsung — observable hanya lewat F1/Im2D dispatch; catat parsial.

### F4 — Fake player / ped pool / collision cache
- FindPlayerPed/Coors/CentreOfWorld membaca CWorld::Players
  (pPed +0x00; posisi ped m_pMat +0x18 -> +0x30 atau transform
  +0x08). Seed Players kedua sisi dengan fake ped buffer identik
  (alamat beda, kecualikan pointer dari cmp), termasuk
  m_pWeaponClump +0x650 untuk AddWeaponStreak dan moveSpeed +0x68.
- CPools::ms_pPedPool palsu: m_nSize, m_aStorage stride 0x9C8,
  m_aFlags; ped uji: flags +0x28 bit0, intelligence +0x538 ->
  eventGroup +0xC8 (CEventGroup::Add verified, tapi Add pada
  group palsu butuh layout group asli — BELUM TERBUKTI aman;
  alternatif seed ped di luar box agar PushPeds hanya menguji
  box/skip, dan satu ped di dalam box sebagai kasus terpisah).
  g_fx (FxManager storage) pointer sistem +0x48/+0x70 harus
  menunjuk FxSystem palsu atau AddParticle (verified) akan
  menulis ke sistem null.
- Collision: CWorld::ProcessLineOfSight/ProcessVerticalLine/
  GetIsLineOfSightClear/FindGroundZFor3DCoord/
  CColStore::HasCollisionLoaded membaca sektor CWorld + colstore.
  Tanpa data cache game, hasil yang bisa di-seed hanya "tidak ada
  hit" (sektor kosong) — BELUM TERBUKTI aman/tidak crash; itu
  sebabnya cabang hit diklasifikasikan parsial, bukan bisa.
  Cache CPointLights (aCachedMapReads[32] 0xCEA320,
  aCachedMapReadResults[32], NextCachedValue) sebaliknya murni
  dan bisa di-seed penuh untuk cabang hit.

### F5 — Audio/FX recorder ringan
CAEWaterCannonAudioEntity::Initialise murni tulis field (m_pGameEntity,
splash pos/strength, m_bInitialised=1) — aman di storage cannon
+0x330, bandingkan kecuali pointer. Service gated
m_bInitialised + IsSoundBankLoaded(59,0)/(39,2): seed
m_bInitialised=0 untuk cabang no-op; cabang aktif butuh soundbank
hardware — tidak-bisa di harness, catat sebagai cabang parsial.
ClearSplashInfo/SetSplashInfo tulis field saja (periksa saat
integrasi). CFireManager::ExtinguishPointWithWater dengan
gFireManager ter-nol (semua m_bActive=0) + pActiveScripts null
aman; seed satu fire aktif dekat titik untuk cabang damage.

## 3. Klasifikasi 69 fungsi

Definisi: **BISA** = adapter langsung pola existing (gpair/seed
kedua sisi, pwSetupRwScene/Full, srand sync), logika utama
teramati; cabang sub-call tertentu boleh di-gate ke jalur aman
dan dicatat. **PARSIAL** = butuh satu fixture F1–F5 di atas;
sesudah itu teramati. **TIDAK** = butuh data cache/streaming game
asli atau efek tak teramati di harness standalone.

### BISA — 26
| Fungsi | Adapter / observable |
|---|---|
| CWaterLevel::FindNearestWaterAndItsFlow | seed m_aQuads[301]/m_aVertices[1021]/m_nNumOfWaterQuads + TheCamera pos; cmp m_CurrentDesiredFlowX/Y + TheCamera+0xE8[2]; kasus cam di luar ±3000, quad tanpa waves, tie vertex |
| CWaterLevel::SetCameraRange | seed cam pos; cmp CameraRangeMin/MaxX/Y (floor/ceil x2) |
| CWaterLevel::SyncWater | seed CTimer::m_snTimeInMilliseconds; cmp m_nWaterTimeOffset |
| CRegisteredCorona::Update | instance 0x50 + statics CCoronas (NumCoronas/ScreenMult/SunBlockedByClouds/bChangeBrightnessImmediately) + timer + cam; cabang LOSCheck=0 dan sun-blocked id=2; fade in/out, snap quirk, kill, attached-null. Cabang LOS asli = parsial F4 |
| CCoronas::Update | aCoronas[64] seed + ScreenMult + cam look bytes + GetLookDirection; LastCamLook file-local disinkronkan dengan panggilan pemanasan identik dulu (atau gpairNames _ZL) |
| CMovingThings::Init | seed CPlaneTrails::aArray[3] aTimeWhenAdded, point-light cache, CEscalators::aArray[32]; cmp ketiganya (sub-Init verified) |
| CMovingThings::Shutdown | escalator seed bActive/bUsed, pSteps null (counts stale quirk); cabang step: fake object vtable[1]=recorder + CWorld::Remove — catat parsial kecil |
| CMovingThings::Render | body kosong (ret); panggil kedua sisi, cmp state tak berubah. Bukti lemah tapi jujur |
| CSpecialFX::Update | seed aStreaks/aTraces/m_aCheckPtArray/m_angleDiamond + fake player (F4 ringan: Players saja); marker m_bIsUsed=0. Cabang marker aktif = F2 |
| CBulletTraces::Update | aTraces[16] seed + timer; expiry unsigned, bIsUsed byte mentah >1 |
| CCheckpoints::Update | m_aCheckPtArray[32] seed type 5/6/7/8 + fake player coors; cmp array (Normalise, rotFlag, NaN multiSize) |
| CCheckpoints::PlaceMarker | fake centre/coors; slot match/257/evict-largest-range, konversi type 3/5/7->6/8 dekat player, return offset slot |
| CBrightLights::Init | cmp NumBrightLights=0 |
| CBrightLights::RegisterOne | TheCamera seed (+0xF4 LODDistMultiplier, matriks/null); type 0, penuh, dist>60 (DistToCam tetap tertulis quirk), NaN dist lolos |
| CSkidmarks::Update | aSkidmarks[32] seed status/NumPoints/timer; deadline 2500/5000, 5000/10000, 10000/20000, INACTIVE lewat RemoveTime |
| C3dMarkers::User3dMarkerAtomicCB | rantai atomic->geometry->material palsu + m_user3dMarkerColor; return null, material+0x08=colour |
| C3dMarker::IsZCoordinateUpToDate | instance m_mat.tx/ty (CMatrix +0x30/+0x34) vs LastMapReadX/Y uint16 trunc, negatif |
| C3dMarker::SetZCoordinateIfNotUpToDate | idem; tz hanya berubah bila tak up-to-date |
| RenderBuffer::ClearRenderBuffer | seed TempBufferIndices/VerticesStored; cmp nol, *ToBeStored tak tersentuh |
| RenderBuffer::StartStoring | di bawah kapasitas: return pointer offset terhadap TempBufferRenderIndexList/TempVertexBuffer per sisi + Indices/VerticesToBeStored. Cabang flush >=0x1000/0x800 = F1 parsial |
| RenderBuffer::StopStoring | seed index list + counters + ToBeStored (termasuk <=0); cmp index ter-offset uint16 + counters maju |
| CWaterCannon::Init | instance 0x3F8 + timer; cmp ID/PointClosestToOrigin/LastTimeElementStored/aPointsUsed + WaterCannonIndexList global + audio storage kecuali pointer |
| CWaterCannon::Update_NewInput | instance; aPoints/aSpeed/aPointsUsed[PointClosestToOrigin]; indeks dalam 0..31 saja (OOB quirk jangan diuji) |
| CWaterCannon::Update_OncePerFrame | fisika titik + slot advance >150ms (mod-32 signed) + ID=0 bila kosong; gate PushPeds via (frameCounter+index)&3!=0, gFireManager nol; cabang PushPeds = F4 |
| CWaterCannons::UpdateOne | aCannons[3] seed; match ID, slot bebas (Init lalu ID=id quirk), penuh -> drop; id=0 match slot bebas |
| CWaterCannons::Update | audio m_bInitialised=0 (Service no-op), ID campuran; cmp aCannons. Cabang Service aktif = tidak-bisa (soundbank) |

### PARSIAL — 40
| Fungsi | Fixture + observable |
|---|---|
| CCoronas::Render | F2+F3: Scene raster, pTex palsu, flare type 0/1/2 (rand sync, LOS F4), gpCoronaTexture[0]; cmp OffScreen + sprite buffer snapshot |
| CCoronas::RenderReflections | F2+F3+F4: WetRoads>0, gpCoronaTexture[3], HeightAboveGround seed valid agar ProcessVerticalLine tak perlu; cmp sprite buffer + bHasValidHeightAboveGround. WetRoads<=0 saja = lemah |
| CCoronas::RenderOutGeometryBufferForReflections | F1: Temp counters/vertex/index; cmp recorder + counters nol; indices=0 early-return |
| CCoronas::RenderSunReflection | F1+F2: vectorToSun/colours/weather/cam seed, gpCoronaTexture[4]; cmp 44 vertex + 126 index di recorder/Temp buffer, counters akhir nol; early-out sunVec.z/strength |
| CCoronas::Init | F2: fake TXD pool; cmp Identifier[64]=0, NumCoronas=0, gpCoronaTexture null-vs-nonnull per slot nama |
| CCoronas::DoSunAndMoon | F3: colours/vectorToSun/farClip/currArea seed; cmp aCoronas id 1/2 + SunScreenX/Y (termasuk 1000000 off-screen) |
| CMovingThings::Update | seed MobileSettings+0x10>=2 (gate PlaneTrails), aArray trails/escalators, coronas untuk RegisterCorona plane; cmp trails+escalators+aCoronas. Settings<2 = hanya escalator |
| CMovingThings::Render_BeforeClouds | F1: weather/colours seed agar alpha>limit; cmp recorder trail Render. Alpha<=0.0001 = lemah |
| CLines::RenderLineNoClipping | F1: cmp v[2] pos+colour ByteSwap di recorder (normal/uv stale ikut snapshot), RenderLine(0,1) |
| CLines::RenderLineWithClipping | F1: segment cap 7, NaN dist -> 7, interpolasi warna; cmp TempVertexBuffer[0..13] + primType 1 + index count |
| CLines::ImmediateLine2D | F1/Im2D: cmp LinesVertexBuffer[2] x/y+colour bytes (z/rhw/s/t stale); urutan render-state tak teramati (curCamera null) |
| CPointLights::RenderFogEffect | F2+F3+F4: gpCloudTex[0] palsu, aLights FogEffect 1/2 type point/directional, cache hit untuk groundZ; cmp sprite buffer. CutsceneRunning=1 = lemah |
| CPointLights::ProcessVerticalLineUsingCache | cache-hit BISA subset; miss butuh F4 collision (hasil false sektor kosong BELUM TERBUKTI); cmp result + cache + NextCachedValue wrap |
| RenderBuffer::RenderStuffInBuffer | F1: buffer isi + kosong (quirk transform 1 vertex stale, index {0,0,0}); cmp recorder + counters nol walau transform gagal (varian F1 return 0) |
| CSkidmarks::Init | F2: fake TXD; cmp Clear status + SkidmarkIndexList 96 index + gpSkidTex null-vs-nonnull |
| CSkidmarks::Shutdown | F2: gpSkidTex palsu/null; RwTextureDestroy tanpa cek null — uji null dulu di kasus terpisah (crash terisolasi fork) |
| CSkidmarks::Render | F1+F2: gpSkidTex raster palsu, DNBalanceParam seed, slot ACTIVE/INACTIVE fade; cmp TempVertexBuffer per slot + recorder |
| C3dMarkers::User3dMarkersDraw | F2: ms_user3dMarkers aktif + clump[5] palsu; cmp frame matrix (pos+sin bob), material colour, ms_imf state slots, renderCB hitungan |
| C3dMarkers::DirectionArrowsDraw | F2: arrows aktif normal (0,0,1) dan miring; cmp frame matrix dua pass (fSize, 0.8x), bActive=false one-shot, material colour hitam->warna |
| C3dMarkers::Update | F2: marker m_bIsUsed=1 dengan m_pRwObject frame palsu + m_mat.m_pRwMat; cmp m_angleDiamond + m_bIsActive + RwMatrix hasil UpdateRW |
| C3dMarkers::Render | F2+F3: frustum gate (transformPoints cam+0xA60, near/far, IgnoreRenderLimit, type 4), marker Render recorder; cmp NumActiveMarkers + m_bIsUsed/Active reset |
| C3dMarkers::PlaceMarkerCone | F2/F4 via PlaceMarker; gate dist<1.6 dari kamera BISA subset; cmp marker array + alpha dari m_colDiamond.a |
| C3dMarkers::PlaceMarker | F2+F4: fake centre, AddMarker clone, ProcessLineOfSight/GetWaterLevelNoWaves/UpdateZCoordinate cabang; type>6, steal type 0/3/5/6, update-in-place type 0..6. Ini gerbang CCheckpoint::Render juga |
| C3dMarkers::PlaceMarkerSet | F2/F4 via PlaceMarker; alpha/3, rotateRate=1 quirk |
| C3dMarker::AddMarker | F2: m_pRpClumpArray palsu per type (3->0, 2->1, lain->[type], type<7 saja), MarkerAtomicCB, clone/frame asli; cmp field scalar + geometry flags |=0x40 + return |
| C3dMarker::DeleteMarkerObject | F2: atomic/frame asli hasil create; cmp sentinel 0x101, identifier/startTime nol, m_pRwObject null. Slot bebas = crash quirk, jangan |
| C3dMarker::Render | F2: renderCB recorder di atomic+0x70, material palsu, type 0..6 (alpha paksa 0xFF type 0/5/6, at-column x20 type 2, orientasi type 3/4); cmp RwMatrix ter-scale + material colour |
| C3dMarker::UpdateZCoordinate | F4: gate up-to-date/dist>=10000 BISA subset; HasCollisionLoaded/FindGroundZ cabang hit butuh collision cache; cmp tz + LastMapRead stamp |
| CSpecialFX::Shutdown | F2: clump array null (Shutdown marker verified), gpFinishFlagTex/Mirrors pBuffer/pZBuffer palsu-or-null; cmp pointer null sesudah destroy |
| CSpecialFX::AddWeaponStreak | F4: fake player + weaponClump frame LTM; type 2/5/8 vs lain; cmp aStreaks hasil RegisterStreak. Tanpa player/clump = lemah |
| CSpecialFX::Render | F1+F2+F3 komposit: settings+0x10==3 gate BulletTraces, streaks/shiny/markers/checkpoints seed aktif; observable hanya gabungan recorder+state akhir |
| CSpecialFX::Render2DFXs | F3: RsGlobal + font/sprite2d; cabang snapshot BISA subset (SnapShotFrames, ms_fTimeScale, cam Alpha/BetaSpeed); overlay video/lift cmp gString/gGxtString + Draw2DPolygon tak teramati langsung |
| CBulletTraces::Render | F1: aTraces aktif + TheCamera pos; cmp 6 vertex/trace di recorder (alpha hanya vertex 3), index list, frac dari timer |
| CBrightLights::Render | F1 + srand sync: type traffic 1..15/small/car; cmp TempVertex/Index buffer + counters + NumBrightLights=0; flush di tengah (pendingIndices) |
| CBrightLights::RenderOutGeometryBuffer | F1: gate TempBufferIndicesStored; cmp recorder + counters nol, NumBrightLights tak tersentuh |
| CCheckpoint::Render | F2+F3+F4: type 0..8; cmp m_aMarkerArray (PlaceMarker type 2/4), ms_directionArrows type 0, m_pos.z water level; flag sprite type 1 hanya F3 |
| CCheckpoints::Render | F2/F3 via CCheckpoint::Render; loop m_bIsUsed + tail state. Semua tak terpakai = lemah |
| CWaterCannon::PushPeds | F4: ped pool palsu stride 0x9C8, ped dalam/luar box, intelligence/eventGroup, g_fx sistem palsu; cmp ped flags/moveSpeed + particle recorder. Pool kosong = lemah |
| CWaterCannon::Render | F1+F5 + srand sync: titik berurutan, cam up matrix, LOS splash cabang F4; cmp WaterCannonVertices[12] + recorder + audio splash field |
| CWaterCannons::Render | F1 via CWaterCannon::Render; ID campuran. Semua ID=0 = lemah |

### TIDAK-BISA — 3
| Fungsi | Alasan |
|---|---|
| C3dMarkers::Init | loadClump("cylinder"/"hoop"/"diamond_3"): GetModelInfo + RequestModel + LoadAllRequestedModels + vtable CreateInstance — butuh model/TXD cache game asli; tanpa itu deref modelInfo null. Bagian inisialisasi array saja tak bisa menyelesaikan fungsi |
| C3dMarkers::LoadMarker | loadClump(name) yang sama; return clump asli tak bisa difabrikasi setara |
| CSpecialFX::Init | memanggil C3dMarkers::Init (di atas) + RwTextureRead("finishFlag") dari TXD particle; sisa inisialisasi array-nya sendiri sebenarnya BISA, tetapi fungsi tak pernah selesai di harness |

Catatan cabang tidak-bisa di dalam fungsi parsial/bisa: Service
audio aktif (soundbank), cabang collision-hit ProcessLineOfSight/
ProcessVerticalLine/GetWaterLevelNoWaves dengan dunia asli,
RpClumpRender GL asli, urutan RwRenderStateSet (curCamera null),
Draw2DPolygon/DrawRect/PrintString piksel. Adapter tetap bernilai
untuk logika state/vertex; jangan klaim cabang itu terverifikasi.

## 4. Kebutuhan render state / data cache (ringkas untuk integrator)

- Render state: TIDAK ada yang perlu di-seed untuk BISA; fake
  engine curCamera=null membuat Set/Get jalur error. Yang perlu
  di-seed justru slot penyimpanannya: CPostEffects::ms_imf
  +0x140/+0x144/+0x148/+0x150 (save/restore marker draw),
  MobileSettings::settings +0x10 (gate PlaneTrails>=2,
  BulletTraces==3), CCustomBuildingDNPipeline::m_fDNBalanceParam,
  CWeather WetRoads/CloudCoverage/Foggyness/Wind/HeadLightsSpectrum,
  CTimeCycle m_CurrentColours/m_VectorToSun/m_CurrentStoredValue,
  CGame::currArea, CDraw near/far/FOV, CCutsceneMgr::ms_running.
- Data cache statis per class (seed kedua sisi, ukuran dari header):
  m_aMarkerArray 32x0xB8 + ms_user3dMarkers 5x0x1C +
  ms_directionArrows 5x0x30 + m_pRpClumpArray[7] + m_angleDiamond/
  m_colDiamond/NumActiveMarkers/IgnoreRenderLimit;
  aCoronas 64x0x50 + NumCoronas/ScreenMult/LightsMult/MoonSize/
  SunScreenX/Y/SunBlockedByClouds/bChangeBrightnessImmediately +
  gpCoronaTexture[10] + Sun/HeadLightsFlareDef (gsync .data);
  aSkidmarks 32x0x158 + gpSkidTex + SkidmarkIndexList[96];
  aBrightLights 32x0x38 + NumBrightLights + TrafficLights* (gsync);
  m_aCheckPtArray 32x0x38 + NumActiveCPts; aLights 32x0x38 +
  NumLights + aCachedMapReads/Results[32] + NextCachedValue +
  gpCloudTex[2]; aTraces 16x0x2C; aCannons 3x0x3F8 +
  WaterCannonVertices[12]/IndexList[18] (file-static, gpairNames);
  TempVertexBuffer (0x24/vertex, wilayah sprite +0x12000) +
  TempBufferRenderIndexList + TempBufferIndices/VerticesStored +
  RenderBuffer::Indices/VerticesToBeStored; CLines v[2]/
  LinesVertexBuffer[2] (file global, gpairNames bila resolve);
  CPlaneTrails::aArray[3]x0x100 + CEscalators::aArray[32]x0x208 +
  deletingEscalator; aStreaks/aShinyTexts/NumBrightLights/
  NumShinyTexts/m_aLightFxArray untuk SpecialFX; gpFinishFlagTex +
  CMirrors pBuffer/pZBuffer/TypeOfMirror/MirrorFlags;
  CWaterLevel m_aQuads[301]x0xA/m_aVertices[1021]x0x14/
  m_nNumOfWaterQuads/flow/CameraRange*/m_nWaterTimeOffset;
  TheCamera (pos +0x08 / matriks +0x18->+0x30, ActiveCam +0x5F,
  cam stride 0x228, LODDistMultiplier +0xF4, distanceToWater +0xE8,
  m_viewMatrix +0xA60, frustum +0xB50..+0xB7C, m_cameraMatrix),
  Scene (+0x08 camera -> +0x80 raster -> +0x18/0x1C),
  CTimer ms_fTimeStep/m_snTimeInMilliseconds/m_FrameCounter/
  ms_fTimeScale, CWorld::Players, CPools::ms_pPedPool,
  gFireManager, g_fx, RsGlobal, gString/gGxtString.
- Pointer di dalam cache (pTex, pEntityAttachedTo, m_pRwObject,
  m_pMaterial, pSteps, gp*Tex) selalu alamat per sisi; memcmp
  penuh array hanya sah sesudah pointer dinormalisasi/dikecualikan.

## 5. Urutan integrasi yang disarankan

1. Kasus BISA dulu (draft .cpp): waterlevel3, registered-corona,
   coronas-update, movingthings, skidmarks-update, brightlights,
   bullet-traces-update, checkpoints, marker-z, atomic-cb,
   renderbuffer, watercannon(s), specialfx-update. Per-entry split
   seperti wave 5+ agar crash satu simbol tak menenggelamkan slice.
2. Fixture F1 sekali, lalu semua render vertex-writer: lines,
   renderbuffer-stuff, brightlights-render, skidmarks-render,
   bullet-render, coronas-out/sun, watercannon-render,
   moving-before-clouds. Ini panen terbesar (40 parsial mayoritas
   terbuka oleh F1+F2).
3. F2 (TXD pool + tekstur/clump palsu): coronas/skidmarks init,
   marker draw/add/delete/render, place-marker, checkpoint render.
4. F3/F4: coronas render/reflections/do-sun, pointlights fog,
   specialfx render/2dfx, pushpeds, update-z.
5. TIDAK-BISA tetap `reversed` dengan alasan di atas; jangan
   dipaksa lewat stub yang mengklaim verified.

## 6. Ringkasan jumlah

**Bisa-A/B-langsung 26, parsial 40, tidak-bisa 3, total 69.**
