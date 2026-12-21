# Batch64 — AUDIO (audio15, HEAD acce3f9)

Basis TERAMATI: `~/workspace/gtasa-results/2026-12-22-batch63/audio15.jsonl`
= 301 case, 300 pass / 0 fail / 1 crash, crash yang sama
`wave15_audio_vehicle_5_3_w`
(`CAEVehicleAudioEntity::StartVehicleEngineSound` 0x49194C,
signal 11, 210 ms) MESKIPUN seed already-playing batch63
sudah terpasang. Jadi akar di luar sub-jalur
Initialise/RequestNewSound — dan memang di situ petunjuknya:
cabang else hanya menulis dua float ke sound arena, sisanya
adapter bersama yang dipakai 300 case lulus. Yang tersisa
di badan fungsi itu sendiri: destruktor `CAESound scratch`
lokal.

## Akar (disasm, TERAMATI)

Orig `StartVehicleEngineSound` 0x49194C (scratch di `sp`):

- `0x491964: str xzr, [sp, #0x10]` — `scratch.m_pPhysicalEntity`
  (+0x10) dinolkan TANPA SYARAT di entry, sebelum cabang
  SoundPtr/early-return mana pun.
- Semua jalur keluar (`0x491A30`) memanggil
  `~CAESound` (0x483524) pada scratch itu; dtor membaca
  `[this+0x10]`, dan bila non-null memanggil
  `CEntity::CleanUpOldReference` padanya.

Pola sama di sibling: PlayReverseSound 0x491A64
`str xzr,[sp,#0x10]`, PlaySkidSound 0x4898A8
`str xzr,[sp,#0x20]` (scratch di sp+0x10). Jadi default
ctor CAESound yang ter-inline di orig TIDAK trivial: ia
menolkan `m_pPhysicalEntity` saja, field lain (posisi
termasuk) dibiarkan tak terinisialisasi. (Disasm baca-saja
dari lib lokal; alamat ketiga simbol cocok persis ledger.)

Rev salah memodelkannya: `CAESound() {}` di
`AEVehicleAudioEntity.h` dan `CAESound() = default` di
`AESound.h`, komentarnya mengklaim trivial. Akibatnya
scratch lokal rev membawa sampah stack di +0x10, dan:

- Start tuple soundType=0 (SoundPtr null → early return)
  dan cabang already-playing (seed batch63) tidak pernah
  menyentuh scratch → `~CAESound` deref sampah itu →
  signal 11. Itu sebabnya seed batch63 tidak menolong:
  ia memindahkan case DARI jalur yang menolkan
  (`scratch.m_pPhysicalEntity = nullptr` eksplisit sebelum
  Initialise) KE jalur yang crash.
- Lulus batch60/61 = INFERENSI sampah stack kebetulan
  null/valid di layout lib saat itu; geser layout
  batch62 mengeksposnya. Bukan flake perangkat.

Laten yang sama di `AEVehicleAudioEntity.cpp`: scratch
lokal tanpa penolan tanpa-syarat di PlaySkidSound,
PlayTrainBrakeSound, dua blok Terminate/JustGotOut, dan
satu situs lain (baris 2439); PlaySurfaceSound (Reverse/RoadNoise/
FlatTyre) menolkan hanya di cabang Initialise. Semua
sembuh oleh fix ctor yang sama, bukan per-situs.

## Fix (file slice audio saja)

- `source/game/Audio/AEVehicleAudioEntity.h` +
  `source/game/Audio/AESound.h` (dua definisi CAESound
  yang ada): `CAESound() : m_pPhysicalEntity(nullptr) {}`,
  komentar trivial dikoreksi dengan bukti disasm. Ini
  persis perilaku orig; penugasan `= nullptr` manual yang
  sudah tersebar di TU audio jadi redundan tapi tak
  berbahaya. Array `m_VirtuallyPlayingSoundList[300]` di
  CAESoundManager dan member ScratchSound ikut ternolkan
  seperti orig (manager ctor rev sudah menolkan manual).
- `device-test/native/tests/test_wave15_audio.cpp`:
  pensiun veto/penyempitan batch63 — seed already-playing
  `m_EngineSounds[0..2].SoundPtr` dicabut, case kembali
  jalur penuh (tuple 0 early-return, tuple 1/2
  Initialise+RequestNewSound) seperti batch60/61, kini
  deterministik karena ctor rev benar. Komentar singkat
  ditinggalkan agar penyempitan itu tak dipasang lagi.

Tidak ada klaim verified baru: simbol sudah `verified`,
plafon slice audio15 **301/301**, Audio tetap **671/820**.

## Audit dorman (jujur)

Ledger HEAD acce3f9: Audio 671 `verified` / 149 `reversed`
dari 820. Parse seluruh `device-test/native/tests/*.cpp`:
ke-149 simbol `reversed` audio semuanya sudah terklaim
case grup lain, tak-terklaim = **0** (sama audit batch63).
Tidak ada case dorman bernilai yang bisa ditambah slice
ini tanpa merebut kepemilikan grup lain; kenaikan Audio
berikutnya murni dari grup pengklaim 149 itu. Fix ctor di
atas mungkin ikut menyembuhkan crash laten grup tersebut
bila ada yang menabrak scratch tak-ternolkan — BELUM
TERBUKTI, bukan klaim.

## Verifikasi host + risiko

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra`
  test_wave15_audio.cpp lolos (warning cast FnV lama saja);
  TU AESound.cpp, AESoundManager.cpp,
  AEVehicleAudioEntity.cpp syntax-only lolos; TU kecil
  yang meng-include masing-masing header dan membaca
  `m_pPhysicalEntity` lolos. NDK/arm64 + perangkat BELUM
  (koordinator).
- Risiko sisa kecil: perubahan header menyentuh semua TU
  audio yang meng-include kedua header itu — perilakunya
  hanya menulis null ke field yang di orig memang selalu
  null sesudah konstruksi, jadi post-state A/B yang
  dibandingkan tidak berubah selain crash hilang. Bila
  rerun batch64 masih crash di case ini, akar berikutnya
  di luar dtor scratch dan temuan disasm ini gugur —
  tapi bukti entry-store + dtor + seed-else-tetap-crash
  bertiga menunjuk satu titik yang sama.
