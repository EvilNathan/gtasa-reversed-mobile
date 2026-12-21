# Batch44 — triase audioweap batch3/4 (dari hasil batch43)

HEAD fada80a, verified 14.679/18.265. Hasil batch43 audioweap
(tanpa case library): batch3 0 pass/29 fail/17 crash/1 timeout,
batch4 0/23/6, batch2 3/8/10/1, batch_audio 24/12/1.
Bukti lokal: jsonl batch43 + nm/readelf/byte audit
`device-test/build/lib/arm64-v8a/libGTASA.so` +
`libdtrev.so` build yang sama (bukan hash terkunci
12527bfd — rincian byte BELUM TERBUKTI untuk build terkunci).
Tidak ada rerun perangkat di slice ini; fix di bawah
BELUM TERBUKTI sampai rerun. Tidak ada klaim verified.

## Akar terbesar — state= selalu beda di batch3/4 (TERAMATI)

34 case firstFail murni `state=` (batch3 15, batch4 19),
semua 52 case fail batch3/4 failures 3/3, dan 4 case
seedCommon batch4 (remove_not_add, initialise/shutdown/
update_weapons) berhash identik persis orig
`afdbf720244d9d01` / rev `41c60166a8a1511f`, stabil
batch42→43. Itu tanda asimetri seed konstan, bukan
perilaku klaim.

Audit semua global fixture batch2/3/4/audio terhadap
nm kedua DSO + byte tabel mode-1:

- Satu-satunya global mode-1 (hash storage per sisi apa
  adanya, tidak di-reseed) yang byte-nya beda orig vs rev:
  `radioMgr` AERadioTrackManager 0x884EB0, decl 256 mode 1.
  Orig .data: seluruh 0x370 nol kecuali +0x64
  `m_nHardwareClientHandle` = -1 (4 byte 0xff di offset
  100). Rev: BSS, nol semua (definisi tanpa initializer;
  komentar source lama "BELUM TERBUKTI assumed zero").
  Akibatnya hash `state=` batch3/4 berbeda di SETIAP
  skrip apa pun klaimnya — batch3/4 mustahil pass.
  Batch2/batch_audio tidak punya entri radioMgr dan
  memang bisa pass; semua mode-1 lain byte-identik.
- 5 global mode-0 decl lebih besar dari objek asli kedua
  sisi (seedBase memset + snap hash menembus ke global
  tetangga yang berbeda per sisi): moodOverride 16>4,
  timeCycle 256>220, interesting 384>376, aimOffsets
  512>504, scene 64>16 (batch3/4; batch2 hanya
  moodOverride). Batch_audio bersih dari keduanya.

## Fix

Fixture (test_batch2/3/4_audioweap.cpp):
- radioMgr mode 1→0, ukuran 256→0x370 (objek writable,
  bukan tabel read-only): seedBase menolkan kedua storage,
  lalu seed +0x64=-1 di kedua storage (nilai awal orig),
  snap XOR mode-0 simetris, Sides save/restore seperti
  global mode-0 lain. Sekaligus menutup kebocoran tulisan
  klaim ke global radioMgr antar skrip/sisi.
- Ukuran 5 global di atas dipersis ke ukuran simbol asli
  (4/220/376/504/16); moodOverride juga di batch2.
- Overlap mode-0 sesudah perubahan: tidak ada (cek lokal
  ketiga file), jadi check setup "global tidak
  tumpang-tindih" tetap lulus secara konstruksi.

Source audio (bug data terbukti):
- `AERadioTrackManager.h`: `m_nHardwareClientHandle = -1`
  (in-class initializer). Objek global jadi .data statis
  persis orig, tanpa dynamic init: compile-check
  aarch64 menghasilkan simbol D 880 byte dengan satu-
  satunya byte nonzero 0xff×4 di +100 — byte-identik
  .data orig. Komentar definisi di .cpp diperbarui dari
  BELUM TERBUKTI ke TERAMATI.
- Fixture tetap di-seed eksplisit agar A/B simetris
  terlepas urutan rebuild libdtrev dan agar tulisan klaim
  tidak bocor antar skrip.

Perkiraan: 34 case state-only terbuka ke lapis berikut
(pass langsung BELUM TERBUKTI — skrip 2/3 tiap case belum
pernah terlihat bersih), 18 case log-beda tetap fail di
log-nya tapi state-nya tidak lagi menutupi, crash tidak
berubah. Ini prasyarat membaca firstFail batch3/4
berikutnya.

## Sisa triase batch43 (belum difix, akar belum terbukti)

- Crash signal 11: batch3 17 (veh_service/process_vehicle,
  proj_add/update, weapon_fire_instant/from_car/
  instant_car/check_occupant/bullet_impact/damage_event,
  break_init, object_ctor_dummy/create/create_dummy/
  process_control/explode, proc_add_object) + timeout
  water_initialise; batch4 6 (hw_service,
  sound_manager_service, object_c1/c2, projectile_c1/c2).
  Pola object/projectile lintas batch — INFERENSI seed
  CObject/CProjectile bersama, belum dilokalisasi sisi.
- Log beda batch3: AudioLog10 arg selisih 1–2 ulp
  (player_prop/dummy_prop/player_heli; urutan batch43
  sudah sama, nilai float rev beda rounding),
  player_engine CAESound::Initialise volume 0 vs -8.25,
  weapon_fire/fire_m16/fire_car2 urutan sink,
  take_photo CalcScreenCoors arg, break_render alpha
  255 vs 64, water_render sinf vs cosf, streaming_service
  + water_beach_toy virt5 float (orig f00000041/51 vs rev
  f6b6e6973 = byte "sink"), mp3_get_data_stream,
  hw_initialise alListenerfv asing vs DSO.
- Log beda batch4: process_aircraft (CMatrix::operator=
  vs CVector::Normalise), do_fixed/fire_fixed
  FindObjectsInRange arg float, pre_render_water ret
  NULL vs OBJ0.

## File yang diubah slice ini

- device-test/native/tests/test_batch2_audioweap.cpp
- device-test/native/tests/test_batch3_audioweap.cpp
- device-test/native/tests/test_batch4_audioweap.cpp
- source/game/Audio/AERadioTrackManager.h + .cpp
- device-test/proposals/batch44/audioweap.md (ini)

test_batch_audio.cpp tidak diubah (audit bersih).
Syntax/compile-check: 3 TU test + AERadioTrackManager.cpp
dengan `aarch64-linux-android26-clang++ -O2 -std=c++17
-fPIC -c` (test `-Idevice-test/native`, source `-Isource`)
lulus; host g++ -fsyntax-only juga lulus.
Tidak commit/push, tidak perangkat, tidak file bersama.
Rerun disarankan: batch3 + batch4 apa adanya, lalu triase
firstFail lapis berikut (state-only yang tersisa sekarang
berarti beda state klaim sungguhan) dan crash
object/projectile.
