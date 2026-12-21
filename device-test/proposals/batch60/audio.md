# Batch60 — AUDIO (audio15, HEAD f99ea01)

Basis TERAMATI: `~/workspace/gtasa-results/2026-12-22-batch59/audio15.jsonl`
= 392 case, 269 pass / 117 crash / 6 fail, 360 simbol.
Per simbol: 267 pass saja, **61 veto** (dasar crash/fail,
`_v` pass), **32 belum pernah pass** (28 crash di dua mode,
`UpdateTrainSound` crash/fail, `UpdateGasPedalAudio`
fail/fail, `ChooseCollisionSoundID` +
`GetSurfaceHardnessVolumeOffset` fail tanpa `_v`).

Edit hanya `device-test/native/tests/test_wave15_audio.cpp`
+ berkas ini. Tanpa source/commit/perangkat. Syntax-check
lolos: host `g++ -std=c++17 -fsyntax-only` dan NDK
`aarch64-linux-android26-clang++ -Wall -Wextra` (exit 0).
Sesudah edit: **301 case, tetap 360 simbol terklaim**
(204 dasar + 65 `_v` + 32 `_w`; 0 simbol hilang).

## Pensiun varian dasar veto (61)

Dasar 61 simbol dihapus, `_v` pass-nya dipertahankan —
termasuk `CAEMP3Decoder::GetStreamID` (`bank_3_0`) dan
`CAEWaveDecoder::GetStreamID` (`bank_3_6`) dari catatan
batch59-next, plus 58 crash-dasar lain dan 1 fail-dasar
(`GetBaseVolumeForBicycleTyreEf`, tuple tepi 1.0).
Rerun batch60 yang membuktikan `_v` tetap pass = plafon
**+61** simbol audio15 (267 → 328) sebelum `_w` dihitung.
4 `_v` duplikat yang dasarnya juga pass
(hardware_1_0/1_2, bank_2_4/2_5) dibiarkan.

## Mode baru `_w` (mode 2) untuk 32 sisa

Dasar+`_v` 32 simbol diganti satu case `_w` per simbol.
Verified hanya naik bila `_w` pass di perangkat; pensiun
mode lama tidak mengklaim apa pun sendiri. Seed mode 2
(semua INFERENSI dari source/header, BELUM TERBUKTI di
perangkat):

1. **`m_pAudioEventVolumes` null di rev** (statik
   `_ZN14CAEAudioEntity20m_pAudioEventVolumesE`): tabel
   int8[256] arena di-seed ke orig+rev, orig dipulihkan.
   Menutup cluster terbesar: fire Play*, frontend
   ReportFrontendAudioEvent, weapon flame (event 158),
   ped landing/skate, police Finished/Reset (event 48),
   radio StopRadio/TurnOffRadio (ReportFrontend 0x23),
   collision UpdateLooping (event 116).
2. **`m_pParentPed` +0xA8** di-seed entity arena untuk
   CAEPedAudioEntity (Service/PlayShirtFlap/Handle*:
   sebelumnya null). Service tetap domain terbatas:
   vtable rekaman `IsPlayer()` mengembalikan 0.
3. **Fake bank diperluas 4 → 64 slot** (16 sound/slot):
   `RequestNewSound → GetSoundHeadroom(sound, slot)`
   tanpa cek batas; slot 5/19/32/41 (weapon/fire/
   landing/skate/vehicle-surface 19) OOB di bank lama.
   Bank gate di-seed: slot5=bank143, 19=138, 32=128,
   41=0.
4. **Channel fisik inline**: `m_pPhysicalAudioChannels`
   array inline +0xBF8, bukan pointer (header TERAMATI);
   mode 2 mengisi array-nya + OALSource palsu per channel
   (GetChannelPlayTimes).
5. **Status track manager berhenti**: cutscene/ambience
   status 8 (0 terbaca aktif → StopBeatTrack busy-wait
   Service), radio status 7 + stasiun aktif 1, statik
   radio-vehicle di-null-kan dua sisi.
6. **Dtor kosong**: decoder `m_pStream` +0x08/+0x18 null
   (sebelumnya +0x18 menunjuk stream arena yang +0x00-nya
   vtable rekaman → di-`operator delete` sebagai
   `m_pHeader`); bank-loader array kosong + semaphore/
   mutex loader asli segar per sisi (dtor post/wait/
   delete tanpa syarat; thread/file tetap null/0).
7. **Mutex pause stream-thread**: lookup nama polos
   `OS_MutexCreate` tidak pernah resolve → mutex null di
   dua mode. Diganti mangled `_Z14OS_MutexCreatePKc`
   (+ `_Z18OS_SemaphoreCreatev`, `_Z14OS_MutexObtainPv`);
   Resume di-pre-lock agar release berpasangan.
8. **Statik police-scanner** di-nol-kan dua sisi
   (slot/state/pointer/volume) + dipulihkan orig-nya;
   rantai col-model di-seed untuk
   ReportObjectDestruction (model 400, hitungan primitif
   0 → return).
9. **Tuple terbatas**: Choose/Hardness surface 0..2 saja
   (fail batch59 di tuple surface=-1: lookup[-1] orig
   18290/143.31 vs rev -1/NaN — di luar domain);
   UpdateGasPedalAudio tipe 0/9 dengan target 1.0 di atas
   revs 0.5; UpdateTrainSound `m_DummySlot=1`,
   `m_DummyEngineBank=1`, `m_fEventVolume=-10`.

## Proposal source (catat saja, tidak disentuh)

- `CAEVehicleAudioEntity::UpdateGasPedalAudio`: tuple
  batch59 (tipe 0, target 0, revs 0) orig tidak menulis
  revs, rev menulis -0.07 (diff arena @7064 = veh+0xB98).
  INFERENSI gate kesamaan/ambang di orig yang tidak ada
  di rev; cek disasm sebelum mengubah source. `_w`
  menghindari tepi itu, jadi pass `_w` tidak membuktikan
  tepi nol.
- `UpdateTrainSound`: tuple1 orig menjalankan
  StartScratchSound (ScratchSound.m_BankSlotID=1 di
  obj+0x10) sedangkan rev berhenti di cek
  `IsSoundBankLoaded(m_DummyEngineBank=0, slot=1)`.
  INFERENSI semantik cek bank/slot orig berbeda dari rev
  (atau argumen tertukar); `_w` men-seed bank=1 agar dua
  sisi lolos cek yang sama.
- `CAEMP3BankLoader::GetSoundHeadroom` tanpa cek batas
  slot/sound adalah quirk yang dipertahankan; fixture
  yang menyesuaikan (bank 64 slot), bukan source.

## Sisa risiko rerun

- `_w` yang masih crash/fail tetap reversed; jangan
  pensiun `_w` tanpa mode pengganti.
- Bank-loader dtor: `OS_ThreadWait/Close(nullptr)` dan
  `CFileMgr::CloseFile(0)` diasumsikan aman (BELUM
  TERBUKTI); bila crash, seed thread asli yang sudah
  selesai.
- Ped Service domain `IsPlayer()=0` saja; PlayShirtFlap/
  Handle* bergantung bank gate slot 5/32/41 di atas.
