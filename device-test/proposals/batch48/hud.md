# Batch48 HUD — mode-10 `_ae` + pensiun veto LoadAllTextures

HEAD ada8068, verified 15.184/18.265. Input:
`~/workspace/gtasa-results/2026-12-21-batch47/hud_wave15.jsonl`
(2.087 case = 864 pass / 17 fail / 1.206 crash; 656 simbol
= 575 pernah pass, 81 belum pernah pass; ledger pool ini:
80 reversed belum-pass + `DrawAmmo` verified crash 3 case
generik). Crash 1.206 = 792 case 81 simbol belum-pass +
414 case varian lemah 189 simbol yang sudah verified
(tidak memblokir apa pun, tidak dipensiunkan).
Edit hanya slice HUD:
`device-test/native/tests/test_wave15_hud.cpp` + catatan
ini. Tidak commit/push, tidak run perangkat, tidak file
bersama. Verified tidak diklaim naik — kenaikan hanya
rerun A/B perangkat koordinator; `cases.inc` wajib regen
integrator.

## Mode-9 `_ad` hanya 1/79 pass (TERAMATI)

Satu-satunya pass `_ad` adalah `CMenuManager::
LoadAllTextures` (gerbang TexturesLoaded=1, klaim lemah
yang sudah dicatat batch47). Dua akar batch47 ternyata
sudah disemai mode lebih awal: nama `mobilesc0..6` sudah
ada di tabel entri mode-5 (`kExtra` seedVariant5) dan
lane `ped+0x540` playerData sudah diset seedVariant4
(mode≥4). Jadi crash sisa adalah downstream yang belum
disemai, bukan akar yang disebut batch47.

## Akar batch48 (TERAMATI source/disasm/lib)

1. **Nama tekstur blip radar tidak ada di tabel entri.**
   `CRadar::LoadTextures` memanggil
   `RadarBlipSprites[i].SetTexture(RadarBlipSpriteFilenames[i].name)`
   untuk 64 blip; nama-namanya (`radar_centre`, `arrow`,
   `radar_north`, `radar_airYard`, … `radar_spray`, 62
   nama non-kosong; entri 0/1 string kosong) dibaca dari
   relokasi `.data.rel.ro` lib asli
   (RadarBlipSpriteFilenames 0x8898A0, stride 16) dan
   tidak satu pun ada di tabel fixture mode-2/5/8/9
   (hanya `radarRingPlane`/`radardisc`). SetTexture miss
   → sprite null → keluarga `CRadar::DrawMap/DrawRadarMap/
   DrawRadarMask/DrawAreaOnRadar/StreamRadarSections` +
   `CHud::DrawRadar` deref sprite null. Literal
   SetTexture/GetTexture lain di source HUD sudah semua
   ada di tabel (cek grep).
2. **`CHud::Shutdown` menghapus slot txd "hud" di
   iterasi 0** (`TxdRemoveSlot(TxdFindSlot("hud"))`
   tanpa cek -1, beda dengan DeleteSplashesAndTxd
   LoadingScreen yang mengecek). Fixture mode-8
   pre-add slot sekali per sisi (`txdInitDone`), jadi
   iterasi 1..3 `FindTxdSlot=-1` → `RemoveTxdSlot(-1)`
   deref pool[-1]. Crash pasti di iterasi kedua walau
   iterasi pertama selamat.
3. **Statik audio/menu/save tidak pernah di-reset:**
   `AEAmbienceTrackManager` (56B) +
   `AECutsceneTrackManager` (52B) dibaca
   `CAudioEngine::Reset` (jalur
   `SettingsBeforeStartingGame` ← `Menu_NewGame/
   RetryMission/OnResume/OnNewGameCheck`), plus
   `PcSaveHelper`, `skipFrame`, `lastSaveForResume`,
   `CStats::FavoriteRadioStationList`,
   `CCheat::m_bHasPlayerCheated`,
   `CTimer::m_snTimeInMillisecondsPauseMode/m_FrameCounter`,
   `mapScroll`, `IsMissionSave` (ukuran TERAMATI dynsym).
   State sisa case/iterasi sebelumnya tidak deterministik
   antar sisi. Statik TU-local (`gameToSkip`, `msSlots`,
   `MenuIsAbleToQuit`, `saveGameStateType`,
   `DisplayWarningScreen*`, `RedefiningControls`) tidak
   ada di dynsym — tidak bisa disemai by-name, batas
   jujur slice ini.

Akar spesifik sisa (screen HandleInput/Render,
CMenuManager Draw*, CMenuSystem Display*, CTouchInterface
CreateAll/LoadFromFile, OS_ApplicationPreinit,
SaveScreen Save/ConfirmSave jalur serialisasi
CPcSaveSaveSlot, BriefScreen/FlowScreen Render) BELUM
TERBUKTI per simbol — mode-10 adalah batas atas
jangkauan fixture, bukan bukti semua terbuka.
`Menu_RateGame` + `CHIDJoystick::InternalIsPressed`
tetap fail akar library (jni-log), tidak diberi `_ae`.

## Fix mode-10 (`_ae`, 78 case) + pensiun veto

- 78 case `hud_w15_e<idx>_ae` = `runCase(c, idx, 1, 10)`
  untuk 78 simbol crash `_ad` (indeks cocok kEntries,
  cek script 0 mismatch).
- `kGlobs` seed 23 (seed-only, mode≥10): 11 statik akar
  3 di atas. Total kGlobs 170 entri = 0x140B8 byte;
  buffer snapshot `globSnap/globSavedO/globSavedR` +
  `expectNorm` diperbesar 0x14000 → 0x16000 (file ini
  saja).
- `seedVariant10`: tabel entri tekstur disalin dari
  aux+0x10000 ke aux+0x14000 lalu diperluas 62 nama
  blip (tabel lama berakhir ~0x12AFD sesudah ekstensi
  mode-8/9, menabrak scratch mode-8 di 0x13000; tabel
  baru 417 entri berakhir 0x1727F < aux 0x18000);
  keempat database di-repoint (dataPtr/numEntries/
  numAlloced) + hashOffsets [0,total]. Re-add slot
  "hud" khusus `CHud::Shutdown` bila FindTxdSlot=-1
  (`txdFindFn` ditambah di installMode8, tanpa ubah
  perilaku mode 8/9).
- Pensiun veto: 9 case crash `LoadAllTextures`
  (base/_v/_w/_x/_y/_z/_aa/_ab/_ac) dihapus, klaim pass
  `_ad` tetap — pola batch43/47, tanpa ini pass `_ad`
  tetap kena veto. Case file 2.087 → 2.156
  (-9 +78).

## Verifikasi lokal

- Parse jsonl × DT_TEST × kEntries: 78 `_ae` unik,
  indeks/simbol cocok; 0 nama case duplikat; sisa case
  LoadAllTextures hanya `hud_w15_e506_ad`.
- `kGlobs` 170 entri, 0x140B8 ≤ 0x16000 (cek script).
- Compile-check NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Idevice-test/native -fsyntax-only
  test_wave15_hud.cpp` exit 0 (3 warning lama
  kPrefsLanguage/kReloadGxt/kOffFirstNum).
- Tidak commit/push/run perangkat. File worker lain di
  tree (test_wave13/test_wave15_rw/PedAttractor/
  RwMeshOp) bukan slice ini.

## Potensi klaim naik + risiko veto

Maksimum **1 simbol** dari pensiun (LoadAllTextures,
klaim pass `_ad` sudah terbukti batch47; klaimnya lemah
— hanya gerbang TexturesLoaded) + maksimum **78 simbol**
`_ae` pass pertama kali. Subset paling terbukti:
keluarga radar 7 simbol (akar 1) + CHud::Shutdown
(akar 2). Risiko: (1) simbol `_ae` yang pass masih kena
veto dari 9-10 case crash varian lamanya — pensiun
batch berikutnya sesudah pass terbukti, pola yang sama;
(2) repoint tabel entri menyentuh jalur GetTexture semua
badan mode-10 — bila layout database salah, `_ae` crash
massal (terlihat jelas di rerun, varian lama tidak
tersentuh); (3) statik TU-local akar 3 tetap tidak
deterministik untuk sebagian keluarga menu/save.

## Minta integrator

1. Regen `cases.inc` (-9 pensiun, +78 `_ae`; net
   hud_wave15 2.087 → 2.156 case).
2. Rerun grup `hud_wave15` penuh di perangkat (subset
   `hud_w15_e506_ad` + 78 `_ae` cukup untuk pool ini;
   penuh untuk regresi).
3. Apply multi-file `--veto`; catat klaim lemah
   LoadAllTextures (gerbang saja).
