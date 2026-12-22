# Batch67 PLATFORM — pensiun veto `_ad` + mode-10 `_ae` re-seed orig kedua sisi

Basis: HEAD `a91f7cb`, hasil batch66
`~/workspace/gtasa-results/2026-12-22-batch66/platform15.jsonl`
(320 pass / 60 crash / 0 fail, 380 case; TERAMATI hitung
ulang jsonl). Edit hanya
`device-test/native/tests/test_wave15_platform.cpp` + file
ini. Tidak ada edit source, commit, perangkat, atau file
bersama. `cases.inc` regen + rerun A/B + klaim verified =
integrator.

## Triase batch66

Ketiga `_ad` pass (TransitionFinished fading,
CShopping::Init, CRoadBlocks::Init). 60 crash = 12 varian
lama 3 simbol `_ad`-pass + 48 varian 7 never-pass:
IsEntityTouching3D (9), RequestObjectsInFrustum (9),
ResetStuffUponResurrection (8),
RestorePlayerStuffDuringResurrection (8),
SortOutStreamingAndMemory (8), TryToGenerateCopPed (3),
GivePlayerRemoteControlledCar (3). 308 simbol grup:
301 pass >=1 varian, 7 never-pass.

Pensiun veto (permintaan integrator batch66, kini terbukti
`_ad` pass): 12 case crash lama dihapus —
Shopping/RoadBlocks Init base+`_v`, TransitionFinished
base/`_v`/`_x`/`_y`/`_z`/`_aa`/`_ab`/`_ac`. `_ad`
dipertahankan.

## Akar baru

TERAMATI dari adapter: sesudah sisi orig,
`Globals::restore()` memulihkan blok orig
(Players/Pads/TheCamera/TheText/AudioEngine/FrontEnd/HID)
ke nilai hidupnya, lalu `install()` sisi rev hanya
men-seed salinan rev. `seedMode7/8` juga hanya men-seed
statik orig di side 0. Padahal callee rev yang tidak
terdefinisi di libdtrev terikat ke fungsi orig
(framework.h: simbol terdefinisi berprefix `rev_`), jadi
di sisi rev callee orig membaca global orig yang sudah
dipulihkan: Players live (pPed bukan fixture — lane
`GetPlayerInfoForThisPlayerPed` mengembalikan nullptr
lalu `info+0x18B` dideref di Restore), TheCamera live
(RwCamera/target bukan fixture), sektor/list live hasil
mutasi sisi orig, modelInfoPtrs lane basi. INFERENSI akar
crash 7 never-pass; cocok dengan IsEntityTouching3D yang
lane uniknya hanya `ms_modelInfoPtrs[modelIndex]` langsung
(Garage.cpp) dan tetap crash meski box-reject, serta
rantai frustum/respawn/ctor yang semuanya lewat callee
orig. Lane seed broad mode3–8 tidak pernah menyentuh
asimetri restore ini.

## Mode-10 `_ae` (7 case baru, total 375)

`seedMode10` jalan sesudah `seedMode9`, hanya mode 10;
mode 0–9 tidak berubah. Re-seed state orig di KEDUA sisi:

- Blok Globals kedua salinan ptr (Players pPed=fixture
  ped + wanted/clothes/MaxHealth, Pads/TheText/AudioEngine/
  FrontEnd/HID nol, TheCamera nol + matrix/RwCamera fake/
  Cams[0] target=ped) + slot timer/clock/focus kedua
  salinan.
- Statik orig via base `dladdr` pada fungsi entry sendiri
  (pola save batch26; bukan anchor TheCamera, bukan
  `origAtFn` yang hanya menerima alamat ledger fungsi):
  blok sektor/repeat/LOD/MissionCleanUp/visible-list/
  stack/stats/weapon-slots nol, Players image, scalar/ptr
  lane mode7+8, streaming info pattern (REQUESTED +
  LOADED 280–284/400/596–599) + sentinel heads +
  `ms_disableStreaming=1`, quad/pool Col/Ipl, renderQueue,
  audio volumes/bank-loader, zona nol, anim assoc groups
  192 + ClumpOffset 0x40. Semua disimpan sebelum entry dan
  dipulihkan sesudahnya (termasuk modelInfoPtrs[0..1023]).
- 17 pool kosong (stride mode7+8, 32 slot bebas) terikat
  via glob kedua sisi + alamat orig + slot pool Globals
  (ped/vehicle/object/dummy = indeks 3/4/6/7).
- `ms_modelInfoPtrs[0..1023]` = model-info fixture
  (vtable pengembali col-model, sphere count 1) di array
  orig dan kedua salinan glob.

| Simbol | Seed `_ae` tambahan | Domain |
|---|---|---|
| CGarage::IsEntityTouching3D | entitas jauh di luar box, matrix hadir, type 2, model 400 | box-reject return false (sphere walk BELUM TERBUKTI) |
| CEntryExit::RequestObjectsInFrustum | spawnPoint=`this` kedua sisi + orig, RwCamera window 0.5/0.375 farClip 50 | frustum scan sektor kosong |
| CGameLogic::ResetStuffUponResurrection | ped sehat, vehicle/fire null, intelligence nol | rantai respawn penuh state kosong |
| CGameLogic::RestorePlayerStuffDuringResurrection | ped fixture, pos (10,20,3), heading 0 | idem |
| CGameLogic::SortOutStreamingAndMemory | pos (10,20,3), Players[0] null kedua sisi + orig | streaming/memory state kosong |
| CSetPiece::TryToGenerateCopPed | koors (10,-20), info cop LOADED | probe kosong → ctor CopPed (BELUM TERBUKTI) |
| CRemote::GivePlayerRemoteControlledCar | pos (10,20,3) heading 0, modelId 400 LOADED, pRemoteVehicle null | ctor Automobile model 400 (BELUM TERBUKTI) |

## Plafon

Bila semua 7 `_ae` pass: 308/308 simbol pass >=1 varian;
case lama 7 simbol itu (48 crash) boleh dipensiun per
simbol yang `_ae`-nya pass. Case kini 375
(380 − 12 pensiun + 7 `_ae`); 320 pass batch66 utuh.

## Verifikasi worker

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra` atas adapter:
  exit 0, tanpa warning.
- Audit diff x jsonl batch66: 380 → 375 case; 320 pass
  utuh, yang hilang tepat 12 crash pensiun di atas, 7 `_ae`
  baru tanpa duplikat, indeks `kEntries` `_ae` sama dengan
  simbolnya (96/158/169/171/173/191/234).
- Belum terbukti: semua `_ae` (perlu rerun perangkat);
  apakah asimetri restore memang akar crash (INFERENSI);
  callee berikutnya di rantai ctor Automobile/CopPed dan
  respawn sesudah lane ini; sphere walk IsEntityTouching3D.

## Permintaan integrator

1. Regen `cases.inc`, rerun grup platform15 (375 case).
2. Pensiunkan case lama never-pass hanya untuk simbol yang
   `_ae`-nya pass; klaim verified hanya dari rerun bersih.
3. Bila `_ae` masih crash, breadcrumb `[plat15] orig/rev`
   di stderr membedakan sisi crash untuk triase berikutnya
   (orig = fixture belum cukup, rev = asimetri lain).
