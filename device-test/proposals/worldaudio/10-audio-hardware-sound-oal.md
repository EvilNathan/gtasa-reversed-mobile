# Proposal adapter A/B — 10 AUDIO-HARDWARE-SOUND-OAL (133 fungsi)

Worker 10/10 slice WORLD/STREAMING+AUDIO, harness verified
gtasa-reversed-mobile. Kelompok: CAEAudioHardware(36),
CAESound(17), OALSource(14), CAESoundManager(12),
CAEAudioChannel(11), CAEStaticChannel(10), (no class)(9),
CAETwinLoopSoundEntity(9), OALBuffer(7) = 125, ditambah sisa
Audio di luar 5 kelompok audio CAEGlobalWeaponAudioEntity(4) +
CAEPedWeaponAudioEntity(4) = **133**, semuanya subsistem Audio
di `ledger/functions-arm64.csv` status `reversed` (belum
verified; total Audio belum-verified 631 dari 820, verified 189).

Draft adapter: `10-audio-hardware-sound-oal.cpp` di direktori
yang sama (5 case DT_TEST, syntax-check host lolos, **belum**
diintegrasikan ke `native/tests/`, belum build APK, belum jalan
di perangkat). Aturan keras dipatuhi: hanya dua file proposal
ini yang ditulis; tidak ada file bersama disentuh, tidak
commit/push, tidak perangkat/ADB, kode reversed tidak diubah.

## 1. Ringkasan klasifikasi

| Kelas | Bisa-A/B-langsung (L) | Parsial (P) | Tidak-bisa (T) | Total |
|---|---:|---:|---:|---:|
| CAEAudioHardware | 12 | 23 | 1 | 36 |
| CAESound | 2 | 15 | 0 | 17 |
| OALSource | 1 | 13 | 0 | 14 |
| CAESoundManager | 3 | 9 | 0 | 12 |
| CAEAudioChannel | 2 | 8 | 1 | 11 |
| CAEStaticChannel | 1 | 9 | 0 | 10 |
| (no class) | 2 | 5 | 2 | 9 |
| CAETwinLoopSoundEntity | 3 | 6 | 0 | 9 |
| OALBuffer | 0 | 7 | 0 | 7 |
| CAEGlobalWeaponAudioEntity | 1 | 2 | 1 | 4 |
| CAEPedWeaponAudioEntity | 0 | 4 | 0 | 4 |
| **Total** | **27** | **101** | **5** | **133** |

Definisi:
- **L (bisa-A/B-langsung)**: pola yang sudah ada cukup —
  objek fabrikasi di-seed identik (test_audio_util /
  test_ped_vehicle_audio), argumen edge+acak, banding
  return+byte objek+arena; tanpa device/context OpenAL, tanpa
  file cache, tanpa thread. Seeding global per sisi yang sudah
  terbukti polanya (mis. CTimer/TheCamera, srand sebelum tiap
  sisi) termasuk L.
- **P (parsial)**: bisa A/B tetapi hanya subset jalur dan/atau
  butuh infrastruktur harness tambahan: fake vtable, fake
  loader/entity, seeding banyak global per sisi, context
  OpenAL nyata per sisi, normalisasi pointer/ID/alokasi,
  bracket waktu. Simbol hanya boleh naik `verified` bila
  integrator menerima cakupan jalur yang benar-benar
  dijalankan sebagai bukti (konvensi harness: simbol verified
  bila ada varian lulus — kejujuran cakupan dicatat di
  RESULTS.md per wave).
- **T (tidak-bisa)**: butuh lifecycle game/thread/file/device
  hidup, atau memanggilnya merusak proses
  (`__cxx_global_array_dtor`, D0 abstrak `brk`), atau state
  statik lokal tak bisa di-reset/di-seed sehingga jalur
  bermakna tak reproduksibel terisolasi. Tetap `reversed`
  dengan alasan tercatat.

## 2. Temuan infrastruktur (yang menentukan desain adapter)

### 2.1 OpenAL: dua implementasi, bukan satu device bersama
TERAMATI: entry point OpenAL ada **di dalam** libGTASA.so
(ledger Library/CRT: `alGenSources` 0x308B94, `alGenBuffers`
0x2EE240, `alcOpenDevice` 0x2FFCF0, `AudioSetHRTF` 0x2F8FE8,
`PauseOpenSLES` 0x2F9228, dst) dan kode reversed membawa
implementasinya sendiri di `source/library/openal/` yang di
libdtrev.so menjadi `rev_al*`/`rev_alc*` (objcopy
`--redefine-syms` di build_apk.sh menamai ulang definisi dan
referensinya). Konsekuensi:
- State AL (device, context, source/buffer pool, listener)
  orig vs rev **terpisah**. Yang bersama hanya backend audio
  perangkat (OpenSL ES/AudioTrack) dan prosesnya.
- ID source/buffer kedua sisi dari pool berbeda: **jangan**
  bandingkan ID bitwise. Normalisasi ke nonzero/berubah, atau
  query state per sisi (`alGetSourcei` orig vs `rev_alGetSourcei`)
  dan bandingkan hasil query-nya.
- `libOpenAL64.so` tetap wajib ada di APK (build_apk.sh
  menyalinnya; DT_NEEDED libGTASA), tetapi adapter tidak perlu
  dlopen terpisah.
- Integrator wajib verifikasi di build: `grep ^al
  build/defined.txt` — bila ada `al*` yang tidak terdefinisi di
  libgtarev.a, referensi rev akan jatuh ke stub `ret`
  (gen_stubs.py) atau simbol orig, dan A/B jalur itu jadi
  tidak sah. (Wave 8 RESULTS.md mencatat perbaikan "OpenAL
  extern-C linkage"; periksa ulang sebelum percaya.)
- Tanpa context current, `alGenSources`/`alBufferData`/
  `alSource*` diperkirakan error/no-op di kedua sisi (BELUM
  TERBUKTI di perangkat). Jalur tanpa-context berguna dan
  deterministik untuk field objek (mis. `ObtainSource` tetap
  `activeSources.Add(this)` walau sourceId tetap 0 — quirk
  TERAMATI), tetapi quirk baca-tak-terinisialisasi
  (`CAEAudioChannel::GetCurrentPlaybackPosition` membaca
  `offset` lokal tak terinisialisasi bila `alGetSourcei`
  gagal) **tidak** bisa dibandingkan tanpa context nyata.

### 2.2 Global per sisi harus di-seed dua kali
Karena rev_ terpisah, setiap global yang disentuh badan fungsi
ada dua salinan. Pola seeding sudah ada (m_sfLogLookup di
test_audio_util; pool/modelInfo di test_ped_vehicle_audio):
`c.orig<T*>("Nama")` vs `c.rev<T*>("Nama")` (rev_ ditambah
otomatis). Global relevan kelompok ini:
`AEAudioHardware` (0xBA9640), `AESoundManager` (0xBAC900),
`AESmoothFadeThread` (0xBAA3D8), `g_numSoundChannelsUsed`,
`trashMutex`, `OALBase::trashCan`/`livingCount`
(`_ZN7OALBase8trashCanE`/`_ZN7OALBase11livingCountE`),
`OALSource::activeSources` (`_ZN9OALSource13activeSourcesE`),
`CTimer::*` (`_ZN6CTimer22m_snTimeInMillisecondsE`,
`...31m_snTimeInMillisecondsPauseModeE`, `14m_FrameCounterE`,
`11m_UserPauseE`, `11m_CodePauseE`, `13ms_fTimeScaleE`),
`TheCamera` (0xBBA8D0, size 0xDB0), `loaderTasks`/
`finishedTasks`/`loaderMutex`/`loaderSemaphore`/
`killLoaderThread`/`SkipBankLoader`, `isPostLoading`/
`PostLoadingTimer`, `CAEAudioEntity::m_pAudioEventVolumes`
(`_ZN14CAEAudioEntity20m_pAudioEventVolumesE`),
`gfRocketFrequencyVariations`, `pFogHorn`/`pWaterfall`,
`CReferences::pEmptyList` (`_ZN11CReferences10pEmptyListE`),
`CWeather::WeatherRegion`/`Foggyness_SF`, `AudioEngine`,
`AECutsceneTrackManager`. Simbol data tidak ada di ledger
fungsi; nama mangled di atas diturunkan dari deklarasi source
— integrator verifikasi resolve-nya (c.check) sebelum percaya,
dan catat yang gagal resolve sebagai failure, bukan diam-diam
lewat.
- `rand()` sebaliknya adalah libc proses yang **sama**:
  `srand(seed)` sebelum panggilan tiap sisi (pola
  audio_utility_random). Ini mencakup CalculateFrequency,
  RequestNewSound (variance), TwinLoop swap/startPercent,
  PickAmbientGunFire, ServiceAmbientGunFire.
- `OS_TimeMS()` jam nyata bersama dan maju antar sisi:
  IsPostLoading/SetPostLoadingTimer hanya deterministik
  dengan timer jauh di lampau/depan atau perbandingan bracket.

### 2.3 Fake vtable / fake objek untuk delegasi
Banyak fungsi mendelegasi. Dua jenis:
- **Virtual** (bisa diintersep fake vtable adapter):
  CAEAudioChannel slot [2]=Service [3]=IsSoundPlaying
  [4]=GetPlayTime [5]=GetLength [6]=Play [7]=SynchPlayback
  [8]=Stop [9]=SetFrequencyScalingFactor (vtable
  0x82F520, address point +0x10; D2/D0 di [0]/[1]);
  CAEAudioEntity slot [0]=UpdateParameters;
  CAEStreamingDecoder GetHeader di +0x48 (slot 9);
  deleting-dtor OALBase slot [1] untuk OALService.
  Draft .cpp menyediakan fake channel vtable + record.
- **Direct non-virtual** (tidak bisa diintersep; callee asli
  jalan di objek fabrikasi): CAEMP3BankLoader::* dari
  CAEAudioHardware, CAEStreamThread::* embedded,
  CAEStaticChannel::SetAudioBuffer, CAESound::* dari
  TwinLoop/SoundManager, CAEWeaponAudioEntity::* dari
  Global/PedWeapon, CEntity::RegisterReference/
  CleanUpOldReference, CAESmoothFadeThread::RequestFade/
  SetBufferVolume pada global per sisi. Adapter harus
  men-seed objek/global callee agar deterministik (fake loader
  bankSlots, fake entity pReferences, SmoothFade
  initialised/disabled, dst) — inilah alasan mayoritas P.
- Objek yang dispatch virtual pada `this` (mis.
  CAEStaticChannel::GetPlayTime -> IsSoundPlaying) butuh vptr
  per sisi: `_ZTV16CAEStaticChannel` orig vs rev_; bandingkan
  objek dengan masking qword vptr (pola maskDifferingPtrs).
- C1/C2 dan D1/D2 alias alamat sama: satu case mendaftarkan
  kedua mangled (pola test_audio_util). D0 deleting-dtor:
  alokasi heap terpisah per sisi, bandingkan efek samping
  global/field objek lain, bukan memori yang sudah dibebaskan.
  Pengecualian CAEAudioChannel D0 = `brk #1` di asli (T).

### 2.4 Ukuran/offset kunci (TERAMATI VALIDATE_* header)
CAEAudioHardware 0xD98 (allocation list +0x4C, requested vol
+0x88, linear +0x100, freq scaling +0x178, virtual settings
+0x210, loop times +0x6C0, sound lengths +0x918, bass
+0xB70/+0xB74, m_pBankLoader +0xB78, alDevice +0xB88,
alContext +0xB90, m_pStreamingChannel +0xB98, m_streamThread
+0xBA0 size 0x58, physical channels +0xBF8[30], gBeatInfo
+0xCE8); CAESound 0x80; CAESoundManager 0x9AE0 (300 slot
+0x08 stride 0x80, physically list +0x9608, channel position
+0x9610, prioritised +0x9618); CAEAudioChannel 0x38
(oalSource +0x08, m_fVol +0x20, m_bPaused +0x24, frequency
+0x28, originalFrequency +0x2C, looping/shouldStop/
shouldPlay +0x30..0x32); CAEStaticChannel 0x68 (needData
+0x33, needFade +0x34, shouldPlay +0x35, loop start/end
+0x38/+0x3C, bufSize warisan +0x18, pAudioData +0x58,
soundID/bankSlotID tertukar +0x60/+0x64); OALSource 0x40
(sourceId +0x0C, type +0x10, oalBuffer +0x18, queuedBuffers
+0x20, posOffset +0x30, curVolume +0x34, curState +0x38,
wasStopped +0x3C); OALBuffer 0x18 (bufferId +0x0C,
preloopBufferId +0x10, bufferSize +0x14; refCount base
+0x08); CAETwinLoopSoundEntity 0xC8 (ScratchSound +0x10,
bank/first/second +0x90.., swapTime +0xAC, playingFirst
+0xB0, first/second ptr +0xB8/+0xC0);
CAEGlobal/CAEPedWeaponAudioEntity 0xC8; CAEMP3BankLoader
0x50 (abs: bankSlotCount +0x20, bankCount +0x22,
m_bInitialised +0x28, bankIsLoading +0x29, zipFiles +0x30,
bankSlots +0x40; LoadedBankData 0x20, SoundData 0x20);
TheCamera placeable translate +0x08, m_pMat +0x18, ActiveCam
+0x5F, Cams +0x178 stride 0x228 Mode +0x0E.

## 3. Kebutuhan OpenAL device/context di APK test

Untuk 27 L + sebagian besar P: **tidak ada** kebutuhan baru —
APK yang ada (libGTASA.so + libSCAnd.so + libOpenAL64.so di
jniLibs, fork-per-case, timeout 25 dtk/case di loader) cukup.
Tidak perlu izin Android tambahan untuk playback; tidak perlu
Activity/UI berubah.

Untuk jalur AL nyata (OALBuffer/OALSource penuh,
InitOpenALListener, PauseOpenAL/SetHRTF device-nyata,
GetCurrentPlaybackPosition, Play/Pause/Unqueue dengan state
nyata) kebutuhan adapter, bukan APK:
1. Buka device/context **per sisi secara berurutan** di child
   yang sama: orig `CAEAudioHardware::InitOpenALListener` pada
   objek fabrikasi (atau alcOpenDevice/alcCreateContext orig
   langsung), jalankan sisi orig, query state, lalu
   alcMakeContextCurrent(nullptr)+alcDestroyContext+
   alcCloseDevice orig; ulangi dengan rev_. Jangan biarkan dua
   context current bersamaan; context current itu per-thread.
   Atribut asli {ALC_FREQUENCY=4103, 22050, 0}, listener gain
   0.5, posisi/velocity 0, orientation {0,1,0, 0,0,1},
   AL_DISTANCE_MODEL=AL_NONE, trashMutex=OS_MutexCreate.
2. Bandingkan hasil query (listener gain/pos/orientation,
   source state/gain/position/looping/buffer, buffer
   size/frequency/channels via alGetBufferi), bukan handle/ID.
   Playback position/state sesudah Play bersifat timing:
   hanya assert kasar (state PLAYING segera sesudah Play
   dengan buffer cukup panjang; offset dalam rentang), bukan
   bitwise — atau pakai buffer sangat panjang + Pause segera.
   Loopback device (alcLoopbackOpenDeviceSOFT ada di ledger)
   adalah alternatif deterministik untuk render, tetapi
   BELUM TERBUKTI backend-nya aktif di build ini; jangan
   jadikan syarat.
3. Cleanup wajib di akhir case (destroy context/close device
   kedua sisi, kosongkan trashCan/activeSources seed) agar
   case berikutnya di child baru tidak mewarisi device sibuk;
   fork-per-case sudah mengisolasi crash, tetapi backend audio
   perangkat adalah sumber daya bersama antar child yang
   berurutan.
4. Risiko perangkat: membuka device bisa gagal/lambat di
   emulator/headless atau saat audio fokus direbut; adapter
   harus mencatat kegagalan buka sebagai failure terpisah
   (bukan crash) dan jalur tanpa-context tetap dijalankan
   sebagai varian lain. Timeout case 25 dtk cukup untuk
   buka/tutup device beberapa kali; jangan loop ratusan kali
   buka-tutup dalam satu case.

## 4. Kebutuhan data cache

Untuk L/P fabrikasi: **tidak perlu data cache sama sekali** —
bank/sound/buffer semuanya arena sintetik (PCM nol/sinus
kecil buatan adapter untuk SetAudioData/OALBuffer).
Data cache (`/sdcard/GTASA`, read-only; salin subset ke
external files dir APK test dulu, jangan ubah cache — aturan
device-test/README.md) hanya relevan untuk jalur yang
sengaja diklasifikasikan T/P-berat:
- `CAEAudioHardware::Initialise` penuh: CAEMP3BankLoader::
  Initialise membaca `AUDIO\CONFIG\BANKSLOT.DAT`,
  `AUDIO\CONFIG\BANKLKUP.DAT`, `AUDIO\CONFIG\PAKFILES.DAT`
  + `AUDIO\SFX\*.osw` (ZIP_FileCreate) +
  `AUDIO/CONFIG/SOUNDINF.DAT`; CAEMP3TrackLoader membaca
  `AUDIO\CONFIG\STRMPAKS.DAT`, `TRAKLKUP.DAT`, `TRKHEAD.DAT`
  dan stream `AUDIO\STREAMS\Track_%03d.mp3`. Plus thread
  BankLoader/SmoothFade/Stream hidup. Rekomendasi: tetap T,
  jangan tarik cache hanya untuk ini.
- LoadSoundBank/LoadSound jalur antre penuh + BankLoadingThread
  + LoadTask::Load: butuh .osw nyata agar task selesai;
  jalur guard/sudah-loaded/antre-saja (tanpa menjalankan
  thread) cukup fabrikasi — itu yang diusulkan P.
- PlaySound dengan buffer bank nyata: tidak perlu; fake
  loader mengembalikan OALBuffer fabrikasi.
Catatan: path file di kode memakai campuran `AUDIO\...` dan
`AUDIO/...`; CFileMgr/OS_File* yang menyelesaikan ke cache.
Adapter fabrikasi menghindari seluruh permukaan ini.

## 5. Rencana adapter per kelompok

Draft .cpp sudah mengimplementasikan: hw field-murni (12 L),
hw fake channel/loader (GetChannelPlayTimes, StopSound,
PauseAllSounds, RescaleChannelVolumes, Is/GetStatus/Headroom
loader, Load* jalur aman), CAESound math/posisi/Initialise,
SoundManager scan/cancel/reset (physical null), channel/
static/OAL field + ReplaceTrack/SwapEndianness/TwinLoop
field/PickAmbientGunFire. Sisanya P mengikuti pola yang sama:

- **CAEAudioHardware P sisa**: GetBeatInfo (fake decoder
  vtable + fake streaming channel; beat table arena termasuk
  Time<0, playTime -7 quirk, BeatNumber lama), PlaySound
  (fake loader -> buffer fabrikasi; channel StaticChannel
  fabrikasi + Play virtual fake; normalisasi oalSource
  teralokasi + g_numSoundChannelsUsed/livingCount per sisi),
  Service (seed OALService global kosong, fake channel,
  fake loader UpdateVirtualChannels/Service dengan settings
  -1, streamThread mutex null — OS_MutexObtain/Release
  adalah stub no-op 4 byte di build terkunci TERAMATI di
  AEAudioChannel.cpp, verifikasi ulang untuk mutex stream),
  Terminate (fake deleting-dtor, SmoothFade global thread
  null, alc* handle null + varian device nyata),
  InitOpenALListener/PauseOpenAL/SetHRTF (§3),
  PlayTrack/StartTrackPlayback/GetTrackPlayTime (fake
  streaming channel), SetChannelPosition (oalSource fake
  sourceId preset; query posisi source per sisi bila context).
- **CAESound P sisa**: copy ctor/operator=/Register/
  Unregister/StopSound/StopSoundAndForget/SoundHasFinished/
  UpdateParameters/NewVPSLentry — fake entity (type != 1 atau
  flag 0x440 di +0x2A, pReferences +0x38, node arena,
  pEmptyList per sisi), fake audio-entity vtable slot 0,
  global AEAudioHardware + fake loader untuk headroom,
  rand reseed untuk CalculateFrequency di NewVPSLentry.
  Perhatian quirk: m_bAudioHardwareAware + padding tidak
  disalin copy/operator= (seed sentinel membuktikannya).
- **OALSource/OALBuffer P**: dua varian tanpa-context dan
  context-nyata (§3). Seed refCount>1 untuk Release yang tidak
  masuk trashCan, dan refCount==1 + trashCan/trashMutex per
  sisi untuk jalur trash. Dtor: sourceId 0 vs nyata,
  type preloop (buffer tidak di-release — quirk), queuedBuffers
  arena malloc (elemen tidak di-release), activeSources seed
  berisi `this` agar Remove(Find) sah. SetData/SetZero/
  SetAudioData: bandingkan field + isi buffer hanya lewat
  query AL yang tersedia (tidak ada alGetBufferData di AL
  standar; isi PCM tidak teramati langsung — catat batas ini).
- **CAESoundManager P sisa**: Initialise (global hardware
  m_nAvailableChannels + allocation list seed; alokasi array
  dinormalisasi, isi dibandingkan; CTimer seed; jalur <11
  channel langsung), RequestNewSound (slot bebas/penuh,
  headroom fake loader, rand reseed, virtual settings global
  hardware dibandingkan), Terminate (delete[] cookie
  PhysicallyPlayingSound difabrikasi: alokasi 8+n*2 simpan
  count di ptr-8; array int16 tanpa cookie; nullptr aman),
  Service (paling berat: allocated kecil 2-4, env front-end
  agar bebas kamera, frameDelay 0, fake channel di hardware
  global, fake loader; prioritisation + PlaySound/SetChannel*
  teramati lewat field hardware global + record fake channel).
- **CAEAudioChannel/StaticChannel P sisa**: SetVolume/
  SetFrequency/SetFrequencyScalingFactor/IsBufferPlaying/
  GetCurrentPlaybackPosition/SetPosition + Static
  Service/Stop/SynchPlayback/SetAudioData/SetAudioBuffer/
  GetPlayTime/IsSoundPlaying jalur AL — oalSource fake
  (sourceId/curState/type preset), global AESmoothFadeThread
  per sisi di-seed varian (belum initialised / disabled /
  enabled dengan slot kosong; m_nSmoothFades <= 64),
  g_numSoundChannelsUsed + trashCan per sisi, CTimer seed
  untuk SynchPlayback. GetPlayTime butuh vptr per sisi.
- **TwinLoop P**: PlayTwinLoopSound/UpdateTwinLoopSound/
  SwapSounds/UpdateParameters/StopSound/StopSoundAndForget —
  global AESoundManager slot bebas + AEAudioHardware fake
  loader + TheCamera/CTimer + rand reseed; pointer hasil
  RequestNewSound dinormalisasi jadi offset slot dalam global
  manager per sisi.
- **Global/PedWeapon P**: AddAudioEvent/ProjectileFire/
  Initialise/Terminate/Service — fake ped/physical arena
  (placeable translate/matrix, weapon slot ped+0x730 stride
  32, current weapon index ped+0x8DC, flags ped+0x585,
  intelligence ped+0x538 untuk GetTaskSwim), global
  manager/hardware/AudioEngine seed (IsLoadingTuneActive
  lewat frontend entity field — verifikasi offsetnya saat
  integrasi), m_pAudioEventVolumes arena per sisi,
  gfRocketFrequencyVariations seed. Event no-op/di luar
  rentang/physical null adalah jalur L di dalam case P ini.
  ReportChainsawEvent memanggil FindPlayerPed(-1) dua kali
  (quirk) — jalur chainsaw butuh global player ped seed atau
  dibatasi ke bank-belum-loaded; catat sebagai sub-jalur P.
- **(no class) P**: AddLoaderTask/HasLoadTask (loaderTasks
  per sisi seed; semaphore: buat via OS_SemaphoreCreate
  orig/rev atau buktikan Post pada handle null aman — BELUM
  TERBUKTI, jangan asumsikan), OALService (trashCan fake
  OALBase vtable deleting-dtor record + activeSources fake
  source; perhatikan urutan swap-remove quirk), IsPostLoading/
  SetPostLoadingTimer (§2.2 bracket waktu; cutscene manager
  global seed field aktifnya).

## 6. Yang tidak bisa (5) dan alasannya

1. `CAEAudioHardware::Initialise` — rantai penuh loader file
   cache + thread BankLoader (dilaunch di ctor loader) +
   SmoothFade/Stream thread + device AL + 25 channel.
   Jalur gagal-tanpa-cache hanya membuktikan return 0 +
   alokasi bocor; terlalu lemah dan tetap meluncurkan thread.
2. `CAEAudioChannel::~CAEAudioChannel` D0 — asli `brk #1`
   (kelas abstrak tak pernah di-delete lewat base), rev
   deleting-dtor nyata; A/B pasti crash sisi orig. Struktural
   saja. (D1/D2 P seperti di atas.)
3. `BankLoadingThread` — loop thread semaphore/sleep 10 dtk/
   LoadTask::Load file IO; hanya return-segera bila
   killLoaderThread preset yang trivial.
4. `__cxx_global_array_dtor` (Audio) — duplikat struktural
   4 byte; memanggilnya menghancurkan global TU. Sama seperti
   46 duplikat di RESULTS.md structural failures.
5. `CAEGlobalWeaponAudioEntity::ServiceAmbientGunFire` —
   state machine 6 state di statik lokal fungsi (State/
   GunShots/Weapon/Delay/LastTime) yang tak bisa di-reset/
   di-seed dari adapter, ditambah weather/kamera/player/
   rand/ReportWeaponEvent/request ambient. Jalur gate
   pertama (region/frame-counter) bisa dibuat deterministik
   di fork child segar, tetapi itu hanya membuktikan early
   return; tidak direkomendasikan sebagai bukti verified.

## 7. Klasifikasi per fungsi (133)

L = bisa-A/B-langsung, P = parsial, T = tidak-bisa.

### CAEAudioHardware (36)
| Fungsi | Addr | Kelas | Alasan / adapter |
|---|---|---|---|
| `CAEAudioHardware::AllocateChannels(unsigned short)` | 0x558B70 | L | field murni / delegasi kosong (SetBassEQ) / embedded streamThread field; seed objek fabrikasi |
| `CAEAudioHardware::CAEAudioHardware()` | 0x46C680 | L | field murni / delegasi kosong (SetBassEQ) / embedded streamThread field; seed objek fabrikasi |
| `CAEAudioHardware::CAEAudioHardware()` | 0x46C680 | L | field murni / delegasi kosong (SetBassEQ) / embedded streamThread field; seed objek fabrikasi |
| `CAEAudioHardware::DisableBassEq()` | 0x46DAA4 | L | field murni / delegasi kosong (SetBassEQ) / embedded streamThread field; seed objek fabrikasi |
| `CAEAudioHardware::EnableBassEq()` | 0x46DAB4 | L | field murni / delegasi kosong (SetBassEQ) / embedded streamThread field; seed objek fabrikasi |
| `CAEAudioHardware::GetActiveTrackID()` | 0x46D3F0 | L | field murni / delegasi kosong (SetBassEQ) / embedded streamThread field; seed objek fabrikasi |
| `CAEAudioHardware::GetBeatInfo(tBeatInfo*)` | 0x46D400 | P | fake decoder vtable GetHeader(+0x48) + fake streaming channel GetPlayTime |
| `CAEAudioHardware::GetChannelPlayTimes(short, short*)` | 0x46D198 | P | fake channel vtable GetPlayTime; jaga clientChannel/allocated kecil (quirk alloc-1) |
| `CAEAudioHardware::GetPlayingTrackID()` | 0x46D3F8 | L | field murni / delegasi kosong (SetBassEQ) / embedded streamThread field; seed objek fabrikasi |
| `CAEAudioHardware::GetSoundBankLoadingStatus(unsigned short, short)` | 0x46D250 | P | delegasi direct ke fake CAEMP3BankLoader (bankSlots arena) / embedded streamThread; seed field |
| `CAEAudioHardware::GetSoundHeadroom(unsigned short, short)` | 0x46D308 | P | delegasi direct ke fake CAEMP3BankLoader (bankSlots arena) / embedded streamThread; seed field |
| `CAEAudioHardware::GetSoundLoadingStatus(unsigned short, unsigned short, short)` | 0x46D384 | P | delegasi direct ke fake CAEMP3BankLoader (bankSlots arena) / embedded streamThread; seed field |
| `CAEAudioHardware::GetTrackLengthMs()` | 0x46D3D4 | L | field murni / delegasi kosong (SetBassEQ) / embedded streamThread field; seed objek fabrikasi |
| `CAEAudioHardware::GetTrackPlayTime()` | 0x46D3CC | P | invalid/no-channel=-8 langsung; jalur main via fake channel GetPlayTime virtual |
| `CAEAudioHardware::GetVirtualChannelSoundLengths(short*)` | 0x46D340 | L | field murni / delegasi kosong (SetBassEQ) / embedded streamThread field; seed objek fabrikasi |
| `CAEAudioHardware::GetVirtualChannelSoundLoopStartTimes(short*)` | 0x46D354 | L | field murni / delegasi kosong (SetBassEQ) / embedded streamThread field; seed objek fabrikasi |
| `CAEAudioHardware::InitOpenALListener()` | 0x46C9F8 | P | device/context AL nyata per sisi, banding listener state + handle non-null, cleanup manual |
| `CAEAudioHardware::Initialise()` | 0x46C890 | T | loader file/cache + thread SmoothFade/Stream + AL device; ctor loader meluncurkan BankLoadingThread |
| `CAEAudioHardware::IsSoundBankLoaded(unsigned short, short)` | 0x46D248 | P | delegasi direct ke fake CAEMP3BankLoader (bankSlots arena) / embedded streamThread; seed field |
| `CAEAudioHardware::IsSoundLoaded(unsigned short, unsigned short, short)` | 0x46D37C | P | delegasi direct ke fake CAEMP3BankLoader (bankSlots arena) / embedded streamThread; seed field |
| `CAEAudioHardware::LoadSound(unsigned short, unsigned short, short)` | 0x46D368 | P | delegasi direct ke fake CAEMP3BankLoader (bankSlots arena) / embedded streamThread; seed field |
| `CAEAudioHardware::LoadSoundBank(unsigned short, short)` | 0x46D234 | P | delegasi direct ke fake CAEMP3BankLoader (bankSlots arena) / embedded streamThread; seed field |
| `CAEAudioHardware::PauseAllSounds()` | 0x46DB58 | P | fake channel vtable SetFrequencyScalingFactor; jalur m_bInitialised=0 langsung |
| `CAEAudioHardware::PauseOpenAL(int)` | 0x46CAC4 | P | alDevice=null langsung; device nyata perlu InitOpenALListener dulu |
| `CAEAudioHardware::PlaySound(short, unsigned short, unsigned short, unsigned short, short, short, float)` | 0x46D040 | P | fake loader bankSlots->OALBuffer + StaticChannel SetAudioBuffer direct (alloc OALSource, AL) + Play virtual fake |
| `CAEAudioHardware::PlayTrack(unsigned int, int, unsigned int, char, bool, bool)` | 0x46D38C | P | track ter-removed langsung (IsRemovedTrack); selain itu embedded streamThread + fake channel GetPlayTime |
| `CAEAudioHardware::RescaleChannelVolumes()` | 0x46CC48 | P | fake channel vtable IsSoundPlaying/GetPlayTime/GetLength/SetFreqScaling; SetVolume direct dgn oalSource=null |
| `CAEAudioHardware::ResumeAllSounds()` | 0x46DBB8 | P | =RescaleChannelVolumes bila initialised; jalur 0 langsung |
| `CAEAudioHardware::Service()` | 0x46CB9C | P | OALService global seed kosong + Rescale + fake channel Synch/Service + fake loader UpdateVirtualChannels/Service + streamThread.Check |
| `CAEAudioHardware::SetBassSetting(signed char, float)` | 0x46DA8C | L | field murni / delegasi kosong (SetBassEQ) / embedded streamThread field; seed objek fabrikasi |
| `CAEAudioHardware::SetChannelPosition(short, unsigned short, CVector*, unsigned char)` | 0x46D298 | P | guard + channel SetPosition direct; oalSource null / sourceId preset + alSource3f |
| `CAEAudioHardware::SetHRTF(int)` | 0x46CAB4 | P | alDevice=null langsung; device nyata perlu InitOpenALListener dulu |
| `CAEAudioHardware::StartTrackPlayback()` | 0x46D3A4 | P | fake streaming-channel vtable Play (tanpa null-check di asli) |
| `CAEAudioHardware::StopSound(short, unsigned short)` | 0x46D258 | P | guard langsung; jalur aktif fake channel vtable Stop |
| `CAEAudioHardware::StopTrack()` | 0x46D3C4 | L | field murni / delegasi kosong (SetBassEQ) / embedded streamThread field; seed objek fabrikasi |
| `CAEAudioHardware::Terminate()` | 0x46CAD4 | P | seed AESmoothFadeThread per sisi (thread null), fake vtable deleting-dtor channel/loader, alc* dgn handle null |

### CAESound (17)
| Fungsi | Addr | Kelas | Alasan / adapter |
|---|---|---|---|
| `CAESound::CAESound(CAESound&)` | 0x483418 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::CAESound(CAESound&)` | 0x483418 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::CalculateFrequency()` | 0x483848 | L | rand() libc bersama: srand(seed) sebelum tiap sisi (pola test_audio_util) |
| `CAESound::CalculateVolume()` | 0x483C08 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::GetRelativePlaybackFrequencyWithDoppler()` | 0x483CBC | L | front-end tanpa doppler; selain itu doppler statis, seed TheCamera nol (just-switched=0) |
| `CAESound::GetRelativePosition(CVector*)` | 0x483C90 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::GetSlowMoFrequencyScalingFactor()` | 0x483CFC | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::Initialise(short, short, CAEAudioEntity*, CVector, float, float, float, float, unsigned char, unsigned short, float, short)` | 0x4836D4 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::NewVPSLentry()` | 0x4837D8 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::RegisterWithPhysicalEntity(CEntity*)` | 0x483994 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::SetPosition(CVector)` | 0x4832B0 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::SoundHasFinished()` | 0x483AD0 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::StopSound()` | 0x483938 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::StopSoundAndForget()` | 0x4839E4 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::UnregisterWithPhysicalEntity()` | 0x483554 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::UpdateParameters(short)` | 0x483890 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |
| `CAESound::operator=(CAESound&)` | 0x483584 | P | seed TheCamera/CTimer per sisi dan/atau fake entity (Register/CleanUpOldReference) / fake audio-entity vtable / global AEAudioHardware |

### OALSource (14)
| Fungsi | Addr | Kelas | Alasan / adapter |
|---|---|---|---|
| `OALSource::GetVolume()` | 0x33A874 | L | murni log(curVolume); edge 0/negatif/NaN/inf |
| `OALSource::ObtainSource()` | 0x33A378 | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |
| `OALSource::Pause()` | 0x33A72C | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |
| `OALSource::Play()` | 0x33A750 | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |
| `OALSource::QueueBuffer(OALBuffer*)` | 0x33A65C | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |
| `OALSource::SetBuffer(OALBuffer*)` | 0x33A57C | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |
| `OALSource::SetData(void*, unsigned int, unsigned int, unsigned int)` | 0x33A47C | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |
| `OALSource::SetVolume(float)` | 0x33A8A0 | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |
| `OALSource::SetZero(unsigned int, unsigned int)` | 0x33A5E4 | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |
| `OALSource::UnqueueBuffers()` | 0x33A274 | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |
| `OALSource::Update()` | 0x339D6C | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |
| `OALSource::~OALSource()` | 0x33A13C | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |
| `OALSource::~OALSource()` | 0x33A13C | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |
| `OALSource::~OALSource()` | 0x33A354 | P | AL source/buffer: sourceId preset atau context nyata; global activeSources/livingCount per sisi; normalisasi ID/pointer |

### CAESoundManager (12)
| Fungsi | Addr | Kelas | Alasan / adapter |
|---|---|---|---|
| `CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(short, CAEAudioEntity*)` | 0x484B7C | L | scan 300 slot embedded; seed pola slot, argumen pointer arena |
| `CAESoundManager::AreSoundsOfThisEventPlayingForThisEntityAndPhysical(short, CAEAudioEntity*, CPhysical*)` | 0x484BDC | L | scan 300 slot embedded; seed pola slot, argumen pointer arena |
| `CAESoundManager::AreSoundsPlayingInBankSlot(short)` | 0x484B2C | L | scan 300 slot embedded; seed pola slot, argumen pointer arena |
| `CAESoundManager::CancelSoundsInBankSlot(short, unsigned char)` | 0x484D8C | P | seed 300 slot + global AEAudioHardware/CTimer; fake entity utk Cancel/Reset; alokasi dinormalisasi |
| `CAESoundManager::CancelSoundsOfThisEventPlayingForThisEntity(short, CAEAudioEntity*)` | 0x484C48 | P | seed 300 slot + global AEAudioHardware/CTimer; fake entity utk Cancel/Reset; alokasi dinormalisasi |
| `CAESoundManager::CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(short, CAEAudioEntity*, CPhysical*)` | 0x484CDC | P | seed 300 slot + global AEAudioHardware/CTimer; fake entity utk Cancel/Reset; alokasi dinormalisasi |
| `CAESoundManager::CancelSoundsOwnedByAudioEntity(CAEAudioEntity*, unsigned char)` | 0x484E18 | P | seed 300 slot + global AEAudioHardware/CTimer; fake entity utk Cancel/Reset; alokasi dinormalisasi |
| `CAESoundManager::Initialise()` | 0x558F70 | P | seed 300 slot + global AEAudioHardware/CTimer; fake entity utk Cancel/Reset; alokasi dinormalisasi |
| `CAESoundManager::RequestNewSound(CAESound*)` | 0x484A2C | P | seed 300 slot + global AEAudioHardware/CTimer; fake entity utk Cancel/Reset; alokasi dinormalisasi |
| `CAESoundManager::Reset()` | 0x483DB0 | P | seed 300 slot + global AEAudioHardware/CTimer; fake entity utk Cancel/Reset; alokasi dinormalisasi |
| `CAESoundManager::Service()` | 0x483E18 | P | seed 300 slot + global AEAudioHardware/CTimer; fake entity utk Cancel/Reset; alokasi dinormalisasi |
| `CAESoundManager::Terminate()` | 0x483D54 | P | seed 300 slot + global AEAudioHardware/CTimer; fake entity utk Cancel/Reset; alokasi dinormalisasi |

### CAEAudioChannel (11)
| Fungsi | Addr | Kelas | Alasan / adapter |
|---|---|---|---|
| `CAEAudioChannel::ConvertFromBytesToMS(unsigned int)` | 0x46BFC4 | L | m_originalFrequency seed (termasuk 0); delegasi utility terverifikasi |
| `CAEAudioChannel::ConvertFromMsToBytes(unsigned int)` | 0x46BFE8 | L | m_originalFrequency seed (termasuk 0); delegasi utility terverifikasi |
| `CAEAudioChannel::GetCurrentPlaybackPosition()` | 0x46BF80 | P | oalSource fake (sourceId/curState preset) + global AESmoothFadeThread/g_numSoundChannelsUsed/trashCan per sisi; AL tanpa/dgn context |
| `CAEAudioChannel::IsBufferPlaying()` | 0x46BED0 | P | oalSource fake (sourceId/curState preset) + global AESmoothFadeThread/g_numSoundChannelsUsed/trashCan per sisi; AL tanpa/dgn context |
| `CAEAudioChannel::SetFrequency(unsigned int)` | 0x46C17C | P | oalSource fake (sourceId/curState preset) + global AESmoothFadeThread/g_numSoundChannelsUsed/trashCan per sisi; AL tanpa/dgn context |
| `CAEAudioChannel::SetFrequencyScalingFactor(float)` | 0x46BFFC | P | oalSource fake (sourceId/curState preset) + global AESmoothFadeThread/g_numSoundChannelsUsed/trashCan per sisi; AL tanpa/dgn context |
| `CAEAudioChannel::SetPosition(CVector*)` | 0x46BF30 | P | oalSource fake (sourceId/curState preset) + global AESmoothFadeThread/g_numSoundChannelsUsed/trashCan per sisi; AL tanpa/dgn context |
| `CAEAudioChannel::SetVolume(float)` | 0x46BDF8 | P | oalSource fake (sourceId/curState preset) + global AESmoothFadeThread/g_numSoundChannelsUsed/trashCan per sisi; AL tanpa/dgn context |
| `CAEAudioChannel::~CAEAudioChannel()` | 0x46BCE8 | P | oalSource fake (sourceId/curState preset) + global AESmoothFadeThread/g_numSoundChannelsUsed/trashCan per sisi; AL tanpa/dgn context |
| `CAEAudioChannel::~CAEAudioChannel()` | 0x46BCE8 | P | oalSource fake (sourceId/curState preset) + global AESmoothFadeThread/g_numSoundChannelsUsed/trashCan per sisi; AL tanpa/dgn context |
| `CAEAudioChannel::~CAEAudioChannel()` | 0x46BDF4 | T | asli bare brk #1 (kelas abstrak); rev deleting-dtor nyata — A/B akan crash sisi orig |

### CAEStaticChannel (10)
| Fungsi | Addr | Kelas | Alasan / adapter |
|---|---|---|---|
| `CAEStaticChannel::GetLength()` | 0x4856B4 | L | ConvertFromBytesToMS(m_dwBufSize) trunc int16; seed field |
| `CAEStaticChannel::GetPlayTime()` | 0x485664 | P | vptr per sisi (dispatch virtual IsSoundPlaying) + oalSource fake + global SmoothFade/g_num/CTimer; AL |
| `CAEStaticChannel::IsSoundPlaying()` | 0x4855EC | P | vptr per sisi (dispatch virtual IsSoundPlaying) + oalSource fake + global SmoothFade/g_num/CTimer; AL |
| `CAEStaticChannel::Play(short, signed char, float)` | 0x48501C | P | vptr per sisi (dispatch virtual IsSoundPlaying) + oalSource fake + global SmoothFade/g_num/CTimer; AL |
| `CAEStaticChannel::Service()` | 0x485558 | P | vptr per sisi (dispatch virtual IsSoundPlaying) + oalSource fake + global SmoothFade/g_num/CTimer; AL |
| `CAEStaticChannel::SetAudioBuffer(OALBuffer*, unsigned short, short, short, unsigned short)` | 0x485360 | P | vptr per sisi (dispatch virtual IsSoundPlaying) + oalSource fake + global SmoothFade/g_num/CTimer; AL |
| `CAEStaticChannel::SetAudioData(void*, unsigned int, unsigned short, short, short, unsigned short)` | 0x4850C0 | P | vptr per sisi (dispatch virtual IsSoundPlaying) + oalSource fake + global SmoothFade/g_num/CTimer; AL |
| `CAEStaticChannel::Stop()` | 0x4856D0 | P | vptr per sisi (dispatch virtual IsSoundPlaying) + oalSource fake + global SmoothFade/g_num/CTimer; AL |
| `CAEStaticChannel::SynchPlayback()` | 0x485494 | P | vptr per sisi (dispatch virtual IsSoundPlaying) + oalSource fake + global SmoothFade/g_num/CTimer; AL |
| `CAEStaticChannel::~CAEStaticChannel()` | 0x484FC0 | P | vptr per sisi (dispatch virtual IsSoundPlaying) + oalSource fake + global SmoothFade/g_num/CTimer; AL |

### (no class) (9)
| Fungsi | Addr | Kelas | Alasan / adapter |
|---|---|---|---|
| `AddLoaderTask(LoadTask*)` | 0x33764C | P | global loaderTasks/loaderMutex/loaderSemaphore per sisi di-seed; banding isi/kapasitas OSArray |
| `BankLoadingThread(void*)` | 0x3377D8 | T | loop thread: semaphore wait, sleep 10 dtk, LoadTask::Load file IO; hanya jalur kill-preset yg trivial |
| `HasLoadTask(ZIPFile*, int, int, int)` | 0x337728 | P | global loaderTasks per sisi di-seed fake task arena; slot argumen diabaikan (quirk) |
| `IsPostLoading()` | 0x49AB74 | P | global isPostLoading/PostLoadingTimer/TheCamera[0x43]/cutscene seed; timer jauh lampau/depan agar OS_TimeMS deterministik |
| `OALService()` | 0x339C5C | P | global trashCan/activeSources per sisi: fake OALBase vtable deleting-dtor + fake source preloop/non-preloop |
| `ReplaceTrack(int, int*)` | 0x47B1E0 | L | murni tabel range; out-ptr tak disentuh saat miss |
| `SetPostLoadingTimer(int)` | 0x49ABF8 | P | OS_TimeMS beda antar sisi: banding flag=1 + timer dalam bracket, bukan bitwise |
| `__cxx_global_array_dtor` | 0x234678 | T | duplikat struktural 4 byte; memanggilnya menghancurkan global — jangan dipanggil |
| `void SwapEndianness<tTrackLookup>(tTrackLookup*)` | 0x3395E8 | L | bare ret; buffer tak berubah termasuk nullptr |

### CAETwinLoopSoundEntity (9)
| Fungsi | Addr | Kelas | Alasan / adapter |
|---|---|---|---|
| `CAETwinLoopSoundEntity::DoSoundsSwitchThisFrame()` | 0x4873C4 | L | seed CTimer pause-mode per sisi; unsigned > |
| `CAETwinLoopSoundEntity::GetEmittedVolume()` | 0x4876A4 | L | field + pointer arena; -100 bila tak ada yg aktif |
| `CAETwinLoopSoundEntity::PlayTwinLoopSound(CVector, float, float, float, float, unsigned short)` | 0x48741C | P | global AESoundManager/AEAudioHardware + TheCamera/CTimer seed + rand reseed; pointer slot dinormalisasi offset |
| `CAETwinLoopSoundEntity::SetEmittedVolume(float)` | 0x487674 | L | field + pointer arena |
| `CAETwinLoopSoundEntity::StopSound()` | 0x4873E0 | P | global AESoundManager/AEAudioHardware + TheCamera/CTimer seed + rand reseed; pointer slot dinormalisasi offset |
| `CAETwinLoopSoundEntity::StopSoundAndForget()` | 0x4871F0 | P | global AESoundManager/AEAudioHardware + TheCamera/CTimer seed + rand reseed; pointer slot dinormalisasi offset |
| `CAETwinLoopSoundEntity::SwapSounds()` | 0x487340 | P | global AESoundManager/AEAudioHardware + TheCamera/CTimer seed + rand reseed; pointer slot dinormalisasi offset |
| `CAETwinLoopSoundEntity::UpdateParameters(CAESound*, short)` | 0x487270 | P | global AESoundManager/AEAudioHardware + TheCamera/CTimer seed + rand reseed; pointer slot dinormalisasi offset |
| `CAETwinLoopSoundEntity::UpdateTwinLoopSound(CVector, float, float)` | 0x4875CC | P | global AESoundManager/AEAudioHardware + TheCamera/CTimer seed + rand reseed; pointer slot dinormalisasi offset |

### OALBuffer (7)
| Fungsi | Addr | Kelas | Alasan / adapter |
|---|---|---|---|
| `OALBuffer::OALBuffer(void*, unsigned int, unsigned int, unsigned int)` | 0x339DE8 | P | alGenBuffers/alBufferData/alDeleteBuffers: tanpa context vs context nyata; livingCount per sisi; ID dinormalisasi |
| `OALBuffer::OALBuffer(void*, unsigned int, unsigned int, unsigned int)` | 0x339DE8 | P | alGenBuffers/alBufferData/alDeleteBuffers: tanpa context vs context nyata; livingCount per sisi; ID dinormalisasi |
| `OALBuffer::OALBuffer(void*, unsigned int, void*, unsigned int, unsigned int, unsigned int)` | 0x339E88 | P | alGenBuffers/alBufferData/alDeleteBuffers: tanpa context vs context nyata; livingCount per sisi; ID dinormalisasi |
| `OALBuffer::OALBuffer(void*, unsigned int, void*, unsigned int, unsigned int, unsigned int)` | 0x339E88 | P | alGenBuffers/alBufferData/alDeleteBuffers: tanpa context vs context nyata; livingCount per sisi; ID dinormalisasi |
| `OALBuffer::~OALBuffer()` | 0x339FEC | P | alGenBuffers/alBufferData/alDeleteBuffers: tanpa context vs context nyata; livingCount per sisi; ID dinormalisasi |
| `OALBuffer::~OALBuffer()` | 0x339FEC | P | alGenBuffers/alBufferData/alDeleteBuffers: tanpa context vs context nyata; livingCount per sisi; ID dinormalisasi |
| `OALBuffer::~OALBuffer()` | 0x33A06C | P | alGenBuffers/alBufferData/alDeleteBuffers: tanpa context vs context nyata; livingCount per sisi; ID dinormalisasi |

### CAEGlobalWeaponAudioEntity (4)
| Fungsi | Addr | Kelas | Alasan / adapter |
|---|---|---|---|
| `CAEGlobalWeaponAudioEntity::AddAudioEvent(int, eWeaponType, CPhysical*)` | 0x47262C | P | global AESoundManager/AEAudioHardware/AudioEngine + m_pAudioEventVolumes seed + fake physical/entity |
| `CAEGlobalWeaponAudioEntity::PickAmbientGunFire(int&, eWeaponType&, int&)` | 0x473398 | L | rand reseed per sisi; 3 out-ref |
| `CAEGlobalWeaponAudioEntity::ProjectileFire(eWeaponType, CPhysical*, int)` | 0x47268C | P | global AESoundManager/AEAudioHardware/AudioEngine + m_pAudioEventVolumes seed + fake physical/entity |
| `CAEGlobalWeaponAudioEntity::ServiceAmbientGunFire()` | 0x472904 | T | state machine statik lokal tak bisa di-reset/di-seed + weather/kamera/player/rand/ReportWeaponEvent; jalur gate saja terlalu lemah sbg bukti |

### CAEPedWeaponAudioEntity (4)
| Fungsi | Addr | Kelas | Alasan / adapter |
|---|---|---|---|
| `CAEPedWeaponAudioEntity::AddAudioEvent(int)` | 0x4798B8 | P | fake ped arena (weapon slot/flags/intelligence) + global manager/hardware/AudioEngine |
| `CAEPedWeaponAudioEntity::Initialise(CEntity*)` | 0x47992C | P | fake ped arena (weapon slot/flags/intelligence) + global manager/hardware/AudioEngine |
| `CAEPedWeaponAudioEntity::Service()` | 0x479964 | P | fake ped arena (weapon slot/flags/intelligence) + global manager/hardware/AudioEngine |
| `CAEPedWeaponAudioEntity::Terminate()` | 0x479958 | P | fake ped arena (weapon slot/flags/intelligence) + global manager/hardware/AudioEngine |


## 8. Langkah integrasi yang disarankan

1. Salin draft ke `device-test/native/tests/test_audio_hw.cpp`
   (gen_includes.py memungut DT_TEST dari native/tests/*.cpp;
   build_apk.sh mengompilasi glob yang sama). Periksa
   `build/defined.txt` untuk al*/alc* rev (§2.1) dan resolve
   simbol data global (§2.2) pada run pertama; kegagalan
   resolve harus tampil sebagai failure case, bukan lolos diam.
2. Jalankan per grup/case dengan filter loader
   (`--es filter audiohw`) sebelum run penuh; fork-per-case
   mengisolasi crash. Perhatikan case yang membuka device AL
   (§3) dijalankan terpisah dari case fabrikasi murni.
3. Naikkan ledger hanya untuk simbol yang case-nya lulus di
   perangkat, dengan cakupan jalur P dicatat di RESULTS.md
   wave tersebut (mis. "LoadSoundBank jalur guard+sudah-loaded;
   jalur antre belum"). Jangan naikkan 5 T.
4. Urutan nilai tertinggi: 27 L dulu (tanpa infrastruktur
   baru), lalu P fake-vtable/fake-loader (hardware+sound+
   manager), lalu P global-seed (TwinLoop/weapon/no-class),
   terakhir P context-nyata (OALBuffer/OALSource/InitOpenAL).
