# Array-bounds overlay stub ukuran-1 — batch17

Tanggal: 2026-12-19 ±05:09–05:30 WIB. Basis HEAD `cf875b9`.
Host saja, ADB mati, tidak ada perangkat, tidak ada commit/push,
verified tidak naik. `EmuLighting` OOB quirk tidak disentuh.
Lanjutan batch16 `warnings-next.md` §1a (48 baris overlay stub +
3 baris L38 modulator).

## Kesimpulan (TERAMATI)

**45 dari 48 baris overlay hilang** dengan menaikkan ukuran stub
ke ukuran kanonis terbukti, tanpa mengubah layout/simbol/codegen:
objek host 8 file ter-warning **byte-identical** sebelum/sesudah
(`cmp` bersih, ukuran section `.text/.data/.bss` sama persis).
Sisa 3 baris adalah L38 modulator, **ditunda** (di bawah).
Proyeksi kelas `-Warray-bounds` gtarev: 84 → 39 baris
(36 `EmuLighting` quirk asli + 3 L38) — INFERENSI dari sapuan
batch16 dikurangi 45 yang terverifikasi di sini; sapuan penuh
1.322 TU tidak diulang di batch ini.

Koreksi kecil atas batch16: label GCC `CCamera [1]` menutupi dua
stub berbeda — `Collision/Collision.h` memang ukuran 1, tetapi
stub `ModelInfo/BaseModelInfo.h` yang dipakai Entity/Automobile/
Vehicle berukuran 248 (0xF8: pad 0xF4 + `LODDistMultiplier`).

## Kenapa aman (TERAMATI, per stub)

Pola yang sama untuk kelimanya:

1. Stub hanya dipakai sebagai `extern` di TU yang meng-include
   header stub; definisi objeknya ada di TU kanonis yang tidak
   meng-include header stub (atau tidak ada definisi di
   `source/` sama sekali untuk `mod_HandlingManager`).
   Jadi menaikkan ukuran tipe stub **tidak mengalokasikan apa
   pun**: tidak ada `.bss` yang berubah, tidak ada segment-diff.
   Simbol undefined di `.o` tetap `UND`, `st_size` 0, nama sama
   (terverifikasi `readelf -sW` sebelum/sesudah).
2. Tidak ada embedding by-value, array, `new`, assignment
   by-value, atau `sizeof` atas tipe stub di `source/`
   (grep menyeluruh; `sizeof` di `tests/` memakai header
   kanonis `Core/Camera.h`/`HandlingDataMgr.h`). Menambah
   member pad karena itu tidak mengubah layout struct lain dan
   tidak mengubah mangling method (nama kelas sama, tanpa
   vtable baru — alignment tipe stub juga tidak diubah).
3. Ukuran tujuan adalah ukuran kanonis yang sudah
   `VALIDATE_SIZE` di header aslinya, dan semua offset overlay
   yang ter-warning berada di dalamnya. Stub kini ikut
   `VALIDATE_SIZE` (aturan AGENTS.md untuk class peniru struct
   asli).

## Diterapkan (45 baris)

| Stub | File diubah | Ukuran lama → baru | Bukti ukuran | Warning hilang |
|---|---|---|---|---:|
| `CCamera` | `source/game/ModelInfo/BaseModelInfo.h` | 0xF8 → 0xDB0 | `Core/Camera.h:879` `VALIDATE_SIZE(CCamera, 0xDB0)`; definisi `Camera.cpp:24` | 30 (Entity 16, Automobile 10, Vehicle 4) |
| `CCamera` | `source/game/Collision/Collision.h` | 1 → 0xDB0 | sama; overlay +0x9A0 di `Collision.cpp:212` | 1 |
| `cHandlingDataMgr` | `source/game/Vehicles/Automobile.h` | 1 → 0xC624 | `HandlingDataMgr.h:258` `VALIDATE_SIZE(..., 0xC624)`; tanpa definisi di `source/` | 5 (Automobile) + 1 (Boat via Automobile.h) |
| `cHandlingDataMgr` | `source/game/Vehicles/Bike.h` | 1 → 0xC624 | sama | 1 (Bike) |
| `Fx_c` | `source/game/Vehicles/Automobile.h` | 1 → 0xA8 | `Fx/Fx.h:214` `VALIDATE_SIZE(Fx_c, 0xA8)`; definisi `Fx.cpp:229`; overlay `m_fxSysBubble` +0x10 | 4 |
| `CInterestingEvents` | `source/game/Vehicles/Automobile.h` | 1 → 0x178 | `Peds/InterestingEvents.h:139` `VALIDATE_SIZE(..., 0x178)`; definisi `InterestingEvents.cpp:29`; overlay byte `m_bIsActive` +0x14C di `Heli.cpp:731` | 1 |
| `char` vtable ×2 | `source/game/Peds/PedGroup.cpp` | `char` → `char[0x18]` | minimum terbukti ABI (di bawah) | 2 |

Offset maksimum overlay vs ukuran baru (TERAMATI dari note GCC
sebelum perubahan): CCamera 3060 < 0xDB0 (Entity, frustum
+0xB80), 716 < 0xDB0 (Automobile +0x2C0), 656 < 0xDB0 (Vehicle
`Cams[ActiveCam]`), 2476 < 0xDB0 (Collision +0x9A0);
`Fx_c` 0x10+8 ≤ 0xA8; `CInterestingEvents` 0x14C < 0x178.

Vtable `char[0x18]`: ukuran penuh
`_ZTV32CEventPlayerCommandToGroupAttack` /
`_ZTV15CTaskSimpleNone` BELUM TERBUKTI dari ledger/DWARF yang
tersedia di repo, jadi yang dinyatakan hanya minimum yang
terbukti dari pemakaian + ABI Itanium: offset-to-top +0x00,
RTTI pointer +0x08, slot virtual pertama di address point
+0x10 yang dipasang file ini sebagai vptr ⇒ objek ≥ 0x18.
Dua call site berubah `&ext_XVtable + 0x10` →
`ext_XVtable + 0x10` (decay array; alamat hasil sama persis,
objek byte-identical). Preseden repo untuk vtable extern
adalah `extern char name[]` (`PlayerPedData.cpp:42`,
`Script8Free.cpp:572-591`); bentuk bersize dipilih di sini
karena tugasnya menaikkan ke offset maksimum terbukti, dan
memberi compiler batas nyata alih-alih ukuran tak diketahui.

### Caveat indeks runtime (jujur, bukan bukti baru)

Warning hilang **bukan** bukti indeks runtime selalu valid.
GCC berhenti memperingatkan karena rentang offset kini
sebagian di dalam objek; dua indeks byte tetap tak tercek
seperti aslinya: `handlingId` (uint8; array asli 210 entri di
+0x14, jadi id ≥ 210 tetap OOB terhadap `m_aHandlingData`
meski di dalam/tak jauh dari 0xC624 — `GetPointer` asli memang
unchecked, quirk TERAMATI di `HandlingDataMgr.h`) dan
`ActiveCam` (uint8 di +0x5F; `Cams[3]` kanonis di +0x178).
Perubahan ini tidak memperburuk atau memperbaiki keduanya;
ia hanya membuat ukuran tipe stub jujur.

## Ditunda (3 baris) — L38 modulator

`source/library/openal/L38AlEffects2.cpp:837` ×3:
`ModulatorCreate` `malloc(0x58)` (TERAMATI 0x2edfa8) ditulis
lewat `L38EffectState` berukuran 0x90 (ukuran echo,
`static_assert` di `L38AlEffects2.h:79`). Ini bukan stub
extern; tidak ada "ukuran array" yang bisa dinaikkan tanpa
mengubah perilaku:

- Menaikkan `malloc(0x58)` → `malloc(0x90)` mengubah ukuran
  alokasi asli yang teramati (layout heap teramati dari luar,
  menyimpang dari quirk setia-asli). **Tidak terbukti aman,
  tidak diterapkan.**
- Field yang benar-benar ditulis modulator semua di dalam
  0x58 (`destroy/deviceUpdate/update/process` +0x00..0x20;
  `mod.waveform/index/step` +0x20..0x2C, `mod.gains[9]`
  +0x2C..0x50, `mod.lpCoeff` +0x50, `mod.lp` +0x54..0x58 —
  pas). Jadi ini kosmetik + kerapuhan masa depan (menulis
  `echo.*` ke state modulator = overflow heap nyata), persis
  vonis batch16.
- Usulan perbaikan jujur untuk integrator (belum diterapkan,
  di luar scope "naikkan ukuran stub"): pisah tipe
  `L38ModulatorState` berukuran 0x58 dengan layout awal sama,
  cast di batas `ModulatorCreate/Destroy/Update/Process`.
  Menyentuh header + 4 fungsi dan signature API internal;
  butuh ctest subset OpenAL. Alternatif membungkam
  (cast `uintptr_t`/pragma) ditolak dengan alasan yang sama
  seperti batch16 §1a.

## Tidak disentuh (0 warning, di luar scope)

Stub sekelas lain yang tidak memancarkan warning karena tidak
ada overlay offset di TU-nya: `Collision/ColAccel.h` `CCamera`
0xF8, ±13 definisi stub `CCamera` ukuran-1 lain
(GangWars/GameLogic/PlayerInfo/Script*Free/Population/Radar/
CarCtrl 0x1000), ±9 stub `Fx_c` lain. Menaikkan semuanya ke
ukuran kanonis memakai argumen keamanan yang sama, tetapi itu
sapuan blanket di luar daftar warning batch16; dicatat sebagai
kandidat konsistensi integrator, bukan dikerjakan diam-diam.
`EmuLighting` 36 baris: quirk OOB-read asli, tidak disentuh
sesuai tugas.

## Verifikasi (TERAMATI)

```sh
# sebelum: 9 file ter-warning batch16, flag build-host + -Wextra
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c <file>   # 48 array-bounds / 57 total
# sesudah: file yang sama
#   Collision 1->0, Entity 16->0, Automobile 19->0, Vehicle 4->0,
#   Bike 1->0, Boat 1->0, Heli 1->0, PedGroup 2->0 (array-bounds)
#   L38 tetap 3 (ditunda); warning kelas lain tak berubah
cmp <sebelum>.o <sesudah>.o   # 8/8 byte-identical (host)
```

- Includer header yang diubah: 23 TU (18 includer langsung
  `BaseModelInfo.h`/`Collision.h`/`Automobile.h`/`Bike.h` +
  Bmx/Boat/Heli/Vehicle/PedGroup) dikompilasi host dengan flag
  yang sama: semua exit 0, 0 array-bounds.
- Arm64: `aarch64-linux-android26-clang++` (NDK 26.2.11394342,
  clang 17.0.2) `-O2 -std=gnu++17 -Isource -Wall -Wextra
  -Wno-invalid-offsetof` atas Collision/Entity/Automobile/
  Bike/PedGroup/Boat/Heli/Vehicle: semua exit 0, 0
  array-bounds (warning sisa Automobile/Bike/Vehicle adalah
  kelas lama unused/undefined-internal di lokasi tak disentuh).
- Tidak ada ctest/build-host penuh di batch ini (objek host
  byte-identical adalah bukti codegen terkuat yang tersedia
  tanpa perangkat; integrator yang menjalankan ctest saat
  integrasi). Sapuan penuh 1.322 TU juga tidak diulang.

## File diubah

- `source/game/ModelInfo/BaseModelInfo.h` — pad `CCamera`
- `source/game/Collision/Collision.h` — pad `CCamera`
- `source/game/Vehicles/Automobile.h` — pad `Fx_c`,
  `cHandlingDataMgr`, `CInterestingEvents`
- `source/game/Vehicles/Bike.h` — pad `cHandlingDataMgr`
- `source/game/Peds/PedGroup.cpp` — vtable `char[0x18]` ×2
- dokumen ini

Catatan tree: `device-test/RUN-PLAN-BATCH.md` termodifikasi
dan `device-test/proposals/batch17/time-rand-recorder-draft.cpp`
ada di tree dari worker lain; tidak disentuh batch ini.
