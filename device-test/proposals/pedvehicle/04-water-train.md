# 04-water-train — draft adapter A/B (PED+VEHICLE)

Kelompok: `CWaterLevel`, `CTrain`, `CTrainDoor`, `CTrainNode`
(subsystem `Vehicle`, status != `verified` di
`ledger/functions-arm64.csv`): **98 fungsi, semua `reversed`**
(CWaterLevel 49, CTrain 42, CTrainDoor 6, CTrainNode 1).
Draft adapter: `04-water-train.cpp` di direktori ini
(10 case, 59 simbol kategori bisa-A/B; integrator menyalin ke
`device-test/native/tests/`). File ini hanya proposal:
tidak ada source/ledger/file bersama yang diubah, tidak ada
perangkat/ADB yang disentuh, tidak ada klaim `verified`.

## Ringkasan kategori

| Kelas | bisa-A/B | parsial | tidak-bisa | total |
|---|---:|---:|---:|---:|
| CWaterLevel | 33 | 15 | 1 | 49 |
| CTrain | 20 | 21 | 1 | 42 |
| CTrainDoor | 6 | 0 | 0 | 6 |
| CTrainNode | 0 | 1 | 0 | 1 |
| **Total** | **59** | **37** | **2** | **98** |

Definisi: **bisa-A/B** = adapter langsung dengan state
sintetis ter-seed, cabang bermakna teruji, hasil/side-effect
teramati dibandingkan. **parsial** = hanya sebagian cabang
(gerbang/kosong/cap/no-op), atau destruktif/efek samping
sistem bersama sehingga bukti tidak penuh. **tidak-bisa** =
butuh state hidup/file/GL yang tidak bisa direproduksi
terisolasi, atau menghancurkan fixture itu sendiri.

Catatan tumpang tindih (TERAMATI di tree saat proposal
dibuat): `device-test/native/tests/test_wave14.cpp` yang
belum ter-commit sudah memanggil generik 41 dari 42 CTrain
(semua kecuali D0) lewat fixture pool kendaraan, dan
headernya eksplisit menunda CWaterLevel 49 + CTrainDoor.
Draft kelompok ini tidak menggantikan wave14: ia menguji
20 CTrain yang bisa dengan input terarah (rantai/track/
stasiun sintetis) dan menambah CWaterLevel + CTrainDoor
yang belum ada adapternya. Integrator memilih salah satu
klaim per simbol; jangan daftarkan simbol yang sama di dua
case yang sama-sama mengklaim `verified` tanpa keputusan
koordinator. Ledger tetap `reversed` sampai run perangkat
lulus (aturan README device-test).

## Kebutuhan state utama

1. **Dua salinan vs bersama (paling penting).** Simbol
   terdefinisi di reversed code di-prefix `rev_`
   (`build_apk.sh`), jadi statik `CWaterLevel::*`,
   `CTrain::*`, `NumTrackNodes/pTrackNodes/StationDist`,
   `CTimer::*`, `CWeather::Wavyness/SunGlare`,
   `CStats::StatTypesInt`, `CTheZones::MapZoneArray`,
   `CModelInfo::ms_modelInfoPtrs` punya salinan original +
   `rev_`: seed keduanya identik, snapshot keduanya.
   Sebaliknya referensi asm-label/extern tanpa definisi di
   reversed code resolve ke salinan **original yang sama**
   untuk kedua sisi: `TempVertexBuffer`,
   `TempBufferRenderIndexList`, `TempBufferVerticesStored`,
   `TempBufferIndicesStored`, `TempColourBufferR/G/B/Index`,
   `WaterColor/WaterColorDebug`, `AlphaMain`,
   `TextureShift*`, `CameraRangeMin/MaxX/Y`,
   `bSplitBigPolys`, `DETAILEDWATERDIST`, `aAlphaFade`,
   `VecForWaterNormalCalculation`, `gpWaterTex/gpSeaBedTex/
   gpWaterWakeTex`, `CGame::currArea`,
   `CWeather::WindClipped/UnderWaterness/WaterFogFXControl`
   (asm-label di WaterLevel.cpp), `CPools::ms_pVehiclePool`
   + `ms_pPedPool` (asm-label di Train.cpp), `FindPlayerPed/
   Coors/Vehicle`, `CWorld::Players/PlayerInFocus` yang
   dibaca jalur original. Untuk yang bersama polanya wajib:
   seed -> panggil original -> snapshot -> seed ulang
   identik -> panggil reversed -> bandingkan snapshot.
   Seed dua sisi untuk global bersama, atau fallback
   `po = pr` bila satu sisi tidak resolve, mengukur fixture
   bukan fungsi.
2. **Tabel air sintetis** (pengganti water.dat untuk query/
   bangun): `m_aVertices[1021]`, `m_aQuads[301]`,
   `m_aTriangles[6]`, hitungan, `m_QuadsAndTrianglesInEach
   Block[12][12]` (tag 2 bit atas: 0 kosong/1 quad/2
   triangle/3 list), `m_QuadsAndTrianglesList[700]`.
   Draft membangunnya lewat Add* dan/atau seed langsung.
   Kapasitas tidak dijaga original (vertex 1021, quad 301,
   triangle 6): adapter tidak boleh melewatinya.
3. **Gelombang beku**: `CTimer::m_snTimeInMilliseconds` +
   `CWeather::Wavyness/SunGlare` + `m_nWaterTimeOffset`
   kedua sisi identik; tabel sin `CMaths::ms_SinTable`
   masing-masing sisi apa adanya (perbedaan ~1 ULP ditangani
   `expectF32`/`expectMem` framework).
4. **Buffer render bersama di bawah ambang flush**:
   counter di-seed 0, input kecil (counter jauh dari
   0x7FC vertex / 0xFF9-0xFFC index) supaya
   `FlushTempBuffer` (LittleTest + RwIm3DTransform GL
   original) tidak terpicu; yang dibandingkan isi
   vertex/index/colour + counter. Normal vertex tidak
   pernah ditulis TU ini, jadi pola seed harus sama.
   `WaterColor/WaterColorDebug/AlphaMain/TextureShift*`
   di-seed; layer hanya 0/1 (flat) dan 0/1/2 (high-detail
   triangle) — layer lain membaca scale/shift
   uninitialised di original (UB, bukan perilaku).
5. **TheCamera kedua sisi**: pos (`m_pMat` +0x18 null ->
   pos +0x8), `m_sphereMapRadius` +0x96C untuk jalur
   `IsSphereVisible` tanpa frustum, `DistanceToWater`
   +0xE8. BELUM TERBUKTI ejaan simbol original:
   WaterLevel.cpp memakai `_ZN7CCamera9TheCameraE`,
   Camera.cpp mendefinisikan `::TheCamera`
   (`_Z9TheCamera`); draft mencoba keduanya dan menggagalkan
   case bila tidak ketemu/berimpit, bukan fallback diam-diam.
6. **Track kereta sintetis** (pengganti tracks*.dat):
   `pTrackNodes[4]/NumTrackNodes[4]` kedua sisi menunjuk
   array `CTrainNode` 0xA milik adapter (koor x8,
   `LengthFromStart` = panjang*3, lighting preset cached
   supaya tidak menyentuh CWorld), `StationDist[6]`,
   `aStationCoors[6]`. `TotalLengthOfTrack[4]` file-local
   tidak bisa di-seed langsung: di-seed tak langsung lewat
   `ReadAndInterpretTrackFile` dengan `*nodes` preset
   (setup saja). File asli hanya disebut sebagai kebutuhan:
   `data\paths\tracks.dat`, `tracks3.dat`, `tracks2.dat`,
   `tracks4.dat` dari cache `/sdcard/GTASA` disalin ke
   files dir app (read-only, aturan README) + basis path
   `CFileMgr` — tidak diakses proposal ini.
7. **water.dat hanya kebutuhan, bukan akses**:
   `WaterLevelInitialise`/`ChangeWaterConfiguration` beda
   konfigurasi membaca `DATA\water.dat`/`DATA\water1.dat`
   lewat `CFileMgr` original bersama lalu memuat texture
   `waterclear256/seabd32/waterwake` dari TXD `particle`.
   Untuk membuka kategori tidak-bisa itu perlu salinan
   subset cache `/sdcard/GTASA` ke external files dir app,
   inisialisasi path `CFileMgr`, dan TXD/texture yang bisa
   dibaca `RwTextureRead` — di luar adapter terisolasi.
8. **Buffer CTrain 0x8B8 + rantai**: field di offset
   Train.h (flags 0x770, TrainType 0x778, link 0x790/0x798,
   Door[6] 0x7A0, pos 0x8 dengan m_pMat null); return
   pointer dibandingkan sebagai indeks rantai. Pool
   kendaraan original bersama untuk scan
   (ReleaseMissionTrains/FindNearestTrain): pool palsu
   stride 0xC68 pola wave14, seed ulang antar sisi,
   `Players/PlayerInFocus` original dikosongkan lalu
   dipulihkan.
9. **Rand**: fungsi draft bisa tidak memakai rand;
   parsial yang memakai (ctor, passenger, generation,
   RenderWater, CreateBeachToy) wajib `srand` sama sebelum
   tiap sisi, dan itu pun tidak membuat efek samping
   bersama (pool/task/streaming) jadi terisolasi.

## Peta draft .cpp

| Case | Simbol | Isi |
|---|---:|---|
| train_door | 6 | semua CTrainDoor, edge tie/NaN/ratio |
| water_build | 7 | AddVertex/Quad/Triangle, AddToList, Fill, Mark, BlockHit |
| water_waves | 4 | AddWave x2, CalculateWavesOnly, CalculateWavesFor |
| water_query | 5 | TestQuad/Triangle, GetWaterLevel(NoWaves), TestLine |
| water_render_buffer | 5 | SeaBed x2, Flat OneLayer x2, WakeSegment |
| water_render_dispatch | 8 | RenderWaterTriangle/Rectangle, Split x4, Flat x2 |
| water_render_detail | 4 | HighDetail Triangle/Rectangle + OneLayer x2 |
| train_chain | 8 | FindNum, GetDooor x2, DisableRandom, ReleaseOne, SetSpeed/Cruise, FindCaboose |
| train_station | 5 | FindEngine/Carriage, FindNextStation, IsNextStationAllowed, FindMaximumSpeed (tipe!=0) |
| train_track | 7 | FindClosest, FindCoors, FindPosition, SetNewPosition, Shutdown, ReleaseMissionTrains, FindNearestTrain |

Catatan draft yang harus dicek integrator sebelum run:
ukuran snapshot `MapZoneArray` (draft 0x400 byte pertama,
offset `CZone::Level` cek Zones.h), ejaan simbol TheCamera
di original, `FindMaximumSpeedToStopAtStations` tipe 0
butuh setup TotalLengthOfTrack dari train_track (urutan
case tidak dijamin fork-per-case; integrator sebaiknya
memindahkan setup itu ke case yang sama), dan
`gWaterFogIndex` file-local yang maju seiring di kedua sisi
selama urutan panggilan dispatch/detail sama persis.

## Klasifikasi per fungsi (urutan ledger)


### CTrainDoor

| Alamat | Fungsi | Kategori | Case/state | Alasan |
|---|---|---|---|---|
| 0x691818 | `CTrainDoor::IsClosed() const` | bisa-A/B | train_door | murni self 0x18, tanpa global; edge tie/NaN limit, ratio negatif/0/1/>1/NaN, ambang IsInUse 0.002f |
| 0x69183C | `CTrainDoor::RetTranslationWhenClosed() const` | bisa-A/B | train_door | murni self 0x18, tanpa global; edge tie/NaN limit, ratio negatif/0/1/>1/NaN, ambang IsInUse 0.002f |
| 0x691854 | `CTrainDoor::IsFullyOpen() const` | bisa-A/B | train_door | murni self 0x18, tanpa global; edge tie/NaN limit, ratio negatif/0/1/>1/NaN, ambang IsInUse 0.002f |
| 0x691890 | `CTrainDoor::RetTranslationWhenOpen() const` | bisa-A/B | train_door | murni self 0x18, tanpa global; edge tie/NaN limit, ratio negatif/0/1/>1/NaN, ambang IsInUse 0.002f |
| 0x6918A8 | `CTrainDoor::IsInUse()` | bisa-A/B | train_door | murni self 0x18, tanpa global; edge tie/NaN limit, ratio negatif/0/1/>1/NaN, ambang IsInUse 0.002f |
| 0x6918D0 | `CTrainDoor::Open(float)` | bisa-A/B | train_door | murni self 0x18, tanpa global; edge tie/NaN limit, ratio negatif/0/1/>1/NaN, ambang IsInUse 0.002f |

### CTrainNode

| Alamat | Fungsi | Kategori | Case/state | Alasan |
|---|---|---|---|---|
| 0x69FD30 | `CTrainNode::GetLightingFromCollision()` | parsial | — | cache-hit (bLightingHasBeenCalculated=1) dan miss dunia-kosong (return 0x48, tidak di-cache) bisa; cabang hit butuh CWorld sector/colmodel terisi kedua sisi |

### CTrain

| Alamat | Fungsi | Kategori | Case/state | Alasan |
|---|---|---|---|---|
| 0x69FDF8 | `CTrain::CTrain(int, unsigned char)` | parsial | — | fixture kendaraan wave14 (modelInfo/handling/clump palsu, rand di-seed ulang, CTimer) bisa jalan, tapi AudioInitialise original bersama + ChooseVehicleColour membuat bukti parsial |
| 0x69FDF8 | `CTrain::CTrain(int, unsigned char)` | parsial | — | alias alamat sama dengan C1; sama seperti C1, resolve simbol terpisah |
| 0x6A0060 | `CTrain::~CTrain()` | parsial | — | AudioTerminate original bersama di audio-entity buffer; banding self ternormalisasi vtable |
| 0x6A0060 | `CTrain::~CTrain()` | parsial | — | alias alamat sama dengan D1; sama seperti D1 |
| 0x6A0098 | `CTrain::~CTrain()` | tidak-bisa | — | deleting dtor = D1 + operator delete(this): membebaskan slot pool fixture yang sedang dibandingkan (eksklusi wave14 yang sama) |
| 0x6A00D8 | `CTrain::SetModelIndex(unsigned int)` | parsial | — | CVehicle::SetModelIndex kedua sisi + FillFrameArray clump palsu; streaming/modelInfo asli untuk jalur penuh |
| 0x6A0114 | `CTrain::IsInTunnel()` | parsial | — | dunia kosong -> false bisa; hit butuh CWorld sector/colmodel kedua sisi |
| 0x6A017C | `CTrain::PreRender()` | parsial | — | CVehicle::PreRender + DoVehicleLights (engine/caboose, m_pMat palsu); efek lampu/render tidak teramati penuh |
| 0x6A01E0 | `CTrain::Render()` | parsial | — | tail-call CVehicle::Render; clump kosong/gerbang saja, render asli GL/RW |
| 0x6A01E4 | `CTrain::ReadAndInterpretTrackFile(char*, CTrainNode**, int*, float*, int)` | parsial | — | *nodes preset -> hitung ulang LengthFromStart/total bisa penuh; cabang file butuh tracks*.dat dari cache /sdcard/GTASA + CFileMgr::LoadFile original bersama + gString bersama |
| 0x6A0598 | `CTrain::InitTrains()` | parsial | — | pTrackNodes[4] preset kedua sisi -> StationDist dari track0 bisa; cabang file sama seperti ReadAndInterpretTrackFile; TotalLengthOfTrack file-local hanya teramati tak langsung |
| 0x6A08FC | `CTrain::FindClosestTrackNode(CVector, int*)` | bisa-A/B | train_track | track sintetis pTrackNodes/NumTrackNodes dua salinan |
| 0x6A09B4 | `CTrain::Shutdown()` | bisa-A/B | train_track | delete[] alokasi adapter per sisi + null; idempoten |
| 0x6A0A20 | `CTrain::ProcessControl()` | parsial | — | cabang derailed/berhenti/AI dengan track+pad+audio+rand ter-seed mungkin; 5456 byte penuh butuh player/ped/stasiun/collision/audio hidup |
| 0x6A1F70 | `CTrain::FindNumCarriagesPulled()` | bisa-A/B | train_chain | rantai buffer pLinkedToBackward |
| 0x6A1F88 | `CTrain::FindMaximumSpeedToStopAtStations(float*)` | bisa-A/B | train_station/track | StationDist dua salinan; TotalLengthOfTrack file-local di-seed via ReadAndInterpretTrackFile *nodes preset (setup, bukan klaim); TrainType!=0 di train_station, tipe 0 sesudah setup track |
| 0x6A208C | `CTrain::RemoveRandomPassenger()` | parsial | — | cabang awal (player sibuk/0 penumpang) bisa; utama PopulationAddPedInCar original bersama + task allocator + ped asli |
| 0x6A2250 | `CTrain::AddNearbyPedAsRandomPassenger()` | parsial | — | cabang awal bisa; utama scan pool ped original bersama + task sequence/enter-car + intelligence ped |
| 0x6A2A28 | `CTrain::GetDooorAngleOpenRatio(unsigned int) const` | bisa-A/B | train_chain | mapping komponen 8-11/default 0; Door[6] di 0x7A0 |
| 0x6A2A90 | `CTrain::GetDooorAngleOpenRatio(eDoors) const` | bisa-A/B | train_chain | tanpa bounds-check: hanya eDoors 0..5; openAngle 0/NaN |
| 0x6A2AA0 | `CTrain::OpenDoor(CPed*, int, eDoors, float, bool)` | parsial | — | frame RwFrame palsu + ped null (lewati sound event) + model 570 geser vs rotasi bisa; RwFrameForAllObjects original bersama, sound event ped asli tidak |
| 0x6A2D88 | `CTrain::FindCoorsFromPositionOnTrack(float, int, CVector*)` | bisa-A/B | train_track | track sintetis; tanpa segmen cocok *out tak disentuh |
| 0x6A2F94 | `CTrain::DisableRandomTrains(bool)` | bisa-A/B | train_chain | statik dua salinan |
| 0x6A2FA8 | `CTrain::CreateMissionTrain(CVector, bool, unsigned int, CTrain**, CTrain**, int, int, bool)` | parsial | — | pool kendaraan + ctor + ProcessControl + CWorld Add/Remove + PopulationAddPedInCar; destruktif, banding rantai ternormalisasi saja |
| 0x6A3400 | `CTrain::FindPositionOnTrackFromCoors()` | bisa-A/B | train_track | track sintetis lighting cached + modelInfo/colmodel palsu untuk panjang model |
| 0x6A3860 | `CTrain::RemoveMissionTrains()` | parsial | — | scan pool original bersama + delete kereta (destruktif, seed ulang pool); player vehicle dari Players original |
| 0x6A391C | `CTrain::RemoveOneMissionTrain(CTrain*)` | parsial | — | rantai + CWorld::Remove + delete; fixture slot pool, destruktif |
| 0x6A3960 | `CTrain::RemoveAllTrains()` | parsial | — | scan pool original bersama + delete, kecuali rantai player; destruktif seed ulang |
| 0x6A3A3C | `CTrain::ReleaseMissionTrains()` | bisa-A/B | train_track | scan pool kendaraan original bersama: seed pool palsu-snapshot-seed ulang; Players original kosong |
| 0x6A3AF4 | `CTrain::ReleaseOneMissionTrain(CTrain*)` | bisa-A/B | train_chain | rantai buffer, flag bMissionTrain dibersihkan ke belakang |
| 0x6A3B14 | `CTrain::SetTrainSpeed(CTrain*, float)` | bisa-A/B | train_chain | LinearSpeed=speed/50, tanda arah |
| 0x6A3B38 | `CTrain::SetTrainCruiseSpeed(CTrain*, float)` | bisa-A/B | train_chain | AutoPilot.CruiseSpeed trunc uint8 |
| 0x6A3B44 | `CTrain::FindCaboose(CTrain*)` | bisa-A/B | train_chain | rantai buffer; null tidak sah (deref) |
| 0x6A3B58 | `CTrain::FindEngine(CTrain*)` | bisa-A/B | train_station | rantai buffer; null tidak sah |
| 0x6A3B6C | `CTrain::FindCarriage(CTrain*, unsigned char)` | bisa-A/B | train_station | rantai + null + carriage 255 (counter uint8 wrap tidak praktis diuji penuh) |
| 0x6A3B94 | `CTrain::DoTrainGenerationAndRemoval()` | parsial | — | gerbang interval/GenTrain state bisa; utama streaming info/request, player coors, rand, CreateMissionTrain |
| 0x6A4588 | `CTrain::FindNearestTrain(CVector, bool)` | bisa-A/B | train_track | pool original bersama seed ulang; return indeks slot; mustBeMain sesudah jarak |
| 0x6A466C | `CTrain::SetNewTrainPosition(CTrain*, CVector)` | bisa-A/B | train_track | pos + FindPositionOnTrackFromCoors track sintetis |
| 0x6A4698 | `CTrain::Teleport(CVector, unsigned char)` | parsial | — | self teramati (pos/speed nol), tapi CWorld::Remove/Add sector kedua sisi adalah efek samping dunia |
| 0x6A4764 | `CTrain::IsNextStationAllowed(CTrain*)` | bisa-A/B | train_station | StationDist/aStationCoors dua salinan, stat 181 StatTypesInt[61], zona kosong MapZoneArray[0].Level |
| 0x6A48A0 | `CTrain::FindNextStationPositionInDirection(bool, float, float*, int*)` | bisa-A/B | train_station | StationDist dua salinan; lewati stasiun <100, wrap 0/5 |
| 0x6A4990 | `CTrain::SkipToNextAllowedStation(CTrain*)` | parsial | — | pos/speed engine teramati; StreamingLoadScene/LoadAllRequestedModels + GameLogicPassTime original bersama mengubah clock/streaming |

### CWaterLevel

| Alamat | Fungsi | Kategori | Case/state | Alasan |
|---|---|---|---|---|
| 0x6B8688 | `CWaterLevel::WaterLevelInitialise()` | tidak-bisa | — | baca DATA\water.dat/water1.dat lewat CFileMgr original bersama + TXD particle + RwTextureRead; butuh salinan cache /sdcard/GTASA ke files dir app + basis path CFileMgr + texture, bukan state sintetis terisolasi |
| 0x6B8C98 | `CWaterLevel::AddWaterLevelQuad(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar, int, int, CRenPar, unsigned int)` | bisa-A/B | water_build | tabel statik dua salinan di-seed kosong; degenerat/flag 0-3/urutan vertex |
| 0x6B8F7C | `CWaterLevel::AddWaterLevelTriangle(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar, unsigned int)` | bisa-A/B | water_build | idem; pasangan Y-sama di tiap posisi |
| 0x6B9100 | `CWaterLevel::FillQuadsAndTrianglesList()` | bisa-A/B | water_build | dari tabel sintetis hasil bangun; banding blocks+list+elems |
| 0x6B9664 | `CWaterLevel::AddToQuadsAndTrianglesList(int, int, int, unsigned int)` | bisa-A/B | water_build | tag 0->1/2->list->append langsung di statik |
| 0x6B9714 | `CWaterLevel::MarkQuadsAndPolysToBeRendered(int, int, bool)` | bisa-A/B | water_build | blok tag1/2/3, flag invisible, z>950 vs isInInterior |
| 0x6B9894 | `CWaterLevel::Shutdown()` | parsial | — | hanya cabang gp*Tex null (no-op); pointer palsu -> RwTextureDestroy GL/texture asli tidak aman |
| 0x6B98F4 | `CWaterLevel::AddWaterLevelVertex(int, int, CRenPar)` | bisa-A/B | water_build | duplikat (x,y,z), clamp/flatten luar +-2999; jangan lewati kapasitas 1021 (tanpa bounds-check) |
| 0x6B9A34 | `CWaterLevel::AddWaveToResult(float, float, float*, float, float, CVector*)` | bisa-A/B | water_waves | CTimer/CWeather::Wavyness/m_nWaterTimeOffset dua salinan dibekukan; normal null/non-null |
| 0x6BA668 | `CWaterLevel::CalculateWavesOnlyForCoordinate(int, int, float, float, float*)` | bisa-A/B | water_waves | idem gelombang |
| 0x6BA830 | `CWaterLevel::AddWaveToResult(int, int, float*, float, float)` | bisa-A/B | water_waves | tail-jump ke CalculateWavesOnlyForCoordinate, state sama |
| 0x6BA834 | `CWaterLevel::GetWaterLevel(float, float, float, float*, bool, CVector*)` | bisa-A/B | water_query | tabel quad/triangle sintetis + gelombang beku; touchingWater true/false |
| 0x6BA8DC | `CWaterLevel::GetWaterLevelNoWaves(float, float, float, float*, float*, float*)` | bisa-A/B | water_query | blok tag1/2/3/kosong + luar dunia (level 0,big 1,small 0) |
| 0x6BAAFC | `CWaterLevel::TestQuadToGetWaterLevel(CWaterQuad*, float, float, float, float*, float*, float*)` | bisa-A/B | water_query | pointer ke quad tabel sisi masing-masing; quirk pfBigWaves null return dini |
| 0x6BAD40 | `CWaterLevel::TestTriangleToGetWaterLevel(CWaterTriangle*, float, float, float, float*, float*, float*)` | bisa-A/B | water_query | kedua orientasi apex; z>+20 / z<-6 limited-depth |
| 0x6BB044 | `CWaterLevel::TestLineAgainstWater(CVector, CVector, CVector*)` | bisa-A/B | water_query | *pOut selalu ditulis; triangle diabaikan; luar dunia z=0 |
| 0x6BB3A8 | `CWaterLevel::PreRenderWater()` | parsial | — | gerbang CanSeeWaterFromCurrArea (currArea bersama) + lerp flow bisa; jalur penuh butuh ScanThroughBlocks/RwCamera/emu_SetWaterTime |
| 0x6BB4CC | `CWaterLevel::ScanThroughBlocks()` | parsial | — | butuh TheCamera+0x930 RwCamera palsu + RwV3dTransformPoints/CWorldScan original bersama; hanya frustum degenerat/kecil yang masuk akal |
| 0x6BB94C | `CWaterLevel::HandleBeachToysStuff()` | parsial | — | badan mobile tinggal FindPlayerPed(-1) original bersama, hasil dibuang: hanya bukti no-crash, bukan perilaku |
| 0x6BB994 | `CWaterLevel::RenderSeaBedSegment(int, int, float, float, float, float)` | bisa-A/B | water_render_buffer | tulis TempVertexBuffer/index bersama; seed-snapshot-seed ulang |
| 0x6BBABC | `CWaterLevel::RenderDetailedSeaBedSegment(int, int, float, float, float, float)` | bisa-A/B | water_render_buffer | subdivisi kecil ke RenderSeaBedSegment, buffer sama |
| 0x6BBCA4 | `CWaterLevel::RenderWater()` | parsial | — | gerbang currArea bisa; badan penuh DefinedState/RwRenderStateSet/emu_SetWater/*gpSeaBedTex/TimeCycle/rand/Flush GL + RenderBoatWakes |
| 0x6BC678 | `CWaterLevel::RenderAndEmptyRenderBuffer()` | parsial | — | counter 0 -> zeroing saja; counter>0 -> LittleTest+RwIm3DTransform GL original bersama tanpa konteks |
| 0x6BC6F0 | `CWaterLevel::RenderWaterTriangle(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar)` | bisa-A/B | water_render_dispatch | CameraRange bersama lebar/sempit: high-detail vs split vs flat; TheCamera dua sisi |
| 0x6BC8C0 | `CWaterLevel::RenderWaterRectangle(int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar)` | bisa-A/B | water_render_dispatch | idem + ekor SetUpWaterFog (Players original dikosongkan, ms_WaterFog dibandingkan) |
| 0x6BCA80 | `CWaterLevel::RenderBoatWakes()` | parsial | — | daftar boat kosong (pool original kosong) mungkin; RwRenderStateSet(1,*gpWaterWakeTex) + FillBoatList original bersama + boat asli untuk jalur penuh |
| 0x6BCE60 | `CWaterLevel::BlockHit(int, int)` | bisa-A/B | water_build | dalam dunia -> Mark; luar -> daftar outside (cap 70); currArea original bersama di-seed sekali |
| 0x6BCF08 | `CWaterLevel::CalculateWavesForCoordinate(int, int, float, float, float*, float*, float*, CVector*)` | bisa-A/B | water_waves | gelombang + pfA/pfB (SunGlare dua salinan) + normal |
| 0x6BD248 | `CWaterLevel::RenderHighDetailWaterTriangle(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar)` | bisa-A/B | water_render_detail | IsSphereVisible jalur m_sphereMapRadius di-seed kedua TheCamera; visible/invisible |
| 0x6BD3D4 | `CWaterLevel::SplitWaterTriangleAlongXLine(int, int, int, CRenPar, int, int, CRenPar, int, int, CRenPar)` | bisa-A/B | water_render_dispatch | rekursi ke dispatch, hasil akhir di buffer bersama |
| 0x6BD704 | `CWaterLevel::RenderHighDetailWaterTriangle_OneLayer(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar, int, int, int, int)` | bisa-A/B | water_render_detail | layer 0/1/2, n kecil/0/negatif; DetailedFade dari pos kamera; flush awal counter 0 |
| 0x6BDDC8 | `CWaterLevel::RenderFlatWaterTriangle(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar)` | bisa-A/B | water_render_dispatch | lebar <169 flat, >=169 split bila bSplitBigPolys bersama=1 |
| 0x6BDE80 | `CWaterLevel::RenderFlatWaterTriangle_OneLayer(int, int, CRenPar, int, int, CRenPar, int, int, CRenPar, int)` | bisa-A/B | water_render_buffer | layer 0/1 saja (layer lain UB uninitialised di original) |
| 0x6BE140 | `CWaterLevel::RenderHighDetailWaterRectangle(int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar)` | bisa-A/B | water_render_detail | visible/invisible + SetUpWaterFog; terlalu besar -> split |
| 0x6BE330 | `CWaterLevel::SplitWaterRectangleAlongXLine(int, int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar)` | bisa-A/B | water_render_dispatch | rekursi dispatch, buffer bersama |
| 0x6BE498 | `CWaterLevel::SplitWaterRectangleAlongYLine(int, int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar)` | bisa-A/B | water_render_dispatch | rekursi dispatch, buffer bersama |
| 0x6BE600 | `CWaterLevel::SetUpWaterFog(int, int, int, int)` | parsial | — | slot ms_WaterFog bisa dibandingkan, tapi gWaterFogIndex/gbPlayerIsInsideWaterFog file-local tidak bisa di-seed/dibaca langsung; cap 70 butuh urutan 71 panggilan |
| 0x6BE780 | `CWaterLevel::RenderHighDetailWaterRectangle_OneLayer(int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar, int, int, int, int, int)` | bisa-A/B | water_render_detail | layer 0/1, nx/ny kecil/0; warna TempColourBuffer bersama |
| 0x6BEE3C | `CWaterLevel::RenderFlatWaterRectangle(int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar)` | bisa-A/B | water_render_dispatch | halving >=169 X lalu Y, dua layer |
| 0x6BF1AC | `CWaterLevel::RenderFlatWaterRectangle_OneLayer(int, int, int, int, CRenPar, CRenPar, CRenPar, CRenPar, int)` | bisa-A/B | water_render_buffer | layer 0/1, buffer bersama |
| 0x6BF474 | `CWaterLevel::SplitWaterTriangleAlongYLine(int, int, int, CRenPar, int, int, CRenPar, int, int, CRenPar)` | bisa-A/B | water_render_dispatch | 4 kasus orientasi; catatan source: sudut interpolasi BELUM TERBUKTI, A/B justru mengujinya |
| 0x6BFAC8 | `CWaterLevel::RenderTransparentWater()` | parsial | — | tail-call CanSeeWaterFromCurrArea original bersama, hasil dibuang: hanya no-crash |
| 0x6BFACC | `CWaterLevel::RenderWakeSegment(CVector2D&, CVector2D&, CVector2D&, CVector2D&, float&, float&, float&, float&, float&)` | bisa-A/B | water_render_buffer | aAlphaFade/WindClipped original bersama, CTimer dua salinan; argumen by-ref tak berubah |
| 0x6BFF48 | `CWaterLevel::ChangeWaterConfiguration(int)` | parsial | — | konfigurasi sama -> no-op bisa; beda -> WaterLevelInitialise (file+texture) |
| 0x6BFF84 | `CWaterLevel::GetGroundLevel(CVector const&, float*, ColData*, float)` | parsial | — | dunia kosong -> false bisa; hit butuh sector/colmodel CWorld original bersama terisi |
| 0x6C0028 | `CWaterLevel::GetGroundLevel_WS(CVector const&, float*, ColData*, float)` | parsial | — | luar sector + dunia kosong bisa; hit sama seperti GetGroundLevel |
| 0x6C0178 | `CWaterLevel::GetWaterDepth(CVector const&, float*, float*, float*)` | parsial | — | level dari tabel sintetis + ground miss (-100) bisa; ground hit butuh CWorld terisi |
| 0x6C0268 | `CWaterLevel::RenderWaterFog()` | parsial | — | gerbang m_bWaterFog/script/density=0 bisa; jalur penuh fader file-local + DrawQuad/RwIm3D GL + RsGlobal |
| 0x6C0640 | `CWaterLevel::CreateBeachToy(CVector const&, eBeachToy)` | parsial | — | cap nNoTempObjects>149 -> null bisa; pembuatan asli memakai pool CObject/CWorld original bersama (destruktif, pointer-normalisasi, cleanup) |

## Membuka parsial/tidak-bisa (kebutuhan, bukan janji)

- **File data**: salinan `water.dat`/`water1.dat` +
  `tracks*.dat` dari cache `/sdcard/GTASA` ke files dir app
  (jangan ubah cache), basis path `CFileMgr` terinisialisasi,
  TXD `particle` termuat. Membuka WaterLevelInitialise,
  ChangeWaterConfiguration beda, ReadAndInterpretTrackFile
  cabang file, InitTrains cabang file. Tetap perlu
  snapshot tabel/track hasil parse kedua sisi dan cleanup
  alokasi `new[]` per sisi.
- **Dunia collision terisi**: sector list + colmodel yang
  sama di CWorld kedua sisi (atau sadari jalur asm-label
  membaca CWorld original bersama). Membuka hit-branch
  GetGroundLevel(_WS)/GetWaterDepth/IsInTunnel/
  GetLightingFromCollision.
- **GL/RW hidup**: konteks + RwEngineInstance pola
  test_wave5/test_rw2 (curCamera null membuat
  RwRenderStateSet error-return), texture palsu/asli untuk
  `*gp*Tex`. Membuka sebagian RenderWater/RenderBoatWakes/
  RenderWaterFog/Flush, tapi hasil piksel tetap bukan
  bukti A/B buffer.
- **Pool/task/population/streaming**: fixture pool kendaraan
  + ped wave13/wave14, allocator task, streaming info.
  Membuka ctor/dtor/SetModelIndex/OpenDoor/passenger/
  CreateMissionTrain/Remove*/DoTrainGenerationAndRemoval/
  ProcessControl secara parsial; yang destruktif wajib
  seed ulang fixture antar sisi dan banding ternormalisasi.
- **D0 CTrain dan WaterLevelInitialise** tetap tidak-bisa
  dalam bentuk adapter terisolasi saat ini: D0 membebaskan
  fixture-nya sendiri, Initialise mengikat file+texture.

