# Worker 10/10 — Game/Other fungsi bebas class-kosong (sisa slice)

Draft adapter: `10-gameother-free-funcs.cpp` (sebelah file ini).
Status: proposal, belum di-wire ke `native/tests/`, belum di perangkat.
Klaim label mengikuti AGENTS.md: TERAMATI / INFERENSI / BELUM TERBUKTI.

## Cakupan persis dari ledger

Filter: `class` kosong, `subsystem=Game/Other`, status efektif
(`functions-arm64.csv` ditimpa `status-overrides.csv`) != `verified`
→ **168 fungsi**. Pola yang ditugaskan ke worker 10 cocok **62**:

| Kelompok | n | Klasifikasi |
|---|---:|---|
| `__cxx_global_array_dtor*` | 25 | tidak bisa A/B terisolasi |
| `e843419@*` | 27 | parsial (identitas instruksi saja) |
| `operator*(CMatrix,CMatrix)`, `operator+(CMatrix,CMatrix)` | 2 | **bisa A/B langsung** |
| `SArray<CTask const*>::~SArray`, `SArray<CVector>::~SArray` | 2 | **bisa A/B langsung** |
| `IsBuildingPointerValid` | 1 | **bisa A/B langsung** (pool palsu) |
| `SetIfIplIsRequired`, `SetIfIplIsRequiredReducedBB` | 2 | **bisa A/B langsung** (seeding area, lihat bawah) |
| `__atexit_handler_wrapper` | 1 | **bisa A/B langsung** |
| `atexit` | 1 | parsial (return value saja) |
| `__on_dlclose` | 1 | tidak bisa A/B bermakna |
| **Total** | **62** | **8 bisa / 28 parsial / 26 tidak bisa** |

Sisa 106 fungsi class-kosong Game/Other lain diasumsikan slice
worker 9 (tidak disentuh). Catatan irisan/ambiguitas:

- `operator*(CMatrix const&, CVector const&)` 0x53906C sudah
  `verified` (case `maths/vector_matrix_ops`), bukan slice ini.
- `SetIfInteriorIplIsRequired` 0x33C84C juga class-kosong
  Game/Other `reversed`, tapi pola tugas `SetIfIplIsRequired*`
  tidak cocok dengannya → dianggap worker 9, tidak diklaim di
  draft. Kalau koordinator memindahkannya ke sini, adapter IPL di
  bawah tinggal ditambah satu callback (interior-only, shrink 140,
  tanpa cek area) — rancangan input yang sama persis.

## Bisa A/B langsung (8) — rancangan di draft .cpp

Pola mengikuti adapter yang ada: ABI-level, struct lokal meniru
layout header, `dt::Ctx::pair` per mangled name, sentinel +
`expectMem` (toleransi float framework), global di-seed per sisi
lalu direstore (pola wave 9–14). Draft lolos
`g++ -fsyntax-only` dan kompilasi objek arm64 NDK (BELUM TERBUKTI
di perangkat).

1. **operator\* 0x5382B0 `_ZmlRK7CMatrixS1_`, operator+ 0x5383C8
   `_ZplRK7CMatrixS1_`** (`source/game/Maths/MatrixFree2.cpp`).
   Murni: hasil `m_pRwMat=nullptr`, `m_owner=0`, hanya 12 float
   basis/translasi; pad input tak dibaca, pad hasil tak ditulis
   (TERAMATI) → pad di-mask, rw/owner dicek eksplisit. Return
   sret ditiru prototipe struct-return (pola `InvertFn` di
   `test_maths.cpp`). Input: identitas/nol/translasi/ekstrem/
   NaN-Inf + 2500 random, termasuk aliasing `a*a`/`a+a`.
   Risiko: beda kontraksi fmadd ±1 ULP → near-miss framework.
2. **SArray dtors 0x5A4DFC `_ZN6SArrayIPK5CTaskED2Ev`, 0x5A4E30
   `_ZN6SArrayI7CVectorED2Ev`** (`Core/SArrayTemplate.h`).
   Layout 0x10; badan: `numEntries=0`, `free(dataPtr)` +
   `dataPtr=nullptr` bila non-null, `numAlloced=0` selalu;
   elemen tak pernah di-destruct (TERAMATI). Adapter: alokasi
   terpisah per sisi (masing-masing free miliknya), bandingkan
   3 field sesudahnya; isi sesudah free tidak dibaca
   (use-after-free). Grid: data/null × counts 0/normal/
   0xFFFFFFFF. Batas jujur: "elemen tak di-destruct" hanya
   terbukti sejauh field + tidak crash — destruksi elemen
   hipotetis tak teramati dari luar untuk kedua instansiasi ini.
3. **IsBuildingPointerValid 0x33AC18
   `_Z22IsBuildingPointerValidP9CBuilding`**
   (`Renderer/MiscFree2.cpp`). Satu-satunya state:
   `CPools::ms_pBuildingPool` (global ter-export
   `_ZN6CPools16ms_pBuildingPoolE`, ada `rev_`-nya). Adapter
   memasang pool palsu identik per sisi (storage 8×0x60, flags,
   size), grid offset {-0x60,-1,0,1,31,32,33,0x5F,0x60,…,
   slot terakhir ±31/32, di luar size, jauh di luar} × pola flag
   {0, 0x7F, -1, -128, campuran} × size {8,1,0} + nullptr,
   lalu restore global. Ini menguji persis quirk-nya: stride
   0x60, jendela `diff%0x60<32`, flag int8≥0. Risiko rendah;
   global direstore, case ter-fork.
4. **SetIfIplIsRequired 0x33C798
   `_Z18SetIfIplIsRequiredRK9CVector2DPv`,
   SetIfIplIsRequiredReducedBB 0x33C8B8
   `_Z27SetIfIplIsRequiredReducedBBRK9CVector2DPv`**
   (`Buildings/IplStore.cpp`). Callback murni atas `IplDef`
   (0x34; bb +0x00, interior +0x2C, required +0x2E) kecuali
   global file-local `entityAreaCode` (0x8BE520, simbol lokal —
   tidak bisa di-resolve nama di sisi mana pun). Jalan keluar
   tanpa mengubah harness: set lewat satu-satunya penulisnya,
   `CIplStore::SetIplsRequired(pos, area)`, dengan
   `CIplStore::ms_pQuadTree` (`_ZN9CIplStore12ms_pQuadTreeE`)
   di-seed node nol per sisi — `ForAllMatching` titik
   (QuadTree.cpp 0x4F32F0) langsung return pada
   `m_pHead=nullptr`/`m_Depth=0` (TERAMATI dari source) — dan
   `CGame::currArea` (`_ZN5CGame8currAreaE`) dipin 0, z=0
   (<900). Grid: area {0,5} × interior {0,1} × required preset
   {0,1} × titik {tengah, 840/841, 850, 860/861, 900, 1000/1001,
   sudut, NaN} — membedakan shrink 140 vs 160 dan gerbang
   interior/area; bandingkan seluruh 0x34 byte def.
   Risiko/catatan: (a) bergantung perilaku `SetIplsRequired` +
   `ForAllMatching` node-kosong — kalau seeding gagal, case
   crash di child ter-fork dan tidak ada yang naik verified
   (aman, bukan false-pass); (b) `entityAreaCode` awal diasumsikan
   0 (BSS; hanya ditulis SetIplsRequired/LoadIpls per source) dan
   dikembalikan ke 0 sesudahnya — BELUM TERBUKTI di perangkat;
   (c) NaN lolos semua perbandingan (quirk TERAMATI) ikut diuji.
5. **__atexit_handler_wrapper 0x239F68** (`Core/NoSourceFree.h`).
   `if (fn) fn(fn)` — quirk x0 tak dibersihkan (TERAMATI).
   Adapter: handler perekam di libdtrev; nullptr = no-op;
   handler dipanggil sekali per sisi dengan argumen = alamat
   handler sendiri, dicek dua-duanya. Simbol lokal unik →
   fallback base+alamat ledger di sisi orig, `rev_…` di sisi rev.

## Parsial (28)

### e843419@* (27) — bukan thunk/PLT, bukan fungsi

TERAMATI (`Core/NoSourceFree.h/.cpp`, disasm target terkunci):
tiap simbol 8 byte = **satu instruksi load/store yang
dipindahkan out-of-line** + `b X+4` kembali ke tengah fungsi
induknya, dengan tepat satu branch masuk dari X. Bukan PLT
(tidak ada GOT/indireksi), bukan thunk (tidak meneruskan ke
fungsi lain). Konsekuensi A/B:

- **Tidak bisa dipanggil sebagai fungsi.** Sisi orig tidak
  pernah `ret` ke adapter: ia melanjutkan badan fungsi induk di
  X+4 dengan state register apa adanya (termasuk callee-saved
  x20/x21/x25/s11 yang ditimpa fragmen). Memanggilnya dari
  adapter = menjalankan sisa fungsi induk dengan register
  sampah. Sisi reversed sengaja `ret` sesudah instruksi yang
  sama (tidak ada fungsi induk untuk dilanjutkan) — ekuivalensi
  kelanjutan standalone memang BELUM TERBUKTI/tidak berlaku
  menurut header-nya sendiri.
- **Nama `@` di-strip build**: `build_apk.sh` mengecualikan
  simbol `@` dari `defined.txt` dan men-strip-nya dari arsip
  reversed, jadi `rev_e843419@…` tidak pernah ada; alias
  generator juga tidak memetakannya (demangled tak cocok).
  Yang bertahan: label mangled `NoSourceFree::Frag_*` di alamat
  yang sama.
- Yang **bisa** dicek di perangkat tanpa mengeksekusi: kata
  instruksi pertama identik orig (base+alamat ledger, nama
  unik) vs rev (`rev__ZN12NoSourceFree…Frag_…Ev`), dan kata
  kedua rev = `ret` (0xD65F03C0). Draft menyediakan case
  `e843_insn_identity` **tanpa daftar simbol DT_TEST** —
  bukti struktural+, tidak boleh menaikkan ke `verified`.
  Daftar 27 (alamat, instruksi, fungsi induk) ada di
  `NoSourceFree.h:65-91` dan tertanam di draft .cpp.

### atexit 0x239F80 — return value saja

`__cxa_atexit(wrapper, fn, __dso_handle)`, return diteruskan
(TERAMATI). Di harness fork+`_exit`, registrasi tidak teramati
(handler tak pernah jalan; DSO tujuan memang beda per sisi
secara desain). Draft membandingkan return (0) di dalam case
wrapper, **tanpa mengklaim** `atexit` di DT_TEST. Jebakan
resolusi: `dlsym(handle,"atexit")` bisa mengenai atexit libc
lewat dependensi libGTASA, bukan simbol lokal game (BELUM
TERBUKTI mana yang menang di perangkat) — draft memasang guard
jarak alamat orig `atexit − __atexit_handler_wrapper == 0x18`
(0x239F80−0x239F68) dan melewatkan cek bila guard gagal,
daripada false-pass. Opsi upgrade (tidak di-draft): fork
cucu + `exit()` + pipe untuk mengamati handler benar-benar
jalan; risikonya exit menjalankan semua dtor global game di
cucu (urutan LIFO: handler kita jalan duluan, tapi proses bisa
crash sesudahnya) — nilai buktinya kecil dibanding kerumitan,
wrapper-nya sendiri sudah ter-A/B penuh.

## Tidak bisa A/B terisolasi (26)

### __cxx_global_array_dtor* (25)

Compiler-generated destructor array global per TU, terdaftar
via `__cxa_atexit` arg=nullptr; masing-masing menghancurkan
array global spesifik di .bss/.data orig (mis. 0x232E84
TempColModels cut-obj, 0x2333EC garages, 0x233658 script
sprites, 0x233CD4/0x233E94 Events queues, 0x23445C AnimManager,
0x234884 Camera handShaker, 0x235AA8/0x235AD4/0x235B24/0x235B74
World players/sectors/repeatSectors/lodPtrLists, 0x235D58 hud,
0x235EC4 loadingscreen, 0x235F38 Radar blips, 0x236448/0x236490
FurnitureManager, 0x236ED8 PedGroup, 0x23755C TaskBasic,
0x237F7C Vehicle, 0x238EB4 fluff, 0x239094/0x2390C8 font
sprites, 0x239240 glass, 0x2398D4 specialfx marker array,
0x239BCC watercannon; TU DWARF per baris ledger). Tiga penghalang
sekaligus, masing-masing cukup untuk menggugurkan:

1. **Tidak teralamat per nama.** 17 dari 25 bernama persis
   `__cxx_global_array_dtor` (32 baris ledger berbagi nama itu
   lintas subsystem); `OrigSym` fallback mengambil baris
   **pertama** yang cocok (0x232464 Library/CRT) — jadi
   `pair("__cxx_global_array_dtor")` selalu menunjuk fungsi
   yang salah di sisi orig. Di sisi rev, definisi memakai
   suffix per-TU (`__cxx_global_array_dtor.WorldFree2` dst)
   untuk menghindari tabrakan, nama ledger polos tidak ada,
   dan `build_apk.sh` hanya meng-globalize simbol lokal yang
   unik (`uniq -u`) sehingga duplikat tetap lokal + disembunyi
   version script. Generator alias tidak memetakan (demangled
   beda). Preseden: wave 11/13 mengecualikan dtor TU-static
   duplikat dengan alasan yang sama ("not addressable by name").
   Yang namanya unik di ledger (.12, .2, .6, .8) pun sisi rev-nya
   bersuffix TU, jadi `pair()` tetap gagal di sisi rev.
2. **State awal asimetris.** Sisi orig: array sudah
   ter-konstruksi oleh init_array saat dlopen. Sisi rev:
   init_array di-neuter (`neuter_init.py`) → array nol/BSS,
   tidak pernah ter-konstruksi. Menghancurkan keduanya bukan
   membandingkan perilaku yang sama; dtor elemen bisa
   free/delete pointer yang di satu sisi hidup dan di sisi lain
   nol.
3. **Destruktif & tak teramati.** Tidak ada return, tidak ada
   argumen; efeknya teardown global hidup (di child ter-fork
   memang tidak merusak proses induk, tapi sesudahnya state
   game di child itu hancur untuk cek berikutnya, dan tidak ada
   output yang bisa dibandingkan selain "tidak crash").

Rekomendasi: tetap `reversed`, alasan dicatat (level "Untested"
README device-test). Bukti yang sudah ada: host tests +
structural. Jalan satu-satunya yang bermakna — harness
address-based (orig base+alamat per baris + rev nama bersuffix)
**dan** seeding ulang array global per sisi sebelum dtor —
di luar pola adapter sekarang dan tetap rapuh (butuh tahu
layout + isi sah tiap array); tidak diusulkan.

### __on_dlclose 0x231AA0

`__cxa_finalize(__dso_handle)` (TERAMATI): menjalankan **semua**
handler/dtor global terdaftar milik DSO. Sisi orig = teardown
seluruh global game; sisi rev = handler libdtrev (init
di-neuter, hampir kosong). Asimetris, destruktif, tanpa return
— sama seperti dtor di atas tapi untuk semua sekaligus. Smoke
"tidak crash di child" mungkin, tapi bukan bukti perilaku dan
tidak layak `verified`. Tetap `reversed`.

## Ringkasan untuk koordinator

- **Bisa A/B langsung: 8** — draft case `gameother/
  matrix_free_ops` (2), `sarray_dtors` (2), `building_ptr_valid`
  (1), `ipl_required_callbacks` (2), `atexit_wrapper` (1).
  Tinggal pindah .cpp ke `native/tests/` (ganti include jadi
  `../framework.h`) dan jalankan di perangkat.
- **Parsial: 28** — 27 e843419 (case identitas instruksi tanpa
  klaim simbol) + `atexit` (return-only + guard resolusi,
  tanpa klaim).
- **Tidak bisa: 26** — 25 global array dtor + `__on_dlclose`;
  tetap `reversed` dengan alasan di atas.
- Tidak ada signature yang dikarang: semua prototipe dari
  header source/ledger; satu-satunya asumsi BELUM TERBUKTI yang
  memengaruhi hasil adalah `entityAreaCode` awal = 0 dan
  resolusi `atexit` orig (keduanya dijaga/dicatat di draft).
