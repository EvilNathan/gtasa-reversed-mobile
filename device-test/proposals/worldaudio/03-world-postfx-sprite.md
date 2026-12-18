# 03 — WORLD-POSTFX-SPRITE: draft adapter A/B differential

Worker 3/10, slice WORLD/STREAMING+AUDIO, kelompok
WORLD-POSTFX-SPRITE. Draft saja: tidak ada file bersama yang
disentuh, tidak commit/push, tidak perangkat/ADB, kode reversed
tidak diubah. Companion draft:
`03-world-postfx-sprite.cpp` (harness perekam + kasus
representatif tiap keluarga; syntax-check host lolos, belum
di-build untuk device, belum terhubung ke `cases.inc`).

## Koreksi jumlah (TERAMATI dari ledger)

Tugas menyebut 128 fungsi (CSprite 15). Ledger saat ini
(`ledger/functions-arm64.csv`, subsystem `World/Streaming`,
status != `verified`) memberi **131**: CPostEffects 32,
CSprite2d 25, **CSprite 18**, CFont 13, CCredits 7, CMBlur 5,
CMotionBlurStreaks 4, CRegisteredMotionBlurStreak 2,
CShinyTexts 4, CCustomRoadsignMgr 8, CCustomCarPlateMgr 7,
CPlayerSkin 6. Selisih tepat 3 di CSprite; ketiganya ikut
diklasifikasikan di sini agar tidak hilang. Di luar slice ini
ada juga CPostEffects::Save/Load (SaveLoad) dan
CFont::Initialise (Core/Math) yang belum-verified — bukan
kelompok ini.

## Ringkasan klasifikasi

| kelas | arti |
|---|---|
| A bisa-A/B-langsung | pola harness yang sudah ada cukup: statics di-seed identik kedua sisi, fake RwGlobals + recording stub, fake camera/raster/texture buffer. Tanpa GL, tanpa file game, tanpa TXD. |
| P parsial | bisa, tapi butuh fabrikasi ekstra (modul raster/texture/material/geometry freelist, texture dict/TXD pool, file sintetis, fake Im3D pipeline, state player/widget) atau hanya jalur gate yang terjangkau. |
| X tidak-bisa | tidak ada A/B bermakna di harness terisolasi. |

**Total 131: A=88, P=42, X=1.**

| class | total | A | P | X |
|---|---:|---:|---:|---:|
| CPostEffects | 32 | 19 | 13 | 0 |
| CSprite2d | 25 | 23 | 2 | 0 |
| CSprite | 18 | 18 | 0 | 0 |
| CFont | 13 | 7 | 6 | 0 |
| CCredits | 7 | 4 | 3 | 0 |
| CMBlur | 5 | 5 | 0 | 0 |
| CMotionBlurStreaks | 4 | 3 | 1 | 0 |
| CRegisteredMotionBlurStreak | 2 | 1 | 1 | 0 |
| CShinyTexts | 4 | 2 | 2 | 0 |
| CCustomRoadsignMgr | 8 | 3 | 5 | 0 |
| CCustomCarPlateMgr | 7 | 1 | 6 | 0 |
| CPlayerSkin | 6 | 2 | 3 | 1 |

Satu-satunya X: `CPlayerSkin::RenderFrontendSkinEdit` —
deref `clump->frame` dari clump null (load dari alamat 0x8,
TERAMATI di source) sebelum apa pun; kedua sisi crash identik
dan crash bukan bukti perilaku (RESULTS.md: verified hanya
dari A/B direct pass). Tetap `reversed` dengan alasan ini.

## Kenapa hampir semua render bisa A/B tanpa GPU

Kunci slice ini: tidak ada fungsi di sini yang menyentuh GL
langsung. Semua jalur render berakhir di salah satu dari:

1. **Vertex buffer statis** yang ditulis sebelum draw:
   `CSprite2d::maVertices[8]`, `TempVertexBuffer+0x12000`
   (buffer sprite CSprite/CSprite2d/CFont/Radiosity/
   HeatHazeFX/UnderWaterRipple/ShinyTexts),
   `TempBufferRenderIndexList`, `ms_imf.quad/triangle`,
   `pe_vertex[4]`, `StreakVertices`, fontBuffer records.
   Seed sentinel identik kedua sisi -> field stale/quirk
   (mis. t vertex terakhir CSprite rotate, UV Triangle)
   ikut teramati.
2. **Dispatch RenderWare lewat tabel fungsi di RwGlobals**:
   `RwRenderStateSet/Get` -> `eng+0x30/0x38` (Set hanya bila
   `curCamera != null`, kalau tidak error path),
   `RwIm2DRender*` (+ varian `_BUGFIX`, tail-call murni) ->
   `eng+0x40..0x58`, raster create/lock/destroy/render ->
   stdFunc `eng+0x80+8*slot` (create slot 4, lock slot 15 di
   `eng+0xF8`, push/pop context `eng+0xD8`, renderFast
   `eng+0x108`). Pola ini sudah terbukti di
   `test_rw2.cpp:openEngine` (recording stub per slot) dan
   `test_wave5.cpp:setupEngine` (curCamera null -> error
   return). Draft .cpp memasang stub perekam yang juga
   men-snapshot vertex+indices, jadi urutan state, prim type,
   dan isi vertex dibandingkan, bukan hanya hitungan call.
3. **Function pointer di objek kamera**: `RwCameraBegin/
   EndUpdate` = `camera->beginUpdate/endUpdate`
   (`+0x30/+0x38`), dan `RsCameraBeginUpdate` ->
   `RwCameraBeginUpdate(Scene.camera)`. Fake camera dengan
   stub perekam membuat `copyCamToFront()` (CCTV, HeatHazeFX,
   Render) sepenuhnya teramati tanpa device.
4. **Setter global murni**: `emu_SetAltRTContrast/Grading/
   BlurAmt` hanya menulis global grading; `DefinedState2d`
   hanya 14x RwRenderStateSet; `LittleTest` hanya counter.

Yang benar-benar butuh fabrikasi lebih (P): pipeline Im3D
(`RwIm3DTransform` -> `RxPipelineExecute`, deref
`pipeline->nodes`, pipeline null = crash), freelist
raster/texture/material/geometry/atomic/frame, texture
dictionary untuk `RwTextureRead`, TXD pool `CTxdStore`, dan
file (`DATA/FONTS.DAT`, `DATA/<platecharset>`, PNG/.met font).

## Kebutuhan render state / GPU / texture cache

- **GPU/GL: tidak dibutuhkan** untuk A dan sebagian besar P.
  Tidak ada konteks EGL, tidak ada swap buffer, tidak ada
  baca piksel hasil render. Yang dibandingkan adalah input
  ke device (state + vertex + indices) dan state CPU sesudah
  call — persis pola rw2 ("dispatch through the stub table
  proves argument passing only" untuk fungsi RW-nya; di sini
  fungsi yang diklaim adalah penulis vertex/state-nya, jadi
  itu memang perilaku yang diuji).
- **Render state**: fake `RwGlobals` per sisi (0x1000 byte,
  pola rw2): curCamera = fake camera bersama, zBufferNear/
  Far, fpRenderStateSet/Get, fpIm2D*, stdFunc[29], memory/
  string funcs libc, modul error/vector/matrix dibuka per
  sisi pada offset tetap. `RwRenderStateGet` stub harus
  menulis nilai deterministik per state (untuk
  ImmediateModeRenderStatesStore/ReStore sign-extend quirk).
- **Scene/RsGlobal/TheCamera**: `Scene.camera` (+0x08) =
  fake camera (frame +0x08 identity, frameBuffer +0x80 fake
  raster, nearPlane +0xA8, farPlane +0xAC); RsGlobal
  width/height +0x08/+0x0C; TheCamera viewMatrix +0xA10,
  m_pMat +0x18, CamFrontNorm +0xE0, camMode untuk SpeedFX.
  Seed identik kedua sisi (statics reversed mulai nol karena
  init libdtrev dineuter; original .data — pelajaran r8
  test_platform_world).
- **Pointer statics di-seed pointer yang sama** (buffer milik
  adapter) di kedua sisi: `pRasterFrontBuffer`,
  `mpTexture`, `gpHandManTex`, `pCharsetTex`,
  `pPlatebackTexTab`. Dengan begitu field pointer di struct
  yang dibandingkan (mis. `ms_imf.pRasterDrawBuffer`) cocok
  bitwise dan argumen state-1 (raster) bisa dibandingkan raw.
- **Texture cache `/sdcard/GTASA`: hanya untuk jalur P
  file/TXD, dan hanya baca.** README device-test: cache
  read-only, salin subset yang perlu ke external files dir
  app dulu, jangan pernah mengubah cache. Subset relevan:
  `MODELS/FONTS.TXD` (AddStandardTexture),
  `MODELS\PCBTNS.TXD` (CFont::Initialise, di luar slice),
  TXD `particle` berisi `roadsignfont`
  (CCustomRoadsignMgr::Initialise), TXD `vehicle` berisi
  `platecharset`+`plateback1..3`
  (CCustomCarPlateMgr::Initialise), `DATA\FONTS.DAT`
  (LoadFontValues), `DATA\<name>` platecharset dat,
  `Textures\Fonts\JapaneseFont.png/.met`,
  `RussianFont.png/.met`. Rekomendasi: utamakan fabrikasi
  sintetis (fake TXD pool + texture dict berisi fake texture,
  file .dat sintetis kecil) supaya deterministik dan tidak
  tergantung isi cache perangkat; salinan cache hanya bila
  ingin membuktikan parse file asli. Perhatikan
  `CFileMgr::ms_dirName/ms_rootDirName` harus di-seed ke
  direktori app kedua sisi, dan file yang sama dibaca dua
  kali (orig lalu rev) — jangan biarkan call pertama
  mengubah file (LoadPlatecharsetDat jalur gagal <3 token
  tidak menutup file, quirk).
- **rand()**: HeatHazeFXInit (540 call), SpeedFX jitter,
  HeatHazeFX random shift memakai libc rand bersama;
  `srand(seed)` tepat sebelum replay tiap sisi.
- **TU statics** (`nSpriteBufferIndex`, `hpX/hpY/hpS`,
  `pe_vertex`, `gfFogRadius/Angle`, `fontBuffer`,
  `pLockedCharsetRaster`, `verts[4]` CSprite): nama `_ZL...`
  bisa tabrakan antar-TU di libdtrev
  (`--allow-multiple-definition`, peringatan test_rw2).
  Sebelum mengklaim fungsi yang observasinya lewat simbol
  itu, verifikasi keunikan dengan `nm` di libdtrev; bila
  ragu, observasi lewat efek samping (snapshot stub,
  TempVertexBuffer, log) seperti draft .cpp untuk fontBuffer
  dan verts.

## Rencana adapter per keluarga

Urutan pengerjaan disarankan (nilai verified per usaha):

1. **Kosong/konstan (11)**: CMBlur 5, CSprite
   Initialise/Draw3DSprite, CPlayerSkin Begin/End,
   CCustomRoadsignMgr RenderTest/DebugDraw. Panggil dengan
   null, pastikan log kosong + statics tak bergerak.
2. **Murni state/math (19)**: PrintCreditSpace, PrintCreditText, Start/Stop,
   streak Init/Register/Update x2, Shiny Init/RegisterOne,
   SetAddressing/UV, CalcScreenCoors/CalcHorizonCoors,
   FilterFX store/restore, CPostEffects::Update,
   SetupMaterialPlatebackTexture, RenderRoadsignAtomic.
   Input edge: id 0/full/refresh streak, dist NaN/=maxDist
   shiny, design 0xFF/>2 plateback (jangan >2: OOB quirk),
   distSq NaN/1600/250000 roadsign.
3. **Vertex writer + log (51)**: semua CSprite2d Draw*/
   AddToBuffer/RenderVertexBuffer/InitPerFrame/
   SetRenderState, semua CSprite XLU buffered+immediate+
   Flush, CPostEffects DrawQuad/ColourFilter/
   SetFilterMainColour/Darkness/NightVision/Infrared/
   Radiosity/SpeedFX/CCTV/UnderWaterRipple, IMRenderStates
   Store/Set/ReStore, IMFInit/HeatHazeFXInit/DoScreenMode.
   Satu `run(side)` per keluarga, replay orig/rev, bandingkan
   log+buffer; split per simbol (pola r5/r8) supaya satu
   crash tidak membatalkan keluarga. Edge: alpha 0/255,
   rect NaN/negatif, offscreen, FadeNear z<1.3/1.3..2.3,
   flush threshold (nSpriteBufferIndex 511, AddToBuffer
   counter >0xFF4/>0x7F8), DrawCircle type 0/1/7/360,
   bilinear raster w/h 0.
4. **Font print (7)**: seed Details/RenderState/Size
   (Style 0/1 saja; Style 2 membaca Size[2] OOB dan
   Sprite[2]), PrintString/ProcessCurrentString display
   0+1 (wrap/centre/right-justify/justify/token ~r~/~h~/
   PS2Symbol), RenderString drop/edge rekursi, PrintChar
   culling+style>2, RenderFontBuffer multi-record.
   Reset fontBuffer lewat InitPerFrame (sudah verified)
   sebelum tiap replay.
5. **Parsial fabrikasi (42)**, sub-urutan:
   a. Fake Im3D pipeline (4): RegisteredStreak::Render,
      MotionBlurStreaks::Render, ShinyTexts::Render/
      RenderOutGeometryBuffer. Layout di draft .cpp §7.
   b. Raster/texture stub (7): RasterCreatePostEffects,
      Close, SetupBackBufferVertex, Initialise (PostEffects),
      CreateRoadsignTexture, CreatePlateTexture,
      SetupMaterialPlateTexture. Buka modul raster/texture
      per sisi (offset rw2), stdFunc slot4/15.
   c. Fake lights (5): NightVisionSetLights + 4 infrared
      set/restore/store. pAmbient/pDirect = fake RpLight,
      Ambient/DirectionalLightColour seed.
   d. File sintetis (2): LoadFontValues,
      LoadPlatecharsetDat. Parse murni, file kecil di app dir.
   e. TXD/dict (12): SetTexture x2, AddJapanese/Standard/
      EFIGS/Russian, CFont::Shutdown, Roadsign/CarPlate/
      PlayerSkin Initialise, PlayerSkin Shutdown/
      GetSkinTexture. Fake pool pola test_wave5 setupTxd.
   f. Clump/geometry walk (5): SetupRoadsignAtomic,
      CreateRoadsignAtomicA, CreateRoadsignAtomic,
      SetupClump, SetupClumpAfterVehicleUpgrade. Modul
      material/geometry/atomic/frame + material list
      geometry+0x28.
   g. State game/widget (7): CPostEffects::Render, Fog,
      HeatHazeFX (mask FxRender), MobileRender,
      CCredits::Render/RenderCredits/Update. Gate-off dulu; cabang
      player/photo/widget hanya bila fabrikasi player ped/
      vehicle + touch widget dianggap sepadan.

## Catatan kejujuran klaim

- A di sini berarti "adapter bisa ditulis dengan pola yang
  sudah terbukti di harness", bukan sudah verified. Status
  naik hanya sesudah A/B pass di perangkat (AGENTS.md).
- Fungsi gate-only (mis. AddStandardTexture early-return,
  RenderCredits dengan TheText kosong) jangan diklaim dari
  jalur gate saja bila jalur utamanya belum jalan; itu sebab
  mereka P, bukan A.
- DrawBarChart diklasifikasikan A untuk jalur rect
  (drawPercentage=0); jalur teksnya masuk CFont dan harus
  ikut teruji sebelum klaim penuh — catat di adapter.
- Beberapa A bergantung pada resolusi TU-static `_ZL...`
  (FlushSpriteBuffer, HeatHazeFXInit). Bila `nm` menunjukkan
  tabrakan, turunkan ke P dan observasi lewat efek samping.

## Tabel per fungsi


### CPostEffects (32: A=19 P=13 X=0)

| addr | fungsi | kelas | alasan / kebutuhan |
|---|---|---|---|
| 0x6D68C0 | `CPostEffects::RasterCreatePostEffects(RwRect)` | P | RwRasterCreate via stdFunc slot4+freelist raster; camRaster fake |
| 0x6D68E8 | `CPostEffects::SetupBackBufferVertex()` | P | raster create/destroy nyata (modul raster)+pe_vertex TU-static+rand HeatHazeInit |
| 0x6D6A3C | `CPostEffects::ImmediateModeFilterStuffInitialize()` | A | ms_imf 0x160 observable; fake raster/Scene/RsGlobal/engine-z |
| 0x6D6BC8 | `CPostEffects::HeatHazeFXInit()` | A | statics+hpX/hpY/hpS; srand sama sebelum tiap sisi; fake raster |
| 0x6D6E30 | `CPostEffects::Initialise()` | P | =SetupBackBufferVertex |
| 0x6D6E34 | `CPostEffects::Update()` | A | m_bRainEnable dari CWeather::Rain; raster non-null hindari Setup |
| 0x6D6E6C | `CPostEffects::DoScreenModeDependentInitializations()` | A | IMFInit+HeatHazeFXInit, keduanya A |
| 0x6D6EA8 | `CPostEffects::ImmediateModeRenderStatesStore()` | A | RwRenderStateGet dispatch eng+0x38, stub menulis nilai per state |
| 0x6D6F3C | `CPostEffects::ImmediateModeRenderStatesSet()` | A | log render-state recording stub |
| 0x6D6FC0 | `CPostEffects::ImmediateModeRenderStatesReStore()` | A | seed ms_imf state fields; log; sign/zero-extend quirk |
| 0x6D7054 | `CPostEffects::DrawQuad(float, float, float, float, unsigned char, unsigned char, unsigned char, unsigned char, RwRaster*)` | A | ms_imf.quad+log state1/Im2D prim snapshot vertex |
| 0x6D71A4 | `CPostEffects::Close()` | P | null-path A; destroy butuh raster freelist nyata |
| 0x6D72DC | `CPostEffects::Render()` | P | gate-off+copyCam stub bisa; cabang player/vehicle/photo-file tidak |
| 0x6D7EDC | `CPostEffects::Fog()` | P | FindPlayerSpeed tanpa null-check (fake ped), cloudTex double-deref, gfFog TU-static |
| 0x6D82C8 | `CPostEffects::ColourFilter(RwRGBA, RwRGBA)` | A | pe_vertex via snapshot stub RenderIndexed+log state |
| 0x6D848C | `CPostEffects::DarknessFilter(int)` | A | Store/Set/quad/ReStore semua log+ms_imf |
| 0x6D8548 | `CPostEffects::Radiosity(int, int, int, int)` | A | TempVertexBuffer+0x12000 seed, fake raster w/h, Scene near |
| 0x6D8B00 | `CPostEffects::SpeedFX(float)` | A | FX_SPEED_VARS+TheCamera camMode seed, srand, ms_imf quad |
| 0x6D8EC8 | `CPostEffects::NightVision(RwRGBA)` | A | count/timeStep seed, quad+log |
| 0x6D9068 | `CPostEffects::InfraredVision(RwRGBA, RwRGBA)` | A | quad UV+log, SetFilterMainColour ikut |
| 0x6D9284 | `CPostEffects::HeatHazeFX(float, bool)` | P | non-mask A; maskMode FxRender(g_fx) butuh state FX |
| 0x6D9D54 | `CPostEffects::UnderWaterRipple(RwRGBA, float, float, int, float, float)` | A | camera begin/end = fn-ptr stub di fake camera; Temp buffer |
| 0x6DA0B4 | `CPostEffects::CCTV()` | A | copyCamToFront full stub (camera fn-ptr+stdFunc raster) |
| 0x6DA2B8 | `CPostEffects::MobileRender()` | P | FindPlayerPed, emu grade globals, function-statics tak bisa di-seed |
| 0x6DADC0 | `CPostEffects::NightVisionSetLights()` | P | gate A; on-path RpLightSetColor fake pAmbient/pDirect |
| 0x6DADE8 | `CPostEffects::SetFilterMainColour(RwRaster*, RwRGBA)` | A | pe_vertex snapshot+log; arg raster diabaikan quirk |
| 0x6DAF3C | `CPostEffects::InfraredVisionSetLightsForHeatObjects()` | P | gate A; on-path fake lights |
| 0x6DAF64 | `CPostEffects::InfraredVisionStoreAndSetLightsForHeatObjects(CPed*)` | P | fake ped +0x54C/+0x92C, fake lights, colour restore |
| 0x6DB020 | `CPostEffects::InfraredVisionRestoreLightsForHeatObjects()` | P | gate A; on-path fake lights+original colours |
| 0x6DB048 | `CPostEffects::InfraredVisionSetLightsForDefaultObjects()` | P | gate A; on-path fake lights |
| 0x6DB070 | `CPostEffects::FilterFX_StoreAndSetDayNightBalance()` | A | DNBalanceParam+TU-static old; sekuens store/restore |
| 0x6DB0AC | `CPostEffects::FilterFX_RestoreDayNightBalance()` | A | sekuens sesudah Store; cutscene gate |

### CSprite2d (25: A=23 P=2 X=0)

| addr | fungsi | kelas | alasan / kebutuhan |
|---|---|---|---|
| 0x6ECCE8 | `CSprite2d::SetTexture(char*)` | P | null A; non-png RwTextureRead dict; png file+image+raster |
| 0x6ECE54 | `CSprite2d::SetTexture(char*, char*)` | P | null A; RwTextureRead butuh texture dict/TXD |
| 0x6ECEA8 | `CSprite2d::SetAddressingUV(RwTextureAddressMode, RwTextureAddressMode)` | A | fake RwTexture 0x68, filterAddressing+0x60 |
| 0x6ECED8 | `CSprite2d::SetAddressing(RwTextureAddressMode)` | A | fake texture; byte1 quirk |
| 0x6ECF00 | `CSprite2d::InitPerFrame()` | A | Scene.camera fake+engine zNear |
| 0x6ECF5C | `CSprite2d::AddToBuffer(CRect const&, CRGBA const&, float, float, float, float, float, float, float, float)` | A | TempVertexBuffer+index seed; flush-path log |
| 0x6ED3BC | `CSprite2d::RenderVertexBuffer()` | A | counter seed+log indexed prim |
| 0x6ED440 | `CSprite2d::Draw(float, float, float, float, CRGBA const&)` | A | maVertices+log; mpTexture null |
| 0x6ED6C0 | `CSprite2d::SetRenderState()` | A | log state1 raster/null |
| 0x6ED6E0 | `CSprite2d::Draw(CRect const&, CRGBA const&)` | A | maVertices+log |
| 0x6ED858 | `CSprite2d::DrawTriangle(float*, float*, CRGBA const&)` | A | maVertices+log prim3 |
| 0x6EDA38 | `CSprite2d::DrawWithBilinearOffset(CRect const&, CRGBA const&)` | A | fake texture+raster w/h (tanpa null-check) |
| 0x6EDC5C | `CSprite2d::Draw(CRect const&, CRGBA const&, float, float, float, float, float, float, float, float)` | A | maVertices+log |
| 0x6EDEAC | `CSprite2d::Draw(CRect const&, CRGBA const&, CRGBA const&, CRGBA const&, CRGBA const&)` | A | maVertices+log |
| 0x6EE074 | `CSprite2d::DrawRotated(CRect&, float, CRGBA const&)` | A | rotasi murni->Draw corners; maVertices+log |
| 0x6EE198 | `CSprite2d::DrawRotated(CVector2D const&, float, float, float, float, float, float, float, float, float, CRGBA const&)` | A | rotasi murni->maVertices+log |
| 0x6EE29C | `CSprite2d::Draw(float, float, float, float, float, float, float, float, CRGBA const&)` | A | maVertices+log |
| 0x6EE4A4 | `CSprite2d::Draw2DPolygon(float, float, float, float, float, float, float, float, CRGBA const&)` | A | maVertices+log state |
| 0x6EE5E4 | `CSprite2d::DrawBarChart(float, float, unsigned short, unsigned char, float, signed char, unsigned char, unsigned char, CRGBA, CRGBA)` | A | rect path; drawPercentage=1 masuk CFont::PrintString (P) |
| 0x6EE91C | `CSprite2d::DrawRect(CRect const&, CRGBA const&)` | A | maVertices+log |
| 0x6EEB84 | `CSprite2d::DrawTxRect(CRect const&, CRGBA const&)` | A | maVertices+log tanpa state reset |
| 0x6EECC0 | `CSprite2d::DrawRect(CRect const&, CRGBA const&, CRGBA const&, CRGBA const&, CRGBA const&)` | A | maVertices+log alpha-state |
| 0x6EEE8C | `CSprite2d::DrawRectXLU(CRect const&, CRGBA const&, CRGBA const&, CRGBA const&, CRGBA const&)` | A | maVertices+log blend state |
| 0x6EF00C | `CSprite2d::DrawAnyRect(float, float, float, float, float, float, float, float, CRGBA const&, CRGBA const&, CRGBA const&, CRGBA const&)` | A | maVertices+log |
| 0x6EF150 | `CSprite2d::DrawCircleAtNearClip(CVector2D const&, float, CRGBA const&, int)` | A | CMathsSinTable seed identik; Im2D triangle dispatch eng+0x48 |

### CSprite (18: A=18 P=0 X=0)

| addr | fungsi | kelas | alasan / kebutuhan |
|---|---|---|---|
| 0x6E9DF0 | `CSprite::Initialise()` | A | kosong (bare ret) |
| 0x6E9DF4 | `CSprite::Draw3DSprite(float, float, float, float, float, float, float, float, float)` | A | kosong (bare ret) |
| 0x6E9DF8 | `CSprite::CalcScreenCoors(RwV3d const&, RwV3d*, float*, float*, bool, bool)` | A | TheCamera viewMatrix+CDraw+RsGlobal seed; OS_Screen* sama |
| 0x6E9F68 | `CSprite::CalcHorizonCoors()` | A | TheCamera seed m_pMat/transform+CamFrontNorm |
| 0x6E9FE8 | `CSprite::FlushSpriteBuffer()` | A | nSpriteBufferIndex _ZL seed+Temp buffer+log |
| 0x6EA118 | `CSprite::RenderBufferedOneXLUSprite(float, float, float, float, float, unsigned char, unsigned char, unsigned char, short, float, unsigned char)` | A | buffered: Temp+0x12000/index observable, CDraw seed |
| 0x6EA5AC | `CSprite::RenderOneXLUSprite(float, float, float, float, float, unsigned char, unsigned char, unsigned char, short, float, unsigned char, unsigned char, unsigned char, float, float)` | A | immediate: snapshot vertex stub Im2D |
| 0x6EA80C | `CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(float, float, float, float, float, unsigned char, unsigned char, unsigned char, short, float, float, unsigned char)` | A | buffered+offscreen gate; stale t[3] seed sentinel |
| 0x6EAC84 | `CSprite::RenderOneXLUSprite_Triangle(float, float, float, float, float, float, float, unsigned char, unsigned char, unsigned char, short, float, unsigned char)` | A | FadeNear gate+snapshot 3 vertex, UV stale |
| 0x6EADC8 | `CSprite::RenderOneXLUSprite_Rotate_Aspect(float, float, float, float, float, unsigned char, unsigned char, unsigned char, short, float, float, unsigned char)` | A | immediate snapshot; rhw=1 quirk |
| 0x6EB0BC | `CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension(float, float, float, float, float, unsigned char, unsigned char, unsigned char, short, float, float, unsigned char)` | A | buffered observable |
| 0x6EB540 | `CSprite::RenderOneXLUSprite_Rotate_Dimension(float, float, float, float, float, unsigned char, unsigned char, unsigned char, short, float, float, unsigned char)` | A | immediate snapshot |
| 0x6EB7C8 | `CSprite::RenderBufferedOneXLUSprite_Rotate_2Colours(float, float, float, float, float, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, float, float, float, float, unsigned char)` | A | buffered gradient observable |
| 0x6EBD64 | `CSprite::RenderOneXLUSprite_Rotate_2Colours(float, float, float, float, float, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, float, float, float, float, unsigned char)` | A | immediate gradient snapshot |
| 0x6EC108 | `CSprite::RenderBufferedOneXLUSprite2D(float, float, float, float, RwRGBA const&, short, unsigned char)` | A | buffered 2D; m_f2DNearScreenZ/recip seed |
| 0x6EC51C | `CSprite::RenderOneXLUSprite2D(float, float, float, float, RwRGBA const&, short, unsigned char)` | A | immediate 2D snapshot+log ztest state6 |
| 0x6EC658 | `CSprite::RenderBufferedOneXLUSprite2D_Rotate_Dimension(float, float, float, float, RwRGBA const&, short, float, unsigned char)` | A | buffered 2D observable |
| 0x6ECAC4 | `CSprite::RenderOneXLUSprite2D_Rotate_Dimension(float, float, float, float, RwRGBA const&, short, float, unsigned char)` | A | immediate 2D snapshot |

### CFont (13: A=7 P=6 X=0)

| addr | fungsi | kelas | alasan / kebutuhan |
|---|---|---|---|
| 0x6CBCA4 | `CFont::AddJapaneseTexture()` | P | gate A; full: standard TXD+PNG+.met file |
| 0x6CBD40 | `CFont::AddStandardTexture()` | P | early-return fake texture A; full LoadTxd MODELS/FONTS.TXD |
| 0x6CBDEC | `CFont::AddEFIGSFont()` | P | gate/Delete A; full AddStandardTexture TXD |
| 0x6CBE5C | `CFont::AddRussianTexture()` | P | flag quirk A; full TXD+PNG+.met |
| 0x6CC540 | `CFont::LoadFontValues()` | P | parse murni tapi file DATA/FONTS.DAT sintetis+ms_dirName |
| 0x6CC824 | `CFont::Shutdown()` | P | Delete null A; Find/RemoveTxdSlot butuh fake TXD pool |
| 0x6CC8FC | `CFont::PrintChar(float, float, unsigned short)` | A | AddToBuffer Temp observable; Details/RenderState/Size seed style 0/1 |
| 0x6CCEA0 | `CFont::RenderFontBuffer()` | A | record fontBuffer via RenderString dulu; Sprite null texture |
| 0x6CD7F4 | `CFont::RenderString(float, float, unsigned short*, unsigned short*, float)` | A | fontBuffer record observable via flush/AddToBuffer |
| 0x6CDE14 | `CFont::PrintStringFromBottom(float, float, unsigned short*)` | A | layout+PrintString buffer |
| 0x6CDEB0 | `CFont::PrintString(float, float, unsigned short*)` | A | Background=0; buffer record; token/colour |
| 0x6CE14C | `CFont::ProcessStringToDisplay(float, float, unsigned short*)` | A | =ProcessCurrentString display=1 |
| 0x6CE15C | `CFont::ProcessCurrentString(unsigned char, float, float, unsigned short*)` | A | display 0/1, wrap/centre/justify, Size seed |

### CCredits (7: A=4 P=3 X=0)

| addr | fungsi | kelas | alasan / kebutuhan |
|---|---|---|---|
| 0x54796C | `CCredits::Render()` | P | gate-off A; on=RenderCredits |
| 0x5479C4 | `CCredits::RenderCredits()` | P | TheText tanpa GXT=string kosong; fake KeyArray utk teks nyata |
| 0x54DAA8 | `CCredits::PrintCreditText(float, float, unsigned short*, unsigned int&, float, bool)` | A | RsGlobal+Details+fontBuffer; line advance selalu |
| 0x54DBF8 | `CCredits::PrintCreditSpace(float, unsigned int&)` | A | murni: line=(uint)(line+scale*25) |
| 0x6C85A8 | `CCredits::Start()` | A | bCreditsGoing+CreditsStartTime dari CTimer seed |
| 0x6C85D4 | `CCredits::Stop()` | A | bCreditsGoing=0 |
| 0x6C85E4 | `CCredits::Update()` | P | gate A; IsReleased widget41 state touch |

### CMBlur (5: A=5 P=0 X=0)

| addr | fungsi | kelas | alasan / kebutuhan |
|---|---|---|---|
| 0x3910B8 | `CMBlur::CreateImmediateModeData(RwCamera*, RwRect*)` | A | kosong 4B bare ret |
| 0x3910BC | `CMBlur::CreateImmediateModeData(RwCamera*, RwRect*, RwOpenGLVertex*, RwRGBA, float, float, float, float, float, int)` | A | kosong 4B bare ret |
| 0x3910C0 | `CMBlur::OverlayRender(RwCamera*, RwRaster*, RwRGBA, int, int)` | A | kosong 4B bare ret |
| 0x3910C4 | `CMBlur::OverlayRenderFx(RwCamera*, RwRaster*)` | A | kosong 4B bare ret |
| 0x3910C8 | `CMBlur::MotionBlurRender(RwCamera*, unsigned int, unsigned int, unsigned int, unsigned int, int, unsigned int)` | A | kosong 4B bare ret |

### CMotionBlurStreaks (4: A=3 P=1 X=0)

| addr | fungsi | kelas | alasan / kebutuhan |
|---|---|---|---|
| 0x6E41A0 | `CMotionBlurStreaks::Init()` | A | aStreaks id=0 saja, field lain stale sentinel |
| 0x6E4978 | `CMotionBlurStreaks::RegisterStreak(unsigned long long, unsigned char, unsigned char, unsigned char, unsigned char, CVector, CVector)` | A | murni slot aStreaks[4] 0x58; quirk id0/full |
| 0x6E4B48 | `CMotionBlurStreaks::Update()` | A | murni aging/history aStreaks |
| 0x6E5180 | `CMotionBlurStreaks::Render()` | P | render-state log A; streak Render butuh fake Im3D pipeline |

### CRegisteredMotionBlurStreak (2: A=1 P=1 X=0)

| addr | fungsi | kelas | alasan / kebutuhan |
|---|---|---|---|
| 0x6E6724 | `CRegisteredMotionBlurStreak::Update()` | A | murni object 0x58, tanpa id-check quirk |
| 0x6E6790 | `CRegisteredMotionBlurStreak::Render()` | P | StreakVertices observable; RwIm3DTransform pipeline palsu |

### CShinyTexts (4: A=2 P=2 X=0)

| addr | fungsi | kelas | alasan / kebutuhan |
|---|---|---|---|
| 0x6E41CC | `CShinyTexts::Init()` | A | NumShinyTexts=0 saja |
| 0x6E54E8 | `CShinyTexts::Render()` | P | Temp buffer+log A; flush Im3D pipeline palsu+gpHandManTex fake |
| 0x6E7104 | `CShinyTexts::RenderOutGeometryBuffer()` | P | indices=0 no-op A; flush pipeline palsu |
| 0x6E7174 | `CShinyTexts::RegisterOne(CVector, CVector, CVector, CVector, float, float, float, float, float, float, float, float, unsigned char, unsigned char, unsigned char, unsigned char, float)` | A | TheCamera pos seed; fade/dist quirk; aShinyTexts |

### CCustomRoadsignMgr (8: A=3 P=5 X=0)

| addr | fungsi | kelas | alasan / kebutuhan |
|---|---|---|---|
| 0x6C908C | `CCustomRoadsignMgr::Initialise()` | P | TXD particle roadsignfont+raster lock; fake dict/texture |
| 0x6C915C | `CCustomRoadsignMgr::RenderTest(CVector const&)` | A | return 1 konstan |
| 0x6C9164 | `CCustomRoadsignMgr::DebugDrawInternalTexture()` | A | kosong |
| 0x6C9168 | `CCustomRoadsignMgr::CreateRoadsignTexture(char*, int)` | P | raster create/lock stdFunc stub+charset seed; glyph copy |
| 0x6C9574 | `CCustomRoadsignMgr::SetupRoadsignAtomic(RpAtomic*, char*, int)` | P | fake atomic/geometry/material list+CreateTexture |
| 0x6C9628 | `CCustomRoadsignMgr::CreateRoadsignAtomicA(float, float, int, char*, char*, char*, char*, int, unsigned char)` | P | modul material/geometry/atomic/frame freelist |
| 0x6C9B48 | `CCustomRoadsignMgr::CreateRoadsignAtomic(float, float, int, char*, char*, char*, char*, int, unsigned char)` | P | null-line quirk A-ish; inti =CreateAtomicA |
| 0x6C9BC0 | `CCustomRoadsignMgr::RenderRoadsignAtomic(RpAtomic*, CVector const&)` | A | fake atomic/frame/geometry/material; renderCallBack stub perekam |

### CCustomCarPlateMgr (7: A=1 P=6 X=0)

| addr | fungsi | kelas | alasan / kebutuhan |
|---|---|---|---|
| 0x6C863C | `CCustomCarPlateMgr::Initialise()` | P | TXD vehicle platecharset/plateback1..3+raster lock |
| 0x6C892C | `CCustomCarPlateMgr::SetupClump(RpClump*, char*, unsigned char)` | P | fake clump/atomic/geometry/material bernama+CreatePlateTexture |
| 0x6C89A4 | `CCustomCarPlateMgr::SetupClumpAfterVehicleUpgrade(RpClump*, RpMaterial*, unsigned char)` | P | null-material A; walk clump fake |
| 0x6C8A18 | `CCustomCarPlateMgr::SetupMaterialPlatebackTexture(RpMaterial*, unsigned char)` | A | fake material+pPlatebackTexTab seed; design 0xFF region |
| 0x6C8AC0 | `CCustomCarPlateMgr::SetupMaterialPlateTexture(RpMaterial*, char*, unsigned char)` | P | null A; sukses butuh CreatePlateTexture |
| 0x6C8B14 | `CCustomCarPlateMgr::CreatePlateTexture(char*, unsigned char)` | P | raster create/lock stub+charset seed; 8 glyph copy |
| 0x6C8D58 | `CCustomCarPlateMgr::LoadPlatecharsetDat(char const*, unsigned char*, int, int)` | P | parse murni; file DATA/<name> sintetis+ms_dirName |

### CPlayerSkin (6: A=2 P=3 X=1)

| addr | fungsi | kelas | alasan / kebutuhan |
|---|---|---|---|
| 0x6D5970 | `CPlayerSkin::Initialise()` | P | AddTxdSlot/Create/AddRef fake TXD pool |
| 0x6D59B4 | `CPlayerSkin::Shutdown()` | P | RemoveTxdSlot fake TXD pool |
| 0x6D59C4 | `CPlayerSkin::GetSkinTexture(char const*)` | P | current TXD+RwTextureRead dict; fallback gString observable |
| 0x6D5A5C | `CPlayerSkin::BeginFrontendSkinEdit()` | A | kosong |
| 0x6D5A60 | `CPlayerSkin::EndFrontendSkinEdit()` | A | kosong |
| 0x6D5A64 | `CPlayerSkin::RenderFrontendSkinEdit()` | X | deref clump null+0x8 inheren: crash kedua sisi, bukan bukti |
