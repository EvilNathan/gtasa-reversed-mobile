# Triase crash massal checks=0 — run 2026-12-19-58cd5be (HEAD b842614)

Slice: save_wave15, wave49, wave15al, batch_platform,
batch{,3,4,5}_coremath, wave31/34/35/36/50.
READ-ONLY: tidak ada source/ledger/TARGET diubah; file ini satu-satunya tulisan.

## Koreksi framing (TERAMATI)

- Semua 674 case crash berdetail persis `{"crash":"signal 11"}`; tidak ada
  `firstFail` di payload crash mana pun.
- `checks=0` di summary BUKAN bukti crash sebelum check pertama:
  `loader.cpp` RunForked/runOne hanya menjumlah `checks` dari payload
  non-crash; payload crash tidak membawa checks/firstFail sama sekali.
  Case bisa sudah lolos puluhan check setup lalu crash di teardown dan
  tetap tercatat checks=0. (Contoh: wave15al entry 2 crash sesudah
  minimal 2 check device; setup wave49/50/platform/coremath melakukan
  `c.check(found)` per sink GOT sebelum body apa pun.)
- Konsekuensi: lokalisasi hanya dari struktur adapter + urutan panggilan,
  bukan dari hasil. Fix diagnostik bersama di bawah (checkpoint check)
  wajib agar run berikutnya bisa melokalisasi.
- Klaim terdampak total (TERAMATI, ledger saat ini): 814 simbol unik di
  case crash, tanpa overlap antar grup; 520 masih `reversed` (klaim
  terblokir), 294 sudah `verified` dari run/varian lain (regresi fixture,
  bukan bukti bug rev pada badan-badan itu).

| grup | case crash | simbol unik | verified | reversed |
|---|---:|---:|---:|---:|
| save_wave15 | 460/460 | 305 | 213 | 92 |
| wave15al | 87/89 | 86 | 81 | 5 |
| batch_platform | 31/31 | 31 | 0 | 31 |
| wave49 | 24/24 | 24 | 0 | 24 |
| wave34 | 11/11 | 53 | 0 | 53 |
| wave35 | 9/9 | 39 | 0 | 39 |
| wave31 | 9/9 | 42 | 0 | 42 |
| wave50 | 9/9 | 9 | 0 | 9 |
| batch4_coremath | 8/8 | 77 | 0 | 77 |
| batch3_coremath | 7/7 | 60 | 0 | 60 |
| wave36 | 7/7 | 32 | 0 | 32 |
| batch_coremath | 6/6 | 39 | 0 | 39 |
| batch5_coremath | 6/6 | 17 | 0 | 17 |

Enam cluster akar, bukan satu: A allocator-GOT (85 case), B std::map
dynamic-init (27), C OS-file belum init (9), D tabel Funcs OpenAL urutan
lama (87), E regresi save belum terlokalisasi (460), F batch_coremath
belum terlokalisasi (6). Tidak ada cluster yang menunjuk bug badan rev
sebagai akar terbukti; A–D fixture adapter, E/F BELUM TERBUKTI.

---

## A. Patch GOT allocator/libc di libdtrev membajak adapter sendiri

Grup: wave49 (24), wave50 (9), batch_platform (31),
batch3_coremath (7), batch4_coremath (8), batch5_coremath (6).
85 case, 218 klaim `reversed` terblokir. Akar: fixture (TERAMATI
mekanismenya, INFERENSI crash persisnya di setup/skrip pertama).

Bukti:

- Adapter + kode rev satu DSO `libdtrev.so` (build_apk.sh langkah 4);
  satu JUMP_SLOT per simbol allocator di DSO itu (TERAMATI readelf
  libdtrev build 19 Des: `_Znwm` 0x3c4a360, `_ZdlPv` 0x3c4a368,
  `malloc` 0x3c4a980, `_Znam` 0x3c4d688). Slot yang sama dipakai badan
  rev DAN adapter (std::string/vector).
- Setup semua grup ini mem-patch slot nama polos di sisi rev juga
  (wave49/50: `patchSlots(side=1, sink.mangled)` sesudah `rev_…`;
  platform/coremath: names[2]={polos, rev_} untuk kedua sisi), termasuk
  sink allocator/libc: wave49 `_Znwm`; wave50 `_ZdlPv,_ZdaPv,_Znam`;
  batch_platform `free,_ZdlPv` (+`strncmp,strtok,strcasecmp`);
  batch3 `_ZdaPv,_Znam,_Znwm,free,malloc,qsort,rand,srand`;
  batch4/5 `_Znam,_Znwm,free,malloc,rand,srand`.
- Recorder-nya tidak passthrough di luar claim:
  - wave49 `recOperatorNew`: arena idx<2 lalu `nullptr`, tanpa guard
    in-claim; `out()` di dalamnya sendiri mengalokasi string.
  - wave50 `recOperatorDelete/DeleteArray`: `out(...)` tanpa guard;
    string temporer argumen `out` dihancurkan sesudahnya → operator
    delete lagi → rekursi tak berujung (stack overflow = signal 11),
    dan `_Znam` memberi arena/null ke alokasi adapter.
  - batch3/4/5 handler trampolin: `if (!g_inClaim || g_inRecorder)
    return;` dengan `cap.retX=0` — alokasi adapter sesudah setup
    (preset vector, string log, g_out) menerima nullptr dari
    malloc/operator new/new[].
  - batch_platform `rec_OpDelete/rec_Free`: guard `recActive()` hanya
    membuat delete di luar claim bocor (aman), tetapi di dalam claim
    temporer `"ptr="+ptrTag(p)` dihancurkan sesudah `logSink`
    mengembalikan `g_inRecorder=false` → `rec_OpDelete` lagi →
    rekursi. `free` sama untuk temporer yang dialokasi malloc.
- Pembanding TERAMATI: wave51/wave48 memakai findGotSlots/GotPatch yang
  sama persis tetapi TIDAK mem-patch allocator/libc — jalan
  (wave51 11 pass/4 fail, wave48 checks=344). Jadi bukan findGotSlots/
  mprotect-nya.
- Case pertama tiap grup yang trivial ikut crash (wave50
  SetPostLoadingTimer, platform HID D0) konsisten dengan crash di
  setup/skrip, bukan badan klaim.

Fix adapter persis (semua file A):

1. Recorder allocator/libc wajib passthrough ke implementasi asli bila
   `!g_inClaim || g_inRecorder`, dan hanya log+arena bila di dalam
   claim. Simpan nilai slot lama saat patch (`GotPatch.old`) sebagai
   fungsi asli per DSO; jangan dlsym RTLD_NEXT (urutan interposisi
   tidak deterministik di sini).
   - `operator new/new[]/malloc`: passthrough `real(size)`; in-claim
     log + arena preset seperti sekarang.
   - `operator delete/delete[]/free`: passthrough `real(p)`; in-claim
     log lalu bocorkan (jangan free arena; jangan free pointer heap
     asli yang dialokasi di luar claim — lacak rentang arena).
   - `rand/srand/qsort/strncmp/strtok/strcasecmp`: passthrough asli
     di luar claim (adapter/framework memakai rand/qsort/str*).
2. `out()`/`logSink()` wajib memasang `g_inRecorder=true` SEBELUM
   membangun argumen string dan melepasnya sesudah temporer hancur,
   atau bangun baris log di buffer stack `char[512]`+snprintf tanpa
   alokasi. Pola sekarang (temporer dibangun di pemanggil, guard hanya
   di dalam out/logSink) adalah pemicu rekursi delete.
3. Alternatif yang DITOLAK: tidak mem-patch slot polos di sisi rev.
   Badan rev memanggil allocator lewat slot polos yang sama; tanpa
   patch, log alloc sink hilang dan model-check gagal — bukan fix.
4. Tambah checkpoint `c.check(true,"setup selesai")` sesudah setup dan
   sesudah sisi orig di script(), agar crash berikutnya terlokalisasi.

## B. std::map global + init_array dineuter (wave34/35/36)

27 case, 124 klaim terblokir. Akar: fixture (TERAMATI).

- `build_apk.sh` menjalankan `tools/neuter_init.py`: semua
  `.init_array` libdtrev → `dt_noop`, termasuk dynamic initializer
  adapter. Global `std::vector`/`std::string` yang ter-nol kebetulan
  berperilaku seperti kosong; `std::map` yang ter-nol TIDAK valid
  (header rb-tree libc++: left/right harus menunjuk header sendiri,
  bukan nullptr) — `find`/`emplace` pertama deref null.
- Ketiga file punya persis itu: `std::map<std::string,
  std::unique_ptr<Method>> g_methods;` (wave34:200, wave35/36 sejenis),
  dipakai `methodSentinel()` yang dipanggil di setup (wave35/36
  seedSlot; wave34 seed slot s_* dan fake GetMethodID dari
  oThreadInit/oGsInit) — sebelum badan klaim apa pun, semua case.
- `Preset g_preset;` juga kehilangan default member (`retBool=1` dll
  jadi 0) karena ctor-nya dineuter; assignment `g_preset=preset`
  menutupi sebagian, tetapi pembacaan sebelum assignment pertama
  (conflictHandler) membaca nilai nol, bukan default tertulis.

Fix adapter persis:

```cpp
auto& methods() { static std::map<std::string,
    std::unique_ptr<Method>> m; return m; }  // Meyers: guard-init jalan
// ganti semua g_methods -> methods()
```
Sama untuk `g_preset` (function-local static agar default member
berlaku), dan demi higiene `g_log`/`g_pool`/`g_events`/`g_revOnly`
(accessor Meyers), walau vector ter-nol saat ini kebetulan jalan.
Jangan placement-new manual tanpa guard; jangan mengandalkan
vector/string ter-nol di adapter baru. Audit grep untuk adapter lain
di luar slice: test_batch2/3/4_audioweap, test_batch4_gameplatform,
test_batch_gameother, test_wave32 punya `std::map` global yang sama
(wave32 saat ini gagal lebih dulu di resolve global, belum sampai map).

## C. wave31: OpenFile orig di atas OS file layer belum terinisialisasi

9 case, 42 klaim terblokir. Akar: fixture (INFERENSI kuat).

- Case probe tanpa klaim `w31_fx_probe_file` ikut crash. Isinya hanya
  `ensureFixture`: resolve anchor/global, mkdir/write file sintetis,
  lalu `openVariant(side=0)` → orig `OpenFile` (`_Z8OpenFilePKcS0_`,
  tail ke CFileMgr::OpenFile → `OS_FileOpen(fileDataArea=0,…)`).
  Header file memprediksi probe gagal eksplisit bila path tidak bekerja;
  yang terjadi crash, jadi OS_FileOpen orig deref state storage/JNI
  yang belum diinisialisasi di APK tes (tidak ada NVThreadInit/
  inisialisasi OS di adapter ini), bukan mengembalikan 0.
- Karena ensureFixture dipakai semua case, 42 klaim Load ikut terblokir
  tanpa satu pun badan Load terbukti jalan.

Fix adapter persis (pilih 1, rekomendasi a):

a. GOT-patch sink OS file di kedua DSO seperti pola wave50:
   `OS_FileOpen/OS_FileRead/OS_FileClose/OS_FileSize` (nama mangled
   persis dari dynsym orig) → recorder berbasis `fopen/fread/fclose`
   libc dengan handle = `FILE*` ter-cast; hormati ms_dirName yang
   di-seed openVariant. Parsing Load tetap badan asli kedua sisi;
   yang diganti hanya lapisan OS yang memang di luar klaim.
b. Inisialisasi OS layer asli (NVThreadInit fake-JNI pola wave34 +
   seed storage-root global) — lebih rapuh, menyentuh global bersama.
Checkpoint `c.check` sebelum/sesudah openVariant per sisi wajib agar
probe berikutnya membedakan crash orig vs rev.

## D. wave15al: tabel Funcs fixture urutan BackendFuncs lama

87/89 crash, 86 simbol (81 sudah verified, 5 reversed).
Akar: fixture (TERAMATI ketidakcocokan tabelnya).

- 2 case lulus adalah entry 0/1 (open loopback, IsRenderFormatSupported
  + teardown close). Crash mulai entry 2 `alcCreateContext` dan semua
  case sesudahnya yang membuat context.
- `alFakeRevDevice` mengisi `funcs[14]` urutan lama:
  [4]=ResetPlayback, [6]=StartPlayback, slot [2]/[3] null.
  Urutan BackendFuncs rev saat ini (L32Alc.h, dikoreksi batch4:
  "urutan lama rev salah, ResetPlayback 0x20→0x10"):
  [0]OpenPlayback [1]ClosePlayback [2]ResetPlayback [3]StartPlayback
  [4]StopPlayback [5]OpenCapture [6]CloseCapture [7]StartCapture
  [8]StopCapture [9]CaptureSamples [10]AvailableSamples [11]Lock
  [12]Unlock [13]GetLatency.
  Jadi rev alcCreateContext memanggil Funcs->ResetPlayback = funcs[2]
  = nullptr. Orig side memakai device loopback asli, tidak kena.
- Ini regresi fixture terhadap koreksi source, bukan bug badan rev:
  81/86 simbol sudah verified dari run sebelumnya.

Fix adapter persis di `alFakeRevDevice`: isi SEMUA 14 slot non-null
dengan urutan baru — [0]alFakeTrue [1]alFakeNoop [2]alFakeReset
[3]alFakeNoop [4]alFakeNoop [5]alFakeTrue(capture-open, return enum
0= sukses: buat alFakeEnumOk yang return 0, jangan alFakeTrue=1)
[6..9]alFakeNoop [10]alFakeAvail [11]alFakeNoop [12]alFakeNoop
[13]alFakeLatency. Tambah checkpoint check di antara
`o.ctx=alcCreateContext` dan `r.ctx=alcCreateContext` (entry 2 dan
alSetup) agar sisi crash terbukti di run berikutnya.

## E. save_wave15: regresi fixture/infra, titik crash BELUM TERBUKTI

460/460 crash, 305 simbol (213 verified, 92 reversed terblokir).
Bukan bug badan rev sebagai cluster (213 badan yang sama pernah lulus
A/B); titik persisnya belum terlokalisasi karena payload crash tanpa
checkpoint. Yang TERAMATI dari audit statis terhadap libdtrev/libGTASA
build run ini:

- Ukuran global adapter melebihi simbol asli di 3 tempat:
  `CWorld::Players` adapter 1024 vs simbol 944 (kedua DSO),
  `PlayerInFocus` 4 vs 1, `ScriptParams` (`_Z12ScriptParams`) 512 vs
  128 (kedua DSO). install/restore memcpy sebesar ukuran adapter;
  seed variant memset 512 ke ScriptParams 128 byte menimpa 384 byte
  global tetangga selama case berjalan.
- `ScriptParams`/`ThePaths`/`gMobileMenu` alias baru ter-resolve sejak
  loader plain-name fallback (fb6169a, batch29, masuk build run ini):
  sebelumnya `_Z12ScriptParams`/`_Z8ThePaths` tidak ter-resolve di
  kedua sisi dan dilewati; sekarang installGlobals menyalin
  ThePaths 19624 + ScriptParams 512 dan restoreGlobals menulisnya
  kembali di SETIAP case — termasuk mode base, karena
  install/restore tidak menghormati gating seed>=100/200 yang
  dihormati snapshotGlobals/seedGlobals.
- Itu cukup untuk korupsi tetangga di mode variant/_w, tetapi BELUM
  TERBUKTI menjelaskan 281 case mode base (seed ScriptParams/ThePaths
  dilewati di base; restore menulis kembali byte yang sama persis
  dengan yang dibaca install). Jangan klaim ini akar tunggal.

Fix adapter persis (diagnostik + koreksi, urutan ini):

1. Koreksi ukuran kGlobs: Players 944, PlayerInFocus 1,
   ScriptParams 128. Audit ulang semua ukuran terhadap dynsym kedua
   DSO (script audit di triase ini: hanya 3 itu yang melebihi).
2. installGlobals/restoreGlobals hormati gating yang sama dengan
   snapshotGlobals: seed>=100 hanya bila g_variant, seed>=200 hanya
   bila g_mode>=2. Mode base tidak menyentuh ThePaths/ScriptParams/
   pool sama sekali.
3. Checkpoint check: sesudah installGlobals, sesudah iterasi orig
   pertama, sesudah iterasi rev pertama, sebelum restoreGlobals
   (masing-masing `c.check(true,"save checkpoint …")` — checks yang
   sudah terhitung tetap hilang di payload crash, jadi checkpoint
   harus berupa case diagnostik terpisah ATAU loader perlu melaporkan
   checks terakhir; rekomendasi: 1 case diag tanpa klaim yang hanya
   install+seed+restore, 1 case diag ctor CMissionCleanup orig-saja,
   1 rev-saja. Tiga case itu membelah E dalam satu run.)
4. Bila diag install/restore crash: bisect kGlobs per separuh.
   Bila hanya rev-saja crash: baru curigai badan/global rev.

## F. batch_coremath: BELUM TERBUKTI (fixture berat vs trampolin)

6/6 crash, 39 klaim terblokir. Beda dari batch3/4/5: TIDAK ada sink
allocator/libc (hanya `rand`), jadi cluster A tidak menjelaskan.
Semua case adalah badan berat (CFileLoader Load* IPL/path/modeldef/
stream, CWorld, misc) dengan 39–86 sink trampolin + global fabrikasi;
crash bisa di setupCase (validasi slot GOT global, saveGlobals
memcpy 1024 byte dari storage rev tiap global), di sink trampolin
pertama, atau di badan orig yang deref state hidup tak ter-seed
(pool/modelInfo/zone). Tanpa checkpoint tidak bisa dibedakan;
jangan labeli bug rev.

Fix adapter persis:

1. Case diagnostik tanpa klaim: setupCase saja; setupCase + panggil
   satu recorder sink langsung dari adapter (g_inClaim=true) untuk
   membuktikan trampolin+handler; setupCase + satu LoadZone orig-saja;
   rev-saja. Empat case membelah setup/trampolin/orig/rev.
2. Checkpoint check sesudah setupCase dan sesudah script sisi orig di
   runScript (dengan catatan checks hilang di payload crash — diag
   case di poin 1 yang menentukan).
3. Split case per simbol untuk klaim yang crash sesudah diag bersih,
   pola per-entry wave15; case 11 simbol sekarang mengubur lokalisasi.
4. Passthrough `rand` di luar claim seperti cluster A poin 1
   (handler retX=0 di luar claim mengubah urutan rand adapter/framework).

---

## Urutan fix yang diusulkan ke integrator

1. B (map Meyers) + D (Funcs OpenAL): fix kecil, akar terbukti,
   membuka 124 klaim + memulihkan 87 case regresi.
2. A (passthrough allocator + guard out/logSink): membuka 218 klaim;
   pola yang sama wajib diaudit di adapter GOT lain di luar slice
   (grep sink `_Znwm|_Znam|_ZdlPv|_ZdaPv|malloc|free` di
   device-test/native/tests/*.cpp — batch2_coremath di run yang sama
   juga 8/8 crash dengan sink yang sama, di luar slice ini).
3. C (GOT-patch OS file wave31): membuka 42 klaim.
4. E/F: case diagnostik dulu (E poin 3, F poin 1) + koreksi ukuran/
   gating save; jangan tebak fix badan sebelum diag jalan.
5. Loader (di luar slice, usul): payload crash idealnya membawa
   checks/firstFail terakhir dari child (mis. child menulis progress
   ke pipe per checkpoint) — tanpa itu setiap cluster crash massal
   berikutnya mengulang triase buta ini. Keputusan koordinator,
   file bersama.

Total klaim `reversed` yang terblokir slice ini: 520. Yang sudah
`verified` dan hanya regresi fixture: 294 (save 213 + wave15al 81).
Tidak ada verified yang perlu dicabut berdasarkan run ini: crash
fixture bukan bukti badan rev salah, dan tidak ada firstFail yang
menunjukkan divergensi orig/rev.
