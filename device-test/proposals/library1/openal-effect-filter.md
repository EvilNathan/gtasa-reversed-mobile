# Proposal A/B — LIBRARY/CRT bagian 1 (worker 5/10): OpenAL EFFECT/FILTER/HELPERS

Status: DRAFT proposal (belum diintegrasikan, belum dijalankan di perangkat).
Draft adapter: `openal-effect-filter.cpp` di direktori yang sama.
Sumber: `ledger/functions-arm64.csv` (notes mengandung nama file chunk),
`source/library/openal/L31AlEffect.{h,cpp}` (62 fungsi),
`L34AlBufferFilter.{h,cpp}` bagian filter saja (buffer = slice lain),
`L35AlHelpers.{h,cpp}` bagian aux-slot + helpers;
pola adapter `device-test/native/tests/test_lib_media.cpp`
(`openal_fmt_math`, `openal_bs2b_effect_params`, `openal_enum_nocontext`),
`test_lib2.cpp` (`openal_effect_handlers`, `openal_filter_helpers`,
`case_openal_state`), `test_audio_util.cpp` (pola edge+random, sentinel);
`device-test/RESULTS.md` (wave 13: 9.510/18.265 verified).

## Hitungan slice (TERAMATI dari ledger)

| Chunk | Total | Verified | Belum |
|---|---:|---:|---:|
| L31 alEffect.c | 62 | 50 | **12** |
| L34 alFilter.c (bagian filter) | 28* | 16 | **12** |
| L35 alAuxEffectSlot.c + helpers sisa | — | — | **14** |
| **Total belum-verified slice ini** | | | **38** |

\* L34 total 59 (24 verified/35 belum); 23 belum lainnya adalah alBuffer.c
(slice worker lain), bukan di sini. Angka tugas "OpenAL 273/424 belum"
tidak cocok persis dengan hitungan ledger per-file chunk
(L31+L32+L33+L34+L35+L36+L37+L38 = 424 fungsi, 273 belum — cocok bila
semua chunk OpenAL dihitung; slice ini 38 dari 273 itu).

Yang **sudah verified** dan karena itu TIDAK perlu adapter baru:
semua handler per-tipe effect (eaxreverb/reverb/echo/mod/ded/
alEffect_null × 8 = 48) + `InitEffect` + `LoadReverbPreset` (L31);
handler filter lp/null × 8 + `lpCoeffCalc` (L34);
`InitEffectSlot`, `InitializeEffect`, `NoneCreate/Destroy/DeviceUpdate/
Update/Process`, `InitUIntMap/Insert/Lookup/Remove/ResetUIntMap`,
`RWLockInit/WriteLock/WriteUnlock/ReadLock`, `al_malloc/calloc/free`,
critical-section ×4, `SetMixerFPUMode/RestoreFPUMode`, `FillCPUCaps`,
`timeGetTime`, `Sleep`, dan seluruh alState (L35). Validasi range
parameter EAX/reverb/echo/mod/ded + lowpass dengan demikian **sudah
terbukti di level handler** (fake ALeffect 0xe0/ALfilter 0x58 +
fake context LastError@0x60, nilai di luar range + NaN + param junk);
yang belum terbukti adalah lapisan publik di atasnya: dispatch
`GetContextRef` → lookup UIntMap → vtable handler, gen/delete/is,
ganti tipe, dan error code yang sampai ke `alGetError`.

38 belum-verified = persis API publik + release + 2 helper:
- L31 (12): `alGenEffects alDeleteEffects alIsEffect alEffecti/iv/f/fv
  alGetEffecti/iv/f/fv ReleaseALEffects`
- L34 filter (12): `alGenFilters alDeleteFilters alIsFilter
  alFilteri/iv/f/fv alGetFilteri/iv/f/fv ReleaseALFilters`
- L35 (14): `alGenAuxiliaryEffectSlots alDeleteAuxiliaryEffectSlots
  alIsAuxiliaryEffectSlot alAuxiliaryEffectSloti/iv/f/fv
  alGetAuxiliaryEffectSloti/iv/f/fv ReleaseALAuxiliaryEffectSlots
  al_print SetRTPriority`

## Klasifikasi

| Kelas | Jumlah | Isi |
|---|---:|---|
| bisa (tier A no-context + tier B live-context) | 33 | semua API publik effect/filter/aux-slot |
| bisa-parsial (device/context fabrikasi) | 3 | `ReleaseALEffects/Filters/AuxiliaryEffectSlots` |
| parsial (hanya jalur no-op teramati) | 1 | `SetRTPriority` |
| tidak-bisa (output tak teramati di harness) | 1 | `al_print` |

Definisi & kejujuran bukti:
- **Tier A (no-context)** mengikuti preseden `openal_enum_nocontext` +
  `case_openal_state` yang sudah menaikkan fungsi alState ke verified:
  tanpa context, kedua sisi mengambil early-return `GetContextRef()==NULL`
  (Gen/Delete/Set/Get = no-op, output sentinel tak disentuh,
  `alIs*` = 0). Ini membuktikan **hanya** jalur itu — bukan validasi
  parameter, bukan gen/delete nyata. Integrator memutuskan apakah
  preseden itu diteruskan; rekomendasi proposal ini: tier A saja
  **jangan** dipakai menaikkan 33 fungsi ini, karena jalur utamanya
  (lookup+dispatch+error) justru yang belum terbukti dan tier B
  dirancang untuk itu. Tier A tetap berguna sebagai smoke/isolation
  (crash di tier A = masalah linkage/init, bukan logika EFX).
- **Tier B (live-context)** adalah bukti penuh: buka device+context di
  kedua sisi, jalankan urutan gen→set-type→set/get param (valid,
  boundary, luar-range, NaN/Inf, param junk)→aux-slot attach→delete,
  bandingkan `alGetError` sesudah tiap operasi + nilai get + `alIs*`.
  ID dibandingkan **relasional** (non-nol, beda antar-objek, mati
  sesudah delete), bukan kesamaan numerik (state thunk kedua lib
  tidak dijamin mulai dari titik yang sama).
- **Release\*** tidak membaca context global; argumennya device/context
  eksplisit, jadi bisa di-A/B dengan map fabrikasi (pola fake-device
  `test_lib2.cpp`): entri menunjuk alokasi milik masing-masing sisi,
  sesudahnya entri harus NULL dan size tak berubah. Parsial karena
  isi objek yang di-free tidak dibandingkan (memang di-free) dan
  jalur entri-NULL sengaja dihindari (lihat risiko).
- **`SetRTPriority`**: `RTPrioLevel` default 0 di kedua sisi →
  early-return; yang teramati hanya "tidak crash, tidak mengubah
  prioritas thread". Jalur aktifnya (SCHED_RR) tidak bisa di-A/B
  tanpa mengubah global per-side + efek samping scheduler proses
  test — jangan diklaim lebih dari no-op.
- **`al_print`**: outputnya ke `LogFile` (FILE*) + logcat; harness
  tidak menangkap keduanya, jadi tidak ada output yang bisa
  dibandingkan. Lebih buruk: rev `LogFile=nullptr` (L35) dan
  `al_print` rev memanggil `fputs(buffer, LogFile)` tanpa cek NULL —
  memanggilnya sebelum `alc_initconfig` mengisi LogFile berpotensi
  crash di rev saja (BELUM TERBUKTI apakah orig sama). Klasifikasi
  tidak-bisa; probe no-crash opsional ada di draft sebagai komentar,
  sengaja tidak masuk daftar DT_TEST.

## Fakta kunci (TERAMATI dari source, kecuali ditandai)

### Tipe yang benar-benar ada — chorus/highpass/bandpass TIDAK ada
- Effect (`alEffecti` param `0x8001`): `0`=NULL, `1`=REVERB, `4`=ECHO,
  `9`=RING_MODULATOR, `0x8000`=EAXREVERB, `0x9000/0x9001`=DEDICATED
  dialogue/LFE. Nilai lain — termasuk `2` (chorus EFX), `3`, `5..8`,
  `10`, negatif — → `AL_INVALID_VALUE (0xa003)`, effect tak berubah.
  Tipe yang dikenal tapi di-disable config `excludefx`
  (`DisabledEffects`) juga `0xa003`.
- Filter (`alFilteri` param `0x8001`): hanya `0`=NULL, `1`=LOWPASS;
  `(ALuint)value > 1` (termasuk `2`=highpass, `3`=bandpass, negatif)
  → `0xa003`. Ganti ke lowpass me-reset Gain=GainHF=1.0.
- Aux slot: param `1`=EFFECT (value = effect id, 0 = lepas),
  `2`=GAIN (float), `3`=AUXILIARY_SEND_AUTO (int 0/1; `>=2` unsigned
  → `0xa003`). Param lain → `0xa002`; slot tak dikenal → `0xa001`;
  effect id tak dikenal di param 1 → `0xa003` (bukan `0xa001`).
- EFX tersedia secara deklaratif: extension string memuat
  `ALC_EXT_EFX`, EFX version 1.0, `NumAuxSends` default 4 (L32).
  Jadi penghalang tier B bukan extension, melainkan membuka device
  nyata di kedua lib (lihat risiko).

### Range parameter (sudah verified di handler; tier B mengulang lewat API publik)
- EAX float param 1..22 (11/14 = pan vec3), int param 23
  (DecayHFLimit 0/1). Contoh range sempit: DecayTime 0.1..20,
  ReflectionsGain 0..3.16, LateReverbGain 0..10, EchoTime 0.075..0.25,
  ModulationTime 0.04..4, AirAbsorptionGainHF 0.892..1,
  HFReference 1000..20000, LFReference 20..1000, RoomRolloff 0..10.
- Reverb float 1..12, int 13. Echo float 1..5 (Delay 0..0.207,
  LRDelay 0..0.404, Damping 0..0.99, Feedback 0..1, Spread −1..1),
  int selalu `0xa002`. Modulator: Frequency 0..8000,
  HighPassCutoff 0..24000 (float maupun int), Waveform 0..2.
  Dedicated: param 1 Gain (cek draft handler ded; sweep generik
  tier B menutupnya). Lowpass: param 1 Gain, 2 GainHF, keduanya 0..1.
- **Tidak ada clamp** di setter: di luar range → `0xa003` dan nilai
  lama bertahan. Satu-satunya clamp-ish helper adalah `lpCoeffCalc`
  (sudah verified): gain ≥ 0.9999 → 0; gain di-floor `fmax(gain,0.001)`
  (NaN gain → 0.001). **Tidak ada konversi dB/gain di slice ini**
  (satu-satunya `powf(10, dB/20)` adalah ReverbBoost config di L32,
  slice lain).
- Asimetri NaN yang wajib diuji di tier B (TERAMATI dari kode):
  setter effect/modulator **menolak** NaN (`!(v>=lo)`), pan EAX
  menolak komponen Inf tapi **menerima** NaN, sedangkan lowpass
  Gain/GainHF (`v<0||v>1`) dan aux-slot Gain (`value<0||value>1`)
  **menerima dan menyimpan NaN**. Komentar lama di L31
  ("NaN lolos") dan di `test_lib_media.cpp` bertentangan dengan kode
  `SetFloatFields` saat ini; handler sudah verified, jadi kode yang
  menang — jangan menulis ekspektasi NaN dari komentar.
- Error pertama menang: `SetError` = CAS LastError 0→code (sesudah
  `raise(SIGTRAP)` bila `TrapALError`); adapter harus mengonsumsi
  `alGetError` sesudah **tiap** operasi, kalau tidak error lama
  menutupi error berikutnya di kedua sisi secara sama-sama salah.

### Quirk publik yang hanya terlihat dengan context hidup
- `alIsEffect(0)==alIsFilter(0)==1` (id 0 dianggap valid), tapi
  `alIsAuxiliaryEffectSlot(0)==0`. Tanpa context ketiganya 0 —
  tier A tidak bisa membedakan quirk ini.
- Delete: id 0 di daftar dilewati untuk effect/filter; untuk aux
  slot id 0 **gagal** `0xa001` (tidak ada skip-0) dan membatalkan
  seluruh delete (validasi pass-1 dulu). Aux slot dengan
  `ref!=0` → `0xa004`, tapi ref hanya naik lewat source send
  (slice source) — jalur itu tidak terjangkau di adapter ini.
- `alEffectiv/alFilteriv` param `0x8001` dan
  `alAuxiliaryEffectSlotiv/fv/getiv` param 1/3/2 membaca `values[0]`
  **sebelum** cek context — adapter tidak boleh memberi pointer NULL
  untuk param-param itu, bahkan di tier A.
- Ganti tipe EAX mempertahankan RoomRolloffFactor lama (quirk);
  default lain di-reset. Teramati lewat get sesudah set-type di tier B.

## Risiko / temuan linkage (alasan tier B harus probe terpisah dulu)

1. **Membuka device rev belum terbukti.** init_array rev dineuter
   loader; `case_openal_state` memanggil `rev alc_init` manual —
   tier B harus melakukan hal yang sama sebelum `alcOpenDevice`.
   Kode rev `alcOpenDevice` (L32, slice lain) tampak mencurigakan
   (`DefaultSlot=calloc(1,0x165)`, `InitializeEffect(effect,0)`
   dengan tanda tangan tak cocok) — BELUM TERBUKTI jalan. Backend
   orig akan membuka OpenSL/AudioTrack nyata + thread mixer di
   proses test; itu efek samping yang diterima fork-per-case, tapi
   kegagalan membuka device di satu sisi harus dilaporkan sebagai
   hasil probe, bukan ditutupi. Rekomendasi: jalankan kasus tier B
   sendirian dulu (filter per-case), baru gabung.
2. **State thunk rev terbelah tiga** (TERAMATI): `NewThunkEntry/
   FreeThunkEntry` extern-C di L38 memakai global anonimnya sendiri;
   L35 punya `ThunkLock/ThunkArray` namespace sendiri yang tidak
   pernah diisi (aux-slot delete mem-free ke array kosong = no-op,
   ID tidak pernah dipakai ulang); L31 memanggil
   `FreeThunkEntry(&effect->id)` (pointer) padahal definisi L38
   menerima `unsigned id` — ID yang di-free adalah potongan pointer;
   L34 memanggil `DeleteThunkEntry` yang **tidak terdefinisi di
   mana pun** di source (jadi stub bare-ret `gen_stubs.py`).
   Konsekuensi teramati yang dirancang untuk ditangkap tier B:
   ID sesudah delete+gen-ulang kemungkinan beda perilaku orig vs rev
   (reuse vs selalu naik). Itu temuan source nyata, bukan bug
   adapter; draft memisahkannya sebagai check tersendiri di akhir
   agar kegagalannya tidak menutupi hasil operasi lain. Perbaikan
   source di luar wewenang proposal ini.
3. **`DisabledEffects` representasi beda antar-chunk**: L32
   `unsigned int` bitmask (reverb=1, eaxreverb=2, echo=4,
   modulator=8, dedicated=16 dari config `excludefx`), L31 membaca
   `uint8 DisabledEffects[5]` indeks 0..4. Default 0 = semua aktif,
   jadi tier B normal tidak terpengaruh; bila config di perangkat
   mengeset `excludefx`, perilaku rev akan menyimpang. Adapter tidak
   mengeset config apa pun; catat bila hasil tier B menunjukkan
   tipe tertentu ditolak `0xa003` di satu sisi.
4. **`TrapALError`/config**: env `ALSOFT_TRAP_ERROR` atau file config
   OpenAL di direktori app bisa mengubah perilaku (SIGTRAP saat
   error pertama). Harness saat ini tidak mengesetnya; jangan
   mengesetnya di adapter.
5. **Attach effect ke aux slot** (`param 1`) memanggil
   `InitializeEffect` → `ReverbCreate/EchoCreate/...` +
   `DeviceUpdate(state, device)` yang membaca field device nyata
   (frequency dsb). Dengan device hidup itu jalur normal; urutan
   draft: lepas (0) → null-effect → reverb → echo → modulator →
   dedicated → kembali 0, agar transisi state-create dan copy-only
   (tipe sama) keduanya kena. `InitializeEffect` sendiri sudah
   verified hanya untuk jalur copy-only/null dengan fake device.
6. **Release\* entri NULL**: rev `ReleaseALEffects` deref
   `effect->id` tanpa cek; rev `ReleaseALFilters` punya cek NULL
   dengan komentar "asli deref tanpa cek" (SHORTCUT). Entri NULL di
   map fabrikasi karena itu berpotensi crash satu sisi — draft
   hanya memakai entri valid + map kosong. ID fabrikasi dibuat
   `0xfffffff0` agar `FreeThunkEntry` (interpretasi tanda tangan
   mana pun) tidak menyentuh slot thunk nyata.
7. Nama kasus/grup di draft (`library`, `openal_*_nocontext` dst)
   harus disesuaikan integrator dengan `cases.inc` dan tidak boleh
   tabrakan dengan `test_lib_media/test_lib2`. Simbol yang didaftarkan
   di DT_TEST tier A dan tier B sengaja tumpang tindih (33 yang sama):
   sesuai RESULTS.md, simbol verified bila varian mana pun lulus —
   integrator yang memutuskan varian mana yang boleh menaikkan status.

## Rencana kasus di draft .cpp

1. `openal_effect_nocontext` (11), `openal_filter_nocontext` (11),
   `openal_auxslot_nocontext` (11) — tier A: sentinel tak disentuh,
   `alIs*`=0, gen/delete n∈{−1,0,1,4}, param junk, array valid selalu.
   Guard: `alGetError` kedua sisi sama (0xa004 tanpa context).
2. `openal_release_fabricated` (3 Release) — map kosong + 3 entri
   fabrikasi per sisi, entri jadi NULL, size tetap.
3. `openal_setrtpriority_noop` (1) — panggil kedua sisi, tidak crash.
4. `openal_efx_livecontext` (33, PROBE tier B) — urutan penuh di atas;
   check ID-reuse dipisah di akhir. Jalankan terisolasi dulu.

Total simbol unik yang disentuh draft: 38/38 belum-verified slice ini
(33+3+1 terdaftar di DT_TEST, `al_print` sengaja tidak).
