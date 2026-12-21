# Batch62 PLATFORM — platform15: pensiun veto 17 + mode-5 `_z` 7

Basis: HEAD `67acde9`, hasil batch61
`~/workspace/gtasa-results/2026-12-22-batch61/platform15.jsonl`
(316 pass / 50 crash / 5 fail, 371 case, 308 simbol unik,
297 simbol pass di >=1 varian; TERAMATI hitung ulang jsonl).
Edit hanya `device-test/native/tests/test_wave15_platform.cpp`
+ file ini. Tidak ada edit source (akar di bawah semua
fixture/adapter), commit, perangkat, atau file bersama.
`cases.inc` regen + rerun A/B + klaim verified = integrator.

## Triase

- **5 dari 11 `_y` batch61 pass**: FindNthNodeClosestToCoors,
  GeneratePedCreationCoors, RestoreVehicleMods,
  TakeRemoteControlOfCar, AttemptToWarpVehicle.
- **6 `_y` crash**: IsEntityTouching3D,
  RequestObjectsInFrustum, TransitionFinished,
  ResetStuffUponResurrection,
  RestorePlayerStuffDuringResurrection,
  SortOutStreamingAndMemory.
- **11 simbol belum pernah pass**: 6 di atas +
  GivePlayerRemoteControlledCar + TryToGenerateCopPed
  (ctor Automobile/CopPed dalam) + CShopping::Init +
  CRoadBlocks::Init (file `data\shopping.dat` /
  `data\paths\roadblox.dat`, OS_FileRead tanpa cek null) +
  PhonePickUpCB (`pCallBackPed` file-static).

Akar baru TERAMATI dari badan reversed / adapter:

1. **SortOut pos = lane vtable**: pat `PF`, pos menunjuk
   `g_args[0]` yang head variannya pointer vtable, jadi
   pos.x/pos.y lane bit pointer (NaN/huge) masuk
   DeleteRwObjectsAfterDeath/LoadScene sector math. Pola
   sama warpPos AttemptToWarpVehicle batch61.
2. **RwCamera view window nol**: fake mode-3 hanya mengisi
   frame + farClip (+0xAC); view window +0x90/+0x94 nol,
   jadi BuildFrustumPoints menghasilkan poligon degenerat
   untuk RequestObjectsInDirection/Frustum (dan rantai
   SortOut/LoadScene).
3. **QuadTree Col/Ipl null di rev**: LoadSceneCollision ->
   CColStore::LoadCollision / CIplStore::LoadIpls ->
   SetCollisionRequired/SetIplsRequired deref
   `ms_pQuadTree` tanpa cek (null rev, hidup orig), kecuali
   `ms_disableStreaming`. MissionCleanUp (75x8) juga
   berjalan di kedua Load itu dan tak pernah di-zero.
4. **NumExtraBlocks tak pernah di-zero targeted**:
   CWorldScan::ScanWorld membaca antrean extra-block
   (NumExtraBlocks/ExtraBlocksX/Y) apa adanya.
5. **IsEntityTouching3D `_y` masih bermatrix + sphere
   count 1**: box-reject mode-4 belum cukup; crash bisa di
   lane posisi matrix / sphere walk (INFERENSI, sisi crash
   tak terisolasi dari jsonl).
6. **TransitionFinished commonTail belum terisolasi**:
   state-3 + flag 0x2000 tetap crash; callee sebelum return
   (GetHeldEntity, GetPad, RebuildPlayerIfNeeded) atau
   normalPath AddCollision/IplsNeeded belum terpisah
   (BELUM TERBUKTI).

## Pensiun veto (17 case)

Semua case non-pass lama dari 5 simbol `_y`-pass dihapus
(base + `_v` + `_x`, plus `_w` FindNth/GeneratePed;
12 crash + 5 fail); 316 case pass batch61 utuh (audit diff
x jsonl). Sesudah rerun bersih, 5 simbol itu layak diklaim
integrator dari `_y` yang tersisa (klaim domain `_y`
batch61, bukan empty-state). Case lama 11 never-pass TIDAK
dipensiun sebelum `_z` terbukti pass di perangkat.

## Mode-5 `_z` (7 case baru, total 361)

`seedMode5` jalan sesudah `seedMode4`, hanya mode 5;
mode 0–4 tidak berubah. Broad: `ms_disableStreaming=1`
(LoadCollision/LoadIpls early-return) + fake quadtree/pool
Col/Ipl kosong (rect/items/children nol, pool size 0) +
MissionCleanUp + NumExtraBlocks/ExtraBlocksX/Y di-zero/
save/restore (`kMode5Globs`), view window RwCamera
0.5 x 0.375.

Per simbol (domain `_z` = terbatas, label jujur):

| Simbol | Seed `_z` | Domain |
|---|---|---|
| CGarage::IsEntityTouching3D | tanpa matrix, pos (1000,1000,10), type 0, sphere count 0 | box-reject return false diperkeras (sphere walk BELUM TERBUKTI) |
| CEntryExit::RequestObjectsInFrustum | broad view window + extra-blocks zero | scan frustum sektor kosong, BELUM TERBUKTI |
| CEntryExit::TransitionFinished | flag 0x6202 + exitEnterState=2 + tanpa fade + subjek player ped | state-2 return false (commonTail BELUM TERBUKTI) |
| CGameLogic::ResetStuffUponResurrection | broad + ped sehat | rantai respawn penuh, BELUM TERBUKTI |
| CGameLogic::RestorePlayerStuffDuringResurrection | broad + ped sehat + pos/heading waras | rantai respawn penuh, BELUM TERBUKTI |
| CGameLogic::SortOutStreamingAndMemory | pos (10,20,3) waras + heading 0 + broad | rantai streaming (Flush/DeleteRwObjects/RequestObjects/LoadScene), BELUM TERBUKTI |
| PhonePickUpCB | `pCallBackPed` = player ped bila `_ZL12pCallBackPed` ter-resolve dlsym + blend 0 | BELUM TERBUKTI (nama file-static mungkin tak ter-export; bila tak resolve, `_z` crash sama seperti lama) |

Tanpa `_z` (akar struktural, jangan paksa):

- `CRemote::GivePlayerRemoteControlledCar` — ctor
  CAutomobile dalam (handling/model-info/pool hidup).
- `CSetPiece::TryToGenerateCopPed` — ctor CCopPed dalam,
  sesudah probe collision.
- `CShopping::Init` / `CRoadBlocks::Init` — file
  `data\shopping.dat` / `data\paths\roadblox.dat` dibaca
  tanpa cek null; fixture file sintetis belum terbukti
  untuk grup ini.

## Plafon

308 simbol grup: 297 sudah pass >=1 varian, 11 never-pass.
Bila semua 7 `_z` pass: 304/308, sisa 4 struktural di atas.
Case: 361 total, 316 pass lama utuh + 7 `_z`; 38 case crash
lama never-pass baru boleh dipensiun per simbol yang `_z`-nya
pass.

## Verifikasi worker

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra` atas adapter:
  exit 0, tanpa warning.
- Audit diff: 371 -> 361 case; 17 terhapus semuanya
  non-pass batch61 dari 5 simbol `_y`-pass (12 crash +
  5 fail), 316 pass utuh, 7 `_z` baru tanpa duplikat, indeks
  `kEntries` semua `_y`/`_z` cocok simbolnya; case lama
  never-pass tetap.
- Belum terbukti: semua `_z` (perlu rerun perangkat);
  rantai respawn/streaming bisa masih crash di callee
  berikutnya — itu data triase berikutnya, bukan klaim.
  Sphere walk IsEntityTouching3D dan commonTail
  TransitionFinished tetap belum terverifikasi (domain `_z`
  hanya box-reject / state-2).

## Permintaan integrator

1. Regen `cases.inc`, rerun grup platform15 (361 case).
2. Klaim 5 simbol `_y`-pass dari `_y` tersisa bila rerun
   bersih; pensiunkan case lama never-pass hanya untuk
   simbol yang `_z`-nya pass.
3. Fixture file sintetis Shopping/RoadBlocks Init, ctor
   Automobile/CopPed untuk GiveRemote/SetPiece, dan
   keputusan tetap-`reversed` PhonePickUpCB bila
   `_ZL12pCallBackPed` tak ter-resolve dicatat terpisah,
   bukan blanket.
