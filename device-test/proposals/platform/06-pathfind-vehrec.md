# Proposal adapter A/B — PLATFORM/INPUT 6/10: CPathFind + CVehicleRecording

Status: **DRAFT proposal** (belum diintegrasikan, belum di-build APK,
belum dijalankan di perangkat, tidak mengklaim verified).
Draft kode: `06-pathfind-vehrec.cpp` di sebelah file ini
(syntax-check host `g++ -fsyntax-only` lolos; bukan bukti perilaku).

Cakupan persis dari `ledger/functions-arm64.csv`:
`subsystem='Platform/Input'`, `status!='verified'`,
kelas `CPathFind`/`CVehicleRecording` = **61 fungsi, semua `reversed`**
(32 CPathFind + 29 CVehicleRecording). Source:
`source/game/Core/PathFind.{h,cpp}` (instance 0x4CA8, node 0x28,
link 0xE), `source/game/Control/Record.{h,cpp}` (all-static,
16 slot playback, 475 entry streaming, frame 0x20).
Pola adapter mengikuti `test_platform_world.cpp` (gpair/gseed kedua
sisi, instance ABI-mirror), `test_rw2.cpp` (RwStream memori per sisi),
srand-sync `test_events.cpp`/`test_hud_weapons.cpp`.

Kelas yang sama di subsystem lain **di luar cakupan slice ini** tapi
dipanggil internal oleh fungsi di sini: `These2NodesAreAdjacent`,
`AddDynamicLinkBetween2Nodes_For1Node`, `MakeSureLinkExists`,
`SetOneAdjacentNodeForThisNode` (AI/Population), `Save`/`Load`
(SaveLoad). Mereka tidak diklaim draft ini.

## Hitungan klasifikasi

Definisi: **LANGSUNG** = bisa A/B dengan fixture sintetis di adapter
saja (graf node / statics / fake vehicle / RwStream memori), semua
jalur bermakna terjangkau. **PARSIAL** = bisa A/B tapi hanya subset
jalur, atau butuh seed subsistem eksternal (streaming, camera, world
collision, player/pool, file di disk, RwGlobals) — klaim verified
atas fungsi PARSIAL adalah keputusan integrator, draft memisahkannya
ke kasus `*_partial_draft` tersendiri. **TIDAK-BISA** = tidak ada
jalur bermakna yang bisa dijalankan terisolasi di harness ini.

| Kelas | LANGSUNG | PARSIAL | TIDAK-BISA | Total |
|---|---:|---:|---:|---:|
| CPathFind | 26 | 6 | 0 | 32 |
| CVehicleRecording | 17 | 12 | 0 | 29 |
| **Total** | **43** | **18** | **0** | **61** |

Tidak ada fungsi yang sepenuhnya tidak-bisa, tetapi sub-jalur berikut
**tidak-bisa / sengaja dikecualikan** di harness terisolasi:
`StartPlaybackRecordedCar` jalur belum-loaded (`RequestModel` +
`LoadAllRequestedModels` = baca CD image), quirk OOB slot-16
(Pause/Unpause/Change/SkipForward tanpa match, Start semua slot
sibuk — lihat risiko 4), `RenderLineSegment` numVertices>=2 tanpa
RwEngine/RwGlobals, jalur return-1 `GeneratePedCreationCoors*`
tanpa seed ground collision, dan `LoadPathFindData(int)` tanpa file
`nodes<N>.dat` di disk + chdir.

## Temuan kunci yang menentukan fixture (TERAMATI dari source)

1. **CPathFind harus global-mode.** Beberapa fungsi membaca
   `ThePaths` global, bukan `this`: `Find2NodesForCarCreation`
   (via `These2NodesAreAdjacent`), `ThisNodeWillLeadIntoADeadEnd`
   (daftar adj dari ThePaths, node dari this),
   `FindNearestExteriorNodeToInteriorNode` (seluruhnya ThePaths),
   `CompleteNewInterior` (via `SetOneAdjacentNodeForThisNode`
   menulis ThePaths). Instance lokal 0x4CA8 seperti kasus
   `car_ctrl` lama akan crash/beda di sini. Fixture draft memakai
   `this = ThePaths` original / `rev_ThePaths` untuk rev
   (`ThePaths`/`EmptyNodeAddress` didefinisikan di PathFind.cpp,
   jadi ada dua salinan; fork-per-case membuat keduanya pristine,
   tiap sub-kasus memset + bangun ulang graf). `EmptyNodeAddress`
   di-seed `0xFFFFFFFF` kedua sisi (BSS original belum tentu
   terisi; Init tidak menyentuhnya — BELUM TERBUKTI siapa yang
   mengisi).
2. **Graf sintetis cukup, data game tidak perlu.** Semua query/
   search hanya membaca array instance (`pNodes/pLinks/
   pAdjacentNodes/Dist/Flags/Links` + count per region).
   Builder draft: region 36 (6 car + 4 ped dekat origin) +
   region 35 (lintas-region), adj dua arah, dead-end, node
   parking (SpecialFunction 2), ekor sentinel adj `+0xC0`
   Region=0xFFFF seperti hasil load asli (wajib untuk
   `AddDynamicLinkBetween2Nodes` yang memindai sentinel),
   `DistanceToTarget=0x7FFE` awal (wajib DoPathSearch).
   Pointer hasil malloc/fixture dibandingkan ternormalisasi:
   isi pointee + null-ness, node dibandingkan dari +0x10
   (lewati pNext/pPrevious daftar hash).
3. **CVehicleRecording all-static + fake vehicle.** 14 statics
   di-gpair (ukuran dari Record.h; StreamingArray 475×0x18).
   Pointer di statics menunjuk buffer sisi sendiri, dibandingkan
   ternormalisasi. Fake vehicle 0xC00 (flag CBike +0x800 ikut),
   `m_pMat` (+0x18) ke matriks 0x50 sisi sendiri, `m_pRwObject`
   null, vptr ke vtable palsu 67 slot dengan slot 24
   `ProcessControlCollisionCheck` = stub penghitung (satu-satunya
   virtual yang dipanggil Record.cpp; slot TERAMATI Vehicle.h).
   Offset vehicle: AutoPilot 0x4C0 (Mission +0x2A,
   RecordingNumber +0xA0), m_nPhysicalFlags 0x64 (bInfiniteMass
   bit2, bRenderScorched bit29), m_vecMoveSpeed 0x68,
   m_nVehicleFlags 0x568 (bIsHandbrakeOn bit5), steer/gas/brake
   0x600/0x608/0x60C, base/type 0x734/0x738, m_info 0x5A.
4. **Quirk slot-16 tidak aman di-A/B.** Pause/Unpause tanpa match
   menulis `bPlaybackPaused[16]`; di original itu persis
   `bUseCarAI[0]` (layout statics berurutan 0x997700→0x997710),
   di rev layout BSS hasil link tidak dijamin sama — tulisan bisa
   mendarat di static lain/padding dan tidak teramati setara.
   Change/SkipForward tanpa match lebih jauh (membaca
   `pPlaybackBuffer[16]` sebagai pointer). Jalur match-nya
   LANGSUNG; karena itu keempatnya PARSIAL, bukan LANGSUNG.
5. **Eksternal yang terbagi dua kubu.** Reversed (ada salinan
   rev_, seed kedua sisi): CStreaming Request/Remove/LoadAll,
   CTimer statics + Suspend/Resume, CCamera::IsSphereVisible +
   `TheCamera` (didefinisikan Camera.cpp), CWorld::
   FindGroundZFor3DCoord, FindPlayerPed/Coors, CPools vehicle
   pool, CCollision::DistToLineSqr, RwStream*/RwV3dTransformPoints
   (verified, ada rev_), CEntity::RegisterReference/UpdateRwFrame,
   CPhysical::RemoveAndAdd, CTrain::FindPositionOnTrackFromCoors.
   Bersama original (hanya extern di source, tidak didefinisikan):
   `gString`, `TempVertexBuffer`, `TempBufferRenderIndexList`.
   `CMemoryMgr::Malloc/Free` = libc malloc/free di kedua sisi
   (TERAMATI MemoryMgr.cpp) — array hasil Load/UnLoad aman
   dibandingkan isinya, pointer dinormalisasi.
6. **File-statics PathFind.cpp** (`ToBeStreamed[64]` indeks
   transpos `[rx*8+ry]` vs region `rx+ry*8` — quirk yang justru
   harus dibuktikan, `ToBeStreamedForScript`, `gPathPosn`,
   `bPathsNeeded`, interior `XCoorGiven` dkk, `ParkingNodeCounter`,
   `DummyResult2`, `aNodesToBeCleared`): nama unik di source
   (grep satu TU), jadi `_ZL...` kemungkinan di-globalize build
   script — **verifikasi dengan nm pada libdtrev hasil build
   sebelum percaya** (peringatan duplikat _ZL di test_rw2).
   Alternatif aman: capai state itu lewat urutan panggilan
   berpasangan (StartNewInterior/AddNode... yang sudah verified,
   panggilan FindParkingNodeInArea berurutan) tanpa menyentuh
   simbolnya langsung.
7. **rand() libc bersama**: `GeneratePedCreationCoors*` memakai
   `std::rand()`; wajib `srand(seed)` sebelum tiap sisi
   (pola srand-sync yang sudah ada), kalau tidak urutan acak
   kedua sisi bergeser.

## Klasifikasi per fungsi

### CPathFind (32)

| Fungsi | Kelas | Alasan / kebutuhan |
|---|---|---|
| LoadPathFindData(int) | PARSIAL | Wrapper file: sprintf `data\paths\nodes%d.dat` ke gString bersama, RwStreamOpen filename, CTimer Suspend/Resume. Butuh file sintetis di disk + chdir ke dir eksternal app; RwStreamOpen filename tanpa RW init BELUM TERBUKTI (memory stream sudah terbukti di rw2). Parsing-nya sendiri tercakup overload RwStream. |
| LoadPathFindData(RwStream*,int) | LANGSUNG | Memory stream per sisi berisi bytes nodes.dat sintetis (header 5×int32, node 0x1C, link 0xE, adj+0x300 sentinel, dist/flags); malloc libc; replay NodeSwitches ikut teramati. Varian numNodes/numLinks/numAdj=0. |
| UnLoadPathFindData | LANGSUNG | Seed array hasil malloc kedua sisi, Free+null; pTNodes sengaja tidak dibebaskan (cek). Jangan UnLoad buffer statis. |
| ComputeRoute | LANGSUNG | Graf sintetis via DoPathSearch; seed EmptyNodeAddress. |
| DoPathSearch | LANGSUNG | Graf sintetis; hash table/list pointer dinormalisasi, DistanceToTarget kembali 0x7FFE, aNodesToBeCleared internal. Varian: ped, fromNode/target eksplisit, group beda, one-way+lanes (butuh pLinks), avoidNode, maxNodes kecil, outNodes null. |
| RemoveBadStartNode | LANGSUNG | Graf sintetis, count<2, dot>=0/<0. |
| CountFloodFillGroups | LANGSUNG | Komponen graf sintetis, Group byte; hati-hati: loop pertama deref pNodes[region] bila count>0 tapi pointer null — seed harus konsisten (count 0 = aman). |
| FindNextNodeWandering | LANGSUNG | Graf sintetis, dir 0..7, switchedOff/dontWander, pFrom kosong. |
| GeneratePedCreationCoors | PARSIAL | srand-sync + graf ped; visibility via TheCamera (seed orig+rev) atau pMatrix (CDraw near/far clip statics + plane kamera); FindGroundZ CWorld kosong → found=false → return 0 teramati penuh (pDist/pCoors tertulis), return 1 butuh seed ground collision CWorld. |
| GeneratePedCreationCoors_Interior | PARSIAL | Sama; node ped z>900, pFrom/pTo sengaja tidak ditulis (cek sentinel). |
| TestCoorsCloseness | LANGSUNG | Via DoPathSearch graf sintetis (DummyResult2 internal). |
| CalcDistToAnyConnectingLinks | LANGSUNG | Node fixture; DistToLineSqr internal kedua sisi. NumberAdjNodes=0 → kInf. |
| FindNodeClosestInRegion | LANGSUNG | Graf sintetis, semua flag avoid/water. Region kosong → result/dist tak berubah. |
| FindNthNodeClosestToCoors | LANGSUNG | AlreadyFound termutasi — bandingkan node sesudahnya; nth 0/1/besar. |
| Find2NodesForCarCreation | LANGSUNG* | *Wajib global-mode (These2NodesAreAdjacent membaca ThePaths). Kandidat semua adjacent → pTo tak tersentuh (cek sentinel). |
| RecordNodesClosestToCoors | LANGSUNG | Graf sintetis, num melebihi node tersedia. |
| RecordNodesInCircle | LANGSUNG | Graf sintetis, radius/flag; count==num berhenti dini. |
| FindNodeClosestToCoorsFavourDirection | LANGSUNG | Graf sintetis, dir nol (quirk dirX=1). |
| FindNodePairClosestToCoors | LANGSUNG | Graf sintetis, minLinkLen/maxDist, angle keluar. |
| FindNodeOrientationForCarPlacement | LANGSUNG | Butuh pAdjacentLinks+pLinks lanes; region kosong/adj 0 → 0. |
| FindNodeOrientationForCarPlacementFacingDestination | LANGSUNG | Stub return 0 (8 byte), alamat apa pun termasuk kosong. |
| ThisNodeWillLeadIntoADeadEnd | LANGSUNG* | *Global-mode (adj dari ThePaths). Dead-end ped fixture, SpecialFunction 1..11 dilewati. |
| SwitchOffNodeAndNeighbours | LANGSUNG | listA/listB pointer dinormalisasi ke indeks node; selalu berikan listB (kandidat kedua + listB null = deref null original). bRestore. |
| FindNodeCoorsForScript(from,to) | LANGSUNG | Graf sintetis, Width 0 / >0, alamat kosong → found=false. (Overload 1-arg quirk ThePaths di luar slice, sudah verified.) |
| TakeWidthIntoAccountForCoors | LANGSUNG | Packed nibble, width min kedua node, alamat kosong → tak berubah. |
| UpdateStreaming | PARSIAL | Seed: CTimer ms/prev kedua sisi, vehicle pool null (atau pool palsu), player kosong (FindPlayerPed null kedua sisi — seed Players), CStreamingInfo model 25511+region (status REQUESTED agar RequestModel early-return / NOT_LOADED agar RemoveModel early-return; jalur list penuh butuh sentinel list streaming). Bandingkan ToBeStreamed transpos + entry streaming. |
| MakeRequestForNodesToBeLoaded | PARSIAL | Sama + field request instance; rect asimetris membuktikan transpos rx*8+ry. |
| LoadSceneForPathNodes | PARSIAL | RequestModel region terlingkar; seed streaming seperti di atas; ToBeStreamed teramati. |
| FindNearestExteriorNodeToInteriorNode | LANGSUNG* | *Global-mode + state interior dari urutan Start/AddNode (verified) kedua sisi; ped eksterior dekat koors. |
| CompleteNewInterior | LANGSUNG* | *Global-mode (SetOneAdjacent menulis ThePaths). Setup urutan interior verified + graf eksterior; hasil malloc region 64+slot dibandingkan isinya; pAddr.Region=0xFFFF quirk; NumNodesGiven=0; external link (butuh sentinel adj eksterior). |
| AddDynamicLinkBetween2Nodes | LANGSUNG | Adj array + sentinel tail; Old/NewAdjNodeIndex region<=63; dist=5. |
| FindParkingNodeInArea | LANGSUNG | Node SpecialFunction 2; ParkingNodeCounter sinkron lewat urutan panggilan berpasangan atau seed _ZL. Area kosong → (0,0,0). |

### CVehicleRecording (29)

| Fungsi | Kelas | Alasan / kebutuhan |
|---|---|---|
| InitAtStartOfGame | LANGSUNG | Seed pola statics; FileNameNumber/RecordingDataSize tidak dibersihkan (cek). |
| Init | LANGSUNG | Seed pola statics, bandingkan 14 statics. |
| ShutDown | PARSIAL | Free buffer malloc + RemoveModel(25755+i) per entry loaded; seed CStreamingInfo agar RemoveModel teramati aman. Entry kosong trivial. |
| StartPlaybackRecordedCar | PARSIAL | Jalur preloaded (pRecordingData != null) LANGSUNG dengan fake vehicle; RegisterReference mengambil node pool referensi tiap sisi (bandingkan ternormalisasi). Jalur belum-loaded = RequestModel+LoadAllRequestedModels (CD) tidak-bisa; semua slot sibuk = OOB slot-16 dikecualikan. useAI true/false. |
| FindIndexWithFileNameNumber | LANGSUNG | Ketemu / tidak ketemu → 0 quirk; NumPlayBackFiles 0. |
| RequestRecordingFile | PARSIAL | RequestModel(25755+index, 12); seed entry streaming REQUESTED (early-return, flags ter-OR) atau sentinel list untuk jalur penuh. |
| SetRecordingToPointClosestToCoors | LANGSUNG | Frame buffer sintetis; PlaybackIndex hasil seek; buffer kosong. |
| StopPlaybackRecordedCar | LANGSUNG | Slot match + NumTimesUsed>=2 (hindari RemoveModel; jalur =1 masuk seed streaming kasus parsial bila mau). Vehicle fields dibersihkan. Tanpa match = no-op aman. |
| StopPlaybackWithIndex | LANGSUNG | Sama; indeks valid saja (OOB dikecualikan). |
| IsPlaybackGoingOnForCar | LANGSUNG | Match/tidak/null vehicle pointer sebagai nilai saja. |
| IsPlaybackPausedForCar | LANGSUNG | Stub selalu false, termasuk nullptr (tanpa deref). |
| SetPlaybackSpeed | LANGSUNG | Match + tanpa match (ada cek slot<16, aman). |
| PausePlaybackRecordedCar | PARSIAL | Match LANGSUNG; tanpa match quirk slot-16 tidak aman (risiko 4). |
| UnpausePlaybackRecordedCar | PARSIAL | Sama. |
| ChangeCarPlaybackToUseAI | PARSIAL | Match: fake vehicle + stub collision-check + seek; tanpa match slot-16 dikecualikan. |
| SkipToEndAndStopPlaybackRecordedCar | LANGSUNG | Frame terakhir RestoreInfoForCar + stub + StopSlot (NumTimesUsed>=2); tanpa match return aman. BufferSize>=0x20. |
| RestoreInfoForCar | LANGSUNG | Fake vehicle+matriks; stop true/false; m_baseVehicleType=9 flag bike +0x800. m_pMat wajib non-null. |
| SaveOrRetrieveDataForThisFrame | PARSIAL | Jalur dead-vehicle/AI-skip/paused/looped/end-of-buffer LANGSUNG dengan seed CTimer (m_snTimeInMilliseconds + m_snPPPPrevious...). Jalur restore+interpolate penuh memanggil CPhysical::RemoveAndAdd (butuh model-info/col-model + CWorld sectors kedua sisi), MarkSurroundingEntitiesForCollisionWithTrain (scan code + repeat sectors), UpdateRwFrame (aman bila m_pRwObject null), train type 6 dihindari. |
| InterpolateInfoForCar | PARSIAL | Semua lane matriks bermakna + speed LANGSUNG; lane pad (3,7,11,15) nextMatrix uninit di original vs 0 di rev — wajib di-mask saat banding. Ratio 0/0.5/1. |
| RestoreInfoForMatrix | LANGSUNG | Matriks pola 0x50 dibandingkan penuh (pad tak tersentuh). |
| SkipForwardInRecording | PARSIAL | Match maju/mundur + useAI restore; tanpa match slot-16 dikecualikan. |
| RenderLineSegment | PARSIAL | numVertices<2 trivial (set 0). >=2 menulis TempBufferRenderIndexList bersama lalu RwIm3DTransform/RenderIndexedPrimitive/End — butuh RwGlobals/device; transform tanpa engine BELUM TERBUKTI aman. Index list teramati hanya bila transform tidak crash. |
| Render | LANGSUNG | Kosong (4 byte). |
| RegisterRecordingFile | LANGSUNG | "carrec12"/"CARREC7"/tanpa pola → 850; NumPlayBackFiles naik; jaga <475. |
| HasRecordingFileBeenLoaded | LANGSUNG | Termasuk quirk tidak-ketemu memeriksa entry 0. |
| RemoveRecordingFile | PARSIAL | Jalur loaded+NumTimesUsed=0: Free+RemoveModel (seed streaming); jalur lain LANGSUNG. |
| Load(RwStream*,int,int) | LANGSUNG | Memory stream per sisi; size >= panjang stream (read tetap 9999999, stream memori membatasi); TimeInRecording 0 di tengah → truncasi; SmoothRecording internal. Buffer hasil malloc dibandingkan isinya. |
| SmoothRecording | LANGSUNG | Frame buffer kedua sisi; <3 frame no-op. |
| RemoveAllRecordingsThatArentUsed | PARSIAL | Seperti RemoveRecordingFile untuk semua entry. |

## Kebutuhan data / file / state (ringkas untuk integrator)

- **Data game: tidak perlu** untuk 43 LANGSUNG. Graf node dan frame
  recording sintetis di adapter; bytes nodes.dat/carrec sintetis
  untuk RwStream memori. Cache `/sdcard/GTASA` tidak disentuh.
- **File di disk** hanya untuk `LoadPathFindData(int)` PARSIAL:
  `data/paths/nodes<N>.dat` relatif cwd proses + chdir ke dir
  eksternal app (tulis file sintetis di sana; jangan ubah cache).
  Alternatif: terima overload RwStream sebagai bukti parsing dan
  catat wrapper int sebagai parsial/tidak diuji.
- **State yang harus di-seed kedua sisi** (orig + rev_):
  ThePaths/EmptyNodeAddress; 14 statics CVehicleRecording;
  CTimer (ms, prev, PPPPrev); CStreamingInfo entry model
  25511+region dan 25755+index (+ ms_pArrayBase, sentinel list
  bila jalur list penuh diinginkan, ms_numModelsRequested/
  ms_numPriorityRequests/ms_memoryUsed untuk dibandingkan);
  TheCamera + CDraw clip (GeneratePed pMatrix); CWorld
  Players/sector/scan-code + model-info (hanya jalur penuh
  GeneratePed/SaveOrRetrieve); CPools::ms_pVehiclePool
  (null atau pool palsu 0xC68/vehicle); pool referensi
  CReferences::pEmptyList (StartPlayback, atau terima node
  hasil scavenge ternormalisasi).
- **Normalisasi pointer wajib**: array instance PathFind,
  pNext/pPrevious node, listA/listB, statics recording,
  pReferences, buffer hasil malloc (Load/CompleteNewInterior).
- **Mask wajib**: lane pad matriks InterpolateInfoForCar;
  vptr + m_pMat fake vehicle.
- **Jangan dipanggil**: quirk OOB slot-16, indeks recording/
  region di luar rentang, listB null pada SwitchOff dengan dua
  kandidat, type PathFind selain 0/1 (UB original, rev sengaja
  menyimpang — catatan source), NumPlayBackFiles>=475.

## Rencana integrasi yang disarankan

1. Salin draft ke `native/tests/test_platform_pathfind_vehrec.cpp`,
   kembangkan TODO per kasus (edge + random seperti kasus platform
   lain; draft baru membuktikan pola fixture + sebagian panggilan).
2. Jalankan kasus LANGSUNG dulu (pathfind_graph, pathfind_load_
   interior, vehrec_state, vehrec_playback), triase crash per
   simbol dengan split sub-kasus pola r5/r8 bila perlu.
3. Kasus PARSIAL terpisah: putuskan klaim per fungsi berdasarkan
   jalur yang benar-benar teramati; yang tidak teramati dicatat
   alasannya (bukan verified).
4. Verifikasi simbol file-static `_ZL...` dengan nm sebelum
   mengandalkan seed ToBeStreamed/ParkingNodeCounter langsung.
