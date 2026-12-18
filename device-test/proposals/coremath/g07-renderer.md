# 07 — CRenderer/CTimeCycle/dll (CORE/MATH, 73 fungsi belum-verified)

Worker slice CORE/MATH grup 07. Sumber: `ledger/functions-arm64.csv`
(subsystem=`Core/Math`, status!=`verified`, 9 class di bawah =
**73 baris terverifikasi hitung**, semua status `reversed`),
implementasi `source/game/Core/{Renderer,TimeCycle,LoadMonitor,Dummy,
CreepingFire,PtrList,AccidentManager,MousePointerStateHelper}.cpp`
+ `source/game/Collision/ColStore.cpp` (CTempColModels), pola adapter
`device-test/native/framework.h`, `tests/test_core_util.cpp` (seed
global dua sisi + snapshot), `tests/test_rwcore.cpp` (ABI adapter
lokal + sentinel). Draft kode kelas A: `g07-renderer.cpp` di folder
ini (8 case, 40 mangled, belum di-wire ke CMake/cases.inc).

Batas scope: class yang sama punya 5 baris di subsystem lain yang
BUKAN grup ini — `CDummy::operator new/delete` (Game/Other),
`CRenderer::ScanSectorList_ListModels{,Visible}` (World/Streaming),
`CTimeCycle::Update` (Game/Other), `CTempColModels::Shutdown`
(Collision). Jangan kreditkan dari sini.

## Hitungan

| Kelas | Arti | Jumlah |
|---|---|---|
| A bisa-A/B-langsung | fake buffer/entity + global ter-seed kedua sisi; jalur utama terjangkau; tanpa RW engine/scene, file, spawn, sektor-global | **40** |
| B parsial | butuh fixture tambahan (sektor-global, alpha-list, player, tabel massal, heap allocator, pool) atau hanya subset cabang yang jujur / hasil tak deterministik | **26** |
| C tidak-bisa (terisolasi) | render state/RW scene nyata, atau file aset game; early-out saja tidak cukup untuk klaim verified | **7** |
| Total | | **73** |

Per class: CRenderer 32 = A8/B18/C6 · CTimeCycle 19 = A16/B2/C1 ·
CLoadMonitor 9 = A6/B3 · CDummy 5 = A4/B1 · CCreepingFire 3 = A2/B1 ·
CPtrList 2 = A2 · CAccident 1 = A1 · CMousePointerStateHelper 1 = A1 ·
CTempColModels 1 = B1.

Kejujuran klaim: kelas B yang hanya subset (early-out/kosong/toleransi
jam) TIDAK boleh menaikkan ledger ke `verified` sendirian — catat
sebagai bukti parsial. Kelas B berfixture lengkap (CalcColoursForPoint,
Setup*Visibility, Scan*/Frustum dengan sektor buatan) bisa naik A
sesudah fixture terbukti jalan di perangkat.

## Temuan kunci: mana yang murni komputasi

- **Murni/state lokal (A)**: seluruh CPtrList, CAccident::IsFree,
  GetMouseSetUp (selalu nol, flag diabaikan), grid CCreepingFire
  SetReady/Update, ctor/dtor/BeginFrame/Render CLoadMonitor, ctor/dtor
  CDummy, hampir semua CTimeCycle kecil (ambient getter, extra colour,
  AddOne, FindTimeCycleBox, vision-FX konstan), daftar LOD CRenderer
  (Init/Shutdown/Reset/base/AddTo) dan ShouldModelBeStreamed
  (geometri + time-model, tanpa RW).
- **Komputasi besar tapi state-nya bisa di-seed (B)**:
  CalcColoursForPoint/FindFarClipForCoors — tidak menyentuh RW sama
  sekali; yang berat adalah fixture tabel [8][23] + clock/weather/
  kamera/settings. Setup*Visibility/Scan*/ProcessLod/Frustum —
  logika visibilitas murni di atas fake entity/model, tapi butuh
  frustum kamera (GetIsOnScreen), occlusion, alpha-list, sektor-global.
- **Benar-benar RW/render (C)**: RenderRoads/Fading/EverythingBarRoads/
  FirstPersonVehicle memanggil RwRenderStateSet + lampu RW + Render
  virtual entitas nyata; RequestObjectsInDirection memakai
  RwMatrixRotate POSTCONCAT yang lewat `multFn` engine-global
  (null tanpa RwEngine dibuka — pola test_rwcore secara eksplisit
  menghindari jalur ini).

## Fixture yang dibutuhkan

### F1 — seed global dua sisi (kelas A, preseden test_core_util)
Simbol reversed terikat `rev_`, jadi orig dan rev punya salinan
global sendiri: seed identik sebelum tiap op, bandingkan snapshot
sesudahnya, seed ulang agar divergensi tidak menular. Data symbol
yang dipakai draft: `CTimer::m_FrameCounter/m_snTimeInMilliseconds`,
`CCreepingFire::m_aFireStatus`, statics CTimeCycle
(m_bExtraColourOn/m_ExtraColour{,WeatherType,Inter}/m_NumBoxes/
m_aBoxes/m_CurrentColours), `CPostEffects::m_b{NightVision,
InfraredVision,InCutscene}`, `CRenderer::ms_pLod{Dont,}RenderList`,
`CModelInfo::ms_modelInfoPtrs`, `TheCamera`, `CGame::currArea`,
`CClock::ms_nGameClockHours`, vtable `_ZTV6CDummy/_ZTV7CEntity`.

### F2 — global BERSAMA (undefined di libdtrev → terikat libGTASA asli)
`PC_Scratch` dan `gfLaRiotsLightMult` tidak didefinisikan di
`source/` (hanya extern), jadi di harness keduanya satu salinan
milik orig yang dibaca/ditulis kedua sisi (preseden komentar
PC_Scratch di test_world_parse). Konsekuensi: (1) resolve hanya
lewat pointer orig, jangan `pair` (rev_ tidak ada); (2) base daftar
LOD kedua sisi harus pointer yang persis sama — itu justru bukti
kuat; (3) fungsi yang menulis PC_Scratch (BuildSectorLists menulis
array 5 pointer di PC_Scratch+0) harus di-reseed di antara panggilan
orig dan rev, kalau tidak sisi kedua mewarisi tulisan sisi pertama;
(4) callee yang tidak ter-reversed (mis. `FindPlayerPed` untuk
CLoadMonitor::EndFrame, `RwV3dTransformPoints` untuk frustum)
berjalan sebagai kode orig untuk kedua sisi dan membaca state orig
saja — seed state orig-nya, dan sadari efek sampingnya terjadi dua
kali di state yang sama.

### F3 — fake entity/model (A: ShouldModelBeStreamed; B: Setup*/Scan*)
Entity 0x60: pos sederhana +0x08, m_pMat +0x18 (null = pos sederhana;
matrix 0x48 translasi +0x30), m_pRwObject +0x20, flag word +0x28
(bit7 visible, 8 BIG, 12, 14 drawLast, 15 fade, 17 offscreen,
19 dontStream, 21, 25 superLowLOD, 27 backface, 30/31 tunnel),
RandomSeed +0x30, m_nModelIndex +0x32, pReferences +0x38,
m_nScanCode +0x48, m_areaCode +0x4B, m_pLod +0x50,
numLodChildren +0x58, numLodChildrenRendered +0x59 (int8!),
m_info +0x5A (type bit0-2, status bit3-7). Model-info: vtable
(slot2 AsAtomic, 5 GetModelType, 6 GetTimeInfo — recording stub
dengan return yang bisa diatur), m_alpha +0x26, m_flags +0x2C,
m_pColModel +0x30 (radius bound +0x24), m_lodDistance +0x38,
m_pRwObject +0x40. `ms_modelInfoPtrs[idx]` kedua sisi diarahkan ke
fake yang sama (model hanya dibaca di ShouldModel; untuk Setup*
yang menulis m_alpha/m_flags pakai salinan per sisi), restore
sesudah case. TheCamera+0xF4 = LODDistMultiplier kedua sisi.
Recording vtable entity (23 slot, Entity.h): 8 CreateRwObject,
9 DeleteRwObject, 18 PreRender, 19 Render, 20 SetupLighting
(return bool — stub harus benar di w0), 21 RemoveLighting.

### F4 — sektor-global + streaming (B: Scan*/Frustum/Request*)
`CWorld::ms_aSectors` (120×120), `ms_aRepeatSectors` (256),
`ms_aLodPtrLists` (30×30), `ms_nCurrentScanCode` (termasuk wrap
0xFFFF → ClearScanCodes menyentuh semua sektor) di-seed kedua sisi
menunjuk daftar CPtrList buatan yang sama isinya (preseden
gpairOpt ms_aSectors di test_platform_world). `CStreaming::
{ms_disableStreaming,ms_numModelsRequested,ms_aInfoForModel}` untuk
mengamati RequestModel; gStreamingFlags/gpEntityList adalah
file-local Renderer.cpp (`_ZL15gStreamingFlags/_ZL12gpEntityList`,
ter-globalize sebagai rev_ bila unik — verifikasi saat integrasi).
Kamera frustum: TheCamera (pos +0x08 / matrix +0x18, RwCamera
+0x930 → fake RwCamera viewWindow +0x90/+0x94, farPlane +0xAC,
frame +0x08 → matrix frame+0x20) — preseden persis di
test_platform_world untuk GetObjectsInFrustum tak langsung.
GetIsOnScreen membaca frustum TheCamera; IsEntityOccluded membaca
state COcclusion (kosong = tidak occluded, BELUM TERBUKTI di harness).

### F5 — tabel TimeCycle massal (B: CalcColoursForPoint/FindFarClip)
Semua tabel [8][23] (~50 simbol: ambient/sky/sun/shadow/farclip/
fog/water/postfx/cloud/highlight/grade RQVector) disalin byte-wise
orig→rev (atau pola sintetis identik dua sisi — pola sintetis lebih
baik: nilai 255/-1 untuk cabang skip blend-box bisa diatur).
Plus seed: CClock jam/menit/detik, CWeather old/new/inter/
underWaterness/inTunnelness/bScriptsForceRain, CTimer::ms_fTimeStep,
CCoronas::LightsMult, CCutsceneMgr::ms_running, MobileSettings
brightness +0x290, TheCamera pos + field +0x988, postfx vision,
m_aBoxes/m_NumBoxes, m_FogReduction, m_CurrentStoredValue,
m_VectorToSun/shadow arrays, m_BelowHorizonGrey,
m_BrightnessAdded*, m_CurrentColours, extra-colour state.
Cabang fog: pakai cameraField<-0.9 (naik) / bScriptsForceRain
(turun) agar PlayerNoRain/CamNoRain (state cull-zone) tidak terpanggil.
Bandingkan: CColourSet hasil 0xDC eksak-per-field (padding
0x4E/0xA2 dikecualikan), m_CurrentColours (ekor vision-FX menulis
ke sana, bukan ke output), m_ExtraColourInter, m_FogReduction,
slot sun/shadow yang berputar, BelowHorizonGrey, BrightnessAdded*.
Jaga indeks valid: weather 0..22, jam 0..23, extra colour hasil
StartExtraColour rentang wajar; di luar itu tabel OOB.

### F6 — pool/player/heap (B sisa)
- CDummy D0: fake pool (storage/flags/size/freeIndex, preseden
  FakePool wave14) dipasang ke `CPools::ms_pDummyPool` kedua sisi,
  restore sesudahnya; bandingkan flag slot + freeIndex.
- CLoadMonitor::EndFrame: player ped lewat state orig
  (FindPlayerPed bersama, F2) — ped null (slot moveSpeed utuh),
  ped jalan (moveSpeed +0x68), ped di kendaraan (flag +0x585 bit0 +
  m_pMyVehicle). timerDef.cyclesPerMs kedua sisi untuk
  GetCyclesPerMillisecond. Bandingkan field-per-field: smoothed
  NaN quirk (0/0) harus dibandingkan sebagai NaN==NaN secara
  eksplisit, bukan expectMem (lane int bisa tertutup toleransi).
- CTempColModels::Initialise: nolkan semua ms_colModel* kedua sisi,
  panggil sekali, bandingkan field terdefinisi + isi array sphere/
  line lewat pointer data yang dinormalisasi (alamat heap beda).
  AllocateData lewat CMemoryMgr::Malloc — inisialisasi memory
  manager di harness BELUM TERBUKTI; fork-per-case mencatat crash
  dengan jujur bila belum siap.
- CCreepingFire::TryToStartFireAtCoors: subset sel terisi /
  <6 fire inaktif (seed gFireManager m_Fires[60] stride 0x38,
  flag +0x00 bit0, kedua sisi) / tanpa ground (sektor kosong →
  ProcessVerticalLine false). Jalur sukses butuh collision world +
  StartFire nyata: di luar subset.

## Klasifikasi per fungsi (73)

### CRenderer (32)
| Alamat | Fungsi | Kelas | Alasan / kebutuhan |
|---|---|---|---|
| 0x4F4218 | `Init()` | A | kosong |
| 0x4F421C | `Shutdown()` | A | kosong |
| 0x4F4390 | `ResetLodRenderLists()` | A | kursor = PC_Scratch bersama +0x60/+0x8000 |
| 0x4F7884 | `GetLodRenderListBase()` | A | return PC_Scratch+0x60, pointer sama dua sisi |
| 0x4F7894 | `GetLodDontRenderListBase()` | A | return PC_Scratch+0x8000 |
| 0x4F6BBC | `AddToLodRenderList(CEntity*, float)` | A | tulis entri + kursor++; tanpa bounds check, jaga jumlah |
| 0x4F78A4 | `AddToLodDontRenderList(CEntity*, float)` | A | sama |
| 0x4F6E24 | `ShouldModelBeStreamed(CEntity*, CVector const&, float)` | A | murni: area/time-model/jarak/lod; F3 |
| 0x4F63DC | `AddEntityToRenderList(CEntity*, float)` | B | append murni, tapi bit14/15 → InsertEntityIntoSortedList (alpha-list pool) |
| 0x4F78C8 | `SetupMapEntityVisibility(...)` | B | logika jarak/LOD murni + GetIsOnScreen/occlusion/CreateRwObject virtual; F3+F4 |
| 0x4F6490 | `SetupEntityVisibility(CEntity*, float&)` | B | + time-model, first-person vehicle, alpha insert; F3+F4 |
| 0x4F6948 | `SetupBigBuildingVisibility(CEntity*, float&)` | B | sama, cabang modelType 6 |
| 0x4F47F4 | `ProcessLodRenderLists()` | B | logika daftar murni; RequestModel + AddEntity cabang dihindari/di-seed |
| 0x4F5E50 | `ScanSectorList(int, int)` | B | F4 sektor-global + SetupEntity + streaming request |
| 0x4F6248 | `ScanBigBuildingList(int, int)` | B | F4; di luar 0..0x1D early-return saja subset |
| 0x4F6D9C | `ScanPtrList_RequestModels(CPtrList&)` | B | daftar argumen buatan + RequestModel teramati via state streaming |
| 0x4F6BE0 | `ScanSectorList_RequestModels(int, int)` | B | F4 |
| 0x4F7014 | `RequestObjectsInFrustum(RwMatrixTag*, int)` | B | F4 + transform titik + ScanWorld polygon; matrix null butuh RwCamera fake |
| 0x4F76AC | `GetObjectsInFrustum(CEntity**, float, RwMatrixTag*)` | B | F4; preseden tak langsung di test_platform_world |
| 0x4F43BC | `ScanWorld()` | B | frustum kamera + dua ScanWorld; subset dunia kosong/sedikit entitas |
| 0x4F4220 | `ConstructReflectionList()` | B | tunnel/occlusion/player ped/ScanWorld/ProcessLod/streaming; subset kosong |
| 0x4F4A48 | `ConstructRenderList()` | B | sama + ground height/mirror/sky; subset kosong |
| 0x4F4CCC | `PreRender()` | B | FadeDistMult (MobileSettings+RQCaps bersama) + PreRender virtual recording + alpha-list walk; shadows di-skip via setting |
| 0x4F501C | `RenderOneRoad(CEntity*)` | B | dispatch vision-FX + Render virtual recording; FilterFX hanya global balance |
| 0x4F56E0 | `RenderOneNonRoad(CEntity*)` | B | subset non-kendaraan (flag27/early ped); cabang kendaraan = render state + driver/passenger |
| 0x4F5B04 | `RemoveVehiclePedLights(CPhysical*, bool)` | B | bit +0x67 0x20 set = no-op; clear → RemoveLightsAffectingObject (lampu RW Scene) |
| 0x4F4F38 | `RenderRoads()` | C | RwRenderStateSet + DeActivateDirectional/SetAmbientColours walau daftar kosong |
| 0x4F506C | `RenderFadingInEntities()` | C | render state + RenderFadingEntities alpha nyata |
| 0x4F50A8 | `RenderFadingInUnderwaterEntities()` | C | sama |
| 0x4F51AC | `RenderEverythingBarRoads()` | C | render state, geser frame kamera Scene (RwCameraEnd/BeginUpdate), qsort LOD, render semua |
| 0x4F5838 | `RenderFirstPersonVehicle()` | C | null = early-return saja; non-null render state + RenderOneNonRoad kendaraan |
| 0x4F6F2C | `RequestObjectsInDirection(CVector const&, float, int)` | C | RwMatrixRotate POSTCONCAT lewat multFn engine-global; tanpa RwEngine terbuka tidak jujur |

### CTimeCycle (19)
| Alamat | Fungsi | Kelas | Alasan / kebutuhan |
|---|---|---|---|
| 0x50421C | `Shutdown()` | A | kosong |
| 0x504220 | `InitForRestart()` | A | dua static |
| 0x504194 | `StopExtraColour(bool)` | A | flag mempertahankan inter |
| 0x504130 | `StartExtraColour(int, bool)` | A | colour%8, colour/8+21 signed; uji negatif/INT_MIN |
| 0x5041B4 | `AddOne(CBox&, short, int, float, float, float)` | A | tulis box; tanpa bounds check (jaga ≤31); lodMult NaN dikecualikan (R7) |
| 0x503E58 | `FindTimeCycleBox(...)` | A | murni atas m_aBoxes; hasil sebagai indeks |
| 0x503FFC | `SetConstantParametersForPostFX()` | A | vision-FX konstan atas m_CurrentColours; seed 3 bool postfx |
| 0x50423C/0x50425C/0x50427C | `GetAmbient{Red,Green,Blue}()` | A | field × gfLaRiotsLightMult bersama |
| 0x50429C/0x5042AC/0x5042BC | `GetAmbient{Red,Green,Blue}_Obj()` | A | field langsung |
| 0x5042CC/0x5042EC/0x50430C | `GetAmbient{Red,Green,Blue}_BeforeBrightness()` | A | field × gfLaRiotsLightMult bersama |
| 0x502B0C | `CalcColoursForPoint(CVector, CColourSet*)` | B | komputasi murni, fixture F5 besar; tanpa RW |
| 0x5040AC | `FindFarClipForCoors(CVector)` | B | F5 + quirk restore m_bExtraColourOn ternormalisasi 0/1 |
| 0x55D4A0 | `Initialise(bool)` | C | baca DATA/TIMECYC.DAT + data/colorcycle.dat (aset game, sscanf null-line crash bila absen); naik B hanya bila file disalin ke files dir app + root CFileMgr di-seed |

### CLoadMonitor (9)
| Alamat | Fungsi | Kelas | Alasan / kebutuhan |
|---|---|---|---|
| 0x4D7314 | `CLoadMonitor()` C1/C2 | A | init parsial; sentinel membuktikan field tak ditulis; seed CTimer ms |
| 0x4D7380 | `~CLoadMonitor()` D1/D2 | A | single ret |
| 0x4D7384 | `BeginFrame()` | A | nolkan cycles + m_bInFrame=1 |
| 0x4D7780 | `Render()` | A | single ret |
| 0x4D7398 | `StartTimer(ELoadType)` | B | GetCurrentTimeInCycles = jam asli OS, tak deterministik; hanya indeks/toleransi |
| 0x4D73C4 | `EndTimer(ELoadType)` | B | sama; akumulasi wrap bisa dicek toleransi, bukan bitwise |
| 0x4D7400 | `EndFrame()` | B | aritmetika murni + FindPlayerPed bersama (F2/F6) + cyclesPerMs; smoothed NaN quirk |

### CDummy (5) · CCreepingFire (3) · sisanya (5)
| Alamat | Fungsi | Kelas | Alasan / kebutuhan |
|---|---|---|---|
| 0x4CA468 | `CDummy::CDummy()` C1/C2 | A | CEntity()+type5; srand ulang (RandomSeed), vptr dinormalisasi |
| 0x4CA4AC | `CDummy::~CDummy()` D1/D2 | A | tail CEntity dtor; lod/rwobject/references null |
| 0x4CA4B0 | `CDummy::~CDummy()` D0 | B | + free slot pool; fake pool F6 |
| 0x4D58B8 | `CCreepingFire::SetReadyToBurn()` | A | memset grid 0x400 |
| 0x4D58DC | `CCreepingFire::Update()` | A | satu sel dari frame counter; 6→5→4→0 |
| 0x4D4C6C | `CCreepingFire::TryToStartFireAtCoors(...)` | B | subset sel terisi/<6 inaktif/tanpa ground; sukses butuh collision+StartFire |
| 0x4F2AA0 | `CPtrList::CountElements()` | A | walk daftar; siklus = loop (quirk, tidak diuji) |
| 0x4F2AC4 | `CPtrList::IsMemberOfList(void*)` | A | scan pointer; item nullptr cocok node nullptr |
| 0x49E900 | `CAccident::IsFree() const` | A | ped null/dealt/healed/in-water bit8 di ped+0x64 |
| 0x4DAD28 | `CMousePointerStateHelper::GetMouseSetUp()` | A | sret nol; flag diabaikan; pad +0x07 sentinel utuh |
| 0x55C464 | `CTempColModels::Initialise()` | B | konstanta murni tapi AllocateData heap/CMemoryMgr + normalisasi pointer |

## Risiko utama

- **R1 — global bersama vs salinan rev (F2).** Salah seed satu sisi
  adalah sumber fail dominan di harness ini. PC_Scratch/
  gfLaRiotsLightMult/FadeDistMult/RQCaps dan callee tak ter-reversed
  (FindPlayerPed, RwV3dTransformPoints) bersama; statics class yang
  ter-reversed punya salinan rev_. Verifikasi per simbol saat
  integrasi (pair gagal = kemungkinan bersama, bukan bug reversed).
- **R2 — expectMem menutupi beda integer.** Toleransi lane float32
  framework bisa menyembunyikan beda int di buffer campuran
  (pelajaran CClock). Draft memakai perbandingan eksak untuk buffer
  state; expectF32 hanya untuk return float murni.
- **R3 — pointer mentah antar sisi.** Vptr, pointer box hasil
  FindTimeCycleBox, kursor LOD, pointer data col-model, dan entri
  visible-list harus dinormalisasi (offset/indeks/vtable masing-
  masing), kecuali PC_Scratch bersama yang memang harus sama persis.
- **R4 — tanpa bounds check di asli.** AddOne (m_NumBoxes≥32 menulis
  di luar m_aBoxes), AddToLod*List, append visible-list,
  Start/EndTimer type di luar 0..3, model index: adapter wajib
  menjaga rentang; overflow di harness adalah crash adapter, bukan
  bukti. Sebaliknya quirk itu sendiri tidak teruji — catat.
- **R5 — jam asli.** Start/EndTimer dan GetCurrentTimeInCycles tidak
  bisa bitwise (preseden test_core_util mengecualikannya dari
  kredit). Jangan daftarkan sebagai verified dari toleransi.
- **R6 — rand().** CDummy ctor mengambil RandomSeed dari rand();
  tanpa srand ulang sebelum tiap sisi, beda seed = fail palsu.
  CEntity ctor juga membiarkan bdummy +0x2C tak ditulis — sentinel
  draft membuktikannya.
- **R7 — cast float→int UB di rev.** AddOne lodMult NaN/inf dan
  jalur trunc lain: asli fcvtzs (NaN→0, saturasi), rev
  `static_cast<int32>` adalah UB. Draft mengecualikan NaN/inf;
  bila integrator memasukkannya dan gagal, itu temuan reversed
  yang sah, bukan kegagalan adapter.
- **R8 — callee stateful di kelas B.** InsertEntityIntoSortedList
  (link pool alpha), RequestModel (streaming), CreateRwObject
  virtual, GetIsOnScreen (frustum), IsEntityOccluded (occlusion
  zones), CalcPedShadowValues: efek sampingnya harus di-seed dan
  dibandingkan, atau cabangnya dihindari secara eksplisit dan
  dicatat sebagai subset — jangan diam-diam diklaim penuh.
- **R9 — file-local Renderer.** gStreamingFlags/gpEntityList dan
  oldCameraPosn/View di ScanWorld adalah static lokal; akses rev_
  bergantung globalize unik di build. Bila tidak ter-resolve,
  amati lewat efeknya (flags RequestModel, array hasil frustum).
- **R10 — aset & engine.** CTimeCycle::Initialise dan render C
  tidak boleh dipaksakan dengan stub: hasil stub bukan bukti
  perilaku asli (README device-test: untested = tetap reversed,
  alasan dicatat — dokumen ini alasannya).

## Draft adapter

`g07-renderer.cpp`: 8 case kelas A (40 fungsi) — g07_ptrlist_mouse_
accident (4), g07_creeping_fire (2), g07_load_monitor (6),
g07_dummy (4), g07_timecycle_state (7), g07_timecycle_ambient (9),
g07_renderer_lists (7), g07_renderer_should_stream (1). Sintaks
tercek host (`g++ -fsyntax-only` dengan include disesuaikan);
BELUM dijalankan di perangkat, belum di-wire ke cases.inc/CMake.
Kelas B/C tercantum sebagai komentar di akhir draft agar integrator
tidak mendaftarkannya tanpa fixture.
