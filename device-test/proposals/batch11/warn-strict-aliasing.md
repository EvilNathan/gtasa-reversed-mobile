# Triase `-Wstrict-aliasing` — HEAD `ca90ee9`

Tanggal: 2026-12-19 ±03:32–03:45 WIB. Kerja host saja; tidak ada
edit source/file bersama, tidak ada commit/push/ADB. Hijau host
bukan verified; triase ini tidak menaikkan verified.

## Reproduksi (TERAMATI)

`wall-host.md` (batch10, HEAD `2ad80d5`) mencatat 19 baris /
14 lokasi unik, terpusat `VehicleModelInfo.cpp` 10×, tanpa daftar
lokasi. Sapuan ulang di HEAD `ca90ee9`, semua 1.323 TU `source/`:

```sh
find source -name '*.cpp' | xargs -P4 -I{} sh -c \
  'c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall \
     -Wno-invalid-offsetof -fsyntax-only "$1" 2>&1 \
     | grep strict-aliasing' _ {}
# 21 baris, 16 lokasi unik, 8 file (c++ Ubuntu 13.3.0)
```

Codegen penuh (`-c`) pada 8 file itu memberi daftar yang sama
persis (21/16), jadi selisih dari 19/14 bukan artefak metode:
2 lokasi baru adalah `CarCtrl.cpp:1749,1750`, muncul sesudah
`2ad80d5` ketika fix label asm mengubah deklarasi lokal
`ProcessLineSphere(const void*, …)` menjadi tipe asli
`const CColLine&/const CColSphere&` (TERAMATI `git diff
2ad80d5..ca90ee9`). Bug layout di bawah sudah ada sejak versi
`void*`; warning baru membuatnya terlihat.

Konteks flag (TERAMATI): host `-O3 -Wall`, perangkat Release
`-O3` clang (`device-test/build_apk.sh`), tanpa
`-fno-strict-aliasing` dan tanpa LTO di kedua sisi — TBAA aktif,
tapi fungsi antar-TU tidak di-inline.

## Vonis ringkas

| Kelompok | Lokasi unik | Vonis |
|---|---:|---|
| A. `CVector` ↔ `RwV3d`/`RawVec` (tripel float) | 11 | Punning aman, pola asli — jangan diubah |
| B. `CFlags` diakses sebagai `uint64` | 3 | Aman saat ini, pola asli — rapuh hanya bila di-inline/ditambah akses bitfield se-badan |
| C. Struct anonim → `CColLine`/`CColSphere` di `CarCtrl.cpp` | 2 | **Bug nyata (layout salah, bukan sekadar aliasing) — patch di bawah** |

Semua lokasi secara formal UB (tidak ada union/`memcpy`/
`start_lifetime_as`); vonis di bawah soal apakah `-O3` bisa
mengubah perilaku, sesuai tugas.

## Kelompok A — tripel float `CVector` ↔ `RwV3d`/`RawVec` (11)

`CVector` (`Core/Vector.h:14`) dan `RwV3d`
(`Maths/Quaternion.h:8`) sama-sama `{float x, y, z}`, ukuran
`0xC`, offset 0/4/8 terpin `VALIDATE_OFFSET`. Akses skalarnya
float↔float (alias set sama), copy assignment-nya trivial
load/store 12 byte. Di semua lokasi, sisi tulis dan sisi baca
bertipe beda dipisahkan panggilan eksternal (memori ter-clobber,
compiler wajib reload) atau tidak ada akses bertipe lawan sama
sekali dalam badan fungsi — tidak ada pasangan tulis-baca
se-badan yang bisa di-cache/direorder TBAA.

| Lokasi | Pola | Bukti aman |
|---|---|---|
| `ModelInfo/VehicleModelInfo.cpp:773` | `pos = *(CVector*)&frame->modelling.pos`, lalu `pos` ditulis via `RwV3dTransformPoints((RwV3d*)&pos,…)` dalam loop | Tulis berikutnya lewat panggilan eksternal; `pos` tidak dibaca sebagai `CVector` sesudahnya di fungsi ini |
| `ModelInfo/VehicleModelInfo.cpp:786` | `upgrade.posn = *(CVector*)&frame->modelling.pos` | Copy baca-saja satu arah |
| `ModelInfo/VehicleModelInfo.cpp:1448,1451,1461` | `posn = *(CVector*)&matrix->pos` / `&frame->modelling.pos` | Copy baca-saja; sumber ditulis panggilan RW sebelumnya |
| `Core/Entity.cpp:443` | `TransformPoint((RwV3d&)out, …, (const RwV3d&)point)` | `out` lokal ditulis fungsi eksternal (0x4EB7E0), lalu return by value; `point` read-only |
| `Peds/PlayerPed.cpp:1259` | `GetTransformedBonePosition((RwV3d&)vec,…)` lalu `vec.x/y/z += …` | Penulis di TU lain (`Peds/Ped.cpp:2590`), opak bagi TU ini ⇒ reload wajib |
| `Renderer/PCPlantsMgrFree.cpp:49` | `(const RwV3d&)colModel.m_sphereBound.m_vecCentre` ke `TransformPoint` | Read-only; komentar TERAMATI: asli pun meneruskan pointer in-place |
| `Task/TaskSimpleSwim.cpp:570,1042` | `(CVector&)m_vecEdge` (`RawVec{float x,y,z}`, `TaskSimpleSwim.h:80`) ke `ExtTestForClimb` | Ditulis eksternal; `m_vecEdge` tidak pernah dibaca sebagai `RawVec` di TU ini (hanya diteruskan lagi) |
| `Vehicles/Bike.cpp:2450` | Lambda `bonePos` mengembalikan `(CVector&)*&bone->pos`, dibaca+ditulis berulang | Semua akses lewat `CVector&` yang sama; `bone->pos` sebagai `RwV3d` tidak diakses di fungsi ini, `TestMatrix(bone)` eksternal di tiap panggilan lambda |

Pola ini sama dengan asli (INFERENSI dari korespondensi
disassembly yang dicatat di tiap lokasi; PCPlantsMgrFree
TERAMATI). Menggantinya dengan `memcpy`/per-komponen tidak
mengubah codegen secara berarti dan hanya menambah churn +
mengaburkan korespondensi. **Rekomendasi: biarkan.** Bila suatu
hari `-Werror` diinginkan, fix mekanisnya per lokasi adalah
`pos = CVector(p.x, p.y, p.z)` untuk copy dan variabel
`RwV3d` sementara + salin per komponen untuk argumen referensi —
keputusan integrator, tidak didraf di sini.

## Kelompok B — `CFlags` sebagai `uint64` (3)

`CEntity::CFlags` (`Core/Entity.h:113`, ukuran 0x08): 32 bitfield
`uint32` + `uint32 bdummy` di +0x04. Komentar header TERAMATI:
asli memuat/menyimpan utuh 64 bit di +0x28, `bdummy` terbawa
tanpa diubah. Offset 0x28 dari basis `CEntity` yang 8-aligned ⇒
akses `uint64` ter-align 8 (TERAMATI layout).

| Lokasi | Pola | Bukti aman |
|---|---|---|
| `Core/Entity.cpp:1643` `SetupBigBuilding` | `uint64& flags = *(uint64*)&m_nFlags; flags &= ~0x102; flags |= 0x10100;` | Satu-satunya akses `m_nFlags` di badan fungsi; sesudahnya hanya `ModelOf(*this)->m_flags` (objek lain) |
| `Core/Entity.cpp:2040` `ProcessLightsForEntity` | `const uint64 flags = *(uint64*)&m_nFlags;` lalu tes bit | Baca-saja, tanpa akses bitfield se-badan |
| `Peds/AttractorScanner.cpp:348` | `const uint64 entityFlags = *(uint64*)&entity->m_nFlags;` dalam loop ptr-list | Baca-saja; iterasi berikutnya dipisahkan panggilan `AddEffect` |

Risiko TBAA di sini nyata secara teori (`uint64` vs container
bitfield `uint32` beda alias set) **hanya bila** akses bitfield
dan akses `uint64` atas objek yang sama bertemu dalam satu
badan fungsi hasil inline — saat ini tidak terjadi, dan tanpa
LTO fungsi-fungsi ini tidak di-inline ke pemanggil yang mengakses
bitfield. **Rekomendasi: biarkan, dengan catatan penjaga** —
bila nanti salah satu fungsi ini di-inline ke header, ditambah
akses `m_nFlags.b…` se-badan, atau LTO dinyalakan, ganti dengan
`memcpy` 8 byte (codegen sama: satu load/store 64-bit):

```cpp
uint64 flags;
std::memcpy(&flags, &m_nFlags, sizeof(flags));
// … untuk tulis: ubah flags, lalu
std::memcpy(&m_nFlags, &flags, sizeof(flags));
```

## Kelompok C — `CarCtrl.cpp:1749,1750` BUG NYATA

`CCarCtrl::DragCarToPoint` (0x3B12C8) membangun struct anonim
lalu meng-cast-nya ke tipe asli:

```cpp
struct { CVector start, end; } line{{rearNeg.x, rearNeg.y, 0.0f},
                                    {pPoint->x, pPoint->y, 0.0f}};
struct { CVector centre; float radius; } sphere{{pPoint->x, pPoint->y, 0.0f}, length};
char colPointBuf[0x40];
if (CCollision::ProcessLineSphere(
        reinterpret_cast<const CColLine&>(line),
        reinterpret_cast<const CColSphere&>(sphere),
        *reinterpret_cast<CColPoint*>(colPointBuf), dist)) {
```

Layoutnya **tidak sama** dengan tipe asli
(`Collision/ColPrimitives.h`, offset DWARF terpin). Bukti
TERAMATI (program kecil include `ColPrimitives.h`, `-O3`):

```
anon line sizeof=24 end_off=12 | CColLine sizeof=32 m_vecEnd_off=16
anon sphere sizeof=16 | CColSphere sizeof=20 m_data_off=16 m_fRadius_off=12
CColPoint sizeof=44 align=4 | CVector/RwV3d sizeof=12
```

Akibatnya di `CCollision::ProcessLineSphere`
(`Collision/Collision.cpp:620`, badan asli repo ini; di
perangkat simbol yang sama di binary asli):

1. `line.m_vecEnd` dibaca di +0x10, padahal `line.end` anonim di
   +0x0C ⇒ titik ujung yang terbaca adalah
   `{end.y, end.z, 4 byte sesudah struct}` — arah `dir`, `t`,
   dan titik potong `colPoint.m_vecPosition` (yang jadi `rear`
   untuk `groundHeight` dan pitch kendaraan) semuanya bergeser
   dari maksud transkripsi. Ini salah perilaku diam-diam, bukan
   sekadar UB formal.
2. `sphere.m_data` di +0x10 berada di luar struct anonim
   (ukuran 0x10) ⇒ baca OOB 3 byte stack, disalin ke
   `colPoint.m_dataB`. Di `DragCarToPoint` nilai itu tidak
   dibaca lagi, jadi dampaknya hanya baca liar, bukan perilaku.
   `m_vecCentre`/`m_fRadius` kebetulan cocok offset (0 / 0x0C).
3. `colPointBuf` `char[0x40]`: ukuran cukup (≥0x2C) tapi
   alignment formal 1 dan tidak ada objek `CColPoint` yang
   dimulai lifetime-nya; dibaca kembali via
   `At<CVector>(colPointBuf,0)` / `At<float>(colPointBuf,0x8)`
   sesudah ditulis lewat `CColPoint&` di panggilan eksternal
   (termasuk 2 cast yang sama di lambda `groundHeight`,
   baris ±1766/1774/1780, yang tidak memicu warning). Praktis
   aman di stack, tapi ikut rapi bila diganti tipe asli.

INFERENSI kuat: asli membangun `CColLine`/`CColSphere`/
`CColPoint` sungguhan di stack (signatur DWARF
`ProcessLineSphere(const CColLine&, const CColSphere&,
CColPoint&, float&)`), jadi struct anonim adalah kesalahan
transkripsi, bukan quirk asli. Tipe lengkapnya sudah tersedia
di TU ini tanpa include baru: `CarCtrl.cpp` include
`Core/World.h` → `Collision/ColModel.h` →
`Collision/ColPrimitives.h` (TERAMATI rantai include; forward
decl lokal `class CColLine; class CColSphere;` di baris
1560–1561 redundan tapi legal).

### Draf patch minimal (tidak diterapkan)

```diff
-    struct {
-        CVector start, end;
-    } line{{rearNeg.x, rearNeg.y, 0.0f},
-           {pPoint->x, pPoint->y, 0.0f}};
-    struct {
-        CVector centre;
-        float radius;
-    } sphere{{pPoint->x, pPoint->y, 0.0f}, length};
-    char colPointBuf[0x40];
+    // Real types (complete via World.h -> ColModel.h ->
+    // ColPrimitives.h): CColLine::m_vecEnd sits at +0x10 behind
+    // m_pad, not +0x0C, so an anonymous {start,end} struct feeds
+    // ProcessLineSphere a shifted end point (batch11 triage).
+    CColLine line(CVector(rearNeg.x, rearNeg.y, 0.0f),
+                  CVector(pPoint->x, pPoint->y, 0.0f));
+    CColSphere sphere;
+    sphere.m_vecCentre = CVector(pPoint->x, pPoint->y, 0.0f);
+    sphere.m_fRadius = length;
+    CColPoint colPoint;
     float dist = 1.0f;
     CVector rear;
     if (CCollision::ProcessLineSphere(
-            reinterpret_cast<const CColLine&>(line),
-            reinterpret_cast<const CColSphere&>(sphere),
-            *reinterpret_cast<CColPoint*>(colPointBuf), dist)) {
-        rear = At<CVector>(colPointBuf, 0);
+            line, sphere, colPoint, dist)) {
+        rear = colPoint.m_vecPosition;
     } else {
```

Dan di lambda `groundHeight` (capture `[&]`, jadi `colPoint`
terlihat): tiga `*reinterpret_cast<CColPoint*>(colPointBuf)`
→ `colPoint`, dua `At<float>(colPointBuf, 0x8)` →
`colPoint.m_vecPosition.z`.

Catatan kesetiaan: ctor `CColLine` tidak menulis `m_pad`/
`m_pad2` (TERAMATI komentar `ColPrimitives.h`), `sphere.m_data`
tetap tak terinisialisasi seperti byte stack asli yang
BELUM TERBUKTI isinya (sebelumnya pun sampah OOB, dan tidak
dibaca di fungsi ini). Satu-satunya beda inisialisasi:
`CColPoint colPoint;` menolkan member `CVector`-nya (NSDMI)
sedangkan `colPointBuf` tak terinisialisasi — hanya berpengaruh
pada jalur baca-sebelum-tulis, yang di asli membaca sampah
stack. Konstruksi ketiga tipe ini terverifikasi compile host
`-O3 -Wall` (snippet terpisah, exit 0).

### Verifikasi yang disarankan sesudah patch (integrator)

```sh
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wno-invalid-offsetof \
  -c source/game/Vehicles/CarCtrl.cpp -o /tmp/carctrl.o
# harap: 0 strict-aliasing di file ini (total turun 21 -> 19 baris,
# 16 -> 14 lokasi unik, kembali ke angka wall-host)
cmake --build build-host -j4 --target test_car_ctrl test_car_ctrl_free
ctest --test-dir build-host -R '^test_car_ctrl'
```

Peringatan jujur: test host yang ada tidak menjalankan
`DragCarToPoint` (`tests/test_car_ctrl.cpp` hanya men-stub
simbol `ProcessLineSphere`), jadi patch ini mengubah perilaku
`rear`/pitch ke semantik layout-asli tanpa bukti host atas jalur
itu; `verified` tetap butuh A/B perangkat. Kompilasi arm64
clang untuk file yang diubah sesuai `AGENTS.md`.
