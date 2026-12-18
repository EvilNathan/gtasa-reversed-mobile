# Batch23 — warning kosmetik P3 sisa batch16 (class-memaccess, ignored-qualifiers, cast-function-type, png_error noreturn)

Tanggal: 2026-12-19 ±05:58–06:05 WIB. Host saja, ADB mati, tidak ada
commit/push, verified tidak naik. Basis: HEAD `d76ccd1` +
`device-test/proposals/batch16/warnings-next.md` §5 (kelas P3:
`-Wclass-memaccess` 4, `-Wignored-qualifiers` 4,
`-Wcast-function-type` 2, `-Wmaybe-uninitialized` 2/1 via
`png_error` bersyarat). Aturan worker ini: **terapkan nol-codegen
terbukti saja**. File worker batch23 paralel (`WaterLevel.cpp`,
`ConfirmationScreen.*`, `LoadScreen.h`, beachtoys) tidak disentuh.

## Kesimpulan (TERAMATI)

- **10/10 warning tiga kelas pertama DITERAPKAN, terbukti
  nol-codegen**: 8 TU yang diubah menghasilkan objek
  **byte-identical** sebelum/sesudah (`cmp` + SHA-256 sama, tabel
  di bawah), warning di 8 TU itu 10 → 0, exit 0 semua.
- **`[[noreturn]] png_error` (L12) TIDAK diterapkan** — syarat
  batch16 gugur dua-duanya: (1) stub test-nya **return** dan
  return itu load-bearing, (2) eksperimen salinan `/tmp`
  membuktikan noreturn **mengubah codegen** (objek −1.344 byte),
  jadi bukan kosmetik nol-codegen. `-Wmaybe-uninitialized` 2 baris
  `L12Png.cpp:1097` (`red`/`green`) tetap, terpetakan di §4.
- Kompilasi arm64 (NDK 26.2 `aarch64-linux-android26-clang++`,
  `-O2 -Wall -Wextra`) 8 TU yang diubah: exit 0, 0 warning.
  Tiga TU test yang meng-include header yang diubah
  (`test_pipeline_plugin_free`, `test_widget_region_*_selection`)
  compile-only: exit 0, 0 warning. ctest penuh tidak dijalankan
  worker ini (tree bergerak oleh worker paralel; objek
  byte-identical, integrator yang menjalankan ctest saat integrasi).

## Metode (TERAMATI)

```sh
# flag persis build-host + -Wextra (batch16), objek/log ke /tmp
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c <file.cpp> -o /tmp/b23/before|after/<file>.o
cmp before/<file>.o after/<file>.o   # + sha256sum
```

Hitungan awal terkonfirmasi ulang persis di HEAD `d76ccd1`:
class-memaccess 4 (ImplArrays ×2, MiscFree5, NativePipe),
ignored-qualifiers 4 (PipelinePluginFree.h+.cpp, 2 header Widget),
cast-function-type 2 (RpUvAnim, L37AlBackends),
maybe-uninitialized 2 (L12Png red/green).

## 1. Diterapkan: `-Wclass-memaccess` 4/4

Fix: tujuan `memcpy`/`memset` di-cast eksplisit ke `void*`
(menandai raw-storage intensional yang memang sudah berkomentar
quirk di tiap lokasi; preseden in-tree `Pad.cpp:303`,
`FileLoader.cpp:572`). Alternatif assignment/value-init ditolak:
mengubah semantik (copy-assign atas objek yang leak-nya quirk
TERAMATI, ctor yang sengaja tidak dipanggil asli).

| Lokasi (HEAD) | Pola | Fix |
|---|---|---|
| `ImplArrays.cpp:126` `emu_ArraysLock` | `__builtin_memcpy(&staticState, …)` whole-object, leak quirk berkomentar | `static_cast<void*>(&staticState)` |
| `ImplArrays.cpp:133` `emu_ArraysUnlock` | idem arah sebaliknya | `static_cast<void*>(FromHandle(arrays))` |
| `MiscFree5.cpp:72` `GetPedAttractorManager` | `memset` raw storage tanpa ctor (komentar eksplisit) | `static_cast<void*>(p)` |
| `NativePipe.cpp:45` `RegisterStream` | `memset(&builder,0,…)` builder non-trivial | `static_cast<void*>(&builder)` |

## 2. Diterapkan: `-Wignored-qualifiers` 4/4

Fix: buang top-level `const` pada return type (tidak mengubah
mangling/ABI/codegen — terbukti byte-identical), ejaan DWARF
dipertahankan di komentar di tiap deklarasi agar bukti tidak kabur
(kekhawatiran batch16 §5).

| Lokasi (HEAD) | Fungsi | Catatan |
|---|---|---|
| `PipelinePluginFree.h:64` + `.cpp:94` | `const uint32 GetPipelineID(RpAtomic*)` 0x574380 | Komentar integrasi di header diperbarui (DWARF `const uint32`, const dibuang di sini); deklarasi `int32` di CarFX/CustomBuildingRenderer tak terpengaruh (mangling sama) |
| `WidgetRegionSteeringSelection.h:58` | `const int32 GetCurrentSelection()` inline, tanpa simbol | Komentar DWARF ditambah |
| `WidgetRegionTouchLayoutSelection.h:57` | idem | Komentar DWARF ditambah |

## 3. Diterapkan: `-Wcast-function-type` 2/2

Fix: cast dirutekan lewat `std::uintptr_t` (+ `#include <cstdint>`)
dengan komentar mismatch eksplisit di lokasi — bukan disembunyikan,
justru didokumentasikan. Alternatif wrapper lambda ditolak:
mengubah codegen + identitas callback/nilai return thread dari
perilaku asli. Mengubah signature `NullProc`/`RtAnimAnimationStreamWrite`
ditolak: mengaburkan signature DWARF/kanonis.

| Lokasi (HEAD) | Mismatch | Fix |
|---|---|---|
| `RpUvAnim.cpp:123` `_rpUVAnimDictSchema.streamWriteCB` | `RwBool (*)(const RtAnimAnimation*, RwStream*)` → `const void* (*)(const void*, RwStream*)`, tabel asli | `reinterpret_cast<…>(reinterpret_cast<std::uintptr_t>(&RtAnimAnimationStreamWrite))` + komentar |
| `L37AlBackends.cpp:299` `null_start_playback` | `int (*)(void*)` (`NullProc`) → `void* (*)(void*)` (`StartThread`), komentar disasm sudah ada | idem via `uintptr_t`, komentar diperluas |

## Bukti byte-identical (TERAMATI)

| File | SHA-256 objek sebelum = sesudah | warning sebelum→sesudah |
|---|---|---|
| `source/game/Renderer/ImplArrays.cpp` | `eb8192af…ce` | 2→0 |
| `source/game/Core/MiscFree5.cpp` | `331ba405…3` | 1→0 |
| `source/game/Renderer/NativePipe.cpp` | `fe187caa…4` | 1→0 |
| `source/game/Renderer/PipelinePluginFree.cpp` | `15ef607b…c` | 2→0 |
| `source/game/HUD/WidgetRegionSteeringSelection.cpp` | `05c1e39a…8` | 1→0 |
| `source/game/HUD/WidgetRegionTouchLayoutSelection.cpp` | `da8dbaf8…0` | 1→0 |
| `source/game/Animation/RpUvAnim.cpp` | `77643987…7` | 1→0 |
| `source/library/openal/L37AlBackends.cpp` | `af925fa9…1` | 1→0 |

Kedelapannya `cmp` identik, exit 0. (Hash dipotong; prefix cukup
untuk mencocokkan pasangan before/after sesi ini.)

## 4. Tidak diterapkan: `[[noreturn]] png_error` L12 (maybe-uninitialized 2)

Syarat batch16: *"dengan syarat tidak ada stub test yang membuat
png_error return"*. Syarat itu **gugur** (TERAMATI):

- `tests/test_lib_l12_libpng.cpp:35`:
  `void png_error(png_struct_def*, const char* msg) { g_last_error = msg; }`
  — return biasa, dan test bergantung padanya: `CHECK` sesudah
  panggilan pemicu error mengharapkan eksekusi lanjut
  (`:157` "Too many bytes for PNG signature", `:324-327`
  "Invalid IHDR data", `:403` "Unknown freer parameter").
  Menambah `[[noreturn]]` ke deklarasi `L12Png.h:487` membuat
  return stub itu UB dan compiler berhak mengasumsikan jalur
  sesudah `png_error` tak tercapai.
- Eksperimen salinan `/tmp` (header+cpp L12 disalin, satu baris
  diubah, tree tidak disentuh): noreturn membungkam 2 warning
  maybe-uninitialized (2→0) **tetapi objek berubah**
  (74.528 → 73.184 byte, SHA-256 `6723297b…` → `6c955a40…`,
  `cmp` differ) — bukan nol-codegen, di luar aturan worker ini.
- Konteks: chunk lain sudah noreturn dengan stub yang sesuai —
  `L15PngSet.h:337`, `L16PngWrite.h:293`, `L20PngMisc.h:236`
  deklarasi `[[noreturn]]`, stub test-nya throw/noreturn
  (`test_lib_l15:137`, `test_lib_l16:38`, `test_lib_l20:42`).
  L12 dan L19 (`L19PngRtran.h:171`, stub return
  `test_lib_l19:33`) adalah dua yang belum.
- Jalur penerapan bila integrator mau (bukan kosmetik, keputusan
  terpisah): ubah stub L12 jadi throw seperti L15, sesuaikan
  `CHECK`-sesudah-error di test L12, terima perubahan codegen
  L12Png.cpp, jalankan ctest penuh. Semantik asli memang noreturn
  (longjmp), jadi ini hardening jujur — hanya bukan P3 nol-codegen.

## Sisa & rekomendasi integrator

- Sesudah penerapan ini: class-memaccess **0**, ignored-qualifiers
  **0**, cast-function-type **0** (di TU yang ter-warning batch16;
  sapuan penuh 1.322 TU tidak diulang karena tree bergerak).
  maybe-uninitialized tetap 2 baris/1 lokasi, terpetakan penuh §4.
- File diubah worker ini (9): `ImplArrays.cpp`, `MiscFree5.cpp`,
  `NativePipe.cpp`, `PipelinePluginFree.h`, `PipelinePluginFree.cpp`,
  `WidgetRegionSteeringSelection.h`,
  `WidgetRegionTouchLayoutSelection.h`, `RpUvAnim.cpp`,
  `L37AlBackends.cpp`. Tidak ada file lain disentuh.
- Integrator: ctest penuh saat integrasi (objek byte-identical,
  risiko regresi ~nol); keputusan noreturn L12/L19 + stub throw
  adalah paket terpisah bila diinginkan.
