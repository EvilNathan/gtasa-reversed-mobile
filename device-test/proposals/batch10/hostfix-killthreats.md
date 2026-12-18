# Host fix — 3 target `CTaskAllocatorKillThreats*` merah

Tanggal: 2026-12-19 ±01:29–01:35 WIB. HEAD `7ede7ab`, ADB offline
(tidak ada perangkat), tidak ada commit/push. Lanjutan
`host-suite.md` (1.309/1.313; 3 dari 4 merah di keluarga ini,
1 lagi `test_lib_l29_nv_libs` di luar tugas ini).

**Hijau host BUKAN verified.** Verified tidak berubah (12.636).

## Hasil

Ketiga target **hijau berulang** sesudah perbaikan di bawah:
5× run serial masing-masing exit 0 (`... OK`), `ctest -R
kill_threats` 3/3 Passed, dan build ASan manual ketiganya
exit 0 tanpa laporan. Suite penuh tidak dijalankan ulang di
tugas ini (build inkremental 3 target saja), jadi angka suite
baru **BELUM TERBUKTI** — ekspektasi 1.312/1.313 bila
`l29_nv_libs` masih merah, itu inferensi, bukan hasil run.

## Akar masalah (TERAMATI): bug test, bukan bug reversed, bukan UB

Isolasi test jebol di level linker:

1. Ketiga source keluarga ini punya `NoneTaskShell :
   CTaskSimple` (shell stack yang vptr-nya ditimpa vtable
   `CTaskSimpleNone`). Vtable shell mereferensi 7 simbol yang
   **tidak di-stub** di ketiga test:
   `CTaskSimple::CTaskSimple()` C2, `~CTaskSimple()` D2
   (test hanya men-stub C1/D1), `CTaskSimple::SetPedPosition`,
   `CTaskSimple::GetSubTask() const`,
   `CTaskSimple::IsSimpleTask() const`, `CTask::Serialize`,
   `CTask::StopTimer`. Enumerasi `nm -u` source+test vs definisi
   test+`collision_stubs` menunjukkan persis 7 simbol hilang
   yang sama di ketiga test.
2. Simbol hilang itu menarik `Task.cpp.o` keluar dari
   `libgtarev.a`; kaskade dependensinya menarik object asli
   lain (`PedGroupIntelligence.cpp.o`, `Entity`, `Ped`, …).
   Definisi **strong** object asli menimpa recording fake
   **weak** di test (aturan weak-vs-strong; `--allow-multiple-
   definition` tidak menolong), jadi fake tidak pernah dipanggil.
3. Akibatnya kode asli jalan di atas ped/intel palsu:
   - `basic` + `driveby`: segfault di ctor pertama. ASan
     (build manual /tmp, sebelum fix): `SEGV READ 0x10` di
     `CEntity::RegisterReference` ← ctor allocator ←
     `main` baris 321 (`basic`) / 344 (`driveby`).
   - `basic_random_group`: ctor base ter-stub jadi tidak crash,
     tapi `FlushTasks` asli jalan di intel palsu dan fake tidak
     mencatat apa-apa → `g_flushOffsets.size() == 0 != 2`,
     assert baris 385.
4. Bukti pendukung: sebelum fix binary ±6,1 MB dan
   `nm` menunjukkan `FlushTasks`/`RegisterReference`/`IsAlive`
   sebagai `T` (strong asli); `ld -y` menunjukkan definisi dari
   `libgtarev.a(PedGroupIntelligence.cpp.o)`. Test tetangga
   hijau `test_task_allocator_kill_on_foot` (493 KB) men-stub
   C2/D2 dan fake-nya tetap `W`. Sesudah fix binary ketiga
   target ±511 KB dan fake kembali `W`.

INFERENSI riwayat: test ini kemungkinan hijau saat ditulis
(Wave F `968dec3`), lalu makin banyak class ter-reverse masuk
`gtarev` sehingga kaskade object asli makin jauh sampai
menimpa fake yang kritis. Tidak diverifikasi dengan checkout
lama.

## Perbaikan (hanya 3 file test keluarga ini, source tidak diubah)

Ditambah 7 weak stub inert yang sama ke:

- `tests/test_task_allocator_kill_threats_basic.cpp` (+38 baris)
- `tests/test_task_allocator_kill_threats_driveby.cpp` (+36 baris)
- `tests/test_task_allocator_kill_threats_basic_random_group.cpp`
  (+36 baris)

Isi: C2/D2 (di `driveby`/`random_group` mencatat `N`/`n` ke
`g_order` sama seperti C1/D1, karena C2/D2-lah yang benar-benar
dipanggil untuk shell dan string order yang di-assert
mengharapkannya; di `basic` C2 meng-nol-kan `+0x8` sama seperti
stub C1 yang ada), plus `SetPedPosition`/`GetSubTask`
(nullptr)/`IsSimpleTask` (true)/`Serialize`/`StopTimer` inert —
tidak pernah dipanggil karena vptr shell ditimpa sebelum dipakai.
Weak mengikuti konvensi repo (simbol sudah ter-reverse), dengan
komentar penyebab di tiap file. Tidak ada assert yang diubah
atau dilemahkan.

Catatan: `tests/test_lib_l29_nv_libs.cpp` juga termodifikasi di
working tree — itu bukan perubahan tugas ini (worker paralel),
tidak disentuh.

## Bukti hijau (TERAMATI)

```sh
cmake --build build-host -j2 --target \
  test_task_allocator_kill_threats_basic \
  test_task_allocator_kill_threats_driveby \
  test_task_allocator_kill_threats_basic_random_group   # exit 0
# 5x serial: ketiganya "... OK" exit 0 tiap run
ctest --test-dir build-host -R kill_threats --output-on-failure
# 100% tests passed, 0 tests failed out of 3
```

ASan manual di `/tmp` (test + source keluarga diinstrumentasi
`-fsanitize=address -g -O1`, link pola CMake yang sama):
ketiganya `OK` exit 0, `detect_leaks=0`. Percobaan
ASan+UBSan gagal bukan karena bug: UBSan vptr-check
mereferensi typeinfo task stack (`_ZTI20CTaskComplexSequence`
dll.) sehingga menarik lagi kaskade object asli — artefak
sanitizer pada pola fake ini, dicatat agar tidak diulang.

Test allocator tetangga (`attack`, `kill_on_foot`, `retreat`,
`player_command_attack`, `player_command_retreat`) tetap hijau.
Kompilasi arm64 tidak dicek: yang diubah hanya file test host,
bukan source yang masuk build Android.

## Batas / tindak lanjut

- Suite penuh belum di-run ulang; klaim angka suite baru
  menunggu run `ctest` penuh (dan triase `l29_nv_libs`).
- Pola rapuh yang sama bisa laten di test lain: fake weak +
  simbol tak ter-stub = kaskade object asli menimpa fake tanpa
  error link. `NoneTaskShell` hanya ada di 3 source keluarga
  ini (grep), tapi shell/stub tak lengkap bentuk lain tidak
  diaudit di tugas ini.
