# Konsistensi stub CCamera/Fx_c — batch18

Tanggal: 2026-12-19 ±05:17 WIB. Basis HEAD `39de363`.
Host saja, ADB mati, tidak ada perangkat, tidak ada commit/push,
verified tidak naik. Lanjutan batch17 `array-bounds-stubs.md`
§"Tidak disentuh": stub sekelas tanpa warning dinaikkan ke ukuran
kanonis demi konsistensi.

## Kesimpulan (TERAMATI)

**25 stub diterapkan, 0 ditunda.** 14 `CCamera` → 0xDB0 dan
11 `Fx_c` → 0xA8, semuanya kini `VALIDATE_SIZE`. Sesudah batch
ini **seluruh 31 definisi** `class CCamera`/`class Fx_c` di
`source/` berukuran kanonis + `VALIDATE_SIZE` (17 CCamera
termasuk kanonis `Core/Camera.h` + 2 batch17; 14 Fx_c termasuk
kanonis `Fx/Fx.h` + 1 batch17) — tidak ada stub ukuran-1 tersisa
untuk dua kelas ini.

Koreksi hitungan batch17: "±9 stub Fx_c lain" ternyata **11**
(Entity, Physical.h, World, MainFree.h, Script8, Script9,
Script12, ProcObjects, GrassRenderer, Vehicle, FxSystem);
"±13 CCamera lain" tepat 13 di luar ColAccel.

Objek host **29/29 TU source byte-identical** sebelum/sesudah
(`cmp` bersih) dan **warning delta 0** di semua TU yang dicek
(0 `array-bounds` sebelum maupun sesudah; kelas warning lain
tidak berubah jumlahnya per file). Dua objek test berubah
sengaja (definisi storage, di bawah).

## Kenapa aman (TERAMATI, per stub)

Pola batch17 yang sama, diverifikasi ulang untuk batch ini:

1. **Extern-only di `source/`**: definisi objek hanya
   `Camera.cpp:24` (`CCamera TheCamera`) dan `Fx.cpp:229`
   (`Fx_c g_fx`), keduanya memakai header kanonis, bukan stub.
   Di TU stub, pemakaian hanya `extern CCamera/Fx_c …`,
   `extern char … asm("TheCamera"/"g_fx")` +
   `reinterpret_cast<CCamera*/Fx_c*>`, atau parameter pointer
   (`Script0Free` `CamShakeNoPos(CCamera*, …)`). Grep menyeluruh
   `source/`: tidak ada `sizeof(CCamera/Fx_c)`, tidak ada `new`,
   tidak ada array, tidak ada embedding member, tidak ada
   parameter/return by-value atas kedua tipe. `sizeof` di
   `tests/` memakai header kanonis `Core/Camera.h` (dicek per
   file), kecuali storage test di poin 3.
2. **Ukuran tujuan kanonis terbukti**: `Core/Camera.h:879`
   `VALIDATE_SIZE(CCamera, 0xDB0)`, `Fx/Fx.h:214`
   `VALIDATE_SIZE(Fx_c, 0xA8)`. Pad `char` tidak mengubah
   alignment, mangling method, atau layout struct lain.
3. **Definisi storage di test (2 file, diterima seperti
   preseden batch17)**: `tests/test_col_accel.cpp:65`
   `CCamera TheCamera;` (via ColAccel.h) dan
   `tests/test_physical.cpp:147` `Fx_c g_fx;` (via Physical.h)
   mengalokasikan tipe stub, jadi objek test-nya berubah:
   simbol `TheCamera` 248 → 3504 byte, `g_fx` 1 → 168 byte
   (`.bss` test_col_accel 2732 → 5964, test_physical
   402136 → 402328; `.text`/`.data` sama). Ini ukuran yang
   benar untuk storage TheCamera/g_fx — sama seperti batch17
   yang menaikkan BaseModelInfo/Collision meski test-nya juga
   mendefinisikan `TheCamera`. `test_main_free.cpp` memakai
   `gFxStorage[16] asm("g_fx")` terpisah dari tipe Fx_c, jadi
   objeknya byte-identical.
4. Header stub dan includer-nya dicek semua: ColAccel.h
   (ColAccel.cpp + test), Physical.h (AEAudioUtility, Physical,
   Rope, Ropes, Buoyancy + transitif EntryInfoNode/List.cpp +
   2 test), MainFree.h (MainFree.cpp + test). Semua objek
   source includer byte-identical.

## Diterapkan (25 stub, 23 file)

| Stub | File | Ukuran lama → baru |
|---|---|---|
| `CCamera` ×12 | `Core/GangWars.cpp`, `Core/GameLogic.cpp`, `Core/PlayerInfo.cpp`, `Core/Script0Free.cpp`, `Core/Script2Free.cpp`, `Core/Script3Free.cpp`, `Core/Script4Free.cpp`, `Core/Script6Free.cpp`, `Core/Script9Free.cpp`, `Core/Script12Free.cpp`, `Peds/Population.cpp`, `HUD/Radar.cpp` | 1 → 0xDB0 |
| `CCamera` | `Collision/ColAccel.h` (pad sesudah `LODDistMultiplier` +0xF4, `VALIDATE_OFFSET` lama dipertahankan) | 0xF8 → 0xDB0 |
| `CCamera` | `Vehicles/CarCtrl.cpp` (satu-satunya yang **menyusut**: 0x1000 tak terbukti → kanonis; overlay terbesar teramati +0x988 dan `cam*0x228+0x17F` runtime, objek byte-identical, tanpa warning baru) | 0x1000 → 0xDB0 |
| `Fx_c` ×10 | `Core/Entity.cpp`, `Core/Physical.h`, `Core/World.cpp`, `Core/MainFree.h`, `Core/Script8Free.cpp`, `Core/Script9Free.cpp`, `Core/Script12Free.cpp`, `Renderer/GrassRenderer.cpp`, `Vehicles/Vehicle.cpp`, `Fx/FxSystem.cpp` | 1 → 0xA8 |
| `Fx_c` | `Objects/ProcObjects.cpp` (pad sesudah `m_dustSystem` +0x48) | 0x50 → 0xA8 |

Bentuk edit seragam: komentar asal ukuran + `char m_pad0[…]`
(atau pad ekor untuk ColAccel/ProcObjects) + baris
`VALIDATE_SIZE` sesudah `};`, meniru batch17
BaseModelInfo/Automobile.

## Ditunda

Tidak ada. Semua kandidat batch17 terbukti extern-only di
`source/` dan lolos byte-identical, termasuk CarCtrl yang
menyusut. Caveat indeks runtime batch17 (`ActiveCam` uint8)
tetap berlaku apa adanya; batch ini tidak mengubahnya.

## Verifikasi (TERAMATI)

```sh
# sebelum & sesudah, flag yang sama seperti batch17:
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c <file>
cmp <sebelum>.o <sesudah>.o
```

- 34 TU dikompilasi dua sisi: 20 TU pemilik stub .cpp +
  7 TU includer header source + 2 TU transitif Physical.h +
  5 test. Hasil: **29/29 source byte-identical**, test
  EntryInfo×2 + MainFree byte-identical, test_col_accel +
  test_physical beda hanya `.bss` storage (di atas).
- Warning per file identik sebelum/sesudah di ke-34 TU
  (total tetap; `array-bounds` 0 → 0). **Warning delta: 0.**
- `VALIDATE_SIZE` ter-resolve di semua file (termasuk 8 file
  yang sebelumnya tidak memuat makro itu secara tekstual —
  transitif dari header sendiri), semua compile exit 0.
- Arm64: `aarch64-linux-android26-clang++` (NDK 26.2.11394342)
  `-O2 -std=gnu++17 -Isource -Wall -Wextra -Wno-invalid-offsetof`
  atas 29 TU source di atas: semua exit 0.
- Tidak ada ctest/build-host penuh/sapuan 1.322 TU di batch
  ini (objek byte-identical adalah bukti codegen terkuat tanpa
  perangkat; integrator menjalankan ctest saat integrasi —
  perhatian khusus test_col_accel/test_physical yang storage-
  nya membesar ke ukuran kanonis).

## File diubah (batch ini saja)

23 file source pada tabel di atas + dokumen ini.
Catatan tree: modifikasi worker lain di tree yang sama
(`Peds/Ped.cpp`, `Vehicles/Automobile.cpp`, `Vehicles/Bike.cpp`,
`library/jpeg/L10Jpeg.cpp`, `library/openal/L32/L35/L38*`,
proposal batch18 lain) tidak disentuh batch ini.
