# 04 — WORLD-SHADOWS-WEATHER adapter A/B draft (worker 4/10)

Slice: 112 fungsi `status != verified`, subsistem `World/Streaming`, kelas
CShadows(23) CShadowCamera(22) CRealTimeShadow(13) CRealTimeShadowManager(12)
CStaticShadow(1) CWeather(11) CClouds(10) CBirds(6) CPlaneTrails(3)
CPlaneTrail(3) CPlaneBanner(4) CPlaneBanners(4).
Catatan: `CPlaneTrails::Update` ada di ledger tapi subsistem `Vehicle`,
jadi di luar slice ini (total reversed kelas-kelas ini 113).
Draft kode pendamping: `04-world-shadows-weather.cpp` (41 simbol
bisa-langsung yang paling jelas; belum diintegrasikan, belum dijalankan).

## Ringkasan klasifikasi

| Kelas | Bisa-langsung | Parsial | Tidak-bisa |
|---|---:|---:|---:|
| CShadows | 6 | 17 | 0 |
| CShadowCamera | 13 | 9 | 0 |
| CRealTimeShadow | 9 | 4 | 0 |
| CRealTimeShadowManager | 6 | 6 | 0 |
| CStaticShadow | 1 | 0 | 0 |
| CWeather | 7 | 4 | 0 |
| CClouds | 4 | 6 | 0 |
| CBirds | 4 | 2 | 0 |
| CPlaneTrails | 2 | 1 | 0 |
| CPlaneTrail | 2 | 1 | 0 |
| CPlaneBanner | 4 | 0 | 0 |
| CPlaneBanners | 4 | 0 | 0 |
| **Total** | **62** | **50** | **0** |

Definisi: *bisa-langsung* = pola harness yang sudah ada cukup (seed statics
dua sisi, objek fake ABI-mirror, engine recording rw2, `srand` sync,
snapshot/restore buffer shared). *Parsial* = hanya sebagian jalur yang bisa
dibuktikan di harness (early-out, tabel/sektor kosong, dispatch recording,
tanpa GL/TXD nyata); jangan claim `verified` hanya dari early-out —
syarat jalur minimum per fungsi dicatat di bawah. *Tidak-bisa* = 0: tidak
ada fungsi yang mustahil total, tapi jalur full-fidelity beberapa fungsi
render/TXD memang tidak bisa direproduksi (itu yang membuat mereka parsial,
bukan tidak-bisa).

## Fakta harness yang menentukan desain (TERAMATI)

1. **Rename `rev_` hanya untuk simbol terdefinisi** (`build_apk.sh`:
   `llvm-objcopy --redefine-syms` dari `defined.txt`). Referensi undefined
   ke simbol yang terdefinisi di gtarev ikut ter-rename (bind ke salinan
   rev_); referensi undefined yang tidak terdefinisi di mana pun tetap nama
   asli dan bind ke **original shared**. Terverifikasi via `llvm-nm
   build-android/libgtarev.a`:
   - Shared original (satu salinan untuk dua sisi): `TempVertexBuffer`
     (0x20000), `TempBufferRenderIndexList`, `TempBufferIndicesStored`,
     `TempBufferVerticesStored`, `gpShadow*Tex` (12), `gpCloudTex`,
     `gpMoonMask`, `g_realTimeShadowMan`, `gFireManager`, `TrailIndices`,
     `Scene`, `carLodLerp`.
   - Salinan rev_ terpisah: semua statics kelas slice ini, `TheCamera`,
     `g_fx`, `gpCoronaTexture`, `RwEngineInstance`, statics
     CTimer/CClock/CTimeCycle/MobileSettings/CWorld/CModelInfo/CCullZones.
   Konsekuensi: buffer Temp dan tekstur global di-**snapshot sebelum orig,
   restore, jalankan rev, bandingkan** (bukan seed dua sisi); statics kelas
   dan eksternal ter-reversed di-**seed identik dua sisi** lalu dibandingkan
   (pola `gpairStat`/`gsync` di test_platform_world.cpp; seeding satu sisi
   adalah pola crash dominan r8). Pointer di dalam statics (pNext bunch,
   pFirstBunch, pEmptyBunchList, slot manager) dinormalisasi jadi indeks
   terhadap array pemiliknya di sisi masing-masing sebelum compare.
2. **Render state / Im2D / Im3D**: pola rw2 (`test_rw2.cpp openEngine`)
   memfabrikasi RwGlobals per sisi: `renderStateSet` di eng+0x30, Im2D di
   eng+0x40..0x58, stdFunc[29] recording stub, `rasterCreateStub` khusus
   (mengisi stride/cType/cFormat), modul error/vector/matrix/memory dibuka
   per sisi. Itu membuktikan urutan+argumen dispatch, **bukan** isi vertex
   (stub hanya mencatat id+argumen skalar) dan bukan hasil GL. Untuk fungsi
   yang output utamanya vertex di stack (InvertRaster, DrawOutlineBorder,
   ShadowRasterRender, RasterResample/Gradient, MakeGradientRaster) perlu
   stub perekam yang **menyalin array vertex** (count dari argumen) —
   ekstensi kecil dari stub rw2, dicatat sebagai kebutuhan di bawah.
   `RwCameraBeginUpdate` default callback (pipe GL) tidak tercakup rw2;
   jalur yang bergantung padanya hanya bisa dibuktikan sampai dispatch /
   early-return bila BeginUpdate gagal.
3. **Texture cache / TXD**: `CShadows::Init`, `CClouds::Init` (dan jalur
   ganti setting di `CShadows::UpdatePermanentShadows`, sudah verified)
   membaca tekstur dari TXD "particle" via
   PushCurrentTxd/FindTxdSlot/SetCurrentTxd/RwTextureRead/PopCurrentTxd.
   Harness tidak punya TXD store; pola yang sudah dipakai: fake TXD pool
   kosong (`ms_pTxdPool` size 0 + `ms_lastSlotFound=-1`, dua sisi) sehingga
   FindTxdSlot gagal dan RwTextureRead mengembalikan null di dua sisi —
   sisa Init (tabel, bunch list, rotasi) tetap teramati, tapi jalur
   tekstur-berhasil tidak terbukti. Karena itu Init = parsial, dan adapter
   lain **tidak boleh bergantung pada Init** untuk mengisi `gp*Tex`:
   seed langsung fake texture shared (refCount besar di +0x64, raster fake
   di +0x00; pola CShadows::Shutdown terverifikasi di test_platform_world).
   `ShadowIndexList` (file-static Shadows.cpp, diisi Init) ikut kosong di
   rev_ bila Init tidak jalan: RenderStaticShadows/CastShadowEntityXY mode
   Temp akan beda indeks kecuali Init dijalankan dua sisi dulu (dengan TXD
   kosong) atau simbol `_ZL...ShadowIndexList` di-seed bila ter-globalize.
4. **`rand()` shared libc**: `std::srand(seed)` sebelum tiap sisi (pola
   test_events/test_hud_weapons). Semua fungsi ber-rand di slice ini
   (Weather Update/AddRain/AddSandStorm/RenderRainStreaks, Clouds Render/
   Volumetric, Birds Create/Update, MovingFog_Create via Update) wajib
   srand-sync per pemanggilan, dan jumlah konsumsi rand yang beda akan
   terlihat sebagai beda state — itu memang sinyal yang dicari.
5. **File-statics tak teramati langsung**: MAX_DISTANCE_PED_SHADOWS(_SQR)
   diisi `CShadows::UpdateStaticShadows` (verified) — panggil dua sisi
   sebagai setup. WindShift/gfVolumetricCloudFader/fgMovingFogAlphaFader
   (Clouds), pPrevRain/rainAlpha/xCoor..rainAlpha[128] (Weather),
   fHeatHaze/mLast/fWaterFogProcessed (Weather::Update) persisten per
   child; urutan pemanggilan orig→rev dalam satu case membuat state awal
   beda kecuali case dipecah per sisi atau pemanggilan pertama dianggap
   warm-up dan hanya pemanggilan berikutnya yang dibandingkan sesudah
   state disamakan lewat jalur publik. Ini alasan beberapa fungsi parsial.
6. **Ctor/dtor duplikat**: C1/C2 dan D1/D2 berbagi alamat yang sama
   (CShadowCamera, CRealTimeShadow, CRealTimeShadowManager);
   `gen_aliases.py` membuat trampoline rev_ untuk nama ledger yang tidak
   terdefinisi. Satu case boleh claim keempatnya bila benar-benar
   memanggil keempat mangled name.
7. Fork-per-case + float tolerance rel 2e-5 sudah ada di framework;
   `expectMem` cocok untuk tabel statics (lane float), tapi lane pointer
   harus dinormalisasi dulu (lihat 1) dan lane pad sentinel harus diisi
   pola besar agar tidak lolos toleransi float (pola rw2 randMat).

## Per kelas

### CShadows — 6 langsung / 17 parsial
Langsung: `AddPermanentShadow` (seed aPermanentShadows[48] 0x40/slot +
CTimer::m_snTimeInMilliseconds dua sisi; termasuk quirk tabel-penuh
slot-47), `StoreShadowToBeRendered` x2 (gp*Tex shared fake,
asShadowsStored+counter dua sisi, batas >47), `StoreShadowForTree` +
`PrintDebugPoly` (kosong; sentinel buffer tak berubah),
`SetRenderModeForShadowType` (log renderStateSet rw2, type 0..255).
Parsial: `Init` (TXD kosong, lihat 3; syarat minimum: bunch list 360
ternormalisasi + aStaticShadows/aPermanentShadows Type=0 + gp*Tex null dua
sisi), `StoreStaticShadow` (jalur near-slot + fade drawDist + sektor
kosong; jalur poly nyata bergantung CastShadowSectorList),
`GeneratePolysForStaticShadow` (sektor kosong = scanCode naik termasuk
wrap 0xFFFF→ClearScanCodes; poly nyata parsial),
`StoreShadowForVehicle` (fake vehicle 0x940 + matrix + colModel via
ms_modelInfoPtrs dua sisi + TheCamera/settings/colours; jalur realtime
high-quality menyentuh g_realTimeShadowMan shared — snapshot/restore;
jalur statis lambat bergantung sektor), `StoreCarLightShadow` (mode kamera
+ Players dua sisi + StoreStaticShadow sektor kosong),
`StoreShadowForPedObject`/`StoreRealTimeShadow` (GetBonePosition pada
fake ped adalah titik rapuh — batasi ke entitas non-ped / bone pos dari
ped ter-seed pwSeedPlayer; IsSphereVisible + FindPlayerPed dua sisi),
`StoreShadowForPole` (fake entity+matrix, sun/side arrays CTimeCycle dua
sisi, sektor kosong), `RenderStoredShadows` (count=0 dan stored+sektor
kosong: urutan render state + raster tekstur fake + flush
RenderStuffInBuffer atas Temp shared; cast sektor nyata parsial),
`Cast{RealTime,Player,}ShadowSectorList` x3 (node fake: skip
scanCode/flags/area/matrix-at.z, vtable rect stub, colModel bounds
tolak/terima), `RenderStaticShadows` (bunch fake per sisi + Temp shared
snapshot + log state; wajib ShadowIndexList terisi, lihat 3),
`CastShadowEntityXY` (fake colModel/colData segitiga, mode ppBunch dan
mode Temp; grup shadow-mesh + clip edge parsial),
`RenderExtraPlayerShadows` (strength=0/tanpa kendaraan + jalur penuh
dengan Players vehicle + CPointLights dua sisi),
`RenderIndicatorShadow` (PlaceMarkerSet menulis statics C3dMarkers dua
sisi; COLMISSIONMARKER file-static nilai awal original BELUM TERBUKTI —
cek/seed dulu), `CastShadowEntityXYZ` (fake rt+shadow camera matrix,
segitiga col, RwMatrixInvert/Scale/Translate engine rw2, Temp shared).

### CShadowCamera — 13 langsung / 9 parsial
Langsung (engine rw2: modul camera/frame/raster/texture/light dibuka per
sisi): ctor C1/C2, dtor D1/D2 + `Destroy` (null dan objek hasil Create),
`Create` (sizePow2 4/7/8/9; normalisasi: raster w/h, byte tekstur
+0x60=2/+0x61=0x33, proyeksi), `ReInitRasters`, `SetFrustum`, `SetLight`,
`SetCenter` (frame matrix hasil compare), `GetRwRenderRaster`,
`GetRwRenderTexture`, `RasterBlur` (null/non-null, argumen diabaikan).
Parsial: `Update(RpClump)` + `Update(RpAtomic)` (BeginUpdate pipe GL;
minimum: clear-white dispatch, early-return BeginUpdate gagal, flag
geometry tersimpan/dipulihkan bila BeginUpdate stub sukses),
`InvertRaster`, `DrawOutlineBorder`, `MakeGradientRaster`,
`ShadowRasterRender` (rantai RwEngineInstance global dua sisi di-seed
fake global camera; quirk u=0xFFFFFFFF), `RasterResample`,
`RasterGradient` (butuh stub penyalin vertex, lihat 2),
`ApplyAlphaMapToRaster` (modul image rw2 + raster berpiksel fake;
InvertRaster di dalamnya dispatch saja).

### CRealTimeShadow — 9 langsung / 4 parsial
Langsung: ctor C1/C2 (sphere tak disentuh — sentinel), dtor D1/D2 +
`Destroy` (light fake + shadow camera null/hasil Create), `Create`
(RpLightCreate + CShadowCamera::Create engine rw2; type 0/1/2/3 →
sizePow2 9/8/4, field hasil compare ternormalisasi),
`SetLightProperties` (frame light fake, RwFrameRotate/TransformVector
engine; copyToCamera true/false), `GetShadowCamera`,
`GetShadowRwTexture` (unchecked — hanya dengan m_ShadowCamera terisi).
Parsial: `SetShadowedObject` (physical fake type atomic/clump/3/invalid,
bounding sphere, transform engine; quirk m_pPhysical tetap terisi saat
gagal), `Update` (type-3/tanpa objek + jalur gradient settings!=2 dengan
g_realTimeShadowMan shared di-snapshot; render atomic/clump parsial),
`DrawBorderAroundTexture` (delegasi DrawOutlineBorder),
`Render` (koordinat floor-div index negatif/positif → ShadowRasterRender
dispatch+vertex).

### CRealTimeShadowManager — 6 langsung / 6 parsial
Langsung: ctor C1/C2 (0x170 sentinel), dtor D1/D2 (kamera embedded null),
`CamDistComp` (shadow/physical fake + TheCamera dua sisi; quirk tak pernah
-1 pada jalur jarak), `ReturnRealTimeShadow` (initialised 0/1).
Parsial: `Init` (40 Create raster 512/256/16 + MakeGradientRaster
BeginUpdate; minimum: initialised=1, 40 slot non-null, ukuran raster per
kelas slot, kamera MB/gradient 128), `Exit` (slot hasil alokasi sisi
masing-masing agar delete valid), `Update` (quality=0 early; jalur penuh
40 shadow/kamera fake lebar raster 512/256/16, qsort slot 1..39,
fade/return, StoreRealTimeShadow+Update dispatch),
`ReInit` (kamera fake; MB/gradient unchecked), `DoShadowThisFrame` +
`GetRealTimeShadow` (link existing langsung; jalur alokasi bergantung
SetShadowedObject fake physical; quirk slot bebas terakhir menang).

### CStaticShadow — 1 langsung
`Free`: rantai bunch fake (pNext ternormalisasi), pEmptyBunchList dua
sisi, field lain basi tak berubah; kasus pFirstBunch null.

### CWeather — 7 langsung / 4 parsial
Langsung: `ForceWeather`, `ForceWeatherNow`, `ReleaseWeather` (readback
statics dua sisi — komentar lama test_world_parse "no observable readback"
tidak berlaku bila statics di-resolve), `SetWeatherToAppropriateTypeNow`
(Players dua sisi untuk FindPlayerCoors), `UpdateInTunnelness` (flags
CCullZones + TheCamera + timeStep dua sisi), `AddHeatHaze`,
`AddStreamAfterRain` (kosong).
Parsial: `Update` (seed semua statics CWeather + clock/timer/timecycle/
cull/player-task dua sisi + srand; jalur petir/audio Service/pad shake
parsial — m_WeatherAudioEntity dua sisi, WhenToPlayLightningSound
dijaga 0 untuk jalur utama), `AddRain` (gate cull/area/kamera/roof;
AddParticle ke sistem g_fx fake dua sisi; ProcessVerticalLine sektor
kosong; rainAlpha/pPrevRain file-static lihat 5),
`AddSandStormParticles` (gate rand + AddParticle fake),
`RenderRainStreaks` (strength naik/turun, Temp shared snapshot, Im3D
dispatch, srand; array file-static lihat 5).

### CClouds — 4 langsung / 6 parsial
Langsung: `Shutdown` (fake texture shared refCount + ms_vc.pTexture dua
sisi; gpMoonMask tak di-destroy), `Update` (statics + orientasi kamera +
Wind/timeStep dua sisi), `SetUpOneSkyPoly` (Temp shared snapshot/restore
+ counter), `MovingFog_Update` (ms_mf 0x600 dua sisi + Foggyness_SF +
kamera + settings + srand untuk Create).
Parsial: `Init` (TXD kosong lihat 3 + Volumetric/MovingFog init statics),
`Render` (CanSeeOutSide, sprite buffer CSprite dua sisi, CalcScreenCoors
atas Scene shared + statics CSprite dua sisi, tekstur fake shared,
srand bintang; jalur moon/stars/low-cloud/rainbow/shooting-star dipilih
lewat clock/weather seed), `RenderSkyPolys` (kamera/player/vehicle/task
dua sisi + RenderOutGeometryBuffer flush), `RenderBottomFromHeight`
(WindShift file-static, gate alpha colours), `VolumetricCloudsRender`
(FxQuality g_fx dua sisi, immediate render states CPostEffects dua sisi,
ms_vc slot, srand spawn, Im3D), `MovingFogRender` (immediate + cull +
player dua sisi, Im3D).

### CBirds — 4 langsung / 2 parsial
Langsung: `Init`, `Shutdown` (bHasBirdBeenShot tak dibersihkan),
`CreateNumberOfBirds` (srand; LOS on dengan sektor CWorld kosong dua sisi
+ LOS off; type seagull/vulture/pigeon/unknown; aBirds+NumberOfBirds
compare, field basi di-seed identik), `HandleGunShot` (aBirds seed,
TestLineSphere murni).
Parsial: `Update` (gate spawn rand/LOS/water-level statics dua sisi;
cull+move langsung sesudahnya), `Render` (Temp shared, CalcScreenCoors,
gpCloudTex[1] fake shared, RenderOutGeometryBuffer).

### CPlaneTrails/CPlaneTrail/CPlaneBanner(s) — 10 langsung / 2 parsial
Langsung: `CPlaneTrails::Init`/`RegisterPoint` (aArray dua sisi + timer;
indeks trail hanya 0..2, OOB adalah UB original), `CPlaneTrail::Init`/
`RegisterPoint` (instance sentinel + timer dua sisi; quirk timestamp tak
di-refresh <2001ms), semua `CPlaneBanner`/`CPlaneBanners` (bare ret;
sentinel aPoints tak berubah; aArray banner tidak punya simbol — jangan
disentuh).
Parsial: `CPlaneTrails::Render` (alpha weather/timecycle dua sisi + gate
<=0.0001 + delegasi trail), `CPlaneTrail::Render` (Temp shared snapshot
pos/colour, Im3D dispatch, TrailIndices shared original; jalur
scaled==0/count<2 saja tidak cukup untuk claim).

## Kebutuhan render-state / texture-cache (untuk integrator)

1. Stub perekam vertex untuk Im2D/Im3D (salin array + indeks, normalisasi
   pointer tekstur/raster jadi id fake) — menaikkan 7 fungsi ShadowCamera
   parsial + RenderRainStreaks/CPlaneTrail::Render jadi teramati penuh
   kecuali hasil GL.
2. Engine rw2 per sisi harus membuka modul tambahan: frame, camera,
   raster, texture, light, image (offset modul non-tumpang-tindih seperti
   ModOff rw2) sebelum Create/Destroy/ApplyAlphaMap diuji.
3. Fake TXD pool kosong dua sisi + fake texture shared (refCount +0x64,
   raster +0x00) sebagai satu-satunya jalur tekstur; tidak ada file TXD,
   tidak ada texture cache nyata yang boleh diasumsikan.
4. Snapshot/restore untuk semua global shared original (daftar di fakta 1)
   di setiap case yang menyentuhnya; khususnya TempVertexBuffer hanya
   dibandingkan pada rentang yang ditulis (counter sebelum flush), karena
   flush RenderStuffInBuffer/RenderOutGeometryBuffer mentransformasi
   vertex in-place lewat dispatch Im3D.
5. Pecah case per fungsi/kelas kecil (pola wave: satu crash tidak
   memblokir slice), claim hanya simbol yang jalurnya benar-benar
   dijalankan; fungsi parsial hanya di-claim bila syarat minimum di atas
   terpenuhi.

Draft .cpp pendamping mengimplementasikan 41 simbol bisa-langsung:
empty-noop (12), plane trail state (4), weather force/tunnel (4),
shadows store (3), ctor/getter/static-free/camdist/return (13),
birds/clouds state (5). Sisanya (21 langsung + 50 parsial) mengikuti pola
yang sama + kebutuhan 1–4 di atas.
