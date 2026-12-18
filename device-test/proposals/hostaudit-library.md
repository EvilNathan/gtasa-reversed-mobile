# Spot-audit host adapter pending library/CRT — HEAD 5fa58a9

Audit host read-only (ADB mati): tidak ada build/run/commit, tidak ada
file tracked diubah. Yang dibaca: `ledger/functions-arm64.csv`,
`device-test/native/tests/*.cpp`, `framework.h`, `loader.cpp`,
`proposals/AUDIT-SISA.md`, `proposals/GLOBAL-CTOR.md`.

## Fakta populasi (TERAMATI, dihitung dari file)

- Library/CRT: 2.108 baris, verified 1.103, **belum verified 1.005**.
- Klaim DT_TEST atas baris pending itu (termasuk klaim qualified
  `mangled@0xADDR` untuk nama duplikat): **438 case, 1.018 klaim-baris,
  1.004 alamat unik**. Jadi praktis seluruh sisa library sudah punya
  adapter terdaftar; yang belum diklaim tinggal **1 baris**:
  `__cxx_global_array_dtor@0x232464` (OSWrapper other — badan rev
  undefined/.comm stub menurut header `test_batch8_gdtor.cpp`).
  Enam `_ZL` jpeg duplikat dan `__cxx_global_array_dtor.42@0x2324E4`
  yang tampak belum terklaim pada hitungan by-name ternyata sudah
  diklaim qualified (wave30 / batch8).
- Klaim massal: 70 case mengklaim ≥5 simbol pending (533 klaim-baris
  pada hitungan by-name). Terbesar: `library/openal_efx_livecontext`
  17, `libjpegd/jpegd_mem_mgr` 16, `wave34/w34_gs_void_noargs` 16,
  `libalc/alc1_backend_tables` 15, `lib2os/oswrapper_stubs_sync` 15.
  Massal sendiri bukan lemah — lihat penilaian per case di bawah —
  tetapi satu case lulus menaikkan semua klaimnya sekaligus, jadi
  case massal adalah titik inflasi terbesar bila orakelnya dangkal.
- Loader: pass = `failures==0 && checks>0`, timeout 25 dtk/case,
  fork per case (`loader.cpp`). Crash/timeout satu case tidak
  membunuh run, tetapi juga tidak menaikkan klaimnya. Konsekuensi
  penting: **case yang early-return sesudah 1 check lulus tetap
  "pass" dan menaikkan semua klaimnya** — pola probe di bawah.

## Sampel 30 case (stratified acak, seed 20261219)

Kuota per bucket `generate_ledger.py`: global-ctor 6, OpenAL 4,
mpg123 3, jpeg 3, libpng 3, OSWrapper Android 4, nv 2, game-service
2, OSWrapper base 1, zlib 1, war_media 1. Kuat = badan penuh
dijalankan kedua sisi, efek/return/log dibandingkan, cabang
pembentuk badan disapu. Sedang = A/B sungguhan tetapi sebagian efek
tak teramati / jalur sempit / asimetri dinyatakan. Lemah =
empty-state/trivial/check(true) yang tidak membedakan badan benar
dari badan kosong di luar semantik stub-nya.

| # | Case | n klaim | Nilai | Alasan ringkas |
|---|---|---:|---|---|
| 1 | globalctor/w26_fluff_escalators | 1 | kuat | array 16.640B poison 2 seed + snapshot-diff RW 2 DSO + registrasi atexit terekam |
| 2 | globalctor/w26_vehicle_ext | 1 | sedang | ext CColModel/CCollisionData asli dipanggil trampolin; zeroSeed; yang diuji badan chunk, bukan ctor eksternal |
| 3 | globalctor/w26_taskbasic_vtable_ext | 1 | sedang | ext CTaskComplex asli di objek poison (tanpa zeroSeed); vtable dinormalisasi |
| 4 | globalctor/w26_automobile_colours_vecs | 1 | kuat | 7 objek colours/vec, byte efektif + diff nol di luar objek |
| 5 | globalctor/w26_shadows_mutable | 1 | sedang | baca mutable MobileSettings di-seed 1 field; benar hanya sejauh seed itu lengkap |
| 6 | globalctor/w26_batexdb_containers | 1 | kuat | container + hook L03 terekam, snapshot-diff |
| 7 | wave29/w29_openal_misc | 8 | sedang | tiap simbol disapu sungguhan, TAPI resolusi opsional `if (fnO && fnR)`: simbol hilang = seksi dilewati diam-diam, case tetap bisa pass dari seksi lain |
| 8 | batch/batch_openal_process | 4 | kuat | fabrikasi device/state, mode disconnect/echo/modulator/dedicated, output dibandingkan |
| 9 | batch/batch_openal_release | 4 | kuat | map fabrikasi 5 mode/simbol, GOT free/sched_yield/memset perekam, thunk di-seed |
| 10 | libalc/alc1_mob_config | 11 | kuat | sweep 11 key × semua getter, tabel duplikat/null; Read/Free bare-ret dibuktikan tabel tak berubah |
| 11 | library1/mpg123_readers_bad | 7 | sedang | bad_* memang stub error: state+chain+return dibandingkan; empty-state di sini adalah semantik penuhnya |
| 12 | library/mpg123_postprocess | 2 | kuat | 13 encoding × fill 0..4096, byte buffer 8KB dibandingkan 2× panggilan |
| 13 | library/mpg123_misc_direct | 6 | kuat | icy/gainpow2/stuff/table + safe_realloc/strdup/compat_open /dev/null |
| 14 | wave29/w29_jpeg | 4 | kuat | dest mgr: buffer 0x32000 pola penuh, fits/no-fit/term, offset+isi dibandingkan |
| 15 | wave30/w30_jpeg_jctrans_compress_output | 1 | kuat | qualified @0x56AE54, skenario MCU, log encode + field coef + dummy DC |
| 16 | wave39/w39_jpeg_init_source | 1 | sedang | fungsi 1 byte, tapi fixture penuh di-diff (hanya byte start berubah) — kuat untuk ukurannya |
| 17 | wave15png/w15_png_longjmp_safe_5 (png_safe_execute) | 1 | lemah | hanya callback sukses return 42; jalur error/longjmp png_safe_execute tidak disapu |
| 18 | wave15png/w15_png_icc_gamma_2 | 1 | sedang | 1 profil ICC rakitan, return+err/warn count; variasi tag rusak tidak ada |
| 19 | libpngread/pngread_simplified_colormap | 3 | sedang | make_ga/rgb_colormap + create_colormap_entry diklaim lewat API simplified, tidak dipanggil langsung; pass membuktikan jalur, bukan isolasi fungsi |
| 20 | fclass/osw_async_read | 3 | kuat | UpdateRead parsial/tuntas/null, AsyncFlush, AND_FileUpdate budget dibedakan lewat remaining |
| 21 | wave36/w36_keyboard_language | 3 | sedang | log JNI + return dibandingkan; state orig `_ZL` tak bisa di-reset, model AppEvent hanya sisi rev |
| 22 | wave35/w35_service_ad_notif | 4 | kuat | fake-JNI log penuh: guard sebelum init, init, forward, notif panjang, cancel |
| 23 | wave35/w35_movie_play | 2 | sedang | asimetri dinyatakan: rev lewat hook L41Host, orig varargs JNI; yang dibandingkan argumen terpaket vs varargs ternormalisasi |
| 24 | wave41/w41_nvf_gets | 1 | kuat | cabang FILE* + AAsset palsu, potong n=5/1/0/negatif, posisi/isi/sisa buffer |
| 25 | wave37/w37_nvlog_levels | 6 | kuat | 6 level + mask, log perekam dibandingkan + model absolut 10 entri |
| 26 | wave34/w34_gs_multiplayer | 7 | sedang | forward marshaling saja (return "v"), tapi log JNI dibandingkan termasuk exception; perilaku Java bukan klaim |
| 27 | wave40/w40_notify_snapshot_count | 1 | kuat | event+param, timpa, negatif, exception (line=665) dimodelkan absolut |
| 28 | lib2os/oswrapper_array_zip_dtor | 5 | sedang | expectMem struct sesudah dtor; free() sendiri tak teramati — rev yang bocor/tidak free tetap pass |
| 29 | batch4/case_batch4_zlib_deflate | 5 | kuat | deflate stored/fast/slow 8 skrip + fill_window slide + longest_match, snapshot state |
| 30 | wave32/w32_war_string_get | 4 | kuat | truncasi 0x80 tanpa NUL, cache AppId, slot buildinfo, buffer statik 256B di-snapshot |

**Tally sampel: kuat 17, sedang 12, lemah 1.** Tidak ditemukan
skeleton kosong di sampel: body 1 baris hampir selalu delegasi ke
helper/body bersama (wave15 entry-index, batch namespace, w26 Spec)
yang isinya sungguhan. Empty-state yang ada (bad_* mpg123, init_source
jpeg, daftar kosong AND_FileUpdate) umumnya memang semantik fungsi
atau satu cabang dari sapuan yang lebih besar.

## Risiko inflasi (di luar sampel, TERAMATI dari pola kode)

1. **Probe early-return pass — risiko tertinggi.**
   `library/openal_efx_livecontext` (17 klaim): bila
   `alcOpenDevice`/`alcCreateContext` null di kedua sisi, case
   return sesudah 1–2 check nullness dan tetap pass, menaikkan
   17 simbol EFX yang tidak pernah dipanggil. Di perangkat tanpa
   backend audio yang jalan untuk kedua DSO, ini persis skenario
   yang mungkin terjadi. Perbaikan sebelum run: probe gagal harus
   `check(false)` (fail-closed), bukan return netral — atau pisahkan
   klaim dari case probe.
2. **Resolusi opsional diam-diam** (pola wave29 `if (fnO && fnR)`):
   simbol tak ter-resolve tidak menggagalkan case; klaimnya tetap
   naik bila seksi lain pass. Berlaku untuk case wave29 yang
   mengklaim pending. Bandingkan pola `c.pair(...)` yang fail-closed.
3. **check(true) sesudah panggilan bare-ret** (nv_stubs 3 stub,
   oswrapper_stubs_sync 3 stub, alc1_backend_tables deinit,
   MOB Read/Free): sah hanya bila badan memang bare-ret di kedua
   sisi (dinyatakan dari disasm di header masing-masing). Bila
   salah satu sisi ternyata menulis global, orakel ini tidak
   menangkapnya — tidak ada snapshot-diff di case-case itu.
   `alc1_backend_tables` juga mengklaim `opensl_close_playback`
   padahal di case itu hanya di-resolve, tidak dipanggil
   (`(void)oSlClose;` — panggilan aslinya di case vtable palsu
   terpisah); klaimnya bergantung case lain yang tidak mengklaimnya.
4. **Klaim tidak langsung** (pngread colormap di atas; pola serupa
   klaim lewat API publik): pass membuktikan jalur pemanggil,
   fungsi terklaim bisa saja tidak terambil jalurnya pada semua
   skenario. Sedang, bukan lemah, selama skenario memang memaksa
   jalur itu — tetapi tidak sekuat panggilan langsung.
5. **Free/leak tak teramati** pada dtor array (sampel #28) dan
   Destroy=free(p) tanpa cek: divergensi alokasi tidak tertangkap.
6. **Float near-miss**: `expectMem`/`expectF32` menerima beda
   ≤1e-5/2e-5 relatif sebagai pass tercatat nearMiss. Untuk
   OpenAL DSP/mpg123 synth ini masuk akal (kontraksi FP), tetapi
   verified yang naik dari near-miss bukan kesetaraan bitwise —
   baca kolom nearMisses hasil run sebelum menyimpulkan.

## Global ctor/dtor — aman dipanggil di A/B?

145 case `globalctor` (wave26) mengklaim 145 dari 147
`_GLOBAL__sub_I_*`; sisa 2 (Camera, Frontend) sengaja tidak diklaim
(rand/GetPad/global audio). Ditambah batch8 gdtor .42. Mesinnya
fail-closed secara desain: GOT `__cxa_atexit` + slot eksternal
di-patch di fork child (mprotect RELRO), poison 2 seed (+seed 0
bila zeroSeed), snapshot-diff segmen RW **kedua DSO** di luar objek
terpetakan harus nol, registrasi + urutan panggilan eksternal
direkam dan dibandingkan. Kegagalan mprotect/slot/parse ELF =
check(false), bukan pass diam-diam dan bukan crash. Itu A/B yang
masuk akal untuk tier murni/colours/container (sampel #1,#4,#6).

Risiko crash/timeout nyata, urut menurun:

- **Tier eksternal (37 case `s.exts`, 49 klaim tier terakhir)**:
  trampolin memanggil fungsi eksternal **asli** pada objek yang
  baru di-poison 0xA5/0x5A. Ctor eksternal yang membaca field
  objek sebelum menulisnya (RMW) akan membaca poison; yang
  men-deref pointer dari poison akan crash. Mitigasi zeroSeed
  hanya ada di 8 case (tempcolmodels, world, pedintelligence,
  taskattack, taskjumpfall, vehicle, weapon, +1). Case eksternal
  tanpa zeroSeed yang paling berisiko: `w26_mobilemenu_ext`
  (InitGameVars asli — menulis state game luas, snapshot-diff
  hampir pasti menangkap store tak-terpetakan → fail, atau crash),
  `w26_controllerconfig_ext` (3 fungsi Init* asli),
  `w26_aeaudiohardware_ext` (CAEStreamThread ctor — kandidat
  thread), `w26_audioengine_vtable_ext`, `w26_furnituremanager_ext`,
  `w26_interiormanager_ext`, `w26_taskbasic_vtable_ext`,
  `w26_modelinfo_stores`, `w26_handlingmgr_ext` (cTransmission
  ×210 + objek 50.724B). Crash di sini tercatat per case (fork),
  tidak merusak run — tetapi klaimnya tidak naik dan jangan
  ditafsirkan sebagai divergensi rev tanpa melihat sinyalnya.
- **Snapshot cost**: tiap RunSide mengambil snapshot RW kedua DSO
  2–3× per sisi; segmen asli ±5,3 MB, rev belum terukur. Per case
  jauh di bawah timeout 25 dtk secara wajar, tetapi 145 case
  berurutan adalah blok run terpanjang; objek besar
  (fluff 16.640B, handlingmgr 50.724B, 2deffect 11.776B) bukan
  masalah. Risiko timeout per case rendah; risiko total waktu run
  tinggi.
- **batch8 gdtor .42**: aman secara desain (free di-patch perekam,
  sentinel bukan heap, fail-closed bila patch gagal). Satu-satunya
  array-dtor yang diklaim; 45 baris array-dtor lain tidak diklaim
  dan memang tidak boleh diklaim by-name.
- Registrasi atexit hasil panggilan ulang tidak pernah dijalankan
  (child `_exit`), jadi tidak ada dtor liar saat case selesai.

## OSWrapper — aman dipanggil di A/B?

Mayoritas wave25/32/34/35/36/38/40/41 memakai fake JavaVM/JNIEnv
perekam + GOT sink: fungsi OS_/War_/AND_ dipanggil sungguhan kedua
sisi, yang dibandingkan log marshaling JNI + return + probe state
native. Itu masuk akal dan tidak menyentuh Java/Android asli.
NVEventAppMain/event-loop dan OS_ThreadLaunch sengaja tidak
diklaim. Risiko spesifik:

- `lib2os/oswrapper_stubs_sync` (15 klaim): OS_SemaphoreWait pada
  semafor hasil Post×2/TryWait — bila semantik rev beda, Wait bisa
  **hang sampai timeout 25 dtk** (tercatat timeout, bukan crash).
  Mutex block layout bionic dinyatakan belum terbukti; ThreadWait
  join thread asli yang sudah selesai — aman.
- `fclass/osw_*` SystemCheckPause: thread flip 50ms + slice
  tunggu 100ms kedua sisi; aman, ±0,2 dtk. Cabang negatif
  bergantung timing — flaky bila perangkat sangat lambat, bukan
  crash.
- `wave36/w36_egl_screen`: OS_ThreadMakeCurrent/SwapBuffers/
  initGraphics dengan ctx = buffer mutex fabrikasi dan bool JNI
  suntikan; tidak ada EGL asli yang dipanggil selama fake env
  terpasang. Bila setup gagal memasang fake env, case return
  sebelum panggilan (setup fail-closed) — aman.
- `wave38` ZIPFile + `fclass/osw_file_date_list`: IO file sungguhan
  di tmpdir/cwd fork child; aman, bergantung cwd bisa ditulis.
- `batch5/case_batch5_osnv` (12 klaim): OS_DebugBreak menangkap
  brk #1 lewat handler SIGTRAP/siglongjmp kedua sisi — bila handler
  gagal terpasang di perangkat, case crash tercatat, run lanjut.
  NVEventEGL* lewat GOT sink, bukan EGL asli.
- Forward game-service/billing/movie (wave34/35): cabang Java
  return null yang di-deref native sengaja tidak disapu; yang
  disapu aman. Klaimnya marshaling, bukan perilaku Java — sudah
  dinyatakan di header, jangan dibaca lebih dari itu.

## Kesimpulan

Kualitas adapter pending library umumnya sungguhan: sampel
17 kuat / 12 sedang / 1 lemah, tanpa skeleton kosong. Inflasi
bukan dari case kosong, melainkan dari tiga pola: probe
early-return yang tetap pass (openal_efx 17 klaim — perbaiki
fail-closed sebelum run), resolusi opsional wave29, dan klaim
massal yang orakelnya hanya sebagian simbol (opensl_close di
alc1_backend_tables). Global-ctor tier murni aman dan fail-closed;
tier eksternal 49 klaim adalah blok paling mungkin crash/fail di
perangkat (mobilemenu, controllerconfig, aeaudiohardware di
depan) — jalankan terfilter `globalctor` terpisah dan baca
sinyal/firstFail per case, jangan gabung kesimpulan dengan tier
murni. OSWrapper aman lewat fake-JNI; pengecualian hang potensial
SemaphoreWait dan crash terkendali OS_DebugBreak.
