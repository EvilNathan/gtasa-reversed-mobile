# Proposal A/B — WORLD/STREAMING+AUDIO worker 6/10: AUDIO-VEHICLE

Status: DRAFT proposal (belum diintegrasikan, belum dijalankan di perangkat,
belum ada klaim `verified`). Draft adapter pendamping:
`06-audio-vehicle.cpp` di direktori yang sama (belum dikompilasi ke APK;
integrator menyalin pola/fixture-nya ke `device-test/native/tests/`).

Sumber: `ledger/functions-arm64.csv` filter `subsystem='Audio'`,
`status!='verified'`, `class in (CAEVehicleAudioEntity,
CAEDoorAudioEntity, CAEFireAudioEntity, CAEExplosionAudioEntity,
CAEWaterCannonAudioEntity, CAEWeatherAudioEntity)`;
`source/game/Audio/AE{Vehicle,Door,Fire,Explosion,WaterCannon,Weather}AudioEntity.{h,cpp}`
+ `AEAudioHardware/AESoundManager/AESound/AETwinLoopSoundEntity/AEMP3BankLoader`;
pola adapter `device-test/native/tests/test_audio_util.cpp` (murni, tanpa
OpenAL/file), `test_ped_vehicle_audio.cpp` (tabel entri generik ABI,
arena dummy, seed pola, normalisasi pointer, `kPtrArena`), dan
`device-test/RESULTS.md` (wave 13: 9.510/18.265 verified; audio2 di
test_ped_vehicle_audio hanya mengambil getter/ctor/static-service yang
terisolasi — 123 fungsi di sini adalah sisa yang sengaja dilewati karena
menyentuh SoundManager/Hardware/Process*).

## Hitungan

123 baris ledger, semua status `reversed`, tidak ada alias C1/C2 di
kelompok ini (semua alamat unik).

| Klasifikasi | Vehicle (98) | Door (6) | Fire (6) | Explosion (3) | WaterCannon (5) | Weather (5) | Total |
|---|---:|---:|---:|---:|---:|---:|---:|
| bisa-A/B-langsung | 61 | 5 | 4 | 2 | 5 | 1 | **78** |
| parsial | 33 | 1 | 2 | 1 | 0 | 2 | **39** |
| tidak-bisa | 4 | 0 | 0 | 0 | 0 | 2 | **6** |

Definisi (sama semangatnya dengan proposal tetangga):
- **langsung**: cukup fixture baru di bawah (fake bank-loader +
  SoundManager/Hardware dua sisi di-seed identik + arena
  vehicle/params/sound) di atas pola yang sudah terbukti; jalur utama
  fungsi benar-benar dieksekusi dan efeknya (return, byte entity,
  ScratchSound, slot virtual SoundManager, virtual-channel settings
  Hardware, statik kelas) dibandingkan. Tanpa OpenAL, tanpa file game,
  tanpa radio/stream.
- **parsial**: hanya sebagian jalur yang aman/bermakna diisolasi
  (gate bank-belum-loaded, early-return, stop-path), atau jalur utama
  butuh fake tambahan yang belum ada (pad pemain, kamera/surface-info,
  FxSystem, radio-track manager shared, subclass vehicle spesifik),
  atau efek utamanya adalah permintaan load bank yang tidak teramati
  selain lewat fake loader. Mengklaim `verified` dari jalur parsial
  saja akan melebih-lebihkan bukti — integrator memutuskan per fungsi.
- **tidak-bisa**: efek utama adalah state live yang tidak bisa
  direproduksi terisolasi (radio/streaming track, cuaca+world
  line-of-sight+player ped hidup); hanya early-return remeh yang bisa
  dipanggil, itu bukan bukti perilaku.

## Fakta kunci untuk adapter (TERAMATI dari source)

### Ukuran/layout (VALIDATE_SIZE header)
- `CAEAudioEntity` 0x90 (`m_pGameEntity` +0x08, `ScratchSound` +0x10),
  `CAESound` 0x80 (`m_pAudioEntity` +0x08, `m_AudioEvent` +0x18,
  `m_EmittedVolume` +0x20, `m_Position` +0x30, `m_Environment` +0x62,
  `m_bCurrentlyInUse` +0x64, `m_nLength` +0x7C),
  `CAETwinLoopSoundEntity` 0xC8 (`m_BankSlotID` +0x90,
  `m_pFirstSoundPtr` +0xB8, `m_pSecondSoundPtr` +0xC0).
- `CAEVehicleAudioEntity` 0x310 (`m_VehicleAudioSetting` +0x94 stride
  0x24, `m_bInitialised` +0xB8, `m_EngineSounds[12]` +0xF8 stride 0x10
  SoundPtr +0x08, `m_SurfaceSoundPtr` +0x1D0, `m_SkidSound` twin-loop
  +0x228, `m_CurrentNitroRatio` +0x30C); `cVehicleParams` 0x60
  (`pVehicle` +0x10, `pTransmission` +0x18, `fSpeed` +0x24,
  `fSpeedRatio` +0x34, `p_fGasPedalAudioRevs` +0x38, `fRealRevsRatio`
  +0x48, `fWheelSpin` +0x4C, `NumDriveWheelsOnGround` +0x52,
  `pWheelState` +0x58).
- `CAEDoorAudioEntity` 0xA0 (waktu event +0x90/+0x94),
  `CAEFireAudioEntity` 0xA8 (`m_pFireSound` +0x90, `m_pFireSound2`
  +0x98, `m_pParentEffectSystem` +0xA0),
  `CAEExplosionAudioEntity` 0x98, `CAEWaterCannonAudioEntity` 0xC8
  (`m_bInitialised` +0x90, `m_vSplashPosition` +0x94,
  `m_WaterCannonSounds[4]` +0xA8 stride 8), `CAEWeatherAudioEntity`
  0x98 (`m_nLastThunderFrequencyIndex` +0x90; statik `m_sRainSoundL/R`
  twin-loop, `m_sfRainVolume` init -100, `m_snLastRainDropSoundID` 2).
- `CAEAudioHardware` 0xD98 (`m_bInitialised` +0x00,
  `m_bEffectsLoadingDisabled` +0x01, `m_VirtualChannelSettings` +0x210,
  `m_pBankLoader` +0xB78, `alDevice` +0xB88, `alContext` +0xB90,
  `m_pPhysicalAudioChannels[30]` +0xBF8).
- `CAESoundManager` 0x9AE0 (`m_VirtuallyPlayingSoundList[300]` CAESound
  stride 0x80 mulai +0x08, `m_PhysicallyPlayingSoundList` +0x9608).
- `CAEMP3BankLoader` 0x50; base `CAEBankLoader` di +0x08 dalam derived
  (`m_nBankSlotCount` base+0x18, `m_bInitialised` base+0x20 ⇒ derived
  +0x28, `bankIsLoading` +0x29), `bankSlots` OSArray +0x40
  (`numAlloced` +0x00, `numEntries` +0x04, `dataPtr` +0x08 dalam
  OSArray), `LoadedBankData` stride 0x20 (`Bank` +0x00, `sounds`
  OSArray +0x08, `singleSound` +0x18), `SoundData` stride 0x20
  (`buffer` +0x00, `frequency` +0x08, `length` +0x10, `info.Headroom`
  +0x1E).

### Binding global: campuran per-side dan shared (paling penting)
Init `libdtrev.so` di-neuter (`tools/neuter_init.py`), jadi semua global
rev mulai dari BSS nol; global orig ter-konstruksi oleh static-init
`libGTASA.so` saat dlopen. Lebih rumit: TU yang berbeda mengikat global
yang berbeda:
- `AEAudioHardware` dan `AESoundManager` **terdefinisi** di reversed
  (`AEAudioHardware.cpp:42`, `AESoundManager.cpp:25`) ⇒ ada salinan
  `rev_AEAudioHardware`/`rev_AESoundManager` terpisah dari orig.
  Door/Fire/Explosion/Weather meng-include header aslinya ⇒ memakai
  salinan rev; fungsi orig memakai salinan orig. Keduanya harus
  di-seed identik dan dibandingkan.
- `CAEVehicleAudioEntity.cpp` meng-include `AudioEngine.h` (opaque
  extern) tapi definisinya tetap salinan rev di atas; NAMUN
  `RequestNewSound/CancelSoundsInBankSlot/AreSoundsPlayingInBankSlot/
  AreSoundsOfThisEventPlayingForThisEntity` dideklarasikan dengan
  `asm("_ZN15CAESoundManager...")` ⇒ **fungsi orig** yang berjalan di
  atas **buffer manager rev** (self = `rev_AESoundManager`).
  `AEWaterCannonAudioEntity.cpp` dan `AETwinLoopSoundEntity.cpp`
  bahkan `extern AESoundManager[] asm("AESoundManager")` ⇒ manager
  **shared orig** untuk RequestNewSound dari water-cannon/twin-loop.
- `AudioEngine` (0x2F50) dan `AERadioTrackManager` tidak terdefinisi
  sebagai global di reversed yang ter-link untuk TU ini ⇒ **shared
  orig**; panggilan radio dari rev memutasi state yang sama dengan
  orig. Ini alasan utama kelompok radio = parsial/tidak-bisa:
  snapshot-restore wajib di antara sisi, dan efek stream-nya tetap
  tidak teramati.
- `CAEAudioEntity::m_pAudioEventVolumes` (int8*, 0xC55B70): rev =
  nullptr (BSS, init di-neuter), orig menunjuk tabel yang dimuat dari
  data game. Hampir semua Play*/AddAudioEvent mengindeksnya tanpa
  cek. Fixture **wajib** memasang tabel int8 palsu yang sama
  (≥512 entri, nilai deterministik) ke kedua sisi sebelum panggilan,
  kalau tidak rev crash / orig membaca tabel asli yang tak sebanding.
- Statik kelas (`s_DummyEngineSlots[10]`, `s_NextDummyEngineSlot`,
  `s_HelicoptorsDisabled`, `s_pPlayerDriver`,
  `s_pPlayerAttachedForRadio`, `s_pVehicleAudioSettingsForRadio`,
  `m_snLastFireFrequencyIndex`, weather rain statik) terdefinisi di
  reversed ⇒ per-side, seed identik + bandingkan. Pengecualian:
  `g_sfRainVolume` di TU vehicle adalah asm-alias ke
  `CAEWeatherAudioEntity::m_sfRainVolume` **orig** (shared) — seed/
  restore di antara sisi untuk ProcessRainOnVehicle.
- `CTimer::m_snTimeInMilliseconds` (+PauseMode, `m_FrameCounter`),
  `CWeather::Rain/WindClipped/UnderWaterness`, `CGame::currArea`,
  `TheCamera` (terdefinisi rev di Camera.cpp ⇒ per-side; tapi
  `CAESound::SetPosition` rev membaca TheCamera rev sedangkan orig
  membaca TheCamera orig): seed identik dua sisi. `rand()` libc shared:
  `srand(seed)` ulang sebelum tiap sisi (pola test_audio_util).

### Gerbang bank: kenapa fake loader membuka hampir semuanya
- `CAEAudioHardware::IsSoundBankLoaded(bank, slot)` =
  `m_pBankLoader->IsSoundBankLoaded(...)` **tanpa null-check** ⇒
  global nol (keadaan awal kedua sisi) crash. Ini, bukan OpenAL, yang
  selama ini memblokir kelompok ini.
- `CAEMP3BankLoader::IsSoundBankLoaded`: `!m_bInitialised ⇒ 0`; else
  `bankSlots[slot].Bank == bank && singleSound == -1` (tanpa cek batas
  slot). `LoadSoundBank` di hardware: `m_bEffectsLoadingDisabled ⇒
  no-op`; else loader `LoadSoundBank` yang mengantre task (mutex,
  thread loader, file .osw) — **jangan** biarkan jalur itu jalan.
- `CAESoundManager::RequestNewSound`: salin ScratchSound ke slot
  virtual bebas pertama dari 300, `m_fHeadroom =
  AEAudioHardware.GetSoundHeadroom(soundID, bankSlot)` ⇒
  `m_pBankLoader->GetSoundHeadroom` (`!m_bInitialised ⇒ 0`, else
  `sounds[sound].info.Headroom/100`, tanpa cek batas), variansi
  frekuensi via rand, lalu `RequestVirtualChannelSoundInfo` menulis
  `m_VirtualChannelSettings` hardware. Tidak ada OpenAL/channel fisik
  di jalur ini; playback fisik baru terjadi di
  `AESoundManager::Service`/`CAEAudioHardware::Service` yang tidak
  dipanggil adapter.
- Jadi fixture cukup: satu fake `CAEMP3BankLoader` (buffer 0x50,
  `m_bInitialised=1`, `bankSlots` → array 64 `LoadedBankData`, tiap
  slot `sounds` → array SoundData dengan Headroom deterministik,
  `singleSound=-1`) dipasang di `m_pBankLoader` (+0xB78) **kedua**
  hardware (orig+rev), `m_bEffectsLoadingDisabled=1` supaya
  `LoadSoundBank` jadi no-op teramati-sama, dan preset
  `bankSlots[slot].Bank` untuk pasangan bank/slot yang dicek fungsi
  (varian loaded) atau `0xFFFF` semua (varian belum-loaded).
  Pasangan konstan TERAMATI: door 51/31, explosion+fire 52/4,
  fire-kedua 138/19, water 59/0 + 39/2, weather 105/6 + 59/0,
  vehicle-static 0x8A/0x13, 0x0D/0x12, 0x4A/0x11, plus cek lain
  0x27/2, 0x4F/0x28, 0x45/0x28, 0x69/6; bank dummy/player dari
  `m_VehicleAudioSetting.DummyBank/PlayerBank` di slot
  `m_DummySlot`/slot player yang dipakai fungsi. Konflik satu slot
  dua bank dalam satu panggilan tidak bisa keduanya loaded — pilih
  preset per kasus dan catat, atau jalankan varian loaded sebagian.
- Dengan itu Play*/Process* yang "langsung" benar-benar mengantre
  sound ke daftar virtual: bandingkan 300 slot (atau N slot pertama +
  hitungan in-use), entity, ScratchSound, dan virtual-channel
  settings. Pointer SoundPtr hasil RequestNewSound menunjuk ke slot
  manager sisi masing-masing ⇒ normalisasi ke indeks slot
  `(ptr - managerBase - 8)/0x80`, pola normalisasi test_ped_vehicle_audio.
  Perhatian: water/twin-loop mengantre ke manager **shared orig** —
  snapshot-restore manager orig di antara sisi dan bandingkan
  snapshot-nya, jangan bandingkan langsung sesudah dua sisi jalan.

### Kebutuhan audio device / OpenAL
- **Tidak ada** untuk klasifikasi langsung/parsial di proposal ini:
  jangan panggil `CAEAudioHardware::Initialise` (itu yang
  `alcOpenDevice/alcCreateContext` 22050 Hz, membuat 25 channel,
  thread stream/smooth-fade, dan memuat bank/track loader dari file),
  jangan panggil `Service` hardware/manager, jangan sentuh
  `alDevice/alContext/m_pPhysicalAudioChannels` (biarkan nol).
  `libOpenAL64.so` tetap harus ada di APK karena DT_NEEDED
  `libGTASA.so` (build_apk.sh sudah menyalinnya), tapi device tidak
  pernah dibuka; tidak ada suara yang benar-benar bunyi dan itu
  memang bukan yang diuji — yang diuji keputusan logika + antrean
  virtual, persis bukti A/B yang dipakai wave sebelumnya.
- Jalur yang memang butuh device/file hidup (playback fisik, radio/
  cutscene stream, beat info) di luar 123 fungsi ini atau masuk
  tidak-bisa di bawah.

### Data cache `/sdcard/GTASA/files/audio`
- Untuk fixture fake-loader: **tidak perlu sama sekali**. Itu jalur
  yang direkomendasikan.
- Kalau integrator ingin varian bank-sungguhan (bukan syarat):
  README device-test: cache `/sdcard/GTASA` read-only, salin subset
  yang perlu ke external-files-dir app dulu, jangan modifikasi cache.
  File yang dibaca loader TERAMATI dari source: `AUDIO/CONFIG/
  BANKSLOT.DAT`, `BANKLKUP.DAT`, `PAKFILES.DAT` (CAEBankLoader::
  Initialise), `AUDIO/CONFIG/SOUNDINF.DAT` + `AUDIO/SFX/<pak>.osw`
  per entri PAKFILES (CAEMP3BankLoader::Initialise; nama pak dari
  tabel, bukan ditebak), dan hanya untuk radio/track (di luar
  kelompok ini) `AUDIO/CONFIG/STRMPAKS.DAT`, `TRAKLKUP.DAT`,
  `AUDIO/STREAMS/*`. Di cache perangkat jalur itu di bawah
  `/sdcard/GTASA/files/audio/...` (huruf kecil di filesystem,
  `AUDIO\...` di kode; pemetaan root oleh CFileMgr/OS_File data-area
  BELUM TERBUKTI untuk test APK — harus dibuktikan integrator sebelum
  mengandalkan, termasuk apakah salinan di external-files-dir terbaca
  sebagai data-area yang sama). Thread loader + mutex + ZIP .osw juga
  membuat varian ini non-deterministik waktunya; fake loader tetap
  lebih baik untuk A/B.

## Rancangan adapter (draft di 06-audio-vehicle.cpp)

Satu fixture `AudioFixture` dipakai semua kasus, reset total sebelum
tiap sisi (fork-per-case sudah mengisolasi antar kasus, tapi di dalam
kasus orig jalan dulu lalu rev — semua state bersama/per-side harus
kembali ke seed yang sama):

1. Resolve global dua sisi: `AEAudioHardware`, `AESoundManager`,
   `AudioEngine` (shared, snapshot-restore saja), statik kelas,
   `m_pAudioEventVolumes`, `CTimer::*`, `CWeather::*`, `CGame::currArea`,
   `TheCamera` (seed posisi kamera identik; SetPosition menghitung
   jarak ke kamera).
2. Seed: hardware nol + `m_bEffectsLoadingDisabled=1` +
   `m_pBankLoader=&fakeLoader` + virtual-channel settings -1;
   manager nol (300 slot bebas) atau pola in-use tertentu untuk
   Cancel/AreSoundsPlaying; fake loader seperti di atas (varian
   loaded/unloaded); tabel volume palsu; timer tetap (mis. 100000,
   varian wrap dekat 0xFFFFFFFF untuk perbandingan unsigned door/
   inhibit); `srand` tetap per sisi.
3. Entity: buffer 0x310, seed pola kata (pola test_ped_vehicle_audio)
   lalu fixup field yang di-dereference: `m_pGameEntity` → arena
   vehicle (modelIndex +0x32 dalam 400..630, m_pMat +0x18 → matriks
   arena atau nullptr, posisi +0x08), vptr entity arena untuk
   GetAircraftNearPosition slot +0xD0 (fake fn menulis CVector tetap),
   `m_VehicleAudioSetting` dari model nyata (mis. salin dari
   GetVehicleAudioSettings orig sekali saat setup kasus, atau seed
   field per varian VehicleAudioType 0..10), SoundPtr engine/surface/
   horn/siren → slot manager sisi masing-masing atau nullptr,
   twin-loop skid ter-Initialise (bank/sound/swap-time/start-percent
   bukan -1 kecuali varian rand).
4. Argumen: `cVehicleParams` arena (pVehicle/pTransmission arena,
   p_fGasPedalAudioRevs → float arena, pWheelState → int[4] arena),
   CAESound argumen arena (m_AudioEvent/m_EmittedVolume/m_Position/
   m_pAudioEntity=entity), CVector argumen, CPhysical arena,
   CWaterCannon arena (ID, PointClosestToOrigin dalam batas,
   aPointsUsed/aPoints). Indeks soundType/bankSlot/sound dijaga dalam
   domain (soundType 0..11 untuk m_EngineSounds; di luar itu OOB di
   asli juga — jangan uji OOB sebagai perilaku).
5. Panggil orig, snapshot (entity, arena, manager orig+rev, hardware
   orig+rev, statik), restore seed, panggil rev, bandingkan dengan
   normalisasi pointer-ke-slot-manager/offset-entity dan toleransi
   float framework (`expectMem/expectF32`). Return: void/float/uint8/
   pointer (normalisasi)/CVector HFA (GetAircraftNearPosition)/
   struct sret 0x24 (GetVehicleAudioSettings, x8).
6. Kasus dipecah per 1–6 entri seperti wave terakhir; entri
   Process* besar/dispatch ditaruh terakhir agar crash-nya hanya
   memblokir dirinya.

Urutan integrasi yang disarankan: (a) murni/field 20-an fungsi
(Get*Dummy*, GetFreqForIdle, CopHeli, inhibit, bank-slot statik,
Water Initialise/Clear, Explosion Update, StaticReset) — tanpa
manager pun jalan; (b) small-entity Play/Add/Update (door, explosion,
fire, water) — membuktikan fixture manager/loader; (c) vehicle
Play*/Update*Sound + Process dummy/generic; (d) parsial per fungsi
dengan fake tambahan; radio/weather-service tetap reversed.

## Alasan parsial / tidak-bisa (ringkas per kelompok)

- **StaticInitialise ×5 (parsial)**: badan hanya `LoadSoundBank(bank,
  slot)` (vehicle juga reset statik — bagian itu langsung teramati).
  Dengan effects-loading disabled, efek load tidak teramati; tanpa
  itu, mengantre task loader/file. Bukti lemah; integrator boleh
  menaikkan vehicle saja (reset statiknya nyata) atau membiarkan
  kelimanya reversed.
- **RequestBankSlot/DemandBankSlot/Initialise/Terminate/JustGotIn/
  JustGotOut/JustWrecked (parsial)**: logika slot/statik teramati,
  tapi bercampur LoadSoundBank, CancelSoundsInBankSlot di manager
  shared-vs-rev, `VehicleUsesSiren` orig di atas fake vehicle,
  radio stop (shared AudioEngine) di Terminate/JustWrecked.
- **AddAudioEvent(int,float) vehicle, UpdateParameters vehicle
  (parsial)**: banyak cabang event/cuaca/aircraft-position; sebagian
  cabang butuh state vehicle subclass/player yang belum di-fixture.
- **ProcessVehicle/ProcessSpecialVehicle/ProcessAircraft (parsial)**:
  dispatcher; membuktikan dispatch untuk satu VehicleAudioType tidak
  membuktikan semua cabang — perlu matriks type×state yang besar.
- **ProcessPlayer*Engine/Prop/Jet/Heli/SeaPlane, ProcessDummyProp/
  RCHeli/RCPlane/Hovercraft, GetAccelAndBrake, ProcessDummyTrainEngine,
  ProcessPlayerTrainBrakes (parsial)**: membaca pad pemain
  (`GetPad/GetPadFromPlayer`, s_pPlayerDriver) dan/atau kamera;
  fake pad belum ada di adapter audio (ada pola Pads di wave12/14 —
  pinjam snapshot-nya), dan state player-driven belum tentu mewakili
  jalur AI/dummy.
- **ProcessVehicleRoadNoise/Skidding, ProcessRainOnVehicle,
  ProcessBoatMovingOverWater, ProcessBoatEngine, ProcessAIHeli,
  ProcessGenericJet, ProcessPlayerBicycle (parsial)**: surface-info
  global, cuaca shared, kamera, statik bicycle — bisa di-seed, tapi
  kombinasi state-nya belum terbukti aman (mis. `g_surfaceInfos`
  indeks dari wheel-state/col-point arena).
- **Fire UpdateParameters (parsial)**: jalur playPosition=-1 dan
  fade murni langsung; jalur follow-parent memanggil
  `FxSystem_c::GetCompositeMatrix/GetPlayStatus` orig di atas buffer
  FxSystem palsu yang layout-nya belum di-fixture di sini.
- **Weather AddAudioEvent (parsial)**: thunder butuh currArea/Rain/
  PlayerNoRain (CCullZones orig membaca zona global) + bank 105/6;
  cabang diamnya langsung, cabang bunyinya belum.
- **Tidak-bisa — Vehicle Service, PlayerAboutToExitVehicleAsDriver,
  TurnOn/OffRadioForVehicle**: efek utama Start/StopRadio di
  AudioEngine/AERadioTrackManager shared + stream track; hanya
  early-return (belum initialised / bukan player driver) yang aman.
- **Tidak-bisa — Weather Service, Weather UpdateParameters**:
  twin-loop hujan + city/wind + FindPlayerPed + ProcessLineOfSight
  world + kamera + cull-zone; state hidup, bukan fixture statis.
  (StaticReset weather tetap langsung: hanya statik twin-loop.)

## Tabel 123 fungsi

Kelas: L = bisa-A/B-langsung, P = parsial, T = tidak-bisa.
Alasan singkat; detail di atas. Mangled verbatim dari ledger.

| # | Fungsi | Alamat | Ukuran | Kelas | Alasan |
|---:|---|---|---:|:---:|---|
| 1 | `CAEDoorAudioEntity::Reset()` | 0x4702EC | 28 | L | fixture manager+fake loader, antre virtual teramati |
| 2 | `CAEDoorAudioEntity::AddAudioEvent(int, CVector&, float, float)` | 0x470308 | 508 | L | fixture manager+fake loader, antre virtual teramati |
| 3 | `CAEDoorAudioEntity::PlayDoorSound(short, int, CVector&, float, float)` | 0x470504 | 364 | L | fixture manager+fake loader, antre virtual teramati |
| 4 | `CAEDoorAudioEntity::AddAudioEvent(int, CPhysical*)` | 0x470670 | 148 | L | fixture manager+fake loader, antre virtual teramati |
| 5 | `CAEDoorAudioEntity::UpdateParameters(CAESound*, short)` | 0x470704 | 376 | L | fixture manager+fake loader, antre virtual teramati |
| 6 | `CAEExplosionAudioEntity::AddAudioEvent(int, CVector&, float)` | 0x47087C | 708 | L | fixture manager+fake loader, antre virtual teramati |
| 7 | `CAEExplosionAudioEntity::UpdateParameters(CAESound*, short)` | 0x470B40 | 48 | L | fixture manager+fake loader, antre virtual teramati |
| 8 | `CAEFireAudioEntity::Terminate()` | 0x470B7C | 52 | L | fixture manager+fake loader, antre virtual teramati |
| 9 | `CAEFireAudioEntity::AddAudioEvent(int, CVector&)` | 0x470BB0 | 76 | L | fixture manager+fake loader, antre virtual teramati |
| 10 | `CAEFireAudioEntity::PlayWaterSounds(int, CVector&)` | 0x470BFC | 316 | L | fixture manager+fake loader, antre virtual teramati |
| 11 | `CAEFireAudioEntity::PlayFireSounds(int, CVector&)` | 0x470D38 | 404 | L | fixture manager+fake loader, antre virtual teramati |
| 12 | `CAEFireAudioEntity::UpdateParameters(CAESound*, short)` | 0x470ECC | 336 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 13 | `CAEVehicleAudioEntity::AddAudioEvent(int, float)` | 0x487734 | 3968 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 14 | `CAEVehicleAudioEntity::AddAudioEvent(int, CEntity*)` | 0x4886B4 | 368 | L | fixture manager+fake loader, antre virtual teramati |
| 15 | `CAEVehicleAudioEntity::GetFlyingMetalVolume(CPhysical*)` | 0x488824 | 88 | L | murni/field/statik, seed identik |
| 16 | `CAEVehicleAudioEntity::UpdateParameters(CAESound*, short)` | 0x48887C | 940 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 17 | `CAEVehicleAudioEntity::GetAircraftNearPosition()` | 0x488C28 | 108 | L | murni/field/statik, seed identik |
| 18 | `CAEVehicleAudioEntity::RequestBankSlot(short)` | 0x488C94 | 1100 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 19 | `CAEVehicleAudioEntity::StoppedUsingBankSlot(short)` | 0x4890E0 | 60 | L | murni/field/statik, seed identik |
| 20 | `CAEVehicleAudioEntity::DoesBankSlotContainThisBank(short, short)` | 0x48911C | 56 | L | murni/field/statik, seed identik |
| 21 | `CAEVehicleAudioEntity::DemandBankSlot(short)` | 0x489154 | 256 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 22 | `CAEVehicleAudioEntity::StaticGetPlayerVehicleAudioSettingsForRadio()` | 0x489258 | 16 | L | murni/field/statik, seed identik |
| 23 | `CAEVehicleAudioEntity::DisableHelicoptors()` | 0x489268 | 20 | L | murni/field/statik, seed identik |
| 24 | `CAEVehicleAudioEntity::EnableHelicoptors()` | 0x48927C | 16 | L | murni/field/statik, seed identik |
| 25 | `CAEVehicleAudioEntity::Initialise(CEntity*)` | 0x48928C | 792 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 26 | `CAEVehicleAudioEntity::GetVehicleAudioSettings(short)` | 0x4895A4 | 56 | L | murni/field/statik, seed identik |
| 27 | `CAEVehicleAudioEntity::Terminate()` | 0x4895DC | 688 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 28 | `CAEVehicleAudioEntity::PlaySkidSound(short, float, float)` | 0x48988C | 300 | L | fixture manager+fake loader, antre virtual teramati |
| 29 | `CAEVehicleAudioEntity::PlayTrainBrakeSound(short, float, float)` | 0x4899B8 | 348 | L | fixture manager+fake loader, antre virtual teramati |
| 30 | `CAEVehicleAudioEntity::Service()` | 0x489B78 | 592 | T | radio/stream atau cuaca+world live |
| 31 | `CAEVehicleAudioEntity::PlayerAboutToExitVehicleAsDriver()` | 0x489DC8 | 100 | T | radio/stream atau cuaca+world live |
| 32 | `CAEVehicleAudioEntity::JustWreckedVehicle()` | 0x489E2C | 880 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 33 | `CAEVehicleAudioEntity::JustGotInVehicleAsDriver()` | 0x48A19C | 2756 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 34 | `CAEVehicleAudioEntity::JustGotOutOfVehicleAsDriver()` | 0x48AC60 | 1004 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 35 | `CAEVehicleAudioEntity::TurnOnRadioForVehicle()` | 0x48B04C | 76 | T | radio/stream atau cuaca+world live |
| 36 | `CAEVehicleAudioEntity::TurnOffRadioForVehicle()` | 0x48B098 | 84 | T | radio/stream atau cuaca+world live |
| 37 | `CAEVehicleAudioEntity::ProcessVehicle(CPhysical*)` | 0x48B0EC | 1732 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 38 | `CAEVehicleAudioEntity::ProcessSpecialVehicle(cVehicleParams&)` | 0x48B7B0 | 356 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 39 | `CAEVehicleAudioEntity::ProcessBoatEngine(cVehicleParams&)` | 0x48B914 | 776 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 40 | `CAEVehicleAudioEntity::ProcessRainOnVehicle(cVehicleParams&)` | 0x48BC1C | 276 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 41 | `CAEVehicleAudioEntity::ProcessBoatMovingOverWater(cVehicleParams&)` | 0x48BD30 | 224 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 42 | `CAEVehicleAudioEntity::ProcessTrainTrackSound(cVehicleParams&)` | 0x48BE10 | 444 | L | fixture manager+fake loader, antre virtual teramati |
| 43 | `CAEVehicleAudioEntity::ProcessDummyTrainEngine(cVehicleParams&)` | 0x48BFCC | 696 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 44 | `CAEVehicleAudioEntity::ProcessPlayerTrainBrakes(cVehicleParams&)` | 0x48C284 | 496 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 45 | `CAEVehicleAudioEntity::UpdateGasPedalAudio(CVehicle*, int)` | 0x48C474 | 88 | L | murni/field/statik, seed identik |
| 46 | `CAEVehicleAudioEntity::ProcessVehicleRoadNoise(cVehicleParams&)` | 0x48C4CC | 612 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 47 | `CAEVehicleAudioEntity::ProcessVehicleSkidding(cVehicleParams&)` | 0x48C730 | 1012 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 48 | `CAEVehicleAudioEntity::ProcessVehicleSirenAlarmHorn(cVehicleParams&)` | 0x48CB24 | 460 | L | fixture manager+fake loader, antre virtual teramati |
| 49 | `CAEVehicleAudioEntity::ProcessPlayerVehicleEngine(cVehicleParams&)` | 0x48CCF0 | 6928 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 50 | `CAEVehicleAudioEntity::ProcessDummyVehicleEngine(cVehicleParams&)` | 0x48E800 | 344 | L | fixture manager+fake loader, antre virtual teramati |
| 51 | `CAEVehicleAudioEntity::ProcessEngineDamage(cVehicleParams&)` | 0x48E958 | 528 | L | fixture manager+fake loader, antre virtual teramati |
| 52 | `CAEVehicleAudioEntity::ProcessVehicleFlatTyre(cVehicleParams&)` | 0x48EB68 | 436 | L | fixture manager+fake loader, antre virtual teramati |
| 53 | `CAEVehicleAudioEntity::ProcessPlayerBicycle(cVehicleParams&)` | 0x48ED1C | 732 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 54 | `CAEVehicleAudioEntity::ProcessDummyBicycle(cVehicleParams&)` | 0x48EFF8 | 712 | L | fixture manager+fake loader, antre virtual teramati |
| 55 | `CAEVehicleAudioEntity::ProcessAircraft(cVehicleParams&)` | 0x48F2C0 | 672 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 56 | `CAEVehicleAudioEntity::ProcessMovingParts(cVehicleParams&)` | 0x48F560 | 572 | L | fixture manager+fake loader, antre virtual teramati |
| 57 | `CAEVehicleAudioEntity::ProcessReverseGear(cVehicleParams&)` | 0x48F79C | 224 | L | fixture manager+fake loader, antre virtual teramati |
| 58 | `CAEVehicleAudioEntity::ProcessNitro(cVehicleParams&)` | 0x48F87C | 440 | L | fixture manager+fake loader, antre virtual teramati |
| 59 | `CAEVehicleAudioEntity::ProcessPlayerCombine(cVehicleParams&)` | 0x48FA34 | 204 | L | fixture manager+fake loader, antre virtual teramati |
| 60 | `CAEVehicleAudioEntity::ProcessDummyStateTransition(short, float, cVehicleParams&)` | 0x48FB00 | 3960 | L | fixture manager+fake loader, antre virtual teramati |
| 61 | `CAEVehicleAudioEntity::IsAccInhibited(cVehicleParams&)` | 0x490A78 | 116 | L | murni/field/statik, seed identik |
| 62 | `CAEVehicleAudioEntity::IsAccInhibitedForTime()` | 0x490B38 | 28 | L | murni/field/statik, seed identik |
| 63 | `CAEVehicleAudioEntity::InhibitAccForTime(unsigned int)` | 0x490B54 | 24 | L | murni/field/statik, seed identik |
| 64 | `CAEVehicleAudioEntity::IsCrzInhibitedForTime()` | 0x490B6C | 28 | L | murni/field/statik, seed identik |
| 65 | `CAEVehicleAudioEntity::InhibitCrzForTime(unsigned int)` | 0x490B88 | 24 | L | murni/field/statik, seed identik |
| 66 | `CAEVehicleAudioEntity::GetAccelAndBrake(cVehicleParams&)` | 0x490BA0 | 120 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 67 | `CAEVehicleAudioEntity::CancelVehicleEngineSound(short)` | 0x490C18 | 224 | L | fixture manager+fake loader, antre virtual teramati |
| 68 | `CAEVehicleAudioEntity::GetFreqForPlayerEngineSound(cVehicleParams&, short)` | 0x490CF8 | 856 | L | murni/field/statik, seed identik |
| 69 | `CAEVehicleAudioEntity::GetVolForPlayerEngineSound(cVehicleParams&, short)` | 0x491050 | 268 | L | murni/field/statik, seed identik |
| 70 | `CAEVehicleAudioEntity::RequestNewPlayerCarEngineSound(short, float, float)` | 0x49115C | 916 | L | fixture manager+fake loader, antre virtual teramati |
| 71 | `CAEVehicleAudioEntity::UpdateVehicleEngineSound(short, float, float)` | 0x4914F0 | 32 | L | fixture manager+fake loader, antre virtual teramati |
| 72 | `CAEVehicleAudioEntity::JustFinishedAccelerationLoop()` | 0x491510 | 136 | L | murni/field/statik, seed identik |
| 73 | `CAEVehicleAudioEntity::GetVolumeForDummyIdle(float, float)` | 0x491598 | 268 | L | murni/field/statik, seed identik |
| 74 | `CAEVehicleAudioEntity::GetFrequencyForDummyIdle(float, float)` | 0x4916A4 | 212 | L | murni/field/statik, seed identik |
| 75 | `CAEVehicleAudioEntity::GetVolumeForDummyRev(float, float)` | 0x491778 | 252 | L | murni/field/statik, seed identik |
| 76 | `CAEVehicleAudioEntity::GetFrequencyForDummyRev(float, float)` | 0x491874 | 216 | L | murni/field/statik, seed identik |
| 77 | `CAEVehicleAudioEntity::StartVehicleEngineSound(short, float, float)` | 0x49194C | 256 | L | fixture manager+fake loader, antre virtual teramati |
| 78 | `CAEVehicleAudioEntity::PlayReverseSound(short, float, float)` | 0x491A4C | 288 | L | fixture manager+fake loader, antre virtual teramati |
| 79 | `CAEVehicleAudioEntity::CopHeli()` | 0x491B80 | 24 | L | murni/field/statik, seed identik |
| 80 | `CAEVehicleAudioEntity::GetFreqForIdle(float)` | 0x491B98 | 216 | L | murni/field/statik, seed identik |
| 81 | `CAEVehicleAudioEntity::PlayRoadNoiseSound(short, float, float)` | 0x491C70 | 296 | L | fixture manager+fake loader, antre virtual teramati |
| 82 | `CAEVehicleAudioEntity::PlayFlatTyreSound(short, float, float)` | 0x491D98 | 296 | L | fixture manager+fake loader, antre virtual teramati |
| 83 | `CAEVehicleAudioEntity::GetVehicleDriveWheelSkidValue(CVehicle*, int, float, cTransmission*, float)` | 0x491EC0 | 164 | L | murni/field/statik, seed identik |
| 84 | `CAEVehicleAudioEntity::GetVehicleNonDriveWheelSkidValue(CVehicle*, int, cTransmission*, float)` | 0x491F64 | 128 | L | murni/field/statik, seed identik |
| 85 | `CAEVehicleAudioEntity::ProcessPlayerJet(cVehicleParams&)` | 0x491FE4 | 808 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 86 | `CAEVehicleAudioEntity::ProcessPlayerProp(cVehicleParams&)` | 0x49230C | 1708 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 87 | `CAEVehicleAudioEntity::ProcessDummyJet(cVehicleParams&)` | 0x4929B8 | 228 | L | fixture manager+fake loader, antre virtual teramati |
| 88 | `CAEVehicleAudioEntity::ProcessAIProp(cVehicleParams&)` | 0x492A9C | 1064 | L | fixture manager+fake loader, antre virtual teramati |
| 89 | `CAEVehicleAudioEntity::ProcessDummyProp(cVehicleParams&)` | 0x492EC4 | 1712 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 90 | `CAEVehicleAudioEntity::ProcessPlayerHeli(cVehicleParams&)` | 0x493574 | 1180 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 91 | `CAEVehicleAudioEntity::ProcessAIHeli(cVehicleParams&)` | 0x493A10 | 1336 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 92 | `CAEVehicleAudioEntity::ProcessDummyHeli(cVehicleParams&)` | 0x493F48 | 1040 | L | fixture manager+fake loader, antre virtual teramati |
| 93 | `CAEVehicleAudioEntity::ProcessPlayerSeaPlane(cVehicleParams&)` | 0x494358 | 1056 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 94 | `CAEVehicleAudioEntity::ProcessDummySeaPlane(cVehicleParams&)` | 0x494778 | 452 | L | fixture manager+fake loader, antre virtual teramati |
| 95 | `CAEVehicleAudioEntity::ProcessGenericJet(unsigned char, cVehicleParams&, float, float, float, float, float)` | 0x49493C | 1188 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 96 | `CAEVehicleAudioEntity::PlayAircraftSound(short, short, short, float, float)` | 0x494DE0 | 624 | L | fixture manager+fake loader, antre virtual teramati |
| 97 | `CAEVehicleAudioEntity::GetBaseVolumeForBicycleTyre(float)` | 0x495050 | 212 | L | murni/field/statik, seed identik |
| 98 | `CAEVehicleAudioEntity::PlayBicycleSound(short, short, short, float, float)` | 0x495124 | 624 | L | fixture manager+fake loader, antre virtual teramati |
| 99 | `CAEVehicleAudioEntity::GetHornState(unsigned char*, cVehicleParams&)` | 0x4953FC | 208 | L | murni/field/statik, seed identik |
| 100 | `CAEVehicleAudioEntity::PlayHornOrSiren(unsigned char, unsigned char, unsigned char, cVehicleParams&)` | 0x4954CC | 1200 | L | fixture manager+fake loader, antre virtual teramati |
| 101 | `CAEVehicleAudioEntity::StopGenericEngineSound(short)` | 0x49597C | 64 | L | fixture manager+fake loader, antre virtual teramati |
| 102 | `CAEVehicleAudioEntity::UpdateBoatSound(short, short, short, float, float)` | 0x4959BC | 576 | L | fixture manager+fake loader, antre virtual teramati |
| 103 | `CAEVehicleAudioEntity::UpdateTrainSound(short, short, short, float, float)` | 0x495BFC | 552 | L | fixture manager+fake loader, antre virtual teramati |
| 104 | `CAEVehicleAudioEntity::ProcessDummyRCHeli(cVehicleParams&)` | 0x495E28 | 864 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 105 | `CAEVehicleAudioEntity::ProcessDummyRCCar(cVehicleParams&)` | 0x496188 | 532 | L | fixture manager+fake loader, antre virtual teramati |
| 106 | `CAEVehicleAudioEntity::ProcessDummyRCPlane(cVehicleParams&)` | 0x49639C | 860 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 107 | `CAEVehicleAudioEntity::ProcessDummyHovercraft(cVehicleParams&)` | 0x4966F8 | 832 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 108 | `CAEVehicleAudioEntity::ProcessDummyGolfCart(cVehicleParams&)` | 0x496A38 | 636 | L | fixture manager+fake loader, antre virtual teramati |
| 109 | `CAEVehicleAudioEntity::UpdateGenericVehicleSound(short, short, short, short, float, float, float)` | 0x496CB4 | 268 | L | fixture manager+fake loader, antre virtual teramati |
| 110 | `CAEWaterCannonAudioEntity::Initialise(CWaterCannon*)` | 0x496DD4 | 24 | L | murni/field/statik, seed identik |
| 111 | `CAEWaterCannonAudioEntity::ClearSplashInfo()` | 0x496DEC | 16 | L | murni/field/statik, seed identik |
| 112 | `CAEWaterCannonAudioEntity::Terminate()` | 0x496DFC | 84 | L | fixture manager+fake loader, antre virtual teramati |
| 113 | `CAEWaterCannonAudioEntity::UpdateGenericWaterCannonSound(unsigned char, short, short, short, float, float, CVector, float)` | 0x496E50 | 268 | L | fixture manager+fake loader, antre virtual teramati |
| 114 | `CAEWaterCannonAudioEntity::Service()` | 0x496FB4 | 880 | L | fixture manager+fake loader, antre virtual teramati |
| 115 | `CAEWeatherAudioEntity::StaticReset()` | 0x4994A0 | 88 | L | fixture manager+fake loader, antre virtual teramati |
| 116 | `CAEWeatherAudioEntity::Service()` | 0x4994F8 | 1832 | T | radio/stream atau cuaca+world live |
| 117 | `CAEWeatherAudioEntity::UpdateParameters(CAESound*, short)` | 0x499C20 | 2564 | T | radio/stream atau cuaca+world live |
| 118 | `CAEWeatherAudioEntity::AddAudioEvent(int)` | 0x49A624 | 732 | P | pad/kamera/surface/cuaca/radio/dispatch/FxSystem |
| 119 | `CAEVehicleAudioEntity::StaticInitialise()` | 0x559450 | 164 | P | hanya LoadSoundBank (+reset statik vehicle) |
| 120 | `CAEExplosionAudioEntity::StaticInitialise()` | 0x5594F4 | 20 | P | hanya LoadSoundBank (+reset statik vehicle) |
| 121 | `CAEWeatherAudioEntity::StaticInitialise()` | 0x559508 | 20 | P | hanya LoadSoundBank (+reset statik vehicle) |
| 122 | `CAEDoorAudioEntity::StaticInitialise()` | 0x55951C | 20 | P | hanya LoadSoundBank (+reset statik vehicle) |
| 123 | `CAEFireAudioEntity::StaticInitialise()` | 0x559530 | 20 | P | hanya LoadSoundBank (+reset statik vehicle) |

Mangled (untuk DT_TEST, urut tabel):

- `_ZN18CAEDoorAudioEntity5ResetEv` (L)
- `_ZN18CAEDoorAudioEntity13AddAudioEventEiR7CVectorff` (L)
- `_ZN18CAEDoorAudioEntity13PlayDoorSoundEsiR7CVectorff` (L)
- `_ZN18CAEDoorAudioEntity13AddAudioEventEiP9CPhysical` (L)
- `_ZN18CAEDoorAudioEntity16UpdateParametersEP8CAESounds` (L)
- `_ZN23CAEExplosionAudioEntity13AddAudioEventEiR7CVectorf` (L)
- `_ZN23CAEExplosionAudioEntity16UpdateParametersEP8CAESounds` (L)
- `_ZN18CAEFireAudioEntity9TerminateEv` (L)
- `_ZN18CAEFireAudioEntity13AddAudioEventEiR7CVector` (L)
- `_ZN18CAEFireAudioEntity15PlayWaterSoundsEiR7CVector` (L)
- `_ZN18CAEFireAudioEntity14PlayFireSoundsEiR7CVector` (L)
- `_ZN18CAEFireAudioEntity16UpdateParametersEP8CAESounds` (P)
- `_ZN21CAEVehicleAudioEntity13AddAudioEventEif` (P)
- `_ZN21CAEVehicleAudioEntity13AddAudioEventEiP7CEntity` (L)
- `_ZN21CAEVehicleAudioEntity20GetFlyingMetalVolumeEP9CPhysical` (L)
- `_ZN21CAEVehicleAudioEntity16UpdateParametersEP8CAESounds` (P)
- `_ZN21CAEVehicleAudioEntity23GetAircraftNearPositionEv` (L)
- `_ZN21CAEVehicleAudioEntity15RequestBankSlotEs` (P)
- `_ZN21CAEVehicleAudioEntity20StoppedUsingBankSlotEs` (L)
- `_ZN21CAEVehicleAudioEntity27DoesBankSlotContainThisBankEss` (L)
- `_ZN21CAEVehicleAudioEntity14DemandBankSlotEs` (P)
- `_ZN21CAEVehicleAudioEntity43StaticGetPlayerVehicleAudioSettingsForRadioEv` (L)
- `_ZN21CAEVehicleAudioEntity18DisableHelicoptorsEv` (L)
- `_ZN21CAEVehicleAudioEntity17EnableHelicoptorsEv` (L)
- `_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity` (P)
- `_ZN21CAEVehicleAudioEntity23GetVehicleAudioSettingsEs` (L)
- `_ZN21CAEVehicleAudioEntity9TerminateEv` (P)
- `_ZN21CAEVehicleAudioEntity13PlaySkidSoundEsff` (L)
- `_ZN21CAEVehicleAudioEntity19PlayTrainBrakeSoundEsff` (L)
- `_ZN21CAEVehicleAudioEntity7ServiceEv` (T)
- `_ZN21CAEVehicleAudioEntity32PlayerAboutToExitVehicleAsDriverEv` (T)
- `_ZN21CAEVehicleAudioEntity18JustWreckedVehicleEv` (P)
- `_ZN21CAEVehicleAudioEntity24JustGotInVehicleAsDriverEv` (P)
- `_ZN21CAEVehicleAudioEntity27JustGotOutOfVehicleAsDriverEv` (P)
- `_ZN21CAEVehicleAudioEntity21TurnOnRadioForVehicleEv` (T)
- `_ZN21CAEVehicleAudioEntity22TurnOffRadioForVehicleEv` (T)
- `_ZN21CAEVehicleAudioEntity14ProcessVehicleEP9CPhysical` (P)
- `_ZN21CAEVehicleAudioEntity21ProcessSpecialVehicleER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity17ProcessBoatEngineER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity20ProcessRainOnVehicleER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity26ProcessBoatMovingOverWaterER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity22ProcessTrainTrackSoundER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity23ProcessDummyTrainEngineER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity24ProcessPlayerTrainBrakesER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity19UpdateGasPedalAudioEP8CVehiclei` (L)
- `_ZN21CAEVehicleAudioEntity23ProcessVehicleRoadNoiseER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity22ProcessVehicleSkiddingER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity28ProcessVehicleSirenAlarmHornER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity26ProcessPlayerVehicleEngineER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity25ProcessDummyVehicleEngineER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity19ProcessEngineDamageER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity22ProcessVehicleFlatTyreER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity20ProcessPlayerBicycleER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity19ProcessDummyBicycleER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity15ProcessAircraftER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity18ProcessMovingPartsER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity18ProcessReverseGearER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity12ProcessNitroER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity20ProcessPlayerCombineER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity27ProcessDummyStateTransitionEsfR14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity14IsAccInhibitedER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity21IsAccInhibitedForTimeEv` (L)
- `_ZN21CAEVehicleAudioEntity17InhibitAccForTimeEj` (L)
- `_ZN21CAEVehicleAudioEntity21IsCrzInhibitedForTimeEv` (L)
- `_ZN21CAEVehicleAudioEntity17InhibitCrzForTimeEj` (L)
- `_ZN21CAEVehicleAudioEntity16GetAccelAndBrakeER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity24CancelVehicleEngineSoundEs` (L)
- `_ZN21CAEVehicleAudioEntity27GetFreqForPlayerEngineSoundER14cVehicleParamss` (L)
- `_ZN21CAEVehicleAudioEntity26GetVolForPlayerEngineSoundER14cVehicleParamss` (L)
- `_ZN21CAEVehicleAudioEntity30RequestNewPlayerCarEngineSoundEsff` (L)
- `_ZN21CAEVehicleAudioEntity24UpdateVehicleEngineSoundEsff` (L)
- `_ZN21CAEVehicleAudioEntity28JustFinishedAccelerationLoopEv` (L)
- `_ZN21CAEVehicleAudioEntity21GetVolumeForDummyIdleEff` (L)
- `_ZN21CAEVehicleAudioEntity24GetFrequencyForDummyIdleEff` (L)
- `_ZN21CAEVehicleAudioEntity20GetVolumeForDummyRevEff` (L)
- `_ZN21CAEVehicleAudioEntity23GetFrequencyForDummyRevEff` (L)
- `_ZN21CAEVehicleAudioEntity23StartVehicleEngineSoundEsff` (L)
- `_ZN21CAEVehicleAudioEntity16PlayReverseSoundEsff` (L)
- `_ZN21CAEVehicleAudioEntity7CopHeliEv` (L)
- `_ZN21CAEVehicleAudioEntity14GetFreqForIdleEf` (L)
- `_ZN21CAEVehicleAudioEntity18PlayRoadNoiseSoundEsff` (L)
- `_ZN21CAEVehicleAudioEntity17PlayFlatTyreSoundEsff` (L)
- `_ZN21CAEVehicleAudioEntity29GetVehicleDriveWheelSkidValueEP8CVehicleifP13cTransmissionf` (L)
- `_ZN21CAEVehicleAudioEntity32GetVehicleNonDriveWheelSkidValueEP8CVehicleiP13cTransmissionf` (L)
- `_ZN21CAEVehicleAudioEntity16ProcessPlayerJetER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity17ProcessPlayerPropER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity15ProcessDummyJetER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity13ProcessAIPropER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity16ProcessDummyPropER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity17ProcessPlayerHeliER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity13ProcessAIHeliER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity16ProcessDummyHeliER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity21ProcessPlayerSeaPlaneER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity20ProcessDummySeaPlaneER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity17ProcessGenericJetEhR14cVehicleParamsfffff` (P)
- `_ZN21CAEVehicleAudioEntity17PlayAircraftSoundEsssff` (L)
- `_ZN21CAEVehicleAudioEntity27GetBaseVolumeForBicycleTyreEf` (L)
- `_ZN21CAEVehicleAudioEntity16PlayBicycleSoundEsssff` (L)
- `_ZN21CAEVehicleAudioEntity12GetHornStateEPhR14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity15PlayHornOrSirenEhhhR14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity22StopGenericEngineSoundEs` (L)
- `_ZN21CAEVehicleAudioEntity15UpdateBoatSoundEsssff` (L)
- `_ZN21CAEVehicleAudioEntity16UpdateTrainSoundEsssff` (L)
- `_ZN21CAEVehicleAudioEntity18ProcessDummyRCHeliER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity17ProcessDummyRCCarER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity19ProcessDummyRCPlaneER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity22ProcessDummyHovercraftER14cVehicleParams` (P)
- `_ZN21CAEVehicleAudioEntity20ProcessDummyGolfCartER14cVehicleParams` (L)
- `_ZN21CAEVehicleAudioEntity25UpdateGenericVehicleSoundEssssfff` (L)
- `_ZN25CAEWaterCannonAudioEntity10InitialiseEP12CWaterCannon` (L)
- `_ZN25CAEWaterCannonAudioEntity15ClearSplashInfoEv` (L)
- `_ZN25CAEWaterCannonAudioEntity9TerminateEv` (L)
- `_ZN25CAEWaterCannonAudioEntity29UpdateGenericWaterCannonSoundEhsssff7CVectorf` (L)
- `_ZN25CAEWaterCannonAudioEntity7ServiceEv` (L)
- `_ZN21CAEWeatherAudioEntity11StaticResetEv` (L)
- `_ZN21CAEWeatherAudioEntity7ServiceEv` (T)
- `_ZN21CAEWeatherAudioEntity16UpdateParametersEP8CAESounds` (T)
- `_ZN21CAEWeatherAudioEntity13AddAudioEventEi` (P)
- `_ZN21CAEVehicleAudioEntity16StaticInitialiseEv` (P)
- `_ZN23CAEExplosionAudioEntity16StaticInitialiseEv` (P)
- `_ZN21CAEWeatherAudioEntity16StaticInitialiseEv` (P)
- `_ZN18CAEDoorAudioEntity16StaticInitialiseEv` (P)
- `_ZN18CAEFireAudioEntity16StaticInitialiseEv` (P)
