# Batch66 — AUDIO (audio15, HEAD cbe3621): tidak ada simbol belum terklaim

Basis TERAMATI: HEAD `cbe3621`, verified 16.029/18.265.
`~/workspace/gtasa-results/2026-12-22-batch65/audio15.jsonl`
= 311/311 pass, 0 fail/crash/timeout, 23.730 checks.
10 case re-home batch65 lulus semua; Audio naik
671 -> **681 `verified` / 139 `reversed`** dari 820
(ledger HEAD cbe3621, hitung ulang dari
`ledger/functions-arm64.csv`).

## Audit klaim (TERAMATI, metode persis gen_includes)

Parse seluruh `device-test/native/tests/*.cpp` dengan
regex yang sama seperti `device-test/tools/gen_includes.py`
(klaim = daftar mangled di `DT_TEST(...)`, termasuk string
concatenation dan komentar di antara klaim): 14.603 case,
24.708 klaim. Silang dengan 139 simbol Audio `reversed`:

- **Belum terklaim: 0.** Setiap simbol `reversed` Audio
  sudah diklaim tepat satu case yang ada (tidak ada yang
  diklaim >1 case, jadi tidak ada pula celah duplikat
  yang bisa dipensiunkan dari sisi audio15).
- Tidak ada mangled ganda di subsystem Audio, jadi jalur
  klaim qualified `mangled@0xADDR` (pairAt) tidak membuka
  simbol baru di slice ini.
- Ukuran case pengklaim: 74 simbol sudah di case
  satu-simbol, 65 di case multi-simbol (12 di case
  2-simbol, 17 di 3-simbol, 12 di 4-simbol, 24 di
  5-simbol).
- Grup pengklaim: audio 22, batch2 22, worldaudio06 21,
  batch3 10, batch_audio 9, wave65 8, audio_w08 7,
  wave82 5, wave64 4, wave50 4, batch4 3, wave84 3,
  wave49 3, wave78/83/85/88/89 masing-masing 2,
  wave67/77/79/86/87/90/91/163 masing-masing 1.
  Daftar lengkap 139 simbol + case pengklaimnya di
  lampiran bawah.

## Keputusan: tidak ada case baru yang diimplementasikan

Tugas batch66 slice ini: case satu-simbol baru yang
**belum terklaim**, tanpa duplikat klaim. Karena
tak-terklaim = 0, case audio15 baru apa pun untuk
139 simbol sisa pasti menduplikat klaim case yang sudah
ada. Maka tidak ada edit `test_wave15_audio.cpp` maupun
source Audio di batch ini; satu-satunya file yang
ditulis adalah proposal ini. Plafon audio15 tetap
311 case, Audio tetap 681/820 sampai salah satu jalur
di bawah jalan. Tidak ada klaim verified dari slice ini.

## Kenapa 139 itu belum verified (TERAMATI batch65)

Klaim != jalan, sama seperti temuan batch65:

- 35/139 muncul di hasil batch65 (semua grup), semuanya
  non-pass: 19 fail, 14 crash, 2 timeout — seluruhnya
  case batch2/batch3/batch4 audioweap (vehicle
  Process*/Service/JustGot*, radio choose/track,
  streaming PrepareStream/Service/D0, OAL Play/Queue,
  speech conversation, hardware/sound-manager Service,
  MP3 D0/GetDataStream). Fixture audioweap itu bukan
  domain empty-state audio15.
- 104/139 tidak jalan sama sekali di batch65: grup
  pengklaimnya (audio, worldaudio06, batch_audio,
  wave49/50/64/65/67/77/78/79/82/83/84/85/86/87/88/89/
  90/91/163, audio_w08) tidak termasuk 34 grup run
  batch65. Isinya persis kategori sisa proposal batch65:
  vehicle Process*/Play* state hidup (43+), radio
  choose/queue/service, file/thread/OpenAL loader &
  decoder, D0 deleting destructor (MP3BankLoader/
  MP3Decoder/StreamingChannel/WaveDecoder — D1/D2-nya
  sudah verified), Service/Initialise/Shutdown
  engine/hardware/manager, environment kamera.

## Jalur jujur berikutnya (keputusan koordinator)

1. Jalankan grup dorman pengklaim di atas apa adanya
   (104 simbol) — tanpa klaim baru sama sekali; yang
   pass naik verified, yang crash/fail jadi frontier
   triase pemilik grupnya.
2. Perbaiki fixture batch2/3/4 audioweap untuk 35 simbol
   non-pass (di luar izin edit slice audio15 batch ini).
3. Re-home seperti batch65 (10 simbol terbukti +10
   verified) — tetapi itu menduplikat klaim secara
   tekstual, jadi hanya bila koordinator secara eksplisit
   mengizinkan pola itu lagi dan menamai simbol/domainnya;
   batch66 ini tidak melakukannya karena tugasnya
   melarang duplikat klaim.

## Lampiran: 139 simbol Audio `reversed` + case pengklaimnya

Demangled destructor di bawah adalah varian D0
(deleting) kecuali disebut lain; D1/D2-nya sudah
verified di audio15.

### audio (22)

- `CAEBankLoader::Initialise()` — `bank_track_loader_dat` (4 simbol, test_wave20.cpp)
- `CAEBankLoader::LoadBankLookupFile()` — `bank_track_loader_dat` (4 simbol, test_wave20.cpp)
- `CAEBankLoader::LoadBankSlotFile()` — `bank_track_loader_dat` (4 simbol, test_wave20.cpp)
- `CAEBankLoader::LoadSFXPakLookupFile()` — `bank_track_loader_dat` (4 simbol, test_wave20.cpp)
- `CAEDataStream::FillBuffer(void*, unsigned long)` — `datastream_wave_mp3_file` (5 simbol, test_wave20.cpp)
- `CAEDataStream::GetCurrentPosition()` — `datastream_wave_mp3_file` (5 simbol, test_wave20.cpp)
- `CAEDataStream::Initialise()` — `datastream_wave_mp3_file` (5 simbol, test_wave20.cpp)
- `CAEDataStream::Seek(long, int)` — `datastream_wave_mp3_file` (5 simbol, test_wave20.cpp)
- `CAEMP3Decoder::DecodeEntireFile(unsigned char*, unsigned int, unsigned int*, unsigned int*, unsigned int*, unsigned int*)` — `w23_wa09_mp3_decoder` (5 simbol, test_wave23.cpp)
- `CAEMP3Decoder::Feed(unsigned int)` — `w23_wa09_mp3_decoder` (5 simbol, test_wave23.cpp)
- `CAEMP3Decoder::FillBuffer(void*, unsigned long, int*)` — `w23_wa09_mp3_decoder` (5 simbol, test_wave23.cpp)
- `CAEMP3Decoder::Initialise()` — `w23_wa09_mp3_decoder` (5 simbol, test_wave23.cpp)
- `CAEMP3Decoder::~CAEMP3Decoder()` — `w23_wa09_mp3_decoder` (5 simbol, test_wave23.cpp)
- `CAEMP3TrackLoader::Initialise()` — `w23_wa09_track_loader` (3 simbol, test_wave23.cpp)
- `CAEMP3TrackLoader::LoadStreamPackTable()` — `w23_wa09_track_loader` (3 simbol, test_wave23.cpp)
- `CAEMP3TrackLoader::LoadTrackLookupTable()` — `w23_wa09_track_loader` (3 simbol, test_wave23.cpp)
- `CAERadioTrackManager::ChooseDJBanterIndexFromList(signed char, int (*) [2])` — `w23_wa09_radio_queue` (3 simbol, test_wave23.cpp)
- `CAERadioTrackManager::Initialise(int)` — `w23_wa09_radio_queue` (3 simbol, test_wave23.cpp)
- `CAERadioTrackManager::QueueUpTracksForStation(signed char, signed char*, signed char, tRadioSettings*)` — `w23_wa09_radio_queue` (3 simbol, test_wave23.cpp)
- `CAEStreamingChannel::FillBuffer(void*, unsigned long)` — `streaming_channel_fake_decoder` (1 simbol, test_wave20.cpp)
- `CAEWaveDecoder::Initialise()` — `w23_wa09_wave_decoder` (3 simbol, test_wave23.cpp)
- `CAEWaveDecoder::~CAEWaveDecoder()` — `w23_wa09_wave_decoder` (3 simbol, test_wave23.cpp)

### batch2 (22)

- `CAEMP3BankLoader::~CAEMP3BankLoader()` — `b2_mp3_d0` (1 simbol, test_batch2_audioweap.cpp)
- `CAEPedSpeechAudioEntity::GetCurrentCJMood()` — `b2_speech_conv` (3 simbol, test_batch2_audioweap.cpp)
- `CAEPedSpeechAudioEntity::ReleasePedConversation()` — `b2_speech_conv` (3 simbol, test_batch2_audioweap.cpp)
- `CAEPedSpeechAudioEntity::RequestPedConversation(CPed*, CPed*)` — `b2_speech_conv` (3 simbol, test_batch2_audioweap.cpp)
- `CAERadioTrackManager::ChooseDJBanterIndex(signed char)` — `b2_radio_choose` (2 simbol, test_batch2_audioweap.cpp)
- `CAERadioTrackManager::ChooseTracksForStation(signed char)` — `b2_radio_choose` (2 simbol, test_batch2_audioweap.cpp)
- `CAEStreamingChannel::PrepareStream(CAEStreamingDecoder*, signed char, bool)` — `b2_prepare_stream` (1 simbol, test_batch2_audioweap.cpp)
- `CAEStreamingChannel::~CAEStreamingChannel()` — `b2_streaming_d0` (1 simbol, test_batch2_audioweap.cpp)
- `CAEVehicleAudioEntity::Initialise(CEntity*)` — `b2_veh_term_wreck_init` (3 simbol, test_batch2_audioweap.cpp)
- `CAEVehicleAudioEntity::JustWreckedVehicle()` — `b2_veh_term_wreck_init` (3 simbol, test_batch2_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessBoatEngine(cVehicleParams&)` — `b2_veh_bicycle_boat` (2 simbol, test_batch2_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessDummyHovercraft(cVehicleParams&)` — `b2_veh_dummy` (4 simbol, test_batch2_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessDummyRCHeli(cVehicleParams&)` — `b2_veh_dummy` (4 simbol, test_batch2_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessDummyRCPlane(cVehicleParams&)` — `b2_veh_dummy` (4 simbol, test_batch2_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessDummyTrainEngine(cVehicleParams&)` — `b2_veh_dummy` (4 simbol, test_batch2_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessPlayerBicycle(cVehicleParams&)` — `b2_veh_bicycle_boat` (2 simbol, test_batch2_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessPlayerTrainBrakes(cVehicleParams&)` — `b2_veh_train_brakes` (1 simbol, test_batch2_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessVehicleRoadNoise(cVehicleParams&)` — `b2_veh_road_skid` (2 simbol, test_batch2_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessVehicleSkidding(cVehicleParams&)` — `b2_veh_road_skid` (2 simbol, test_batch2_audioweap.cpp)
- `CAEVehicleAudioEntity::Terminate()` — `b2_veh_term_wreck_init` (3 simbol, test_batch2_audioweap.cpp)
- `OALSource::Play()` — `b2_oal_queue_play` (2 simbol, test_batch2_audioweap.cpp)
- `OALSource::QueueBuffer(OALBuffer*)` — `b2_oal_queue_play` (2 simbol, test_batch2_audioweap.cpp)

### worldaudio06 (21)

- `CAEVehicleAudioEntity::AddAudioEvent(int, CEntity*)` — `w23_wa06_add_settings` (2 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::GetVehicleAudioSettings(short)` — `w23_wa06_add_settings` (2 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::PlayAircraftSound(short, short, short, float, float)` — `w23_wa06_play_sounds` (4 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::PlayBicycleSound(short, short, short, float, float)` — `w23_wa06_play_sounds` (4 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::PlayHornOrSiren(unsigned char, unsigned char, unsigned char, cVehicleParams&)` — `w23_wa06_play_sounds` (4 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::PlayTrainBrakeSound(short, float, float)` — `w23_wa06_play_sounds` (4 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessAIProp(cVehicleParams&)` — `w23_wa06_process_c` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessDummyBicycle(cVehicleParams&)` — `w23_wa06_process_b` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessDummyGolfCart(cVehicleParams&)` — `w23_wa06_process_c` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessDummyHeli(cVehicleParams&)` — `w23_wa06_process_c` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessDummyRCCar(cVehicleParams&)` — `w23_wa06_process_c` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessDummySeaPlane(cVehicleParams&)` — `w23_wa06_process_c` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessDummyStateTransition(short, float, cVehicleParams&)` — `w23_wa06_process_b` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessDummyVehicleEngine(cVehicleParams&)` — `w23_wa06_process_a` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessEngineDamage(cVehicleParams&)` — `w23_wa06_process_a` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessMovingParts(cVehicleParams&)` — `w23_wa06_process_b` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessNitro(cVehicleParams&)` — `w23_wa06_process_b` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessTrainTrackSound(cVehicleParams&)` — `w23_wa06_process_a` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessVehicleFlatTyre(cVehicleParams&)` — `w23_wa06_process_a` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::ProcessVehicleSirenAlarmHorn(cVehicleParams&)` — `w23_wa06_process_a` (5 simbol, test_wave23.cpp)
- `CAEVehicleAudioEntity::RequestNewPlayerCarEngineSound(short, float, float)` — `w23_wa06_process_b` (5 simbol, test_wave23.cpp)

### batch3 (10)

- `CAEMP3TrackLoader::GetDataStream(unsigned int)` — `b3_mp3_get_data_stream` (1 simbol, test_batch3_audioweap.cpp)
- `CAERadioTrackManager::TrackRadioStation(signed char, unsigned char)` — `b3_radio_track_station` (1 simbol, test_batch3_audioweap.cpp)
- `CAEStreamingChannel::Service()` — `b3_streaming_service` (1 simbol, test_batch3_audioweap.cpp)
- `CAEVehicleAudioEntity::JustGotInVehicleAsDriver()` — `b3_veh_just_got_in` (1 simbol, test_batch3_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessDummyProp(cVehicleParams&)` — `b3_veh_dummy_prop` (1 simbol, test_batch3_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessPlayerHeli(cVehicleParams&)` — `b3_veh_player_heli` (1 simbol, test_batch3_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessPlayerProp(cVehicleParams&)` — `b3_veh_player_prop` (1 simbol, test_batch3_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessPlayerVehicleEngine(cVehicleParams&)` — `b3_veh_player_engine` (1 simbol, test_batch3_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessVehicle(CPhysical*)` — `b3_veh_process_vehicle` (1 simbol, test_batch3_audioweap.cpp)
- `CAEVehicleAudioEntity::Service()` — `b3_veh_service` (1 simbol, test_batch3_audioweap.cpp)

### batch_audio (9)

- `CAEAudioHardware::GetBeatInfo(tBeatInfo*)` — `ba_hw_beat_info` (1 simbol, test_batch_audio.cpp)
- `CAEPedSpeechAudioEntity::PlayLoadedSound()` — `ba_speech_play_loaded` (1 simbol, test_batch_audio.cpp)
- `CAEPedSpeechAudioEntity::StopCurrentSpeech()` — `ba_speech_stop` (1 simbol, test_batch_audio.cpp)
- `CAEPedSpeechAudioEntity::UpdateParameters(CAESound*, short)` — `ba_speech_update` (1 simbol, test_batch_audio.cpp)
- `CAERadioTrackManager::StopRadio(tVehicleAudioSettings*, unsigned char)` — `ba_radio_stop` (1 simbol, test_batch_audio.cpp)
- `CAEVehicleAudioEntity::JustGotOutOfVehicleAsDriver()` — `ba_vehicle_just_got_out` (1 simbol, test_batch_audio.cpp)
- `CAEVehicleAudioEntity::UpdateParameters(CAESound*, short)` — `ba_vehicle_update` (1 simbol, test_batch_audio.cpp)
- `LoadTask::TryLoadSound(int, SoundData&)` — `ba_load_task_try` (1 simbol, test_batch_audio.cpp)
- `OALService()` — `ba_oal_service` (1 simbol, test_batch_audio.cpp)

### wave65 (8)

- `CAERadioTrackManager::CheckForStationRetune()` — `w65_radio_retune` (1 simbol, test_wave65.cpp)
- `CAERadioTrackManager::CheckForStationRetuneDuringPause()` — `w65_radio_retune_pause` (1 simbol, test_wave65.cpp)
- `CAERadioTrackManager::CheckForTrackConcatenation()` — `w65_radio_concat` (1 simbol, test_wave65.cpp)
- `CAERadioTrackManager::DisplayRadioStationName()` — `w65_radio_display` (1 simbol, test_wave65.cpp)
- `CAERadioTrackManager::Reset()` — `w65_radio_reset` (1 simbol, test_wave65.cpp)
- `CAERadioTrackManager::StartRadio(signed char, signed char, float, unsigned char)` — `w65_radio_start4` (1 simbol, test_wave65.cpp)
- `CAERadioTrackManager::StartRadio(tVehicleAudioSettings*)` — `w65_radio_start_set` (1 simbol, test_wave65.cpp)
- `CAERadioTrackManager::UpdateRadioVolumes()` — `w65_radio_volumes` (1 simbol, test_wave65.cpp)

### audio_w08 (7)

- `CAEPedSpeechAudioEntity::CanWePlayGlobalSpeechContext(short)` — `w23_wa08_speech_context` (2 simbol, test_wave23.cpp)
- `CAEPedSpeechAudioEntity::GetSoundAndBankIDs(short, short*)` — `w23_wa08_speech_lookup` (3 simbol, test_wave23.cpp)
- `CAEPedSpeechAudioEntity::GetVoice(char*, short)` — `w23_wa08_speech_lookup` (3 simbol, test_wave23.cpp)
- `CAEPedSpeechAudioEntity::SetNextPlayTime(short)` — `w23_wa08_speech_lookup` (3 simbol, test_wave23.cpp)
- `CAEPedSpeechAudioEntity::SetUpConversation()` — `w23_wa08_speech_context` (2 simbol, test_wave23.cpp)
- `CAEPedSpeechAudioEntity::StaticInitialise()` — `w23_wa08_speech_static_init` (1 simbol, test_wave23.cpp)
- `CAEPoliceScannerAudioEntity::PlayPoliceScannerDialogue(tScannerSlot*, tScannerSlot*)` — `w08_scanner_dialogue_state` (1 simbol, test_wave20.cpp)

### wave82 (5)

- `CAEAmbienceTrackManager::Service(int)` — `w82_ambience` (1 simbol, test_wave82.cpp)
- `CAECollisionAudioEntity::PlayBulletHitCollisionSound(unsigned char, CVector&, float)` — `w82_bullet_hit` (1 simbol, test_wave82.cpp)
- `CAECollisionAudioEntity::ReportObjectDestruction(CEntity*)` — `w82_report_dest` (1 simbol, test_wave82.cpp)
- `CAEPedAudioEntity::AddAudioEvent(int, float, float, CPhysical*, unsigned char, int, unsigned int)` — `w82_ped_event` (1 simbol, test_wave82.cpp)
- `CAEStaticChannel::SetAudioData(void*, unsigned int, unsigned short, short, short, unsigned short)` — `w82_set_audio` (1 simbol, test_wave82.cpp)

### wave50 (4)

- `CAESoundManager::Initialise()` — `w50_soundmgr_init` (1 simbol, test_wave50.cpp)
- `CAudioEngine::Initialise()` — `w50_audio_initialise` (1 simbol, test_wave50.cpp)
- `CAudioEngine::Shutdown()` — `w50_audio_shutdown` (1 simbol, test_wave50.cpp)
- `SetPostLoadingTimer(int)` — `w50_set_post_loading` (1 simbol, test_wave50.cpp)

### wave64 (4)

- `CAEAudioEnvironment::GetPositionRelativeToCamera(CVector*, CPlaceable*)` — `w64_env_getpos` (1 simbol, test_wave64.cpp)
- `CAECutsceneTrackManager::PreloadBeatTrack(short, unsigned char)` — `w64_beat_preload` (1 simbol, test_wave64.cpp)
- `CAECutsceneTrackManager::PreloadCutsceneTrack(short, unsigned char)` — `w64_cut_preload` (1 simbol, test_wave64.cpp)
- `CAESmoothFadeThread::SmoothFadeProc(void*)` — `w64_fade_proc` (1 simbol, test_wave64.cpp)

### batch4 (3)

- `CAEAudioHardware::Service()` — `b4_hw_service` (1 simbol, test_batch4_audioweap.cpp)
- `CAESoundManager::Service()` — `b4_sound_manager_service` (1 simbol, test_batch4_audioweap.cpp)
- `CAEVehicleAudioEntity::ProcessAircraft(cVehicleParams&)` — `b4_process_aircraft` (1 simbol, test_batch4_audioweap.cpp)

### wave49 (3)

- `CAudioEngine::InitialisePostLoading()` — `w49_init_post` (1 simbol, test_wave49.cpp)
- `CAudioEngine::Service()` — `w49_service` (1 simbol, test_wave49.cpp)
- `CAudioEngine::ServiceLoadingTune(float)` — `w49_loading_tune` (1 simbol, test_wave49.cpp)

### wave84 (3)

- `CAECollisionAudioEntity::PlayOneShotCollisionSound(CEntity*, CEntity*, unsigned char, unsigned char, float, CVector&)` — `w84_collision_oneshot` (1 simbol, test_wave84.cpp)
- `CAEPoliceScannerAudioEntity::PlayLoadedDialogue()` — `w84_scanner_play` (1 simbol, test_wave84.cpp)
- `CAEPoliceScannerAudioEntity::Service()` — `w84_scanner_service` (1 simbol, test_wave84.cpp)

### wave78 (2)

- `CAEAudioEnvironment::GetPositionRelativeToCamera(CVector*, CVector*)` — `w78_env_getpos` (1 simbol, test_wave78.cpp)
- `CAESmoothFadeThread::Service()` — `w78_smooth_fade` (1 simbol, test_wave78.cpp)

### wave83 (2)

- `CAEStreamThread::Service()` — `w83_stream_service` (1 simbol, test_wave83.cpp)
- `CAEWeaponAudioEntity::WeaponFire(eWeaponType, CPhysical*, int)` — `w83_weapon_fire` (1 simbol, test_wave83.cpp)

### wave85 (2)

- `CAECollisionAudioEntity::PlayLoopingCollisionSound(CEntity*, CEntity*, unsigned char, unsigned char, float, CVector&, unsigned char)` — `w85_looping_play` (1 simbol, test_wave85.cpp)
- `CAECollisionAudioEntity::ReportCollision(CEntity*, CEntity*, unsigned char, unsigned char, CVector&, CVector*, float, float, unsigned char, unsigned char)` — `w85_report_coll` (1 simbol, test_wave85.cpp)

### wave88 (2)

- `CAEPedAudioEntity::HandlePedHit(int, CPhysical*, unsigned char, float, unsigned int)` — `w88_ped_hit` (1 simbol, test_wave88.cpp)
- `CAEWeaponAudioEntity::PlayGunSounds(CPhysical*, short, short, short, short, short, int, float, float, float)` — `w88_gun_sounds` (1 simbol, test_wave88.cpp)

### wave89 (2)

- `CAEAmbienceTrackManager::UpdateAmbienceTrackAndVolume()` — `w89_ambience` (1 simbol, test_wave89.cpp)
- `CAEWeatherAudioEntity::Service()` — `w89_weather_svc` (1 simbol, test_wave89.cpp)

### wave163 (1)

- `OALSource::Update()` — `w163_oal_source_update` (1 simbol, test_wave163.cpp)

### wave67 (1)

- `CAEStreamThread::Check()` — `w67_stream_check` (1 simbol, test_wave67.cpp)

### wave77 (1)

- `CAEWeaponAudioEntity::PlayGoggleSound(short, int)` — `w77_goggle_sound` (1 simbol, test_wave77.cpp)

### wave79 (1)

- `CAEWeaponAudioEntity::PlayFlameThrowerSounds(CPhysical*, short, short, int, float, float)` — `w79_flame` (1 simbol, test_wave79.cpp)

### wave86 (1)

- `CAEPoliceScannerAudioEntity::AddAudioEvent(int, eCrimeType, CVector const&)` — `w86_scanner_add` (1 simbol, test_wave86.cpp)

### wave87 (1)

- `CAEPedAudioEntity::HandleFootstepEvent(int, float, float, unsigned char)` — `w87_footstep` (1 simbol, test_wave87.cpp)

### wave90 (1)

- `CAEWeatherAudioEntity::UpdateParameters(CAESound*, short)` — `w90_weather_upd` (1 simbol, test_wave90.cpp)

### wave91 (1)

- `CAEFrontendAudioEntity::AddAudioEvent(int, float, float)` — `w91_frontend` (1 simbol, test_wave91.cpp)
