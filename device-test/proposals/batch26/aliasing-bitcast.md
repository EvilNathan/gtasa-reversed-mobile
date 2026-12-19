# Batch26 — audit sisa strict-aliasing 13 baris + bit_cast subset VehicleModelInfo 773/786

Tanggal: 2026-12-19 ±06:55 WIB. Host saja, tidak ada commit/push,
ledger/TARGET/samptest tidak disentuh, verified tidak naik.
Basis: HEAD `8ca9e6d` + peta batch19
(`device-test/proposals/batch19/strict-aliasing-memcpy.md`).
Nomor baris "HEAD" = `8ca9e6d` sebelum perubahan worker ini;
perubahan file lain di tree adalah worker batch26 paralel
(libpng, fake-jni — tidak disentuh worker ini).

## Kesimpulan (TERAMATI)

- Baseline terkonfirmasi persis peta batch19: **13 baris warning
  `-Wstrict-aliasing` / 10 lokasi** di 6 file (rincian §1).
  Hash objek host VMI/Bike/Entity sama persis dengan catatan
  batch19, jadi file-file itu tidak berubah sejak batch19.
- **Diterapkan 2/10 lokasi**: subset `__builtin_bit_cast`
  `VehicleModelInfo` 773+786 yang direkomendasikan batch19 §2.
  Terbukti **objek byte-identical host g++ DAN arm64 NDK clang**
  (`cmp` + SHA-256 sama, §2). Warning total turun **13 → 9 baris**
  (sisa 8 lokasi).
- **Tidak diterapkan 8/10 lokasi**: setiap lokasi sisa diuji
  empiris dengan formulasi bebas-aliasing yang semantiknya setara
  (bit_cast temporer, memcpy read-modify-write, component-wise,
  proxy get/set untuk Bike) — **semuanya mengubah objek** di host
  dan/atau arm64 (tabel §3). Tidak ada yang diterapkan hanya
  karena "semantik sama"; syarat byte-identical dua compiler
  dipertahankan persis batch19.
- `__builtin_bit_cast` dipakai, bukan `std::bit_cast` (butuh
  C++20; proyek `gnu++17`). Builtin diterima kedua compiler
  proyek (g++ 13.3 host, clang 17.0.2 NDK 26.2.11394342 arm64 —
  keduanya exit 0, tanpa warning baru). Layout yang membuat
  salinan sah sama seperti batch19: `CVector`/`RwV3d` sama-sama
  3×`float`, `VALIDATE_SIZE 0xC`, offset x/y/z 0/4/8
  (`Core/Vector.h`, `Maths/Quaternion.h`), keduanya trivially
  copyable. Tidak ada include baru.

## Metode (TERAMATI)

```sh
# host, flag persis batch19/build-host
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c <file.cpp> -o before|after/<file>.o
# arm64, NDK 26.2.11394342
aarch64-linux-android26-clang++ -O3 -DNDEBUG -std=gnu++17 -Isource \
    -Wall -Wextra -Wno-invalid-offsetof -c <file.cpp>
cmp before/<file>.o after/<file>.o   # + sha256sum
```

Setiap varian §3 diterapkan di tree, dikompilasi dua compiler,
dibandingkan ke objek HEAD, lalu dibatalkan (`git checkout --
<file>` per file; diff diverifikasi hanya varian itu sebelum
dibatalkan). Clang arm64 tidak mengeluarkan warning
strict-aliasing di file-file ini (0 sebelum/sesudah, sama seperti
batch19), tapi objeknya tetap dibandingkan byte-per-byte —
dan justru arm64 yang menggagalkan dua varian yang identik di
host (Entity 1648, VMI 1463 memcpy/bit_cast).

## 1. Peta 13 baris / 10 lokasi di HEAD (TERAMATI)

| File | Baris warning | Lokasi | Kelas |
|---|---|---|---|
| `ModelInfo/VehicleModelInfo.cpp` | 6 | 773, 786, 1463 (×2 inlining) | value-read `RwV3d`→`CVector` |
| `Vehicles/Bike.cpp` | 1 | 2451 | reference read/write (lambda `CVector&`) |
| `Core/Entity.cpp` | 2 | 448, 1648 | 448: argumen referensi out+in; 1648: tulis lewat referensi flags |
| `Peds/PlayerPed.cpp` | 1 | 1259 | argumen referensi read/write (`RwV3d& vec`) |
| `Renderer/PCPlantsMgrFree.cpp` | 1 | 49 | argumen `const RwV3d&` (centre in-place) |
| `Task/TaskSimpleSwim.cpp` | 2 | 570, 1042 | argumen referensi read/write (`CVector& m_vecEdge`) |

Hash objek HEAD (host / arm64): VehicleModelInfo
`ec280c56…768e` / `98fd9daf…841`; Bike `689274ee…a91` /
`4a759ae5…c12`; Entity `efa223b7…d32` / `7395e320…fbf`;
PlayerPed `0cf85d8b…a27` / `cef3591a…e05`; PCPlantsMgrFree
`d5a96f00…28d` / `d105c7c3…31e`; TaskSimpleSwim `bf6c3747…49d` /
`2c481eb6…c43`. Keenam file exit 0 dua compiler.

## 2. Diterapkan: VehicleModelInfo 773 + 786 via `__builtin_bit_cast`

```cpp
// 773 (PreprocessHierarchy, cabang flags & 0x8), kini baris 776
pos = __builtin_bit_cast(CVector, frame->modelling.pos);
// 786 (cabang flags & 0x20000), kini baris 789
upgrade.posn = __builtin_bit_cast(CVector, frame->modelling.pos);
```

Plus komentar 3 baris di situs pertama (layout sama + alasan
builtin vs `std::bit_cast`); komentar tidak mengubah objek
(diverifikasi ulang sesudahnya). Reference-cast sesudahnya di
cabang 0x8 (`RwV3dTransformPoints(reinterpret_cast<RwV3d*>(&pos),
…)`) di luar peta warning dan tidak disentuh.

### Bukti byte-identical (TERAMATI)

| | Host g++ | arm64 NDK clang |
|---|---|---|
| SHA-256 sebelum = sesudah | `ec280c5689f0af2809dbc65d554a9b83a6763d37bc2371552a0ac7ed1bcb768e` | `98fd9daf24021756201f077ddb363a3be3a399e0aa2fe552ffb382101e131841` |
| `cmp` | identik | identik |
| strict-aliasing file ini | 6 → 2 baris (sisa 1463→1466 ×2) | 0 → 0 |
| warning lain | tidak ada baru | tidak ada baru |

Uji subset tambahan (TERAMATI): smoke standalone memakai header
asli repo (`Vector.h`/`Quaternion.h`, `static_assert` ukuran
0xC) — pola bit `-0.0f`, NaN payload `0x7fc00001`, denormal
`0x00000001` lolos bit-per-bit lewat `__builtin_bit_cast`, nilai
normal (1.5, −2.25, 3.0) utuh; host jalan PASS, arm64 compile
exit 0. Ini menguji formulasi subsetnya; bukti utama tetap
objek identik di atas (codegen fungsi tidak berubah sama sekali).

Ini menutup rekomendasi terbuka batch19 §2 ("subset 773+786 saja
belum di-`cmp` terpisah; portabilitas builtin ke NDK clang belum
diverifikasi") — sekarang keduanya TERAMATI.

## 3. Tidak diterapkan: 8 lokasi sisa, semua varian mengubah objek

Semua varian di bawah menghilangkan warning di situsnya (exit 0,
tanpa warning baru) dan semantiknya setara, tapi gagal syarat
byte-identical. Ukuran objek HEAD → varian.

| Lokasi | Varian yang diuji | Host | arm64 |
|---|---|---|---|
| VMI 1463 `GetOriginalCompPosition` | `__builtin_bit_cast` (di atas subset §2) | **beda**, 81144→81144 | identik |
| VMI 1463 | component-wise `posn.x/y/z = …` | **beda**, 81144→81144 | **beda**, 80600→80600 |
| VMI 1463 | `memcpy(void*)` (formulasi batch19) | **beda**, 81144→81104 | identik |
| Entity 448 `TransformEntityPoint` | temporer `RwV3d out` + bit_cast in/out | **beda**, 75816→76760 | **beda**, 63016→63376 |
| Entity 1648 `SetupBigBuilding` | memcpy read-modify-write flags | identik | **beda**, 63016→63016 |
| Entity 1648 | bit_cast read + bit_cast write `CFlags` | identik | **beda**, 63016→63016 |
| PlayerPed 1259 | temporer `RwV3d` bit_cast in/out | **beda**, 107536→107248 | **beda**, 95872→95864 |
| PCPlantsMgrFree 49 | bit_cast argumen `const RwV3d&` | **beda**, 2192→2208 | **beda**, 1912→1928 |
| TaskSimpleSwim 570 | temporer `CVector edge` copy-in/out | **beda**, 46760→46792 | **beda**, 35768→35800 |
| TaskSimpleSwim 1042 | temporer `CVector edge` copy-in/out | **beda**, 46760→46920 | **beda**, 35768→35784 |
| Bike 2451 | proxy get/set bit_cast+memcpy (lihat bawah) | **beda**, 116696→117896 | **beda**, 85160→85248 |

Catatan per lokasi (semantik/quirk yang dipertahankan dengan
tidak menerapkan):

- **VMI 1463** (kini 1466): value-read sejati, tapi tiga
  formulasi bebas-aliasing semuanya menggeser codegen host
  (batch19: scheduling `xor/test/mov` di fungsi 21 insn).
  Konsisten batch19 §2 — biarkan type-punned terdokumentasi,
  atau terima perubahan codegen kosmetik secara sadar di batch
  terpisah. Keputusan itu milik integrator, bukan worker ini.
- **Entity 448**: `TransformPoint(RwV3d& out, …, const RwV3d&
  in)` punya quirk aliasing out/in (out.x disimpan sebelum
  in.x/in.y dibaca ulang untuk out.y — `PlaceableFree.h:42-44`).
  Di situs ini `out` lokal dan `point` parameter selalu objek
  berbeda, jadi temporer semantik-aman, tapi objek membengkak
  +944 B host — ditolak.
- **Entity 1648**: kedua formulasi RMW identik di host tapi
  beda di arm64 (ukuran sama) — contoh kenapa syaratnya dua
  compiler. Mask `~0x102` / `0x10100` dan `bdummy` akan tetap
  utuh di kedua formulasi; yang gagal murni codegen arm64.
- **PlayerPed 1259**: `vec` membawa offset target masuk ke
  `GetTransformedBonePosition(RwV3d&, …)` dan hasil dibaca
  sesudahnya (`vec.x += …`), jadi temporer wajib copy-in DAN
  copy-out; keduanya mengubah objek.
- **PCPlantsMgrFree 49**: komentar situs menyatakan centre
  diteruskan in-place, pointer = `CColModel +0x18` (TERAMATI).
  Temporer bit_cast mengubah alamat yang diteruskan ke
  `TransformPoint` selain mengubah objek — dua alasan menolak.
- **TaskSimpleSwim 570/1042**: `m_vecEdge` adalah `RawVec`
  tanpa NSDMI karena ctor asli membiarkannya tak terinisialisasi
  (quirk, `TaskSimpleSwim.h:80-87`). Temporer `CVector` membaca
  member yang mungkin belum terinisialisasi itu dan menulis
  balik sesudah panggilan; diuji per situs dan gabungan,
  semuanya beda objek. Bentuk in-place asli dipertahankan.
- **Bike 2451**: batch19 §3 menyimpulkan restrukturisasi
  get/set mustahil byte-identical karena jumlah panggilan
  `TestMatrix(bone)` berubah (INFERENSI, tidak diuji). Batch26
  menguji formulasi yang mempertahankan jumlah panggilan itu:
  proxy `BonePosRef` (konstruksi = 1× `TestMatrix`, konversi ke
  `CVector` = bit_cast read, `operator=` = memcpy write;
  `CVector& hand` menjadi `auto hand` di 2 situs). Warning
  hilang, jumlah `TestMatrix` per jalur sama persis (jalur
  `hand` 1, jalur `bonePos(id) = …bonePos(id)…` 2), tapi objek
  tetap beda di dua compiler (+1200 B host). Jadi kesimpulan
  batch19 kini **TERAMATI untuk formulasi proxy**; get/set
  polos tetap tertutup argumen jumlah panggilan. Biarkan.

## Sisa & rekomendasi integrator

- Sesudah penerapan ini: strict-aliasing **9 baris / 8 lokasi**
  (dari 13/10): VMI 1466 (×2), Bike 2451, Entity 448 + 1648,
  PlayerPed 1259, PCPlantsMgrFree 49, TaskSimpleSwim 570/1042 —
  semuanya reference-cast/tulis atau value-read yang terbukti
  empiris mengubah codegen di minimal satu compiler proyek.
- File diubah worker ini (1): `source/game/ModelInfo/
  VehicleModelInfo.cpp` (+3 baris komentar, 2 situs bit_cast).
  Proposal ini satu-satunya file baru. Tidak ada commit.
- Tidak ada lanjutan yang disarankan dari audit ini: sisa 9
  baris hanya bisa hilang dengan menerima perubahan codegen
  kosmetik secara sadar (keputusan integrator/Farhan), bukan
  dengan formulasi lain yang belum dicoba — untuk tiap lokasi
  formulasi bebas-aliasing yang wajar sudah diuji dan gagal
  byte-identical. Label jujur: warning ini UB-formal di atas
  layout yang terbukti sama (0xC, offset 0/4/8); tidak ada
  bukti miscompile di g++ 13.3 / clang 17.0.2 pada flag proyek,
  dan klaim itu BELUM TERBUKTI untuk compiler/flag lain.
