# Batch65 PLATFORM — platform15: mode-8 `_ac` 6, pensiun veto 4

Basis: HEAD `5343bed`, hasil batch64
`~/workspace/gtasa-results/2026-12-22-batch64/platform15.jsonl`
(317 pass / 58 crash / 0 fail, 375 case; TERAMATI hitung
ulang jsonl). Edit hanya
`device-test/native/tests/test_wave15_platform.cpp` + file
ini. Tidak ada edit source, commit, perangkat, atau file
bersama. `cases.inc` regen + rerun A/B + klaim verified =
integrator.

## Triase 52 → 58

Bukan regresi: 316 pass lama utuh + PhonePickUpCB `_ab`
pass = 317; 52 crash lama tetap + 6 `_ab` lain crash = 58.
`_ab` Phone pass membuktikan jalur seed orig by-address
(anchor TheCamera 0xBBA8D0) jalan dan akar pCallBackPed
file-static benar. 10 simbol belum pernah pass: 6 `_ab`
crash (IsEntityTouching3D, RequestObjectsInFrustum,
TransitionFinished, ResetStuffUponResurrection,
RestorePlayerStuffDuringResurrection,
SortOutStreamingAndMemory) + GivePlayerRemoteControlledCar
+ TryToGenerateCopPed (ctor Automobile/CopPed dalam) +
CShopping::Init + CRoadBlocks::Init (file
`data\shopping.dat` / `data\paths\roadblox.dat`).

Akar mode-8 (INFERENSI dari pola Phone, bukan terbukti per
lane): lane lain di rantai keenam simbol masih glob-only.
Bila namanya tidak di dynsym orig, alias fallback adapter
(`p[0]=p[1]`) men-seed salinan rev dua kali dan orig tetap
membaca state hidupnya, sementara rev jalan di state
kosong. Lane glob-only TERAMATI dari adapter: pool
ped/vehicle/object/dummy (install, storage = arg buffer)
+ task (seedMode3); Players/PlayerInFocus; ms_aSectors
(targeted) tanpa ms_aRepeatSectors/ms_aLodPtrLists/
ms_nCurrentScanCode; ms_aInfoForModel + list heads +
ms_pArrayBase + ms_disableStreaming (mode-5); quad/pool
ColStore/IplStore; MissionCleanUp; NumExtraBlocks/X/Y;
currArea; SkipState/GameState/TimeOfLastEvent; statik
CRenderer (ms_vecCameraPosition/ms_fFarClipPlane/
m_loadingPriority); statik CEntryExitManager (mp_QuadTree/
mp_Active/mp_poolEntryExits/visible list/stack/posn/
numVisible/oldArea/bDisabled) + ms_pDoor/ms_bWarping;
StatTypesInt/Float; SavedWeaponSlots; renderQueue;
m_pAudioEventVolumes; AEAudioHardware+0xB78. Khusus
IsEntityTouching3D: jalur rev-nya pendek (radius +
box-reject), jadi lane tersisa adalah modelInfoPtrs[400]
(sudah by-address di `_ab`) atau panggilan virtual pada
model info yang vtable-nya fakeSlot perekam (return void,
rax sampah bila caller mengharapkan pointer).

## Pensiun veto (4 case)

PhonePickUpCB `_ab` pass, jadi 4 case crash lamanya
dipensiun: `plat15_37_freeosw_6` (base), `_v`, `_z`, `_aa`.
`_ab` dipertahankan. Case lama 6 simbol `_ac` tidak
dipensiun sebelum `_ac` pass.

## Mode-8 `_ac` (6 case baru, total 377)

`seedMode8` jalan sesudah `seedMode7`, hanya mode 8;
mode 0–7 tidak berubah. Broad: 5 pool kosong 64 slot
(ped 0x9C8, vehicle 0xC68, object 0x220, task 0xA8;
dummy 0x100 BELUM TERBUKTI) di-seed rev via glob + orig
by-address 0xBC3BB8..0xBC3BE8; blok orig by-address
di-zero dengan save/restore (sektor 0xBDCB20 0x38400,
repeat 0xC14F20, LOD 0xC16720, MissionCleanUp 0x9F5C70,
visible list/stack EntryExitManager, StatTypesInt/Float,
SavedWeaponSlots 0x982278), Players orig disalin dari
image ter-seed (0xBDC738) + PlayerInFocus 0, pola
ms_aInfoForModel targeted (semua REQUESTED + sentinel
heads) ditulis ke orig 0x8F2184 + heads 0x9729B8.. +
ms_pArrayBase 0x8F2178 + ms_disableStreaming 0x8F2180 = 1,
quad/pool ColStore orig by-address (0x9760A0/0x976090;
alamat IplStore BELUM TERBUKTI, tetap glob mode-5),
extra blocks/currArea/SkipState/GameState/TimeOfLastEvent/
statik Renderer + EntryExitManager di-zero by-address,
renderQueue + lane audio fake by-address. Semua nilai
orig disimpan sebelum entry dan dipulihkan sesudahnya.

Per simbol (domain `_ac` = terbatas, label jujur):

| Simbol | Seed `_ac` | Domain |
|---|---|---|
| CGarage::IsEntityTouching3D | vtable model-info sendiri (semua slot mengembalikan col model) + m_numRefs 1/txd -1/dynamic -1 + sphere count 0 + tanpa matrix + type 0 + box-reject `_ab` | box-reject return false (sphere walk BELUM TERBUKTI) |
| CEntryExit::RequestObjectsInFrustum | broad (sektor/repeat/extra-block/scanCode orig nol) + spawn copy identik + far clip 50 | scan frustum sektor kosong, BELUM TERBUKTI |
| CEntryExit::TransitionFinished | broad + ped tanpa vehicle/inVehicle + fading 0, state-2 `_ab` | state-2 return false (commonTail BELUM TERBUKTI) |
| CGameLogic::ResetStuffUponResurrection | broad + Players orig = image ter-seed + ped sehat + wanted/clothes nol | rantai respawn penuh, BELUM TERBUKTI |
| CGameLogic::RestorePlayerStuffDuringResurrection | sama + pos/heading waras | rantai respawn penuh, BELUM TERBUKTI |
| CGameLogic::SortOutStreamingAndMemory | broad + Players[0] null di orig juga + pos/heading waras | rantai streaming tanpa ManageAllPopulation, BELUM TERBUKTI |

Tanpa `_ac` (akar struktural, jangan paksa):
GivePlayerRemoteControlledCar (ctor CAutomobile dalam),
TryToGenerateCopPed (ctor CCopPed dalam), CShopping::Init
/ CRoadBlocks::Init (file tanpa cek null; fixture file
sintetis belum terbukti untuk grup ini).

## Plafon

308 simbol grup: 298 sudah pass >=1 varian (297 + Phone),
10 never-pass. Bila semua 6 `_ac` pass: 304/308, sisa 4
struktural di atas. Case: 377 total (375 − 4 veto + 6
`_ac`); 44 case crash lama 6 simbol `_ac` baru boleh
dipensiun per simbol yang `_ac`-nya pass.

## Verifikasi worker

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra` atas adapter:
  exit 0, tanpa warning.
- Audit diff x jsonl batch64: 375 → 377 case; terhapus
  hanya 4 case crash PhonePickUpCB, 317 pass utuh, 6 `_ac`
  baru tanpa duplikat, indeks `kEntries` `_ac` sama dengan
  `_ab` simbolnya (96/158/159/169/171/173).
- Belum terbukti: semua `_ac` (perlu rerun perangkat);
  lane glob-only mana yang benar-benar tak di dynsym orig
  belum terverifikasi per lane — mode-8 men-seed semuanya
  by-address, jadi `_ac` pass tidak membuktikan lane
  tunggal. Stride dummy pool, alamat quad/pool IplStore,
  dan apakah orig IsEntityTouching3D memanggil virtual
  model-info tetap BELUM TERBUKTI. Rantai respawn/streaming
  bisa masih crash di callee berikutnya — itu data triase
  berikutnya, bukan klaim.

## Permintaan integrator

1. Regen `cases.inc`, rerun grup platform15 (377 case).
2. Pensiunkan case lama never-pass hanya untuk simbol yang
   `_ac`-nya pass; klaim verified hanya dari rerun bersih
   (PhonePickUpCB `_ab` termasuk).
3. Fixture file sintetis Shopping/RoadBlocks Init dan ctor
   Automobile/CopPed untuk GiveRemote/SetPiece dicatat
   terpisah, bukan blanket.
