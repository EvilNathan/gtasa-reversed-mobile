# Batch67 — AUDIO: audit 0 tak-terklaim, fix fixture 5 case audioweap

Basis TERAMATI: HEAD `a91f7cb`, verified 16.079/18.265.
Hasil batch66 `~/workspace/gtasa-results/2026-12-22-batch66/`:
audio15 311/311 pass (23.730 checks), batch2 13/32,
batch3 16/59, batch4 23/34, wave85 1/8.

## Audit klaim (TERAMATI, metode persis gen_includes)

Parse seluruh `device-test/native/tests/*.cpp` dengan regex
`device-test/tools/gen_includes.py`, silang ledger
`ledger/functions-arm64.csv` subsystem Audio:

- Audio **681 `verified` / 139 `reversed`** dari 820 —
  tidak berubah dari batch66; +50 verified batch66 bukan
  dari Audio.
- **Belum terklaim: 0.** Setiap simbol `reversed` Audio
  diklaim tepat satu case; tidak ada klaim ganda, tidak
  ada mangled ganda di Audio (jalur `mangled@0xADDR`
  tidak membuka simbol baru). Case satu-simbol baru apa
  pun pasti menduplikat klaim, jadi tidak dibuat.
- Dari 139: 37 simbol case pengklaimnya jalan di batch66
  (35 audioweap batch2/3/4 + 2 wave85), **semuanya
  non-pass** (21 fail, 14 crash, 2 timeout per simbol).
  102 tidak jalan: `batch_audio` 9 (terakhir jalan
  batch47: 28/37 pass, 9 non-pass = persis 9 simbol
  `reversed`-nya) dan 93 grup dorman wave/audio/
  worldaudio06/audio_w08 (daftar per simbol di proposal
  batch66, masih akurat).
- Frontier jujur slice ini karena itu bukan case baru,
  melainkan fixture case pengklaim yang sudah ada di
  file yang diizinkan (`test_batch*_audioweap.cpp`).
  Lima case di bawah akar kegagalannya terbukti statis
  sebagai kesalahan fixture; sisanya dikategorikan di
  akhir. Worker tidak mengklaim verified; plafon potensi
  **+6 simbol** bila kelima case pass di rerun koordinator
  (streaming D0 1, road-noise+skidding 2, radio
  TrackRadioStation 1, streaming Service 1, MP3
  GetDataStream 1).

## Temuan sistemik: mutasi/reentransi nama real-run tak simetris

TERAMATI dari relokasi artefak batch66
(`device-test/build/lib/arm64-v8a/`): callee real-run
seperti `PlaySkidSound`, `PlayAircraftSound`,
`QueueUpTracksForStation`, `PlayBicycleSound`,
`UpdateBoatSound` **tidak punya slot GOT di
libGTASA.so** (orig memanggil direct-bl), sedangkan rev
punya slot `rev_...` yang di-patch ke realStub. Jadi
`mutateAt`/`reenterAt` pada nama real-run hanya terpicu
di sisi rev: log `mutasi(`/`reentransi(` + patch/reenter
hanya di rev, log tidak pernah bisa sama; bila callee
tidak terpanggil, gagalnya "model hilang". Pola yang
benar: mutasi/reentransi di **sink PLT di dalam callee**
(ter-patch di kedua DSO). Audit target di audioweap:
batch3 hanya 1 target real-run (radio, diperbaiki di
bawah); batch2 masih 8 target real-run di case audio
lain (`b2_speech_conv`, `b2_veh_term_wreck_init`,
`b2_veh_bicycle_boat` x2, `b2_veh_dummy` x2,
`b2_veh_train_brakes`, `b2_prepare_stream` x2) — case
itu crash/divergensi source juga, jadi retarget saja
tidak cukup dan tidak dikerjakan batch ini; batch4 dan
batch_audio tidak punya target real-run.

## Fix 1: `b2_streaming_d0` — offset stream salah

Batch66: fail 1/7, "model hilang: virt", log kedua sisi
sama. Seed lama menaruh oalSource/current/next di
THIS+0x30/0x38/0x40; offset benar (AEStreamingChannel.h
VALIDATE_OFFSET): oalSource +0x08, m_pCurrentStream
+0x24048, m_pNextStream +0x24050 (0x40 =
m_pReadBuffer). Delete stream tak pernah jalan.
Fix: seed channel + oalSource OBJ0 + dua decoder
ber-vtable palsu di offset benar, `g_hashThis=0x24090`,
model tambah `_ZdlPv`.

## Fix 2: `b2_veh_road_skid` — seed roda vakum + model mustahil

Batch66: fail 2/10, pertama "skidding roda model
hilang: IsSoundBankLoaded". Seed lama menyentuh
NumGears/params+0x90; wheelState kendaraan +0xB9C nol
semua sehingga skidValue 0 dan PlaySkidSound(-1)
no-op; ProcessVehicleSkidding/PlaySkidSound memang
tidak memanggil IsSoundBankLoaded. Skrip reentransi
lama menarget nama real-run PlaySkidSound (lihat
temuan sistemik). Fix: seed 4 roda WS_SKIDDING,
wheelSpeed +0xA10=1,0 (roda depan dilewati
rearSkiddingOnly, dua roda belakang drive '4'
menyumbang 0,375+0,375 pada fSpeed 0,5), model
`AudioLog10`+`PlayTwinLoopSound`; reentransi dipindah
ke sink PlayTwinLoopSound — klaim ulang masuk cabang
UpdateTwinLoopSound karena m_SurfaceSoundID sudah
terisi. Dua skrip road-noise sudah pass di batch66
(firstFail di skrip ketiga) dan tidak disentuh.

## Fix 3: `b3_radio_track_station` — gate jam memotong semua skrip

Batch66: fail 1/8, "reentransi resolve model hilang:
mutasi(". seedRadio: GameClockDaysWhenStopped=1 jam
10, clockDays=2 clockHours=12, jadi
GameClockHoursSince=26 > 5 dan TrackRadioStation
return 0 di ketiga skrip — utama/lama lulus vakum.
Fix: bypass gate per stasiun
(GameClockDaysWhenStopped=-1), elapsed nyata
(timerMs 100000, stopped 95000, periode
10000/20000/30000): utama elapsed clamp 7000 slot 0
QueueUp(3,3); lama stopped=0 elapsed 100000
QueueUp(3,4) PlayTime 65000; mutasi stasiun 12
QueueUp(12,4) dengan mutateAt sink
GetRandomNumberInRange di dalam QueueUp (bukan nama
real-run QueueUp). Model GetRandomNumberInRange di
skrip utama/lama agar tidak vakum lagi. Risiko BELUM
TERBUKTI: QueueUp/ChooseMusicTrackIndex real-run
belum pernah jalan di A/B untuk state ini; divergensi
di sana akan muncul sebagai log beda baru, bukan
kegagalan vakum.

## Fix 4: `b3_streaming_service` — flag decoder tak terinisialisasi

Batch66: fail 2/8, refill log beda @6 orig
`virt5(...)=44100` vs rev `virt3(...)=44100`.
CAEStreamingChannel::FillBuffer membaca `flag` yang
tak terinisialisasi sesudah decoder FillBuffer
(slot 1); virtStub tidak menulis *flag, jadi cabang
bergantung residu stack per sisi: orig masuk cabang
next-stream (virt5 GetSampleRate), rev cabang
flag==0 (virt3 GetStreamPlayTimeMs di ekor
FillBuffer). Fix opt-in per skrip: Preset
`virtFlagZero` (default false, case lain tak berubah)
membuat virtStub slot 1 menulis *flag=0; disetel di
skrip refill + mutasi status. Skrip stopping tidak
disentuh.

## Fix 5: `b3_mp3_get_data_stream` — snprintf fortify rev tak ter-log

Batch66: fail 2/8, utama log beda @5 orig
`sink:snprintf("Track_%03d.mp3")="Track_004.mp3"=13`
vs rev langsung `virt0` (ZIPFile::Find). TERAMATI
relokasi artefak batch66: libdtrev punya slot GOT
`__vsnprintf_chk` (wrapper fortify snprintf lokal
pass_object_size di TU track loader), libGTASA.so
tidak — panggilan snprintf rev jalan nyata tanpa log.
Fix: sink `__vsnprintf_chk` (require longgar) dengan
stub yang me-log baris identik snprintfStub dan
maybeMutate("snprintf"), sehingga skrip mutasi
snprintf juga terpicu simetris. Risiko: case batch3
lain yang rev-nya memanggil snprintf fortify kini
ter-log; itu menyelaraskan dengan log snprintf polos
orig, dan di luar recording stub tetap memformat
nyata. Divergensi sesudah virt0 (ctor data stream,
Initialise, header) BELUM TERBUKTI.

## Sisa frontier (tidak dikerjakan, alasan per kategori)

29 simbol audioweap non-pass lain di batch66:

- Crash 14 simbol: `b2_mp3_d0`, `b2_oal_queue_play`
  (2), `b2_speech_conv` (3), `b2_veh_term_wreck_init`
  (3), `b2_prepare_stream`, `b3_veh_service`,
  `b3_veh_process_vehicle`, `b4_hw_service`,
  `b4_sound_manager_service`. Butuh isolasi titik
  crash per callee (disasm + seed), bukan tebakan.
- Timeout 2: `b2_radio_choose`
  (ChooseDJBanterIndex/ChooseTracksForStation).
- Fail divergensi source/urutan 8: `b2_veh_bicycle_boat`
  (2; orig IsSoundBankLoaded sebelum AudioLog10, rev
  sebaliknya — komentar batch46 di source menyatakan
  kebalikannya, perlu disasm ulang), `b2_veh_dummy`
  (4; state hash), `b2_veh_train_brakes`,
  `b4_process_aircraft`.
- Fail ULP float 3: `b3_veh_player_prop`,
  `b3_veh_dummy_prop`, `b3_veh_player_heli` — argumen
  AudioLog10 beda 1–2 ULP (kontraksi FP), state hash
  exact-byte ikut beda; perlu toleransi near-float
  opt-in di harness atau penyesuaian urutan aritmetika
  source (di luar izin edit slice ini).
- Fail lain 2: `b3_veh_just_got_in` (state hash skrip
  mutasi loadbank, log sink sama), `b3_veh_player_engine`
  (argumen CAESound::Initialise beda nyata, bukan ULP).

Di luar audioweap: `batch_audio` 9 simbol (fail/crash
batch47, belum masuk rotasi lagi) dan 93 simbol grup
dorman wave — jalur jujurnya menjalankan grup itu apa
adanya di rerun koordinator; file wave di luar izin
edit slice ini. audio15 tuntas 311/311 dan tidak ada
simbol tak-terklaim untuk case baru.

## File diubah (hanya slice audio)

- `device-test/native/tests/test_batch2_audioweap.cpp`
  — `b2_streaming_d0`, `b2_veh_road_skid`.
- `device-test/native/tests/test_batch3_audioweap.cpp`
  — sink+stub `__vsnprintf_chk`, Preset `virtFlagZero`
  + virtStub, `b3_radio_track_station`,
  `b3_streaming_service`.
- `device-test/proposals/batch67/audio.md` (file ini).

Tidak diubah: ledger/status-overrides, file bersama,
source Audio, slice lain. Tidak ada klaim DT_TEST baru
atau berubah (verifikasi parse regex gen_includes:
batch2 22 case, batch3 47 case, daftar
grup/nama/simbol identik dengan HEAD), tidak ada
duplikat klaim, tidak ada empty-state baru — justru
dua skrip vakum (radio utama/lama, skidding) dibuat
nyata. cases.inc regen oleh integrator.

## Verifikasi worker

- Audit ulang sesudah edit: Audio tetap 681/139,
  tak-terklaim 0, klaim ganda 0.
- Parse DT_TEST kedua file identik HEAD (di atas);
  kurung kurawal seimbang.
- Tanpa device/ADB/build/commit/push sesuai tugas;
  kelima fix BELUM TERBUKTI sampai rerun batch2+batch3
  koordinator. Ekspektasi: kelima case pass = +6
  verified; fail/crash baru menunjuk divergensi
  berikutnya di callee real-run (QueueUp, PlaySkidSound,
  decoder FillBuffer) atau sesudah virt0 GetDataStream.
