# Batch19 — strict-aliasing value-read †: memcpy bila byte-identical

Tanggal: 2026-12-19 ±05:26 WIB. Host saja, ADB mati, tidak ada
commit/push, verified tidak naik. Basis: HEAD `4cdb8f4` +
`device-test/proposals/batch18/warnings-apply.md` §3 (kandidat †).
Nomor baris "HEAD" = `4cdb8f4`; tree digeser worker batch19 paralel
(`device-test/build_apk.sh`, `gl_recorder*`, `time_rand.h` — tidak
disentuh worker ini).

## Koreksi hitungan batch18 (TERAMATI)

Kandidat † sebenarnya **8 lokasi**, bukan 7 seperti tertulis di
batch18 §"Sisa": 6 CVector↔RwV3d (`VehicleModelInfo` ×5, `Bike` ×1)
+ 2 flags `uint64` (`Entity`, `AttractorScanner`). Satu di antaranya
salah kelas: `Bike.cpp:2451` **bukan value-read** (lihat §3).

## Kesimpulan (TERAMATI)

- **Diterapkan 4/8 lokasi** (2 CVector + 2 flags), semuanya terbukti
  **objek byte-identical** sebelum/sesudah di host g++ **dan** arm64
  NDK clang (`cmp` + SHA-256 sama, tabel §1). Warning
  `-Wstrict-aliasing` total turun **19 → 13 baris** (10 lokasi sisa).
- **Tidak diterapkan 4/8**: `VehicleModelInfo` 773/786/1461 karena
  `memcpy` di sana mengubah codegen (bukti varian §2), dan
  `Bike` 2451 karena reference read/write, bukan value-read (§3).
- `memcpy` ke `CVector` polos memicu `-Wclass-memaccess` baru ×5
  (CVector non-trivial type: NSDMI + ctor user-provided, walau
  trivially copyable) — cast tujuan ke `void*` menghilangkannya
  tanpa mengubah codegen. Ketiga file yang diubah sudah
  `#include <cstring>` sejak HEAD, jadi tidak ada include baru.

## Metode (TERAMATI)

```sh
# host, flag persis build-host (flags.make gtarev)
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c <file.cpp> -o before|after/<file>.o
# arm64, NDK 26.2.11394342
aarch64-linux-android26-clang++ -O3 -DNDEBUG -std=gnu++17 -Isource \
    -Wall -Wextra -Wno-invalid-offsetof -c <file.cpp>
cmp before/<file>.o after/<file>.o   # + sha256sum
```

Baseline HEAD terkonfirmasi ulang persis batch18: VehicleModelInfo
10 baris strict/5 lokasi (×2 inlining), Bike 1, Entity 3,
AttractorScanner 1. Clang arm64 tidak mengeluarkan warning
strict-aliasing sama sekali di file-file ini (0 sebelum/sesudah),
tapi objeknya tetap dibandingkan byte-per-byte.

Layout yang membuat salinan ini sah: `CVector` dan `RwV3d` sama-sama
3×`float`, `VALIDATE_SIZE 0xC`, offset x/y/z 0/4/8
(`Core/Vector.h`, `Maths/Quaternion.h`); `CEntity::CFlags` 8 byte
(32 bitfield `uint32` + `bdummy`, `Core/Entity.h:113`), jadi
`memcpy(..., sizeof(uint64))` membaca persis 64 bit yang dulu dibaca
type-punned, termasuk `bdummy` yang diteruskan apa adanya.

## 1. Diterapkan: 4 lokasi, byte-identical host + arm64

| Lokasi (HEAD → kini) | Perubahan |
|---|---|
| `VehicleModelInfo.cpp:1448` → 1448 | `posn = *reinterpret_cast<CVector*>(&matrix->pos)` → `std::memcpy(static_cast<void*>(&posn), &matrix->pos, sizeof(posn))` (GetWheelPosn, cabang plane) |
| `VehicleModelInfo.cpp:1451` → 1452 | idem dari `frame->modelling.pos` (GetWheelPosn, cabang else) |
| `Entity.cpp:2045` → 2045–2046 | `const uint64 flags = *reinterpret_cast<uint64*>(&m_nFlags)` → `uint64 flags; std::memcpy(&flags, &m_nFlags, sizeof(flags));` (const gugur; `flags` hanya dibaca sekali, untuk tes `0x280`) |
| `AttractorScanner.cpp:347–348` → 347–349 | idem `entityFlags`, tes `0x40004` |

### Bukti byte-identical (TERAMATI)

| File | SHA-256 objek host sebelum = sesudah | arm64 | strict sebelum→sesudah |
|---|---|---|---|
| `source/game/ModelInfo/VehicleModelInfo.cpp` | `ec280c56…768e` | `cmp` identik | 10→6 baris |
| `source/game/Core/Entity.cpp` | `efa223b7…d32` | `cmp` identik | 3→2 baris |
| `source/game/Peds/AttractorScanner.cpp` | `80097e30…a4d` | `cmp` identik | 1→0 |
| `source/game/Vehicles/Bike.cpp` (tak diubah) | `689274ee…a91` | — | 1→1 |

Keempatnya exit 0; tidak ada warning baru di file mana pun
(class-memaccess 0 berkat cast `void*`).

## 2. Tidak diterapkan: VehicleModelInfo 773 / 786 / 1461

Ketiganya value-read sejati, tapi `memcpy` mengubah codegen host
(alias-info `memcpy` menggeser scheduling/register allocation;
semantik sama, objek beda — jadi gagal syarat byte-identical).
Bukti varian yang diuji di tree lalu dibatalkan (TERAMATI, semua
exit 0, dibandingkan ke objek HEAD yang sama):

| Varian | Warning | Objek vs HEAD | Catatan |
|---|---|---|---|
| `memcpy` kelima situs VMI | strict 0, **class-memaccess 5 baru** | beda, `.text` −40 B | fungsi beda (ternormalisasi): `PreprocessHierarchy` 336→334 insn, `GetOriginalCompPosition` 21→17 |
| `memcpy`+`void*` hanya 773+786 | class-memaccess 0 | **beda** | `PreprocessHierarchy` yang berubah |
| `memcpy`+`void*` hanya 1461 | class-memaccess 0 | **beda** | `GetOriginalCompPosition`: urutan `xor/test/mov` bergeser, insn sama-sama 21→17 pada varian penuh |
| `memcpy`+`void*` hanya 1448+1451 | class-memaccess 0 | **identik** | ← yang diterapkan (§1) |
| component-wise `pos.x/y/z = …` kelima situs | 0 | beda | lebih buruk: 3 fungsi berubah (load float via xmm) |
| temporer `CVector tmp; memcpy; pos = tmp;` | class-memaccess 5 | beda | paling buruk (zero-init NSDMI tak terelisi penuh) |
| `__builtin_bit_cast(CVector, …)` kelima situs | **0** | beda hanya di `GetOriginalCompPosition` (21→21 insn, scheduling) | 773/786/1448/1451 ternormalisasi identik |

Situsnya sendiri (kini): 773 `pos` dan 786 `upgrade.posn` di
`PreprocessHierarchy` (sesudahnya `pos` ditransformasi in-place
lewat `RwV3dTransformPoints(reinterpret_cast<RwV3d*>(&pos), …)` —
reference-cast itu di luar cakupan † dan tetap ada), 1463
`GetOriginalCompPosition`.

**Rekomendasi integrator (BELUM TERBUKTI sebagai subset):**
`__builtin_bit_cast` adalah satu-satunya formulasi yang
menghilangkan warning 773/786 tanpa mengubah fungsi-fungsinya
(ternormalisasi identik pada uji kelima situs; subset 773+786
saja belum di-`cmp` terpisah). Tidak diterapkan di sini karena
cakupan tugas ini `memcpy`, dan portabilitas builtin ke NDK clang
belum diverifikasi di repo ini. 1461/1463 tidak bisa
byte-identical dengan formulasi mana pun yang diuji — biarkan
type-punned terdokumentasi, atau terima perubahan codegen
kosmetik secara sadar di batch terpisah.

## 3. Tidak diterapkan: Bike.cpp:2451 — bukan value-read

```cpp
auto bonePos = [hierarchy](int32 id) -> CVector& {
    RwMatrixTag* bone = &RpHAnimHierarchyGetMatrixArray(
        hierarchy)[RpHAnimIDGetIndex(hierarchy, id)];
    TestMatrix(bone);
    return *reinterpret_cast<CVector*>(&bone->pos);
};
```

Lambda mengembalikan `CVector&` dan caller **menulis** lewatnya:
`hand = VecAdd(hand, delta)` plus 12 penugasan
`bonePos(id) = VecAdd(bonePos(id), …)` (0x19/0x1A/0x17/0x16/0x15/
0x12D tangan kanan, 0x23/0x24/0x21/0x20/0x1F/0x12E tangan kiri).
Ini kelas reference-cast batch18 §3a, bukan §3b. `memcpy` tidak
bisa menghasilkan referensi; memecah jadi get/set mengubah jumlah
panggilan `TestMatrix(bone)` — fungsi eksternal tanpa atribut
pure/const (`Bike.h:315`), jadi compiler tidak boleh
mengeliminasi/menggabungkannya: jalur `hand` 1 panggilan menjadi 2
bila set ikut mengetes, atau jalur `bonePos(id) = …bonePos(id)…`
2 panggilan menjadi 1 bila set tidak mengetes. Objek karena itu
**mustahil byte-identical** (INFERENSI kuat dari jumlah panggilan
eksternal; restrukturisasi tidak diuji empiris agar tidak mengaduk
12 situs tulis demi warning kosmetik). Biarkan; koreksi klasifikasi
batch18 §3b untuk lokasi ini.

## Sisa & rekomendasi integrator

- Sesudah penerapan ini: strict-aliasing **13 baris / 10 lokasi**
  (dari 19/14): VehicleModelInfo 773/786/1463 (×2 inlining = 6
  baris), Bike 2451, Entity 448 (reference-cast argumen) + 1648
  (tulis lewat referensi flags), PlayerPed 1259, PCPlantsMgrFree
  49, TaskSimpleSwim 570/1042 — semua reference-cast/tulis atau
  value-read yang terbukti mengubah codegen, terpetakan di sini +
  batch18 §3.
- File diubah worker ini (3): `VehicleModelInfo.cpp` (+2 baris
  net), `Entity.cpp` (+1), `AttractorScanner.cpp` (+1). Tidak ada
  file lain disentuh; perubahan lain di tree adalah worker batch19
  paralel.
- Lanjutan opsional hanya via keputusan integrator: uji subset
  `__builtin_bit_cast` 773+786 dengan `cmp` host+arm64 (§2).
