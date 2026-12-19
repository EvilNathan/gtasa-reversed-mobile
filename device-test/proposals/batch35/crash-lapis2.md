# Triase putaran 2 crash batch34 — platform/coremath/audioweap

HEAD 39cf671, verified 14.098. Banding
`~/workspace/gtasa-results/2026-12-19-58cd5be/` (awal) vs
`~/workspace/gtasa-results/2026-12-19-batch34/` (rerun).
READ-ONLY: satu-satunya tulisan file ini; tidak ada
source/ledger/TARGET/samptest diubah. Audit statis memakai
APK build batch34 di `device-test/build/gtarev-test.apk`
(libGTASA.so sha256 ab39a4ce…, libdtrev.so build 19 Des).

## Koreksi framing (TERAMATI)

| grup | awal | rerun batch34 | transisi |
|---|---|---|---|
| batch_platform | 31 crash | 31 crash | crash→crash 31 |
| batch2_coremath | 8 crash | 8 crash | crash→crash 8 |
| batch3_coremath | 7 crash | 7 crash | crash→crash 7 |
| batch4_coremath | 8 crash | 8 crash | crash→crash 8 |
| batch5_coremath | 6 crash | 6 crash | crash→crash 6 |
| batch2 | 23 fail/6 crash | 1 fail/28 crash | fail→crash 22 |
| batch3 | 49 fail/4 crash | 2 fail/51 crash | fail→crash 47 |

- Semua crash slice ini `{"crash":"signal 11"}` kecuali
  case library lama (batch2 png signal 6; batch3
  alc/jpeg/android signal 6, sudah crash di run awal).
  Payload crash tetap tanpa checks/firstFail; `elapsedMs`
  terkuantisasi poll loader 50 ms (platform 458–517,
  coremath 208–264, batch2 258–515, batch3 258–1014)
  dan TIDAK melokalisasi titik crash.
- Fix allocator passthrough batch34 hanya masuk
  test_batch_platform.cpp + test_batch{2,3,4,5}_coremath.cpp
  (dan wave49/50 yang kini lulus). test_batch{2,3}_audioweap.cpp
  TIDAK punya passthrough sama sekali (grep `passthrough`
  = 0); perubahan batch34 di sana hanya Meyers map/Preset +
  filter tipe reloc di findGotSlots. Jadi "crash naik"
  batch2/3 bukan kegagalan passthrough — passthrough belum
  pernah dipasang di adapter itu.
- 22 case batch2 + 47 case batch3 yang fail→crash semuanya
  dulu fail di check ke-4 setup, firstFail persis
  `batch2 slot GOT data global kedua DSO` /
  `batch3 slot GOT data global kedua DSO`, checks=4,
  failures=1: setup berhenti SEBELUM patch sink dan
  sebelum badan klaim apa pun jalan. Meyers + filter reloc
  membuka gerbang itu; crash sekarang adalah lapis
  berikutnya yang dulu tertutup gerbang, bukan regresi
  badan rev dan bukan regresi fix batch34.
- Kedua DSO BIND_NOW (TERAMATI readelf FLAGS/FLAGS_1 NOW):
  nilai slot GOT lama (`GotPatch.old`) adalah fungsi asli
  ter-resolve, bukan stub lazy-resolver. Mekanisme
  passthrough platform/coremath sound; wave49 21 pass +
  wave50 crash hilang membuktikan polanya jalan.

Tiga akar lapis berikutnya, bukan satu: A strcmp
self-hijack audioweap (TERAMATI mekanismenya), B restore
global RO/keep platform+coremath (INFERENSI kuat),
C validasi global tanpa filter reloc coremath
batch2/4/5 (TERAMATI mismatch-nya; titik crash persis
di grup itu BELUM TERBUKTI).

---

## A. batch2/3 audioweap: sink `strcmp` membajak adapter sendiri

Akar: fixture (TERAMATI mekanisme, INFERENSI crash persisnya
di patch sink sesudah strcmp).

Bukti:

- `strcmp` adalah sink indeks 9 dari 179 (batch2) / 385
  (batch3) di kSinks, action A_STRCMP, defPtr=-1.
  `sinkCore` menangani A_MEMCPY/A_MEMMOVE/A_MEMSET sebelum
  cek recActive, tetapi A_STRCMP tidak: di luar claim
  (`!recActive()`) ia jatuh ke
  `return ptrFromCode(sd.defPtr=-1, …)` = nullptr.
  Jadi sesudah slot strcmp ter-patch, SETIAP strcmp
  adapter di luar claim mengembalikan 0 = "sama".
- Adapter sendiri memanggil strcmp lewat PLT libdtrev di
  jalur setup yang masih berjalan sesudah sink ke-9
  ter-patch: `findGotSlots` (strcmp symName vs name),
  `sinkId`, `globalIndex`. TERAMATI objdump
  test_batch2_audioweap.o build batch34: ketiganya
  `R_AARCH64_CALL26 strcmp`.
- Konsekuensi deterministik: patchAll untuk sink ke-10
  (`rand`) dan seterusnya memanggil findGotSlots yang
  kini cocok dengan SEMUA reloc bersimbol (strcmp selalu
  0) di kedua DSO, untuk nama polos dan rev_ — puluhan
  ribu slot GOT/ABS64/GLOB_DAT ter-patch ke stub rand
  (dup-check membuat sink berikutnya tidak menambah,
  tetapi found[] raksasa dan patches[] membengkak).
  Sesudah itu panggilan adapter apa pun lewat GOT
  (_Znwm untuk string/map, sinf, __cxa_guard, …) masuk
  stub sink yang salah dan mengembalikan nullptr/0 di
  luar claim. Crash signal 11 di setup/script pertama
  adalah hasil yang diharapkan; elapsed batch3 sampai
  1014 ms konsisten dengan patch massal + dup-scan.
- Ini menjelaskan kenapa 100% case audioweap crash
  (22/22 batch2, 47/47 batch3) tanpa kecuali, termasuk
  D0 paling trivial, dan kenapa case non-audioweap di
  grup yang sama tetap fail normal (trio, png, mpg123).

Lapis tepat di belakangnya (akan kena begitu A difix,
semua TERAMATI dari kode):

1. `__cxa_guard_acquire/__cxa_guard_release` adalah sink
   indeks 19/20 action A_SILENT: di luar claim
   mengembalikan nullptr = 0, artinya "static sudah
   terinisialisasi". `claimByName()` pertama dipanggil
   di setup SESUDAH patch sink, `presetState()` pertama
   di script() sesudah setup — Meyers map/Preset hasil
   fix batch34 tidak akan pernah terinisialisasi,
   std::map ter-nol dipakai insert/find = crash.
   Fix Meyers batch34 dan sink guard ini saling
   meniadakan.
2. Allocator tanpa passthrough: malloc/_Znwm/_Znam di
   luar claim mengembalikan arenaAlloc (arena 512 KB),
   free/_ZdlPv/_ZdaPv di luar claim bocor (return
   nullptr). Alokasi adapter sesudah setup (node map
   claimByName/presetState, string g_out) hidup di
   arena; `seedBase()` di script pertama mem-memset
   arena + `g_allocs.clear()` — heap adapter yang masih
   hidup ikut terhapus. `arenaAlloc` sendiri memanggil
   `g_allocs.push_back` yang mengalokasi lewat _Znwm
   ter-patch → rekursi arenaAlloc.
3. batch3 saja: `snprintf` (indeks 380, A_NONE),
   `strcat` (383, A_STRCAT), `strlen` (384, A_STRLEN)
   di luar claim mengembalikan 0/nullptr, padahal
   adapter memakai snprintf/strlen di hex32/strTag/log
   sesudah setup. `rand/sinf/cosf/…` di luar claim juga
   mengembalikan 0; adapter yang memakai math di handler
   ikut kena.

Fix adapter persis (test_batch2_audioweap.cpp +
test_batch3_audioweap.cpp):

1. Keluarkan `__cxa_guard_acquire/__cxa_guard_release`
   dari kSinks sepenuhnya (jangan patch, jangan log).
   Guard adalah infra bahasa, bukan sink klaim; badan
   klaim yang memicu static-init rev akan menjalankan
   guard asli kedua sisi — nyatakan di Unchecked header.
2. Semantik libc asli di luar claim untuk sink yang
   dipakai adapter: strcmp/strlen/strcat/snprintf/
   memcpy/memmove/memset (tiga terakhir sudah benar),
   rand, sinf/cosf/tanf/atan2f/acosf/exp2f/powf.
   Implementasi: simpan nilai slot lama per sink/sisi
   saat patchAll (GotPatch.old saat ini dibuang) ke
   `g_realSink[kNumSinks][2]`, passthrough ke old sisi
   rev (adapter hidup di DSO rev) bila
   `!g_inClaim || g_inRecorder`, pola persis
   passthroughAllocLibc coremath. Di dalam claim tetap
   log + preset seperti sekarang.
3. Allocator passthrough pola coremath/platform:
   malloc/_Znwm/_Znam di luar claim → real(size),
   di dalam claim → log + arena preset; free/_ZdlPv/
   _ZdaPv di luar claim → real(p), di dalam claim →
   log lalu bocor (jangan free arena/fabrikasi).
   Sesudah ini arena hanya berisi alokasi klaim dan
   memset seedBase aman.
4. Pertahanan berlapis: findGotSlots/sinkId/globalIndex
   jangan memakai std::strcmp — tulis compare byte
   sendiri (atau simpan panjang + memcmp) agar kelas
   bug ini tidak kembali lewat sink libc berikutnya.
   Ini tambahan, bukan pengganti poin 2 (adapter tetap
   memakai strcmp di tempat lain, mis. maybeMutate).
5. Urutan patch tidak perlu diubah sesudah poin 2–3;
   jangan jadikan "patch strcmp terakhir" sebagai fix
   (script sesudah setup tetap memakai strcmp).

## B. platform + coremath: restore global menulis ke halaman RO

Akar: fixture teardown (INFERENSI kuat; belum ada
checkpoint yang membuktikan crash persis di restore).

Bukti:

- Platform: SavedGlobals.save/restore mem-memcpy SEMUA
  15 global kedua sisi, termasuk kGVtJoy
  (_ZTV12CHIDJoystick orig 0x8250E8, 192 B) dan kGVtKey
  (_ZTV12CHIDKeyboard orig 0x825870, 200 B). Keduanya di
  segmen GNU_RELRO orig (0x821958–0x852000, RO sesudah
  relokasi) dan .data.rel.ro RELRO rev
  (0x3BBD480/0x3BBEE60). seedAll/script tidak pernah
  menulis vtable itu (hanya ptrTag membacanya untuk tag
  VTJOY/VTKEY); restore() adalah satu-satunya penulisan,
  ke halaman RO, di akhir SETIAP case, sesudah semua
  script selesai. GotPatch mprotect hanya membuka halaman
  slot yang di-patch (GOT/ABS64 sink), bukan halaman
  vtable ini. Signal 11 deterministik 31/31 termasuk
  HID D0 trivial konsisten dengan teardown, bukan badan.
- Coremath: GlobalRestore::~GlobalRestore mem-memcpy
  semua global termasuk `keep=true`, padahal
  seedGlobalsDefault melewati keep. Entri keep yang
  targetnya RO: fungsi ScanSectorList* di .text orig
  (batch2: 0x4F7258/724 B + 0x4F752C/384 B; batch3 tiga
  fungsi 1016/404/724 B), vtable _ZTV* di RELRO
  (batch2 4, batch3 12, batch4/5 16), konstanta .rodata
  (batch4/5 ms_iEntityPosCheckPeriod 0x7606F0,
  ms_fPedAvoidDistance 0x75D750, rpUVAnimPivot
  0x710B08). Restore menulis ke .text/RELRO/.rodata =
  signal 11 di destruktor, sesudah script.
- Ukuran ikut salah di dua entri fungsi itu (TERAMATI
  dynsym APK): batch2 ScanSectorList_ListModels adapter
  724 B vs simbol rev 592 B; batch3
  ScanSectorList_RequestModels adapter 724 B vs simbol
  orig 444 B. Save/restore membaca/menulis melewati
  akhir simbol ke fungsi tetangga.
- Audit platform bersih di lapis lain (TERAMATI):
  15 global ukuran persis dynsym kedua DSO, reloc global
  hanya GLOB_DAT addend 0, 46 sink terparse semua punya
  JUMP_SLOT kedua sisi, sink libc (free/_ZdlPv/strncmp/
  strtok/strcasecmp) sudah passthrough. Tidak ada
  kandidat crash setup/script yang sekuat restore RO.
  Allocator passthrough tidak menyentuh jalur ini sama
  sekali — itu sebabnya 31 crash tidak berubah.

Fix adapter persis:

1. Platform: tandai kGVtJoy/kGVtKey read-only dan
   keluarkan dari SavedGlobals save/restore (cukup flag
   `keep` di GlobalInfo seperti coremath, skip di
   save()+restore()). Vtable tidak pernah dimutasi
   adapter/klaim; tidak ada yang perlu dipulihkan.
   Audit ulang 13 global lain: semuanya .data/.bss RW
   kedua sisi (TERAMATI alamat > RELRO end orig;
   rev .data), restore aman dipertahankan.
2. Coremath batch2/3/4/5: GlobalRestore dan loop save
   di setupCase wajib melewati `g.keep` (sama seperti
   seedGlobalsDefault). Keep = tidak di-seed, tidak
   dimutasi, tidak dipulihkan. Sekalian betulkan ukuran
   dua entri ScanSectorList di atas ke ukuran simbol
   terkecil kedua DSO, atau hapus dari tabel global
   bila hanya dipakai sebagai alamat callback
   (g_callbackFn sudah menyimpannya terpisah di batch2).
3. Jangan fix dengan mprotect RW halaman vtable/.text
   sebelum restore: menulis ulang byte yang sama ke
   .text/vtable tidak memberi observasi apa pun dan
   membuka jendela korupsi; skip adalah fix yang benar.
4. Pola yang sama wajib diaudit di adapter batch lain
   yang save/restore global (grep SavedGlobals/
   GlobalRestore + entri _ZTV/keep di
   device-test/native/tests/test_batch*.cpp) sebelum
   rerun berikutnya, agar cluster ini tidak pindah grup.

## C. coremath batch2/4/5: validasi global tanpa filter reloc

Akar: fixture setup (TERAMATI mismatch; titik crash
persis BELUM TERBUKTI).

Bukti:

- findGotSlots platform/coremath tidak memfilter tipe
  reloc (filter JUMP_SLOT+GLOB_DAT hanya ada di
  audioweap + batch4_world). RsGlobal di orig punya
  6 reloc ABS64 addend 0x24–0x48 (slot .data.rel.ro
  0x8333A0–0x8333D0, nilai RsGlobal+addend) + 1 GLOB_DAT
  addend 0. Validasi global setupCase menuntut semua
  slot == storage, jadi batch2/4/5_coremath (RsGlobal
  ada di tabel globalnya) seharusnya FAIL bersih di
  check "global kedua DSO" sebelum patch sink — persis
  pola gerbang audioweap run awal. Yang teramati crash,
  jadi crash grup ini terjadi di dalam/sebelum loop
  validasi global selesai (initVtable, resolve klaim,
  revNamedFn + findGotSlots per global), dan allocator
  passthrough di grup ini belum pernah teruji karena
  sink belum ter-patch.
- batch3_coremath tidak punya RsGlobal dan simulasi
  validasi globalnya bersih (0 mismatch dari 232
  global): setup-nya lolos ke patch sink + script,
  lalu kena lapis B di teardown. Itu sebabnya batch3
  dan batch2/4/5 tidak boleh diberi satu label akar.
- Simulasi validasi dari data reloc APK: satu-satunya
  mismatch di batch2/4/5 adalah 6 ABS64 RsGlobal itu;
  semua slot global ter-map di LOAD segment kedua DSO.
  Kandidat crash di loop validasi sendiri belum
  terlokalisasi (payload crash tanpa checkpoint).

Fix adapter persis:

1. Tambah filter tipe reloc ke findGotSlots
   test_batch_platform.cpp + test_batch{2,3,4,5}_coremath.cpp:
   hanya R_AARCH64_JUMP_SLOT + R_AARCH64_GLOB_DAT,
   pola persis audioweap/batch4_world. Ini sekaligus
   menghentikan patch ABS64 entri vtable/tabel fungsi
   (platform: AffectsPed ABS64, free ABS64 di tabel
   .data rev; coremath: CEntity::Add 6 ABS64, dll) yang
   bukan slot GOT dan tidak perlu di-patch untuk
   observasi PLT.
2. Sesudah filter, batch2/4/5 setup akan lolos validasi
   dan langsung kena lapis B di teardown bila B belum
   difix — fix B dan C harus masuk dalam rerun yang
   sama, kalau tidak hasilnya tetap 29 crash coremath
   dengan akar bergeser dan terlihat seperti "fix tidak
   bekerja" lagi.
3. Bila sesudah B+C grup ini masih crash, titiknya baru
   terlokalisasi ke patch sink/script dan diag di bawah
   yang membelahnya; jangan tebak fix badan sebelum itu.

---

## Case diagnostik untuk rerun berikutnya (0 klaim)

Payload crash tidak membawa checkpoint, jadi lokalisasi
wajib lewat case terpisah tanpa simbol klaim (DT_TEST
tanpa mangled, tidak menaikkan verified):

1. audioweap: setup saja (setup + Sides destruktor,
   tanpa script) untuk satu klaim D0. Lulus = A tuntas
   di setup; crash = masih ada sink self-hijack.
2. platform: (a) setup + SavedGlobals save/restore saja;
   (b) setup + seedAll kedua sisi tanpa invoke;
   (c) script HID D0 orig-saja; (d) rev-saja.
   Prediksi B: (a) crash sebelum fix B, lulus sesudahnya.
3. coremath batch2: (a) loop validasi global saja;
   (b) setupCase penuh tanpa script (termasuk destruktor
   GlobalRestore/PatchSet); (c) resetScript +
   seedGlobalsDefault saja; (d) script pertama orig-saja;
   (e) rev-saja. Prediksi C+B: (a) fail bersih sebelum
   filter, (b) crash teardown sebelum fix B.
4. Loader (usul, file bersama, keputusan koordinator):
   child menulis checkpoint tahap ke pipe per stage
   setup/script/teardown agar cluster berikutnya tidak
   mengulang triase buta ini.

## Urutan fix yang diusulkan ke integrator

1. A poin 1–3 (guard keluar, passthrough libc+allocator
   audioweap) + A poin 4: membuka 69 case audioweap yang
   kini crash semua; tanpa ini rerun batch2/3 tidak
   memberi informasi baru.
2. B poin 1–2 (skip keep/RO di save/restore platform +
   coremath) bersamaan dengan C poin 1 (filter reloc
   platform+coremath): membuka 31 platform + 29 coremath
   dari crash teardown/gerbang; keduanya harus satu
   rerun.
3. Case diagnostik 1–3 di atas masuk bersamaan, agar
   sisa crash sesudah fix langsung terlokalisasi per
   tahap, bukan per grup.
4. Audit pola A/B di adapter batch lain sebelum rerun
   (sink strcmp/strlen/snprintf/__cxa_guard di kSinks;
   save/restore entri _ZTV/keep): grep di
   device-test/native/tests/test_batch*.cpp.

Tidak ada verified yang perlu dicabut berdasarkan rerun
ini: crash-crash di atas adalah fixture adapter
(self-hijack sink, restore RO, gerbang validasi), bukan
bukti badan rev salah, dan tidak ada firstFail baru yang
menunjukkan divergensi orig/rev di slice ini. Klaim
terblokir tetap terblokir sampai case-nya lulus A/B di
perangkat sesudah fix A+B+C.
