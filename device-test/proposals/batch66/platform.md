# Batch66 PLATFORM — mode-9 `_ad` 3: fading TransitionFinished + sandbox Init

Basis: HEAD `cbe3621`, hasil batch65
`~/workspace/gtasa-results/2026-12-22-batch65/platform15.jsonl`
(317 pass / 60 crash / 0 fail, 377 case; TERAMATI hitung
ulang jsonl). Edit hanya
`device-test/native/tests/test_wave15_platform.cpp` + file
ini. Tidak ada edit source, commit, perangkat, atau file
bersama. `cases.inc` regen + rerun A/B + klaim verified =
integrator.

## Triase batch65

317 pass utuh, keenam `_ac` crash. 60 crash = 54 case lama
10 simbol never-pass + 6 `_ac`. 10 never-pass: 6 `_ac`
(IsEntityTouching3D, RequestObjectsInFrustum,
TransitionFinished, ResetStuffUponResurrection,
RestorePlayerStuffDuringResurrection,
SortOutStreamingAndMemory) + GivePlayerRemoteControlledCar
+ TryToGenerateCopPed (ctor Automobile/CopPed dalam) +
CShopping::Init + CRoadBlocks::Init (file).

Akar baru TERAMATI dari badan reversed
(`source/game/Control/EntryExit.cpp` TransitionFinished):
state-2 dengan fading=0 TIDAK return false — ia set
exitEnterState=3 lalu masuk `commonTail()` (rantai
respawn/streaming penuh). Semua lane _z/_aa/_ab/_ac
men-seed TheCamera+0x57=0, jadi domain "state-2 return
false" di proposal batch62–65 salah baca. Jalur return
false yang benar: state-2 + `CCamera::GetFading()` true;
GetFading mengembalikan m_bFading TheCamera+0x57
(`Camera.h`/`Camera.cpp` TERAMATI).

Dua Init file: pola sandbox animation batch61 sudah
terbukti di grup lain (file fabrikasi di direktori
writable pertama, nama literal-backslash + slash,
ms_dirName/ms_rootDirName diarahkan ke sandbox, chdir;
tiap case forked child). Badan TERAMATI:
CShopping::Init → LoadStats membuka `data\shopping.dat`
tanpa cek null (FindSection → LoadLine(0) crash);
CRoadBlocks::Init membaca NumRoadBlocks + tabel 325 node
dari `data\paths\roadblox.dat` tanpa cek null.

## Mode-9 `_ad` (3 case baru, total 380)

`seedMode9` jalan sesudah `seedMode8`, hanya mode 9;
mode 0–8 tidak berubah. `kMode9Globs` (save/zero/restore):
ms_dirName/ms_rootDirName/fileDataArea CFileMgr +
statik Shopping (ms_numPrices/ms_numPriceModifiers/
ms_numBuyableItems) + statik RoadBlocks (NumRoadBlocks/
RoadBlockNodes/InOrOut/aScriptRoadBlocks/
bGenerateDynamicRoadBlocks). Blok orig by-address
ms_dirName 0xBC124C / ms_rootDirName 0xBC11CC /
fileDataArea 0xBC11C8 (FileMgr.h) disimpan sebelum entry
dan dipulihkan sesudahnya.

| Simbol | Seed `_ad` | Domain |
|---|---|---|
| CEntryExit::TransitionFinished | state-2 `_ac` + TheCamera+0x57=1 kedua sisi + intelligence task slot nol (held null) + ped tanpa vehicle | state-2 fading return false, exitEnterState tetap 2 (commonTail BELUM TERBUKTI) |
| CShopping::Init | sandbox `plat66`: shopping.dat minimal `section prices`/`end` (varian backslash + slash), ms_dirName=root=sandbox/, fileDataArea=0, chdir sandbox | LoadStats: FindSection prices hit, GetNextSection "end" → ms_numBuyableItems=0 (isi prices nyata BELUM TERBUKTI) |
| CRoadBlocks::Init | sandbox sama: roadblox.dat NumRoadBlocks=0 + 325 node nol (1304 byte, dua varian nama) | Init baca tabel kosong + ClearScriptRoadBlocks (node nyata BELUM TERBUKTI) |

Tanpa `_ad`: 5 `_ac` lain (IsEntityTouching3D,
RequestObjectsInFrustum, 3x GameLogic — rantai
RequestObjectsInDirection/respawn belum ada akar konkret
baru; jangan paksa seed broad lagi) + GiveRemote/TryCop
(ctor dalam).

## Plafon

308 simbol grup: 298 sudah pass >=1 varian, 10 never-pass.
Bila semua 3 `_ad` pass: 301/308, sisa 7 di atas. Case:
380 total (377 + 3 `_ad`); case lama 3 simbol `_ad` baru
boleh dipensiun per simbol yang `_ad`-nya pass
(TransitionFinished 8 case lama, Shopping Init 2,
RoadBlocks Init 2).

## Verifikasi worker

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra` atas adapter:
  exit 0, tanpa warning.
- Audit diff x jsonl batch65: 377 → 380 case; tidak ada
  case batch65 hilang, 317 pass utuh, 3 `_ad` baru tanpa
  duplikat, indeks `kEntries` `_ad` sama dengan simbolnya
  (159/85/187).
- Belum terbukti: semua `_ad` (perlu rerun perangkat);
  apakah OS_FileOpen menyelesaikan nama relatif
  ms_dirName sama di orig dan rev pada harness ini;
  apakah direktori kandidat pertama writable di perangkat
  (pola sama dengan animation batch61). TransitionFinished
  `_ad` hanya membuktikan lane fading, bukan commonTail.

## Permintaan integrator

1. Regen `cases.inc`, rerun grup platform15 (380 case).
2. Pensiunkan case lama never-pass hanya untuk simbol yang
   `_ad`-nya pass; klaim verified hanya dari rerun bersih.
3. Sisa 7 never-pass dicatat terpisah, bukan blanket:
   5 rantai `_ac` + ctor Automobile/CopPed.
