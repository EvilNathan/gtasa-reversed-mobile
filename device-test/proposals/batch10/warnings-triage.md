# Triase warning build host — HEAD `8defc66` (fix di atas `cef1eee`)

Tanggal: 2026-12-19 ±01:39–02:05 WIB. Konteks: build inkremental
di `host-suite.md` mencatat 663 baris `warning:`. Itu hanya file
yang terkompilasi ulang pada run inkremental tersebut. Triase ini
mengompilasi ulang **semua** TU di luar tree (objek ke `/tmp`,
tree tidak disentuh selain 1 fix di bawah) dengan flag persis
build host, lalu sapuan tambahan `-Wall -Wextra`.

Hijau host bukan verified; triase ini tidak menaikkan verified
dan tidak memakai perangkat (ADB offline). Tidak ada commit/push
dari tugas ini; integrator yang memutuskan.

## Metode (TERAMATI)

```sh
# 2.639 file: source/**/*.cpp (1.323) + tests/**/*.cpp (1.316)
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -c <file> -o /tmp/.../<hash>.o   # -P4, 13m34s, 0 gagal
c++ -O1 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra -fsyntax-only <file> # -P4, 5m23s
# c++ (Ubuntu 13.3.0) 13.3.0
```

Penting: build host **tidak** memakai `-Wall`/`-Wextra`
(`build-host/CMakeFiles/gtarev.dir/flags.make`:
`CXX_FLAGS = -O3 -DNDEBUG -std=gnu++17`), jadi 663 baris itu
hanya warning default GCC pada `-O3`. Kelas `unused-*`/
`sign-compare`/`maybe-uninitialized` baru terlihat di sapuan
kedua. Catatan metode sapuan kedua: `-fsyntax-only` tidak
memancarkan `used but never defined` dan melemahkan
`maybe-uninitialized`/`stringop-*` (butuh codegen `-O3`), jadi
kedua sapuan saling melengkapi, bukan pengganti.

## Hasil 1 — flag build default: 1.585 baris, 258 lokasi unik

882 baris dari `source/`, 703 dari `tests/`, 104 file memancarkan
warning. Duplikasi besar karena warning di header diulang per TU
yang meng-include-nya.

| Jenis | Baris | Lokasi unik | Verdict |
|---|---:|---:|---|
| `-Winvalid-offsetof` | 1.385 | 74 | Kosmetik/intensional |
| `initialized and declared 'extern'` | 70 | 70 | Kosmetik |
| `'X' used but never defined` | 67 | 67 | Laten, bukan bug aktif |
| `-Wattribute-alias=` | 21 | 21 | Intensional |
| `-Wstringop-overflow=` | 16 | 1 | **Bug nyata (sudah difix)** |
| `-Wunused-result` | 8 | 8 | Quirk TERAMATI, jangan diubah |
| `-Wformat-overflow=` | 7 | 6 | Aman untuk input valid |
| `-Wfree-nonheap-object` | 3 | 3 | Intensional (pool/test) |
| `operator new must not return NULL` | 3 | 3 | Kosmetik |
| `-Wformat-truncation=` | 2 | 2 | Truncasi mungkin, bukan overflow |
| `-Wnonnull` | 2 | 2 | Quirk terdokumentasi |
| `-Wstringop-overread` | 1 | 1 | Terkait quirk terdokumentasi |

### Per kelompok

- **`-Winvalid-offsetof` (1.385/1.585 = 87%).** `VALIDATE_OFFSET`
  pada tipe polimorfik/non-standard-layout di header
  (`Renderer/ES2Shader.h`, `Core/Placeable.h`,
  `Vehicles/Vehicle.h`, `Vehicles/Transmission.h`,
  `Vehicles/Train.h`, …), diulang tiap TU. Conditionally-supported
  dan bekerja di GCC/Clang; ini mekanisme validasi layout yang
  diwajibkan `AGENTS.md`. Bukan bug. Bila noise ingin dibuang:
  `-Wno-invalid-offsetof` khusus host, atau pragma di makro
  `VALIDATE_OFFSET` — keputusan integrator, tidak diterapkan di
  sini (file bersama).
- **`extern` terinisialisasi (70).** Anchor/stub
  `extern T x = ...;`, terbanyak `tests/collision_stubs.cpp`
  (29) dan anchor `*Free.cpp`. Kosmetik.
- **`used but never defined` (67).** Deklarasi helper anonymous
  namespace tanpa definisi: `Vehicles/Automobile.cpp` 43,
  `Core/Rope.cpp` 15, `Audio/AEVehicleAudioEntity.cpp` 9.
  Link hijau ⇒ jalur panggilnya mati/tereliminasi pada `-O3`
  host. Risiko laten: bila jalur itu hidup di build lain
  (Android/`-O0`), hasilnya link error, bukan salah perilaku
  diam-diam. Tidak difix: definisinya memang belum direverse.
- **`-Wattribute-alias=` (21).** Alias simbol library dengan tipe
  tak kompatibel (`mpg123_*` 13, OpenAL 6, `crc32`/`adler32` 2).
  Disengaja meniru simbol asli; UB formal, bukan bug fungsional
  yang teramati.
- **`-Wunused-result` (8).** `fread` diabaikan di
  `library/os_android/L39AndFileThread.cpp` (4) dan
  `library/nv_libs/L30NvMisc.cpp` (1, berkomentar
  `TERAMATI: fread result ignored`), sisanya di test
  (`freopen`/`system`/`fread`). Perilaku asli; short-read memang
  tidak terdeteksi di asli. Jangan "diperbaiki" tanpa mengubah
  status quirk.
- **`-Wformat-overflow=` (7).** `AERadioTrackManager.cpp:414`
  `sprintf(key, "FEA_R%d", station - 1)` ke `key[8]` pemanggil:
  aman station valid 1–13 (`FEA_R12`+NUL = 8), meluap 1 byte
  hanya untuk station ≥ 101 yang tidak pernah valid.
  `GenericGameStorage.cpp` 5× `%i` slot ke buffer 260 byte:
  aman untuk slot valid. Keduanya pola asli; tidak difix.
- **`-Wfree-nonheap-object` (3).** `operator delete` pool pada
  slot stack di test (`test_building.cpp:439,442`, berkomentar
  disengaja) dan `TaskAllocatorKillThreatsBasicRandomGroup.h:67`
  dari test. Intensional.
- **`operator new` null-check (3), `-Wformat-truncation=` (2),
  `-Wnonnull` (2), `-Wstringop-overread` (1).** Berturut-turut:
  cek `== nullptr` mati sesudah `new`
  (`EntryInfoNode.cpp:72`, `Ped.cpp:1296`,
  `PedIntelligence.cpp:1446`); `snprintf("%s.dat"/"%s.toc")`
  256 byte di `TextureDatabase.cpp:487-488` (truncasi, bukan
  overflow); `staticOffsets` null yang memang folded-null di
  asli (`RwTexDbTemplate.cpp:25-26`, quirk terdokumentasi);
  `strcasecmp` atas `m_Name[8]` di `AudioZones.cpp:135`,
  pasangan quirk `strcpy` tanpa batas yang sudah terdokumentasi
  TERAMATI di header-nya.

## Hasil 2 — sapuan `-Wall -Wextra`: 2.101 baris

1.044 dari `source/`, 1.057 dari `tests/`. Di luar kelompok yang
sudah ada di Hasil 1:

| Jenis | Baris | Lokasi unik | Verdict |
|---|---:|---:|---|
| `-Wunused-function` | 497 | 137 | Kosmetik: helper `static` di header (`RpSkin.h`, `RwClump.h`) tak terpakai di TU peng-include |
| `-Wunused-variable` | 54 | 53 | Mayoritas test/`ret` library; 4 di game, lihat bawah |
| `-Wclass-memaccess` | 40 | 40 | `memset`/`memcpy` objek non-trivial, pola asli + test |
| `-Wmissing-field-initializers` | 28 | 28 | Kosmetik |
| `-Wunused-but-set-variable` | 9 | 8 | `dummy1/dummy2` Automobile, `ret` OpenAL, sisanya test |
| `-Wignored-qualifiers` | 7 | 4 | Kosmetik |
| `-Wunused-parameter` | 3 | 3 | Kosmetik |
| `-Wcast-function-type` | 2 | 2 | Cast callback RenderWare/OpenAL, pola asli |
| `-Wshift-negative-value` | 1 | 1 | `library/jpeg/L09Jpeg.cpp:904`, kode jpeg asli |

**Nol** `-Wsign-compare` dan **nol** `-Wmaybe-uninitialized` di
seluruh 2.639 file pada sapuan ini (dengan catatan metode
`-fsyntax-only -O1` di atas untuk yang kedua).

Empat `-Wunused-variable` di kode game diperiksa manual dan
dinilai setia-asli, bukan logika hilang: `Ped.cpp:1518`
`colMaxX` (dimuat bersama min/max lain, yang terpakai
`colMaxY/Z`), `Automobile.cpp:2144` `newNode` (dibaca ulang via
`At<uint16>`), `Automobile.cpp:2688` `hitGround` (hasil
`ProcessVerticalLine` memang tak dicek, `groundPoint` dipakai
apa adanya), `Bike.cpp:1848` `a`. Menghapusnya mengaburkan
korespondensi dengan disassembly; tidak difix.

## Fix yang diterapkan (1 file)

`source/game/ModelInfo/VehicleModelInfo.cpp`,
`CVehicleModelInfo::LoadVehicleColours()` — satu-satunya lokasi
`-Wstringop-overflow=` (16 baris, `m_possibleColours[c][i]`
"writing 1 byte into a region of size 0"). Pemeriksaan manual
menemukan tiga lubang nyata untuk data tak sempurna, semuanya
di jalur yang sama:

1. `ModelInfoGetModelInfo(name, nullptr)` hasilnya dideref tanpa
   cek — nama model tak dikenal di `CARCOLS.DAT` ⇒ crash null.
2. `%s` tanpa batas ke `name[64]` — token > 63 char ⇒ overflow
   stack.
3. Jumlah warna tak di-clamp ke `m_possibleColours[4][8]`
   (untuk format sscanf saat ini maksimum memang 8, jadi ini
   pertahanan, bukan perbaikan overflow aktif).

Fix: `%63s` di kedua format, `continue` bila `!info ||
count < 1`, clamp `numColours` ke 8, loop memakai variabel
lokal ter-clamp. Hasil identik untuk data well-formed;
penyimpangan dari perilaku asli (yang percaya penuh pada
`CARCOLS.DAT`) dicatat sebagai komentar di kode.

Bukti (TERAMATI, sesudah fix):

```sh
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -c \
  source/game/ModelInfo/VehicleModelInfo.cpp   # exit 0, 0 warning
cmake --build build-host -j4 --target test_vehicle_model_info  # hijau
./build-host/test_vehicle_model_info
# test_vehicle_model_info: all checks passed, exit 0
```

`git diff --stat`: 1 file, +15/−4. HEAD bergerak
`8defc66` → `cef1eee` selama triase (commit dokumen batch10
oleh integrator); file yang difix tidak berubah di antara
keduanya. Berkas ini + fix belum di-commit.

## Rekomendasi untuk integrator (tidak diterapkan)

1. Buang 87% noise: `-Wno-invalid-offsetof` pada build host,
   atau pragma di makro `VALIDATE_OFFSET`. Sesudah itu warning
   default tersisa ±200 baris dan yang baru akan terlihat.
2. Pertimbangkan `-Wall` (bukan `-Wextra`) untuk build host:
   tambahan riilnya kecil (`unused-variable/function`) dan
   nol `sign-compare` saat ini, jadi regresi berikutnya
   langsung ketahuan.
3. 67 `used but never defined` adalah daftar helper yang
   definisinya belum direverse di 3 file — berguna sebagai
   antrean kerja, bukan untuk disenyapkan.
