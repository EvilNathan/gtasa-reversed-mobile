# Batch63 PLATFORM — platform15: mode-6 `_aa` 7, pensiun veto 0

Basis: HEAD `88871f5`, hasil batch62
`~/workspace/gtasa-results/2026-12-22-batch62/platform15.jsonl`
(316 pass / 45 crash / 0 fail, 361 case, 308 simbol unik,
297 simbol pass di >=1 varian; TERAMATI hitung ulang jsonl).
Edit hanya `device-test/native/tests/test_wave15_platform.cpp`
+ file ini. Tidak ada edit source (akar di bawah semua
fixture/adapter), commit, perangkat, atau file bersama.
`cases.inc` regen + rerun A/B + klaim verified = integrator.

## Triase

- **Ketujuh `_z` batch62 crash**: IsEntityTouching3D,
  RequestObjectsInFrustum, TransitionFinished,
  ResetStuffUponResurrection,
  RestorePlayerStuffDuringResurrection,
  SortOutStreamingAndMemory, PhonePickUpCB. 45 crash =
  38 case lama 11 never-pass + 7 `_z`; 316 pass utuh.
- **11 simbol belum pernah pass** tidak berubah: 7 di atas +
  GivePlayerRemoteControlledCar + TryToGenerateCopPed
  (ctor Automobile/CopPed dalam) + CShopping::Init +
  CRoadBlocks::Init (file `data\shopping.dat` /
  `data\paths\roadblox.dat`, OS_FileRead tanpa cek null).

Akar baru TERAMATI dari badan reversed / adapter:

1. **TransitionFinished `_z` menimpa `this`**: entry
   `hasThis=1`, jadi arg ped adalah `iargs[1]`, tetapi
   seedMode5 menulis `iargs[0]=ped`. Badan berjalan dengan
   `this`=player ped (flags terbaca dari lane model ped,
   jalur normal masuk commonTail), bukan lane state-2 yang
   dimaksud. Bug adapter murni.
2. **Pool building/colModel/event/intelligence/ptrNode/
   entryInfo tak pernah di-seed**: adapter hanya men-seed
   pool ped/vehicle/object/dummy/task. `LoadScene` ->
   RequestBigBuildings dan `RemoveBuildingsNotInArea`
   (rantai SortOut/Reset/Restore) berjalan di
   `CPools::ms_pBuildingPool` tanpa cek null (null rev,
   hidup orig); alokasi task/event menyentuh pool lain
   yang sama. Slot 0 pool install juga terisi arg buffer,
   jadi scan pool berjalan di atasnya sebagai entitas hidup
   (ManageAllPopulation object/dummy).
3. **BlendAnimation tanpa tabel grup animasi**:
   `CAnimManager::ms_aAnimAssocGroups` null di rev (hidup
   orig) dideref GetAnimAssociation/CopyAnimation, dan
   clump data dibaca di `clump+ClumpOffset` (BSS 0 di rev,
   offset plugin hidup di orig). Lane PhonePickUpCB dan
   RestartNonPartialAnims di rantai Restore/Reset.
4. **Hitungan zona CTheZones divergen**: TotalNumberOf
   MapZones/NavigationZones/ZoneInfos hidup di orig, nol
   di rev, jadi GetLevelFromPosition/GetZoneInfo di
   LoadScene mengambil lane level/zona berbeda per sisi.
5. **IsEntityTouching3D `_z` meninggalkan lane terbukti**:
   `_w` EntityHasASphereWayOutsideGarage pass dengan
   matrix ada + type 2 + special col model -1 + sphere
   count 1 (GetColModel/sphere walk terbukti), sedangkan
   `_z` memakai tanpa matrix + type 0 + sphere count 0.
   Sisi crash `_z` tak terisolasi dari jsonl (INFERENSI
   lane mana yang crash; `_aa` kembali ke lane `_w`).
6. **PhonePickUpCB blend lane salah offset**: seedMode5
   menulis blend amount di assoc+0x10; lane aslinya +0x30
   (CAnimBlendAssociation.h). Nilai di +0x30 kebetulan nol
   dari seedArg, jadi ini bukan akar crash terbukti, hanya
   diperbaiki di `_aa` (BELUM TERBUKTI apakah
   `_ZL12pCallBackPed` dan `ClumpOffset` ter-resolve di
   sisi orig; bila tidak, alias adapter men-seed rev saja
   dan `_aa` crash seperti lama).

## Pensiun veto (0 case)

Tidak ada `_z` yang pass, jadi tidak ada case non-pass yang
boleh dipensiun batch ini: 361 case lama utuh (audit diff x
jsonl: 0 terhapus, 316 pass utuh). Case lama 11 never-pass
baru boleh dipensiun per simbol yang `_aa`-nya pass.

## Mode-6 `_aa` (7 case baru, total 368)

`seedMode6` jalan sesudah `seedMode5`, hanya mode 6;
mode 0–5 tidak berubah. Broad: fake pool kosong 64 slot
bebas untuk building/colModel/event/pedIntelligence/
ptrNodeSingle/ptrNodeDouble/entryInfo (`kMode6Globs`
save/zero/restore) + flag pool install semua bebas, fake
assoc group ANIM_STD_PED (16 static association stride
0x20 di atas satu hierarchy runCompressed+totalTime,
numNodes 0) + `ClumpOffset=0x40` dengan clump-data list
kosong di RwObject ped + motionAnimGroup 0, hitungan zona
CTheZones di-zero, matrix kamera identitas di titik spawn.

Per simbol (domain `_aa` = terbatas, label jujur):

| Simbol | Seed `_aa` | Domain |
|---|---|---|
| CGarage::IsEntityTouching3D | lane `_w` terbukti (matrix identitas jauh, type 2, special -1, sphere count 1), model-info/col-model/col-data di-seed ulang terakhir | box-reject return false (sphere walk di dalam box BELUM TERBUKTI untuk simbol ini) |
| CEntryExit::RequestObjectsInFrustum | spawn point = `this`, spawnrot 0, areacode 0, far clip 50, view window mode-5 | scan frustum sektor kosong, BELUM TERBUKTI |
| CEntryExit::TransitionFinished | fix `iargs[1]=ped`, flag 0x6202 + exitEnterState=2 + tanpa fade | state-2 return false (commonTail BELUM TERBUKTI) |
| CGameLogic::ResetStuffUponResurrection | broad + ped sehat | rantai respawn penuh, BELUM TERBUKTI |
| CGameLogic::RestorePlayerStuffDuringResurrection | broad + ped sehat + pos/heading waras | rantai respawn penuh, BELUM TERBUKTI |
| CGameLogic::SortOutStreamingAndMemory | pos waras + heading 0 + broad + Players[0]=null | rantai streaming tanpa ManageAllPopulation (lane populasi BELUM TERBUKTI) |
| PhonePickUpCB | `pCallBackPed` = player ped bila ter-resolve + blend +0x30 = 0 + hierarchy fake + phone quiet tanpa pesan | BELUM TERBUKTI (resolusi nama file-static/ClumpOffset di orig) |

Tanpa `_aa` (akar struktural, jangan paksa):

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
Bila semua 7 `_aa` pass: 304/308, sisa 4 struktural di
atas. Case: 368 total, 361 case lama utuh + 7 `_aa`; 45
case crash lama never-pass baru boleh dipensiun per simbol
yang `_aa`-nya pass.

## Verifikasi worker

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra` atas adapter:
  exit 0, tanpa warning.
- Audit diff: 361 -> 368 case; 0 terhapus, 316 pass utuh,
  7 `_aa` baru tanpa duplikat, indeks `kEntries` semua
  `_aa` cocok simbolnya; case lama never-pass tetap.
- Belum terbukti: semua `_aa` (perlu rerun perangkat);
  rantai respawn/streaming bisa masih crash di callee
  berikutnya — itu data triase berikutnya, bukan klaim.
  Sphere walk dalam box IsEntityTouching3D, commonTail
  TransitionFinished, lane ManageAllPopulation SortOut,
  dan resolusi `pCallBackPed`/`ClumpOffset` di orig tetap
  belum terverifikasi.

## Permintaan integrator

1. Regen `cases.inc`, rerun grup platform15 (368 case).
2. Pensiunkan case lama never-pass hanya untuk simbol yang
   `_aa`-nya pass; klaim verified hanya dari rerun bersih.
3. Fixture file sintetis Shopping/RoadBlocks Init, ctor
   Automobile/CopPed untuk GiveRemote/SetPiece, dan
   keputusan tetap-`reversed` PhonePickUpCB bila
   `_ZL12pCallBackPed`/`ClumpOffset` tak ter-resolve di
   orig dicatat terpisah, bukan blanket.
