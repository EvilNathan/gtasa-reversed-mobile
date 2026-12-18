# Proposal adapter A/B — OpenAL Source + Buffer (Worker 4/10, LIBRARY/CRT-1)

Status: **DRAFT proposal, belum diintegrasikan, belum dijalankan di perangkat.**
Draft kode pendamping: `openal-source-buffer.cpp` di folder yang sama
(skeleton adapter + harness; bukan file `native/tests/`, tidak terdaftar di
`cases.inc`).

## 1. Cakupan slice (TERAMATI dari ledger)

- OpenAL total 424 fungsi, 151 verified, 273 belum (`docs/PROGRESS.md`).
- Slice ini: `source/library/openal/L33AlSource.*` = 47 fungsi, **47/47 belum
  verified**; bagian buffer `L34AlBufferFilter.*` (alamat < `alGenFilters`
  0x306C08) = 28 fungsi, 5 verified (`ChannelsFromUserFmt`, `ChannelsFromFmt`,
  `BytesFromFmt`, `BytesFromUserFmt`, `alIsBufferFormatSupportedSOFT`),
  **23 belum verified**. Bagian filter L34 (12 belum) di luar slice ini.
- Total target slice: **70 fungsi**. Daftar persis di Lampiran A.

Pola adapter yang sudah ada dan dipakai ulang di sini:

- `test_lib_media.cpp`: helper murni OpenAL (fmt math, IMA, bs2b) +
  `openal_enum_nocontext` (`alGetError` tanpa konteks = `0xA004` dua sisi).
- `test_lib2.cpp`: `openal_state_*_nocontext` (state/listener tanpa konteks;
  komentarnya eksplisit: yang terverifikasi hanya jalur no-context) dan
  `openal_effect_handlers` (fake `ALCcontext` 0xb8, `LastError@0x60`,
  fake `ALCdevice` 0x16220 dengan `Funcs->Lock/Unlock` no-op di +0x58/+0x60,
  reset error tiap op, `expectMem` struct utuh + resync).
- `test_audio_util.cpp`: audio util murni tanpa OpenAL — tidak relevan selain
  gaya sentinel/edge-case.
- Framework: fork-per-case, timeout 25 dtk/case (`loader.cpp`), simbol di
  daftar `DT_TEST` = klaim verified bila case lulus; simbol lulus bila ada
  satu varian case yang lulus (RESULTS wave 13). Konsekuensi desain:
  **jangan buat case no-context saja yang mendaftar simbol slice ini** —
  itu akan menaikkan status dengan bukti lemah. Setiap case di draft
  menggabungkan Tier A+B/C (di bawah) untuk simbol yang didaftarkannya,
  dan case dipecah per kelompok fungsi agar satu jalur rusak hanya
  memblokir sedikit simbol.

## 2. Temuan penentu desain (TERAMATI dari source + artefak build)

1. **Rev tidak bisa membuka device/context lewat API publik saat ini.**
   `BackendList`, `PlaybackBackend`, `CaptureBackend`, `BackendLoopback`
   hanya dideklarasikan `extern` di `L32Alc.h`; tidak ada definisi di
   `source/`. Di `libdtrev.so` mereka jadi stub `.comm` nol
   (`device-test/build/stubs.S`), sehingga rev `alcOpenDevice` dan rev
   `alcLoopbackOpenDeviceSOFT` selalu gagal `ALC_INVALID_DEVICE`.
   Jadi "null backend / loopback dua sisi" **tidak tersedia** tanpa
   perbaikan source di slice L32/L37 (registrasi backend).
2. **Original punya backend loopback + null + opensl** (string di
   `libGTASA.so`: `loopback`, `null`, `opensl`, `ALSOFT_DRIVERS`).
   Loopback adalah jalur original yang benar: tanpa hardware audio,
   playback hanya maju saat `alcRenderSamplesSOFT` dipanggil
   (INFERENSI dari semantik loopback OpenAL Soft; BELUM TERBUKTI di
   perangkat ini — draft memuat probe-nya, lihat §5).
   Null backend original (`ALSOFT_DRIVERS=null`, harus di-setenv sebelum
   `alc_initconfig` pthread_once pertama) menjalankan thread mixer
   real-time → timing tidak deterministik; OpenSL = audio nyata.
   Keduanya dihindari.
3. **`DeleteThunkEntry` (dipakai L34) tidak ada di original** (original
   meng-inline `FreeThunkEntry`). Di `libdtrev.so` simbol itu stub
   `.comm` 64 byte (objek, bukan fungsi) → rev `alDeleteBuffers` jalur
   sukses, rollback `alGenBuffers`, dan `ReleaseALBuffers` **melompat ke
   BSS = crash deterministik**. Prasyarat P0: ganti panggilan L34 menjadi
   `FreeThunkEntry` (sudah ada, L38). Sampai itu beres, 2 simbol
   (`alDeleteBuffers` sukses, `ReleaseALBuffers`) tidak-bisa, dan case
   yang memuatnya harus dipisah agar crash-nya tidak memblokir simbol lain.
4. **Linkage helper belum bersih.** L35 mendefinisikan
   `Lookup/Insert/RemoveUIntMapKey`, `al_print`, `LogLevel` di namespace
   `gtasa::lib::openal` (mangled), sedangkan L33/L34 memanggil nama bare
   extern "C". Nama bare itu tidak terdefinisi di rev, tetapi diekspor
   dynsym original → **kode rev saat ini memanggil helper UIntMap
   original** (layout sama, jadi berfungsi, tetapi bukan bukti murni rev;
   helper itu sendiri sudah verified lewat alias `rev_<mangled>`).
   Sama untuk `LogLevel`/`DefaultResampler`/`al_print` (rev membaca
   global original). `ThunkLock/ThunkArray/ThunkArraySize` bare = stub
   `.comm` terpisah dari milik L35/L38: `FreeThunkEntry` inline L33
   menjadi no-op aman (size 0), slot thunk rev tidak pernah dibebaskan →
   id rev monoton naik, jangan bandingkan nilai id mentah.
   Rekomendasi P1 (di luar adapter): jadikan helper L35 extern "C" /
   satukan definisi thunk+global, agar panggilan internal rev mengikat
   ke rev. Adapter tetap jalan sebelum/sesudah perbaikan itu.
5. **Init rev manual wajib.** `.init_array` rev dineuter loader;
   original `alc_init` sudah jalan saat dlopen. Adapter harus memanggil
   rev `alc_init()` sekali (membuat pthread key `LocalContext`) **dan**
   rev `ThunkInit()` (L38; rev `alc_init` tidak memanggilnya — tanpa itu
   `NewThunkEntry` rev menulis di luar alokasi: size 0, realloc 0).
   Precedent: `case_openal_state` di `test_lib2.cpp`.
6. **Return sisa register (TERAMATI, dicatat di header L33):**
   `SetSourceiv` jalur buffer/aux/offset dan `SetSourcei64v` jalur error
   di original mengembalikan sisa register; rev menormalkan ke 0/kode
   error. Di Tier B **jangan bandingkan return** pada jalur itu;
   bandingkan `LastError` + state. Wrapper publik void, Tier C tidak
   terpengaruh.
7. Layout kunci (TERAMATI/DWARF, sudah static_assert di header):
   `ALsource` 0x59E0 (state +0x80, queue +0x90, BuffersInQueue +0x98,
   BuffersPlayed +0x9C, id +0x59D0), `ALbuffer` 0x50 (Data +0, Frequency
   +8, Format +0xC, Samples +0x10, ref +0x30, lock +0x34, id +0x48),
   `ALCcontext` 0xB8 (SourceMap +0x10, EffectSlotMap +0x38, LastError
   +0x60, DeferUpdates +0x7C, ActiveSources +0x80, Device +0xA0),
   `ALCdevice` 0x16220 (Connected +4, Frequency +0x34, UpdateSize +0x38,
   NumAuxSends +0x64, BufferMap +0x68, FilterMap +0xB8, Funcs +0x161F8),
   `UIntMap` 0x28, `BackendFuncs` Lock +0x58 / Unlock +0x60 /
   GetClockTime(GetLatency) +0x68.

## 3. Strategi tiga tier

### Tier A — tanpa konteks (bisa sekarang, bukti lemah, jangan berdiri sendiri)

Kedua sisi tanpa konteks current: semua wrapper publik slice ini.
Yang dibandingkan: return `alIsSource/alIsBuffer` (=0, termasuk id 0),
output getter tidak tersentuh (sentinel), array Gen tidak tersentuh,
dan `alGetError()` = `0xA004` dua sisi sesudahnya (oracle error;
simbolnya sudah verified, dipakai sebagai alat ukur, tidak didaftarkan
ulang). Urutan penting: Tier A harus jalan **sebelum** konteks original
dibuat dan sebelum fake context rev dipasang, dalam child yang sama.
Catatan quirk: `alSourceQueueBuffers/UnqueueBuffers` dengan `nb==0`
return sebelum `GetContextRef` (TERAMATI) — tetap no-op di Tier A/C.

### Tier B — core internal dengan struct fabrikasi dua sisi (bisa, bukti kuat)

Fungsi internal yang menerima pointer struct langsung, tanpa device ALC
sama sekali, mengikuti pola fake-ctx `openal_effect_handlers`:

- L33: `SetSourcefv/iv/i64v`, `GetSourcedv/iv/i64v`, `SetSourceState`,
  `ApplyOffset`, `GetSourceOffsets` (9).
- L34: `LoadData`, `ConvertData` (2). (`ReleaseALBuffers`/
  `ReleaseALSources` juga bentuk ini, tapi lihat P0 untuk yang pertama.)

Fake world per sisi: device 0x16220 nol + Funcs{Lock,Unlock no-op,
GetClockTime konstan deterministik}, Frequency 44100, UpdateSize 1024,
NumAuxSends 4, Connected 1, Buffer/FilterMap kosong (limit 0x100);
context 0xB8 (LastError direset tiap op, Device menunjuk fake device,
Source/EffectSlotMap kosong limit 256/64, ActiveSources array
fabrikasi); source 0x59E0 di-seed default `InitSourceParams`; buffer
0x50 fabrikasi + queue list fabrikasi bila perlu.
Bandingkan: return (kecuali §2.6), `LastError`, nilai output, dan
memcmp struct dengan mask field pointer (queue +0x90, Send[].Slot
+0xB0.., Update +0x59C8, Data buffer) + jalan-jalan queue list
membandingkan id/refcount buffer. Karena kedua sisi fake identik,
jalur offset/latency (`AL_SEC/SAMPLE/BYTE_OFFSET`, latency 0x1031/
0x1032/0x1200/0x1201) bisa dibandingkan **persis**, termasuk lane
clock (stub konstan sama). Ini satu-satunya tier yang bisa menguji
latency/offset secara eksak.
Risiko lock: konvensi field RWLock antar-chunk L33/L34/L35 tidak sama
persis urutannya; dengan lock nol + single-thread + pemakaian
sekuensial tidak bersarang, semua kembali nol sesudah op (jadikan itu
check). Jangan fabrikasi lock dalam keadaan terkunci.

### Tier C — API publik: original loopback nyata vs rev fake-context terpasang (parsial-bisa)

Karena §2.1, konteks rev tidak dibuat lewat ALC, melainkan fabrikasi
Tier B yang **dipasang sebagai konteks current rev**: tulis pointer
fake context ke `*rev_GlobalContext` (dlsym lewat `c.revFn("GlobalContext")`;
rev `GetContextRef` jatuh ke GlobalContext di bawah ListLock bila thread
context kosong). Original: `alcLoopbackOpenDeviceSOFT(nullptr)` →
`alcCreateContext` dengan attr `ALC_FREQUENCY=44100`,
`ALC_FORMAT_CHANNELS_SOFT=0x1501` (stereo), `ALC_FORMAT_TYPE_SOFT=0x1402`
(short), `ALC_MAX_AUXILIARY_SENDS=4` → `alcMakeContextCurrent`.
Sesudah itu urutan panggilan publik yang sama dijalankan di kedua sisi
dan dibandingkan:

- **Oracle error**: sesudah tiap op, `alGetError()` kedua sisi harus
  sama, dan panggilan kedua = 0 (error terkonsumsi). Termasuk uji
  first-error-wins: dua op invalid tanpa clear → kode pertama bertahan
  (CAS LastError 0→err, TERAMATI).
- **Id relasional**: id original vs rev tidak dibandingkan mentah;
  adapter memelihara tabel pasangan id (source/buffer) dan menerjemahkan
  output yang berisi id (`AL_BUFFER` get, unqueue) sebelum dibandingkan.
  `alIsSource/alIsBuffer` boolean dibandingkan langsung.
- **Param round-trip**: set lalu get semua prop valid per wrapper,
  nilai edge (0, batas rentang, di luar rentang, NaN, ±Inf — perhatikan
  semantik NaN CHECKVAL L33: NaN lolos cek dua sisi, gagal cek satu
  sisi), prop invalid → `0xA002`, id invalid → `0xA001` (didahulukan
  dari cek prop), pointer NULL → `0xA003`, output getter tak tersentuh
  saat error.
- **Buffer PCM asli** (§4) + metadata `alGetBufferi/f` + readback
  `alGetBufferSamplesSOFT`.
- **Queue/state** (§5) sebatas transisi seketika.

Batas Tier C (parsial): rev tidak punya mixer, jadi sesudah Play,
posisi/`BuffersPlayed`/state akhir original hanya berubah bila adapter
memanggil `alcRenderSamplesSOFT` — dan rev tidak akan ikut berubah.
Karena itu di Tier C: jangan render (atau render hanya untuk probe
§5 lalu buang hasilnya dari perbandingan), bandingkan state/offset
hanya pada titik deterministik (sebelum Play, sesudah Pause/Stop/
Rewind, offset 0). Kemajuan playback, `BUFFERS_PROCESSED` sesudah
render, dan PCM hasil render adalah wilayah mixer (L37/L38), di luar
slice ini. Simulasi manual field rev (poke BuffersPlayed/position)
untuk menguji Unqueue parsial dilakukan di Tier B, bukan Tier C.
Cleanup rev: jangan hapus buffer rev (P0 crash) dan jangan
`alcDestroyContext` fake; bocorkan per child (fork-per-case, proses
keluar). Original ditutup rapi (`alcMakeContextCurrent(nullptr)`,
destroy, close) agar tidak ada thread/device menggantung antar-case
dalam child yang sama — sebenarnya tidak perlu antar-case (fork),
tetapi perlu bila satu case membuat konteks kedua.

Alternatif Tier C' (masa depan, sesudah P1 backend): rev loopback
nyata vs original loopback, render sampel yang sama di kedua sisi →
state/offset/processed bisa dibandingkan sesudah render juga. Itu
menaikkan Play/Queue dari parsial menjadi bisa penuh. Adapter draft
sengaja memisahkan setup konteks (`OpenOrigLoopback` /
`InstallRevFakeContext`) agar Tier C' tinggal mengganti satu fungsi.

## 4. Matriks PCM `alBufferData` dan kawan-kawan

Format eksternal utama (TERAMATI tabel L34): mono8 `0x1100`
(unsigned byte → internal signed byte `0x1400`, konversi xor 0x80),
mono16 `0x1101`, stereo8 `0x1102`, stereo16 `0x1103`, float32
mono/stereo `0x10010/0x10011`; tambahan: double `0x10012/0x10013`,
mu-law `0x10014/0x10015`, A-law `0x10016/0x10017`, IMA4
`0x1300/0x1301` (blok 36 byte/kanal = 65 sampel).
Data deterministik pola tetap + ekstrem: byte {0,1,127,128,255},
short {-32768,-1,0,1,32767}, float {-1,-0.5,0,0.5,1,>1 clamp},
stereo L≠R agar tertukarnya kanal ketahuan. Ukuran: 0, 1 frame,
frame ganjil, 65/130 sampel, 1024 frame; freq 8000/22050/44100/48000.
Kasus error: format tak dikenal `0xA002`; `size%frame!=0`, `size<0`,
`freq<0` → `0xA003`; buffer tak dikenal `0xA001` (cek nama sebelum
nilai); `data=nullptr` size>0 (hanya metadata dibandingkan, isi
tidak terdefinisi); freq=0 (metadata saja; `AL_SEC_LENGTH_SOFT`
pembagian nol jangan dibandingkan nilainya).
Verifikasi isi bukan lewat pointer internal, melainkan readback publik:
`alGetBufferSamplesSOFT` sebagai short/ubyte/float + `alGetBufferi`
FREQUENCY `0x2001`/BITS `0x2002`/CHANNELS `0x2003`/SIZE `0x2004`/
format internal `0x2008`/OriginalSize `0x2009`/Samples `0x200A`,
`alGetBufferf` SEC_LENGTH `0x200B`, loop points `alBufferiv/
alGetBufferiv` `0x2015` (valid, start>end, end>Samples, refcount≠0 →
`0xA004`). Setter param buffer lain semua `0xA002` (TERAMATI), getter
3f/3i selalu `0xA002` dengan cek NULL lebih dulu (`0xA003`).
`alBufferSubDataSOFT`: offset/length sejajar frame, format harus sama
persis dengan Original* (`0xA002` bila beda), keluar rentang `0xA003`.
`alBufferSamplesSOFT/SubSamples/GetSamples`: samplerate 0 / samples<0
`0xA003`; kanal di luar 0x1500..0x1506 atau tipe ≥0x140A `0xA002`;
kanal ≠ ChanConfig buffer `0xA002`; offset+samples > Samples `0xA003`.
`LoadData` Tier B: return code langsung, metadata + byte Data,
refcount≠0 → `0xA004` tanpa perubahan, total overflow → `0xA005`
(samples raksasa, tanpa alokasi nyata), format/kanal tak cocok `0xA002`.
`ConvertData` Tier B: semua pasangan tipe 0x1400..0x140C dst×src,
kanal 1/2, samples 0/-1 no-op, IMA4 encode/decode blok penuh dan
parsial. Hati-hati float NaN/Inf → int: original fcvtzs jenuh,
cast C++ rev berpotensi UB — tandai sebagai kasus terpisah, jangan
gabung ke sweep utama sampai perilakunya teramati.

## 5. Queue / state / offset

- Queue: source UNDetermined → STREAMING, `BUFFERS_QUEUED` naik;
  queue buffer 0 (null) sah; mismatch frequency/OriginalChannels/
  OriginalType terhadap buffer pertama → `0xA004` dan queue utuh
  (list baru dibuang, refcount kembali); queue ke source STATIC
  (sesudah `AL_BUFFER` set) → `0xA004`; nb<0 `0xA003`, source invalid
  `0xA001`, buffer invalid `0xA001`; nb=0 no-op total.
- `AL_BUFFER` set: 0 → UNDETERMINED + queue kosong; buffer valid →
  STATIC; saat PLAYING/PAUSED → `0xA004`; buffer tak dikenal `0xA003`
  (bukan A001, TERAMATI). Get `AL_BUFFER` diterjemahkan id-nya.
- Unqueue: sebelum ada yang processed → `0xA003`; looping →
  `0xA003`; bukan STREAMING → `0xA003`; sesudah Stop
  (BuffersPlayed=BuffersInQueue) unqueue sukses, id diterjemahkan,
  QUEUED/PROCESSED turun; unqueue sebagian di Tier B fabrikasi
  BuffersPlayed.
- Play/Pause/Stop/Rewind (+v): transisi INITIAL→PLAYING (ada data),
  Play tanpa data / device Connected=0 (Tier B) → STOPPED +
  BuffersPlayed=InQueue; Play dari PAUSED mempertahankan posisi
  (Tier B fabrikasi position); Pause hanya dari PLAYING; Stop/Rewind
  dari semua state; `DeferUpdates` → `new_state` saja (Tier B);
  daftar *v dengan satu id invalid → `0xA001` dan tidak ada yang
  berubah (validasi dua fase); n<0 `0xA003`, n=0 no-op.
  Kapasitas ActiveSources Playv (realloc dobel, Max=0 → OOM quirk)
  hanya Tier B fabrikasi Max kecil — di Tier C original max 256 tidak
  bisa dikecilkan; jangan Gen 257 source hanya untuk ini di case utama
  (memori ~5,8 MB/sisi, boleh di case terpisah bila integrator mau
  menguji limit SourceMap 256 + rollback Gen).
- Offset: set SEC/SAMPLE/BYTE saat INITIAL (tersimpan, diterapkan
  saat Play), saat PLAYING/PAUSED tanpa defer → ApplyOffset langsung;
  offset di luar total → `0xA003` (ApplyOffset gagal) / state tak
  berubah; get offset Tier B persis, Tier C hanya 0/sesudah Stop.
  Quirk: `GetSourceiv(AL_BUFFER)` melangkah BuffersPlayed item tanpa
  cek NULL — fabrikasi Tier B harus menjaga panjang queue ≥ played+1;
  `ApplyOffset` dengan item null membaca SampleLen sisa register di
  original — hindari item null pada kasus offset Tier B.

Probe asumsi loopback (sekali, di case queue/state, hasilnya dicatat
bukan dibandingkan): sesudah Play di original, query
`AL_SAMPLE_OFFSET` dua kali tanpa render (harus sama), render 4410
sampel, query lagi (harus maju / state berubah untuk buffer pendek).
Bila probe menunjukkan posisi maju tanpa render (ada thread), Tier C
state/offset harus dipersempit ke transisi seketika saja dan dicatat
di RESULTS. BELUM TERBUKTI sampai dijalankan.

## 6. Klasifikasi 70 fungsi

Bisa = A/B/C di atas cukup untuk bukti perilaku nyata.
Parsial = sebagian jalur teruji, sisanya terhalang mixer/backend/P0.
Tidak-bisa = terhalang crash/linkage sampai prasyarat beres.

| Kelompok | n | Kelas | Jalur |
|---|---:|---|---|
| Gen/Is source+buffer (`alGenSources`, `alIsSource`, `alGenBuffers`, `alIsBuffer`) | 4 | Bisa | A+C, id relasional, n<0/0/banyak |
| `alDeleteSources` | 1 | Bisa | A+C, validasi dua fase, id invalid, hapus aktif |
| `alDeleteBuffers`, `ReleaseALBuffers` | 2 | **Tidak-bisa** (P0) | validasi error bisa (A+C/B), sukses crash stub `DeleteThunkEntry`; pisah case sendiri |
| `ReleaseALSources` | 1 | Bisa | B fabrikasi map; jangan panggil dua kali (original tanpa cek NULL) |
| Wrapper set source (f/3f/fv/d/3d/dv/i/3i/iv/i64/3i64/i64v) | 12 | Bisa* | A+C round-trip+error; *`AL_DIRECT_FILTER`/`AL_AUXILIARY_SEND_FILTER` valid butuh filter/slot: original nyata vs rev fabrikasi entri Filter/EffectSlotMap (parsial untuk dua prop itu, bogus-id error bisa penuh) |
| Wrapper get source (12 varian) | 12 | Bisa* | A+C; *offset/latency persis hanya B, C hanya titik deterministik; lane clock latency tidak dibandingkan di C |
| Core set/get (`SetSourcefv/iv/i64v`, `GetSourcedv/iv/i64v`) | 6 | Bisa | B persis; return §2.6 tidak dibandingkan |
| Play/Pause/Stop/Rewind +v | 8 | Parsial | A+C transisi seketika + B `SetSourceState`; kemajuan/akhir playback butuh mixer rev (Tier C') |
| `SetSourceState`, `ApplyOffset`, `GetSourceOffsets` | 3 | Bisa | B fabrikasi penuh |
| Queue/Unqueue | 2 | Parsial | A+C mayoritas + B unqueue parsial; processed alami sesudah render butuh Tier C' |
| `alBufferData/SubDataSOFT/SamplesSOFT/SubSamplesSOFT/GetBufferSamplesSOFT` | 5 | Bisa | A+C matriks §4 + readback |
| `LoadData`, `ConvertData` | 2 | Bisa | B langsung |
| Param buffer set (f/3f/fv/i/3i/iv) + get (f/3f/fv/i/3i/iv) | 12 | Bisa | A+C, mayoritas `0xA002` + loop points/sec-length/metadata |

Total 70. Ringkas: **bisa 58, parsial 10 (+2 prop di dalam wrapper),
tidak-bisa 2** sampai P0; sesudah P0, tidak-bisa → bisa (60 bisa,
10 parsial); sesudah Tier C' (backend rev), parsial → bisa penuh.

## 7. Risiko & mitigasi

- **Konteks aktif wajib**: semua wrapper publik diam/no-op atau
  `0xA004` tanpa konteks; Tier A menguji itu, Tier C memasang konteks
  dua sisi dengan cara berbeda (loopback vs fake GlobalContext).
  Pastikan tidak ada konteks thread original yang tertinggal
  (jangan pakai `alcSetThreadContext` original) dan fake rev dicabut
  (`*rev_GlobalContext=nullptr`) di akhir case agar Tier A case lain
  dalam child yang sama — sebenarnya fork per case — tetap bersih.
- **Threading mixer**: original loopback diasumsikan tanpa thread
  (probe §5); rev fake tanpa thread sama sekali. Jangan pakai
  OpenSL/null original. Lock device fake no-op aman hanya karena
  single-thread; jangan panggil dari thread lain.
- **Timing playback**: offset/latency/state-akhir tidak dibandingkan
  di Tier C kecuali titik deterministik; lane clock latency hanya
  Tier B. `GetClockTime` fake konstan; original loopback clock
  berjalan — jangan samakan.
- **Id & thunk**: id tidak pernah dibandingkan mentah; slot rev tidak
  dibebaskan (§2.4) sehingga urutan id rev bergantung riwayat case —
  fork-per-case membuat riwayat itu deterministik per case, tetapi
  tetap pakai tabel terjemahan.
- **Helper original di jalur rev** (§2.4): hasil Tier C Gen/Queue/
  lookup sebagian membuktikan helper original, bukan rev. Catat di
  RESULTS; P1 linkage menghilangkan caveat ini.
- **Crash yang diharapkan**: case delete/release buffer rev crash
  sampai P0 — pisahkan, jangan gabung simbol lain ke case itu.
  Sweep acak dibatasi domain sah (param dari tabel prop, nilai dari
  rentang terdokumentasi + edge) agar tidak memicu UB original
  (mis. queue item null + offset, float NaN→int, `AL_BUFFER` get
  dengan BuffersPlayed > panjang queue).
- **Memori/timeout**: source 0x59E0 × banyak + buffer PCM kecil;
  sweep Tier B memcmp 0x59E0 per iterasi — batasi iterasi acak
  (ratusan, bukan puluhan ribu) agar jauh di bawah timeout 25 dtk.
- **HRTF/BS2B**: konteks stereo original mungkin mengaktifkan
  bs2b/HRTF; itu memengaruhi PCM render (di luar slice), bukan
  param/state/metadata yang dibandingkan di sini. Buffer mono untuk
  queue/play mengurangi efek samping spasialisasi.

## 8. Prasyarat & urutan integrasi yang disarankan

1. **P0 source**: `DeleteThunkEntry` → `FreeThunkEntry` di L34
   (cek juga pemakai lain di luar slice). Tanpa ini 2 simbol tetap
   tidak-bisa dan cleanup buffer rev harus dihindari adapter.
2. Integrasikan draft sebagai `native/tests/test_openal_srcbuf.cpp`
   (ubah include framework, lengkapi sweep TODO), daftarkan 5 case
   sesuai pembagian draft (13/26/15/13/3 simbol), jalankan filter
   per case dulu, triase crash per case.
3. **P1 source** (slice L32/L35/L37, bukan adapter): linkage extern "C"
   helper/global + registrasi BackendList (null/loopback) + rev
   `alc_init` memanggil `ThunkInit`. Sesudah itu Tier C' menggantikan
   fake-context dan Play/Queue menjadi bisa penuh.
4. Naikkan status hanya dari case lulus; catat caveat §2.4/§5 probe
   di RESULTS wave terkait.

## Lampiran A — 70 simbol target

L33 (47): alGenSources, alDeleteSources, alIsSource, alSourcef,
SetSourcefv, alSource3f, alSourcefv, alSourcedSOFT, alSource3dSOFT,
alSourcedvSOFT, alSourcei, SetSourceiv, alSource3i, alSourceiv,
alSourcei64SOFT, SetSourcei64v, alSource3i64SOFT, alSourcei64vSOFT,
alGetSourcef, GetSourcedv, alGetSource3f, alGetSourcefv,
alGetSourcedSOFT, alGetSource3dSOFT, alGetSourcedvSOFT, alGetSourcei,
GetSourceiv, alGetSource3i, alGetSourceiv, alGetSourcei64SOFT,
GetSourcei64v, alGetSource3i64SOFT, alGetSourcei64vSOFT, alSourcePlay,
alSourcePlayv, SetSourceState, alSourcePause, alSourcePausev,
alSourceStop, alSourceStopv, alSourceRewind, alSourceRewindv,
alSourceQueueBuffers, alSourceUnqueueBuffers, ApplyOffset,
ReleaseALSources, GetSourceOffsets.

L34 buffer (23): alGenBuffers, alDeleteBuffers, alIsBuffer,
alBufferData, LoadData, alBufferSubDataSOFT, ConvertData,
alBufferSamplesSOFT, alBufferSubSamplesSOFT, alGetBufferSamplesSOFT,
alBufferf, alBuffer3f, alBufferfv, alBufferi, alBuffer3i, alBufferiv,
alGetBufferf, alGetBuffer3f, alGetBufferfv, alGetBufferi,
alGetBuffer3i, alGetBufferiv, ReleaseALBuffers.

## Lampiran B — pembagian case draft

| Case draft | Simbol | Tier |
|---|---:|---|
| `openal_srcbuf_gen_param` | 13 | A+C |
| `openal_source_vec_core` | 26 | A+B+C |
| `openal_buffer_data_pcm` | 15 | A+B+C |
| `openal_source_queue_state` | 13 | A+B+C |
| `openal_srcbuf_delete_release` | 3 | A+B+C (crash rev sampai P0) |
