# Batch65 — AUDIO (audio15, HEAD 5343bed)

Basis TERAMATI: `~/workspace/gtasa-results/2026-12-22-batch64/audio15.jsonl`
= 301/301 pass, 0 fail/crash, 23.361 checks. Fix ctor CAESound
batch64 terbukti di perangkat; slice ini tuntas pada plafonnya.

## Audit sisa (TERAMATI, ledger HEAD 5343bed)

Audio 671 `verified` / 149 `reversed` dari 820 — sama batch63/64.
Parse seluruh `device-test/native/tests/*.cpp`: ke-149 simbol
`reversed` semuanya sudah terklaim case grup lain, tak-terklaim
= **0**. Tetapi klaim ≠ jalan: dari hasil batch64 semua grup,
hanya 35/149 yang muncul, dan semuanya non-pass (19 fail,
14 crash, 2 timeout di batch2/3/4 audioweap); 114 sisanya tidak
jalan sama sekali di batch64 (case dorman wave20/wave23/
batch_audio/dll, grupnya tidak termasuk run). Jadi cakupan
berikutnya bukan simbol baru, melainkan memindahkan simbol
yang bisa diisolasi dari case multi-simbol dorman/gagal ke
case satu-simbol audio15 yang jalan tiap batch. Itu yang
dilakukan di sini; kepemilikan klaim tidak berubah, koordinator
yang memutuskan verified dari hasil perangkat.

## Case baru (10, mode 2, `kTable_batch65`)

Semua `reversed` di ledger, terverifikasi mangled-nya thd ledger:

- `CAudioEngine::PlayPreloadedCutsceneTrack` +
  `PlayPreloadedBeatTrack` + `RetuneRadio` (dorman wave20):
  delegasi ke global cutscene/radio yang di-snapshot driver.
  Mode-2 men-seed cutscene status 8 (inaktif) sehingga
  `GetCutsceneTrackStatus`=0 dan RetuneRadio LANJUT ke tulisan
  radio (station tuple 0/1/2) — fixture wave20 status 3 justru
  early-return, domain ini beda dan lebih dalam. PlayPreloaded*
  menulis flag global cutscene (+ `m_bPlayingMissionCompleteTrack`
  di this untuk Beat), semua dibandingkan.
- `CAEStreamThread::WaitForExit` + `Stop` +
  `CAESmoothFadeThread::WaitForExit` (dorman wave23/batch_audio/
  wave68): `m_thread`/`m_Thread` di +0x00, tempat seed variant
  menaruh vtable rekaman — tanpa seed baru WaitForExit/Stop
  akan join/close vtable itu sebagai handle. Seed mode-2 baru:
  handle thread-selesai fabrikasi per objek (pola batch62;
  OS_ThreadLaunch asli crash di child fork), Stop juga
  `m_bActive`=1 agar pembersihannya teramati
  (`m_bInitialised`=0, jadi tak ada delete track-loader).
  Wave23 memakai OS_ThreadLaunch asli — jalur yang batch62
  buktikan crash — jadi case dorman itu memang tak bisa jalan
  apa adanya.
- `CAEStreamingChannel::Initialise` (batch3/4 audioweap +
  wave23) + `Pause` (wave159): Initialise = SetOriginalFrequency
  (22050) + `m_pReadBuffer=m_ReadBuffer` (ternormalisasi
  obj+offset) + `new OALSource` + SetStream, tanpa panggilan
  al* (ctor OALSource hanya inisialisasi field, TERAMATI
  source), return false dibandingkan; pointer heap oalSource
  ter-mask sebagai pointer asing berbeda (kelemahan terdokumentasi
  driver). Pause = gerbang `!oalSource || !IsBufferPlaying()`
  atas arena entity yang sama dengan case IsBufferPlaying
  channel_2 yang lulus; domain not-playing saja.
- `CAEDataStream::Close` (dorman wave20 file-fixture): seed
  mode-2 `m_File`=null (seed variant menaruh fake entity di
  +0x08) + `m_bInitialised`=1; OS_FileClose null-checks
  (TERAMATI batch62), return 0 + flag dibersihkan teramati.
  Domain handle-null saja, bukan file asli.
- `CAEWaveDecoder::FillBuffer` (dorman wave23): tail-call ke
  CAEDataStream::FillBuffer atas fake stream arena (size 0)
  → count 0, flag tak ditulis. Domain zero-count saja;
  OS_FileRead(null, buf, 0) BELUM TERBUKTI aman — bila crash,
  hanya case ini yang terblokir (satu simbol).

Audio15 kini 311 case. Tidak ada perubahan source: audit tidak
menemukan akar laten baru di slice ini, dan 10 simbol di atas
tidak butuh fix untuk di-A/B pada domainnya.

## Sisa 139 yang tidak dipindah (jujur)

- Vehicle 43: Process*/JustGot*/Terminate/Service dkk — butuh
  state kendaraan hidup; yang jalan di batch64 fail/crash di
  batch2/3/4 (fixture audioweap), bukan domain empty-state
  wave15. `GetVehicleAudioSettings` return struct by-value
  (sret) + indeks model-400 tanpa bounds — driver generik tak
  mendukung sret dan tuple-nya OOB; butuh driver khusus.
- Radio 15 + ambience/cutscene Service/Preload: loop choose
  tak terbatas, busy-wait, sleep 1 dtk (PreloadCutsceneTrack
  waitForLoad), state stasiun hidup.
- File/thread/OpenAL: bank/track loader Initialise/Load*,
  decoder Initialise/Fill/Feed/Decode, DataStream
  Fill/Seek/GetCurrentPosition/Initialise (OS_File atas handle
  null/asli; GetCurrentPosition null-safety BELUM TERBUKTI),
  OALSource Play/QueueBuffer/Update, streaming
  PrepareStream/FillBuffer/Service, smooth-fade Service/
  SmoothFadeProc (loop selama m_bActive).
- D0 deleting destructor (MP3BankLoader/MP3Decoder/
  StreamingChannel/WaveDecoder): D1/D2-nya sudah verified di
  audio15; D0 butuh alokasi heap per sisi (wave23 punya pola
  itu untuk WaveDecoder), driver generik memanggil di buffer
  stack — tidak dipindah agar tak mengklaim delete yang tak
  terjadi.
- Sisanya (collision/ped/ped-speech/police/frontend/weapon/
  weather/engine Service/Initialise/Shutdown, sound-manager/
  hardware Service/Initialise, GetBeatInfo, environment
  kamera): state hidup atau badan besar di luar domain
  empty-state; tetap milik grup pengklaimnya.

## Verifikasi host + risiko

- `g++ -std=c++17 -fsyntax-only -Wall -Wextra`
  test_wave15_audio.cpp lolos (warning cast FnV lama saja).
  NDK/arm64 + perangkat BELUM (koordinator).
- Risiko: 10 case baru bisa fail/crash di perangkat pada
  domainnya (terutama FillBuffer zero-count dan Pause
  not-playing); masing-masing satu simbol, tak memblokir
  301 case lama. Seed baru hanya aktif untuk 4 simbol
  bernama eksplisit, jadi case lama tak berubah perilakunya.
- Plafon bila semua lulus: audio15 311/311, Audio 681/820.
  Verified hanya dari A/B perangkat koordinator.
