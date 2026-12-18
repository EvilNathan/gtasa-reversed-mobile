# Audit batch14: 17 extern-init kosmetik — vonis + patch draft

HEAD `16b9313`, 2026-12-19. Host saja; ADB/perangkat tidak disentuh,
source tidak diubah, tidak commit. Lanjutan
`batch12/never-defined2.md` (audit yang sama di `330856e`, patch
belum diterapkan; batch12 INTEGRATION mencatatnya sebagai vonis
noise). Audit ini memvalidasi ulang di HEAD sekarang dan menaikkan
bukti patch dari 5 file sampel (batch12) ke **17/17 file**:
kompilasi + `nm` + relokasi + `.data` identik sebelum/sesudah.
Hijau host BUKAN verified; tidak ada klaim verified baru.
Klaim dilabeli TERAMATI / INFERENSI / BELUM TERBUKTI.

## Vonis ringkas

**17/17 benar-benar kosmetik — dengan syarat patch hanya mengubah
bentuk `extern "C" T x = …;` menjadi blok `extern "C" { T x = …; }`.**
Definisi, initializer, linkage, simbol, ukuran, dan isi `.data`
tidak berubah (TERAMATI, bukti di bawah). Yang TIDAK kosmetik
adalah alternatif yang tampak setara: menghapus definisi menjadi
deklarasi, menghapus initializer, atau menjadikan `static` —
ketiganya mengubah semantik (lihat "Alternatif berbahaya").

| Kelompok | Jumlah | Sifat definisi | Patch blok kosmetik? |
|---|---:|---|---|
| Data asli (ada di libGTASA asli) | 4 | Salinan `rev_` yang disengaja, terpisah dari objek asli bersama | Ya |
| Anchor test (simbol invented) | 13 | Penarik TU ke host test; tidak ada padanan asli | Ya |

## Inventaris lengkap (TERAMATI)

Metode: grep `^\s*extern\b[^;]*=[^=]` di `source/` (`*.cpp/*.h`)
= tepat 17 baris, dan kompilasi 17 file-nya (`c++ -O1 -DNDEBUG
-std=gnu++17 -Wall -Wno-invalid-offsetof -Isource`, GCC 13.3.0)
memancarkan tepat 17 warning `initialized and declared 'extern'`,
1 per file. Grep longgar `extern.*=` memberi 31 baris; 14 sisanya
false positive `=` di komentar sesudah `;` (mis.
`EmuDebug.h:47-51`, `TelemetryFree.h:97-108`,
`EmuTextureUsage.h:49-51`, `L37AlBackends.h:67,70`) — deklarasi
murni, bukan extern-init, di luar cakupan. Tidak ada extern-init
di header: ke-17-nya definisi di `.cpp`, jadi tidak ada risiko
definisi ganda lewat include.

### 4 data asli

| Simbol | Definisi kita | Lib asli* | Pemakai rev / deklarasi |
|---|---|---|---|
| `MAX_CUTJUMP_TIME` (`float = 32.0f`, 4 B) | `game/Core/CutsceneCameraFree2.cpp:9` | GLOBAL OBJECT 4 B @0x88B7A8 | Baca `CutsceneCameraFree2.cpp:54,109`; deklarasi `CutsceneCameraFree2.h:68` |
| `frameTKList` (`PluginRegistryStorage = {0xC8,0xC8,0,0,nullptr,nullptr}`, 32 B) | `game/Renderer/RwFrame.cpp:91` | GLOBAL OBJECT 32 B @0x85A628 | `RwFrame.cpp:110,232` + `RwBinFrame.cpp:111,122,128,219,283` via deklarasi `RwBinFrame.h:81` |
| `VehicleNames` (`char[210][14]`, 2.940 B) | `game/Vehicles/HandlingDataMgr.cpp:24` | GLOBAL OBJECT 2.940 B @0x88D090 | Baca `HandlingDataMgr.cpp:113,294,325,362,452`; deklarasi `HandlingDataMgr.h:207` |
| `INT123_pnts` (`double*[5]` ke `pnts_storage[0..4]`, 40 B) | `library/mpg123/L26MpgMisc.cpp:414` | GLOBAL OBJECT 40 B @0x85C0F8 | Baca `L26MpgMisc.cpp:333-369`, tulis pointee `:443-447`; deklarasi di blok `extern "C"` `L26MpgMisc.h:201` |

*TERAMATI ulang audit ini via `readelf -sW` pada
`~/workspace/samptest/.../libGTASA.so` (49.783.136 B, build
`ab39a4ce…` per batch12 — BUKAN target terkunci `12527bfd…` di
`docs/TARGET.md`; kesamaan nama/ukuran di build terkunci
INFERENSI, BELUM TERBUKTI di audit ini). Nilai awal keempatnya
sudah dicocokkan batch12; tidak diulang di sini kecuali ukuran.

### 13 anchor test

Semua `extern "C" int … = 1;` (4 B), komentar "Anchor: pulls this
TU into its host test despite weak … stubs in collision_stubs.cpp"
(12 script) / "anchor so host test pulls this TU" (SaveScreen):

| Simbol | Definisi | Referensi test |
|---|---|---|
| `wave_br_scriptfree_anchor` | `game/Core/ScriptFree.cpp:195` | `tests/test_script_free.cpp:189,191` |
| `wave_br_script2free_anchor` | `game/Core/Script2Free.cpp:1152` | `tests/test_script2_free.cpp:916,918` |
| `wave_br_script3free_anchor` | `game/Core/Script3Free.cpp:1571` | `tests/test_script3_free.cpp:1047,1049` |
| `wave_br_script4free_anchor` | `game/Core/Script4Free.cpp:2102` | `tests/test_script4_free.cpp:1403,1405` |
| `wave_br_script6free_anchor` | `game/Core/Script6Free.cpp:1389` | `tests/test_script6_free.cpp:663,665` |
| `wave_br_script7free_anchor` | `game/Core/Script7Free.cpp:1508` | `tests/test_script7_free.cpp:823,825` |
| `wave_br_script8free_anchor` | `game/Core/Script8Free.cpp:2401` | `tests/test_script8_free.cpp:2309,2311` |
| `wave_br_script9free_anchor` | `game/Core/Script9Free.cpp:2278` | `tests/test_script9_free.cpp:288,290` |
| `wave_br_script10free_anchor` | `game/Core/Script10Free.cpp:2125` | `tests/test_script10_free.cpp:452,454` |
| `wave_br_script11free_anchor` | `game/Core/Script11Free.cpp:2238` | `tests/test_script11_free.cpp:317,319` |
| `wave_br_script12free_anchor` | `game/Core/Script12Free.cpp:3011` | `tests/test_script12_free.cpp:1078,1080` |
| `wave_br_script13free_anchor` | `game/Core/Script13Free.cpp:2140` | `tests/test_script13_free.cpp:712,714` |
| `wave_ao_save_screen_dtor_anchor` | `game/HUD/SaveScreenDtor.cpp:40` | `tests/test_save_screen_dtor.cpp:152,154` |

Ke-13 anchor ABSENT di symtab lib asli (TERAMATI ulang: grep
`wave_.*_anchor` pada `readelf -sW` = 0) — simbol ekstra kita,
bukan import dan bukan definisi hilang. Di `build-host/libgtarev.a`
ke-17 simbol terdefinisi `D` tepat 1× (TERAMATI `nm`; `frameTKList`
juga 1× `U` dari `RwBinFrame.o`, ter-resolve definisi `RwFrame.o`).

## Semantik: kenapa definisinya tidak boleh hilang

Di C++ `extern T x = …;` adalah **definisi** (initializer
membatalkan status deklarasi murni); warning GCC hanya soal
bentuk. Jadi ke-17-nya bukan "deklarasi yang kebetulan ber-init"
melainkan definisi yang disengaja:

- **4 data asli = salinan `rev_`, bukan objek bersama asli.**
  Di device-test, `libdtrev.so` adalah salinan reversed dengan
  semua simbol terdefinisi berprefix `rev_` (objcopy
  `--redefine-syms`, `device-test/README.md:15`), sehingga adapter
  bisa men-seed/membandingkan kedua sisi terpisah — TERAMATI
  pemakaiannya: `c.rev<char*>("VehicleNames")` vs
  `c.orig<char*>("VehicleNames")` di-seed + di-restore terpisah
  (`test_wave20.cpp:19637-19638`), `dataPair(c,
  "MAX_CUTJUMP_TIME", cutO, cutR)` (`test_wave20.cpp:730`).
  Komentar definisinya sendiri menyatakan alasan yang sama
  (`CutsceneCameraFree2.cpp:4-8`, `HandlingDataMgr.cpp:19-23`:
  tanpa definisi, referensi rev mengikat objek libGTASA asli dan
  `rev_<nama>` tidak ada). Menghapus definisi → (a) `rev_X` hilang
  dari `libdtrev.so`, adapter gagal resolve; (b) kode rev membaca/
  menulis objek asli bersama — kontaminasi A/B. Itu perubahan
  semantik, bukan kosmetik. Di dalam sisi rev, `frameTKList`
  memang harus **satu objek bersama antar-TU rev**
  (`RwFrame.cpp` pemilik, `RwBinFrame.cpp` pemakai) — definisi
  tunggal `extern "C"` itulah yang menjaminnya; `static` di
  `RwFrame.cpp` akan memecahnya (komentar `RwFrame.cpp:88-90`).
- **`INT123_pnts` initializer-nya struktural.** Asli: 5 pointer
  nol di `.data`, diisi `prepare_decode_tables` (batch12
  TERAMATI). Kita: pre-init ke `pnts_storage[5][16]` TU-static,
  lalu `INT123_prepare_decode_tables` menulis **lewat** pointer
  itu (`:443-447`). Menyeragamkan ke nol-init persis asli akan
  membuat pengisi kita menulis lewat null — jangan. Beda perilaku
  sisa (valid-sebelum-prepare vs null) sudah dicatat batch12 dan
  tidak diubah patch ini.
- **13 anchor = mekanisme penarik TU.** Test meng-`extern` +
  memeriksa `== 1`; tanpa definisi kuat itu, linker arsip bisa
  puas dengan stub weak `collision_stubs.cpp` dan TU asli tidak
  tertarik. Menghapus/meng-`static`-kan anchor berisiko test
  menguji stub, bukan kode reversed. Di device mereka menjadi 13
  simbol `rev_wave_…_anchor` ekstra; tidak ada bukti mengganggu
  (BELUM TERBUKTI, di luar cakupan). Menjadikannya host-only
  (`#ifndef`) adalah perubahan perilaku build — keputusan
  integrator, tidak diusulkan di sini.
- **Tipe beda nama, layout sama (`frameTKList`).** Definisi
  memakai `PluginRegistryStorage` (anon-namespace, `RwFrame.cpp:57`,
  `VALIDATE_SIZE 0x20`), deklarasi pemakai `RwPluginRegistry`
  (`RwBinFrame.h:81`, incomplete di TU itu). Karena `extern "C"`,
  yang mengikat adalah nama simbol, bukan tipe; patch blok tidak
  menyentuh ini. INFERENSI aman selama layout 0x20 dipertahankan —
  bukan bagian patch kosmetik.

## Alternatif berbahaya (jangan dipakai integrator)

1. **Hapus initializer** (`extern "C" T x;`): definisi hilang →
   lihat di atas; untuk anchor juga nilai `== 1` gagal.
2. **`static T x = …;`**: internal linkage; `rev_X`/referensi
   antar-TU/test putus (link error atau stub weak menang diam-diam).
3. **Hapus `extern "C"` saja** (`T x = …;`): TERAMATI snippet host
   simbolnya tetap sama hari ini (variabel global Itanium tidak
   di-mangle; untuk `MAX_CUTJUMP_TIME`/`VehicleNames`/`INT123_pnts`
   deklarasi header `extern "C"` juga sudah terlihat TU-nya) —
   tetapi ini membuang penanda eksplisit "simbol asli unmangled"
   dan rapuh bila definisi kelak pindah namespace. Bentuk blok
   mempertahankan linkage C secara eksplisit; itu yang diusulkan.
4. **Pragma/flag penyenyap**: tidak ada `-Wextern-initializer` di
   GCC 13 (batch12 TERAMATI); jangan tambah flag global untuk ini.

## Patch draft (17 file, belum diterapkan)

Satu-satunya perubahan per file: bungkus definisi dalam blok
`extern "C" { … }`. `git apply --check` lulus terhadap HEAD
`16b9313` (TERAMATI).

```diff
--- a/source/game/Core/CutsceneCameraFree2.cpp
+++ b/source/game/Core/CutsceneCameraFree2.cpp
@@ -6,7 +6,7 @@
 // rev mengikat objek libGTASA.so asli dan rev_<nama>
 // adapter tidak ada. Ukuran/alamat/init symtab+.data asli
 // persis (TERAMATI); .bss nol.
-extern "C" float MAX_CUTJUMP_TIME = 32.0f; // 0x88B7A8 .data
+extern "C" { float MAX_CUTJUMP_TIME = 32.0f; } // 0x88B7A8 .data
 
 // Bodies from the arm64 disassembly (see the header for the
 // path layout, marker rules and quirks). Reversed, NOT
--- a/source/game/Core/ScriptFree.cpp
+++ b/source/game/Core/ScriptFree.cpp
@@ -192,4 +192,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_scriptfree_anchor = 1;
+extern "C" { int wave_br_scriptfree_anchor = 1; }
--- a/source/game/Core/Script2Free.cpp
+++ b/source/game/Core/Script2Free.cpp
@@ -1149,4 +1149,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script2free_anchor = 1;
+extern "C" { int wave_br_script2free_anchor = 1; }
--- a/source/game/Core/Script3Free.cpp
+++ b/source/game/Core/Script3Free.cpp
@@ -1568,4 +1568,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script3free_anchor = 1;
+extern "C" { int wave_br_script3free_anchor = 1; }
--- a/source/game/Core/Script4Free.cpp
+++ b/source/game/Core/Script4Free.cpp
@@ -2099,4 +2099,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script4free_anchor = 1;
+extern "C" { int wave_br_script4free_anchor = 1; }
--- a/source/game/Core/Script6Free.cpp
+++ b/source/game/Core/Script6Free.cpp
@@ -1386,4 +1386,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script6free_anchor = 1;
+extern "C" { int wave_br_script6free_anchor = 1; }
--- a/source/game/Core/Script7Free.cpp
+++ b/source/game/Core/Script7Free.cpp
@@ -1505,4 +1505,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script7free_anchor = 1;
+extern "C" { int wave_br_script7free_anchor = 1; }
--- a/source/game/Core/Script8Free.cpp
+++ b/source/game/Core/Script8Free.cpp
@@ -2398,4 +2398,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script8free_anchor = 1;
+extern "C" { int wave_br_script8free_anchor = 1; }
--- a/source/game/Core/Script9Free.cpp
+++ b/source/game/Core/Script9Free.cpp
@@ -2275,4 +2275,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script9free_anchor = 1;
+extern "C" { int wave_br_script9free_anchor = 1; }
--- a/source/game/Core/Script10Free.cpp
+++ b/source/game/Core/Script10Free.cpp
@@ -2122,4 +2122,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script10free_anchor = 1;
+extern "C" { int wave_br_script10free_anchor = 1; }
--- a/source/game/Core/Script11Free.cpp
+++ b/source/game/Core/Script11Free.cpp
@@ -2235,4 +2235,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script11free_anchor = 1;
+extern "C" { int wave_br_script11free_anchor = 1; }
--- a/source/game/Core/Script12Free.cpp
+++ b/source/game/Core/Script12Free.cpp
@@ -3008,4 +3008,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script12free_anchor = 1;
+extern "C" { int wave_br_script12free_anchor = 1; }
--- a/source/game/Core/Script13Free.cpp
+++ b/source/game/Core/Script13Free.cpp
@@ -2137,4 +2137,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script13free_anchor = 1;
+extern "C" { int wave_br_script13free_anchor = 1; }
--- a/source/game/HUD/SaveScreenDtor.cpp
+++ b/source/game/HUD/SaveScreenDtor.cpp
@@ -37,4 +37,4 @@
 
 // Wave AO: anchor so host test pulls this TU (implicit weak D0 in
 // test TU would otherwise satisfy the reference locally).
-extern "C" int wave_ao_save_screen_dtor_anchor = 1;
+extern "C" { int wave_ao_save_screen_dtor_anchor = 1; }
--- a/source/game/Renderer/RwFrame.cpp
+++ b/source/game/Renderer/RwFrame.cpp
@@ -88,8 +88,8 @@
 // Global (unmangled) in the binary, 0x85A628: RwBinFrame.cpp
 // references it as extern "C"; a TU-static definition would leave
 // that reference to resolve against libGTASA.so at runtime.
-extern "C" PluginRegistryStorage frameTKList = {0xC8, 0xC8, 0, 0,
-                                                nullptr, nullptr};
+extern "C" { PluginRegistryStorage frameTKList = {0xC8, 0xC8, 0, 0,
+                                                nullptr, nullptr}; }
 static int32 _rwFrameFreeListBlockSize = 50;
 static int32 _rwFrameFreeListPreallocBlocks = 1;
 alignas(8) static unsigned char frameFreeListStorage[0x38];
--- a/source/game/Vehicles/HandlingDataMgr.cpp
+++ b/source/game/Vehicles/HandlingDataMgr.cpp
@@ -21,7 +21,7 @@
 // rev_VehicleNames adapter tidak ada dan GetHandlingId rev
 // membaca tabel libGTASA.so asli. Isi awal persis tabel
 // .data asli (nama model, nol-pad ke 14 byte), TERAMATI.
-extern "C" char VehicleNames[210][14] = {
+extern "C" { char VehicleNames[210][14] = {
     "LANDSTAL", "BRAVURA", "BUFFALO", "LINERUN", "PEREN", "SENTINEL",
     "DUMPER", "FIRETRUK", "TRASH", "STRETCH", "MANANA", "INFERNUS",
     "VOODOO", "PONY", "MULE", "CHEETAH", "AMBULAN", "MOONBEAM",
@@ -57,7 +57,7 @@
     "SHAMAL", "HYDRA", "NEVADA", "AT400", "ANDROM", "DODO",
     "SPARROW", "SEASPAR", "MAVERICK", "COASTMAV", "POLMAV", "HUNTER",
     "LEVIATHN", "CARGOBOB", "RAINDANC", "RCBARON", "RCGOBLIN", "RCRAIDER",
-};
+}; }
 
 // 0x69332C. Quirk TERAMATI: constructs all 210 transmissions
 // first, then memsets the whole manager to zero, wiping them
--- a/source/library/mpg123/L26MpgMisc.cpp
+++ b/source/library/mpg123/L26MpgMisc.cpp
@@ -411,9 +411,9 @@
 
 // pnts storage (data symbol in the original; prepare_decode_tables fills it)
 static double pnts_storage[5][16];
-extern "C" double* INT123_pnts[5] = {pnts_storage[0], pnts_storage[1],
+extern "C" { double* INT123_pnts[5] = {pnts_storage[0], pnts_storage[1],
                                      pnts_storage[2], pnts_storage[3],
-                                     pnts_storage[4]};
+                                     pnts_storage[4]}; }
 
 // ================= tabinit.c =================
 
```

## Bukti patch kosmetik (TERAMATI, patch TIDAK diterapkan ke source)

Salinan `source/` di `/tmp` ditransformasi persis patch di atas,
lalu ke-17 file dikompilasi ulang flag yang sama:

- Warning extern-init: **17 → 0**, exit 0 semua file.
- `nm --defined-only` per objek: **identik** 17/17 (nama, tipe
  `D`, alamat offset dalam objek).
- `readelf -rW` (relokasi): **identik** 17/17 — termasuk relokasi
  initializer `INT123_pnts` ke `pnts_storage`.
- Hash isi section `.data` per objek: **identik** 17/17
  (mis. `VehicleNames` 2.940 B, `frameTKList` 32 B @offset 0x20,
  anchor/`MAX_CUTJUMP_TIME` 4 B; `INT123_pnts` 40 B di section
  relokasi, `.data` kosong kedua sisi).
- `readelf -sW`: ke-17 simbol tetap `OBJECT GLOBAL DEFAULT`
  dengan ukuran sama (4/4/32/2.940/40 B).

Ctest/arm64 tidak dijalankan: patch belum diterapkan dan objek
host terbukti identik; integrator menjalankannya bila menerapkan
(AGENTS.md: tes host hijau sebelum commit + cek clang NDK file
yang diubah). Sesudah patch, grep extern-init di `source/` harus
17→0; warning never-defined 65 (artefak asm-label, batch12) tidak
berubah dan di luar cakupan.

## Catatan samping (bukan bagian patch)

Komentar basi yang ditemukan, tidak diubah draft ini agar patch
tetap murni kosmetik — integrator boleh membersihkan terpisah:
`RwBinFrame.h:64-67` masih bilang `frameTKList` "TU-static" di
`RwFrame.cpp` (sudah global `extern "C"`); `L26MpgMisc.h:199-201`
"the test provides it" (sudah didefinisikan `L26MpgMisc.cpp:414`);
`CutsceneCameraFree2.h:66-68` "only externed here" (sudah
didefinisikan `.cpp:9`).

## Batas

- Alamat/ukuran lib asli dari build `ab39a4ce…`, bukan target
  terkunci `12527bfd…` (lihat tabel).
- Audit memeriksa linkage/definisi/simbol, bukan kesetiaan isi
  tabel (`VehicleNames`, `INT123_pnts`) atau perilaku perangkat.
  Tidak ada klaim verified baru; ADB tidak disentuh.
- `tests/` punya extern-init sendiri (53 per triase batch10,
  terbanyak `collision_stubs.cpp`) — di luar angka 17/`gtarev`
  tugas ini, tidak diaudit ulang.
