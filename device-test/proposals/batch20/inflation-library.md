# Batch20 — keraskan 3 pola inflasi library (antrean2 next-queue)

HEAD `06d105c`, host saja: ADB mati, tidak ada perangkat, tidak ada
commit, verified tidak diubah (tetap 12.636/18.265). Basis:
`proposals/hostaudit-library.md` §Risiko inflasi 1–3,
`proposals/batch19/next-queue.md` antrean #2. Label TERAMATI /
INFERENSI / BELUM TERBUKTI.

Ringkasan: pola (a) ternyata sudah diperbaiki sebelum audit antrean
ditulis; pola (b) sebagian besar sudah fail-closed, dua lubang sisa
ditutup; pola (c) satu klaim tak-pernah-dipanggil dipindah ke case
yang benar-benar memanggilnya, dan orakel tabel backend diperketat
dari nullness menjadi identitas slot — yang langsung membuktikan
bug source nyata (slot ResetPlayback rev menunjuk stub .bss),
diperbaiki sekalian.

## (a) Probe early-return `library/openal_efx_livecontext` 17 klaim — SUDAH fail-closed (TERAMATI)

Next-queue batch19 menyatakan pola ini "belum ada bukti sudah
diperbaiki di batch15–18" — benar, karena perbaikannya lebih tua:
commit `a2fd7ef` (batch9, "openal_efx fail-closed"). Di HEAD ini
ketiga gerbang probe menggagalkan case, bukan return netral:

- `alcOpenDevice` null di sisi mana pun (termasuk kedua sisi, yang
  lolos cek nullness) → `check(false, "alcOpenDevice probe
  failed ... claims must not rise")` + return.
- `alcCreateContext` null salah satu sisi → sama.
- `alcMakeContextCurrent` 0 salah satu sisi → sama.
- Resolusi semua simbol lewat `resolvePub`/`c.pair` → `check(false)`
  tercatat sebelum return.

Audit per klaim (17): `alEffectiv`, `alEffectfv`, `alGetEffectiv`,
`alGetEffectf`, `alGetEffectfv`, `alFilteriv`, `alFilterfv`,
`alGetFilteriv`, `alGetFilterf`, `alGetFilterfv`,
`alAuxiliaryEffectSlotiv`, `alAuxiliaryEffectSlotf`,
`alAuxiliaryEffectSlotfv`, `alGetAuxiliaryEffectSloti`,
`alGetAuxiliaryEffectSlotiv`, `alGetAuxiliaryEffectSlotf`,
`alGetAuxiliaryEffectSlotfv` — semuanya dipanggil di jalur utama
sesudah gerbang (sapu tipe × param × nilai, error + readback
dibandingkan per langkah), bukan hanya jalur invalid. ID hasil gen
dicek non-nol/berbeda sebelum sapuan, jadi gen yang gagal diam-diam
di kedua sisi juga menggagalkan case. Tidak ada perubahan kode di
case ini; tidak ada klaim dipisah. Catatan jujur: bila backend audio
perangkat memang tidak bisa dibuka, case ini akan FAIL (bukan
pass) dan 17 klaim tidak naik — itu perilaku yang diinginkan,
baca firstFail-nya sebagai "probe gagal", bukan divergensi EFX.

## (b) Resolusi opsional wave29 — sebagian besar sudah fail-closed, 2 lubang ditutup

Audit ulang `test_wave29.cpp` (11 case, 73 klaim): pola
`if (fnO && fnR)` TIDAK diam-diam seperti dikhawatirkan
hostaudit-library #2, karena `Side::fn()` dan `Side::data()` sudah
`check(false, nama)` bila resolusi gagal — seksi yang dilewati
selalu meninggalkan failures>0, klaim tidak bisa naik. Sama untuk
`Guard::ok()` (dibangun di atas `data()`) dan `continue` di
osarray/entity/pools (fn gagal sudah tercatat). Per case:
skeleton_stubs 10, skeleton_input 7, game_state_securom 2,
text_cb 4, misc_math 8, openal_effects 11, openal_misc 8, jpeg 4,
osarray 5, entity 6, pools_moving 8 — semua klaim muncul dan
dipanggil di badan case (cek mekanis + baca), tidak ada klaim
resolve-saja.

Lubang nyata yang tersisa dan ditutup batch20:

1. **`Side::sym()` opsional diam-diam** — satu-satunya jalur
   resolusi tanpa `check(false)`. Pemakainya: identitas slot vtable
   effect (Destroy/DeviceUpdate/Update/Process), PadHandler hasil
   AttachInputDevices, vtable CDummyObject (`if (vtO)` melewati cek
   identitas tanpa catatan). Simbol hilang + slot null bisa lolos
   kesetaraan null==null. Perbaikan: `sym()` fail-closed seperti
   `fn()`/`data()`; semua pemakai memang mengharapkan simbol ada.
2. **`MOB_ConfigGetEnumByName` jalur hit bisa kosong** — entri
   tabel `g_ex_configPairs` yang null di orig dilewati `continue`;
   bila semua 30 entri null, case pass dari jalur miss saja.
   Perbaikan: hitung hit, `check(hits > 0)`, dan nullness
   block/key harus simetris orig vs rev per entri.
3. Robustness (bukan inflasi): `w29_openal_effects` bila Create
   mengembalikan null (sudah tercatat gagal), DeviceUpdate/Update/
   Destroy tetap dipanggil dengan state null → crash sekunder
   menutupi sebab. Sekarang return sesudah loop create bila ada
   state null; failures>0 tetap menghalangi klaim naik.

Yang sengaja tidak diubah: Destroy effect (Echo/Modulator/
Dedicated) = free saja, free tidak teramati (check(true) sesudah
panggilan null + state asli). Sama kelasnya dengan dtor array
hostaudit #5; badan penuhnya memang free/null-check, dan slot
vtable-nya kini terikat identitas lewat sym() fail-closed.

## (c) Orakel massal sebagian — `libalc/alc1_backend_tables` 15 klaim

Audit per klaim sebelum perbaikan:

| Klaim | Dipanggil? | Orakel lama | Vonis |
|---|---|---|---|
| alc_null/loopback/opensl/audiotrack_init (4) | ya | return + nullness 14 slot + identitas lock/unlock/latency | **sebagian**: slot playback 0–4 hanya nullness, fungsi salah/stub lolos |
| alc_null/loopback/opensl_deinit (3) | ya | check(true) | bare-ret 4 byte di ledger, badan penuh = ret; dipertahankan (konvensi pola wave25) |
| null_open/close_playback (2) | ya | return, DeviceName, ExtraData nullness/isi, cleared | kuat |
| loopback_close/start/stop (3) | ya | return start + memcmp seluruh device fabrikasi | kuat untuk ukurannya (4/8/4 byte) |
| android_close_playback | ya | ExtraData cleared, varian ada/tidak | sedang (free tak teramati) |
| opensl_stop_playback | ya | buffer null + size 0 | sedang (free tak teramati) |
| **opensl_close_playback** | **tidak** | hanya `c.pair` + `(void)` | **lemah: klaim naik tanpa dipanggil** |

Perbaikan batch20:

1. **Klaim `opensl_close_playback` dipisah dari case massal** ke
   case baru `libalc/alc1_opensl_close` yang memanggilnya dengan
   objek OpenSL palsu (vtable Destroy pencatat, infrastruktur
   Tier A8 yang sama dengan PauseOpenSLES): Destroy player
   (varian ada/null — satu-satunya cabang), Destroy outputMix,
   Destroy engineObject, masing-masing tepat 1× per recorder
   terpisah, ExtraData ter-clear kedua sisi. Buffer ExtraData+0x20
   sengaja null dan dinyatakan tidak dinilai (free buffer tidak
   teramati sesudah ExtraData di-free). Jumlah klaim total tidak
   berubah (15 → 14 + 1), tidak ada klaim dibuang.
2. **Identitas slot tabel backend**: slot 0–4 harus persis fungsi
   ledger backend-nya di sisi masing-masing
   (`tO[i] == origFn(nama)`, `tR[i] == revFn(nama)`), slot capture
   5–10 harus null eksplisit (bukan hanya simetris).

### Bug source yang dibuktikan orakel baru (TERAMATI, diperbaiki)

Cek identitas langsung menangkap: rev `alc_null_init` /
`alc_loopback_init` mengisi slot ResetPlayback dengan
`&L37NullResetPlayback` / `&L37LoopbackResetPlayback` — deklarasi
chunk-local yang tidak pernah didefinisikan, di libdtrev ter-resolve
ke stub .bss (`llvm-nm`: `b L37NullResetPlayback`), bukan fungsi.
Fungsi aslinya ada di chunk L32 dengan nama ledger
`null_reset_playback` (0x319CE8) / `loopback_reset_playback`
(0x31A82C). Perbaikan source: deklarasi + pemakaian di
`L37AlBackends.h/.cpp` memakai nama ledger itu; stub host test
`tests/test_lib_l37_openal.cpp` diganti nama sama + assert
`backend.fn[2]` identitas untuk kedua init. Sesudah perbaikan,
objek arm64 L37 mereferensikan `U null_reset_playback` /
`U loopback_reset_playback` (ter-resolve chunk L32 di libdtrev,
simbol `rev_null_reset_playback` dll. terverifikasi ada untuk
ke-20 nama slot). Tanpa fix ini case backend_tables akan FAIL di
perangkat pada cek identitas — dengan fix, pass-nya berarti tabel
benar-benar menunjuk fungsi yang benar.

### Case massal library lain yang disapu (tidak ada klaim tak-dipanggil)

- `libjpegd/jpegd_mem_mgr` 16 klaim: 11 slot vtable mem-mgr dicek
  identitas per sisi dan dipanggil lewat vtable; sisanya
  (jpeg_get/free_large, jpeg_mem_available/term, jdiv_round_up)
  dipanggil langsung. `jpeg_mem_term` check(true) bare-ret.
  Catatan robustness saja: `c.pair` blok jmemnobs return-nya
  diabaikan — pair gagal sudah check(false) tapi panggilan null
  sesudahnya crash; klaim tidak naik, tidak diubah batch ini.
- `lib2os/oswrapper_stubs_sync` 15 klaim: semua dipanggil; mutex/
  semafor/thread state dibandingkan, 3 stub bare-ret check(true).
- `wave34/w34_gs_void_noargs` 16 klaim: semua dipanggil, log JNI
  dibandingkan termasuk preset exception.
- Sapuan `(void)oX; (void)rX;` di seluruh adapter library:
  sisanya setupFn/bukan klaim (png_set_gray_to_rgb, archive JNI
  yang eksplisit tidak diklaim) — opensl_close adalah satu-satunya
  klaim resolve-saja.

## Berkas diubah (batch20 slice ini)

- `device-test/native/tests/test_wave19.cpp` — klaim opensl_close
  dipindah, case baru `alc1_opensl_close`, identitas slot backend.
- `device-test/native/tests/test_wave29.cpp` — `sym()` fail-closed,
  MOB hit wajib + nullness simetris, bail state-null effects.
- `source/library/openal/L37AlBackends.h` + `.cpp` — slot reset
  menunjuk fungsi ledger asli.
- `tests/test_lib_l37_openal.cpp` — stub rename + assert identitas
  slot reset.
- Dokumen ini.

Koordinator: `device-test/native/cases.inc` perlu regenerasi
(`tools/gen_includes.py`, jalan di build_apk.sh) agar case baru
terdaftar dan klaim opensl_close berpindah case; APK rebuild
sebelum run. Verified tidak disentuh.

## Verifikasi host (TERAMATI)

- `aarch64-linux-android26-clang++ -std=c++17 -c` test_wave19.cpp
  dan test_wave29.cpp: exit 0.
- `cmake --build build-host --target test_lib_l37_openal` +
  jalankan: OK (termasuk assert identitas slot reset baru).
- Compile arm64 `L37AlBackends.cpp`: exit 0, referensi reset =
  nama ledger.
- Cek mekanis klaim: `opensl_close_playback` kini tepat 1 case
  (`alc1_opensl_close`).
- BELUM TERBUKTI: perilaku di perangkat (ADB mati) — terutama
  apakah orig opensl_close juga mem-free buffer, dan apakah
  tabel orig slot reset persis `null_reset_playback`/
  `loopback_reset_playback` (INFERENSI kuat dari nama ledger +
  tabel .data.rel.ro chunk L36 untuk opensl/android; cek identitas
  akan membuktikannya atau menggagalkan case secara jujur).
