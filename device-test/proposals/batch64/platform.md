# Batch64 PLATFORM — platform15: mode-7 `_ab` 7, pensiun veto 0

Basis: HEAD `acce3f9`, hasil batch63
`~/workspace/gtasa-results/2026-12-22-batch63/platform15.jsonl`
(316 pass / 52 crash / 0 fail, 368 case; TERAMATI hitung
ulang jsonl). Edit hanya
`device-test/native/tests/test_wave15_platform.cpp` + file
ini. Tidak ada edit source, commit, perangkat, atau file
bersama. `cases.inc` regen + rerun A/B + klaim verified =
integrator.

## Triase regresi 45 → 52

Bukan regresi case lama: 316 pass utuh, 45 crash lama tetap
crash, dan ketujuh `_aa` baru batch63 crash (IsEntity
Touching3D, RequestObjectsInFrustum, TransitionFinished,
ResetStuffUponResurrection,
RestorePlayerStuffDuringResurrection,
SortOutStreamingAndMemory, PhonePickUpCB). 11 simbol belum
pernah pass tidak berubah: 7 di atas +
GivePlayerRemoteControlledCar + TryToGenerateCopPed (ctor
Automobile/CopPed dalam) + CShopping::Init +
CRoadBlocks::Init (file `data\shopping.dat` /
`data\paths\roadblox.dat`).

Akar baru TERAMATI dari badan reversed / adapter:

1. **Nama building pool mode-6 salah panjang mangling**:
   `_ZN6CPools15ms_pBuildingPoolE` — nama
   `ms_pBuildingPool` 16 karakter (Pools.h, asm label
   Streaming.cpp `16ms_pBuildingPool`), jadi glob tak pernah
   resolve di kedua sisi dan building pool tak pernah
   ter-seed; LoadScene/RemoveBuildingsNotInArea tetap
   menderef pool null di rev. Ini akar pasti untuk lane
   streaming/respawn `_aa`, bukan sekadar belum terbukti.
2. **5 pool tak pernah di-seed + stride salah**: point/
   patrol/node route, task allocator, ped attractor tidak
   ada di mode mana pun; storage mode-6 stride 0x100 padahal
   CPedIntelligence 0x440 (VALIDATE_SIZE), jadi alokasi
   intelligence menimpa slot berikutnya.
3. **`pCallBackPed` orig tak ter-seed**: file-static
   (`_ZL12pCallBackPed`, 0x990AF8, PhonesFree.cpp) tidak di
   dynsym orig; alias fallback adapter menulis storage rev
   saja, badan orig menderef static null-nya sendiri di
   SetMoveState sebelum BlendAnimation. Pola sama berisiko
   untuk lane orig lain yang glob-nya hanya resolve di rev
   (ClumpOffset 0xBA962C, ms_aAnimAssocGroups 0xBA88A8,
   ms_spawnPoint 0x981F58, ms_exitEnterState 0x982090,
   hitungan zona, ms_modelInfoPtrs[400]) — BELUM TERBUKTI
   mana yang benar-benar tak di dynsym, jadi mode-7
   men-seed orig by-address semuanya (anchor TheCamera
   0xBBA8D0, pola wave36) dengan save/restore.
4. **Assoc array mode-6 terlalu kecil**: 16 static
   association, padahal ANIM_STD_PHONE_TALK = 147
   (AnimManager.h) dan GetAnimation(animId) unchecked;
   `m_pAnimBlock` grup juga null. Lane PhonePickUpCB blend
   kedua (blend amount 0 di `_aa`, jadi belum terpicu) dan
   RestartNonPartialAnims.
5. **OOB adapter di seedEntity**: wanted ditulis di
   `scratch+0x1800` (memset 0x400) padahal `playerScratch`
   hanya 0x1000/sisi — tiap install sisi 1 menulis 0x400
   byte nol ke BSS sesudah `g_glob`. TERAMATI dari ukuran;
   apakah ini akar crash `_aa` INFERENSI (isi BSS sebelah
   tak diketahui), tapi fix-nya wajib: `playerScratch`
   diperbesar 0x2000/sisi (satu-satunya perubahan yang
   menyentuh mode lama; lane yang terbaca badan tidak
   berubah, hanya korupsi BSS yang hilang).

## Pensiun veto (0 case)

Tidak ada `_aa` yang pass, jadi tidak ada case non-pass yang
boleh dipensiun batch ini: 368 case lama utuh (audit diff x
jsonl: 0 terhapus, 316 pass utuh). Case lama 11 never-pass
baru boleh dipensiun per simbol yang `_ab`-nya pass.

## Mode-7 `_ab` (7 case baru, total 375)

`seedMode7` jalan sesudah `seedMode6`, hanya mode 7;
mode 0–6 tidak berubah selain fix OOB di atas. Broad:
12 pool kosong 64 slot stride-benar (ptrSingle 0x10,
ptrDouble 0x18, entryInfo 0x28, building 0x60, colModel
0x38, event 88, pedIntelligence 0x440, pedAttractor 236;
route/taskAllocator 0x100 BELUM TERBUKTI) di-seed rev via
glob + orig by-address 0xBC3BA0..0xBC3C20, assoc group
192 static association + fake anim block terikat +
hierarchy runCompressed/totalTime, ClumpOffset=0x40 +
clump-data list kosong, hitungan zona orig di-zero
by-address, intelligence ped di-zero + m_pPed terikat.
Semua nilai orig by-address disimpan sebelum entry dan
dipulihkan sesudahnya.

Per simbol (domain `_ab` = terbatas, label jujur):

| Simbol | Seed `_ab` | Domain |
|---|---|---|
| CGarage::IsEntityTouching3D | lane `_aa` + box garage di-seed ulang terakhir + modelInfoPtrs[400] orig by-address | box-reject return false (sphere walk di dalam box BELUM TERBUKTI) |
| CEntryExit::RequestObjectsInFrustum | ms_spawnPoint=this orig by-address + rev, spawnrot 0, areacode 0, far clip 50, view window | scan frustum sektor kosong, BELUM TERBUKTI |
| CEntryExit::TransitionFinished | ms_spawnPoint=this + exitEnterState=2 orig by-address, flag 0x6202, tanpa fade, intelligence nol | state-2 return false (commonTail BELUM TERBUKTI) |
| CGameLogic::ResetStuffUponResurrection | broad + ped sehat | rantai respawn penuh, BELUM TERBUKTI |
| CGameLogic::RestorePlayerStuffDuringResurrection | broad + ped sehat + pos/heading waras | rantai respawn penuh, BELUM TERBUKTI |
| CGameLogic::SortOutStreamingAndMemory | pos waras + heading 0 + broad + Players[0]=null | rantai streaming tanpa ManageAllPopulation (lane populasi BELUM TERBUKTI) |
| PhonePickUpCB | pCallBackPed orig by-address + rev, assoc 192, blend +0x30 = 0, phone quiet | BELUM TERBUKTI (BlendAnimation di fake assoc/clump) |

Tanpa `_ab` (akar struktural, jangan paksa):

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
Bila semua 7 `_ab` pass: 304/308, sisa 4 struktural di
atas. Case: 375 total, 368 case lama utuh + 7 `_ab`; 52
case crash lama never-pass baru boleh dipensiun per simbol
yang `_ab`-nya pass.

## Verifikasi worker

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra` atas adapter:
  exit 0, tanpa warning.
- Audit diff: 368 -> 375 case; 0 terhapus, 316 pass utuh,
  7 `_ab` baru tanpa duplikat, indeks `kEntries` semua
  `_ab` cocok simbolnya; case lama never-pass tetap.
  Baris terhapus di file slice hanya komentar mode-6 dan
  deklarasi `playerScratch` lama (fix OOB).
- Belum terbukti: semua `_ab` (perlu rerun perangkat);
  rantai respawn/streaming bisa masih crash di callee
  berikutnya — itu data triase berikutnya, bukan klaim.
  Sphere walk dalam box IsEntityTouching3D, commonTail
  TransitionFinished, lane ManageAllPopulation SortOut,
  stride route/taskAllocator, dan apakah anchor TheCamera
  resolve di orig tetap belum terverifikasi. Fix OOB
  playerScratch menyentuh semua mode: rerun harus
  mengonfirmasi 316 pass lama tidak regresi.

## Permintaan integrator

1. Regen `cases.inc`, rerun grup platform15 (375 case).
2. Pensiunkan case lama never-pass hanya untuk simbol yang
   `_ab`-nya pass; klaim verified hanya dari rerun bersih.
3. Fixture file sintetis Shopping/RoadBlocks Init dan ctor
   Automobile/CopPed untuk GiveRemote/SetPiece dicatat
   terpisah, bukan blanket.
