# Audit sisa belum-verified — gtasa-reversed-mobile (HEAD 2705d6c)

Status ledger saat audit: **verified 12.636 / 18.265 (69,18%)**, sisa
**5.629 baris** berstatus `reversed` (game 4.624 + library/CRT 1.005).
Audit ulang sesudah wave20–26 (audit sebelumnya di b3406e8, sesudah
wave20). Audit ini hanya membaca file; tidak ada build/run/commit.

Snapshot: klaim adapter dihitung dari `device-test/native/tests/*.cpp`
**pada HEAD 2705d6c** (bukan working tree — saat audit ada modifikasi
belum-commit di `test_wave26.cpp` dari worker paralel, +24 klaim
`_GLOBAL__sub_I_*`; bila itu mendarat, A1 naik 1.419 → 1.443).
Proposal dihitung dari disk saat audit (108 .md + 101 .cpp, untracked).

## Metode (TERAMATI, dihitung dari file di repo)

- Sisa = baris `status != verified` di `ledger/functions-arm64.csv`;
  hitungan per **baris ledger**, bukan nama unik (7 nama mangled
  duplikat = 38 baris ekstra, terbesar `__cxx_global_array_dtor` ×32).
- **Klaim adapter** = mangled di daftar `DT_TEST(...)`
  `native/tests/*.cpp` (regex sama dengan `tools/gen_includes.py`):
  HEAD punya 14.427 case, 15.645 simbol unik diklaim, 3.009 di
  antaranya sisa belum-verified, 12.636 verified (semua verified
  terdaftar), 0 klaim di luar ledger.
- **A1 belum-run** = klaim sisa yang case-nya belum pernah jalan di
  perangkat: klaim baru sesudah run terakhir (c9a8b13, wave19
  parsial) + grup pending wave19 yang belum sempat run karena ADB
  putus (emuimm/gl2/libalc/library/rwstuff/rwstuff_vis/worldaudio,
  dihitung hanya bila klaim satu-satunya dari `test_wave19.cpp`).
  Metode ini mereproduksi persis angka audit lama di b3406e8
  (A1 599, A2 1.590).
- **A2 never-pass** = klaim sisa lain: sudah terdaftar sebelum/
  sesudah wave19 dan ikut run, belum pernah lulus. Label ini
  INFERENSI dari riwayat gelombang di `RESULTS.md` (run terfilter),
  bukan bukti per-simbol.
- **Klasifikasi proposal** = baris tabel di `proposals/*/*.md`
  (105 file slice; 3 file akar AUDIT-SISA/GLOBAL-CTOR/ZL-ALIAS tidak
  ikut) yang memuat alamat ledger atau mangled + sel tier
  langsung/bisa/penuh/L/A (tier A), parsial/gate/P/B (tier B), atau
  tidak/tidak-bisa/T/C (tier C). Terdeteksi 3.423 baris sisa
  terklasifikasi. Format tabel antar-worker beda, jadi bucket F
  berarti "tidak terdeteksi", bukan bukti belum pernah
  diklasifikasi manusia.
- Bucket saling eksklusif, prioritas A1 → A2 → B → C → D → E → F,
  dengan tiga penyesuaian terdokumentasi:
  1. **B/E drop yang sudah diputuskan worker wave21–23** masuk C,
     bukan B/E: `NvAPKSize`/`NvAPKClose` (sentinel stub-vs-AAsset
     divergen, dibuang wave21+23) dan 4 gate RenderWare
     `StalacTiteAlloc`/`StalacMiteAlloc`/`_rxChaseDependencies`/
     `textureCompare` (dibuang wave22, klaim langsungnya gate/
     skeleton).
  2. **Draft-claim tanpa tier terdeteksi masuk C** (143 baris):
     draft `proposals/**/*.cpp` mengklaimnya tapi .md pendamping
     tidak memberi tier per baris; wave21 mencatat sisa klaim draft
     "hampir semuanya parsial/gate/skeleton" dan wave22/23/25 sudah
     mengintegrasikan subset langsungnya. INFERENSI, bukan tier
     teramati per baris.
  3. **Pola D** = tier C, atau `_GLOBAL__sub_I_*`,
     `__cxx_global_array_dtor*`, fragmen `e843419@…`, `Java_…` JNI,
     atau D0 deleting-dtor tanpa tier A/B. Pola `_ZL` TIDAK lagi
     otomatis D: infra alias wave22/24 membuktikan `_ZL` murni bisa
     A/B by-name (212 sisa `_ZL` kini di A1), jadi `_ZL` sisa
     mengikuti tier-nya.

## Ringkasan bucket (5.629 sisa)

| Bucket | Jumlah | Arti |
|---|---:|---|
| A1 adapter terdaftar, belum pernah run | **1.419** | pending wave19 295 + wave20 304 + wave21 78 + wave22 301 + wave23 134 + wave24 186 + wave25 113 + wave26 8 |
| A2 adapter terdaftar, never-pass | **1.590** | 560 di antaranya punya varian case baru belum-run (HUD mode-5 214, vehicle mode-3 189, save 59, ped mode-3 47, platform 42, tasks 7, core/lib 2) |
| B draft proposal siap integrasi | **0** | pool draft langsung habis; 232 klaim draft belum terintegrasi semuanya parsial/gate/tanpa-tier (84 tier B + 143 tanpa tier + 2 NvAPK drop + 3 D0) |
| C parsial (tier B + draft-parsial + drop) | **1.363** | tier B terdeteksi 1.216 + draft tanpa tier 143 + drop B/E 6 (tumpang tindih 2); hanya sebagian jalur aman/teramati |
| D tidak-bisa (tier C + pola) | **374** | tier C 301 + pola-saja 73; rincian di bawah |
| E desain bisa, tanpa draft/adapter | **2** | `CTempColModels::Shutdown` (Collision), `BreakableStreamWrite` (Entity/Physics) |
| F belum ada adapter/klasifikasi terdeteksi | **881** | termasuk 73 `_ZL` tanpa tier; lihat catatan |
| **Total** | **5.629** | |

**Klaim adapter total belum run: 1.979 klaim sisa** (A1 1.419 klaim
baru/pending + 560 varian never-pass) dalam **894 case** belum jalan
(835 case baru sesudah c9a8b13 + 59 case pending wave19). Ini satu-
satunya potensi kenaikan verified tanpa menulis adapter baru.

Delta vs audit lama (b3406e8): A1 599 → 1.419 (+820 = wave21–26),
A2 tetap 1.590, B 278 → 0, E 417 → 2 (pool desain/draft langsung
sudah diambil wave21/22/23/25), F 1.507 → 881 (slice library2
01/03/06/08/09, saveloadetc 04, dan fclass kini ada), C 564 → 1.363
dan D 674 → 374. Kenaikan C bukan kemunduran: klasifikasi baru
memindahkan baris yang dulu F/E/pattern-D menjadi parsial
terdeteksi (terutama global-ctor 95 parsial, fclass/library2), dan
infra `_ZL`/global-ctor mengeluarkan 212+8 baris dari D ke A1.

## Plafon realistis

| Skenario | Verified | % | Syarat |
|---|---:|---:|---|
| Satu run perangkat, perkiraan kasar | ±13.428–13.823 | 73,5–75,7% | INFERENSI: 40–60% dari 1.979 klaim belum-run lulus (basis: wave19 lulus 3.078/6.203 = 49,6% case terfilter; infra baru `_ZL`/GOT global-ctor belum terbukti di perangkat, jadi rentang lebar) |
| Semua klaim belum-run lulus | 14.617 | 80,03% | A1 1.419 + varian A2 560 + E 2 lulus semua — plafon run ini, bukan perkiraan |
| Seluruh adapter terdaftar lulus | 15.647 | 85,67% | + sisa A2 1.030 never-pass tanpa varian baru; butuh triage fixture berulang, bukan satu run |
| Tanpa menyentuh C+D sama sekali | 16.528 | 90,49% | plafon absolut bila F 881 semuanya ternyata bisa dan lulus — tidak realistis, F didominasi GL/interior/state-hidup |
| Sisa C+D | 1.737 | 9,51% | hanya bergerak dengan infra/kebijakan baru (GL emu, cache/IMG asli, JNIEnv hidup, pembekuan waktu, kebijakan global-ctor/array-dtor, pairAt + raise manual nama duplikat) |

Kesimpulan plafon: gelombang adapter rutin sudah habis (B+E = 2).
Kenaikan berikutnya murni dari (1) run perangkat 894 case,
(2) triage fixture A2, (3) klasifikasi F, lalu keputusan infra
untuk C/D. Tanpa infra baru, plafon keras 85,67% dan itu pun
menuntut semua never-pass akhirnya lulus.

## Per subsistem / library

Kolom: A1 belum-run · A2 never-pass · B draft · C parsial ·
D tidak-bisa · E desain · F belum-terdeteksi.

| Grup | Total | Verified | Sisa | A1 | A2 | B | C | D | E | F |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| RenderWare | 2341 | 818 | 1523 | 649 | 400 | 0 | 168 | 10 | 0 | 296 |
| World/Streaming | 887 | 397 | 490 | 123 | 61 | 0 | 101 | 4 | 0 | 201 |
| Core/Math | 1364 | 941 | 423 | 65 | 11 | 0 | 223 | 70 | 0 | 54 |
| Vehicle | 749 | 438 | 311 | 29 | 224 | 0 | 48 | 10 | 0 | 0 |
| Platform/Input | 991 | 703 | 288 | 15 | 148 | 0 | 57 | 22 | 0 | 46 |
| Audio | 820 | 536 | 284 | 68 | 33 | 0 | 139 | 9 | 0 | 35 |
| Ped | 896 | 651 | 245 | 10 | 227 | 0 | 5 | 3 | 0 | 0 |
| HUD/UI | 1147 | 903 | 244 | 21 | 213 | 0 | 4 | 6 | 0 | 0 |
| Game/Other | 620 | 422 | 198 | 12 | 21 | 0 | 4 | 60 | 0 | 101 |
| LIB OpenAL Soft | 424 | 234 | 190 | 104 | 5 | 0 | 15 | 1 | 0 | 65 |
| LIB global ctors / other | 143 | 0 | 143 | 8 | 0 | 0 | 93 | 42 | 0 | 0 |
| Entity/Physics | 156 | 27 | 129 | 13 | 42 | 0 | 51 | 5 | 1 | 17 |
| LIB OSWrapper Android | 168 | 42 | 126 | 53 | 0 | 0 | 69 | 4 | 0 | 0 |
| LIB jpeg | 210 | 91 | 119 | 37 | 8 | 0 | 35 | 0 | 0 | 39 |
| LIB mpg123 | 272 | 160 | 112 | 94 | 0 | 0 | 5 | 0 | 0 | 13 |
| LIB nv libs | 160 | 70 | 90 | 21 | 0 | 0 | 56 | 13 | 0 | 0 |
| Models | 223 | 138 | 85 | 15 | 0 | 0 | 56 | 14 | 0 | 0 |
| Collision | 148 | 69 | 79 | 9 | 44 | 0 | 22 | 2 | 1 | 1 |
| Events | 929 | 858 | 71 | 27 | 1 | 0 | 19 | 24 | 0 | 0 |
| LIB game service | 88 | 17 | 71 | 0 | 7 | 0 | 17 | 47 | 0 | 0 |
| FX | 437 | 380 | 57 | 2 | 1 | 0 | 48 | 4 | 0 | 2 |
| LIB libpng | 438 | 383 | 55 | 13 | 29 | 0 | 13 | 0 | 0 | 0 |
| Tasks | 3852 | 3801 | 51 | 0 | 35 | 0 | 4 | 12 | 0 | 0 |
| Weapons | 101 | 51 | 50 | 1 | 4 | 0 | 40 | 5 | 0 | 0 |
| LIB war_media | 50 | 2 | 48 | 7 | 0 | 0 | 41 | 0 | 0 | 0 |
| SaveLoad | 159 | 119 | 40 | 0 | 40 | 0 | 0 | 0 | 0 | 0 |
| AI/Population | 32 | 4 | 28 | 17 | 10 | 0 | 1 | 0 | 0 | 0 |
| LIB OSWrapper base | 76 | 48 | 28 | 6 | 0 | 0 | 12 | 1 | 0 | 9 |
| Animation | 277 | 254 | 23 | 0 | 20 | 0 | 3 | 0 | 0 | 0 |
| LIB zlib | 76 | 56 | 20 | 0 | 3 | 0 | 14 | 3 | 0 | 0 |
| LIB OSWrapper other | 3 | 0 | 3 | 0 | 0 | 0 | 0 | 3 | 0 | 0 |
| Scripting | 12 | 10 | 2 | 0 | 2 | 0 | 0 | 0 | 0 | 0 |
| Camera | 9 | 7 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 2 |
| Mobile UI | 7 | 6 | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 0 |

Bucket library mengikuti fungsi `bucket()` di
`tools/generate_ledger.py` (dari `source_file_dwarf`), sama seperti
tabel "By library" di `docs/PROGRESS.md`.

## Rincian pola khusus (tumpang tindih antar-baris)

| Pola | Sisa | A1 | A2 | C | D | F | Catatan |
|---|---:|---:|---:|---:|---:|---:|---|
| TU-static `_ZL…` | 390 | 212 | 6 | 94 | 5 | 73 | infra alias wave22/24 terbukti di host, BELUM TERBUKTI di perangkat; sisa belum-terklaim 172 (RW 89, jpeg 56, nv 11, lain 16) mayoritas GL/JNI/state-hidup menurut header wave24 |
| `_GLOBAL__sub_I…` | 147 | 8 | 0 | 95 | 44 | 0 | subset murni 8 diklaim wave26 (GOT atexit); sisanya parsial/tidak per library2 05/06 + GLOBAL-CTOR.md. Modifikasi belum-commit +24 klaim tidak dihitung |
| `__cxx_global_array_dtor…` | 46 | 0 | 0 | 0 | 46 | 0 | nama duplikat antar-TU; `gen_includes.py` menolak klaim DT_TEST nama duplikat, `pairAt` ada di framework tapi belum ada case yang memakainya dan raise-nya manual per baris |
| D0 deleting dtor | 137 | 37 | 0 | 25 | 75 | 0 | 500 D0 sudah verified; sisa ini kelas trap 4-byte/abstrak/tak terkontruksi di harness |
| fragmen `e843419@…` | 27 | 0 | 0 | 0 | 27 | 0 | semua Game/Other, 8 byte, tanpa simbol asli untuk di-dlsym |
| `Java_…` JNI | 4 | 2 | 0 | 1 | 1 | 0 | 2 diklaim wave25; sisa butuh JNIEnv/JavaVM hidup |
| nama mangled duplikat | 45 | 0 | 0 | 2 | 39 | 4 | `__cxx_global_array_dtor` 39 + jpeg `_ZL` 6; klaim by-name akan menaikkan baris yang salah, jalur sah hanya pairAt + raise manual |

## Catatan bucket lain

- **A1 1.419** terkonsentrasi RenderWare 649 (wave22 301 + wave24
  `_ZL` 186 + pending rwstuff/emuimm/gl2), World/Streaming 123,
  OpenAL 104, mpg123 94. Tiga infra baru belum terbukti di
  perangkat: alias `_ZL` (wave24), patch GOT `__cxa_atexit`
  (wave26), dan fabrikasi world-globals RW (wave20/22) — kegagalan
  infra akan memblokir klaim per keluarga, bukan per simbol.
- **A2 1.590** terkonsentrasi RenderWare 400, Ped 227, Vehicle 224,
  HUD/UI 213, Platform/Input 148. Per file klaim tunggal terbesar:
  `test_wave15_rw.cpp` 325, `test_wave15_hud.cpp` 214,
  `test_wave14.cpp` 189, `test_wave17.cpp` 143, `test_wave13.cpp`
  132, `test_wave18.cpp` 115. Ini masalah fixture/seeding, bukan
  ketiadaan adapter; 560 sudah punya varian baru di A1-run ini.
- **C parsial 1.363** terbesar: Core/Math 223, RenderWare 168,
  Audio 139, World/Streaming 101, global ctors 93, OSWrapper
  Android 69. Jangan diklaim sebelum infra pendukungnya ada
  (cache/IMG asli, GL emu, seed global file-scope, pembekuan
  waktu, JNI hidup) — lulus case parsial menaikkan ledger
  melebihi buktinya.
- **F 881**: RenderWare 296, World/Streaming 201, Game/Other 101,
  OpenAL 65, Core/Math 54, Platform/Input 46, jpeg 39. Kelas
  terbesar: tanpa-class 448, CCheat 35, Interior_c 34,
  CAudioEngine 27, CPhysical/CGame/CShadows 18. Sebagian F adalah
  slice yang klasifikasinya tidak berbentuk tier-per-baris
  (library1 jpeg/OpenAL, FX, interior/cheat/shadow) — kemungkinan
  besar mayoritas parsial/tidak, tapi itu INFERENSI dari contoh
  teratas, bukan klasifikasi terukur. F tidak boleh dihitung
  sebagai potensi bisa sebelum worker klasifikasi menulis tier
  per baris.

## Rekomendasi urutan berikutnya (termurah dulu)

1. **Run perangkat saja, nol kode baru** (butuh ADB): 894 case
   belum-run, 1.979 klaim sisa. Urutan grup: pending wave19 dulu
   (paling lama), lalu wave20–26, varian A2 terakhir per keluarga
   crash. Hasil run ini menentukan apakah infra `_ZL`/GOT/RW-globals
   sah di perangkat.
2. **Triage fixture A2** per keluarga crash terbesar (RW plugin,
   HUD, vehicle, ped, platform) dari hasil run langkah 1 —
   perbaikan seeding, bukan adapter baru.
3. **Adapter E sisa 2** (`CTempColModels::Shutdown`,
   `BreakableStreamWrite`) — trivial, sekalian gelombang triage.
4. **Spawn worker klasifikasi F 881**, mulai RenderWare 296 +
   World/Streaming 201 + Game/Other 101, format .md wajib alamat +
   tier per baris agar audit berikutnya bisa menghitung persis.
   Ekspektasi jujur: sebagian besar akan jatuh ke C/D.
5. **C 1.363 + D 374 terakhir**: hanya bergerak bila ada infra/
   kebijakan baru — pairAt + raise manual membuka ≤45 nama
   duplikat, kebijakan global-ctor/array-dtor ±185, GL/cache/
   waktu/JNI untuk parsial. Keputusan koordinator/Farhan, bukan
   gelombang adapter rutin.
