# Batch36 library — triase + fix host-side

HEAD 17e5cb5, verified 14.098/18.265. ADB offline; tidak ada
klaim verified baru. Hasil acuan:
`~/workspace/gtasa-results/2026-12-19-58cd5be/` dan
`.../2026-12-19-batch34/` (rerun subset). File diubah hanya
milik slice: test_batch{,2,3,4,5}_library.cpp. Kompilasi cek
kelimanya lulus `aarch64-linux-android26-clang++ -O2
-std=c++17 -fPIC -c` (NDK 26.2.11394342). Tidak commit/push.

Catatan batas slice: case alc1_mob_config/alc1_config_parse/
alc1_refcount_lock ada di test_wave19.cpp,
openal_efx_livecontext/openal_source_vec_core/jpegd_mem_mgr
di test_wave20.cpp, oswrapper_file_tmpfile di
test_wave25.cpp — di luar daftar file milik slice ini, jadi
hanya ditriase baca di §6, tidak diedit.

## 1. Akar utama crash batch2/3/4/5 library (cluster A)

TERAMATI: test_batch{2,3,4,5}_library.cpp mem-patch sink
libc di kedua DSO (termasuk slot libdtrev yang dipakai
adapter sendiri) tanpa passthrough. rec_malloc/calloc/
realloc/free/strdup tidak mengecek recActive(): alokasi
adapter sesudah patch menerima arena heapAlloc, counter
preset bergeser, free tidak membebaskan, dan string log
recorder dibangun sebelum recOut sehingga alokasinya masuk
rec_malloc lagi (rekursi). Case nv batch2 bahkan mem-patch
_Znwm/_Znam ke rec_malloc, jadi setiap alokasi adapter
sesudah itu masuk recorder. INFERENSI kuat ini akar crash
case_batch2_nv/alc/mpg123 (signal 11), case_batch2_png
(signal 6), case_batch3_alc/jpeg/android, case_batch4_*
crash, case_batch5_decode/alc/echo/backend/opensl —
persis pola cluster A batch34/35 yang sudah difix di
test_batch_library.cpp tetapi belum di file-file ini.

Fix (keempat file, pola batch35 diperluas):

- Infrastruktur RecGuard + captureReal/realFor: implementasi
  asli diambil dari GotPatch.old slot nama polos saat
  patchSink (BIND_NOW); nama rev_ temporer tidak disimpan.
  realFor memakai old sisi rev agar pasangan alloc/free
  adapter satu allocator. Perbandingan nama manual karena
  strcmp sendiri bisa sedang ter-patch (batch5).
- Recorder kritis passthrough di luar claim: allocator
  (malloc/calloc/realloc/free/strdup, fallback _Znwm/_Znam
  untuk rec_malloc dan _ZdlPv/_ZdaPv untuk rec_free),
  memcpy/memset, string (strcmp/strcasecmp/strcasestr/
  strtol/strtod/strerror/getenv), pthread (once/key/
  specific/mutex/cond/join/create/self/setschedparam),
  stdio (fopen/fclose/fflush/ferror/fread/fwrite/remove/
  open tanpa mode), mkdir/usleep/rand/__errno/
  sched_get_priority_min/__cxa_atexit, sigemptyset/
  sigaction. Pointer fabrikasi arena/heap tidak di-free/
  realloc asli (bocor seperti lama, dinyatakan).
- RecGuard di awal semua recorder + callback fabrikasi
  (jni*/cb*/png*/jpeg*/sl*): string log dibangun di bawah
  guard sehingga alokasi adapter passthrough. recOut kini
  bergerbang g_inClaim (guard membuat recActive() false
  saat log dibangun). tryMutate melepas guard selama hook
  agar claim bersarang dari mutate hook tetap terekam.
- Variadic rec_android_log/rec_fprintf di luar claim
  ditelan return 0 (adapter tidak memakai sink ini; diag
  adapter hilang, dinyatakan di kode). rec_raise/
  rec_assert2 tetap preset (telan) di luar claim.
- findGotSlots: filter tipe reloc hanya
  R_AARCH64_JUMP_SLOT/GLOB_DAT (pola batch35); ABS64
  .data.rel.ro tidak lagi di-patch. Berlaku juga
  test_batch_library.cpp. Ini mengubah cakupan sink yang
  tertangkap bila ada panggilan lewat tabel fn-ptr ABS64;
  rerun yang membuktikan, model want/absent mungkin perlu
  penyesuaian jujur per case.

BELUM TERBUKTI sampai rerun perangkat: crash hilang atau
berubah jadi fail log yang bisa ditriase.

## 2. Nama sink/global salah (TERAMATI dari ELF/nm)

- case_batch5_osnv fail "got OS_ApplicationEvent": sink
  dipatch dengan nama polos, simbol asli mangled
  `_Z19OS_ApplicationEvent11OSEventTypePv` (JUMP_SLOT ada
  di libGTASA.so). Fix nama mangled. Pola sama
  case_batch5_jpeg "got CloseFile": fixture
  `_ZN8CFileMgr9CloseFileEi`, asli `...CloseFileEy`
  (handle unsigned long long; rev signature sama).
  Write EiPci→EyPci dan Seek Eili→Eyii sekalian.
- case_batch3_mpg123 fail 5 global: aa_cs/aa_ca/tfcos12
  rev dipecah compiler jadi skalar .0-.7/.0-.2 (SRA,
  TERAMATI llvm-nm libgtarev.a; array utuh tidak ada) →
  resolve per elemen. i_slen2/n_slen2 fixture salah
  panjang nama (8i_slen2; asli 7i_slen2) → fix; nama
  salah yang sama di case mpg123 test_batch_library.cpp
  juga difix.
- case_batch4_nv fail "global globalThiz" dan
  case_batch5_system fail "global s_event_globalThiz":
  tabel global memakai nama `_ZL<len>s_*` padahal rev
  anonymous namespace `_ZN12_GLOBAL__N_1<len>s_*E`
  (TERAMATI nm; s_vm pengecualian, memang `_ZL4s_vm`).
  Semua nama s_* di batch4/5 diperbaiki; old_sa sekalian.
- assetsFiles batch2 (case nv): rev SRA .0/.1/.2 ukuran
  4/4/8 = capacity/count/names (INFERENSI kuat dari
  ukuran+layout struct) → GlobalSlot dipecah per field,
  seed/snapshot disesuaikan. s_vm batch2 nama diperbaiki
  ke rev__ZL4s_vm.
- Audit nama sink batch{,2,3,4,5} terhadap reloc lib asli:
  sesudah fix di atas, sink tanpa slot GOT orig tinggal
  batch3 AND_TouchEvent/AND_KeyboardEvent/NvFOpen/
  load_file/ZIPFile::FindFromStorage/strcasestr/strtod
  (requireOrig=true; orig memanggil direct-bl sehingga
  recorder tidak bisa menangkap sisi orig) dan batch5
  Menu_*/MobileMenu (require false, sudah dinyatakan).
  Untuk batch3 nvos sengaja TIDAK diturunkan require-nya:
  case akan fail eksplisit "got ..." daripada klaim
  palsu; oracle jujur untuk simbol itu butuh desain lain
  (mis. seed fn-ptr) dan keputusan integrator.

## 3. test_batch_library.cpp (jpeg + thread backend)

- batch_openal_thread_backend timeout batch34 (fail
  "batch assert2 GOT" di run awal): fix assert2 orig-saja
  + passthrough pthread/malloc batch35 sudah masuk HEAD
  dan belum rerun. INFERENSI timeout berasal dari
  recorder pra-passthrough (alokasi adapter arena +
  pthread preset di luar claim). Batch36 menambah filter
  reloc + guard rec_android_log (args string dibangun
  tanpa guard sebelumnya). BELUM TERBUKTI sampai rerun.
- batch_jpeg_marker fail "next_marker model absen
  dilanggar: emit_message": script mengecek log A/B sama
  sebelum model absent, jadi kedua sisi sama-sama
  emit_message di mode 0 — model fixture yang salah,
  bukan divergensi rev (TERAMATI dari urutan cek script).
  Absent mode 0 dihapus, dinyatakan di kode.
- batch_jpeg_decomp_leaf/main/comp crash signal 11:
  fabrikasi JpegFab tidak di-nol-kan; field struct tak
  ter-seed berisi pola arena fillPattern, termasuk
  method pointer controller yang tidak di-seed
  (start_pass dsb.) → deref pointer sampah (INFERENSI
  kuat; marker sekeluarga jalan karena field yang
  dipakai ter-seed). Fix: blok fabrikasi di-nol-kan di
  konstruktor seperti struct asli jpeg_Create*
  (rowData/outData tetap pola untuk hash). Snapshot hash
  berubah kedua sisi sama; model want mungkin perlu
  penyesuaian sesudah rerun. Split per simbol diag
  (rekomendasi batch35 save-wave31 §5) belum dilakukan;
  lakukan bila crash bertahan sesudah zeroing.

## 4. Fail yang belum difix (blocker)

- case_batch3_png fail 26, pertama "png direct 0 log beda
  @2 orig=malloc(n=90) rev=malloc(n=256)": rev malloc 256
  adalah tabel gamma png_build_gamma_table; orig alokasi
  pertama 90 byte. INFERENSI divergensi urutan/syarat
  bangun gamma table di png_read_transform_info rev vs
  orig, atau jalur transformasi berbeda. Membuktikan bug
  rev butuh disassembly orig png_read_transform_info +
  state transformations; tidak dinormalisasi di fixture
  karena itu melemahkan oracle, dan source rev tidak
  diedit tanpa bukti disasm. BELUM TERBUKTI.
- case_batch2_trio fail glTexParameterf target beda
  (orig 0xde1 rev 0x8513): di luar daftar case slice,
  tidak ditriase dalam.
- wave15al 87 crash di test_wave15_lib.cpp (file slice,
  case di luar daftar): setup loopback rev; header file
  mencatat rev alcLoopbackOpenDeviceSOFT selalu null dan
  fake device fabrikasi. Tidak disentuh batch36 agar
  scope tidak melebar; perlu slice khusus.

## 5. Sisa risiko fix batch36

- captureReal menimpa old per patch; dalam satu case slot
  dup dilewati dan old sama, antar-case Sides restore
  dulu. Aman selama restore jalan (destruktor Sides).
- Recorder non-kritis (GL/AAsset/internal) di luar claim
  tetap preset; adapter tidak memanggilnya. Thread
  backend asli yang jalan di luar claim bisa kena preset
  GL/internal — BELUM TERBUKTI, awasi rerun.
- rec_open passthrough tanpa mode (O_CREAT kehilangan
  mode); adapter tidak memakai open.
- Nama skalar SRA (.0-.7) bergantung compiler; rebuild rev
  dengan flag lain bisa mengubah pecahan. Resolve gagal
  eksplisit bila berubah, bukan diam-diam salah.

## 6. Triase case di file worker lain (tidak diedit)

- alc1_mob_config (wave19, crash 11): fixture mengasumsikan
  g_mob_configGlobals bersama milik orig; INFERENSI rev
  membaca global rev sendiri sehingga sweep sesudah setter
  orig membaca tabel null/basi. Rekomendasi pemilik file:
  seed kedua global per sisi atau split per simbol
  orig-saja/rev-saja.
- alc1_config_parse (wave19, crash 6) dan
  alc1_refcount_lock (wave19, crash 11),
  openal_efx_livecontext + openal_source_vec_core
  (wave20, crash 6), jpegd_mem_mgr (wave20, crash 11):
  belum ditriase dalam; pola umum file wave tanpa
  passthrough/recorder guard, tetapi case-case ini direct
  A/B tanpa GOT sink sejauh terlihat, jadi akar lebih
  mungkin fabrikasi state (context/device/cinfo) atau
  global bersama. Rekomendasi: split diag per simbol
  satu run, jangan klaim.
- oswrapper_file_tmpfile (wave25, crash 11): kandidat
  pertama oCreateDir(area 0/1/2/99,"x") dan oNoBackup("x")
  sebelum tmpfile, yang mungkin menyentuh global
  BasePath/JNI null; atau layout AndroidFileBuf 0x38
  tidak cocok. Rekomendasi: split diag per simbol +
  seed global storage root.

## 7. Urutan rerun yang diusulkan

1. Grup batch2/batch3/batch4/batch5/batch (library) satu
   run: membuktikan passthrough+filter reloc+nama fix.
2. Bila jpeg leaf/main/comp masih crash: split diag per
   simbol orig-saja/rev-saja.
3. png direct: disassembly png_read_transform_info orig
   untuk syarat gamma table sebelum edit rev/fixture.
