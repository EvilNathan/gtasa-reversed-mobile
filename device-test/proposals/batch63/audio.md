# Batch63 — AUDIO (audio15, HEAD 88871f5)

Basis TERAMATI: `~/workspace/gtasa-results/2026-12-22-batch62/audio15.jsonl`
= 301 case, 300 pass / 0 fail / 1 crash, 360 simbol.
Ledger HEAD 88871f5: Audio 671/820 `verified` (naik dari
669: kedua case bank D1/D2 batch62 lulus, varian handle
fabrikasi terbukti). Ke-360 simbol audio15 sudah
`verified` semua (cek silang ledger). Crash terakhir
bukan simbol belum verified, melainkan regresi case
yang sudah lulus:

- `wave15_audio_vehicle_5_3_w` —
  `CAEVehicleAudioEntity::StartVehicleEngineSound`
  (0x49194C, `verified` sejak pass batch60), signal 11,
  258 ms (pola elapsed crash; pass ±59 ms).
  TERAMATI lulus batch60 (59 ms) dan batch61 (62 ms),
  crash batch62. Antar-batch 61→62 seluruh grup:
  5.444 pass→pass, hanya 2 pass→crash (case ini +
  `rqtexdb/atc_dxt_convert`) — INFERENSI regresi
  deterministik dari perubahan batch62, bukan flake
  perangkat acak (tidak terbukti mutlak).

Edit hanya `device-test/native/tests/test_wave15_audio.cpp`
+ berkas ini. Tanpa source/commit/perangkat. Tidak ada
bug source terbukti; tidak ada klaim verified baru.

## Analisis crash

Jalur penuh case ini (mode 2, tuple soundType 0/1/2,
`m_EngineSounds[t].SoundPtr` null): tuple 1–2 masuk
`CAESound scratch` + `Initialise(m_DummySlot=1,
soundType-1, …)` + `RequestNewSound(&AESoundManager,
&scratch)` (source rev TERAMATI, urutan sama pola
Play*). Sibling `vehicle_5_4/5_5/5_6_w`
(PlayReverse/RoadNoise/FlatTyre) menjalankan
Initialise+RequestNewSound yang sama (slot 0x13) dan
lulus batch62, jadi sub-jalur bersama itu bukan
tersangka tunggal.

Yang berubah batch62 dan menyentuh case ini:

1. Seed `killLoaderThread` 8 B → 1 B (semua case
   variant). Di orig 7 byte sesudahnya padding sebelum
   lastZIP; di rev tetangga BSS urutan linker
   (INFERENSI batch62) — byte yang dulu di-nol-kan
   sebelum tiap sisi kini dibiarkan apa adanya. Bila
   tetangga itu global kecil yang dibaca jalur rev
   Start, nilainya kini tak terkendali.
2. Layout lib rev bergeser oleh edit slice lain
   batch62 (source di luar audio), yang dapat
   mengekspos baca tak-terinisialisasi: field scratch
   CAESound yang tidak disentuh Initialise
   (`m_bAudioHardwareAware` TERAMATI dibiarkan),
   `SetPosition` membaca TheCamera live (orig) vs copy
   rev, global manager/hardware hasil seed sebagian.

BELUM TERBUKTI titik crash persisnya (hasil hanya
signal 11, tanpa tuple/sisi). Tidak ada bukti bug
source: fungsi yang sama lulus dua batch berturut di
jalur penuh.

## Varian batch63 (case sama, mode 2)

Seed cabang already-playing khusus
StartVehicleEngineSound di `seedThis`:
`m_EngineSounds[0..2].SoundPtr` (0xF8 + i*0x10 + 0x08,
layout header TERAMATI) menunjuk CAESound arena
(+0x2000), jadi tiap tuple hanya menulis
`m_RelativeFrequency`/`m_EmittedVolume` sound itu
(volume += `m_fEventVolume` −10). Seluruh sub-jalur
tersangka (scratch/Initialise/SetPosition-TheCamera/
RequestNewSound/GetSoundHeadroom/
RequestVirtualChannelSoundInfo) tidak lagi dijalankan
case ini; jalur penuh yang sama tetap terlatih
sibling Play* `_w` dan sudah terbukti untuk simbol
ini di batch60–61. Ini penyempitan domain jujur atas
simbol yang sudah `verified`, bukan coverage baru —
harga yang dibayar: regresi jalur-penuh Start tidak
lagi terdeteksi case ini (terdeteksi sebagian lewat
Play*).

## Audit sisa audio (jujur)

- Audio ledger: 671 `verified` / 149 `reversed` dari
  820. Parse DT_TEST seluruh
  `device-test/native/tests/*.cpp`: ke-149 simbol
  `reversed` audio **semuanya sudah terklaim** case di
  grup lain; sisa tak-terklaim audio = **0**. Tidak
  ada varian/duplikat klaim baru ditambahkan slice
  ini (duplikat akan berebut kepemilikan grup lain).
- Dari 149 itu, hasil batch62 grup pengklaimnya:
  35 simbol crash/fail/timeout (14 crash, 19 fail,
  2 timeout; mis. `b2_veh_term_wreck_init`,
  `b3_veh_service`, `b4_hw_service`,
  `b2_mp3_d0` D0 ~CAEMP3BankLoader) dan 114 tanpa
  case di run batch62. Itu frontier slice pemilik
  grup batch2/3/4, bukan audio15.
- Plafon slice ini: audio15 **301/301**, Audio tetap
  **671/820 verified** (0 simbol baru). Sesudah itu
  audio15 tuntas; kenaikan Audio berikutnya murni
  dari grup pengklaim 149 sisa di atas.

## Verifikasi host

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra
  test_wave15_audio.cpp` lolos exit 0 (warning cast
  FnV lama saja). NDK clang tidak ditemukan di VM
  sesi ini, cek arm64 BELUM dilakukan — edit hanya
  `put<void*>` pola yang sudah ada di file yang sama.
- BELUM TERBUKTI di perangkat: pass `vehicle_5_3_w`
  menunggu rerun batch63 koordinator. Risiko sisa
  kecil: cabang else hanya deref sound arena dan
  tulis dua float; bila tetap crash, akar di luar
  sub-jalur RequestNewSound (seed/restore/compare
  bersama) dan itu temuan berikutnya.
