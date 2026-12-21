# Pemetaan batch59 — AUDIO (sisa 181)

Worker pemetaan saja (read-only): tanpa edit source/adapter,
tanpa commit, tanpa perangkat, tanpa klaim verified.
Basis: HEAD `6a89b52` (batch57, verified 15.566/18.265;
batch58 hud/vehicle/ped/coremath/library sedang jalan di
tree, tidak menyentuh audio), `ledger/functions-arm64.csv`,
`device-test/RESULTS.md`, `device-test/proposals/worldaudio/`
06–10, `device-test/native/cases.inc`, dan jsonl hasil
`~/workspace/gtasa-results/` (terbaru per case).

## Hitungan (TERAMATI)

- Audio ledger: 820 = **639 verified + 181 reversed**.
  Sisa terbesar: `CAEVehicleAudioEntity` 51,
  `CAERadioTrackManager` 15, `CAEPedSpeechAudioEntity` 12,
  `CAudioEngine` 12, `CAEPedAudioEntity` 8, lalu
  MP3Decoder/Collision/PoliceScanner/StreamingChannel/
  StreamThread masing-masing 6, DataStream/Weapon 5,
  BankLoader/MP3TrackLoader/WaveDecoder 4, sisanya ≤3
  (MP3BankLoader/OALSource/AudioHardware/SmoothFade 3;
  Ambience/Environment/Cutscene/Fire/SoundManager/Weather
  2; Frontend/Script/StaticChannel/LoadTask 1; tanpa-kelas
  3: `OALService`, `SetPostLoadingTimer`,
  `__cxx_global_array_dtor`).
- **180/181 sudah terklaim adapter**: 161 case, 212
  klaim-simbol (149 simbol 1 varian, 30 simbol 2 varian,
  1 simbol 3 varian). Tidak perlu adapter baru; kenaikan
  hanya dari memperbaiki/rerun case yang ada.
- Satu-satunya tanpa klaim: `__cxx_global_array_dtor`
  0x234678 (4 B) — kelas structural/gdtor yang sama
  dengan 46 gdtor hilang di inventaris batch42; anggap
  plafon audio **180**, bukan 181, kecuali integrator
  memutuskan lain.
- 2 simbol pass-tapi-terveto: `CAEMP3Decoder::GetStreamID`
  dan `CAEWaveDecoder::GetStreamID` — varian `_v` pass,
  varian dasar crash (audio15, 19 Des). Pensiun varian
  dasar (pola pensiun veto hud/vehicle/ped batch47–58)
  = plafon **+2** sesudah rerun membuktikan `_v` tetap pass.

## Temuan utama: 135/180 bukti basi (TERAMATI)

Audio tidak jadi slice sejak batch46 (batch47–57 hanya
hud/vehicle/ped/coremath/library; grup batch2/3/4 ikut
rerun sebagai grup library, batch_audio terakhir batch47).
Kesegaran bukti terakhir per simbol:

| Bukti terakhir | Simbol | Status |
|---|---:|---|
| 2026-12-19 `58cd5be` | 118 | 74 crash / 44 fail |
| 2026-12-19 batch34 | 17 | 15 fail / 2 crash |
| batch42 (save_wave15) | 1 | crash |
| batch47 (batch_audio) | 9 | 8 fail / 1 crash |
| batch57 (batch2/3/4) | 35 | 19 fail / 14 crash / 2 timeout |

Artinya **128 dari 161 case belum pernah jalan lagi**
sejak sebelum fix fixture bersama batch39–57 (memSinkReal,
stubFor terbalik, invokeRaw, seed radioMgr batch44,
sink/GOT, wave15 mask+seed, statik AEVehicleAudioEntity
batch45, fadeIn/Out terbalik batch47). INFERENSI: sebagian
crash/fail basi itu sudah sembuh oleh fix bersama;
BELUM TERBUKTI sampai rerun — jangan fix dari firstFail
basi sebelum rerun.

Per kelas × kesegaran (basi = 58cd5be/batch34/batch42):

- Vehicle 51 = 29 basi + 2 batch47 + 20 batch57.
- Radio 15 = 11 basi + 1 batch47 + 3 batch57.
- Speech 12 = 6 basi + 3 batch47 + 3 batch57.
- Engine 12, Ped 8, StreamThread 6, MP3Decoder 6,
  PoliceScanner 6, Collision 6, Weapon 5, DataStream 5,
  BankLoader 4, WaveDecoder 4, SmoothFade 3, Cutscene 2,
  Environment 2, Fire 2, StaticChannel 1, Frontend 1:
  **semua basi**.
- StreamingChannel 6 = 3+3, MP3TrackLoader 4 = 3+1,
  OALSource 3 = 1+2, MP3BankLoader 3 = 2+1,
  AudioHardware 3 = 1+1+1, Weather 2 = 1+1,
  Ambience 2 = 1+1, SoundManager 2 = 1+1,
  Script 1 (batch42), LoadTask 1 (batch47).

## Cluster adapter (grup → file → isi sisa)

| Grup | Case | Klaim | Bukti | Status terakhir | File adapter |
|---|---:|---:|---|---|---|
| audio15 | 60 | 60 | 58cd5be | 55 crash/3 fail/2 pass | test_wave15_audio.cpp |
| audio | 9 | 30 | 58cd5be | 6 crash/3 fail | test_wave20.cpp |
| worldaudio06 | 5 | 21 | 58cd5be | 4 crash/1 fail | test_wave23.cpp |
| audio_w08 | 4 | 7 | 58cd5be | 4 fail | test_wave23.cpp |
| wave65 (radio) | 8 | 8 | batch34 | 7 fail/1 crash | test_wave65.cpp |
| wave49+50 (engine) | 7 | 7 | batch34 | 6 fail/1 crash | test_wave49/50.cpp |
| wave82/84/85/86/87/88 (collision/ped/scanner/weapon) | 15 | 15 | 58cd5be | 13 fail/2 crash | test_wave82–88.cpp |
| wave64/67/68/77/78/79/83/89/90/91/159/163 | 14 | 14 | 58cd5be/batch34 | 11 fail/3 crash | test_wave64–163.cpp |
| save_wave15 | 3 | 3 | batch42 | 3 crash | test_wave15_save.cpp |
| batch_audio | 9 | 9 | batch47 | 8 fail/1 crash | test_batch_audio.cpp |
| batch2 | 11 | 22 | batch57 | 5 crash/5 fail/1 timeout | test_batch2_audioweap.cpp |
| batch3 | 10 | 10 | batch57 | 8 fail/2 crash | test_batch3_audioweap.cpp |
| batch4 | 3 | 3 | batch57 | 2 crash/1 fail | test_batch4_audioweap.cpp |

Pemetaan proposal worldaudio lama (klasifikasi
langsung/parsial/tidak-bisa di sana masih relevan untuk
kebutuhan fixture, hitungannya sudah kedaluwarsa):
06 = vehicle/fire/weather, 07 = engine/frontend/script/
ambience/cutscene/environment, 08 = speech/ped/scanner/
collision/weapon, 09 = radio/stream/bank/decoder/thread,
10 = hardware/sound-manager/OAL/static-channel. Syarat
fixture yang disebut di sana dan belum tentu ada di
adapter sekarang: seed `m_pAudioEventVolumes`, fake
bank-loader + snapshot `AESoundManager`/`AEAudioHardware`
per sisi, statik same-TU speech/scanner di-seed dua
salinan, history radio statik + `srand`, normalisasi
ID/pointer OpenAL (dua pool terpisah orig vs rev).

## Cluster fix dari bukti segar (batch47/57, 44 simbol)

Ini satu-satunya cluster yang boleh langsung difix tanpa
rerun dulu. Kategori firstFail 33 case segar: log beda 9,
crash 10, state-hash 10, model hilang 3, timeout 1.

1. **State-hash saja, log sama** (batch_audio batch47,
   8 fail): `ba_speech_stop`, `ba_speech_update`,
   `ba_radio_stop`, `ba_vehicle_just_got_out`,
   `ba_hw_beat_info`, `ba_load_task_try` + sink-ekstra
   orig `ba_speech_play_loaded` (CAESound D1) dan
   `ba_vehicle_update` (SetPosition). Sudah dicatat
   batch46 sebagai "akar belum terlokalisasi per field".
   Fix adapter: pecah hash per segmen/field (pola
   diagnostik library batch53–58) sebelum menyentuh
   source; INFERENSI sebagian adalah lane pointer/pad
   yang perlu mask, bukan beda perilaku.
2. **Log beda vehicle Process\*** (batch2/3/4 batch57):
   - 1-ULP `AudioLog10`: dummy_prop, player_heli,
     player_prop (arg beda 1 ULP) — cek fma/fnmsub
     disasm `AEVehicleAudioEntity.cpp` atau toleransi
     near-float adapter; jangan longgarkan global.
   - Urutan panggilan: bicycle_boat + train_brakes —
     orig `IsSoundBankLoaded`/`GetAccelerate` lebih dulu,
     rev langsung AudioLog10/GetPiecewiseLinear. Fix
     batch46 (hapus cek entry bicycle, flip tanda
     train-brakes) belum cukup/overshoot; baca disasm
     urutan persisnya.
   - aircraft: orig `CMatrix::operator=` sebelum
     `CVector::Normalise`, rev terbalik (source).
   - player_engine: `CAESound::Initialise` volume
     orig 0 vs rev -9 (batch46) — gate Initialise.
   - just_got_in: state-hash sesudah mutasi loadbank.
3. **Log beda non-vehicle**: streaming_service virt5
   orig vs virt3 rev (slot vtable decoder fake adapter),
   mp3_get_data_stream `snprintf` orig ter-log rev tidak
   (INFERENSI `__snprintf_chk`/inline di rev — sink
   adapter), dummy (train/RCHeli/RCPlane/hovercraft satu
   case, state-hash), road_skid + streaming_d0 +
   radio_track_station model hilang (model adapter
   belum meniru mutasi/sink yang sah).
4. **Crash segar** (10 case, 14 simbol): veh
   term/wreck/init (3), process_vehicle, veh_service,
   hw_service, sound_manager_service, speech_conv (3:
   Request/Release/GetCurrentCJMood), prepare_stream,
   oal_queue_play (2), mp3_d0, + `ba_oal_service`
   batch47. Pola bersama INFERENSI: Service/Terminate/
   dtor menyentuh SoundManager/Hardware/OALSource global
   yang belum di-seed per sisi (proposal 06/10) — seed
   global dulu, baru curiga source.
5. **Timeout**: `b2_radio_choose` (ChooseTracks +
   ChooseDJBanterIndex) — loop history radio; seed
   history statik + `srand` per proposal 09, atau
   batasi iterasi fixture. Jangan naikkan timeout.

## Cluster basi: hanya triase sesudah rerun

FirstFail basi yang kemungkinan besar berubah sesudah
rerun (jangan fix sekarang): slot GOT 13 case
(`m_pAudioEventVolumes`, `CAESoundD2`, SurfaceInfos
IsAudioMetal/Water, HandleFootstep, PlayGunSounds,
StreamThread/SmoothFade Service, Ambience Update),
audio15 55 crash (INFERENSI crash setup bersama —
seed global audio belum ada saat itu), worldaudio06
process_c `m_pAudioEventVolumes` null, engine
delegations `s_pVehicleAudioSettingsForRadio`.
Yang tampak perilaku asli dan mungkin bertahan:
speech lookup ret orig 0 vs rev 1503 (GetSoundAndBankIDs/
GetVoice/SetNextPlayTime, tabel bank seed), scanner
`s_SlotState` diff @0, radio queue tRadioSettings
diff @8 (82 vs 02), env GetPositionRelativeToCamera
(FindPlayerPed null vs out terisi), frontend
LoadSoundBank(28,42) model hilang, weapon goggle/flame
model absen dilanggar, weather UpdateParameters
vol/freq beda jauh, collision volume -21 vs -19,
ped-hit/gun-sounds Initialise arg beda.

## Urutan batch59 yang disarankan

1. **Rerun apa adanya dulu** (integrator, tanpa edit):
   audio15, audio, worldaudio06, audio_w08, wave49,
   wave50, wave64, wave65, wave67, wave68, wave77–91,
   wave159, wave163, save_wave15 — 128 case basi.
   Ini langkah tertinggi leverage: mengubah 135 simbol
   basi jadi bukti segar dan mungkin menaikkan verified
   tanpa kode baru. Apply veto seperti biasa.
2. **Pensiun veto** 2 varian dasar GetStreamID bila
   `_v` tetap pass di rerun (+2).
3. **Slice fix segar** (disjoint per file, bisa paralel):
   a. test_batch_audio.cpp — pecah state-hash 8 case;
   b. test_batch2/3/4_audioweap.cpp + source
      AEVehicleAudioEntity.cpp — urutan/ULP/aircraft/
      player-engine di atas;
   c. crash Service/Terminate/OAL — seed global
      SoundManager/Hardware/OALSource per sisi
      (adapter batch2/3/4 + batch_audio);
   d. radio timeout — seed history/srand.
4. **Triase hasil rerun basi** per cluster file
   (test_wave15_audio / test_wave20 / test_wave23 /
   test_wave49–91), urut crash-bersama → slot GOT →
   model → log beda perilaku. Source audio hanya
   disentuh bila log kedua sisi membuktikan beda
   perilaku (label TERAMATI disasm), bukan dari
   firstFail basi.
5. Plafon realistis batch59: rerun + pensiun veto +
   cluster segar; sisa parsial/tidak-bisa proposal
   06–10 (streaming/radio/weather live, thread
   WaitForExit, dtor D0) tetap reversed dengan alasan
   tercatat bila rerun membuktikannya.

Catatan: angka verified hanya naik dari rerun A/B
perangkat + veto integrator; pemetaan ini tidak
mengklaim kenaikan apa pun.
