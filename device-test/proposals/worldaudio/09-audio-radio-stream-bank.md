# Proposal adapter A/B — AUDIO-RADIO-STREAM-BANK (worker 9/10)

Draft pendamping: `09-audio-radio-stream-bank.cpp` (belum masuk build;
integrasi = pindah ke `device-test/native/tests/` + regenerasi
`cases.inc` oleh integrator). Tidak ada file bersama yang disentuh,
tidak ada kode reversed yang diubah, tidak ada perangkat/ADB dipakai
dalam analisis ini. Semua klaim layout/dependensi TERAMATI dari
`source/` + header `VALIDATE_*`; hal yang belum terbukti ditandai
BELUM TERBUKTI.

## Ringkasan + selisih hitungan ledger

Tugas menyebut 125 fungsi (Radio 36, StreamingChannel 19,
MP3BankLoader 17, StreamThread 13, MP3Decoder 11, MP3TrackLoader 4,
StreamingDecoder 2, DataStream 5, LoadTask 2, BankLoader 4,
WaveDecoder 6, SmoothFadeThread 6). Ledger saat ini
(`ledger/functions-arm64.csv`, status != verified, simbol unik per
mangled) memberi **128**: Radio **38** (+2 = `Save`/`Load`, yang
mungkin dihitung di slice SaveLoad) dan MP3BankLoader **18** (+1,
satu alias C1/C2). Kelas lain persis sama. Saya klasifikasikan
ke-128-nya; untuk subset 125 versi tugas (tanpa Radio Save/Load dan
tanpa satu alias ctor MP3BankLoader) angkanya **63 bisa / 61 parsial
/ 1 tidak-bisa**.

**Total 128: 63 bisa-A/B-langsung, 64 parsial, 1 tidak-bisa.**

Definisi kelas:

- **bisa** — adapter differential deterministik dengan pola harness
  yang ada (fork-per-case, `c.pair(mangled)`, seed objek/global
  identik per sisi, banding return + byte objek ternormalisasi
  pointer): objek fabrikasi ber-layout header, static/global
  di-seed lewat `c.origFn/c.revFn` (pola `test_events.cpp` untuk
  `CTimer`, `test_audio_util.cpp` untuk tabel log), `srand(seed)`
  sebelum tiap sisi untuk jalur `rand()` libc bersama, vtable
  decoder palsu buatan adapter, dan/atau file sintetis kecil yang
  ditulis adapter ke external-files-dir APK tes. Tanpa state game
  hidup, tanpa konteks OpenAL, tanpa cache asli.
- **parsial** — hanya sebagian cabang yang deterministik terisolasi,
  atau butuh satu prasyarat tambahan: salinan cache asli, akses
  global yang belum terbukti ada di dynsym original, sumber OpenAL
  palsu tanpa konteks, thread nyata dengan polling/timeout, atau
  jam dinding (banding invarian, bukan nilai persis). Fungsi tetap
  bisa naik `verified` dari cabang yang diuji (konvensi RESULTS.md:
  simbol verified bila ada varian yang pass), tapi cakupannya harus
  dicatat apa adanya.
- **tidak-bisa** — A/B langsung mustahil/berbahaya by design.

Satu-satunya tidak-bisa: `CAEStreamingDecoder::~CAEStreamingDecoder`
D0 (0x486A50) — di original itu bare `brk #1` trap (kelas abstrak,
tidak pernah di-delete lewat base; TERAMATI di komentar
`AEStreamingDecoder.cpp`), sedangkan rev adalah deleting dtor
sungguhan (deviasi tercatat). Memanggilnya di sisi original pasti
crash; ini sekelas "deleting dtors honestly excluded" di RESULTS.md
wave 13. `GetHeader` pasangannya bisa.

## Pola adapter (mengikuti test_audio_util / test_ped_vehicle_audio)

1. **Objek fabrikasi, bukan header source.** Adapter mendefinisikan
   struct ABI lokal dari offset `VALIDATE_OFFSET` (pola
   `test_audio_util.cpp:25-54`): DataStream 0x38, BankLoader 0x28,
   MP3BankLoader 0x50 (bankSlots OSArray @0x40, zipFiles @0x30),
   MP3Decoder 0x80, WaveDecoder 0x50, StreamingDecoder 0x10,
   TrackLoader 0x38, StreamThread 0x58, SmoothFadeThread 0xA20,
   StreamingChannel 0x24090 (buffer statis besar seperti
   `test_ped_vehicle_audio.cpp` kObjSize 0x30000; banding hanya
   jendela field, bukan 0x24000 byte m_ReadBuffer), Radio 0x370.
   Pointer hasil alokasi (dataBuffer, tabel DAT, OALSource) tidak
   dibandingkan mentah: normalisasi ke offset/isi (pola
   normalise/maskDifferingPtrs ped_vehicle), isi array dibandingkan.
2. **Static/global kembar di-seed per sisi.** Yang penting di slice
   ini: history radio adalah **static**, bukan member —
   `m_nMusicTrackIndexHistory[14][20]` @0xBABA1C,
   `m_nIdentIndexHistory` @0xBABB34, `m_nAdvertIndexHistory`
   @0xBACCF4, `m_nDJBanterIndexHistory` @0xBAC5B4 (alamat TERAMATI
   di header; mangled
   `_ZN20CAERadioTrackManager24m_nMusicTrackIndexHistoryE` dst).
   Begitu juga statik statistik `m_nStats*`/`m_nSpecialDJBanter*`
   yang ditulis `ResetStatistics`/`CheckForMissionStatsChanges`,
   `CTimer::m_snTimeInMilliseconds{,PauseMode}` + flag pause
   (sudah terbukti bisa di-seed di test_events), dan
   `CFileMgr::ms_dirName/ms_rootDirName`. BELUM TERBUKTI: apakah
   semua static itu ada di dynsym original — `OrigSym` hanya
   fallback ke alamat ledger untuk fungsi, bukan data. Probe
   pertama integrator: satu case yang me-resolve semua nama global
   di bawah dan melaporkan mana yang nullptr; yang nullptr turun
   kelasnya ke parsial (atau integrator mengekspos `g_origBase` ke
   `dt::Ctx` — perubahan file bersama, di luar wewenang proposal
   ini — lalu alamat header di atas bisa dipakai langsung).
3. **`srand` untuk radio.** `CAEAudioUtility::GetRandomNumberInRange`
   memakai `rand()` libc (TERAMATI AEAudioUtility.cpp:74) — satu
   proses, satu urutan bersama untuk orig+rev. `srand(seed)` tepat
   sebelum panggilan tiap sisi membuat urutan identik dan
   deterministik. Tabel `gRadio*` adalah .rodata di kedua lib
   (isi sama diasumsikan dari reversed yang lolos host test;
   BELUM TERBUKTI bitwise — justru itu yang diuji Choose*).
   Station dibatasi 0..11 (+12/13 untuk cabang khusus), history
   di-seed pola yang memaksa retry-loop Choose* berjalan beberapa
   putaran, bukan sekali jadi.
4. **Decoder palsu via vtable adapter.** StreamingChannel hanya
   memanggil decoder lewat vtable (slot: Initialise, FillBuffer,
   GetStreamLengthMs, GetStreamPlayTimeMs, SetCursor, GetSampleRate,
   dtor D2/D0, GetStreamID, GetHeader — TERAMATI
   AEStreamingDecoder.h). Adapter membuat objek 0x10+ dengan vptr ke
   tabel fungsi stub adapter yang mencatat panggilan dan mengisi
   buffer pola; objek yang sama bentuknya dipakai kedua sisi
   (stub di libdtrev, dipanggil dari orig juga — aman karena stub
   tidak menyentuh state lib mana pun). Ini membuat
   `FillBuffer` kanal (loop-track, ganti next-stream, trim sync-word,
   beda sample-rate → silence) bisa diuji penuh tanpa file/OpenAL.
   Cabang tanpa-next-stream menyentuh `alGetSourcei` → parsial.
5. **Sumber OpenAL palsu.** `OALSource` 0x40 fabrikasi dengan
   `sourceId != 0` (ObtainSource jadi no-op), `type != 2` (hindari
   UnqueueBuffers), `curState` di-preset (hindari alGetSourcei yang
   menulis sampleOffset tak terinisialisasi bila gagal), `refCount`
   besar. Sisa panggilan `alSourceStop/alSourcef/alSourcePlay(id
   palsu)` tanpa konteks: orig = OpenAL statis di libGTASA, rev =
   `rev_al*` hasil reverse di libdtrev; keduanya diharapkan
   error/no-op (test_lib2 sudah menjalankan jalur OpenAL
   no-context). BELUM TERBUKTI untuk tiap entry point — karena itu
   semua fungsi yang menyentuh al* saya kelas parsial, bukan bisa,
   sampai probe no-context per entry point lolos.
6. **File sintetis + probe root path.** Lihat bagian data di bawah.

## Kebutuhan data: sintetis dulu, cache `/sdcard/GTASA/files/audio` sebagai cadangan

Tidak ada fungsi slice ini yang *wajib* cache asli untuk cabang
utamanya. Yang dibaca kode (TERAMATI string di source):

| Path relatif kode | Pembaca | Sintetis cukup? |
|---|---|---|
| `AUDIO\CONFIG\BANKSLOT.DAT` (int16 count + tBankSlot 0x12D4/rec) | BankLoader::LoadBankSlotFile | ya, 2-3 record |
| `AUDIO\CONFIG\BANKLKUP.DAT` (tBankLookup 0xC/rec) | LoadBankLookupFile | ya |
| `AUDIO\CONFIG\PAKFILES.DAT` (tSfxPackFile 0x34/rec) | LoadSFXPakLookupFile | ya, BaseFilename "TESTSFX" |
| `AUDIO/CONFIG/SOUNDINF.DAT` (int32 count + per bank numSounds + tSound 0xC) | MP3BankLoader::Initialise, LoadTask::TryLoadSound | ya |
| `AUDIO\CONFIG\STRMPAKS.DAT` (tStreamPackFile 0x10/rec) | TrackLoader::LoadStreamPackTable | ya |
| `AUDIO\CONFIG\TRAKLKUP.DAT` (tTrackLookup 0xC/rec) | LoadTrackLookupTable | ya |
| `AUDIO/CONFIG/TRKHEAD.DAT` (tTrackHeader 0x1F84/track) | TrackLoader::Initialise/GetDataStream | ya, beat list pola |
| `AUDIO\STREAMS\<pack>.osw` (zip berisi `Track_%03d.mp3`) | GetDataStream | ya bila format zip .osw = zip standar (BELUM TERBUKTI dari source; ZIPFile::Find/ReadExisting belum di-reverse di slice ini) |
| `AUDIO\SFX\<pack>.osw` | MP3BankLoader::Initialise (ZIP_FileCreate), LoadTask | sama seperti di atas |
| file stream bebas (nama dari DataStream ctor) | DataStream/MP3/Wave decoder | ya: WAV 44-byte header + PCM pola; MP3 frame sintetis |

Catatan per format:

- **WAV**: `CAEWaveDecoder::Initialise` hanya membaca header 44
  byte dan menuntut 16-bit/2ch/panjang >7007 ms dari *field header*
  (dwDataSize/dwSRate), bukan dari ukuran file. File sintetis
  44 byte + ekor PCM pendek cukup untuk Initialise/GetSampleRate/
  GetStreamLengthMs; FillBuffer/SetCursor/GetStreamPlayTimeMs
  butuh ekor sepanjang yang diuji saja. Varian rusak (8-bit, mono,
  dwSRate 0, header terpotong) wajib ikut — tidak ada cek magic
  RIFF di kode (quirk TERAMATI), jadi header sampah pun dibandingkan.
- **MP3**: decoder memakai mpg123 feed API di kedua lib
  (orig statis, rev hasil reverse; wave 9-11 sudah memperbaiki
  mpg123 handle/readers). Frame MPEG1 Layer III sintetis
  (header `FF FB 90 00`, frame 417 byte @128kbps/44.1kHz, payload
  nol) berulang ±200 frame diharapkan ter-decode jadi PCM senyap
  deterministik — BELUM TERBUKTI mpg123 menerima payload nol tanpa
  side-info valid. Cadangan yang pasti: satu `Track_*.mp3` asli
  disalin integrator dari cache ke external-files-dir APK tes
  (README device-test: cache read-only, salin subset dulu; jangan
  ubah cache). Draft .cpp mencoba sintetis dulu, lalu file
  `dt_fixture.mp3` di external-files-dir, dan melaporkan check
  gagal yang jelas bila keduanya tidak ter-decode — bukan diam-diam
  pass. `DecodeEntireFile` juga harus diuji dengan data sampah/
  kosong/terpotong (return nullptr) dan canary di sekitar out-param
  `sampleRate`: original menulis 8 byte lewat `uint32*` (quirk
  TERAMATI di AEMP3Decoder.cpp) sedangkan rev menulis sempit
  (deviasi tercatat) — adapter menaruh canary dan *mencatat*
  perbedaan itu sebagai near-miss/deviasi, bukan failure, atau
  integrator memutuskan menyamakan rev. Ini temuan nyata yang akan
  muncul di A/B pertama.
- **Encrypted stream**: `AEStreamTransformer` key .bss nol di kedua
  lib sampai Initialise dipanggil (identity, quirk TERAMATI), jadi
  FillBuffer encrypted dengan key nol = plaintext. Untuk menguji
  XOR sungguhan, panggil `CAEStreamTransformer::Initialise` per
  sisi dulu (di luar slice, 0x4870F8) — key konstanta sama, hasil
  harus identik. Draft melakukannya sebagai varian terpisah.
- **Root path BELUM TERBUKTI.** `OS_FileOpen(area 0, …)` belum
  di-reverse; apakah nama relatif dibuka dari cwd proses, dari
  root yang diset Java game (tidak ada di APK tes), atau absolut
  diteruskan apa adanya, tidak diketahui dari source slice ini.
  `CFileMgr::OpenFile` menempel `ms_dirName` di depan nama tanpa
  `:` (TERAMATI FileMgr.cpp), dan path CONFIG memakai backslash
  (`AUDIO\CONFIG\…`) sedangkan SOUNDINF/TRKHEAD memakai slash —
  konversi `\`→`/` diasumsikan ada di OS_FileOpen (game jalan di
  Android), BELUM TERBUKTI di konteks APK tes. Rancangan probe
  (case pertama, sebelum case file lain): DataStream::Initialise
  dengan (a) path absolut external-files-dir, (b) relatif sesudah
  `chdir` ke external-files-dir, (c) relatif backslash; BankLoader
  dengan `ms_dirName` di-seed ke direktori fixture absolut +
  trailing `\` dan varian `/`. Adapter draft membuat pohon fixture
  `AUDIO/CONFIG/…` sekaligus file bernama literal backslash di cwd
  fixture, jadi salah satu varian pasti ketemu; hasil probe
  menentukan kelas final 4 fungsi BankLoader + 3 TrackLoader +
  5 DataStream (saya kelas bisa dengan asumsi probe menemukan
  satu jalur; bila semua gagal, mereka turun parsial dan butuh
  salinan cache di root yang benar).
- **Cache asli** (`/sdcard/GTASA/files/audio/{STREAMS,SFX,CONFIG}`,
  ejaan dari tugas; kode hanya tahu path relatif `AUDIO\…`):
  hanya dibutuhkan sebagai (1) cadangan MP3 valid, (2) validasi
  format .osw zip + isi DAT nyata untuk `GetDataStream`/
  `MP3BankLoader::Initialise`/`LoadTask` (parsial), (3) satu
  lintasan smoke dengan CONFIG asli agar count record nyata
  (bank/slot/pack) ikut terbanding, bukan hanya sintetis kecil.
  Salin subset ke external-files-dir APK tes; jangan tulis cache.

## Thread: apa yang boleh dan tidak

Tiga thread di slice ini, sifatnya beda-beda (TERAMATI source):

- **CAESmoothFadeThread** — sebenarnya tidak ada thread:
  Start/Stop hanya flip `m_bActive`, `SmoothFadeProc` loop
  `Service(); OS_ThreadSleep(1000)` selama aktif, dan tidak ada
  yang me-launch-nya di kelas ini. Adapter: `SmoothFadeProc`
  dengan `m_bActive=false` return 0 langsung (bisa, tapi dangkal
  → saya kelas parsial karena loop aktifnya yang penting);
  `Service` diuji sinkron dengan request fabrikasi: timeRequested
  jauh di masa lalu + duration kecil = cabang selesai deterministik,
  timeRequested masa depan = skip; cabang tengah fade memakai jam
  dinding `GetCurrentTimeInMilliseconds` sehingga currentVol hanya
  bisa dibandingkan longgar (toleransi float framework) atau
  sebagai invarian monoton. `WaitForExit` dengan m_Thread=nullptr
  no-op (bisa); handle asli tidak dibuat.
- **CAEStreamThread** — thread nyata via OS_ThreadLaunch di
  Initialise (bila channel non-null), MainLoop menunggu semaphore,
  Service+channel Service, sleep 5000 (satuan apa adanya) bila
  iterasi ≤4 ms. Adapter aman: Initialise(nullptr) (bisa cabang,
  tapi fungsi keseluruhan parsial), lalu varian channel fabrikasi
  status -6 + oalSource nullptr + TrackLoader tabel kosong
  (GetDataStream selalu nullptr → cabang invalid-track
  deterministik), Start → poll m_playingTrackID/m_bInvalidTrack
  dengan deadline (mis. 2 dtk) → StopTrack/Stop → WaitForExit.
  Jangan bandingkan timing; bandingkan state akhir. Pause/Resume
  = obtain/release pauseMutex: uji sebagai pasangan Pause→Resume
  per sisi (tidak ada observable selain tidak hang; parsial).
  Dtor menghapus mutex/semaphore: buat handle asli per sisi lewat
  OS_MutexCreate/OS_SemaphoreCreate yang di-resolve per lib, jangan
  pernah nullptr (perilaku OS_MutexDelete(nullptr) BELUM TERBUKTI).
- **BankLoadingThread** (di luar slice, 0x3377D8, tapi menentukan
  MP3BankLoader) — di-launch dari **ctor** MP3BankLoader, menunggu
  loaderSemaphore, mengambil loaderTasks[0], memanggil
  LoadTask::Load. Konsekuensi adapter: ctor/dtor hanya sekali per
  sisi per fork (global `killLoaderThread` tetap true sesudah dtor
  sisi itu; sisi lain globalnya sendiri jadi aman), jangan
  LoadRequest tugas yang akan dikonsumsi thread dengan ZIP palsu
  (crash di thread = crash case), dan `Service`/`LoadRequest`
  cabang antrian butuh akses global `loaderTasks/finishedTasks/
  loaderMutex` original yang BELUM TERBUKTI ada di dynsym (nama
  plain di TU rev; di original kemungkinan lokal). Karena itu
  ctor/dtor/Service/LoadRequest/LoadSoundBank/LoadSound parsial:
  cabang guard/sudah-loaded/antrian-kosong deterministik, cabang
  muat-sungguhan butuh .osw valid + global + sinkronisasi thread.
  Dtor menunggu `while (bankIsLoading) sleep 1000` — pastikan
  tidak ada tugas berjalan saat dtor dipanggil.

Aturan umum thread untuk integrator: satu case per fungsi thread
(fork mengisolasi), deadline keras di bawah timeout case harness,
tidak ada sleep tetap sebagai sinkronisasi (poll state), dan
jangan tinggalkan thread hidup saat case selesai (fork child
_exit memang membunuh, tapi thread yang menulis ke pipe/file
fixture bersama bisa mengotori case berikut — fixture per case).

## Catatan per kelas (alasan klasifikasi)

### CAERadioTrackManager (38: 15 bisa, 23 parsial)
Bisa: 4× Add*History (static history + counter member; station
0..13, index negatif/duplikat), RetuneRadio (CTimer pause/time
di-seed), GetRadioStationNameKey, GetCurrentRadioStationID,
PlayRadioAnnouncement (kosong), ResetStatistics (static statistik),
Initialise(int), dan jalur pilih-track murni srand+tabel:
ChooseMusicTrackIndex, ChooseIdentIndex (station≠6 menghindari
CStats; station 6 ikut sebagai varian parsial), ChooseAdvertIndex,
ChooseDJBanterIndexFromList, QueueUpTracksForStation.
Parsial: semua yang menyentuh global perangkat/game —
AEAudioHardware (SetBassSetting, SetBassEnhanceOnOff cabang
status 2, StartTrackPlayback, CheckForTrackConcatenation,
UpdateRadioVolumes, CheckForPause), AudioEngine/CStats/CClock/
FrontEndMenuManager/TheCamera/MobileSettings (ChooseTalkRadioShow,
ChooseDJBanterIndex, ChooseTracksForStation, TrackRadioStation,
StartRadio×2, StopRadio, CheckForStationRetune{,DuringPause},
CheckForMissionStatsChanges, Service, Reset), TheText
(GetRadioStationName cabang station>0; station≤0 bisa),
s_pVehicleAudioSettingsForRadio (IsVehicleRadioActive),
FindPlayerVehicle+CFont+HUD (DisplayRadioStationName — hanya
cabang paused/widescreen/tanpa-kendaraan yang terisolasi), dan
work-buffer CGenericGameStorage (Save/Load — roundtrip byte bisa
bila global buffer/pos bisa di-seed; BELUM TERBUKTI dynsym-nya).
Untuk parsial radio, strategi seed global yang sama seperti bisa
tetap dipakai; yang membatasi adalah jumlah global yang harus
konsisten sekaligus (mis. Service membaca status+timer+hardware+
stats dalam satu panggilan) sehingga cakupan cabang realistis
hanya status idle/retune sederhana.

### CAEStreamingChannel (19: 6 bisa, 13 parsial)
Bisa: GetLength/GetActiveTrackID/GetPlayingTrackID (decoder palsu
atau nullptr, semua status -7..0), Initialise (new OALSource tanpa
panggilan al; banding field + isi source ternormalisasi),
FillBuffer (decoder palsu berskrip: flag 0, loop, next beda rate,
next sama rate + trim sync; cabang tanpa-next yang alGetSourcei
dikeluarkan dari case bisa), SetNextStream (dtor palsu menghitung).
Parsial: dtor×3 (FadeOrStop→global AESmoothFadeThread + alSourceStop
+ Release trashCan), UpdatePlayTime/GetPlayTime cabang playing
(alGetSourcei sample offset), Stop×2/Pause/SetReady cabang -5/
SetFrequencyScalingFactor cabang 0 dan -7 (global fade + al),
PrepareStream/Play/Service (OALBuffer alGenBuffers, QueueBuffer,
state OpenAL, writeBuf global per lib).

### CAEMP3BankLoader (18: 8 bisa, 10 parsial) + LoadTask (2 parsial)
Bisa: semua query atas bankSlots fabrikasi — GetSoundBuffer,
IsSoundBankLoaded, IsSoundLoaded, GetSoundHeadroom, GetLoopOffset,
GetSoundBankLoadingStatus, GetSoundLoadingStatus,
UpdateVirtualChannels (300 kanal, settings fabrikasi; perhatikan
quirk length ditulis sebelum cek loop/initialised). Slot
single-sound vs whole-bank, index di batas, m_bInitialised=0.
Parsial: ctor/dtor×4 (thread+global, sekali per sisi), Initialise
(CONFIG+SFX .osw+SOUNDINF; sintetis parsial, cache menaikkan),
Service/LoadRequest (global antrian+mutex), LoadSoundBank/
LoadSound (cabang muat → thread). LoadTask::Load/TryLoadSound
parsial: butuh ZIP .osw valid (Find/ReadExisting), global
bankInfo/soundInfoFile, DecodeEntireFile/WAV, OALBuffer; dengan
.osw sintetis berisi WAV/MP3 kecil + SOUNDINF sintetis seluruh
jalur selain alGenBuffers deterministik.

### CAEStreamThread (13: 2 bisa, 11 parsial)
Bisa: WaitForExit (handle null), GetTrackPlayTime (invalid/null +
status kanal fabrikasi). Sisanya parsial karena mutex/semaphore/
thread nyata dan Service/PlayTrack yang menggerakkan kanal +
TrackLoader (cabang invalid-track deterministik dengan tabel
kosong; cabang PrepareStream kena OpenAL).

### Decoder: MP3 (11 bisa), Wave (6 bisa), StreamingDecoder (1 bisa, 1 tidak)
Semua bisa dengan file sintetis + DataStream absolut. MP3:
ctor×2/dtor×3 (mh/dataBuffer/header), Initialise (valid, sampah,
44.1kHz/32kbps ditolak — butuh frame header bitrate itu),
Feed/FillBuffer (banding PCM bitwise + flag EOF + streamedTime),
SetCursor (posisi stream + FillBuffer sesudahnya),
DecodeEntireFile (lihat canary di atas), GetStreamID.
Wave: dtor D0, FillBuffer, Initialise, GetStreamPlayTimeMs,
SetCursor, GetStreamID. StreamingDecoder: GetHeader bisa, D0
tidak-bisa (trap).

### CAEMP3TrackLoader (4: 3 bisa, 1 parsial), CAEDataStream (5 bisa), CAEBankLoader (4 bisa)
Tabel DAT sintetis + probe root path. GetDataStream parsial
(.osw zip + header beat-compaction + efek samping
CFileMgr::SetDir global; banding stream field + header hasil
kompaksi beat, filename string). DataStream: Initialise (sudah
initialised, file hilang, m_size 0), FillBuffer (clamp, encrypted
key nol + key asli, m_cur melewati m_size wrap), Seek (whence
0/1/2/lain, offset negatif), GetCurrentPosition (posisi sebelum
m_start wrap), Close (dobel-close quirk — handle sama ditutup dua
kali; banding return/flag saja, jangan andalkan perilaku OS).
BankLoader: tiga Load* (ukuran bukan kelipatan record, count
header lebih kecil dari file — hati-hati quirk baca melewati
alokasi: pakai count yang aman, jangan picu heap overflow di
kedua sisi demi A/B), Initialise short-circuit.

### CAESmoothFadeThread (6: 2 bisa, 4 parsial)
Bisa: Initialise, WaitForExit(null). Parsial: RequestFade
(cabang disabled/not-initialised/tidak-playing bisa; cabang aktif
butuh sumber palsu curState=AL_PLAYING + global
g_numSoundChannelsUsed), SetBufferVolume (alSourcef sumber palsu),
SmoothFadeProc (loop aktif = timing), Service (jam dinding).

## Urutan integrasi yang disarankan

1. Probe global dynsym + probe root path/backslash (satu case
   diagnostik, bukan untuk verified).
2. Case bisa murni tanpa file: radio history/choose, MP3BankLoader
   query, StreamingChannel decoder-palsu, SmoothFade/StreamThread
   kecil. (Draft .cpp mencakup ini + decoder/file.)
3. Case file sintetis: DataStream/Wave/MP3/BankLoader/TrackLoader.
4. Parsial OpenAL palsu, lalu thread, lalu radio global-banyak,
   terakhir LoadTask/GetDataStream dengan .osw (sintetis bila
   format terbukti zip standar, kalau tidak salinan cache).

## Tabel fungsi

Kelas: **bisa** = bisa-A/B-langsung, **parsial**, **tidak** =
tidak-bisa. Alamat+mangled dari ledger; hanya simbol yang benar
dipanggil adapter yang boleh masuk daftar DT_TEST integrator.


### CAERadioTrackManager (38)


bisa 15 · parsial 23 · tidak 0
| Addr | Fungsi | Kelas |
|---|---|---|
| 0x47B340 | `CAERadioTrackManager::Service(int)` | parsial |
| 0x47B990 | `CAERadioTrackManager::CheckForStationRetuneDuringPause()` | parsial |
| 0x47BBB0 | `CAERadioTrackManager::CheckForMissionStatsChanges()` | parsial |
| 0x47C960 | `CAERadioTrackManager::CheckForStationRetune()` | parsial |
| 0x47CC40 | `CAERadioTrackManager::IsVehicleRadioActive()` | parsial |
| 0x47CC80 | `CAERadioTrackManager::StartTrackPlayback()` | parsial |
| 0x47CCC4 | `CAERadioTrackManager::QueueUpTracksForStation(signed char, signed char*, signed char, tRadioSettings*)` | bisa |
| 0x47D054 | `CAERadioTrackManager::AddMusicTrackIndexToHistory(signed char, signed char)` | bisa |
| 0x47D0B8 | `CAERadioTrackManager::AddIdentIndexToHistory(signed char, int)` | bisa |
| 0x47D0EC | `CAERadioTrackManager::AddAdvertIndexToHistory(signed char, int)` | bisa |
| 0x47D144 | `CAERadioTrackManager::AddDJBanterIndexToHistory(signed char, int)` | bisa |
| 0x47D1A0 | `CAERadioTrackManager::CheckForPause()` | parsial |
| 0x47D280 | `CAERadioTrackManager::UpdateRadioVolumes()` | parsial |
| 0x47D524 | `CAERadioTrackManager::CheckForTrackConcatenation()` | parsial |
| 0x47D808 | `CAERadioTrackManager::Reset()` | parsial |
| 0x47DB50 | `CAERadioTrackManager::ResetStatistics()` | bisa |
| 0x47DC90 | `CAERadioTrackManager::StartRadio(signed char, signed char, float, unsigned char)` | parsial |
| 0x47DEFC | `CAERadioTrackManager::TrackRadioStation(signed char, unsigned char)` | parsial |
| 0x47E638 | `CAERadioTrackManager::ChooseTracksForStation(signed char)` | parsial |
| 0x47EA28 | `CAERadioTrackManager::StartRadio(tVehicleAudioSettings*)` | parsial |
| 0x47EB78 | `CAERadioTrackManager::StopRadio(tVehicleAudioSettings*, unsigned char)` | parsial |
| 0x47F0C0 | `CAERadioTrackManager::RetuneRadio(signed char)` | bisa |
| 0x47F120 | `CAERadioTrackManager::SetBassEnhanceOnOff(unsigned char)` | parsial |
| 0x47F164 | `CAERadioTrackManager::SetBassSetting(signed char, float)` | parsial |
| 0x47F1A4 | `CAERadioTrackManager::GetRadioStationName(signed char)` | parsial |
| 0x47F234 | `CAERadioTrackManager::GetRadioStationNameKey(signed char, char*)` | bisa |
| 0x47F29C | `CAERadioTrackManager::DisplayRadioStationName()` | parsial |
| 0x47F5A0 | `CAERadioTrackManager::GetCurrentRadioStationID()` | bisa |
| 0x47F5B4 | `CAERadioTrackManager::PlayRadioAnnouncement(unsigned int)` | bisa |
| 0x47F5B8 | `CAERadioTrackManager::ChooseMusicTrackIndex(signed char)` | bisa |
| 0x47F74C | `CAERadioTrackManager::ChooseIdentIndex(signed char)` | bisa |
| 0x47F954 | `CAERadioTrackManager::ChooseAdvertIndex(signed char)` | bisa |
| 0x47FCBC | `CAERadioTrackManager::ChooseDJBanterIndex(signed char)` | parsial |
| 0x4800B4 | `CAERadioTrackManager::ChooseTalkRadioShow()` | parsial |
| 0x4806D8 | `CAERadioTrackManager::ChooseDJBanterIndexFromList(signed char, int (*) [2])` | bisa |
| 0x558BCC | `CAERadioTrackManager::Initialise(int)` | bisa |
| 0x581904 | `CAERadioTrackManager::Save()` | parsial |
| 0x581DB4 | `CAERadioTrackManager::Load()` | parsial |

### CAEStreamingChannel (19)


bisa 6 · parsial 13 · tidak 0
| Addr | Fungsi | Kelas |
|---|---|---|
| 0x485838 | `CAEStreamingChannel::~CAEStreamingChannel()` | parsial |
| 0x485838 | `CAEStreamingChannel::~CAEStreamingChannel()` | parsial |
| 0x485934 | `CAEStreamingChannel::~CAEStreamingChannel()` | parsial |
| 0x485958 | `CAEStreamingChannel::GetLength()` | bisa |
| 0x48597C | `CAEStreamingChannel::UpdatePlayTime()` | parsial |
| 0x485A1C | `CAEStreamingChannel::GetPlayTime()` | parsial |
| 0x485AAC | `CAEStreamingChannel::GetActiveTrackID()` | bisa |
| 0x485AD0 | `CAEStreamingChannel::GetPlayingTrackID()` | bisa |
| 0x485B18 | `CAEStreamingChannel::Stop(bool)` | parsial |
| 0x485BBC | `CAEStreamingChannel::Initialise()` | bisa |
| 0x485C10 | `CAEStreamingChannel::PrepareStream(CAEStreamingDecoder*, signed char, bool)` | parsial |
| 0x485E58 | `CAEStreamingChannel::FillBuffer(void*, unsigned long)` | bisa |
| 0x486104 | `CAEStreamingChannel::Play(short, signed char, float)` | parsial |
| 0x4861F8 | `CAEStreamingChannel::SetNextStream(CAEStreamingDecoder*)` | bisa |
| 0x486240 | `CAEStreamingChannel::Service()` | parsial |
| 0x4866B4 | `CAEStreamingChannel::SetReady()` | parsial |
| 0x486798 | `CAEStreamingChannel::SetFrequencyScalingFactor(float)` | parsial |
| 0x4868B8 | `CAEStreamingChannel::Pause()` | parsial |
| 0x486958 | `CAEStreamingChannel::Stop()` | parsial |

### CAEMP3BankLoader (18)


bisa 8 · parsial 10 · tidak 0
| Addr | Fungsi | Kelas |
|---|---|---|
| 0x3379A4 | `CAEMP3BankLoader::CAEMP3BankLoader()` | parsial |
| 0x3379A4 | `CAEMP3BankLoader::CAEMP3BankLoader()` | parsial |
| 0x337A40 | `CAEMP3BankLoader::~CAEMP3BankLoader()` | parsial |
| 0x337A40 | `CAEMP3BankLoader::~CAEMP3BankLoader()` | parsial |
| 0x337BAC | `CAEMP3BankLoader::~CAEMP3BankLoader()` | parsial |
| 0x337BD0 | `CAEMP3BankLoader::Initialise()` | parsial |
| 0x337F74 | `CAEMP3BankLoader::Service()` | parsial |
| 0x338270 | `CAEMP3BankLoader::GetSoundBuffer(unsigned short, short, unsigned short*)` | bisa |
| 0x3382CC | `CAEMP3BankLoader::LoadRequest(ZIPFile*, int, int, int)` | parsial |
| 0x3383A8 | `CAEMP3BankLoader::LoadSoundBank(unsigned short, short)` | parsial |
| 0x338454 | `CAEMP3BankLoader::IsSoundBankLoaded(unsigned short, short)` | bisa |
| 0x33849C | `CAEMP3BankLoader::LoadSound(unsigned short, unsigned short, short)` | parsial |
| 0x33857C | `CAEMP3BankLoader::IsSoundLoaded(unsigned short, unsigned short, short)` | bisa |
| 0x3385E4 | `CAEMP3BankLoader::GetSoundHeadroom(unsigned short, short)` | bisa |
| 0x338638 | `CAEMP3BankLoader::GetSoundBankLoadingStatus(unsigned short, short)` | bisa |
| 0x338680 | `CAEMP3BankLoader::GetLoopOffset(unsigned short, short)` | bisa |
| 0x3386D8 | `CAEMP3BankLoader::GetSoundLoadingStatus(unsigned short, unsigned short, short)` | bisa |
| 0x338740 | `CAEMP3BankLoader::UpdateVirtualChannels(tVirtualChannelSettings*, short*, short*)` | bisa |

### CAEStreamThread (13)


bisa 2 · parsial 11 · tidak 0
| Addr | Fungsi | Kelas |
|---|---|---|
| 0x486A58 | `CAEStreamThread::~CAEStreamThread()` | parsial |
| 0x486A58 | `CAEStreamThread::~CAEStreamThread()` | parsial |
| 0x486A98 | `CAEStreamThread::Initialise(CAEStreamingChannel*)` | parsial |
| 0x486B9C | `CAEStreamThread::MainLoop(void*)` | parsial |
| 0x486C38 | `CAEStreamThread::Start()` | parsial |
| 0x486C4C | `CAEStreamThread::Stop()` | parsial |
| 0x486C9C | `CAEStreamThread::Pause()` | parsial |
| 0x486CA4 | `CAEStreamThread::Resume()` | parsial |
| 0x486CAC | `CAEStreamThread::WaitForExit()` | bisa |
| 0x486CBC | `CAEStreamThread::Check()` | parsial |
| 0x486CFC | `CAEStreamThread::Service()` | parsial |
| 0x486FE0 | `CAEStreamThread::PlayTrack(unsigned int, int, unsigned int, char, bool, bool)` | parsial |
| 0x4870B0 | `CAEStreamThread::GetTrackPlayTime()` | bisa |

### CAEMP3Decoder (11)


bisa 11 · parsial 0 · tidak 0
| Addr | Fungsi | Kelas |
|---|---|---|
| 0x338F98 | `CAEMP3Decoder::CAEMP3Decoder(CAEDataStream*, bool)` | bisa |
| 0x338F98 | `CAEMP3Decoder::CAEMP3Decoder(CAEDataStream*, bool)` | bisa |
| 0x338FFC | `CAEMP3Decoder::~CAEMP3Decoder()` | bisa |
| 0x338FFC | `CAEMP3Decoder::~CAEMP3Decoder()` | bisa |
| 0x339068 | `CAEMP3Decoder::~CAEMP3Decoder()` | bisa |
| 0x3390DC | `CAEMP3Decoder::DecodeEntireFile(unsigned char*, unsigned int, unsigned int*, unsigned int*, unsigned int*, unsigned int*)` | bisa |
| 0x33928C | `CAEMP3Decoder::FillBuffer(void*, unsigned long, int*)` | bisa |
| 0x339390 | `CAEMP3Decoder::Feed(unsigned int)` | bisa |
| 0x3393DC | `CAEMP3Decoder::Initialise()` | bisa |
| 0x339554 | `CAEMP3Decoder::SetCursor(unsigned long)` | bisa |
| 0x3395C4 | `CAEMP3Decoder::GetStreamID()` | bisa |

### CAEMP3TrackLoader (4)


bisa 3 · parsial 1 · tidak 0
| Addr | Fungsi | Kelas |
|---|---|---|
| 0x339650 | `CAEMP3TrackLoader::Initialise()` | bisa |
| 0x339710 | `CAEMP3TrackLoader::LoadStreamPackTable()` | bisa |
| 0x339874 | `CAEMP3TrackLoader::LoadTrackLookupTable()` | bisa |
| 0x33990C | `CAEMP3TrackLoader::GetDataStream(unsigned int)` | parsial |

### CAEStreamingDecoder (2)


bisa 1 · parsial 0 · tidak 1
| Addr | Fungsi | Kelas |
|---|---|---|
| 0x3395D0 | `CAEStreamingDecoder::GetHeader()` | bisa |
| 0x486A50 | `CAEStreamingDecoder::~CAEStreamingDecoder()` | tidak |

### CAEDataStream (5)


bisa 5 · parsial 0 · tidak 0
| Addr | Fungsi | Kelas |
|---|---|---|
| 0x470128 | `CAEDataStream::Close()` | bisa |
| 0x47014C | `CAEDataStream::FillBuffer(void*, unsigned long)` | bisa |
| 0x4701C4 | `CAEDataStream::GetCurrentPosition()` | bisa |
| 0x4701F0 | `CAEDataStream::Seek(long, int)` | bisa |
| 0x470264 | `CAEDataStream::Initialise()` | bisa |

### LoadTask (2)


bisa 0 · parsial 2 · tidak 0
| Addr | Fungsi | Kelas |
|---|---|---|
| 0x3388E0 | `LoadTask::Load()` | parsial |
| 0x338A7C | `LoadTask::TryLoadSound(int, SoundData&)` | parsial |

### CAEBankLoader (4)


bisa 4 · parsial 0 · tidak 0
| Addr | Fungsi | Kelas |
|---|---|---|
| 0x3372DC | `CAEBankLoader::Initialise()` | bisa |
| 0x337334 | `CAEBankLoader::LoadBankSlotFile()` | bisa |
| 0x337440 | `CAEBankLoader::LoadBankLookupFile()` | bisa |
| 0x337528 | `CAEBankLoader::LoadSFXPakLookupFile()` | bisa |

### CAEWaveDecoder (6)


bisa 6 · parsial 0 · tidak 0
| Addr | Fungsi | Kelas |
|---|---|---|
| 0x497378 | `CAEWaveDecoder::~CAEWaveDecoder()` | bisa |
| 0x49739C | `CAEWaveDecoder::FillBuffer(void*, unsigned long, int*)` | bisa |
| 0x4973A4 | `CAEWaveDecoder::Initialise()` | bisa |
| 0x497474 | `CAEWaveDecoder::GetStreamPlayTimeMs()` | bisa |
| 0x4974D0 | `CAEWaveDecoder::SetCursor(unsigned long)` | bisa |
| 0x497528 | `CAEWaveDecoder::GetStreamID()` | bisa |

### CAESmoothFadeThread (6)


bisa 2 · parsial 4 · tidak 0
| Addr | Fungsi | Kelas |
|---|---|---|
| 0x482CB0 | `CAESmoothFadeThread::Initialise()` | bisa |
| 0x482CF8 | `CAESmoothFadeThread::WaitForExit()` | bisa |
| 0x482D08 | `CAESmoothFadeThread::RequestFade(OALSource*, float, short, bool)` | parsial |
| 0x482F6C | `CAESmoothFadeThread::SetBufferVolume(OALSource*, float)` | parsial |
| 0x482FEC | `CAESmoothFadeThread::SmoothFadeProc(void*)` | parsial |
| 0x48302C | `CAESmoothFadeThread::Service()` | parsial |
