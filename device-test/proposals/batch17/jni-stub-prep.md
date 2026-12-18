# Persiapan host JNIEnv/Java stub — batch17

HEAD `cf875b9`, host saja (ADB mati, tidak ada perangkat, tidak ada
commit, tidak ada perubahan source/build/APK). Basis: `batch14/infra-cd.md`
§4. Deliverable: dokumen ini + draft Java di `java-stub-draft/`
(**tidak** masuk `device-test/src`, jadi `build_apk.sh` yang hanya
mengompilasi `find src -name '*.java'` tidak menyentuhnya).

**Status keseluruhan: BELUM TERBUKTI fork+ART.** Belum ada satu pun
bukti attach-di-fork, FindClass-di-child, atau panggilan stub dari
native orig/rev di perangkat. Yang TERAMATI di sini hanya inventaris
string/symbol lib + grep source + compile/smoke draft Java di host.

## Metode inventaris

1. `strings -a` lib samptest
   `app/src/main/jniLibs/arm64-v8a/libGTASA.so`
   (SHA-256 `ab39a4ce…`, 49.783.136 byte — **bukan** target terkunci
   `12527bfd…` di `docs/TARGET.md`; inventaris ini mengikuti file yang
   benar-benar dipakai device-test, selisih hash tetap keputusan
   terbuka Farhan, tidak diubah di sini).
2. Grep `source/` untuk `FindClass`/`GetMethodID`/`GetStaticMethodID`/
   `GetFieldID`/`GetStaticFieldID`/`RegisterNatives`/`Java_*`, termasuk
   jalur tidak langsung: slot vtable `JniFn<…>(env, 33/113)` (OpenAL
   AudioTrack), variabel `getMethodID` (L42 WarHttp), dan `MapKey(...)`
   (70 field `KEYCODE_*`).
3. Silang: tiap (kelas, nama, signature) dicek keberadaannya sebagai
   string utuh di lib.

## Ringkasan angka (TERAMATI)

| Kategori | Jumlah |
|---|---:|
| Kelas dicari via `FindClass` (string slash utuh di lib) | **15** |
| — kelas aplikasi (perlu stub Java) | 10 (+ `WarBase` hanya sebagai tipe = 11 stub) |
| — kelas framework (pakai kelas asli Android, tidak bisa/sengaja tidak di-stub) | 5 (`AudioTrack`, `KeyEvent`, `MotionEvent`, `ViewRoot`, `Thread`) |
| Lookup method/field unik (kelas+nama+signature) | **170** |
| — di kelas aplikasi | **85** (80 method + 5 field) |
| — di kelas framework | 85 (75 field statis + 10 method) |
| Rincian jenis | GetMethodID 87, GetStaticMethodID 3, GetFieldID 5, GetStaticFieldID 75 |
| `RegisterNatives` unik (native yang didaftarkan ke Java) | **16** (NvEventQueueActivity 13 + WarGamepad 1 + WarBilling 2) |
| Ekspor `Java_*` di dynsym | 5 (4 `extern "C"` + 1 mangled C++, lihat §5) |
| MethodID WarGameService tak pernah di-lookup | 31 + ctor (lihat §6) |

Per kelas aplikasi: WarMedia 48, NvEventQueueActivity 9, WarBilling 5,
WarHttp 5, NvUtil 5, WarGamepad 4, RawTexture 3 field, RawData 2 field,
WarService 2, WarAdMob 2. Framework: KeyEvent 71 field
(70 `KEYCODE_*` + `ACTION_UP`), AudioTrack 7, MotionEvent 4 field,
Thread 2, ViewRoot 1. Daftar lengkap 170 baris di Lampiran.

Catatan silang string: 11 nama pendek tidak ada sebagai string utuh
berdiri sendiri di lib (`finish`, `length`, `data`×2, `width`,
`height`, AudioTrack `play`/`pause`/`stop`/`release`/`write`) dan
signature field `I` juga tidak berdiri sendiri. INFERENSI: pointer
sufiks ke string lebih panjang (string merging compiler) atau nama
hasil inferensi penulis rev. **Sebelum klaim apa pun yang bergantung
pada nama-nama ini, verifikasi target pointer argumen GetMethodID di
disassembly orig.** Nama lain + semua signature method + 15 nama kelas
ada utuh di lib. `com/wardrumstudios/utils/WarBase` dan
`Landroid/view/ViewParent;` tidak ada utuh; yang ada hanya signature
`(Lcom/wardrumstudios/utils/WarBase;)V` dan
`(Landroid/view/ViewParent;Z)Z`.

## Kelas dan hierarki stub

Receiver menentukan hierarki. TERAMATI di source: method WarMedia (48),
WarBilling, WarGamepad, dan NvEventQueueActivity semuanya dipanggil
pada `s_event_globalThiz` yang sama (objek activity), sedangkan
GetMethodID-nya diambil dari kelas masing-masing. Agar
`Call*Method(receiver, methodID)` sah di ART, receiver harus instance
subkelas dari semua kelas itu. INFERENSI rantai (satu-satunya bentuk
pewarisan tunggal yang memenuhi): 

```
WarBase <- WarGamepad <- WarBilling <- WarMedia <- NvEventQueueActivity
                                                              (+ RawData, RawTexture)
WarHttp(WarBase)   WarService   WarAdMob   NvUtil (singleton getInstance)
```

Urutan rantai di antara WarGamepad/WarBilling/WarMedia tidak teramati;
urutan mana pun yang menempatkan ketiganya di atas activity memenuhi
kebutuhan JNI. Draft memakai urutan di atas. `NvEventQueueActivity`
sengaja **bukan** subclass `android.app.Activity` di draft: native
hanya butuh method-methodnya, dan ctor tanpa argumen harus bisa
dipanggil adapter (`NewObject`). `finish()V` jadi stub perekam biasa.

Receiver lain: WarService/WarAdMob dipanggil pada argumen kedua
`jniWarService`/`jniWarAdMob` (dinamai `clazz` di source, tapi dipakai
sebagai receiver instance) — INFERENSI kuat deklarasi Java aslinya
method instance, bukan static; draft mendeklarasikannya instance.
WarHttp receiver-nya objek hasil ctor sendiri; NvUtil receiver-nya
hasil `getInstance()`.

## Draft Java (`java-stub-draft/`, 10 file, compile host OK)

Struktur meniru package asli agar nanti tinggal disalin ke
`device-test/src/` atas keputusan koordinator:

- `com/wardrumstudios/utils/`: `WarBase`, `WarGamepad`, `WarBilling`,
  `WarMedia` (48 method), `WarHttp`, `WarService`, `WarAdMob`
- `com/nvidia/devtech/`: `NvEventQueueActivity` (9 method + inner
  `RawData{int length; byte[] data}`, `RawTexture{int width,height;
  byte[] data}`), `NvUtil` (5, termasuk static `getInstance`)
- `com/evilnathan/gtasareversed/test/stub/JniStubRecorder.java`:
  perekam + return skrip (di bawah)

Setiap method stub: catat panggilan, kembalikan nilai skrip atau
default deterministik. Default dipilih agar jalur sukses yang wajar
terambil (mis. `InitEGLAndGLES2`/`swapBuffers`/`makeCurrent`/
`unMakeCurrent`/`getSupportPauseResume`/`InitBilling`/
`IsCloudAvailable`/`isNetworkAvailable` = true; `GetDeviceType`=1;
`loadFile`/`loadTexture`/`HttpGetData` = byte `{1,2,3,4}`;
`GetScreenWidthInches`=5.0f; string penanda `"stub-…"`). Default ini
**pilihan kita, bukan perilaku Java asli** — notes klaim wajib
menyebutnya, dan skenario gagal/throw wajib jadi case terpisah
(§ Protokol A/B).

Method native dideklarasikan persis tabel RegisterNatives + ekspor
`Java_*`: NvEventQueueActivity 13 native + `jniNvAPKInit(Object)`,
WarGamepad `processTouchpadAsPointer(ViewParent,boolean)`, WarBilling
`notifyChange(String,int)` + `changeConnection(boolean)`, WarService
`jniWarService()`, WarAdMob `jniWarAdMob()`, WarMedia
`NativeNotifyNetworkChange(int)`.

Verifikasi host yang sudah jalan: `javac` (JDK17, android-35 jar)
bersih untuk 10 file; smoke host recorder+stub (script int, throw,
SPEC-ERROR, format log) lulus. Itu membuktikan draft Java konsisten
secara sintaks/tipe saja — **bukan** bukti JNI di perangkat.

## Perekam panggilan (desain)

`JniStubRecorder` (sudah di draft):

- Log per panggilan: `seq|Kelas.method(signature)|arg,arg[|THROW]`.
  Argumen diformat per nilai, bebas identitas: String dikutip+escape,
  `byte[]` sebagai `bytes[len]:hex16[..fnv=hash]`, angka/boolean apa
  adanya, objek lain hanya `<nama.kelas>` (tidak pernah
  identityHashCode). Dua sisi dengan argumen sama menghasilkan log
  identik byte-per-byte.
- Script return per kunci persis `Kelas.method(signature)`, antrean
  FIFO: `applySpec("WarMedia.IsMoviePlaying()I=int:7\n…=THROW")`
  (tipe `bool/int/float/str/bytes/THROW`). Baris spec rusak dicatat
  `SPEC-ERROR|…` di log agar typo menggagalkan case, bukan diam-diam
  jatuh ke default di kedua sisi.
- `reset()` mengosongkan log+script; adapter memanggil reset+applySpec
  yang sama sebelum **tiap** sisi, `dump()` sesudah tiap sisi,
  membandingkan kedua dump verbatim. Beda jumlah/urutan/argumen =
  gagal, tidak dinormalisasi diam-diam.
- Semua entry `synchronized` (native bisa memanggil dari thread lain).
- State recorder ada di heap JVM induk dan tersalin fork (COW):
  mutasi child tidak pernah sampai ke induk. Karena itu dump **wajib**
  dibaca di dalam child dan dikirim lewat pipe `RunForked` yang sudah
  ada, bukan dibaca induk sesudah `waitpid`.

Yang belum ada (kerja adapter native, bukan draft ini): jembatan
native untuk reset/applySpec/dump (cache class+methodID recorder
sebelum fork, panggil dari child), penyemaian receiver/global, dan
perbandingan log di framework. Exception dari stub: native yang
memeriksa `ExceptionCheck` akan melihatnya; yang tidak memeriksa akan
lanjut dengan exception pending — perilaku itu sendiri bagian dari
yang dibandingkan, dan adapter wajib `ExceptionClear` + catat sesudah
tiap sisi agar sisi berikutnya bersih.

## Ekspor `Java_*` dan RegisterNatives (TERAMATI)

Dynsym orig: `JNI_OnLoad`, `JNI_OnUnload`, `android_JNI_OnLoad`
(OpenAL), dan `Java_…_jniNvAPKInit`, `Java_…_jniWarService`,
`Java_…_jniWarAdMob`, `Java_…_NativeNotifyNetworkChange` sebagai
`extern "C"`. Kelima: `Java_com_wardrumstudios_utils_WarGameSerice_
notifyConflict` hanya ada sebagai simbol mangled C++
(`_Z58Java_…P7_JNIEnvP8_jobjectP11_jbyteArrayS4_`, typo "Serice" asli)
— Java tidak bisa me-resolve-nya by-name; quirk dipertahankan, stub
**tidak** mendeklarasikan `notifyConflict`. Case untuk fungsi itu
memanggil simbol langsung dengan env+byteArray buatan adapter.

RegisterNatives: `JNI_OnLoad` mendaftarkan 13 method ke
NvEventQueueActivity lalu GetMethodID 5 method activity dan memasang
`sigaction` untuk 7 sinyal (TERAMATI di rev L28) — memanggil
`JNI_OnLoad` orig/rev di proses induk mengubah handler sinyal harness;
jangan. Di child pun handler warisan fork + ART belum terbukti.
WarGamepadInit mendaftarkan 1, WarBillingInit 2. Pendaftaran sisi
kedua menimpa sisi pertama pada kelas stub yang sama: tabel
(nama,signature) yang didaftarkan harus ditangkap **di antara** kedua
sisi (mis. lewat recorder di sisi Java? RegisterNatives tidak lewat
Java) — desain adapter: panggil fungsi registrasi satu sisi, verifikasi
dengan memanggil method native-nya dari Java/adapter dan catat hasil,
baru sisi lain. Perbandingan "tabel terdaftar" murni butuh interposisi
RegisterNatives (fake env, § Alternatif) atau penerimaan bahwa bukti
registrasi = method native bisa dipanggil + berperilaku sama.

## WarGameService: kelas yang tidak dicari (temuan)

31 global methodID (`s_showSignInUI` … `s_setPopupView`) + ctor +
class global ada di L02, tapi: tidak ada string
`com/wardrumstudios/utils/WarGameService`, tidak ada nama method-nya
sebagai string di lib, `WarGameServiceInit` bare-ret, dan tidak ada
lookup di source rev. INFERENSI: jalur game-service Java memang mati/
tidak pernah diinisialisasi di build ini; `EnsureInitialized` akan
`NewObject(null-class, null-ctor, globalThiz)` bila dipanggil.
Konsekuensi: **tidak ada stub WarGameService** di draft. Case fungsi
L01/L02 yang menyentuh EnsureInitialized tidak dibuka oleh stub ini;
membukanya butuh penyemaian global methodID kedua sisi dengan ID dari
kelas stub karangan kita (nama/signature karangan, wajib dilabeli
KARANGAN di notes) — keputusan kebijakan terpisah, jangan dicampur
dengan klaim stub-kontrak-asli.

## Desain attach-di-fork diagnostik (BELUM TERBUKTI)

Keadaan loader kini (TERAMATI): `nativeRun(JNIEnv*)` di thread Java,
dlopen orig+rev, `RunForked` per case; JavaVM tidak disimpan, child
tidak attach. Rancangan bertahap, fail-closed di tiap tahap; tahap
berikut hanya jalan bila tahap sebelumnya lulus di perangkat:

- **D0 (induk, sebelum fork):** `env->GetJavaVM(&g_vm)`; cache global
  ref kelas recorder + methodID `reset/applySpec/dump`, dan global ref
  instance stub activity (receiver `globalThiz` masa depan) yang
  dibuat di thread Java. Tanpa ini child tidak punya pegangan sah ke
  kelas aplikasi (lihat jebakan classloader di D2).
- **D1 attach dasar:** child `g_vm->AttachCurrentThread(&env,nullptr)`,
  `NewStringUTF("diag")` + `GetStringUTFChars` round-trip,
  `ExceptionCheck`, `DetachCurrentThread`, `_exit(0)`; induk memeriksa
  JSON diagnostik dari pipe. Gagal/crash/timeout = fork+ART gugur,
  lanjut § Alternatif, jangan paksa.
- **D2 FindClass di child:** `FindClass("java/lang/String")` (framework,
  diperkirakan bisa) vs `FindClass("com/wardrumstudios/utils/WarMedia")`
  (aplikasi). Jebakan yang diantisipasi (INFERENSI dari aturan JNI):
  thread hasil AttachCurrentThread memakai system classloader, jadi
  FindClass kelas aplikasi **gagal** walau stub ada di APK, karena
  kode orig/rev memanggil FindClass sendiri di fungsi init-nya.
  Diagnostik ini menentukan strategi penyemaian (§ berikutnya).
  Exception `NoClassDefFoundError` harus dibersihkan dan dilaporkan,
  bukan ditelan.
- **D3 recorder lintas fork:** child panggil reset/applySpec/dump
  recorder lewat cache D0, dump harus kembali lewat pipe persis.
  Membuktikan heap salinan fork + global ref warisan bisa dipakai
  dari thread attach child. BELUM TERBUKTI sampai jalan.
- **D4 lookup+call stub satu sisi:** GetMethodID pada kelas stub dari
  cache D0 (bukan FindClass), NewObject activity stub, panggil
  `IsMoviePlaying()I` dengan script `int:7`, hasil + log cocok.
- **D5 init lookup orig vs rev:** jalankan fungsi init-lookup murni
  tiap sisi di child terpisah (atau reset global di antara):
  `AND_MovieInit` (46 lookup), `WarBillingInit`, `WarGamepadInit`,
  `WarHttpInit`, `NvUtilInit`, `jniWarService`, `jniWarAdMob`.
  Bandingkan: semua methodID non-null, exception kosong, dan panggilan
  lanjutan ke stub menghasilkan log identik. **Jangan** jalankan
  `NVEventJNIInit` utuh (spawn thread main-loop + WarBillingInit +
  AND_MovieInit + NvUtilInit sekaligus) atau `JNI_OnLoad` (sigaction)
  sebagai diagnostik pertama.
- **D6 env internal:** fungsi yang mengambil env sendiri lewat
  `NVThreadGetCurrentJNIEnv()` butuh `s_vm` tersemai: panggil
  `NVThreadInit(g_vm)` tiap sisi (orig via alamat ledger, rev via
  `rev_…`) di child sebelum case; verifikasi AttachCurrentThread
  internalnya tidak mengembalikan null (log "could not find JVM").
  OpenAL mengambil VM lewat `GetJavaVM()` (global L28, diisi
  `JNI_OnLoad`) — tanpa JNI_OnLoad, jalur AudioTrack butuh penyemaian
  global itu atau dikecualikan dari gelombang pertama.
- **D7 exception + detach bersih:** script THROW pada satu method,
  pastikan sisi yang memeriksa ExceptionCheck berperilaku sama,
  adapter membersihkan exception, detach, exit code/pipe bersih,
  case berikutnya (fork baru) tidak terpengaruh.

Strategi penyemaian bila D2 gagal (diperkirakan): adapter menyemai
global methodID/class/receiver kedua sisi dari cache D0 — orig lewat
alamat ledger (`base+addr`, pola OrigSymAt yang sudah ada), rev lewat
simbol `rev_…`/globalize — **melewati** fungsi init yang memanggil
FindClass, atau menjalankan fungsi init di induk sebelum fork
(terbatas: RegisterNatives menimpa, state global induk ikut tersalin
ke semua child, sigaction/thread terlarang). Pilihan di antara
keduanya keputusan koordinator sesudah hasil D1–D3; inventaris global
per TU untuk penyemaian belum dibuat di batch ini.

## Protokol A/B dengan stub (anti-gelembung)

1. Lingkungan identik: script sama, reset sebelum tiap sisi, receiver
   stub dibuat ulang per sisi (jangan pakai ulang objek yang sudah
   dimutasi sisi pertama), byte[]/String argumen dibuat ulang per sisi.
2. Klaim hanya bila seluruh efek dibandingkan: return + memori ditulis
   + dump recorder verbatim + keadaan exception sesudah panggilan.
3. Minimal dua skenario per fungsi yang bergantung return stub:
   default/sukses + satu skenario script berbeda (nilai lain atau
   THROW) yang mengubah jalur; hasil kedua sisi harus berubah sama.
4. Notes klaim wajib menyebut: "Java stub batch17 + script <ringkas> +
   attach-di-fork" dan default yang dipakai. Lulus membuktikan
   kesetaraan orig↔rev terhadap kontrak stub, bukan terhadap Java
   asli game.
5. Fungsi yang esensinya perilaku Java asli (billing nyata, iklan,
   movie, HTTP) tetap parsial: yang terverifikasi hanya logika native
   di sekitar panggilan.

Estimasi terbuka tetap 30–90 dari infra-cd §4 (LIB game service
sebagian besar ternyata mati menurut § WarGameService, jadi ujung
bawah lebih masuk akal — INFERENSI, bukan hitungan per baris).

## Alternatif bila fork+ART gagal

- **Tanpa fork khusus grup JNI:** case jalan di proses induk; isolasi
  crash hilang, dinyatakan eksplisit per klaim.
- **Exec ulang proses anak** (bukan fork): JVM/ART bersih, tapi butuh
  entry Java/native baru dan pemuatan ulang kedua DSO per case.
- **Fake JNIEnv/JavaVM vtable:** adapter menyemai `s_vm` (NVThreadInit)
  dan argumen env dengan vtable karangan yang mencatat semua panggilan
  JNI (FindClass/GetMethodID/Call*/RegisterNatives/NewStringUTF/…)
  dan menjawab dari tabel script yang sama. Menghindari ART sama
  sekali, perekaman paling lengkap (termasuk tabel RegisterNatives),
  tapi objek Java jadi token karangan: kode yang mengharapkan jobject
  asli (field RawData, array, string) harus dilayani fake secara
  konsisten, dan kesetaraan yang dibuktikan adalah terhadap kontrak
  JNI karangan. Ini fallback terkuat bila D1/D2 gugur; desain rinci
  belum dibuat.

## Belum terbukti / terbuka

- BELUM TERBUKTI: attach di fork child, pemakaian global ref warisan,
  FindClass kelas aplikasi dari thread attach, detach sebelum _exit,
  interaksi sigaction JNI_OnLoad dengan harness.
- BELUM TERBUKTI: `android/view/ViewRoot.setProcessPositionEvents(Z)V`
  bisa di-lookup di Android modern (hidden API), ctor AudioTrack
  `(IIIIII)V` masih bisa dipanggil, hierarki rantai War* persisnya.
- 11 nama pendek (§ Ringkasan) belum diverifikasi target pointernya
  di disassembly.
- Inventaris global methodID/receiver per TU untuk penyemaian belum
  dibuat; adapter native recorder belum ditulis; stub belum masuk
  APK (sengaja).
- Hash lib inventaris `ab39a4ce…` vs target terkunci `12527bfd…`
  belum diputuskan.

## Lampiran: inventaris lengkap 170 lookup

### Kelas aplikasi (85) — dicakup draft stub

| Kelas | Jenis | Nama | Signature | Sumber |
|---|---|---|---|---|
| `com/nvidia/devtech/NvEventQueueActivity` | GetMethodID | `InitEGLAndGLES2` | `(I)Z` | library/nv_libs/L28NvEventQuat.cpp:390 |
| `com/nvidia/devtech/NvEventQueueActivity` | GetMethodID | `finish` | `()V` | library/nv_libs/L28NvEventQuat.cpp:392 |
| `com/nvidia/devtech/NvEventQueueActivity` | GetMethodID | `getOrientation` | `()I` | library/nv_libs/L28NvEventQuat.cpp:544 |
| `com/nvidia/devtech/NvEventQueueActivity` | GetMethodID | `getSupportPauseResume` | `()Z` | library/nv_libs/L28NvEventQuat.cpp:613 |
| `com/nvidia/devtech/NvEventQueueActivity` | GetMethodID | `loadFile` | `(Ljava/lang/String;)Lcom/nvidia/devtech/NvEventQueueActivity$RawData;` | library/nv_libs/L28NvEventQuat.cpp:523 |
| `com/nvidia/devtech/NvEventQueueActivity` | GetMethodID | `loadTexture` | `(Ljava/lang/String;)Lcom/nvidia/devtech/NvEventQueueActivity$RawTexture;` | library/nv_libs/L28NvEventQuat.cpp:534 |
| `com/nvidia/devtech/NvEventQueueActivity` | GetMethodID | `makeCurrent` | `()Z` | library/nv_libs/L28NvEventQuat.cpp:395 |
| `com/nvidia/devtech/NvEventQueueActivity` | GetMethodID | `swapBuffers` | `()Z` | library/nv_libs/L28NvEventQuat.cpp:393 |
| `com/nvidia/devtech/NvEventQueueActivity` | GetMethodID | `unMakeCurrent` | `()Z` | library/nv_libs/L28NvEventQuat.cpp:397 |
| `com/nvidia/devtech/NvEventQueueActivity$RawData` | GetFieldID | `data` | `[B` | library/nv_libs/L28NvEventQuat.cpp:531 |
| `com/nvidia/devtech/NvEventQueueActivity$RawData` | GetFieldID | `length` | `I` | library/nv_libs/L28NvEventQuat.cpp:530 |
| `com/nvidia/devtech/NvEventQueueActivity$RawTexture` | GetFieldID | `data` | `[B` | library/nv_libs/L28NvEventQuat.cpp:542 |
| `com/nvidia/devtech/NvEventQueueActivity$RawTexture` | GetFieldID | `height` | `I` | library/nv_libs/L28NvEventQuat.cpp:541 |
| `com/nvidia/devtech/NvEventQueueActivity$RawTexture` | GetFieldID | `width` | `I` | library/nv_libs/L28NvEventQuat.cpp:540 |
| `com/nvidia/devtech/NvUtil` | GetMethodID | `getAppLocalValue` | `(Ljava/lang/String;)Ljava/lang/String;` | library/nv_libs/L30NvMisc.cpp:156 |
| `com/nvidia/devtech/NvUtil` | GetMethodID | `getParameter` | `(Ljava/lang/String;)Ljava/lang/String;` | library/nv_libs/L30NvMisc.cpp:161 |
| `com/nvidia/devtech/NvUtil` | GetMethodID | `hasAppLocalValue` | `(Ljava/lang/String;)Z` | library/nv_libs/L30NvMisc.cpp:154 |
| `com/nvidia/devtech/NvUtil` | GetMethodID | `setAppLocalValue` | `(Ljava/lang/String;Ljava/lang/String;)V` | library/nv_libs/L30NvMisc.cpp:158 |
| `com/nvidia/devtech/NvUtil` | GetStaticMethodID | `getInstance` | `()Lcom/nvidia/devtech/NvUtil;` | library/nv_libs/L30NvMisc.cpp:163 |
| `com/wardrumstudios/utils/WarAdMob` | GetMethodID | `GetAdState` | `(I)I` | library/os_android/L40AndMainService.cpp:565 |
| `com/wardrumstudios/utils/WarAdMob` | GetMethodID | `ShowAdPopup` | `()V` | library/os_android/L40AndMainService.cpp:564 |
| `com/wardrumstudios/utils/WarBilling` | GetMethodID | `AddSKU` | `(Ljava/lang/String;)V` | library/os_android/L41AndSystemInput.cpp:545 |
| `com/wardrumstudios/utils/WarBilling` | GetMethodID | `InitBilling` | `()Z` | library/os_android/L41AndSystemInput.cpp:546 |
| `com/wardrumstudios/utils/WarBilling` | GetMethodID | `LocalizedPrice` | `(Ljava/lang/String;)Ljava/lang/String;` | library/os_android/L41AndSystemInput.cpp:548 |
| `com/wardrumstudios/utils/WarBilling` | GetMethodID | `RequestPurchase` | `(Ljava/lang/String;)Z` | library/os_android/L41AndSystemInput.cpp:547 |
| `com/wardrumstudios/utils/WarBilling` | GetMethodID | `SetBillingKey` | `(Ljava/lang/String;)V` | library/os_android/L41AndSystemInput.cpp:550 |
| `com/wardrumstudios/utils/WarGamepad` | GetMethodID | `GetGamepadAxis` | `(II)F` | library/nv_libs/L28NvEventQuat.cpp:575, library/os_android/L41AndSystemInput.cpp:506 |
| `com/wardrumstudios/utils/WarGamepad` | GetMethodID | `GetGamepadButtons` | `(I)I` | library/nv_libs/L28NvEventQuat.cpp:572, library/os_android/L41AndSystemInput.cpp:505 |
| `com/wardrumstudios/utils/WarGamepad` | GetMethodID | `GetGamepadTrack` | `(III)I` | library/nv_libs/L28NvEventQuat.cpp:576, library/os_android/L41AndSystemInput.cpp:507 |
| `com/wardrumstudios/utils/WarGamepad` | GetMethodID | `GetGamepadType` | `(I)I` | library/nv_libs/L28NvEventQuat.cpp:571, library/os_android/L41AndSystemInput.cpp:504 |
| `com/wardrumstudios/utils/WarHttp` | GetMethodID | `<init>` | `(Lcom/wardrumstudios/utils/WarBase;)V` | library/nv_libs/L28NvEventQuat.cpp:593, L42 dup |
| `com/wardrumstudios/utils/WarHttp` | GetMethodID | `AddHttpGetLineFeeds` | `(Z)V` | library/nv_libs/L28NvEventQuat.cpp:604 |
| `com/wardrumstudios/utils/WarHttp` | GetMethodID | `HttpGet` | `(Ljava/lang/String;)Ljava/lang/String;` | library/nv_libs/L28NvEventQuat.cpp:596 |
| `com/wardrumstudios/utils/WarHttp` | GetMethodID | `HttpGetData` | `(Ljava/lang/String;)[B` | library/nv_libs/L28NvEventQuat.cpp:601 |
| `com/wardrumstudios/utils/WarHttp` | GetMethodID | `HttpPost` | `(Ljava/lang/String;)Ljava/lang/String;` | library/nv_libs/L28NvEventQuat.cpp:598 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `ConvertToBitmap` | `([BI)Z` | library/war_media/L46WarMedia.cpp:462 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `CreateTextBox` | `(IIIII)V` | library/war_media/L46WarMedia.cpp:460 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `DeleteFile` | `(Ljava/lang/String;)Z` | library/war_media/L46WarMedia.cpp:383 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `FileGetArchiveName` | `(I)Ljava/lang/String;` | library/war_media/L46WarMedia.cpp:398 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `FileRename` | `(Ljava/lang/String;Ljava/lang/String;I)Z` | library/war_media/L46WarMedia.cpp:385 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `GetAndroidBuildinfo` | `(I)Ljava/lang/String;` | library/war_media/L46WarMedia.cpp:394 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `GetAppId` | `()Ljava/lang/String;` | library/war_media/L46WarMedia.cpp:442 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `GetAvailableMemory` | `()I` | library/war_media/L46WarMedia.cpp:439 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `GetDeviceInfo` | `(I)I` | library/war_media/L46WarMedia.cpp:393 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `GetDeviceLocale` | `()I` | library/war_media/L46WarMedia.cpp:389 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `GetDeviceType` | `()I` | library/war_media/L46WarMedia.cpp:391 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `GetLowThreshhold` | `()I` | library/war_media/L46WarMedia.cpp:437 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `GetScreenWidthInches` | `()F` | library/war_media/L46WarMedia.cpp:441 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `GetSpecialBuildType` | `()I` | library/war_media/L46WarMedia.cpp:425 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `GetTotalMemory` | `()I` | library/war_media/L46WarMedia.cpp:435 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `IsAppInstalled` | `(Ljava/lang/String;)Z` | library/war_media/L46WarMedia.cpp:400 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `IsCloudAvailable` | `()Z` | library/war_media/L46WarMedia.cpp:411 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `IsKeyboardShown` | `()Z` | library/nv_libs/L28NvEventQuat.cpp:586, library/os_android/L41AndSystemInput.cpp:216 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `IsMoviePlaying` | `()I` | library/war_media/L46WarMedia.cpp:382 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `LoadAllGamesFromCloud` | `()V` | library/war_media/L46WarMedia.cpp:405 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `LoadGameFromCloud` | `(I[B)Ljava/lang/String;` | library/war_media/L46WarMedia.cpp:406 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `MovieClearText` | `(Z)V` | library/war_media/L46WarMedia.cpp:421 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `MovieDisplayText` | `(Z)V` | library/war_media/L46WarMedia.cpp:419 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `MovieKeepAspectRatio` | `(Z)V` | library/war_media/L46WarMedia.cpp:415 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `MovieSetSkippable` | `(Z)V` | library/war_media/L46WarMedia.cpp:380 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `MovieSetText` | `(Ljava/lang/String;ZZ)V` | library/war_media/L46WarMedia.cpp:416 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `MovieSetTextScale` | `(I)V` | library/war_media/L46WarMedia.cpp:423 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `NewCloudSaveAvailable` | `(I)Z` | library/war_media/L46WarMedia.cpp:413 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `OBFU_GetDeviceID` | `()Ljava/lang/String;` | library/war_media/L46WarMedia.cpp:396 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `OpenLink` | `(Ljava/lang/String;)V` | library/war_media/L46WarMedia.cpp:402 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `PlayMovie` | `(Ljava/lang/String;F)V` | library/war_media/L46WarMedia.cpp:371 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `PlayMovieInFile` | `(Ljava/lang/String;FII)V` | library/war_media/L46WarMedia.cpp:373 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `PlayMovieInWindow` | `(Ljava/lang/String;IIIIFIIIZ)V` | library/war_media/L46WarMedia.cpp:375 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `SaveGameToCloud` | `(I[BI)V` | library/war_media/L46WarMedia.cpp:409 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `ScreenSetWakeLock` | `(Z)V` | library/war_media/L46WarMedia.cpp:445 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `SendStatEvent` | `(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Z)V` | library/war_media/L46WarMedia.cpp:428 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `SendStatEvent` | `(Ljava/lang/String;Z)V` | library/war_media/L46WarMedia.cpp:426 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `SendTimedStatEventEnd` | `(Ljava/lang/String;)V` | library/war_media/L46WarMedia.cpp:432 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `ServiceAppCommand` | `(Ljava/lang/String;Ljava/lang/String;)Z` | library/war_media/L46WarMedia.cpp:446 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `ServiceAppCommandInt` | `(Ljava/lang/String;I)Z` | library/war_media/L46WarMedia.cpp:452 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `ServiceAppCommandValue` | `(Ljava/lang/String;Ljava/lang/String;)I` | library/war_media/L46WarMedia.cpp:449 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `ShowKeyboard` | `(I)V` | library/nv_libs/L28NvEventQuat.cpp:584, library/os_android/L41AndSystemInput.cpp:215 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `StopMovie` | `()V` | library/war_media/L46WarMedia.cpp:378 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `VibratePhone` | `(I)V` | library/war_media/L46WarMedia.cpp:464 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `VibratePhoneEffect` | `(I)V` | library/war_media/L46WarMedia.cpp:466 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `isNetworkAvailable` | `()Z` | library/war_media/L46WarMedia.cpp:455 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `isTV` | `()Z` | library/war_media/L46WarMedia.cpp:458 |
| `com/wardrumstudios/utils/WarMedia` | GetMethodID | `isWiFiAvailable` | `()Z` | library/war_media/L46WarMedia.cpp:457 |
| `com/wardrumstudios/utils/WarService` | GetMethodID | `LocalPushNotification` | `(ILjava/lang/String;Ljava/lang/String;)V` | library/os_android/L40AndMainService.cpp:552 |
| `com/wardrumstudios/utils/WarService` | GetMethodID | `LocalPushNotificationCancel` | `()V` | library/os_android/L40AndMainService.cpp:555 |

### Kelas framework (85) — kelas asli Android, tanpa stub

| Kelas | Jenis | Nama | Signature | Sumber |
|---|---|---|---|---|
| `android/media/AudioTrack` | GetMethodID | `<init>` | `(IIIIII)V` | L36 |
| `android/media/AudioTrack` | GetMethodID | `pause` | `()V` | L36 |
| `android/media/AudioTrack` | GetMethodID | `play` | `()V` | L36 |
| `android/media/AudioTrack` | GetMethodID | `release` | `()V` | L36 |
| `android/media/AudioTrack` | GetMethodID | `stop` | `()V` | L36 |
| `android/media/AudioTrack` | GetMethodID | `write` | `([BII)I` | L36 |
| `android/media/AudioTrack` | GetStaticMethodID | `getMinBufferSize` | `(III)I` | L36 |
| `android/view/KeyEvent` | GetStaticFieldID | `ACTION_UP` | `I` | library/nv_libs/L28NvEventQuat.cpp:719 |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_0` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_1` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_2` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_3` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_4` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_5` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_6` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_7` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_8` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_9` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_A` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_ALT_LEFT` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_ALT_RIGHT` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_APOSTROPHE` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_AT` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_B` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_BACK` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_BACKSLASH` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_BACKSPACE` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_C` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_CAPS_LOCK` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_COMMA` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_D` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_DEL` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_DPAD_CENTER` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_DPAD_DOWN` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_DPAD_LEFT` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_DPAD_RIGHT` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_DPAD_UP` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_E` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_ENDCALL` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_ENTER` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_EQUALS` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_F` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_G` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_GRAVE` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_H` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_HOME` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_I` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_J` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_K` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_L` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_LEFT_BRACKET` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_M` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_MENU` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_MINUS` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_N` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_NUM` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_O` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_P` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_PERIOD` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_PLUS` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_Q` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_R` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_RIGHT_BRACKET` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_S` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_SEMICOLON` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_SHIFT_LEFT` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_SHIFT_RIGHT` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_SLASH` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_SPACE` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_STAR` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_T` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_TAB` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_U` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_V` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_W` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_X` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_Y` | `I` | MapKey |
| `android/view/KeyEvent` | GetStaticFieldID | `KEYCODE_Z` | `I` | MapKey |
| `android/view/MotionEvent` | GetStaticFieldID | `ACTION_CANCEL` | `I` | library/nv_libs/L28NvEventQuat.cpp:669 |
| `android/view/MotionEvent` | GetStaticFieldID | `ACTION_DOWN` | `I` | library/nv_libs/L28NvEventQuat.cpp:643, library/nv_libs/L28NvEventQuat.cpp:665 |
| `android/view/MotionEvent` | GetStaticFieldID | `ACTION_POINTER_ID_MASK` | `I` | library/nv_libs/L28NvEventQuat.cpp:670 |
| `android/view/MotionEvent` | GetStaticFieldID | `ACTION_UP` | `I` | library/nv_libs/L28NvEventQuat.cpp:645, library/nv_libs/L28NvEventQuat.cpp:667 |
| `android/view/ViewRoot` | GetMethodID | `setProcessPositionEvents` | `(Z)V` | library/os_android/L41AndSystemInput.cpp:514 |
| `java/lang/Thread` | GetMethodID | `setName` | `(Ljava/lang/String;)V` | library/nv_libs/L30NvMisc.cpp:73 |
| `java/lang/Thread` | GetStaticMethodID | `currentThread` | `()Ljava/lang/Thread;` | library/nv_libs/L30NvMisc.cpp:71 |
