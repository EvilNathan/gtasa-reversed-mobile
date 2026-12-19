# S6b — adapter fake-JNIEnv + inventaris global per TU (batch26)

HEAD awal `8ca9e6d`, host saja (ADB mati). Basis:
`batch24/remaining-queue.md` S6(b) + `batch21/fake-jnienv.md`
§4/§6 (adapter + inventaris global methodID/receiver per TU
untuk penyemaian, pekerjaan terbuka sejak batch17).
**0 klaim baru, verified tidak berubah (12.636/18.265),
ledger/TARGET/samptest tidak disentuh, tidak commit.**
Payoff klaim tetap gerbang perangkat + keputusan fake-vs-ART
D1/D2; slice ini hanya membuat penyemaian bisa ditulis dan
diuji diagnostik, persis batas S6 remaining-queue.

## Yang berubah (file baru saja)

- **`device-test/native/fake_jnienv.h`** +
  **`fake_jnienv_static_fields.inc`**: draft batch21
  dipromosikan apa adanya (233 slot, token, log, script,
  trap tercatat), komentar kepala diperbarui, ditambah API
  penyemaian diam di ekor: `SeedId(cls,name,sig,static,field)`
  dan `SeedClass(cls)` (intern yang sama dengan jalur lookup,
  tanpa baris log; kelas di luar kontrak dikenal → nullptr)
  + `Pending()`. Smoke batch21 atas header promosi ini tetap
  PASS (di bawah).
- **`device-test/native/fake_jni_adapter.h`** (baru):
  inventaris `kInventory[172]` + `SeedSession` fail-closed +
  pemilih `ByTu/AllSeedable/Find`.
- **`device-test/native/tests/test_batch26_fakejni_diag.cpp`**
  (baru): 3 case diagnostik grup `batch26`, **0 simbol klaim**
  (`nsyms=0` di `cases.inc` hasil `gen_includes.py`).
- Dokumen ini. Tidak ada file bersama diubah: `build_apk.sh`
  belum memasukkan kedua header baru ke stale-check objek
  adapter (sebaris `gl_installer.h` batch25) — **integrator
  wajib menambahkannya**; build pertama tidak terpengaruh,
  build inkremental sesudah edit header bisa memakai objek
  basi sampai baris itu masuk.

## Inventaris: metode + angka (TERAMATI)

Definisi global token JNI di source rev, per TU definisi:
grep tipe `jmethodID/jfieldID/jclass/jobject/JavaVM*/void*`
bernama JNI + storage `revstor_* asm(...)` (L02, globalVM
InitOverlay), disilang (1) assignment `GetMethodID/GetFieldID/
GetStaticMethodID/FindClass/NewGlobalRef` di TU yang sama
atau TU peng-assign (kontrak kelas/member/signature, basis
lampiran 170 lookup batch17), (2) alamat orig dari symtab
lib yang dipakai device-test (`ab39a4ce…`; selisih hash vs
target terkunci `12527bfd…` tetap keputusan terbuka, tidak
diubah), (3) nama+binding rev dari `llvm-nm` arsip
`build-android/libgtarev.a` per objek TU dan kehadiran
`rev_<nama>` di dynsym `libdtrev.so` build 18 Des.
Kelengkapan dibound grep: hanya 7 TU source memuat
`GetMethodID/FindClass/RegisterNatives` (L28/L30/L36/L40/
L41/L42/L46); TU definisi lain (L02/L39/InitOverlay) masuk
lewat storage-nya.

| TU | Baris | Isi |
|---|---:|---|
| L46 WarMedia | 46 | semua methodID WarMedia |
| L02 WarGameService | 34 | receiver+class+ctor+31 methodID, kontrak tak diketahui |
| L41 SystemInput | 26 | receiver, WarKeyboard_class, gamepad/keyboard/billing + salinan movie/device |
| L40 MainService | 22 | salinan extern-C EGL/WarMedia/billing + WarAdMob/WarService anon |
| L28 NvEvent | 15 | receiver, loadFile/Texture+field Raw*, EGL, s_vm |
| L36 OpenAL | 10 | javaVM, env, cAudioTrack, 6 methodID AudioTrack |
| L42 Misc | 9 | s_warHttp+class+5 methodID, salinan locale/receiver |
| L30 NvMisc | 6 | s_vm, 4 methodID NvUtil, s_nvUtilInstance |
| L39 FileThread | 3 | salinan s_DeleteFile/s_FileRename/receiver |
| InitOverlay | 1 | globalVM |
| **Total** | **172** | 147 method, 1 static-method, 5 field, 10 object, 4 class, 4 VM, 1 env |

**136 seedable, 36 tidak**: 34 `kContractUnknown` (L02 —
tidak ada string kelas/member WarGameService di lib, init
bare-ret, batch17 §WarGameService; cls/member/sig sengaja
nullptr, bukan karangan) + 2 `kRevAnonDup` (`s_vm` L28+L30,
di bawah). Baris seedable menunjuk **101 slot orig unik**
dan **108 nama rev unik** — selisihnya struktur salinan:

- `kOrigShared` 68 baris: satu storage orig, beberapa
  salinan rev per TU (mis. `s_event_globalThiz` orig
  `0x8B60C0` = 5 baris rev: L28 anon, L39/L40 merged,
  `L41_…`, `L42_…`). Menyemai satu salinan saja membuat TU
  lain tetap membaca nullptr — adapter case wajib menyemai
  semua baris ber-alamat orig sama (diag melakukannya).
- `kRevMerged` 55 baris: definisi global nama sama di
  beberapa TU dilebur `--allow-multiple-definition` jadi
  satu storage rev; menyemai `rev_<nama>` sekali cukup dan
  `SeedSession` mendedup slotnya.
- `kNeverAssignedRev` 35 baris: salinan rev tidak pernah
  di-assign di TU-nya (di orig storage yang sama dengan TU
  peng-assign, mis. salinan movie L41, extern-C L40, L39).
  Tanpa seeding nilainya nullptr di rev walau init TU lain
  jalan — ini alasan inventaris per TU, bukan per nama.
- Nama orig L30 beda dari rev (TERAMATI symtab):
  `s_hasMid/s_getMid/s_setMid/s_getParameterMid/
  s_nvUtilInstance` = `g_hasAppLocalValue 0x8BD530` …
  `g_globalThiz 0x8BD550` berurutan 8B.

Di luar tabel, sengaja: statik lokal fungsi L28
(`cls/downField/upField/cancelField/maskField` MotionEvent/
KeyEvent, 9 statik di 3 fungsi — tidak bisa disemai by-name,
lookup-nya jalan sendiri lewat fake dan miss
`KEYCODE_BACKSPACE` tetap termodelkan), `s_envKey`
(pthread_key_t pendamping `s_vm`, diag menyemainya manual),
`s_manager` L29 (AAssetManager*, hasil `fromJava`, bukan
token JNI), bool pendamping (`s_supportPauseResume`,
`AdMobInitialized`, `KeyboardWasVisible`).

## Temuan penghalang: `s_vm` anon ganda

`s_vm` didefinisikan di anonymous namespace L28 **dan** L30
dengan mangling sama `_ZN12_GLOBAL__N_14s_vmE`: dua storage
lokal rev terpisah (orig satu, `_ZL4s_vm 0x8BD520`), dan
globalize `build_apk.sh` hanya mengekspor definisi tunggal,
jadi `rev__ZN12_GLOBAL__N_14s_vmE` **tidak ada di dynsym**
(TERAMATI nm; satu-satunya nama seedable-candidate yang
absen — 136 nama lain semua hadir). Akibatnya env-fetch
`NVThreadGetCurrentJNIEnv()` (L30) tidak bisa disemai
by-name. Jalur yang dipakai diag dan disarankan adapter
klaim: panggil `NVThreadInit(fakeVm)` per sisi (fungsi rev/
orig menulis salinannya sendiri) + `s_envKey=0` agar
key_create+Attach fake jalan deterministik. Perbaikan akar
(satukan storage `s_vm` di source rev) di luar slice ini —
keputusan integrator, mengubah source bukan adapter.
`globalVM` (InitOverlay, ditulis `JNI_OnLoad` L28) dan
`javaVM` L36 seedable normal.

## Adapter: kontrak `SeedSession`

Per sisi persis batch21 §4: `fakejni::Reset(specSama)` →
`Seed(resolver, side, entries)` → panggil target dengan
`fakejni::Env()` → `Dump()` dibandingkan verbatim +
return/memori/pending → `Restore()`. Resolver bebas
framework (`origBase` dari dladdr + `revNamed` dari
`Ctx::revNamedFn`) agar header teruji host. Sifat:

- **Fail-closed total**: semua baris di-resolve + token
  dibuat dulu; satu baris tak-seedable/tak-ter-resolve/kelas
  asing = **tidak ada slot ditulis**, `Report.firstRefusal`
  menyebut `TU global: sebab`.
- Receiver per grup (`globalThiz`, `warHttp`, `nvUtil`,
  `warService`, `warAdMob`, `rawData`, …) berbagi satu
  token; urutan alokasi mengikuti urutan entries sehingga
  ordinal log sama antar sisi bila entries sama. Token
  dibuat ulang per sesi (pointer sisi pertama tidak sah di
  sisi kedua, batch21 §4.4).
- Nilai lama tiap slot unik disimpan, `Restore()`/
  destruktor memulihkan persis (termasuk slot merged/shared
  yang ditulis beberapa baris).
- `kVm` menyemai `fakejni::Vm()`, `kEnv` menyemai
  `fakejni::Env()` (cache env L36), `kClass` token kelas
  kontrak, ID hasil intern diam (log hanya panggilan
  target, bukan setup).

## Case diagnostik (0 klaim, gerbang run pertama)

1. `fakejni_diag_inventory` — hitungan tabel (172/136/34/2,
   tanpa duplikat TU+global), base orig dladdr cocok
   `AND_IsMoviePlaying 0x32060C`, dan **tiap nama rev
   seedable ter-resolve di libdtrev ter-build** (bukan hanya
   nm 18 Des).
2. `fakejni_diag_seed_call` — 7 baris globalThiz+
   IsMoviePlaying di-seed kedua sisi, `NVThreadInit(fakeVm)`
   + `s_envKey=0`, `AND_IsMoviePlaying` 2 skenario
   (`int:7`, `int:0`): return = script, dump identik,
   flags 0, restore. Lalu `AND_MovieInit(env)` (46 lookup)
   + `jniWarService(env,clazz)`: dump lookup identik.
3. `fakejni_diag_onload` — `JNI_OnLoad(fakeVm)` kedua sisi:
   RegisterNatives 13+13, rc sama, dump identik (13 native
   + 5 GetMethodID activity). Sigaction target tetap di
   child fork case ini, tidak dipulihkan (child keluar).

Urutan run saat ADB pulih: grup `batch26` sesudah/di
samping diag batch25, sebelum case klaim JNI mana pun.
Gagal di inventory = nama rev berubah sejak 18 Des, tabel
wajib diperbarui dari nm build baru sebelum seeding apa pun
dipercaya. Lulus ketiganya **bukan** izin klaim: klaim
pertama tetap ≥2 skenario pengubah jalur, flags sama,
notes "fake-JNIEnv batch21 + script …", dan fungsi yang
esensinya perilaku Java asli tetap parsial (batch21 §2).

## Verifikasi host (TERAMATI)

- Smoke adapter host (`g++ -O2 -Wall -Wextra -Werror`,
  resolver simulasi: buffer orig 0x8C0000 + map slot rev,
  skrip di `/tmp` slice ini, tidak masuk repo): **PASS** —
  seed 136 baris kedua sisi (101 slot orig unik, 108 slot
  rev unik, 0 ditolak), `CallIntMethod
  WarMedia.IsMoviePlaying()I` lewat receiver+ID hasil seed
  = 7 sesuai script, dump kedua sisi identik
  (`recv=NvEventQueueActivity#1`, flags 0), restore persis
  semua slot, fail-closed L02 (34 ditolak, 0 slot tertulis),
  `s_vm` ditolak berlabel, resolver rev hilang (46 ditolak,
  0 tertulis).
- Smoke batch21 atas header promosi: **PASS**, dump dua
  Reset identik (termasuk BACKSPACE miss, nonvirtual 91,
  critical 222/223, RegisterNatives, Attach).
- Syntax host diag bersih; compile objek arm64 NDK
  26.2.11394342 (`aarch64-linux-android26-clang++ -O2 -fPIC
  -Wall -Wextra -Werror`) bersih, 3 simbol `dtcase_fakejni_*`
  terdefinisi.
- `gen_includes.py`: 3 case masuk `cases.inc` dengan
  `nsyms=0`; total symbols 26.454 tidak bergerak dari
  baseline batch24 (total cases saat itu ikut memuat slice
  batch26 paralel lain, tidak dikutip sebagai angka slice
  ini). `grep -c ,verified ledger/status-overrides.csv` =
  12.636 sebelum dan sesudah.

## BELUM TERBUKTI / terbuka

- Semua perilaku perangkat: orig/rev menerima env fake di
  fork child, seeding 101 slot orig (halaman .bss biasa,
  bukan GOT — tapi tetap belum pernah ditulis adapter),
  `NVThreadInit`+Attach fake di thread child, sigaction
  `JNI_OnLoad`, thread AudioTrack attach+loop.
- Keputusan fake-vs-ART menunggu D1/D2 batch17; bila ART
  jalan, inventaris ini tetap berguna untuk penyemaian
  stub-ART (global yang sama), tapi token/ID-nya diganti
  cache D0 — bukan dipakai apa adanya.
- WarGameService tetap tertutup: membuka 34 barisnya butuh
  kontrak karangan berlabel + keputusan kebijakan terpisah
  (batch17), bukan seeding diam-diam.
- Batas fake batch21 tidak berubah: hierarki kelas tidak
  dimodelkan, env per-thread bersama, local-ref leak tidak
  terdeteksi, UTF-16/direct-buffer trap tercatat.
- Hash lib inventaris `ab39a4ce…` vs target terkunci tetap
  terbuka; alamat orig tabel mengikuti lib yang benar-benar
  dipakai device-test.
