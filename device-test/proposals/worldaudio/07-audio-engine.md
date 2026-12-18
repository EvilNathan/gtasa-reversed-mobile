# 07 — AUDIO-ENGINE: draft adapter A/B differential (worker 7/10)

Status: **DRAFT proposal, BELUM dijalankan di perangkat.** Tidak ada
file bersama diubah, tidak commit/push, tidak perangkat/ADB.
Sumber: `ledger/functions-arm64.csv` (subsistem `Audio`,
status != `verified`), `source/game/Audio/*.cpp|h`,
`device-test/native/tests/test_audio_util.cpp`,
`device-test/native/tests/test_ped_vehicle_audio.cpp`,
`device-test/RESULTS.md` (wave 13: 9.510/18.265 verified),
`device-test/README.md`. Label klaim: TERAMATI = terbaca di
source/ledger; INFERENSI = turunan; BELUM TERBUKTI = perlu cek
integrator di perangkat/binary.

Draft kode: `07-audio-engine.cpp` di direktori ini (6 case,
67 simbol: 66 langsung + 1 parsial waktu). Syntax-check host
`g++ -std=c++17 -fsyntax-only -Wall -Wextra` lulus; semua mangled
fungsi di draft terverifikasi ada di ledger. Itu **bukan** bukti
perilaku — bukti hanya run A/B di perangkat.

## Ringkasan klasifikasi (125 fungsi)

| Kelas | bisa-A/B-langsung | parsial | tidak-bisa | total |
|---|---:|---:|---:|---:|
| CAudioEngine | 42 | 37 | 3 | 82 |
| CAEFrontendAudioEntity | 5 | 2 | 0 | 7 |
| CAEScriptAudioEntity | 8 | 8 | 0 | 16 |
| CAEAmbienceTrackManager | 3 | 2 | 0 | 5 |
| CAECutsceneTrackManager | 2 | 3 | 0 | 5 |
| CAudioZones | 5 | 0 | 0 | 5 |
| CAEAudioEnvironment | 1 | 2 | 0 | 3 |
| CAEAudioUtility | 0 | 2 | 0 | 2 |
| **Total** | **66** | **56** | **3** | **125** |

Definisi:
- **bisa-A/B-langsung**: adapter draft memanggil orig + `rev_`
  dengan `this`/global fabrikasi ter-seed identik, deterministik,
  hasil teramati (return/buffer/global snapshot). Tanpa file
  audio, OpenAL device, thread, busy-wait, wall-clock equality.
- **parsial**: subset aman saja yang ter-A/B (gate-off/inactive/
  no-op/early-out, atau enumerasi terbatas); jalur penuh butuh
  state hidup (bank/stream ter-load, physical terdaftar, GXT,
  render, dialogue scanner, dsb). Pass parsial hanya membuktikan
  jalur yang dijalankan; keputusan naik `verified` di integrator.
- **tidak-bisa** (terisolasi di harness fork-per-case): butuh
  boot audio penuh (OpenAL + thread + file cache) atau
  terminate/delete kepemilikan alokasi. Tetap `reversed`.

Di luar hitungan 125 (bukan subsistem Audio di ledger):
`CAudioEngine::DoesAmbienceTrackOverrideRadio` + `~CAudioEngine`
(Game/Other) dan `Save`/`Load` (SaveLoad). Yang pertama trivial
(field ambience +0x00, pola sama dgn IsAmbienceRadioActive) bila
integrator mau sekalian; Save/Load butuh work-buffer storage.

## Pola adapter (kenapa slice ini bisa jauh tanpa cache)

TERAMATI dari source: hampir semua fungsi slice ini adalah
delegasi satu baris atau state-machine kecil di atas:
1. sub-entitas embedded di `CAudioEngine` (0x2F50): frontend
   +0xB8 (0x248), script +0x300 (0x2A8), collision +0x5A8,
   pedless +0x2D50, door +0x2EB0;
2. global manager: `AEAudioHardware` (0xD98), `AESoundManager`
   (0x9AE0), `AERadioTrackManager` (0x370),
   `AEAmbienceTrackManager` (0x38), `AECutsceneTrackManager`
   (0x34) — storage terpisah di lib orig vs `libdtrev.so`;
3. statics: `CAudioZones` arrays/counter, `CTimer` pause/frame/
   ms, `CWeather::UnderWaterness`, `CGame::currArea`,
   `TheCamera` (0xDB0), `m_pAudioEventVolumes`.

Adapter eksisting belum men-seed global manager (test_audio_util
sengaja menghindari file/OS/global kamera-zona;
test_ped_vehicle_audio menguji method manager sebagai `this`
fabrikasi dan mengecualikan fungsi global statis). Draft ini
menambah **Fixture seed-global-per-library**:

- tulis byte seed identik ke global orig dan `rev_` (resolve via
  `c.orig/c.rev` atas simbol data), jalankan orig, snapshot,
  restore seed ke rev, jalankan rev, bandingkan snapshot vs rev;
- `this` = dua buffer fabrikasi identik (pola ped_vehicle_audio);
- pointer ke `this`/global ter-seed dinormalisasi jadi offset
  sebelum banding (owner sound-list, `pSound`, return pointer);
  pointer owner yang harus menunjuk `this` sisi masing-masing
  dipasang lewat fixup per sisi sesudah seed;
- arena bersama (pointer sama kedua sisi, snapshot/restore):
  bankLoader fabrikasi (`m_bInitialised` +0x20, `bankSlots`
  OSArray +0x40; `LoadedBankData` 0x20: Bank/sounds/singleSound),
  soundData (Headroom +0x1E), streaming channel nol 0x24090
  (`SetBassEQ` kosong, `Play` gate-off bila stream/source null —
  TERAMATI), tabel EVENTVOL fabrikasi 0xB159 byte,
  vehicleSettings, placeable/matrix, CAESound;
- gate bank on/off dikendalikan isi `bankSlots` arena, bukan
  file: `IsSoundBankLoaded/IsSoundLoaded/GetSound*LoadingStatus`
  hanya membaca arena itu; `RequestNewSound` menulis virtual
  sound-list `AESoundManager` + `RequestVirtualChannelSoundInfo`
  ke field hardware — semua teramati tanpa device;
- `rand()`: reseed `srand` sebelum tiap sisi (pola
  test_audio_util) untuk jalur ResolveProbability/
  GetRandomNumberInRange/twin-loop;
- timer/pause/frame/camera di-seed sebagai global, bukan jam
  dinding; satu-satunya wall-clock (`GetCurrentTimeIn-
  Milliseconds`) hanya di-bracket orig<=rev<=orig.

Risiko integrasi (BELUM TERBUKTI, cek dulu):
- Simbol data orig harus ada di dynsym: fallback loader
  (base+alamat ledger) hanya untuk fungsi ledger, bukan data.
  Cek `llvm-nm -D libGTASA.so` untuk `AEAudioHardware`,
  `AESoundManager`, `AERadioTrackManager`,
  `AEAmbienceTrackManager`, `AECutsceneTrackManager`,
  `TheCamera`, `FrontEndMenuManager`, `LastUpdateCoors`, dan
  mangled statics di draft; sisi rev harus ter-export `rev_*`
  (globalize hanya untuk nama unik — statics duplikat bisa
  tertinggal lokal). Bila ada yang hilang: perluas loader dengan
  tabel alamat data, atau turunkan case terkait jadi parsial.
- Mangled `m_pAudioEventVolumes` yang benar
  `_ZN14CAEAudioEntity20m_pAudioEventVolumesE` (14); komentar/
  asm-label di AudioEngine.cpp memakai 13 (salah, TERAMATI di
  AEAudioEntity.h). Draft memakai 14.
- Statistik radio di-seed sebagai blok kontigu 0x1C byte dari
  `m_nSpecialDJBanterPending` (alamat statics berurutan
  0xBABA00..0x1B TERAMATI di header); bila layout beda, seed
  per-static.
- Satu case besar yang crash memblokir semua simbolnya: ikuti
  pola wave 4-13, pecah per entri (suffix) saat triase.

## Kebutuhan audio device / data cache `/sdcard/GTASA/files/audio`

Draft langsung + parsial gate-fabrikasi: **tidak butuh cache,
tidak butuh OpenAL device, tidak butuh thread.** APK test tetap
membundel `libOpenAL64.so` sebagai dependensi lib (README),
tetapi tidak ada `alcOpenDevice` yang dipanggil jalur draft.

Cache hanya dibutuhkan untuk jalur penuh fungsi parsial/tidak-bisa,
terutama `CAudioEngine::Initialise` (tidak-bisa) dan load
bank/stream nyata. File yang dibaca source (path relatif
TERAMATI di source; pemetaan ke `/sdcard/GTASA/files/audio/...`
dan kapitalisasi direktori **BELUM TERBUKTI** dari repo —
integrator verifikasi listing cache read-only):

| Kebutuhan | Path di source | Dipakai oleh |
|---|---|---|
| Tabel volume event, tepat 0xB159 byte | `AUDIO\CONFIG\EVENTVOL.DAT` | `CAudioEngine::Initialise` -> `m_pAudioEventVolumes`; dibaca AddAudioEvent/Play* (draft: arena fabrikasi) |
| Lookup bank/slot/pak | `AUDIO\CONFIG\BANKSLOT.DAT`, `BANKLKUP.DAT`, `PAKFILES.DAT` | `CAEBankLoader::Initialise` di dalam hardware Initialise |
| Info sound + pak SFX | `AUDIO/CONFIG/SOUNDINF.DAT`, `AUDIO\SFX\<BaseFilename>.osw` per pak | `CAEMP3BankLoader::Initialise/LoadSoundBank/LoadSound` |
| Lookup track/stream | `AUDIO\CONFIG\STRMPAKS.DAT`, `TRAKLKUP.DAT`, `AUDIO/CONFIG/TRKHEAD.DAT`, `AUDIO\STREAMS\<BaseFilename>.osw` (entri `Track_%03d.mp3`) | `CAEMP3TrackLoader` -> PlayTrack radio/ambience/cutscene/beat nyata |

Catatan integrator:
- README device-test: cache `/sdcard/GTASA` read-only untuk tes;
  salin subset yang perlu ke external files dir app, jangan ubah
  cache. Ukuran file selain EVENTVOL tidak diketahui dari repo —
  jangan salin seluruh `streams`/`sfx` bila hanya config yang
  perlu; ukur dulu di perangkat.
- Menyalin file saja belum tentu membuat `CFileMgr/OS_FileOpen`
  menemukannya: resolusi data-area/storage-root ada di lapisan
  OS/Java game yang tidak di-boot APK test (BELUM TERBUKTI).
  Perlu probe terpisah (mis. Initialise gagal di tahap mana)
  sebelum menjanjikan jalur Initialise/PlayTrack nyata; symlink/
  cwd hanya di direktori app, bukan di cache.
- Device/thread jalur penuh: `AEAudioHardware::Initialise`
  membuka OpenAL (`alcOpenDevice/alcCreateContext` 22050 Hz),
  membuat 24 static channel + streaming channel, memulai
  smooth-fade thread, stream thread, dan bank-loader thread.
  `Shutdown` menghentikan/menunggu thread itu dan menutup
  device — alasan keduanya tidak-bisa terisolasi.
- Busy-wait yang harus dihindari adapter: `InitialisePost-
  Loading` (sleep 20 dtk sampai 12 bank loaded),
  `Reset/StopAmbienceTrack(wait=1)/StopCutsceneTrack(restart=1)/
  Preload*` lewat WaitUntilInactive (sleep 2 dtk),
  `PreloadCutsceneTrack(wait=1)` (sleep 1 dtk tanpa timeout).
  Draft hanya memakai varian wait=0/inactive.

## Tabel klasifikasi per fungsi

### CAudioEngine (82: 42 langsung / 37 parsial / 3 tidak-bisa)

| Fungsi | Kelas | Alasan / kebutuhan seed |
|---|---|---|
| `Service()` | parsial | subset idle: frontend event gate, manager status idle, sound-manager allocated=0; track-time -4/-6 & ped-speech/scanner/collision service parsial |
| `ReportFrontendAudioEvent(int, float, float)` | parsial | delegasi Frontend::AddAudioEvent |
| `IsVehicleRadioActive()` | bisa-A/B-langsung | seed s_pVehicleAudioSettingsForRadio -> arena RadioType+0x1B / null |
| `SetMusicFaderScalingFactor(float)` | bisa-A/B-langsung | field AEAudioHardware global +0x1F8 |
| `SetEffectsFaderScalingFactor(float)` | bisa-A/B-langsung | field hardware +0x1FC |
| `SetNonStreamFaderScalingFactor(float)` | bisa-A/B-langsung | field hardware +0x204 |
| `ServiceLoadingTune(float)` | parsial | fader field + AESoundManager::Service allocated=0/timer seed |
| `IsLoadingTuneActive()` | bisa-A/B-langsung | embedded frontend +0xB8 + list fabrikasi |
| `InitialisePostLoading()` | tidak-bisa | alloc weapon+physical, global AudioEngine::Service, busy-wait bank-loaded sleep 20s; kepemilikan alloc tak simetris |
| `Reset()` | parsial | subset radio/ambience/cutscene inactive; aktif=busy-wait |
| `IsRadioOn()` | bisa-A/B-langsung | field AERadioTrackManager global seed |
| `IsAmbienceTrackActive()` | bisa-A/B-langsung | status ambience global seed |
| `StopAmbienceTrack(unsigned char)` | parsial | wait=0 langsung; wait=1 busy-wait sleep 2s sampai inactive |
| `ResetSoundEffects()` | parsial | subset inactive + sound-manager service/pause fabrikasi |
| `ResetStatistics()` | bisa-A/B-langsung | field radio global seed |
| `Restart()` | bisa-A/B-langsung | AESoundManager::PauseManually(0) field global |
| `Shutdown()` | tidak-bisa | Terminate sound/hardware: thread wait + alcDestroy/CloseDevice + delete weapon/EVENTVOL |
| `SetMusicMasterVolume(signed char)` | bisa-A/B-langsung | volume*0.015625 -> field hardware +0x1F0 |
| `SetEffectsMasterVolume(signed char)` | bisa-A/B-langsung | volume*0.015625 -> field hardware +0x1F4 |
| `SetStreamFaderScalingFactor(float)` | bisa-A/B-langsung | field hardware +0x200 |
| `DisableEffectsLoading()` | bisa-A/B-langsung | field hardware +0x01 |
| `EnableEffectsLoading()` | bisa-A/B-langsung | field hardware +0x01 |
| `ReportCollision(CEntity*, CEntity*, unsigned char, unsigned char, CVector&, CVector*, float, float, unsigned char, unsigned char)` | parsial | delegasi collision entity embedded; entity/surface fabrikasi, bank gate |
| `ReportBulletHit(CEntity*, unsigned char, CVector&, float)` | parsial | delegasi collision; entity fabrikasi/null subset |
| `ReportObjectDestruction(CEntity*)` | parsial | delegasi collision; entity fabrikasi |
| `ReportGlassCollisionEvent(int, CVector&)` | parsial | delegasi collision event fabrikasi |
| `ReportWaterSplash(CPhysical*, float, unsigned char)` | parsial | delegasi collision; physical fabrikasi |
| `ReportWaterSplash(CVector, float)` | parsial | delegasi collision; bank gate fabrikasi |
| `ReportWeaponEvent(int, eWeaponType, CPhysical*)` | parsial | m_pGlobalWeaponAudioEntity -> arena entity; tanpa null-check quirk |
| `ReportDoorMovement(CPhysical*)` | parsial | embedded door entity; physical fabrikasi/null subset |
| `StartRadio(signed char, signed char)` | parsial | gate cutscene-status; station>12 off-settings, <=12 ChooseTracks/rand/tabel track |
| `GetBeatTrackStatus()` | bisa-A/B-langsung | status cutscene global seed |
| `StartRadio(tVehicleAudioSettings*)` | parsial | RadioType 1/2 no-op; 0/3 -> StartRadio station (rand/tabel) |
| `StopRadio(tVehicleAudioSettings*, unsigned char)` | parsial | status>2 no-op; status<=2 tracking+timer/clock seed, station 0..13 |
| `RetuneRadio(signed char)` | bisa-A/B-langsung | gate cutscene + field radio + CTimer pause seed |
| `SetRadioAutoRetuneOnOff(unsigned char)` | bisa-A/B-langsung | field radio global |
| `SetBassEnhanceOnOff(unsigned char)` | bisa-A/B-langsung | field radio + status2: hardware SetBassSetting streaming-channel arena |
| `SetRadioBassSetting(signed char)` | bisa-A/B-langsung | field radio requested/active + SetBassSetting arena |
| `InitialiseRadioStationID(signed char)` | bisa-A/B-langsung | field radio requested/active StationID |
| `HasRadioRetuneJustStarted()` | bisa-A/B-langsung | field radio global |
| `IsRadioRetuneInProgress()` | bisa-A/B-langsung | embedded frontend twin-loop + pause seed |
| `GetRadioStationName(signed char)` | parsial | station<=0 null langsung; >0 TheText.Get butuh GXT ter-load |
| `GetRadioStationNameKey(signed char, char*)` | bisa-A/B-langsung | out-buffer string FEA_* |
| `GetRadioStationListenTimes()` | bisa-A/B-langsung | return ptr dinormalisasi offset radio global +0x18 |
| `DisplayRadioStationName()` | parsial | early-out pause/widescreen/no-vehicle; jalur render font/RsGlobal tidak |
| `GetCurrentRadioStationID()` | bisa-A/B-langsung | field radio ActiveSettings.StationID, 0xFF->13 |
| `PreloadCutsceneTrack(short, unsigned char)` | parsial | StopCurrentTrack inactive + PreloadCutscene wait=0 (lihat cutscene) |
| `PlayPreloadedCutsceneTrack()` | bisa-A/B-langsung | flag cutscene global |
| `StopCutsceneTrack(unsigned char)` | parsial | restart=0 field; restart=1 busy-wait + restart radio subset inactive |
| `IsCutsceneTrackActive()` | bisa-A/B-langsung | status cutscene global |
| `GetCutsceneTrackStatus()` | bisa-A/B-langsung | status cutscene global mapping |
| `PreloadBeatTrack(short)` | parsial | StopCurrentTrack inactive + PreloadBeat wait=0 |
| `PlayPreloadedBeatTrack(unsigned char)` | bisa-A/B-langsung | flag cutscene + field engine |
| `StopBeatTrack()` | parsial | = StopCutsceneTrack(1) busy-wait/restart subset |
| `GetBeatInfo()` | parsial | gate activeTrackID=-1/stream null: memset+copy; beat-present butuh decoder header stream |
| `IsBeatInfoPresent()` | parsial | sama spt GetBeatInfo |
| `PauseBeatTrack(unsigned char)` | bisa-A/B-langsung | flag cutscene global m_bManuallyPauseTrack |
| `IsAmbienceRadioActive()` | bisa-A/B-langsung | station ambience global >=0 |
| `PreloadMissionAudio(unsigned char, int)` | parsial | delegasi script PreloadMissionAudio |
| `GetMissionAudioLoadingStatus(unsigned char)` | bisa-A/B-langsung | embedded script + bankLoader fabrikasi |
| `PlayLoadedMissionAudio(unsigned char)` | bisa-A/B-langsung | embedded script gate fabrikasi, pSound normalisasi |
| `IsMissionAudioSampleFinished(unsigned char)` | bisa-A/B-langsung | embedded script + list fabrikasi |
| `GetMissionAudioEvent(unsigned char)` | bisa-A/B-langsung | embedded script slot 0..3 |
| `GetMissionAudioPosition(unsigned char)` | bisa-A/B-langsung | embedded script slot 0..3, ptr normalisasi |
| `ClearMissionAudio(unsigned char)` | bisa-A/B-langsung | embedded script + cancel list |
| `SetMissionAudioPosition(unsigned char, CVector&)` | bisa-A/B-langsung | embedded script slot 0..3 |
| `AttachMissionAudioToPed(unsigned char, CPed*)` | bisa-A/B-langsung | embedded script slot 0..3 |
| `AttachMissionAudioToObject(unsigned char, CObject*)` | bisa-A/B-langsung | embedded script slot 0..3 |
| `AttachMissionAudioToPhysical(unsigned char, CPhysical*)` | bisa-A/B-langsung | embedded script slot 0..3 |
| `ReportMissionAudioEvent(unsigned short, CVector&)` | parsial | delegasi script Process |
| `ReportMissionAudioEvent(unsigned short, CObject*)` | parsial | delegasi script Process physical |
| `ReportMissionAudioEvent(unsigned short, CPed*)` | parsial | delegasi script Process physical |
| `ReportMissionAudioEvent(unsigned short, CVehicle*)` | parsial | delegasi script Process physical |
| `ReportMissionAudioEvent(unsigned short, CPhysical*, float, float)` | parsial | delegasi script Process physical |
| `SayPedless(int, short, CEntity*, unsigned int, float, unsigned char, unsigned char, unsigned char)` | parsial | embedded pedless AddSayEvent: bank gate/speech subset, entity fabrikasi |
| `DisablePoliceScanner(unsigned char, unsigned char)` | parsial | state0/a0 subset field statics; aktif StopCurrentSound/dialogue |
| `EnablePoliceScanner()` | bisa-A/B-langsung | static s_bScannerDisabled=0 kedua lib |
| `StopPoliceScanner(unsigned char)` | parsial | state0 no-op; aktif stop dialogue |
| `StartLoadingTune()` | parsial | frontend event 50 gate fabrikasi + sound-manager service |
| `PauseAllSounds()` | parsial | initialised=0 no-op; =1 channel vtable fabrikasi |
| `ResumeAllSounds()` | parsial | initialised=0 no-op; =1 RescaleChannelVolumes channel fabrikasi |
| `Initialise()` | tidak-bisa | AEAudioHardware::Initialise OpenAL+thread+loader file, EVENTVOL.DAT, LoadSoundBank/Sound, rand; butuh cache+device |

### CAEFrontendAudioEntity (7: 5 langsung / 2 parsial / 0 tidak-bisa)

| Fungsi | Kelas | Alasan / kebutuhan seed |
|---|---|---|
| `Terminate()` | bisa-A/B-langsung | AESoundManager global seed list fabrikasi; CancelSoundsOwnedByAudioEntity |
| `Reset()` | bisa-A/B-langsung | field + cancel event 47 pd list fabrikasi |
| `IsLoadingTuneActive()` | bisa-A/B-langsung | AreSounds... pd list fabrikasi (owner=this per sisi) |
| `AddAudioEvent(int, float, float)` | parsial | enumerasi event 0..101 gate on/off: EVENTVOL arena, bankLoader fabrikasi, sound-list compare ternormalisasi, rand reseed, timer seed; twin-loop/bullet-load/wakeup-ptr perlu normalisasi |
| `UpdateParameters(CAESound*, short)` | bisa-A/B-langsung | sound fabrikasi + CTimer seed + TheCamera seed utk SetPosition; physical null |
| `IsRadioTuneSoundActive()` | bisa-A/B-langsung | seed pause global; twin-loop m_bCurrentlyInUse kedua cabang |
| `Initialise()` | parsial | field + rand reseed; LoadSoundBank/LoadSound hanya gate-off (effectsLoadingDisabled=1), jalur load file/thread tdk tercakup |

### CAEScriptAudioEntity (16: 8 langsung / 8 parsial / 0 tidak-bisa)

| Fungsi | Kelas | Alasan / kebutuhan seed |
|---|---|---|
| `Reset()` | bisa-A/B-langsung | cancel bank slot 0x1A..0x1D pd list fabrikasi + field slot |
| `ClearMissionAudio(unsigned char)` | bisa-A/B-langsung | slot 0..3 + >3; cancel list fabrikasi |
| `Service()` | parsial | m_pCrane null langsung; crane non-null -> PlayResident + RegisterReference physical fabrikasi |
| `PlayResidentSoundEvent(short, short, short, unsigned short, CVector&, CPhysical*, float, float, short, float)` | parsial | physical null gate on/off penuh; physical branch RegisterWithPhysicalEntity |
| `UpdateParameters(CAESound*, short)` | parsial | subset null/default/envelope/stop; crane/minigame memanggil Play*/rand/timer |
| `PlayMissionBankSound(unsigned short, CVector&, CPhysical*, short, unsigned char, unsigned char, float, float, float)` | parsial | physical null slot 2/3 gate on/off; physical branch sama spt resident |
| `PreloadMissionAudio(unsigned char, int)` | parsial | event >=2000/<1800 aritmetika + Load* gate-off; 1800..1999 baca gScriptBanksLookup global yg isinya beda antar lib |
| `IsMissionAudioSampleFinished(unsigned char)` | bisa-A/B-langsung | slot 0..3+>3; list fabrikasi utk slot>=2, pSound utk slot<2 |
| `GetMissionAudioLoadingStatus(unsigned char)` | bisa-A/B-langsung | bankLoader fabrikasi initialised/bankSlots |
| `PlayLoadedMissionAudio(unsigned char)` | bisa-A/B-langsung | gate status=1 fabrikasi + EVENTVOL arena; pSound dinormalisasi offset sound-list |
| `GetMissionAudioPosition(unsigned char)` | bisa-A/B-langsung | slot 0..3; attached placeable fabrikasi/marker/null; OOB dikecualikan |
| `AttachMissionAudioToPhysical(unsigned char, CPhysical*)` | bisa-A/B-langsung | slot 0..3 murni field |
| `ReportMissionAudioEvent(unsigned short, CVector&)` | parsial | delegasi ProcessMissionAudioEvent |
| `ProcessMissionAudioEvent(unsigned short, CVector&, CPhysical*, float, float)` | parsial | switch 0x68,0x3E8..0x4A6: subset no-op/cancel/resident/bank gate fabrikasi; door/explosion/frontend/ambience/localisation/rand parsial |
| `ReportMissionAudioEvent(unsigned short, CPhysical*, float, float)` | parsial | delegasi ProcessMissionAudioEvent |
| `Initialise()` | bisa-A/B-langsung | murni 4 slot field |

### CAEAmbienceTrackManager (5: 3 langsung / 2 parsial / 0 tidak-bisa)

| Fungsi | Kelas | Alasan / kebutuhan seed |
|---|---|---|
| `Service(int)` | parsial | status 1/3/4/5/6/7/8 dgn gate Update mati (pause/menu/loading/cutscene); status 0 PlayTrack & 2 StartTrackPlayback parsial |
| `UpdateAmbienceTrackAndVolume()` | parsial | seed zones/weather/camera/stats/radio; subset no-zone/special/zone-map; radio-start/underwater/riot butuh global lain |
| `StartTrackPlayback()` | bisa-A/B-langsung | spt cutscene: allocation+streaming-channel arena |
| `CheckForPause()` | bisa-A/B-langsung | seed pause+FrontEndMenuManager+0xB9; frequency list (ditulis 2x quirk) |
| `StopSpecialMissionAmbienceTrack()` | bisa-A/B-langsung | murni field this (status<=3 ->4 + Reset) |

### CAECutsceneTrackManager (5: 2 langsung / 3 parsial / 0 tidak-bisa)

| Fungsi | Kelas | Alasan / kebutuhan seed |
|---|---|---|
| `Service(int)` | parsial | status 1/2/3/5/7/8 + header getter field; status 0 PlayTrack=mutex/stream thread, 4/6 StopTrack flag saja |
| `StartTrackPlayback()` | bisa-A/B-langsung | hardware global seed: allocation list + m_pStreamingChannel arena nol (SetBassEQ kosong, Play gate-off) |
| `CheckForPause()` | bisa-A/B-langsung | seed CTimer pause + allocation list; tulis frequency list |
| `PreloadCutsceneTrack(short, unsigned char)` | parsial | wait=0 saja; SetPostLoadingTimer wall-clock dimask/bracket, AEAudioHardware::Service butuh mutex/channel fabrikasi; wait=1 busy-wait 1s |
| `PreloadBeatTrack(short, unsigned char)` | parsial | sama + gBeatTrackLookup indeks dlm rentang (panjang tabel BELUM TERBUKTI) |

### CAudioZones (5: 5 langsung / 0 parsial / 0 tidak-bisa)

| Fungsi | Kelas | Alasan / kebutuhan seed |
|---|---|---|
| `Init()` | bisa-A/B-langsung | seed 4 counter statics kedua lib, banding sesudah |
| `Update(bool, CVector)` | bisa-A/B-langsung | seed spheres/boxes/active/LastUpdateCoors+CTimer::m_FrameCounter |
| `RegisterAudioSphere(char*, int, bool, float, float, float, float)` | bisa-A/B-langsung | nama <=7 char, indeks <3 (tanpa bounds-check asli) |
| `RegisterAudioBox(char*, int, bool, float, float, float, float, float, float)` | bisa-A/B-langsung | nama <=7 char, indeks <158, koordinat dlm rentang int16/8 |
| `SwitchAudioZone(char*, bool)` | bisa-A/B-langsung | seed nama sphere/box, strcasecmp, semua match |

### CAEAudioEnvironment (3: 1 langsung / 2 parsial / 0 tidak-bisa)

| Fungsi | Kelas | Alasan / kebutuhan seed |
|---|---|---|
| `GetPositionRelativeToCamera(CVector*, CVector*)` | parsial | seed TheCamera (0xDB0, mode/matrix/pos); cabang player-factor FindPlayerPed(-1) belum terfabrikasi |
| `GetPositionRelativeToCamera(CVector*, CPlaceable*)` | parsial | sama + placeable fabrikasi (m_pMat/tx atau translate+0x08) |
| `GetReverbEnvironmentAndDepth(signed char*, int*)` | bisa-A/B-langsung | seed UnderWaterness+CAudioZones statics+currArea; sound -1/0..67, OOB dikecualikan |

### CAEAudioUtility (2: 0 langsung / 2 parsial / 0 tidak-bisa)

| Fungsi | Kelas | Alasan / kebutuhan seed |
|---|---|---|
| `FindVehicleOfPlayer()` | parsial | null-path dgn CWorld/Players nol; cabang attach butuh fabrikasi player/ped |
| `GetCurrentTimeInMilliseconds()` | parsial | OS_TimeMS wall-clock: hanya bracket orig<=rev<=orig, bukan equality |

## Langkah integrasi yang disarankan

1. Cek dynsym data orig + export `rev_` (di atas); perbaiki
   resolusi sebelum run pertama.
2. Salin draft ke `device-test/native/tests/test_audio_engine.cpp`
   (include `../framework.h`), gen_includes, build APK, run
   filter `audio` — integrator yang menjalankan perangkat.
3. Triase crash/fail per entri (pecah case), tambah varian
   pause/status/slot; jangan naikkan `verified` untuk simbol
   parsial yang jalurnya tidak dijalankan.
4. Jalur parsial berikutnya yang paling murah: AddAudioEvent
   enumerasi event, ProcessMissionAudioEvent subset cancel/
   resident/bank, Service subset idle, UpdateAmbience subset
   zone-map — semua dengan Fixture yang sama, tanpa cache.
5. Initialise/Shutdown/InitialisePostLoading tetap `reversed`
   sampai ada harness boot-audio + cache terverifikasi.
