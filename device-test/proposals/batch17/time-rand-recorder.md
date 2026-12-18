# Perekam GOT generik waktu+rand — desain integrasi & risiko (batch17)

HEAD cf875b9, host saja (ADB mati). Draft kode:
`time-rand-recorder-draft.cpp` di folder ini. **Tidak ada case
didaftarkan, tidak ada file bersama diubah, tidak ada commit.**
Basis: `proposals/batch14/infra-cd.md` §3 (pembekuan waktu +
rand deterministik, terbuka est. 50–150 — **INFERENSI** kasar
audit, bukan hitungan per-alasan) + mekanisme GOT patch
wave26/wave37 di `device-test/native/tests/`.

## Keadaan sekarang (TERAMATI di source/adapter)

- Pemakaian di source rev: `rand()` sangat luas (Core/FX/
  Streaming/Cam/dll), `srand()` di Entity, `gettimeofday`
  (Telemetry 2× berurutan — quirk teramati, TelemetryFree,
  CloudSavesFree, L40/L42/L43), `clock_gettime`
  (L42 CLOCK_REALTIME, L35 OpenAL MONOTONIC/REALTIME),
  `time()` (OsIntf). `clock()` belum teramati di source rev;
  keberadaan slot GOT-nya di kedua DSO **BELUM TERBUKTI**
  (libGTASA.so tidak ada di repo untuk dicek offline di sini).
- Grep source rev tidak menemukan `random(`/`drand48`/
  `arc4random`/`getrandom`/`rand_r` sebagai panggilan libc
  (`random(posRange)` Automobile adalah helper sendiri) —
  jadi enam fungsi draft menutup permukaan yang teramati,
  tapi itu bukan bukti sisi asli tidak memakai jalur lain.
- Perekam ad-hoc sudah ada dan tidak generik: batch3
  `rec_Rand` (preset dimask `0x7FFF`, padahal RAND_MAX bionic
  2^31−1) + `rec_Srand` (hanya dicatat, urutan berikutnya tak
  berubah); wave70 `rec_ClockGettime` (preset sec tetap,
  nsec=999). Sebagian adapter lain `std::srand(seed)` sebelum
  tiap sisi — jalan hari ini, tapi state rand libc bersama
  dan tak ada hitungan panggilan. Draft ini menggantikan
  pola itu untuk case baru; adapter lama tidak disentuh.

## Desain draft (ringkas; detail di komentar .cpp)

- Enam perekam `clock_gettime/gettimeofday/time/clock/rand/
  srand` berbagi **satu garis waktu virtual** (delta skrip
  per panggilan waktu, bukan konstanta) + **satu PRNG skrip**
  (xorshift64*, rentang penuh 31 bit; `srand(arg)` me-reseed
  urutan berikutnya, jadi arg beda antar sisi ikut menggeser
  urutan dan terdeteksi).
- Skenario siap pakai: `kFrozen` (diam), `kAdvance16ms`,
  `kJump` (0/16/16/5000/16/250 ms). Klaim wajib ≥2 skenario
  maju (infra-cd §3: jam konstan menyembunyikan cabang
  bergantung-delta).
- Per sisi dicatat: hitungan per jenis, total, hash FNV-1a
  urutan (jenis+argumen+nilai kembali), log entri cap 512
  (+flag overflow). `Compare()` gagal bila jumlah per jenis
  beda (jenis pertama dilaporkan), urutan beda, atau ada
  panggilan stray di luar jendela sisi.
- `GotSet::Install(anyFnInDso, expectMask)` menggeneralisasi
  pola wave26/wave37: parse `DT_JMPREL` dari base `dladdr`,
  `mprotect` RW halaman slot (+8B antisipasi menyeberang
  halaman), tulis perekam, `Restore()` nilai lama (halaman
  dibiarkan RW di fork child). Slot ada-tapi-tak-diharapkan
  tetap di-patch+direkam; slot diharapkan-tapi-absen =
  Install gagal total (fail-closed, patch parsial
  dipulihkan). Nama slot sama kedua DSO (impor libc tidak
  kena prefix `rev_`; prefix hanya simbol terdefinisi —
  pola sama `__android_log_print` wave37).

## Prasyarat run wave26 (gerbang sebelum integrasi)

Draft ini **tidak boleh** diintegrasikan/diklaim sebelum:

1. Run perangkat wave26 lulus — itulah bukti pertama
   `mprotect` GOT RELRO + parse ELF in-memory + perekam di
   fork child benar-benar jalan di perangkat (wave26 sendiri
   menulis BELUM TERBUKTI di header-nya). Idealnya sekalian
   satu wave GOT sink (mis. wave37) sebagai bukti kedua
   pola yang sama di luar konteks global-ctor.
2. Bila GOT patch ditolak SELinux/mprotect di perangkat,
   modul ini gugur bersama tier-0 infra-cd §2 — jangan
   klaim dari run tanpa perekam, dan jangan bangun fallback
   diam-diam (shim `RTLD_GLOBAL` adalah keputusan terpisah
   dengan risiko interposisi lain, infra-cd §5).
3. Cek offline tabel impor kedua DSO (`readelf --dyn-syms`)
   untuk keenam nama: tentukan `expectMask` realistis per
   target dari disasm/import, bukan asumsi. Khusus `clock`:
   bila tak ada slot di salah satu DSO, fungsi yang
   memanggilnya lewat jalur lain tidak tertutup modul ini.

## Integrasi yang diusulkan (sesudah prasyarat)

1. Pindah draft jadi header-only `device-test/native/
   time_rand.h` (namespace `dt::timerand`), pola
   `framework.h`; state `inline` variable C++17 = satu
   instans di libdtrev. Tambahkan header itu ke cek stale
   `build_apk.sh` (sekarang hanya `framework.h`/`cases.inc`/
   `ledger.inc` yang memicu recompile adapter — tanpa itu
   perubahan header tak ter-build ulang diam-diam).
2. Case diagnostik dulu, tanpa klaim: fungsi yang sudah
   diketahui memanggil `gettimeofday` 2× (Telemetry) —
   buktikan hitungan 2/2, delta skrip terlihat di hasil,
   dan hasil berubah antara `kAdvance16ms` vs `kJump`
   (uji sensitivitas: hasil identik antar skenario pada
   fungsi yang konon bergantung waktu = jalur tak ter-patch
   atau fungsi memang tak membaca nilai itu; dua-duanya
   harus dijelaskan sebelum klaim).
3. Adapter per target: Install kedua DSO → per skenario
   BeginSide/panggil/EndSide kedua sisi → `c.check(Compare)`
   + banding return/memori seperti biasa → Restore.
   Seed global waktu game (`CTimer`-family) identik kedua
   sisi tetap tugas fixture, bukan modul ini.
4. Notes klaim wajib menyebut: "waktu+rand skrip GOT
   (skenario X+Y), hitungan panggilan sama" — lulus berarti
   setara *diberi lingkungan skrip itu*, bukan di game hidup.

## Risiko / batas (anti-gelembung)

- **Jalur tak ter-patch**: hanya slot PLT `DT_JMPREL` yang
  tertutup. Pointer fungsi dari `dlsym`, relokasi
  `GLOB_DAT`/copy, syscall/`__vdso_*` langsung, dan baca
  global yang diisi thread lain tetap nondeterministik.
  Panggilan libc internal (mis. di dalam `localtime_r`)
  juga di luar. Mitigasi: uji sensitivitas antar skenario
  (butir 2 di atas) + dua run skrip berbeda harus memberi
  hasil sesuai skrip; yang lulus kebetulan harus gagal di
  salah satunya.
- **Adapter ikut terintersep**: patch GOT libdtrev mengenai
  kode adapter/framework di DSO yang sama. Jendela patch
  harus sesempit panggilan sisi; adapter tidak boleh
  memanggil keenam fungsi di dalam jendela (termasuk lewat
  `std::chrono`/library). Perekam sengaja tidak meneruskan
  ke fungsi asli saat tak aktif (slot lama libdtrev
  RTLD_LAZY bisa menunjuk resolver PLT) — stray dihitung
  dan menggagalkan banding.
- **Semantik tak dimodelkan**: `errno` tidak diset perekam;
  `clock_gettime` clockid tak dikenal mengembalikan nilai
  skrip mono (asli: −1/EINVAL) — jalur error itu tidak
  boleh diklaim lewat modul ini tanpa perluasan. `tz`
  gettimeofday hanya direkam null/bukan. `clock()` dari
  garis yang sama adalah model, bukan CPU-time asli.
- **Satu thread**: state global tanpa atomik; fork child
  hanya mewarisi thread pemanggil, tapi fungsi target yang
  spawn thread pembaca waktu/rand di luar cakupan (dan
  memang kelas tidak-bisa infra-cd).
- **State libc bersama tetap ada**: `srand` asli tidak
  pernah jalan selama patch, jadi state rand libc tak
  berubah; kode tak ter-patch yang memanggil `rand` asli
  sesudah Restore melihat state lama — konsisten kedua
  sisi hanya bila tak ada panggilan seperti itu di antara
  sisi orig dan rev.
- **Log cap 512**: di atas itu hanya hash+hitungan yang
  dibandingkan (overflow kedua sisi harus sama-sama
  terjadi). Hash tabrakan praktis mustahil, tapi klaim
  dengan >512 panggilan waktu/rand sebaiknya menaikkan cap
  atau menyatakan batasnya di notes.
- **Rentang rand**: nilai skrip 31 bit penuh berbeda dari
  preset batch3 `0x7FFF`; fungsi yang mengasumsikan
  `rand() & 0xFFFF` dsb. tetap sah diuji, tapi hasil case
  lama batch3 tidak bisa dibandingkan langsung dengan
  modul ini.

## Verifikasi batch17 (host saja)

- `g++ -std=c++17 -Wall -Wextra -fsyntax-only` bersih;
  `aarch64-linux-android26-clang++` (NDK 26.2) syntax-only
  bersih.
- Selftest host (`-DBATCH17_TR_SELFTEST`) lulus 10/10:
  urutan identik 2 sisi di 2 skenario, hitungan per jenis,
  beda jumlah/ urutan tertukar/arg srand beda terdeteksi,
  delta 16ms persis, beku diam, rand melewati 0x7FFF.
- BELUM TERBUKTI: semua perilaku di perangkat (GOT patch,
  slot keenam fungsi, SELinux) — menunggu prasyarat di atas.
