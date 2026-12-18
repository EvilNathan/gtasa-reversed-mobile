# Fake-JNIEnv vtable + verifikasi 11 nama pendek JNI — batch21

HEAD `f917381`, host saja (ADB mati, tidak ada perangkat, tidak ada
commit, tidak ada perubahan source/build/APK). Antrean9
`batch19/next-queue.md`; basis `batch17/jni-stub-prep.md`
§Alternatif. Deliverable: dokumen ini + `fake_jnienv_draft.h` +
`fake_jnienv_static_fields.inc` + `fake-jnienv-smoke.cpp`
(semuanya di `proposals/batch21/`, tidak masuk build/APK).

**Status: desain + draft teruji host. BELUM TERBUKTI di perangkat.**
Fake ini fallback bila diagnostik attach-di-fork batch17 (D1/D2)
gugur; ia tidak menggantikan bukti ART dan tidak menaikkan
`verified` apa pun sendirian.

## 1. Verifikasi 11 nama pendek (TERAMATI, disassembly orig)

Metode: `llvm-objdump` (NDK 26) pada lib samptest
`ab39a4ce…` (file yang sama dengan inventaris batch17; selisih hash
vs target terkunci `12527bfd…` tetap keputusan terbuka, tidak
diubah), resolusi `adrp`+`add` ke alamat string, baca byte host
string-nya. Semua 11 nama **persis seperti di source rev** dan
semuanya pointer sufiks ke string lebih panjang (string merging),
sesuai INFERENSI batch17 — sekarang TERAMATI per situs:

| Nama | Situs lookup | Slot | Signature | Alamat string | Host string (sufiks dari) |
|---|---|---|---|---|---|
| `finish` | `JNI_OnLoad` 0x327F2C, `blr` 0x328074 | 33 GetMethodID | `()V` @0x736799 | 0x75900E | `CLIMB_Stand_finish` @0x759002 |
| `length` | `NVEventJNIInit` 0x3281D0, `blr` 0x329EA8 | 94 GetFieldID | `I` @0x7381F1 | 0x715EAB | `Invalid IHDR length` @0x715E9E |
| `data` (RawData) | idem, `blr` 0x329EDC | 94 | `[B` @0x738743 | 0x715AB2 | `Invalid IHDR data` @0x715AA5 |
| `width` | idem, `blr` 0x329F60 | 94 | `I` (x23 sama) | 0x7175DC | `Invalid sCAL width` @0x7175CF |
| `height` | idem, `blr` 0x329F88 | 94 | `I` (x23 sama) | 0x7175EF | `Invalid sCAL height` @0x7175E2 |
| `data` (RawTexture) | idem, `mov x2,x24` 0x329FA0, `blr` 0x329FAC | 94 | `[B` (x25 sama) | 0x715AB2 (pointer sama) | idem RawData |
| `play` | `android_open_playback` 0x31A024, `blr` 0x31A184 | 33 | `()V` @0x736799 (x21 bersama) | 0x73E5BD | `Replay` @0x73E5BB |
| `pause` | idem, `blr` 0x31A1B0 | 33 | `()V` | 0x738D9D | `java unblocking from native handling pause` @0x738D78 |
| `stop` | idem, `blr` 0x31A1DC | 33 | `()V` | 0x758B42 | `run_stop` @0x758B3E |
| `release` | idem, `blr` 0x31A208 | 33 | `()V` | 0x73CD3D | `crane_release` @0x73CD37 |
| `write` | idem, `blr` 0x31A238 | 33 | `([BII)I` @0x73679D | 0x7180A9 | `no rows for png_write_image to write` @0x71808A |

Bonus: signature field `I` juga sufiks (`()I` @0x7381EF, dipakai
70× MapKey + field Raw*), konsisten catatan batch17. Kesimpulan:
tidak ada nama karangan di 11 ini; stub Java batch17 dan kontrak
fake di bawah boleh memakai nama-nama itu apa adanya.

### Temuan sampingan TERAMATI (relevan ke desain fake)

1. **AudioTrack dipanggil nonvirtual.** `thread_function`
   0x31A3E8 memanggil slot **91** (`CallNonvirtualVoidMethod`,
   `ldr [x9,#0x2d8]` 0x31A604, argumen x2=`cAudioTrack` jclass,
   x3=methodID) untuk play/pause/stop/release dan slot **79**
   (`CallNonvirtualIntMethod`, 0x31A724) untuk `write`. Komentar
   L36 melabeli 91/79 sebagai CallVoid/CallInt — indeksnya benar,
   labelnya salah; perilaku rev sama dengan orig karena indeks
   yang dipakai. Fake wajib melayani slot nonvirtual dengan
   argumen kelas ekstra, bukan hanya Call* biasa.
2. **Array AudioTrack lewat critical.** Slot **222/223**
   (`Get/ReleasePrimitiveArrayCritical`, 0x31A6C8/0x31A6FC),
   bukan GetByteArrayElements (184) seperti label komentar L36.
3. **`KEYCODE_BACKSPACE` bukan field KeyEvent asli.** Dari 75
   lookup statis batch17, 74 ada di `android-35/android.jar`
   (`javap -constants`), `KEYCODE_BACKSPACE` tidak ada. Jadi di
   ART asli GetStaticFieldID-nya miss + `NoSuchFieldError`, dan
   `MapKey` (L28:422) memang membersihkan exception lalu return.
   Fake memodelkan miss ini persis (lihat §3); stub-ART batch17
   akan mengalaminya apa adanya. Nilai 74 field lain diambil dari
   android.jar, bukan karangan (`fake_jnienv_static_fields.inc`);
   termasuk `ACTION_POINTER_ID_MASK=65280` (>255, quirk MapKey
   `code<=255` relevan bila jalur MotionEvent serupa).

## 2. Kapan fake dipakai (keputusan, bukan default)

Urutan tetap batch17: D1 attach-di-fork → D2 FindClass → stub ART.
Fake hanya bila D1/D2 gugur, atau untuk case yang esensinya tabel
`RegisterNatives` (fake menangkap tabel persis; ART tidak).
Konsekuensi klaim: lulus fake = kesetaraan orig↔rev terhadap
**kontrak JNI karangan yang terdokumentasi di sini**, lebih lemah
dari stub ART (yang membuktikan lookup/call sah di ART) dan jauh
lebih lemah dari Java asli. Notes klaim wajib menyebut
"fake-JNIEnv batch21 + script <ringkas>". Fungsi yang esensinya
perilaku Java asli tetap parsial, sama seperti batch17 §Protokol.

Keuntungan fake yang nyata: tidak butuh attach/classloader/heap
JVM di fork child; jalan di child `RunForked` yang sudah ada;
perekaman total termasuk RegisterNatives dan lookup miss;
deterministik penuh (ordinal, bukan alamat).

## 3. Desain (`fake_jnienv_draft.h`, header-only)

- **ABI persis jni.h**: `FakeEnv{functions}` → array 233 slot
  (4 reserved + 229), `FakeVm` → 8 slot (3 reserved +
  Destroy/Attach/Detach/GetEnv/AttachAsDaemon). Orig/rev hanya
  membaca `functions[slot]` lalu `blr`; adapter meng-cast
  `fakejni::Env()` ke `JNIEnv*`, `Vm()` ke `JavaVM*`. Tanpa
  `#include <jni.h>` agar syntax-check host mandiri.
- **Cakupan slot**: semua yang dipakai source rev (inventaris
  grep batch21: GetMethodID 75, DeleteLocalRef 53, NewStringUTF
  47, CallVoid 44, CallBoolean 25, FindClass 17, CallInt 14,
  CallObject 13, string/array/field/exception/RegisterNatives,
  plus indeks mentah L36 4/5/6/19/20/21/22/28/33/79/91/113/129/
  176/222/223) dilayani; Call* semua tipe return + varian V/A,
  static Object/Boolean/Int/Void, nonvirtual Object/Int/Void.
  Slot lain = **trap tercatat**: log `UNKNOWN-SLOT|n`, flag,
  return null — tidak pernah meneruskan ke ART (jalur tak
  terekam = klaim batal, pola gl_recorder).
- **Token objek**: `jobject/jclass/jstring/array` = pointer ke
  `Ref{Obj*}` karangan; orig/rev tidak pernah men-deref jobject
  (semua akses lewat slot JNI — TERAMATI inventaris), jadi token
  opak cukup. `jmethodID/jfieldID` di-intern per
  (kelas,nama,sig,static,field): lookup ulang = pointer sama
  dalam satu sisi. Ordinal alokasi deterministik per `Reset`
  masuk log (`WarMedia#2`), alamat tidak pernah masuk log.
- **Log**: `seq|Slot|Kelas.method(sig)|recv=…|arg,…|->hasil`,
  argumen diformat per nilai (string dikutip, byte[] hex16+fnv,
  objek `Kelas#ordinal`) — format sekeluarga recorder batch17
  agar perbandingan verbatim dua sisi berlaku sama.
- **Script**: format spec recorder batch17 persis
  (`Kelas.method(sig)=bool:/int:/float:/str:/bytes:/THROW/null`,
  antrean FIFO, baris rusak = `SPEC-ERROR` + flag), ditambah
  `miss:Kelas.method(sig)=1` untuk memaksa lookup miss.
  Antrean habis = flag `SCRIPT-EXHAUST` + default (bukan diam).
  Default = cermin default stub Java batch17 (InitEGL/swap/
  makeCurrent/…=true, GetDeviceType=1, getMinBufferSize=4096,
  byte `{1,2,3,4}`, GetScreenWidthInches=5.0, string `stub-…`,
  RawData{length=4,data}, RawTexture{2,2,data}).
- **Lookup**: FindClass hanya 15 kelas batch17 + String/Object/
  Throwable/Class; di luar itu miss + `NoClassDefFoundError`
  pending (model ART + flag). Get*ID menerima nama apa pun pada
  kelas dikenal — typo nama tetap tertangkap karena nama masuk
  log dan dibandingkan verbatim — kecuali field statis di luar
  tabel 74 (miss + `NoSuchFieldError`, termasuk BACKSPACE) dan
  miss script. GetStaticIntField mengembalikan nilai Android
  asli dari tabel.
- **Exception**: satu pending string; THROW script, Throw/
  ThrowNew, dan lookup miss mengisinya; `ExceptionCheck/
  Occurred/Describe/Clear` berperilaku baku; panggilan lain saat
  pending dicatat `PENDING-CALL` + flag tapi tetap jalan
  (perilaku itu sendiri yang dibandingkan). Dump akhir memuat
  `flags` + pending; adapter wajib menuntut flags sama kedua
  sisi dan pending sesuai skenario.
- **String/array**: NewStringUTF/GetStringUTFChars round-trip
  nyata; array byte/int/bool/float/object dengan region +
  elements/critical model checkout-copy (Release mode 0/COMMIT
  salin balik, ABORT buang — kontrak JNI persis, termasuk
  jalur critical AudioTrack).
- **RegisterNatives**: tabel (kelas,nama,sig) masuk log; pointer
  fn disimpan di `Natives()` untuk dipanggil adapter per sisi,
  tidak masuk log (beda orig/rev). Ini menutup lubang batch17
  "tabel terdaftar murni butuh interposisi".
- **JavaVM/thread**: Attach mengembalikan env bersama yang sama
  (semua slot ber-mutex; thread ordinal t0/t1… di log, flag
  MultiThread sebagai info). GetEnv menghormati attached per
  thread + versi. Env per-thread terpisah tidak dimodelkan —
  kode yang menyimpan env thread lain dan memakainya lintas
  thread tidak akan tertangkap fake (di ART itu UB); dicatat
  sebagai batas, bukan disembunyikan.
- **Ref**: Delete*Ref menandai ref mati; pakai sesudahnya =
  `DELETED-USE` + flag. Local frame tidak benar-benar
  membebaskan (token tetap hidup sampai Reset) — kebocoran ref
  lokal tidak terdeteksi fake; batas tercatat.

## 4. Penyemaian + protokol A/B (adapter, belum ditulis)

1. Per sisi: `Reset(specSama)` → semai global kedua DSO dari
   fake (env/vm ke `s_vm` via `NVThreadInit(fakeVm)` / global
   OpenAL `GetJavaVM`, receiver `SeedObject(...)` ke
   `s_event_globalThiz`, methodID hasil lookup fake ke global
   per TU) → jalankan fungsi orig/rev dengan argumen env fake →
   `Dump()` dibandingkan verbatim + return/memori/pending.
   Inventaris global per TU untuk penyemaian tetap pekerjaan
   terbuka batch17; fake tidak mengubah kebutuhan itu, hanya
   sumber ID/receiver-nya.
2. `JNI_OnLoad` orig/rev **boleh** dijalankan dengan fake env
   (RegisterNatives + 5 GetMethodID terekam persis) — kecuali
   sigaction-nya tetap mengubah handler child; jalankan hanya
   di child fork, jangan di induk (peringatan batch17 tetap).
3. Minimal 2 skenario per fungsi bergantung return: default +
   satu script pengubah jalur (nilai lain/THROW/miss), hasil
   kedua sisi berubah sama. Flags tak terduga (UnknownSlot,
   UnknownClass, ScriptExhaust, SpecError, DeletedUse,
   PendingCall, BadArg, Fatal) = case gagal, bukan pass.
   LookupMiss hanya sah bila skenario memang memodelkannya
   (BACKSPACE di NVEventJNIInit adalah contoh sah yang wajib
   muncul sama di kedua sisi).
4. Receiver/argumen objek dibuat ulang per sisi (Reset
   mengosongkan semua token; pointer sisi pertama tidak sah di
   sisi kedua — adapter tidak boleh membandingkan pointer
   mentah antar sisi, hanya log + efek).

## 5. Verifikasi host yang sudah jalan

- `c++ -std=c++17 -Wall -Wextra -Werror` smoke host: **PASS**
  (script CallInt=7, finish, field length/data, KEYCODE_BACK=4,
  BACKSPACE miss+pending+clear, nonvirtual slot 91, critical
  222/223 checkout-copy-back, string round-trip, THROW pending,
  RegisterNatives, Attach slot VM 4, dump dua Reset identik
  byte-per-byte).
- `aarch64-linux-android26-clang++ -fsyntax-only` (NDK 26):
  bersih. Itu bukti sintaks/tipe + perilaku fake di host saja —
  **bukan** bukti orig/rev menerima env ini di perangkat.

## 6. Belum terbukti / terbuka

- BELUM TERBUKTI: orig/rev jalan dengan env fake di child
  perangkat (token asing, thread AudioTrack attach+loop,
  sigaction JNI_OnLoad di child).
- Hierarki kelas tidak dimodelkan (IsInstanceOf hanya cocok
  persis/Object; Call* tidak memeriksa receiver subkelas) —
  fake tidak bisa membuktikan hierarki rantai War* batch17.
- Env per-thread, local-ref leak, monitor contention,
  direct byte buffer, string UTF-16 (NewString/GetStringChars
  masih trap) tidak dimodelkan; munculnya = UnknownSlot flag.
- Inventaris global penyemaian per TU + adapter native belum
  ditulis; keputusan fake-vs-ART menunggu hasil D1/D2 perangkat.
- Hash lib `ab39a4ce…` vs target terkunci tetap terbuka.
