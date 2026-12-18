# Array-dtor bodies batch16 — 6 bare-ret + pointers[4] (7 baris batch15)

Worker host batch16, HEAD `30e4cf4`. ADB mati: tidak ada perangkat,
tidak commit. Basis `proposals/batch15/array-dtor-mapping.md` (7 baris
belum terbukti). Status verified tidak berubah dari pekerjaan ini;
klaim di bawah siap run perangkat, **bukan** verified.

## Badan source baru (7)

Pola 13 bare-ret lama: badan kosong asm-label bersufiks TU
(`__attribute__((used)) static void … asm("__cxx_global_array_dtor.<TU>")`,
pola PCPlantsMgrFree/Effect2dFree), ditaruh di chunk global-ctor yang
sudah merepresentasikan TU-nya (L03 DtorId / L05 string atexit).
Registrasi `__cxa_atexit` lama (DtorId L03, string L05) **tidak diubah**
— identitas registrasi wave26 tetap; badan ini hanya memberi simbol
callable unik per baris untuk `pairAt` qualified.

| Alamat | TU DWARF | Badan rev baru | Lokasi |
|---|---|---|---|
| `0x2329C4` | FrontEnd/TouchInterface.cpp | `__cxx_global_array_dtor.TouchInterface` | `source/library/global_ctors/L03GlobalCtors.cpp` (akhir namespace) |
| `0x232C34` | FrontEnd/WidgetListShop.cpp | `__cxx_global_array_dtor.WidgetListShop` | idem |
| `0x2332A0` | Control/gamelogic.cpp | `__cxx_global_array_dtor.GameLogic` | idem |
| `0x236B80` | Peds/Gangs.cpp | `__cxx_global_array_dtor.Gangs` | `source/library/global_ctors/L05GlobalCtors.cpp` (akhir namespace) |
| `0x237320` | Peds/PedTaskRecord.cpp | `__cxx_global_array_dtor.PedTaskRecord` | idem |
| `0x238280` | Vehicles/VehicleAnimGroupData.cpp | `__cxx_global_array_dtor.VehicleAnimGroupData` | idem |
| `0x232464` | Android/OSWrapperInt.cpp | `gtasa_lib_l44::GlobalArrayDtor_pointers` (`_ZN13gtasa_lib_l4424GlobalArrayDtor_pointersEv`) | `source/library/os_base/L44LibStringUtils.cpp` (+header diperbarui: bukan lagi deklarasi saja) |

- 6 bare-ret: badan kosong; asli `ret` polos 4B (TERAMATI wave30/
  batch15), array pemiliknya BELUM TERBUKTI (dicatat di komentar).
- `GlobalArrayDtor_pointers` (128B, non-bare-ret): cermin
  `GlobalArrayDtor_OSWrapperInt` (.42) untuk `pointers[4]`, elemen
  `0x78`, hanya OSArray member `+0x28/+0x2C` di-nol-kan dan
  `free(ptr@+0x30)` bila non-null lalu ptr di-nol-kan, elemen 3..0,
  daun `free` saja (TERAMATI disasm, batch8 `B-gdtor-fragmen.md`).
  Jadwal store interleaved dicerminkan dari badan .42 — INFERENSI
  penjadwalan identik; case di bawah membandingkannya orig vs rev
  per panggilan `free`, jadi beda jadwal = gagal tertutup, bukan
  lulus diam-diam.

## Klaim qualified terdaftar (7, klaim lain tidak diubah)

- `device-test/native/tests/test_wave30.cpp`,
  `wave30/w30_array_dtor_bare_ret`: 13 → **19 klaim** (seluruh
  bare-ret keluarga ini). Tambahan `__cxx_global_array_dtor@0x2329C4`,
  `@0x232C34`, `@0x2332A0`, `@0x236B80`, `@0x237320`, `@0x238280`
  dengan baris `pairAt` ke `rev___cxx_global_array_dtor.<TU>` masing-
  masing; metode lama utuh (opcode `ret` kedua sisi + panggil +
  segment-diff RW nol di luar slot DT_JMPREL). Header file
  diperbarui (6 itu kini berbadan source, bukan lagi tak diklaim).
- `device-test/native/tests/test_batch8_gdtor.cpp`, case baru
  `batch8/b_gdtor_pointers`, klaim `__cxx_global_array_dtor@0x232464`,
  `pairAt(0x232464, rev__ZN13gtasa_lib_l4424GlobalArrayDtor_pointersEv)`,
  storage `pointers`/`rev_pointers`. Pola persis case .42 yang sudah
  ada (seed identik + sentinel, GOT `free` dipatch perekam urutan+
  zero-mask, skenario hadir/absen + mutasi, segment-diff di luar
  `pointers`, fail-closed tanpa patch). Satu-satunya sentuhan ke
  machinery lama: perekam `RecFree` membaca geometri aktif
  `g_recElem/g_recOffA/g_recOffB` (default = gamepads, di-set case
  pointers lalu dipulihkan) — perilaku/klaim .42 tidak berubah.
  Alasan tidak di wave30: pointers bukan bare-ret, pola sahnya
  batch8; wave30 hanya untuk 6 bare-ret.

Sesudah ini keluarga `__cxx_global_array_dtor` 46 baris: 46/46
terklaim qualified (39 lama + 7 ini), 0 belum terbukti di host.
Run perangkatnya tetap BELUM TERBUKTI untuk semuanya.

## Verifikasi host (TERAMATI)

- Kompilasi host (`g++ -std=c++17 -O1 -Wall -Wextra -c`) **dan**
  arm64 (`aarch64-linux-android26-clang++`, NDK 26.2.11394342, flag
  sama) lolos tanpa warning untuk 5 file diubah:
  `L03GlobalCtors.cpp`, `L05GlobalCtors.cpp`, `L44LibStringUtils.cpp`,
  `test_wave30.cpp`, `test_batch8_gdtor.cpp`.
- `llvm-nm` objek arm64: 6 simbol bare-ret terdefinisi `t` unik
  (masing-masing tepat 1 situs definisi di `source/`), dan
  `llvm-objdump -d` menunjukkan tiap badan tepat satu instruksi
  `d65f03c0 ret`. Simbol `t` unik ter-globalize build_apk.sh menjadi
  `rev___cxx_global_array_dtor.<TU>` seperti 13 lama.
- `llvm-nm -S`: `_ZN13gtasa_lib_l4424GlobalArrayDtor_pointersEv`
  terdefinisi `T`, ukuran `0x80` (128B, sama dengan ledger dan badan
  .42); host `nm` juga `T` (sebelumnya `U`/stub `.comm`).
- `python3 device-test/tools/gen_includes.py` lolos:
  `cases=16077 symbols=26446` (sebelum edit adapter) →
  `cases=16078 symbols=26453 ledger=18265` (+1 case pointers,
  +7 klaim qualified persis; tidak ada klaim ganda/bare ditolak).
  File hasil generate tidak ter-track berubah di git.
- `git diff`: 6 file (3 source `.cpp`, 1 header, 2 adapter) +
  ringkasan ini; tidak ada baris klaim lama yang terhapus
  (yang terhapus hanya komentar header wave30 + 3 baris perekam
  batch8 yang digeneralisasi di atas). File worker batch16 lain
  tidak disentuh.

## Sisa untuk integrator

- Run perangkat terfilter `w30_array_dtor_bare_ret` +
  `b_gdtor_pointers` (dan regresi `b_gdtor_oswrapperint` sesudah
  generalisasi perekam) sebelum status apa pun naik.
- Bila mask jadwal pointers orig ≠ rev, badan rev perlu jadwal
  store persis disasm `0x232464` (bukan cermin .42) — hasil akhir
  field tetap sama, yang beda hanya urutan store terhadap `free`.
