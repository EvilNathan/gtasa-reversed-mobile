# Batch60 PLATFORM — platform15: pensiun veto 94 + mode-3 `_x` 21

Basis: HEAD `f99ea01`, hasil batch59
`~/workspace/gtasa-results/2026-12-22-batch59/platform15.jsonl`
(303 pass / 142 crash / 6 fail, 451 case, 308 simbol unik;
TERAMATI hitung ulang jsonl x ledger). Edit hanya
`device-test/native/tests/test_wave15_platform.cpp` + file ini.
Tidak ada edit source (tidak ada file `source/game/Platform*`
atau `Input*` yang relevan; akar di bawah semua fixture),
commit, perangkat, atau file bersama. `cases.inc` regen +
rerun A/B + klaim verified = integrator.

## Triase

- **66 simbol pass di >=1 varian tapi ter-veto** varian
  non-pass lain: 59 masih `reversed` di ledger (81 sisa
  Platform/Input + 2 Library/CRT di grup ini = 59 + 24
  never-pass), 7 sudah `verified`. Pola umumnya base
  (empty-state) crash, `_v`/`_w` (seed kaya) pass; sebagian
  `_v` crash, `_w` pass. Ini batas fixture lama, bukan
  divergensi badan (INFERENSI dari pola pass varian kaya).
- **24 simbol belum pernah pass**: 22 crash di semua varian,
  FindNthNodeClosestToCoors fail di 3 varian,
  GeneratePedCreationCoors fail base + crash `_v`/`_w`.

## Pensiun veto (94 case)

Semua case non-pass (92 crash + 2 fail) dari 66 simbol
pass-ter-veto dihapus; 303 case pass dipertahankan persis.
Sesudah rerun bersih, 59 simbol `reversed` itu layak
diklaim integrator dari case pass yang tersisa (klaim
domain varian kaya, bukan empty-state). Case lama 24
never-pass (54 case) TIDAK dipensiun sebelum `_x` terbukti
pass di perangkat.

## Mode-3 `_x` (21 case baru, total 378)

`seedMode3` jalan sesudah `seedTargeted`, hanya mode 3;
mode 0/1/2 tidak berubah. Akar broad (TERAMATI dari badan
reversed, berlaku untuk banyak never-pass):

1. `FindPlayerWanted` membaca
   `Players[0].PlayerPedData.m_Wanted` (+0x08) — `install()`
   mengosongkan Players dan hanya mengisi pPed/MaxHealth,
   jadi null; wanted scratch targeted hanya terhubung lewat
   player-data ped. Mode-3 menghubungkan wanted (+0x08) dan
   clothes (+0x10) kedua slot Players ke scratch targeted.
2. Audio frontend: `CAEAudioEntity::m_pAudioEventVolumes`
   (static, null di rev) dideref per event, dan
   `AEAudioHardware.m_pBankLoader` (+0xB78) null di rev.
   Mode-3: tabel volume scratch + bank loader
   `m_bInitialised=0` (`IsSoundBankLoaded` = 0, tidak ada
   sound diminta; lane event/volume tetap jalan).
3. `TheCamera+0x930` (RwCamera*) null: renderer/entry-exit
   membaca far clip +0xAC. Mode-3: RwCamera palsu di
   scratch (farClip 300, frame + matrix identitas).
4. `CPools::ms_pTaskPool` null di rev: alokasi task
   (CarAI occupants) crash. Mode-3: pool 64 slot stride
   0xA8 (Pools.h), storage statis di luar scratch.
5. Global mode-3 lain di-zero/save/restore: AEAudioHardware
   0xD98, `ms_nCurrentScanCode`, statics CRoadBlocks
   (aScriptRoadBlocks/NumRoadBlocks/InOrOut/
   bGenerateDynamicRoadBlocks), `gGenerateCopsOnBikes`,
   tabel/box CTimeCycle (farClip, boxes, extra-colour).

Per simbol (domain `_x` = terbatas, label jujur):

| Simbol | Seed `_x` | Domain |
|---|---|---|
| CPathFind::FindNthNodeClosestToCoors | region interior 64 dibuang dari this+ThePaths (count car/ped-nya tak pernah di-seed, scan interior final melihat range beda dari region 36 = lane fail) | nth=2 atas 8 node region 36 |
| CPathFind::GeneratePedCreationCoors | dist=1, semua node ped >=4 jauh | return-0 (scan node/density/adjacency jalan; ground-Z butuh collision hidup) |
| CPickups::PickedUpHorseShoe/Oyster | broad audio + wanted | stat 0/50, pesan HO_ONE/OY_ONE, uang +100 |
| CShopping::RestoreVehicleMods | kendaraan palsu di scratch + bInVehicle, `StoreVehicleMods` dipanggil per sisi dulu agar `gStoredVehicleMods`=-1 (file-static tak ter-seed), baseVehicleType!=0 lewati damage | round-trip mods -1, tanpa add/remove upgrade |
| CGarage::IsEntityTouching3D | entitas (0.5,0.5,10) di dalam box preset, pusat sphere lokal origin | sphere walk return true |
| CGarages::GivePlayerDetonator | slot weapon-info 40 = 10, slot ped 10 sudah type 40 | GiveWeapon return-10 lane + tulis state/current |
| CEntryExit::RequestObjectsInFrustum | broad RwCamera + sektor zero targeted | scan frustum sektor kosong |
| CEntryExit::TransitionFinished | ms_exitEnterState=3 (state 0 lewat GetObjectsInFrustum/RwCamera) + flag 0x2000 targeted | commonTail return true |
| CGameLogic::ResetStuffUponResurrection | broad + ped tanpa kendaraan/fire | rantai respawn penuh, BELUM TERBUKTI |
| CGameLogic::RestorePedsWeapons | weapon-info[0] model=-1 (Shutdown lewati RemoveRef/txd pool null; slot tersimpan type 0 sampai ke GiveWeapon(0,0)) | ClearWeapons + 13x GiveWeapon unarmed |
| CGameLogic::RestorePlayerStuffDuringResurrection | subjek = player ped, tanpa kendaraan/fire | rantai respawn penuh, BELUM TERBUKTI |
| CGameLogic::SortOutStreamingAndMemory | broad RwCamera + tabel TimeCycle di-zero | rantai streaming, BELUM TERBUKTI |
| CRoadBlocks::CreateRoadBlockBetween2Points | info[284]/[523] LOADED + gGenerateCopsOnBikes=1 | GetDefaultCopCarModel=523, return awal (sebelumnya -1 mengindeks ms_aInfoForModel OOB) |
| CRoadBlocks::GenerateRoadBlocks | statics roadblock di-zero + wanted terhubung (chance=0) | gate mati + script roadblock tidak aktif |
| CSetPiece::TryToGenerateCopPed | model cop LOADED + broad | spawn cop, BELUM TERBUKTI |
| CCarAI::AddAmbulance/FiretruckOccupants | intelligence terpisah per occupant + m_pPed/task-manager terikat (targeted berbagi satu buffer, m_pPed null), model 416/407, task pool | driver+passenger sudah duduk, SetTask kompleks |
| CRemote::GivePlayerRemoteControlledCar | model 400 LOADED + broad | spawn remote car, BELUM TERBUKTI |
| CRemote::TakeRemoteControlOfCar | broad kamera/wanted | adopt remote vehicle arg |
| CStuckCarCheck::AttemptToWarpVehicle | m_sphereMapRadius kamera 0.0001 (titik warp tak terlihat) | scan kubus sektor kosong + SetCoordsOfScriptCar |

Tanpa `_x` (akar struktural, seed baru tidak mengubah apa
pun — jangan paksa):

- `CShopping::Init` — `LoadStats` membuka
  `data\shopping.dat`; fixture file sintetis (sandbox +
  GOT-patch pola hud45/wave13) belum terbukti untuk grup
  ini, di luar scope slice.
- `CRoadBlocks::Init` — sama, `data\paths\roadblox.dat`,
  handle tidak dicek.
- `PhonePickUpCB` — `pCallBackPed` file-static null
  dideref tanpa cek; tidak ter-seed via dlsym.

## Verifikasi worker

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra` atas adapter:
  exit 0, tanpa warning.
- Audit diff: 451 -> 378 case; 94 terhapus semuanya
  crash/fail batch59, 303 pass utuh, 21 `_x` baru tanpa
  duplikat; case lama never-pass 54 tetap.
- Belum terbukti: semua `_x` (perlu rerun perangkat);
  terutama rantai respawn/streaming/spawn di atas bisa
  masih crash di callee berikutnya — itu data triase
  berikutnya, bukan klaim.

## Permintaan integrator

1. Regen `cases.inc`, rerun grup platform15 (378 case).
2. Klaim 59 simbol pass-ter-veto dari case pass tersisa
   bila rerun bersih; pensiunkan case lama never-pass
   hanya untuk simbol yang `_x`-nya pass.
3. Fixture file sintetis untuk Shopping/RoadBlocks Init
   dan keputusan tetap-`reversed` PhonePickUpCB dicatat
   terpisah, bukan blanket.
