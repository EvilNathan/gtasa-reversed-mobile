# Batch46 AUDIO+LIBRARY — model/ABI fixture, jsbound lokal, refcount ALC, urutan sink vehicle-audio

HEAD `1709a74`, verified 14.983/18.265, library
1.619/2.108 (sisa 489). Hasil batch45:
`batch_audio` 25 pass/11 fail/1 crash; `batch2`
6/10/12+1 timeout; `batch3` 8/23/21+1 timeout;
`batch4` 15/10/9 (termasuk slice lain). Host saja:
tanpa run perangkat, tanpa commit/push, tanpa klaim
kenaikan verified. Label TERAMATI / INFERENSI /
BELUM TERBUKTI.

Audit sisa library (ledger, baca saja): 489 simbol
`reversed` belum verified, dan 489/489 mangled-nya
sudah muncul di file test device-test — tidak ada
klaim baru yang belum teradapter; kenaikan harus
dari memperbaiki case yang fail/crash. Pool terbesar
per source: openal ±99, jpeg 87, nv_libs 68,
mpg123 65, war_media 41, os_android 36, zlib 20,
libpng 17, global_ctors 14. Case batch2/3/4 library
hanya sebagian; sisanya di grup lib2/wave15_lib/
batch_library/batch5_library di luar hasil batch45
yang diberikan slice ini.

## Fix fixture/model (log kedua sisi sudah sama)

1. `ba_oal_buffer_ctor_c1/c2` (failures=1, model
   `ret=THIS+0` hilang): ctor tidak punya return
   value, fixture `ret=2` me-log x0 sampah. Keempat
   klaim OALBuffer ctor (kecil+preloop) kini `ret=0`
   void, model `ret=THIS+0` dihapus.
   `test_batch_audio.cpp`.
2. `ba_vehicle_request_bank` (failures=1, model
   `ret=-1`, log `ret=65535` kedua sisi): return
   `int16`, invoke fixture sebagai `int` membaca w0
   zero-extended. Invoke kini `Fn=int16_t`.
   `test_batch_audio.cpp`.
3. `b4_has_load_task` (model `ret=THIS+0/0`):
   `HasLoadTask` bool bebas; cocok = `ret=asing/1`.
   `test_batch4_audioweap.cpp`.
4. `b4_request_player_conversation` (failures=2):
   `RequestPlayerConversation` static `uint8`
   (x0=ped), seed lama `argThis(0)+argObj(1,0)`
   menggeser ped sehingga gate `+0x402` tidak pernah
   terbaca (pola RequestPedConversation batch43).
   Seed kini `argObj(0,0)`, model `ret=asing/1`.
5. `b4_mp3_load_sound` (model `GetBankLookup`
   hilang): seed slot0 Bank=30, singleSound=0xFFFF,
   sounds=5>2 → early return sah di kedua sisi;
   jalur utama tidak pernah terlatih. Script utama
   kini Bank=29 agar GetBankLookup+LoadRequest
   (real-run) benar-benar jalan. Risiko lapis
   berikut di LoadRequest BELUM TERBUKTI.
6. `b3_hw_initialise` (failures=1): `alListenerfv`
   orig array stack (`asing`), rev static rodata
   (`DSO`). Format sink batch3 kini `iV` = isi vec6
   saja (pola A_LISTENERFV batch37 di
   test_batch_audio). `test_batch3_audioweap.cpp`.

## Fix source audio (urutan/branch dari log batch45)

7. `ProcessPlayerBicycle`: rev cek bank dummy di
   entry, orig tidak (log@4 orig AudioLog10 tyre,
   rev IsSoundBankLoaded ekstra). Cek entry dihapus;
   cek per tipe tetap di `PlayBicycleSound`.
8. `ProcessPlayerTrainBrakes`: tanda speed terbalik.
   Seed flags=0x48, speed=+0.5: orig GetBrake, rev
   GetAccelerate. Kondisi flip kini `flags & 0x40`
   (tanpa bit itu speed positif → GetAccelerate,
   konsisten catatan batch40).
9. `JustGotInVehicleAsDriver` type 2 (sepeda): orig
   cek `IsSoundBankLoaded(playerBank,0x28)` log@3,
   rev langsung ret. Ditambah cek+LoadSoundBank
   sesudah CancelAllEngineSounds, pola case 0/1.
   Urutan persis terhadap DemandBankSlot INFERENSI
   dari posisi log.
   Ketiganya `source/game/Audio/AEVehicleAudioEntity.cpp`.

## Fix source library

10. mpg123 `INT123_do_layer1`: `jsbound` lokal,
    tidak disimpan ke handle (batch45 mh-pre orig
    jsbound=0 sesudah decode layer1, rev 32).
    Layer2 tetap `fr->jsbound` (script-nya tidak
    fail dengan pola ini). `L26MpgMisc.cpp`.
    Case `case_batch3_mpg123` failures=2; failure
    kedua belum terbaca (firstFail saja tercatat).
11. ALC `alcGetDeviceReferenceCount`: batch45
    device capture terdaftar dan tak terdaftar
    sama-sama return -1 di orig, tanpa LastError
    (strayErr orig 0, rev lama return 0 + 0xa001).
    Rev kini: tidak ketemu/capture → -1, tanpa
    error. Hipotesis tolak-capture BELUM TERBUKTI;
    fixture `case_batch2_alc` kind7 kini device
    playback + model `refcount=4,2,-1` untuk
    membedakan tolak-capture vs selalu -1.
    `L32Alc.cpp`, `test_batch2_library.cpp`.

## Potensi klaim (BELUM TERBUKTI, rerun menentukan)

Case yang disentuh: audio 9 case / 11 simbol
(OALBuffer ctor x2, RequestBankSlot, HasLoadTask,
RequestPlayerConversation, MP3 LoadSound,
HW Initialise, JustGotIn, Bicycle+Boat,
TrainBrakes); library 2 case / 14 simbol
(case_batch2_alc 7, case_batch3_mpg123 7).
Pool maksimum 25 simbol bila semua pass; yang
log-nya sudah sama kedua sisi (1,2,3 di atas +
alc/mpg123 sebagian) paling dekat. Tidak ada
kenaikan yang diklaim dari pekerjaan host ini.

## Sisa triase (belum difix)

Audio:
- State-hash saja batch_audio: speech_stop/
  speech_update (segmen globals), radio_stop/
  just_got_out (segmen this), beat_info
  (this+obj), load_task_try (obj). Akar belum
  terlokalisasi per field.
- Sink ekstra orig: speech_play_loaded
  (CAESound D1), vehicle_update (SetPosition).
- Crash: OALService, MP3BankLoader D0,
  OALSource QueueBuffer/Play, speech conversation,
  vehicle Terminate/Wrecked/Initialise,
  PrepareStream, HW Service, SoundManager
  Service, vehicle Service/ProcessVehicle.
  Timeout: radio ChooseDJBanter/ChooseTracks.
- Log beda: mp3 GetDataStream (snprintf orig
  ter-log, rev tidak — INFERENSI varian
  __snprintf_chk/inline di rev), streaming
  Service (virt5 orig vs virt3 rev),
  player_engine volume Initialise (0 vs -9),
  prop/heli AudioLog10 beda 1–2 ULP,
  process_aircraft urutan CMatrix assign vs
  Normalise, road_skid/dummy/streaming_d0 model.

Library:
- batch2: nv eventsHash key-event (6 failure),
  mpg123 8 failure (stream_seek_frame toc-eof
  model cb.skip_bytes hilang), DSP crash,
  png write sig6.
- batch3: png 18 failure, pertama malloc 85 orig
  vs 84 rev saat begin_read (belum terlokalisasi
  alokasi mana; bukan big_row_buf 84 hasil
  formula upstream), alc/nvos/jpeg/android
  crash (sig6/sig11).
- batch4: zlib trees 4 failure (flush state
  kind5), zlib deflate crash, alcCaptureOpenDevice
  sig6, NVEventJNIInit crash, globalctor
  4 failure (__cxa_atexit arrayDtorCamColVars
  orig ada, rev tidak ter-log — INFERENSI
  registrasi atexit array kosong terelisi/
  terikat simbol TU lain).

## Compile-check (TERAMATI)

NDK 27.3 `aarch64-linux-android26-clang++
-std=c++17 -fPIC -O2 -fsyntax-only`, test dengan
`-Idevice-test/native -Isource`, source dengan
`-Isource`. Semua OK (2 warning offsetof lama di
AEVehicleAudioEntity):
test_batch_audio, test_batch3_audioweap,
test_batch4_audioweap, test_batch2_library,
AEVehicleAudioEntity.cpp, L26MpgMisc.cpp,
L32Alc.cpp.

File bersama (CMakeLists, ledger/*,
docs/PROGRESS.md, RESULTS.md, cases.inc),
samptest/lib/aset, docs/TARGET.md tidak disentuh.
Dirty file coremath/world/rw/FileLoader di tree
adalah milik slice paralel.

Rerun yang diminta integrator: batch_audio,
batch2, batch3, batch4 apa adanya.
