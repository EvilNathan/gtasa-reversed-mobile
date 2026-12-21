# Batch59-next PLATFORM/INPUT — pemetaan sisa 222

Basis: HEAD `6a89b52`, verified 15.566/18.265 (85,22%).
Ledger `subsystem=Platform/Input`: 991 baris, 769 verified,
**222 reversed** (TERAMATI, hitung ulang dari
`ledger/functions-arm64.csv`). Dokumen ini pemetaan saja:
cluster / adapter / fix / urutan, dari ledger +
`device-test/RESULTS.md` + `device-test/proposals/platform/`
(01–10) + header adapter yang mengklaim simbolnya. Tidak ada
klaim verified, tidak ada edit source/adapter, commit, atau
perangkat dari worker ini. Verified hanya dari rerun A/B di
perangkat oleh integrator.

## Temuan kunci

1. **222 ini bukan belum-terklaim.** 219/222 sudah muncul di
   daftar simbol `DT_TEST`/`cases.inc` (TERAMATI, parse
   cases.inc x ledger); hanya 3 tanpa case:
   `__cxx_global_array_dtor` x2 + `.10` (simbol lokal TU,
   tidak addressable per nama — proposal 05 §3.3, tetap
   `reversed`, jangan dikejar). Jadi pekerjaan batch59
   bukan menulis adapter dari nol, tapi **rerun + triase
   veto/fail/crash** atas adapter yang sudah ada.
2. **Grup platform berhenti direrun sejak batch42.**
   RESULTS: platform15 terakhir batch42 303 pass/142 crash/
   6 fail (451 case); batch_platform 30/32 batch39;
   batch2_gameplatform 0/68 crash di setup pada chunk
   batch36 (gerbang GOT, akar A/B/C crash-lapis2 — bukan
   efek hash). Frontier batch43–57 hanya hud/vehicle/ped/
   coremath-world/library; tidak ada grup platform di rerun
   12 grup batch57. Banyak fix source/fixture vehicle/ped/
   hud/library sesudah batch42 belum pernah diuji terhadap
   222 ini (INFERENSI: sebagian mungkin sudah membuka).
3. **Klasifikasi proposal 01–10 atas 222 sisa** (rubrik
   isolasi era proposal: A/L = bisa-A/B-langsung,
   B/P = parsial, C/T = tidak-bisa terisolasi):
   **A/L 78, B/P 104, C/T 40**. Adapter sink-recorder
   batch2/3_gameplatform + batch_platform sudah mengklaim
   sebagian B/P dan C/T lewat sudut lain (callee asli jalan
   kedua sisi, sink PLT/GOT direkam) — klasifikasi proposal
   bukan vonis akhir, tapi penanda risiko klaim parsial.
4. HID/input sungguhan sudah tuntas: CHID/CHIDKeyboard/
   CHIDJoystick + varian dan CRunningScript 0 sisa.
   Sisa terbesar justru logika game yang terklasifikasi
   Platform/Input di ledger: CCarCtrl 84/107, CCheat 25/93,
   fungsi bebas 17/38, CPathFind 11/32, CShopping 11/32.

## Peta cluster x adapter

Simbol sisa per grup case (TERAMATI parse cases.inc;
satu simbol satu grup, kecuali 3 tanpa case):

| Grup | Sisa | Adapter | Isi sisa |
|---|---:|---|---|
| platform15 | 81 | test_wave15_platform.cpp | generik ABI empty-state: Garage/GangWars/Conv/EntryExit/GameLogic/Pickups/RoadBlocks/Remote/PathFind/VehRec/HandleSlot/dll |
| batch2_gameplatform | 60 | test_batch2_gameplatform.cpp | sink-recorder: CCarCtrl B/C 39, CCheat wrapper 17, Shopping file 3, PathFind Load 1 |
| platform | 37 | test_wave17.cpp (car_ctrl_a_*), test_wave20.cpp (cheat/shopping/object), test_platform_world.cpp | CCarCtrl A 29, CCheat A 7, CObject 1 |
| save_wave15 | 10 | test_wave15_save.cpp | CTheScripts 5, CreateCarForScript, MissionCleanup::Process, ScriptsForBrains, StreamedScripts, LoadMissionScript |
| batch3_gameplatform | 8 | test_batch3_gameplatform.cpp | CCarCtrl besar 7 (GenerateRandom/OneRandom/UpdateOnRails/SteerAI/OnlyMission/Cruising/GetAIPlaneDirection), Shopping FindSectionInSection |
| wave54 | 8 | test_wave54.cpp | CCarCtrl B: JoinMission, SlowRails, BlockTarget, SteerPlaneCoors, AttackPlayer, SteerPlaneFollow, DogfightPlayer, FireGuns |
| platform9 | 3 | test_wave20.cpp ped_conv | CPed conversation/pickup L3 (satu case 3 simbol) |
| batch_platform | 2 | test_batch_platform.cpp | Shopping FindSection/GetNextSection |
| wave47/69/73/75/79/87/88/105/158 | 10 | test_wave47/69/73/75/79/87/88/105/158.cpp | OS_ApplicationTick, PathFind Load(int)/DoPathSearch/FindNodeClosestInRegion/RecordNodesInCircle, VehRec Load, StoredCar::RestoreCar, CPed dead-money/weapons, JetpackCheat |
| (tanpa case) | 3 | — | __cxx_global_array_dtor x3, struktural |

Cluster per kelas (sisa/total Platform/Input, kelas proposal):

| Cluster | Sisa | A/L | B/P | C/T | Proposal |
|---|---:|---:|---:|---:|---|
| CCarCtrl | 84/107 | 29 | 48 | 7 | 01 |
| CCheat | 25/93 | 7 | 1 | 17 | 03 |
| bebas (HandleSlot10, LoadMission, SetOneAdjacent, PhonePickUpCB, OS_Tick, cxx3) | 17/38 | 1 | 11 | 5 | 05 |
| CPathFind | 11/32 | 6 | 5 | 0 | 06 |
| CShopping | 11/32 | 3 | 8 | 0 | 03 |
| CVehicleRecording | 7/29 | 2 | 5 | 0 | 06 |
| CGameLogic | 6/27 | 2 | 1 | 3 | 08 |
| CPed | 5/5 | 3 | 2 | 0 | 09 |
| CGarage | 5/35 | 5 | 0 | 0 | 07 |
| CPickups | 5/35 | 2 | 3 | 0 | 08 |
| CTheScripts | 5/73 | 0 | 1 | 4 | 04 |
| CEntryExitManager | 4/25 | 3 | 1 | 0 | 09 |
| CEntryExit | 4/11 | 2 | 2 | 0 | 08 |
| CGangWars | 4/31 | 3 | 1 | 0 | 07 |
| CConversations | 3/15 | 3 | 0 | 0 | 07 |
| CPickup | 3/9 | 0 | 3 | 0 | 09 |
| CRemote | 3/3 | 0 | 2 | 1 | 10 |
| CRoadBlocks | 3/7 | 0 | 3 | 0 | 08 |
| CCarAI | 2/24 | 0 | 0 | 2 | 08 |
| CConversationForPed | 2/3 | 2 | 0 | 0 | 09 |
| tunggal L: ConversationNode, Garages, Object, PedPath, StuntJumpManager | 5 | 5 | 0 | 0 | 07/09/10 |
| tunggal P: PedToPlayerConv, Darkel, StoredCar, StuckCarCheck, ScriptsForBrains, StreamedScripts, SetPiece | 7 | 0 | 7 | 0 | 04/09/10 |
| CMissionCleanup::Process | 1/9 | 0 | 0 | 1 | 02 |
| **Total** | **222** | **78** | **104** | **40** | |

Catatan: 4 dari 88 CCarCtrl proposal 01 sudah verified
sejak proposal ditulis (GetNewVehicleDependingOnCarModel,
SetCoordsOfScriptCar, SwitchBetweenPhysicsAndGhost kelas B;
ScriptGenerateOneEmergencyServicesCar kelas C) — bukti
sudut sink-recorder bisa menembus kelas B/C, dan angka
84 = 88-4 konsisten.

## Urutan pengerjaan yang disarankan

### 0. Rerun dulu, audit veto (integrator, perangkat)

Jangan tulis fixture baru sebelum ini. Rerun grup:
platform15, platform, batch2_gameplatform,
batch3_gameplatform, batch_platform, save_wave15,
platform9, wave54, dan singleton wave47/69/73/75/79/87/
88/105/158 (atau subset case-nya). Lalu script jsonl x
ledger (pola batch58 hud) membagi 222 jadi:

- **pernah pass tapi ter-veto** varian non-pass (`_v`/`_w`
  platform15/save_wave15, case multi-simbol): pensiunkan
  varian non-pass, pertahankan klaim pass (preseden hud
  batch58 plafon +21, vehicle/ped pensiun veto). Ini
  kemungkinan kenaikan termurah (INFERENSI, jumlahnya
  BELUM TERBUKTI tanpa jsonl rerun).
- **never-pass fail**: first-diff = kandidat fix source
  (disasm) atau seed adapter; bedakan keduanya per
  cluster di bawah.
- **never-pass crash/timeout**: split case multi-simbol
  per simbol dulu (car_ctrl_a_2 = 5 simbol, cheat_player_
  state = 5, ped_conv = 3, plat15_* per entry sudah
  split), baru triase akar.

### 1. A/L 78 — fixture sudah dirancang, tinggal seed persis

Urutan dalam cluster ini (semua pola seed kedua sisi,
`rev_` bind salinan reversed — pelajaran r8
test_platform_world; seed satu sisi = fail/crash dominan):

1. CCarCtrl A29 (platform car_ctrl_a_1..6): F1 fake
   vehicle pair 0xC68 + matrix, F2 daftar sektor CPtrList,
   F-pool read-only, pwSeedPlayer, srand ulang per sisi,
   seed CStreaming::ms_aInfoForModel untuk
   ChoosePoliceCarModel, MI_ROADWORKBARRIER1/
   ROADBLOCKFUCKEDCAR1/2 untuk SlowCarDownObjects.
   WeaveThroughObjects: uji kedua nilai flag (gerbang
   terbalik `!(flags&1)` di reversed, proposal 01).
2. CCheat A7 + CShopping A3: buffer Players/ped/wanted
   **per sisi** (pwSeedPlayer bersama tidak cukup untuk
   membandingkan efek, proposal 03), ped+0x54C=0x32 skip
   RebuildPlayer, probe FindPlayerVehicle dari ped+0x708,
   nama file-static CShopping (`_ZL19gStoredClothesState`
   dll) di original.
3. Garage5 + GangWars L3 + Conversations3 +
   ConversationForPed2 + ConversationNode1 + Garages1:
   FakePool stride asli (veh 0xC68/ped 0x9C8/obj 0x220),
   fake modelinfo/colmodel non-null selalu, zona
   NavigationZoneArray/ZoneInfoArray, m_aNodes[50],
   ms_groups nol; normalisasi pointer ke index slot/zona.
4. PathFind L6 + SetOneAdjacentNodeForThisNode: graf node
   sintetis ThePaths kedua sisi (pNodes+0x1008,
   pLinks+0x1248, pAdjacentNodes+0x1488,
   pAdjacentLinks+0x1B48, NumNodes+0x1FC8), node 0x28,
   link 0xE; DoPathSearch/FindNodeClosestInRegion/
   FindNth/RecordNodesInCircle/AddDynamicLink/
   LoadPathFindData(RwStream memory). Ini sekaligus
   membangun **F-path** untuk langkah 2.
5. Sisanya L: VehRec Load(RwStream)/SmoothRecording
   (frame buffer, mask lane pad matriks), GameLogic
   SetPlayerWantedLevelForForbiddenTerritories/
   StopPlayerMovingFromDirection, CPed L3 (fake task/
   event vtable), Pickups GenerateNewOne_WeaponType/
   PlayerCanPickUp, EntryExit GenerateAmbientPeds
   (indoor saja)/FindValidTeleportPoint (sektor kosong),
   EntryExitManager Goto* L3 (kandidat jangan hanya
   index 0 — loop selamanya), PedPath::AddBlockade,
   StuntJump::ShutdownForRestart (pool null = crash
   original, terlarang), CObject::ProcessGarageDoor.

### 2. CCarCtrl B48 — F-path lalu F-sektor-global

Sesudah F-path terbukti di langkah 1.4, urutan proposal 01:

1. B ringan F-path: FindPathDirection (3 node),
   ClipTargetOrientationToLink, DealWithBend_Racing,
   FindLinksToGoWithTheseNodes (fixture adj/link >=13
   entri), PickNextNodeToChaseCar,
   IsThisAnAppropriateNode (sektor kosong),
   PickNextNodeRandomly/ForPlayer/FollowPath/Strategy.
2. F-sektor-global (ms_aRepeatSectors 256x0x18 kedua sisi
   + scan-code, termasuk wrap 0xFFFF): FindMaximumSpeed,
   FindAngleToWeave, ScanForPedDanger,
   SlowCarDownPeds/OtherCar (event pool / RegisterReference
   — efek event tak terbandingkan byte-wise, catat parsial).
3. Rantai steer: HeadingForTarget/BlockTarget/Escort/
   OnlyMission/FollowPath/Racing/PreRecorded/Cruising,
   UpdateCarOnRails/DragCarToPoint (dunia kosong =
   lastHeight), SlowRails (traffic lights), FlyAIPlane
   (FindFlightHeight), plane/heli attack/dogfight.
4. Spawn/delete B/C lewat sink-recorder yang sudah ada
   (batch2/3): Generate*/Create*/Remove*/PossiblyRemove/
   SetUpDriverAndPassengers. Klaim hanya bila log sink +
   state membedakan cabang/konstanta; early-out saja
   tidak cukup (proposal 01 kelas C).

**Risiko source nyata (bukan adapter)** — fail di sini
adalah temuan, fix dari disasm, jangan di-skip:
PossiblyFireHSMissile + FireHeliRocketsAtTarget reversed
stub sesudah timer (proyektil/roket tidak ditembak),
PickNextNodeForPlayer delegasi PickNextNodeRandomly
(3636B asli), SteerPlayerWhilstCruising delegasi
FollowPath (2912B), SteerAICarParkParallel delegasi
ParkPerpendicular, FollowPath_Racing delegasi + paksa
gas=1/brake=0, DealWithBend_Racing mengabaikan Link3/4,
GenerateCarCreationCoors2/PickNextNode*/AdvanceNode/
SteerTowards INFERENSI detail (proposal 01).

### 3. Fixture file sintetis — satu probe membuka ~13

Probe kecil dulu: semantik area `OS_FileOpen` dengan
`CFileMgr::ms_dirName` ke external files dir app test
(BELUM TERBUKTI, proposal 03). Jangan sentuh cache
`/sdcard/GTASA`; file sintetis milik app test, bukan aset
game. Sesudah probe lulus:

- CShopping B8: file literal `data\shopping.dat`
  (backslash) well-formed — Init/LoadStats/FindSection/
  GetNextSection/FindSectionInSection/LoadPrices/
  LoadShop/RestoreVehicleMods (mods semua -1).
- CRoadBlocks::Init: `data\paths\roadblox.dat`
  (4 byte count + 325x4 node); tanpa file = crash,
  jangan jalankan. GenerateRoadBlocks/
  CreateRoadBlockBetween2Points subset gate sesudahnya.
- CPathFind::LoadPathFindData(int): `nodes<N>.dat`
  sintetis; alternatif terima overload RwStream (L,
  langkah 1.4) sebagai bukti parsing, wrapper int parsial.
- LoadMissionScript dua subset tanpa file (proposal 05
  §4.2); jalur baca file + StartNewScript tetap parsial.
- CStreamedScripts::LoadStreamedScript: RwStream memory
  (bukan file) — bandingkan isi buffer + return.

### 4. P streaming/state — seed entry, bukan file

- PathFind UpdateStreaming/MakeRequestForNodesToBeLoaded/
  LoadSceneForPathNodes: CStreamingInfo model 25511+region
  status REQUESTED/NOT_LOADED agar Request/RemoveModel
  early-return; bandingkan ToBeStreamed transpos.
- VehRec P5: StartPlayback (preloaded saja; belum-loaded
  = CD image, tidak-bisa), RequestRecordingFile
  (25755+index), InterpolateInfoForCar (**mask lane pad**
  3/7/11/15), SkipForward (match saja, quirk slot-16
  terlarang), RenderLineSegment (numVertices<2 trivial;
  >=2 butuh RwGlobals/device — BELUM TERBUKTI aman).
- GeneratePedCreationCoors: return 0 dunia kosong penuh;
  return 1 butuh seed ground collision.
- EntryExit TransitionFinished (degenerat fading)/
  RequestObjectsInFrustum (fake RwCamera + sektor kosong),
  EntryExitManager::Update (quadtree kosong),
  GangWars::CreateDefendingGroup (gate saja),
  CSetPiece::TryToGenerateCopPed (sektor colliding,
  bersyarat), CTheScripts::RemoveScriptTextureDictionary
  (fake txd pool, Delete sprite nol BELUM TERBUKTI),
  CScriptsForBrains::StartOrRequest (early-return saja).

### 5. C/T + parsial berat — sink-recorder atau tetap reversed

- CCheat wrapper kendaraan 17 (batch2 cheat_*): badan
  8 byte tail-call VehicleCheat(model); klaim sah hanya
  karena sink RequestModel(model,2)/ctor/streaming
  membedakan konstanta model (header batch2). TankerCheat
  + trailer 0x248/attach. JetpackCheat subset
  sudah-punya/add-event (wave158).
- HandleSlot x10: subset out-of-range saja (proposal 05
  §4.1); jalur GiveWeapon/streaming tidak teramati.
- Spawn murni: CCarAI AddAmbulance/FiretruckOccupants
  (tanpa gate), CRemote GivePlayerRemoteControlledCar
  (tanpa guard), TakeRemote* subset, CStoredCar::
  RestoreCar dua bail, CPickup P3 (GiveUsAPickUpObject
  degenerat CutsceneLoadStatus==2; Update/ExtractAmmo
  subset), CPickups DoPickUpEffects/Oyster/HorseShoe
  (audio/stat/message seed), CPed CreateDeadPedMoney/
  WeaponPickups (dunia kosong + rand sinkron),
  CDarkel::DealWithWeaponChange early-out,
  CStuckCarCheck dua jalur false (jalur sukses =
  SetCoordsOfScriptCar yang kini verified — nilai ulang),
  CPedToPlayerConversations::Update subset aman.
- Tetap `reversed` dengan alasan (jangan paksa):
  CGameLogic Reset/Restore/SortOutStreaming (rantai
  respawn/streaming tanpa gate), CTheScripts Init
  (mainV1.scm — jangan salin aset game), Highlight*
  (render shadow), ScriptDebugCircle2D (RW tanpa device),
  CMissionCleanup::Process (±40 subsistem, deref player
  tanpa cek), PhonePickUpCB (file-static tak ter-seed),
  OS_ApplicationTick (thread game utuh), cxx gdtor x3.
  Plafon realistis subsystem ini < 991; keputusan klaim
  parsial per fungsi = integrator/Farhan, bukan worker.

## Ekspektasi + risiko

- Kenaikan termurah yang masuk akal: pensiun veto +
  rerun A/L sesudah fix batch43–57 (INFERENSI; angka
  pastinya hanya dari jsonl rerun langkah 0).
- batch2/3_gameplatform crash setup era batch36 harus
  dibuktikan sudah sembuh oleh fix GOT/sink batch36–42
  (RO keep, sink simetris, nama global) sebelum triase
  per simbol bermakna; kalau gerbang GOT masih fail,
  itu akar pertama, bukan 68 akar terpisah.
- platform15 generik empty-state: crash di badan
  live-state adalah batas fixture, bukan bukti source
  salah; naikkan seed per cluster (langkah 1.3) atau
  pindahkan klaim ke adapter sink-recorder, jangan
  longgarkan oracle.
- Regresi: seed global kedua sisi wajib restore sesudah
  case (pool/ThePaths/statics); file-local statics tak
  bisa di-reset — desain case yang menjaga (proposal 09).
  Quirk OOB yang terlarang diuji: slot-16 recording,
  GotoNext kandidat index-0 saja, ShutdownForRestart pool
  null, section -1 shopping, siklus node conversation.

## Permintaan integrator

1. Rerun grup platform di atas + audit veto jsonl x ledger
   222; laporkan split pass-vetoed / never-pass fail /
   crash per grup sebelum worker fix berikutnya dibagi.
2. Bagi worker per cluster disjoint: (a) CCarCtrl A+F-path,
   (b) cheat/shopping+file probe, (c) platform15
   garage/gang/conv/entryexit/pickups, (d) pathfind/vehrec
   streaming, (e) sink-recorder spawn B/C. File bersama
   (cases.inc, ledger, RESULTS) hanya integrator.
3. Keputusan klaim parsial (langkah 4–5) dan plafon
   tetap-reversed dicatat per fungsi, bukan blanket.
