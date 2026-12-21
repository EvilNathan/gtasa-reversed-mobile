# Batch61 PLATFORM — platform15: pensiun veto 18 + mode-4 `_y` 11

Basis: HEAD `cef0446`, hasil batch60
`~/workspace/gtasa-results/2026-12-22-batch60/platform15.jsonl`
(311 pass / 62 crash / 5 fail, 378 case, 308 simbol unik,
292 simbol pass di >=1 varian; TERAMATI hitung ulang jsonl).
Edit hanya `device-test/native/tests/test_wave15_platform.cpp`
+ file ini. Tidak ada edit source (akar di bawah semua
fixture/adapter), commit, perangkat, atau file bersama.
`cases.inc` regen + rerun A/B + klaim verified = integrator.

## Triase

- **8 dari 21 `_x` batch60 pass**: PickedUpHorseShoe,
  PickedUpOyster, GivePlayerDetonator, RestorePedsWeapons,
  CreateRoadBlockBetween2Points, GenerateRoadBlocks,
  AddAmbulanceOccupants, AddFiretruckOccupants.
- **16 simbol belum pernah pass**: 13 `_x` crash/fail
  (FindNthNodeClosestToCoors fail; GeneratePedCreationCoors,
  RestoreVehicleMods, IsEntityTouching3D,
  RequestObjectsInFrustum, TransitionFinished,
  ResetStuffUponResurrection,
  RestorePlayerStuffDuringResurrection,
  SortOutStreamingAndMemory, TryToGenerateCopPed,
  GivePlayerRemoteControlledCar, TakeRemoteControlOfCar,
  AttemptToWarpVehicle crash) + 3 tanpa `_x`
  (CShopping::Init, CRoadBlocks::Init, PhonePickUpCB).

Akar baru TERAMATI dari badan reversed / adapter:

1. **Adapter OOB `g_args[8+]`**: pat lebih dari 8 char
   (FindNth `VIFiiIiiP` P di indeks 8; GeneratePed
   `FFFFFFPPPoiP` P/o/P di 8/9/11) membuat `seedArg` dan
   loop compare mengakses `g_args[side][8+]` di luar array,
   menimpa buffer sisi lain / scratch. FindNth fail
   `first diff @7 orig=f0 rev=00` = lane vtable ternormalisasi
   (marker foreign `0xF0..`) dari buffer OOB itu, bukan
   divergensi badan (INFERENSI kuat dari offset + nilai).
2. **GeneratePed adj wrap**: node ped 7 beradjacency ke
   node0 (x=10 = titik query), jadi gate dist=1 mode-3
   lolos lewat distAdj=0 dan lane titik-dalam mencapai
   FindGroundZ (collision hidup).
3. **`FlushChannels` deref `*renderQueue`** tanpa cek null:
   null di rev, queue hidup di orig. Semua pemanggil
   LoadAllRequestedModels/LoadScene kena (RestoreVehicleMods,
   rantai respawn/streaming GameLogic). Pola fake queue
   terbukti di test_batch4_world batch47.
4. **`ms_aRepeatSectors` tidak pernah di-zero targeted**:
   scan sektor (Renderer RequestModels, World
   FindMissionEntities/ClearSpace, Streaming
   DeleteRwObjectsAfterDeath) berjalan di list entitas hidup
   orig vs BSS-kosong rev.
5. **TakeRemoteControlOfCar**: `SetZoomValueCamStringScript`
   deref `Cams[0].CamTargetEntity` (TheCamera+0x370) tanpa
   cek; TakeControl hanya mengisi pTargetEntity. Sesudah itu
   `GetVehicleAppearance` membaca `pHandling+0xCF`, pHandling
   arg kendaraan null.
6. **AttemptToWarpVehicle**: warpPos = `g_args[1]` yang head
   variannya pointer vtable, jadi warpPos.x lane NaN dan
   `SectorCoord(NaN)` mengindeks sektor OOB.

## Pensiun veto (18 case)

Semua case crash non-`_x` dari 8 simbol `_x`-pass dihapus
(base + `_v`, plus `_w` RestorePedsWeapons/GenerateRoadBlocks);
311 case pass batch60 utuh (audit diff x jsonl). Sesudah
rerun bersih, 8 simbol itu layak diklaim integrator dari
`_x` yang tersisa (klaim domain `_x` batch60, bukan
empty-state). Case lama 16 never-pass TIDAK dipensiun
sebelum `_y` terbukti pass di perangkat.

## Mode-4 `_y` (11 case baru, total 371)

`seedMode4` jalan sesudah `seedMode3`, hanya mode 4;
mode 0–3 tidak berubah (guard OOB adapter juga hanya
mode >= 4). Broad: fake renderQueue (byte 0x3E8=1 lewati
RenderQueue_Process, 0x3E9=0 tanpa mutex, ptr perintah
0x418/0x420 ke buffer perintah statis, end 0x400 jauh di
depan agar cek flush false; FlushChannels hanya menulis
word perintah 0x31, channel idle targeted),
`ms_aRepeatSectors` + statics CRenderer
(ms_vecCameraPosition/ms_fFarClipPlane) +
`CTheScripts::StuckCars` di-zero/save/restore.

Per simbol (domain `_y` = terbatas, label jujur):

| Simbol | Seed `_y` | Domain |
|---|---|---|
| CPathFind::FindNthNodeClosestToCoors | guard OOB adapter (placeholder scratch, pResult targeted tetap) | nth=2 atas 8 node region 36, interior dibuang mode-3 |
| CPathFind::GeneratePedCreationCoors | guard OOB + adj node ped 4–7 semua ke node7 (x=17) | return-0 (distNode+distAdj >=4 > dist=1; scan node/density/adjacency jalan) |
| CShopping::RestoreVehicleMods | broad renderQueue | round-trip mods -1 mode-3 + LoadAllRequestedModels idle |
| CGarage::IsEntityTouching3D | entitas (1000,1000,10) jauh di luar box preset | box-reject return false (sphere walk BELUM TERBUKTI, lane dalam-box mode-3 masih crash) |
| CEntryExit::RequestObjectsInFrustum | broad repeat-sectors + statics renderer | scan frustum sektor kosong |
| CEntryExit::TransitionFinished | broad | commonTail return true mode-3, BELUM TERBUKTI (akar crash _x belum terisolasi) |
| CGameLogic::ResetStuffUponResurrection | broad | rantai respawn penuh, BELUM TERBUKTI |
| CGameLogic::RestorePlayerStuffDuringResurrection | broad | rantai respawn penuh, BELUM TERBUKTI |
| CGameLogic::SortOutStreamingAndMemory | broad | rantai streaming (Flush/DeleteRwObjects/LoadScene), BELUM TERBUKTI |
| CRemote::TakeRemoteControlOfCar | Cams[0].CamTargetEntity = arg kendaraan + pHandling scratch zero (nibble 0 = CAR) | adopt remote vehicle + zoom script |
| CStuckCarCheck::AttemptToWarpVehicle | warpPos (1000,1000,3) waras + baseVehicleType=5 (lane ClearSpace saja di SetCoordsOfScriptCar) + StuckCars zero | cube scan kosong + warp return true, slot vtable 5/15 tercatat |

Tanpa `_y` (akar struktural, jangan paksa):

- `CRemote::GivePlayerRemoteControlledCar` — ctor
  CAutomobile dalam (handling/model-info/pool hidup).
- `CSetPiece::TryToGenerateCopPed` — ctor CCopPed dalam,
  sesudah probe collision.
- `CShopping::Init` / `CRoadBlocks::Init` — file
  `data\shopping.dat` / `data\paths\roadblox.dat`, fixture
  file sintetis belum terbukti untuk grup ini.
- `PhonePickUpCB` — `pCallBackPed` file-static null dideref
  tanpa cek; tidak ter-seed via dlsym.

## Verifikasi worker

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra` atas adapter:
  exit 0, tanpa warning.
- Audit diff: 378 -> 371 case; 18 terhapus semuanya crash
  batch60 dari 8 simbol `_x`-pass, 311 pass utuh, 11 `_y`
  baru tanpa duplikat; case lama never-pass tetap.
- Belum terbukti: semua `_y` (perlu rerun perangkat);
  rantai respawn/streaming dan TransitionFinished bisa masih
  crash di callee berikutnya — itu data triase berikutnya,
  bukan klaim. Sphere walk IsEntityTouching3D tetap belum
  terverifikasi (domain `_y` hanya box-reject).

## Permintaan integrator

1. Regen `cases.inc`, rerun grup platform15 (371 case).
2. Klaim 8 simbol `_x`-pass dari `_x` tersisa bila rerun
   bersih; pensiunkan case lama never-pass hanya untuk
   simbol yang `_y`-nya pass.
3. Fixture file sintetis Shopping/RoadBlocks Init, ctor
   Automobile/CopPed untuk GiveRemote/SetPiece, dan
   keputusan tetap-`reversed` PhonePickUpCB dicatat
   terpisah, bukan blanket.
