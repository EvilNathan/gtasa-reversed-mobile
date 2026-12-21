# Batch46 HUD — frontier mode-8 `_ac`

HEAD 1709a74, verified 14.983/18.265. Input:
`~/workspace/gtasa-results/2026-12-21-batch45/hud_wave15.jsonl`
(2.447 case = 834 pass / 22 fail / 1.589 crash; mode-7 `_ab`
133 case = 30 pass / 96 crash / 7 fail; **103 simbol belum
pernah pass** di varian mana pun). Edit hanya slice HUD:
`device-test/native/tests/test_wave15_hud.cpp`,
`source/game/HUD/AdjustableHUD.cpp`,
`source/game/HUD/MobileMenu.cpp`, catatan ini. Tidak
commit/push, tidak run perangkat, tidak file bersama
(`CMakeLists`, `ledger/*`, `docs/PROGRESS.md`, `RESULTS.md`).
Verified tidak diklaim naik — kenaikan hanya dari rerun A/B
perangkat koordinator; `cases.inc` wajib regen integrator.

## Fail badan rev (TERAMATI, diperbaiki)

1. `CAdjustableHUD::SaveToDisk` (fail e55/e56/e458, sandbox
   `Adjustable.cfg` orig 1515 vs rev 1496 byte): format rev
   `"PositionAndScale %d, %d, %s; %s\n"` vs string asli di lib
   `"PositionAndScale %d, %d, %s ; %s\n"` — spasi sebelum `;`.
   19 button × 1 byte = selisih 19 persis. Fix format di
   `AdjustableHUD.cpp`. Berpotensi membuka 3 simbol.
2. `MobileMenu::Update` (fail e397, diff self @16 =
   `bgCurCoords.x`): helper rev `RandomiseBG` selalu
   melakukan advance 0.15, padahal disasm orig advance hanya
   di `Initialize` (0x355CB0..0x355CE8); inline copy `Update`
   (0x356BF8..0x356CA8) langsung lanjut pointer handling
   tanpa advance. Fix `RandomiseBG(..., bool advance)`:
   Initialize `true`, Update `false`. Berpotensi membuka
   1 simbol.

## Fail fixture (INFERENSI kuat, diperbaiki mode-8)

`ProcessDataDownload` (fail e442, return orig 0 vs rev 1):
TU static `currentDownloadFile` tidak pernah di-reset
fixture; nilai awal orig -1, rev 0. Mode-8 seed 21
meng-nol-kan lalu `seedVariant8` set -1 per sisi (sekalian
`fLastAnalogTime`/`bInputDialogActive`). Finish path tetap
memanggil `UpdateDownload`/`AddAmazonFiles`/
`CAudioEngine::Initialise`, jadi pass belum dijamin.

## Fail akar library (tidak dimask)

`Menu_RateGame` (e19, JNI log) dan
`CHIDJoystick::InternalIsPressed` (e80, JNI log): akar di
slice library (`OS_ServiceRateApp` / `OS_GetDeviceInfo`
jalur Call* L41 tanpa host hook, batch45). Case `_ac` tetap
dibuat agar terlihat, diperkirakan fail berulang sampai
slice library diperbaiki. Usulan koordinator tetap: jalur
CallInt/CallBool/CallObj/CallVoid memakai slot JNI asli
bila host hook kosong.

## Crash 96 — akar fixture (TERAMATI source/disasm)

State yang tidak pernah disemai mode 0..7:

- **Audio frontend**: `CAEFrontendAudioEntity::AddAudioEvent`
  membaca `m_pAudioEventVolumes[event]` (static null) lalu
  `AEAudioHardware.IsSoundBankLoaded` deref `m_pBankLoader`;
  `AEAudioHardware`/`AERadioTrackManager`/`AESoundManager`
  tidak pernah di-init/reset. Menyeret `Play*Sound`,
  `SettingsBeforeStartingGame` (via `AudioEngine.Reset`),
  `PlaceRedMarker`, ctor `CMenuManager`, HandleInput, dll.
- **Scene/camera**: `CSprite2d::InitPerFrame` membaca
  `Scene.camera->nearPlane`; `RwCameraBeginUpdate` (0x26CF50)
  `br [camera+0x30]` — camera null crash. Menyeret
  LoadingScreen, `MobileMenu::PrepareToRender/InitForPause`,
  `Menu_SwitchOnFromGame`, draw menu.
- **CTxdStore pool**: `ms_pTxdPool` null karena
  `CTxdStore::Initialise()` tidak pernah dipanggil;
  `FindTxdSlot/SetCurrentTxd/AddTxdSlot/RemoveTxd` deref
  pool. `CRadar::LoadTextures` mencari slot `hud` yang belum
  ada → `SetCurrentTxd(-1)`. Menyeret radar, LoadingScreen
  splash, `CMenuManager::LoadAllTextures/SwapTexturesRound`.
- **LoadingScreen statik** di luar `kGlobs`
  (`m_currDisplayedSplash` init -1, `m_numChunksLoaded` -1,
  `m_nChunksToLoad` 140, `m_chunkBarAppeared` -1, fade/pause/
  popup/signal-delete, dll) — tidak deterministik antar
  iterasi/sisi; `RenderSplash` dengan curr -1 membaca
  `m_aSplashes[-1]`.
- **Radar**: `gRadarTextures[144]` tidak di-reset dan nama
  `radar00.target`..`radar143.target` tidak ada di tabel
  texture fixture; `LoadSectionTexture` increment refCount
  tanpa cek null. `CalculateCachedSinCos` di luar menu mode
  masuk jalur camera/target.
- **WidgetPlayerInfo**: hanya `Players[0].pPed` disemai;
  argumen player 1/2 ped null, `pWanted` null
  (`FindPlayerWanted` = `Players[i]+0x8`, disasm 0x4F0454),
  `maxHealth/maxArmour` 0 (percentage inf/NaN), armour lane
  `+0x6B4` dan breath `playerData+0x58` kosong.
- **Widget heap**: `m_pWidgets[190]` menunjuk fake object di
  aux; `DeleteWidget(156)` (Settings/NewGame/Retry) `delete`
  pointer aux → free non-heap.
- **Cloud libSCAnd**: `cloud*`/`scmainUpdate` undefined
  import dari libSCAnd, state SC tidak di-init harness;
  argumen slot driver 2 membaca `cloudFilename[2]` di luar
  array 2 entri.
- **`CTouchInterface::LoadFromFile("test")`**: file tidak ada
  di sandbox, jalur parse tidak pernah teruji (akar crash
  persisnya BELUM TERBUKTI dari source).

Akar spesifik banyak screen/menu HandleInput/Render/Update,
streaming/`TidyUpMemory` di `LoadAllTextures`,
`CHud::Shutdown/DrawRadar`, `SaveScreen::Save`,
`OS_ApplicationPreinit` (mungkin library) BELUM TERBUKTI per
simbol — mode-8 adalah batas atas jangkauan fixture, bukan
bukti semua terbuka.

## Fix mode-8 (`_ac`, 103 case baru)

Fixture mode-7 + :

- `kGlobs` seed 21 (seed-only, mode≥8): `AEAudioHardware`
  0xD98, `AERadioTrackManager` 0x370, `AESoundManager`
  window 0x10 (memset penuh 0x9AE0 di `seedVariant8`, budget
  snapshot; fork-per-case), `Scene`, `m_pAudioEventVolumes`,
  download/input TU statik, 16 statik LoadingScreen, statik
  TxdStore (`ms_lastSlotFound/ms_curDB/ms_storedDB/
  ms_curName/ms_storedName`), `gRadarTextures` window 8
  (memset penuh 144×8), `circleTex`. Total `kGlobs`
  153 entri = 0x13FA0 byte, sisa budget 0x60 dari 0x14000.
- Aux scratch ≥0x13000: tabel volume int8[128]
  deterministik, fake bank loader zeroed
  (`IsSoundBankLoaded`=0, jadi mayoritas event tidak sampai
  `RequestNewSound`), fake camera (`beginUpdate` identity di
  +0x30 agar return non-null, `nearPlane`=0.5, raster lane),
  fake world, fake `CWanted` level 3.
- `CTxdStore::Initialise()` sekali per sisi di
  `seedVariant8` (sesudah fake engine mode-2; Initialise
  register callback Rw lewat engine) + pre-add slot
  `hud/frontend1/frontend2/frontend3/frontend_pc` dbname
  `"txd"` (database loaded; `"hud"`/`"player"` resolve null).
  Slot `loadscs` sengaja tidak di-pre-add (`LoadSplashes`
  selalu Add slot baru).
- Entri texture `radar00.target`..`radar143.target`
  ditambah ke tabel mode-5 (202→346 entri, berakhir
  ~aux+0x129E6); `numEntries/numAlloced` keempat database
  dan hashOffsets diperbarui.
- Heap widget 0x400 × 190 slot (vtable generik, sprite/fill
  tex, rect, alpha/enabled, touchIndex -1); snapshot pointer
  terklasifikasi generic kedua sisi.
- `Players[0..1]` pPed/pWanted/maxHealth/maxArmour, armour
  + breath lane; arg lane player dipin 0/1;
  `m_LastWanted`=3 agar `DrawWanted` masuk jalur gambar.
- `DisplayingMap` (`gMobileMenu+0x8C`) hanya untuk keluarga
  `CRadar/DrawRadar/Menu_Map/Menu_DrawLoadScreen`.
- GOT-patch fungsi cloud di kedua DSO ke fake pencatat
  (log ke JNI log): `cloudGetBufferPtr/Len`, `cloudIsBusy`,
  `cloudGetFree`, `cloudModAddWatch/Find/Reset`,
  `cloudStartUpload/Download/CheckMod`, `scmainUpdate`,
  `GetCloudUploadResult`. Ini kesetaraan terhadap kontrak
  cloud karangan, **bukan bukti libSCAnd asli** — klaim
  verified untuk simbol cloud wajib menyebut fake ini.
  Arg lane slot cloud dipin 0/1.
- `CTouchInterface::LoadFromFile` arg string diganti
  `"Adjustable.cfg"` (ada di sandbox) agar jalur parse
  `PositionAndScale` benar-benar teruji.

Varian lama tidak disentuh, jadi case pass tidak bisa
regresi dari fixture baru; dua fix badan rev hanya menyentuh
jalur fail terbukti di atas.

## Verifikasi lokal

- 103 case `_ac` unik, indeks cocok `kEntries` dan daftar
  non-pass `_ab` batch45 persis (cek skrip).
- `kGlobs` 153 entri, 0x13FA0 ≤ 0x14000.
- Compile-check NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -c`: `test_wave15_hud.cpp` exit 0 (2 warning
  lama `kPrefsLanguage/kReloadGxt` hudui),
  `AdjustableHUD.cpp` dan `MobileMenu.cpp` (`-Isource`)
  exit 0 tanpa warning.
- Tidak commit/push/run perangkat.

## Potensi klaim naik

Maksimum **103 simbol** `_ac` pass pertama kali (veto varian
lain berlaku), realistis lebih rendah. Subset paling
terbukti: Adjustable format 3 simbol, MobileMenu::Update
1 simbol, `currentDownloadFile` 1 simbol (finish path belum
terjamin). Kelompok crash audio/Scene/Txd/Loading/radar/
cloud/widget jumlah terbukanya BELUM TERBUKTI tanpa rerun
perangkat. `Menu_RateGame` + `InternalIsPressed`
diperkirakan tetap fail (akar library).

## Minta integrator

1. Regen `cases.inc` (103 case `_ac` baru).
2. Rerun grup `hud_wave15` penuh di perangkat.
3. Catat fake cloud GOT-patch pada klaim simbol cloud;
   putuskan apakah diterima atau perlu jalur libSCAnd asli.
