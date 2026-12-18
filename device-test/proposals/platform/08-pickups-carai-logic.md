# Proposal adapter A/B — PLATFORM/INPUT kelompok 8/10

Kelas: `CPickups`, `CCarAI`, `CGameLogic`, `CEntryExit`, `CRoadBlocks`.
Sumber daftar: `ledger/functions-arm64.csv`, `subsystem='Platform/Input'`,
`status!='verified'`, class di lima kelas di atas → **49 fungsi**
(CPickups 15, CCarAI 10, CGameLogic 9, CEntryExit 8, CRoadBlocks 7).
Di luar slice (subsystem lain, jangan ikutkan): `CRoadBlocks::GetRoadBlockNodeInfo`
(Game/Other), `CPickups::Save/Load` + `CGameLogic::Save/Load` (SaveLoad).

Draft adapter: `08-pickups-carai-logic.cpp` di folder ini (hanya kategori
**langsung**, 21 fungsi). Belum terdaftar, belum di-compile, belum diuji
perangkat — status semua fungsi tetap `reversed` sampai A/B lulus di device.

## Rubrik klasifikasi

- **Langsung (L)** — cabang bermakna (bukan cuma no-op) bisa dijalankan
  dengan pola seeding yang sudah terbukti di `test_platform_world.cpp`:
  buffer fake vehicle/ped/entry-exit, `pwSeedPlayer`, `gpair/gseed/gcmp`
  statics dua sisi, `srand` sinkron, posisi jauh dari kamera. Cabang
  spawn/streaming/render di dalam fungsi yang sama dicatat sebagai
  terlarang, bukan penghalang (preseden: `GetCarToGoToCoorsRacing`,
  `GenerateNewOne`, `RemovePickUpsInArea` terverifikasi dengan cara ini).
- **Parsial (P)** — hanya cabang degenerat/gate yang aman, atau cabang
  bermakna butuh seeding baru yang feasible (ThePaths/world sector kosong,
  CStats, AudioEngine, Pads, interiorMan, membership grup, file fixture),
  atau efek sampingnya hanya sebagian yang bisa dibandingkan bitwise.
- **Tidak-bisa (T)** — tanpa gate aman: spawn ped/vehicle/object dari pool
  + streaming model/RW, atau LoadScene/streaming penuh, atau mutasi
  world/script. Menjalankannya isolated akan crash atau membandingkan
  pointer, bukan perilaku.

## Hitungan

| Kelas | L | P | T | Total |
|---|---:|---:|---:|---:|
| CCarAI | 6 | 2 | 2 | 10 |
| CEntryExit | 5 | 3 | 0 | 8 |
| CGameLogic | 4 | 2 | 3 | 9 |
| CPickups | 4 | 11 | 0 | 15 |
| CRoadBlocks | 2 | 5 | 0 | 7 |
| **Total** | **21** | **23** | **5** | **49** |

## Temuan kunci dari source (yang menentukan klasifikasi)

1. **ThePaths kosong itu aman.** `CPathFind::FindNodeClosestToCoorsFavourDirection`
   dan `FindNodeClosestToCoors` melewati region dengan `pNodes[region]==null`;
   `DoPathSearch` fail-early (`*outCount=0`) bila node target kosong.
   Jadi `CCarCtrl::JoinCarWithRoadSystem{,GotoCoors}` dengan
   `ThePaths.pNodes[72]` (offset `0x1008`) di-nol-kan di kedua sisi hanya
   menulis field node `0xFFFF`/`NumPathNodes=0` dan return 1 — cabang
   Join di `GetCarToGoToCoors/Accurate/Park/TellCarTo*` **bisa** diuji,
   tidak seperti adapter lama yang menghindarinya (Racing/BackToCruising
   terverifikasi hanya lewat cabang non-Join). Syarat: matrix vehicle
   ter-seed (`JoinCarWithRoadSystem` deref `m_pMat->xy/yy` tanpa cek).
2. **RegisterReference bisa di-netralkan.** `CEntity::RegisterReference`
   early-return untuk entity type 1 (building) tanpa flag `0x440` di
   `+0x2A` dan `m_iplIndex==0`. Seed `pOther` begitu → `TellCarTo*`
   tidak menyentuh reference pool.
3. **PopulateInterior no-op di z<900.** `CPopulation::PopulateInterior`
   return bila `pos.z < 900`, jadi cabang indoor `GenerateAmbientPeds`
   (tulis `bInPoliceStation`/`NumberOfPedsInUseInterior`) aman; cabang
   outdoor `CreateWaitingCoppers` spawn — terlarang.
4. **GenerateNewOne jauh dari kamera = tanpa object.** Preseden terverifikasi:
   pos ≥100 dari `TheCamera` (origin, zero-init dua sisi) → `pObject`
   tetap null, tidak ada `GiveUsAPickUpObject/WorldAdd`.
5. **Audio/stats/message adalah state, bukan crash** — tapi butuh seeding
   baru: `AudioEngine` (ReportFrontendAudioEvent), `CStats::StatTypesInt[223]`
   (stat ≥120; 181/231/233/241/243 di sini), `CGarages::TriggerMessage`,
   `CWorld::Players[i].Score +0xF0`. Itu sebabnya keluarga collectable
   P, bukan L.
6. **MI_* adalah global .data** (`MI_PICKUP_*`, `MI_MONEY`, `MI_OYSTER`,
   `MI_HORSESHOE`, `MI_ROADWORKBARRIER1`, …). Adapter harus membaca nilai
   dari sisi original sebagai input yang sama untuk kedua sisi; jangan
   hardcode dari tebakan.
7. `rand()` dipakai di banyak cabang (CreateSomeMoney, CreatePickupCoors,
   PictureTaken tidak, DoPickUpEffects kamera, roadblock). Pola lama:
   `srand(seed)` sebelum tiap sisi, bandingkan juga konsumsi rand
   (satu `rand()` sesudahnya) bila output lain tak teramati.

## Tabel per fungsi

### CCarAI (source/game/Vehicles/CarAI.cpp) — vehicle fake 0xC00, matrix 0x48

Offset penting: Mission `0x4EA`, DrivingMode `0x4E9`, TempAction `0x4EB`,
CruiseSpeed `0x500`, TargetCoors `0x51C`, pTargetEntity `0x550`,
flags `0x568`, status byte `0x5A`, model `0x32`, FollowCarDistance `0x50E`.

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| UpdateCarAI | 0x3A6DD0 | P | 10 KB, switch mission. Subset aman: recording `0x560=-1`, type `0x738!=3`, non-law, wanted 0, mission 8/9/12/13/15-null/17-null/24, frame&7!=0 (hindari re-Join), timer stuck tidak lewat (hindari horn vtable slot 55 + SwitchVehicleToRealPhysics), matrix zz ≥-0.7. Butuh fake vtable untuk UsesSiren/GetVehicleAppearance bila mission polisi/avoidance ikut; tail gang-area butuh ped pool. Full matrix mission = tidak. |
| GetCarToGoToCoors | 0x3A9A78 | L | Mission 45/46/49/50 no-op+dist; 8/9 dekat target; selain itu JoinGotoCoors dengan ThePaths kosong (temuan 1) → Mission 8. Bandingkan return dist + buffer vehicle. |
| GetCarToGoToCoorsAccurate | 0x3A9C80 | L | Sama; mission 12/13 dekat/jauh target (tulis TargetCoors), selain itu Join kosong → Mission 12. |
| GetCarToParkAtCoors | 0x3A9EB8 | L | Lewat GetCarToGoToCoors (seed mission 45 atau Join kosong) + flag parking `0x400000000` + CruiseSpeed 10. |
| AddPoliceCarOccupants | 0x3A9F24 | P | Degenerat saja: flag occupants-generated `0x400000` sudah set, atau model tak dikenal (hanya flag ditulis). Model polisi = SetUpDriver/SetupPassenger spawn ped pool + task + wanted + rand → terlarang. |
| AddAmbulanceOccupants | 0x3AA31C | T | Tanpa gate: SetUpDriver+SetupPassenger(1)+task alloc selalu. |
| AddFiretruckOccupants | 0x3AA444 | T | Sama, seat 0. |
| TellCarToRamOtherCar | 0x3AA56C | L | pOther type-1/ipl0 (temuan 2) + Join kosong; Mission 15, flag engine-on toggle bit37→bit4, CruiseSpeed min 6. |
| TellCarToBlockOtherCar | 0x3AA5D8 | L | Sama, Mission 17. |
| TellCarToFollowOtherCar | 0x3AA644 | L | Sama, Mission 52 + FollowCarDistance `0x50E` = trunc(float). Uji nilai negatif/>255 (wrap uint8). |

### CEntryExit (source/game/Control/EntryExit.cpp) — this 0x40, pLink 0x38

Statics: `ms_spawnPoint/ms_pDoor/ms_bWarping`; manager: `ms_exitEnterState`,
`ms_entryExitStack[4]/Posn`, `ms_visibleEntityList/Num`, `ms_oldAreaCode`;
`CGame::currArea`. Semua di-gpair dua sisi; `ms_spawnPoint` menunjuk buffer
adapter yang sama untuk kedua sisi (pointer sama, isi dibandingkan).

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| TransitionFinished | 0x3CA600 | P | Degenerat: flags 0x0202, exitEnterState 2, kamera fading → return false. commonTail = streaming/population/shop/script/teleport vtable → terlarang. Butuh TheCamera fading byte + GetHeldEntity null (intel task kosong). |
| TransitionStarted | 0x3CB040 | L | Gate flags 0x4000/exitEnterState/jam (CClock seed)/inVehicle+type/flag 0x20/0x40/0x800; jalur bermakna: in-vehicle + flag 0x0100 (hindari door task+kamera) → rewiring pLink/ms_spawnPoint, flags\|0x2000, ms_bWarping dari dist, pad bit 0x110\|8. CanPlayerStartMission: seed GameState 0, intel slot kosong, ped state driving. On-foot = task alloc, terlarang. |
| RequestObjectsInFrustum | 0x3CC368 | P | Satu panggilan CRenderer::RequestObjectsInDirection → RwCamera farClip (TheCamera+0x930) deref + ScanWorld sector. Butuh fake RwCamera dua sisi + sector kosong; observable ms_vecCameraPosition/ms_fFarClipPlane/gStreamingFlags/scan code. |
| RequestAmbientPeds | 0x3CC46C | L | currArea 0 → RemoveDodgyPeds (seed CStreaming::ms_pedsLoaded[8]/ms_numPedsLoaded, bandingkan); currArea≠0 title tak cocok = no-op; title cocok (bar1/strip2/…) → StreamPedsIntoRandomSlots: seed ms_aInfoForModel + ms_pedsLoaded, bandingkan slot+num+flag deletable. cTitle 8 byte non-terminated — seed persis + byte sesudahnya. |
| GenerateAmbientPeds | 0x3CC58C | L | Indoor saja (currArea≠0, pos.z<900, temuan 3): title POLICE1-4 → bInPoliceStation, casino → num 40, selain itu NumRandomPedsToCreate dari pLink/this. Outdoor CreateWaitingCoppers terlarang (ms_spawnPoint deref tanpa cek). |
| FindValidTeleportPoint | 0x3CC6E8 | L | World sector kosong → TestSphereAgainstWorld null → pos = spawn ms_spawnPoint. Cabang ring 1.25/2.0 + LOS butuh collision sector ter-seed → di luar L (catatan P). |
| WarpGangWithPlayer | 0x3CC900 | P | Degenerat: activeGroups[groupId]==0 atau bukan leader. Bermakna butuh fake CPedGroup membership (stride 0x4A0, +0x10), member ped + vtable teleport slot 0x78 fake, formation offsets, sphere/LOS kosong. Feasible tapi seeding baru besar. |
| ProcessStealableObjects | 0x3CCC68 | L | Held null / type≠4 / flag 0x20 clear / sudah stolen (`(b&~4)==2` di +0x1A0) → hanya areacode +0x4B ditulis. GetHeldEntity: intel holding task fake menunjuk held buffer. Cabang SetStealableObjectStolen (interiorMan) terlarang di L. |

### CGameLogic (source/game/Core/GameLogic.cpp)

Statics banyak (GameState, Skip*, SavedWeaponSlots[13] stride 0x20,
n2PlayerPedInFocus, bLimitPlayerDistance, MaxPlayerDistance, …) — gpair
semua yang disentuh; Players[2] stride 0x1D8 + PlayerInFocus.

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| ResetStuffUponResurrection | 0x3CCFBC | T | Rantai RestorePlayerStuff + RespawnTail (streaming) tanpa gate. |
| RestorePlayerStuffDuringResurrection | 0x3CD21C | T | Clothes rebuild, streaming, World Remove/Add, audio, teleport vtable, wanted reset. |
| SortOutStreamingAndMemory | 0x3CD5B0 | T | LoadScene/LoadSceneCollision/DeleteRwObjects/DrasticTidyUpMemory. |
| Update | 0x3CD630 | P | Subset: cutsceneProcessing=1 (stats + forbidden-territory gate lalu return) atau GameState PLAYING 1-player ped state normal SkipState 0. Respawn variant death/arrest/failed, help 2P (HUD/GXT), Kill/ArrestPlayer → terlarang. Butuh CStats + cutscene flag + timer seed. |
| SetPlayerWantedLevelForForbiddenTerritories | 0x3CE724 | L | Frame gate (arg=false, frame&0x1F!=0x12), z>950, swim task, wanted>3, polygon LV/SF × stat 181 (0/0.5/2) → SetWantedLevel(4) tulis wanted; arg=true → wanted+0xC=0. Seed player (pwSeedPlayer) + StatTypesInt[181-120] + FrameCounter. |
| RestorePedsWeapons | 0x3CED28 | P | ClearWeapons (RemoveWeaponModel/goggles/SetCurrentWeapon — RW clump ped) + GiveWeapon per slot ter-streaming (ms_aInfoForModel status). Butuh probe ped weapon/RW seeding; slot kosong pun tetap ClearWeapons+GiveWeapon(0). |
| StopPlayerMovingFromDirection | 0x3CEE64 | L | Proyeksi velocity murni: standing (flag 0x584 bit0), in-vehicle (velocity vehicle), tidak standing+tanpa jetpack → return. Dir z negatif di-clamp 0. |
| IsPlayerAllowedToGoInThisDirection | 0x3CEF9C | L | Early-true (1 player / limit off), focus=2: dist < Max+arg true, selain itu dot sign per ped. Cabang focus≤1 (bone/screen/LOS) terlarang. |
| DoWeaponStuffAtStartOf2PlayerGame | 0x3CF8D0 | L | arg=false: StorePedsWeapons memcpy slot ped0→SavedWeaponSlots. arg=true slot kosong: PickWeaponAllowedFor2Player + copy chosen weapon byte playerData+0x2C. Slot terisi = GiveWeapon ped2, terlarang di L. |

### CPickups (source/game/Objects/Pickups.cpp) — aPickUps[620] stride 0x24

Statics: aPickUps, aMessages[16] stride 0x28, NumMessages,
aPickUpsCollected[20], CollectedPickUpIndex, bPickUpcamActivated,
pPlayerVehicle, StaticCamCoors/StartTime, PlayerOnWeaponPickup,
DisplayHelpMessage; plus CTimer ms/FrameCounter, CollectPickupBuffer,
TheCamera. pObject di +0x04 packed — selalu null di L/P kecuali dicatat.

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| Update | 0x3E4308 | P | Subset: slot NONE/jauh kamera (bIsPickupNearby 0, DeletePickUpObject null), counter CollectPickupBuffer/PlayerOnWeaponPickup, pad Collect/Target. Dekat+State0 = GiveUsAPickUpObject spawn; slice collect = CPickup::Update. Butuh Pads + FrameCounter + intel task 701/1600 seed. |
| GenerateNewOne_WeaponType | 0x3E6890 | L | ModelForWeapon + GenerateNewOne jauh kamera (temuan 4); variasi type/ammo/isEmpty/message PROP_3/PROP_4/null; bandingkan index return + aPickUps. |
| PlayerCanPickUpThisWeaponTypeAtThisMoment | 0x3E6EEC | L | WeaponInfo flag +0x18 bit1 → true; selain itu jetpack task intel (kosong → true). Sapu weaponType 0..49 seperti ModelForWeapon lama. |
| GivePlayerGoodiesWithPickUpMI | 0x3E7098 | P | Cabang INFO/BONUS/KILLFRENZY (audio saja), BODYARMOUR/HEALTH/ADRENALINE (field ped+stats+audio), BRIBE (SetWantedLevel+stat 182). Jetpack 370 task spawn terlarang; oyster/horseshoe delegasi P. Butuh AudioEngine + MI_* dibaca dari original + Players max health/armour byte. |
| DoPickUpEffects | 0x3E75F4 | P | Cabang kamera camMode 46 / invisible flag 0x2000000 return / spin-only (showMessage false, colmodel fake ms_modelInfoPtrs[model]+0x30 bounds). Message = CalcScreenCoors+TheText GXT; corona kamera malam = registry+rand. |
| DoCollectableEffects | 0x3E7F60 | P | Spin selalu; glow shadow/corona bila dist<14 (registry CShadows/CCoronas, alpha dari pointer entity — pakai buffer sama dua sisi). Dist≥14 saja = L-subset. |
| DoMoneyEffects | 0x3E8294 | L | Spin matrix murni dari TimerMs; entity matrix ter-seed (hindari AllocateMatrix). |
| DoMineEffects | 0x3E843C | P | Seperti collectable, dist<20, alpha skala 64. |
| RenderPickUpText | 0x3E8764 | P | NumMessages 0 trivial; bermakna butuh CFont state + RsGlobal width + gString/gGxtString compare + InsertNumberInString. FontPrintString tanpa font texture harus di-probe dulu. |
| RemoveUnnecessaryPickups | 0x3E88F8 | L | Slot MONEY/ONCE_TIMEOUT dekat/jauh radius, pObject null; pola RemovePickUpsInArea terverifikasi (ClearBlipForEntity radar statics ikut dibandingkan bila di-gpair). |
| CreateSomeMoney | 0x3E8AA8 | P | amount<-19 return; world kosong → foundGround false, tak ada GenerateNewOne, hanya konsumsi rand (srand sync + bandingkan rand berikutnya). Spawn butuh collision ground. |
| CreatePickupCoorsCloseToCoors | 0x3E8E4C | P | World kosong → fallback attempts>30: out=(x,y,z+0.4), rand sync. Accept candidate butuh ground+LOS+sphere collision. |
| PickedUpOyster | 0x3E9198 | P | Audio 13 + stat 243/244 + money +100/+100000 + TriggerMessage OY_ONE/OY_ALL. Seed stats (total>collected dan ==) + Score + AudioEngine + garages message statics. |
| PickedUpHorseShoe | 0x3E9274 | P | Sama + stat 241/242 + luck 233 += 1000/total (seed total≠0). |
| PictureTaken | 0x3E93BC | P | Tanpa snapshot / snapshot jauh (gate dist vs FOV) → return. Dekat+visible butuh kamera frustum IsSphereVisible + FindCamFOV seed, lalu RemovePickUpSlot+stats+message. |

### CRoadBlocks (source/game/Control/RoadBlocks.cpp)

Statics: NumRoadBlocks, RoadBlockNodes[325] (4 byte), InOrOut[325],
aScriptRoadBlocks[16] stride 0x1C, bGenerateDynamicRoadBlocks.

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| Init | 0x3ED354 | P | **File**: OpenFile `data\paths\roadblox.dat` rb, handle tak dicek, baca NumRoadBlocks + 325 node, CloseFile, ClearScriptRoadBlocks, InOrOut=1. Butuh fixture file (salin subset cache game ke external files dir app, jangan ubah cache; atau buat file sintetik 4+1300 byte bila path resolution CFileMgr mengizinkan — harus di-probe). Tanpa file = crash/undefined, jangan jalankan. |
| ClearScriptRoadBlocks | 0x3ED418 | L | Seed aScriptRoadBlocks pola, bandingkan; hanya bActive yang dibersihkan. |
| GenerateRoadBlocks | 0x3ED464 | P | Gate: chanceOnRoadBlock 0 / tanpa player vehicle → bGenerateDynamic=false; script block inactive/jauh → bSafeToCreate=1. Dynamic node scan + CreateRoadBlock spawn dan script dekat+safe → terlarang. Butuh wanted chance field + FrameCounter. |
| CreateRoadBlockBetween2Points | 0x3EDDE4 | P | Degenerat: gang + PickRiotRoadBlockCar -1 return; model 523 return; width sangat kecil → barriers NumObjects<1 (DeleteAllTempObjectsInArea world kosong). Spawn car/object/fire/barrier → terlarang. Butuh modelinfo bounds fake + ms_aInfoForModel status + MI_ROADWORKBARRIER1. |
| GenerateRoadBlockPedsForCar | 0x3EEAF0 | P | Degenerat: NumPedsForRoadBlock `0x620`=0 → return true (sesudah colmodel radius + GetDefaultCopCarModel). Spawn cop/gang ped + task + weapon → terlarang. PedType gang deref m_pCurrZoneInfo — pakai COP di degenerat. |
| ClearSpaceForRoadBlockObject | 0x3EF280 | P | World sector kosong → NumObjects 0 → true. Jalur delete butuh sector list berisi fake entity type 2/3/4 + CanBeDeleted + World::Remove/delete. |
| RegisterScriptRoadBlock | 0x3EF3C0 | L | Slot bebas pertama / penuh (no-op); bGangRoadBlock bool→byte; bandingkan aScriptRoadBlocks penuh (pad 0x1B tak ditulis — seed sama). |

## Kebutuhan state/file (ringkas untuk integrator)

- **Selalu dua sisi** (rev_ bind ke salinan reversed, bukan original):
  semua statics kelas di atas + CTimer (ms, FrameCounter, ms_fTimeStep),
  CWorld::Players/PlayerInFocus, TheCamera (0xDB0), CGame::currArea.
- **ThePaths**: nol-kan `pNodes[72]` di `ThePaths+0x1008` kedua sisi
  sebelum case CarAI goto/tell (dan jangan biarkan case lain di child
  yang sama mengisinya lebih dulu — fork per case membantu).
- **CStreaming**: `ms_pedsLoaded[8]`, `ms_numPedsLoaded`,
  `ms_aInfoForModel` (stride 0x14, status +0x10) untuk RequestAmbientPeds
  dan degenerat roadblock.
- **CStats**: `StatTypesInt[223]` (stat 120..342) untuk forbidden
  territories (181) dan keluarga collectable (231/232/233/241/242/243/244).
- **Pads/AudioEngine/RsGlobal/gString/gGxtString/TheText**: hanya P
  (CPickups::Update, goodies, collectable, RenderPickUpText).
- **File**: hanya `CRoadBlocks::Init` — `data\paths\roadblox.dat`
  (4 byte count + 325×4 byte node). Tidak ada file lain di slice ini;
  tidak ada kebutuhan cache IPL/collision kecuali cabang P yang
  memang dicatat terlarang/butuh sector.
- **MI_***: baca dari original saat runtime sebagai input.

## Rencana case draft (21 L)

Draft `.cpp` mengelompokkan per fixture, ≤5 simbol/case seperti pola lama:

1. `platform8_carai_goto` — GetCarToGoToCoors, Accurate, Park (3)
2. `platform8_carai_tell` — Ram, Block, Follow (3)
3. `platform8_entryexit_ambient` — RequestAmbientPeds, GenerateAmbientPeds,
   TransitionStarted (3)
4. `platform8_entryexit_teleport` — FindValidTeleportPoint,
   ProcessStealableObjects (2)
5. `platform8_gamelogic` — SetPlayerWantedLevelForForbiddenTerritories,
   StopPlayerMovingFromDirection, IsPlayerAllowedToGoInThisDirection,
   DoWeaponStuffAtStartOf2PlayerGame (4)
6. `platform8_pickups` — GenerateNewOne_WeaponType,
   PlayerCanPickUpThisWeaponTypeAtThisMoment, DoMoneyEffects,
   RemoveUnnecessaryPickups (4)
7. `platform8_roadblocks` — ClearScriptRoadBlocks, RegisterScriptRoadBlock (2)

Integrasi (koordinator, bukan worker ini): salin draft ke
`device-test/native/tests/test_platform8.cpp`, sesuaikan helper dengan
yang sudah ada di test_platform_world.cpp (jangan duplikasi simbol
global), jalankan `tools/gen_includes.py` lewat build_apk.sh (glob
`native/tests/*.cpp` otomatis), build + run filter `platform8`,
triage crash per case (split per simbol bila perlu, pola pwSliceActive),
baru naikkan ledger yang lulus. Jangan klaim verified dari draft ini.
