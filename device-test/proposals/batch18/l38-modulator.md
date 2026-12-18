# L38 modulator — pisah tipe `L38ModulatorState` 0x58 — batch18

Tanggal: 2026-12-19 ±05:17–05:20 WIB. Basis HEAD `39de363`.
Host saja, ADB mati, tidak ada perangkat, tidak ada commit/push,
verified tidak naik. Lanjutan batch17 `array-bounds-stubs.md`
bagian "Ditunda (3 baris) — L38 modulator".

## Kesimpulan (TERAMATI)

**3 warning `-Warray-bounds` L38 hilang (3 → 0)** dengan memisah
tipe modulator berukuran persis alokasinya, **tanpa mengubah
alokasi asli**: `ModulatorCreate` tetap `malloc(0x58)`
(TERAMATI 0x2edfa8), bukan dinaikkan ke 0x90. Kompilasi host
GCC dan arm64 clang bersih dari warning baru, ctest subset
OpenAL **8/8 lulus**. Proyeksi kelas `-Warray-bounds` gtarev
dari batch17 (39 = 36 `EmuLighting` quirk asli + 3 L38) kini
tinggal 36 `EmuLighting` — INFERENSI, sapuan penuh 1.322 TU
tidak diulang di batch ini; yang TERAMATI hanya TU L38 ini
3 → 0.

## Perubahan (header + 4 fungsi)

`source/library/openal/L38AlEffects2.h`: tipe baru
`l38::L38ModulatorState` sesudah `L38EffectState`, layout awal
sama persis, semua offset di-`static_assert` (gaya file ini;
setara `VALIDATE_SIZE`/`VALIDATE_OFFSET`):

| Field | Offset | Catatan |
|---|---:|---|
| `destroy/deviceUpdate/update/process` | +0x00/08/10/18 | prefix umum, tipe fn-pointer sama |
| `waveform` | +0x20 | |
| `index` | +0x24 | |
| `step` | +0x28 | |
| `gains[9]` | +0x2c..0x50 | |
| `lpCoeff` | +0x50 | |
| `lp` | +0x54..0x58 | pas di ujung alokasi |
| `sizeof` / `alignof` | 0x58 / = `L38EffectState` | `static_assert` |

`source/library/openal/L38AlEffects2.cpp`, tepat 4 fungsi:

- `ModulatorCreate`: `static_cast<L38ModulatorState*>(malloc(0x58))`,
  tulis `index/step/lp` lewat tipe eksak, cast ke
  `L38EffectState*` hanya di return.
- `ModulatorDestroy`: cast di batas, lalu `free` (semantik sama,
  termasuk `free(nullptr)`).
- `ModulatorUpdate` / `ModulatorProcess`: cast
  `reinterpret_cast<L38ModulatorState*>(state)` di awal, semua
  akses `state->mod.*` menjadi `s->*` pada offset yang sama;
  logika, konstanta, dan quirk (waveform >2 mempertahankan nilai
  lama, dsb.) tidak diubah sama sekali.

`ModulatorDeviceUpdate` tidak disentuh: ia tidak mengakses state
sama sekali, jadi tidak butuh cast.

### Kenapa signature publik tidak berubah

Signature `extern "C"` `Modulator*` tetap mengambil/mengembalikan
`L38EffectState*` — itu tipe generik yang disimpan pemanggil
(prefix fn-pointer +0x00..0x20 identik), dan satu-satunya
includer header selain TU ini adalah `tests/test_lib_l38_openal.cpp`
yang memakai `mod->mod.waveform/step`. Mengubah signature akan
menyentuh tes/API di luar scope "header + 4 fungsi" tanpa
mengubah simbol `extern "C"` apa pun. Konsekuensi jujurnya:
member union `mod` di `L38EffectState` dipertahankan sebagai
pandangan generik/tes atas byte yang sama, jadi lubang lama
(menulis `echo.*` lewat pointer generik ke alokasi modulator
0x58 = overflow heap) belum tertutup oleh sistem tipe secara
penuh — yang tertutup adalah jalur modulatornya sendiri, yang
kini tidak bisa lagi mengakses di luar 0x58 lewat tipenya.
Menutup penuh berarti memisah juga echo/dedicated dan membuang
union, menyentuh tes; di luar scope batch ini, dicatat sebagai
kandidat integrator. Hal yang sama berlaku untuk
`DedicatedCreate` (`malloc(0x48)` lewat tipe 0x90, tanpa warning
karena akses `ded.gains` +0x20..0x44 di dalam alokasi) — tidak
disentuh. Jalur inline modulator di `L35AlHelpers.cpp`
(`malloc(0x58)`, tipe basis `ALeffectState` 0x20 + memset lewat
`char*`) sudah tidak punya masalah ini dan tidak disentuh.

## Verifikasi (TERAMATI)

```sh
# host, flag yang sama dengan batch17, sebelum -> sesudah
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c source/library/openal/L38AlEffects2.cpp
#   sebelum: 3x -Warray-bounds di ModulatorCreate:837
#     ('L38EffectState[0]' partly outside 'unsigned char [88]',
#      note malloc 0x58 di :833), 19 baris log
#   sesudah: exit 0, 0 warning total, 0 array-bounds
# arm64 NDK 26.2.11394342 (clang 17.0.2)
aarch64-linux-android26-clang++ -O2 -std=gnu++17 -Isource \
    -Wall -Wextra -Wno-invalid-offsetof -c <file yang sama>
#   exit 0, 0 warning sebelum dan sesudah (warning ini khas GCC)
#   tests/test_lib_l38_openal.cpp arm64: exit 0, 1 warning lama
#   -Wtautological-pointer-compare di CHECK(StarterFunc) :155,
#   tidak terkait perubahan ini
```

Objek **tidak** byte-identical, dan itu dilaporkan apa adanya:
pengetahuan ukuran eksak mengubah pilihan codegen GCC/clang di
dua fungsi yang mengakses state. Perbandingan simbol
(`readelf -sW`, nama non-lokal): himpunan nama identik
sebelum/sesudah di host dan arm64; satu-satunya ukuran fungsi
yang berubah adalah `ModulatorUpdate` (host 517 → 493 byte,
arm64 236 → 296) dan `ModulatorProcess` (host 500 → 941,
arm64 468 → 472; host mengkhususkan/unroll jalur waveform,
terlihat dari duplikasi akses `gains`/`lp`). `.text` host
51.734 → 52.142 byte; `.data`/`.bss` sama. Yang tidak berubah
dan terverifikasi dari disassembly:

- `ModulatorCreate` host: urutan instruksi identik sebelum/
  sesudah, argumen malloc tetap `$0x58`, `lp` ditulis di
  +0x54, pasangan `index=0/step=1` di +0x24. Arm64 sama:
  `mov w0, #0x58`, `str wzr, [x0, #0x54]`, `stur d0, [x0, #0x24]`.
- Offset state maksimum yang diakses `ModulatorProcess`/
  `ModulatorUpdate` sesudah perubahan tetap +0x54 (`lp`) dan
  `gains` +0x2c..0x50; tidak ada akses state ≥ +0x58.
- `ModulatorDestroy`/`ModulatorDeviceUpdate` ukurannya sama.

```sh
# ctest subset OpenAL, build dir terpisah agar tak berebut
# build-host dengan worker lain
cmake -S . -B /tmp/l38/build -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/l38/build -j4 --target \
  test_lib_l31_openal test_lib_l32_openal test_lib_l33_openal \
  test_lib_l34_openal test_lib_l35_openal test_lib_l36_openal \
  test_lib_l37_openal test_lib_l38_openal   # exit 0, 0 array-bounds
ctest --test-dir /tmp/l38/build -R openal --output-on-failure
#   100% tests passed, 0 failed out of 8 (0.27s)
```

Satu-satunya warning di log build subset adalah
`-Wcast-function-type` lama di `L37AlBackends.cpp:299`, tidak
disentuh batch ini. Tes L38 mencakup jalur modulator penuh
(create → deviceUpdate → update waveform 2 → waveform 7 quirk
→ process 64 sampel → destroy) dan lulus. Includer header hanya
dua TU di atas, keduanya terkompilasi host + arm64.

## File diubah

- `source/library/openal/L38AlEffects2.h` — `L38ModulatorState`
  0x58 + 12 `static_assert` ukuran/alignment/offset
- `source/library/openal/L38AlEffects2.cpp` — cast di batas
  `ModulatorCreate/Destroy/Update/Process`, alokasi tetap 0x58
- dokumen ini

Tidak ada commit/push, tidak ada perangkat, ledger/verified
tidak diubah. Tree saat penulisan juga berisi file batch18
worker lain (`gl-recorder-draft.cpp`, `gl_recorder_gen.py`);
tidak disentuh batch ini.
