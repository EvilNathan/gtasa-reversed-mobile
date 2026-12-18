# Triase `-Warray-bounds` — `Core/Entity.cpp:437` + `Renderer/EmuLighting.cpp:47-53`

HEAD `ca90ee9`, 2026-12-19. Lanjutan `batch10/wall-host.md`
(88 baris/38 lokasi `-Warray-bounds=`; terpusat Entity 14× dan
EmuLighting 30×). Kerja HOST saja; tidak ada source diubah, tidak
ada commit/push/ADB, verified tidak naik. Sisa lokasi di luar dua
file ini di luar cakupan tugas.

## Vonis ringkas

**Tidak ada bug nyata (beda perilaku vs asli) di kedua file.**
Dua-duanya beda sebab:

| File | Vonis | Sebab |
|---|---|---|
| `Entity.cpp:437` (14×) + `:1053/:1060` (2×) | **Noise deklarasi parsial** — akses sah ke objek asli | TU ini melihat `CCamera` parsial 248 byte dari `BaseModelInfo.h`, sedangkan objek `TheCamera` asli/terdefinisi 0xDB0 byte; semua offset yang diakses < 0xC00 |
| `EmuLighting.cpp:47-53` (36×) | **OOB formal sungguhan, tapi quirk asli yang disengaja** — jangan di-"fix" diam-diam | `emu_glMaterialf` meneruskan `&param` (1 float) ke `emu_glMaterialfv`, yang membaca `params[1..3]` untuk pname vektor; persis disassembly asli |

## Metode (TERAMATI)

```sh
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wno-invalid-offsetof \
  -c source/game/Core/Entity.cpp       # exit 0, 16 array-bounds
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wno-invalid-offsetof \
  -c source/game/Renderer/EmuLighting.cpp  # exit 0, 36 array-bounds
```

Catatan angka: di HEAD ini baris Entity sudah geser 435→437
(14× di :437, +1× :1053, +1× :1060 = 16), dan EmuLighting
terhitung 36× (bukan 30× di wall-host; hitungan per baris
47:6, 48:12, 51:6, 52:6, 53:6). Disassembly dibaca dari
`~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`
(readelf + llvm-objdump NDK, baca saja). Hash file itu
`ab39a4ce…`, **bukan** target terkunci `12527bfd…` — alamat dan
ukuran simbol di bawah cocok dengan ledger, tapi labelnya tetap
TERAMATI-di-file-itu, bukan bukti target terkunci.

## 1. Entity.cpp — noise deklarasi parsial

`CameraField<T>(offset)` (:434-438) membaca
`*(T*)((char*)&TheCamera + offset)`. Yang dilihat TU ini adalah
`CCamera` parsial di `ModelInfo/BaseModelInfo.h:80-86`
(`char m_pad0[0xF4]; float LODDistMultiplier;`, ukuran 248 =
0xF8 — persis "object 'TheCamera' of size 248" di note GCC),
karena Entity.cpp meng-include header itu dan tidak meng-include
`Core/Camera.h` kanonik. Kelas kanoniknya
`VALIDATE_SIZE(CCamera, 0xDB0)` (`Camera.h:879`), definisinya
`CCamera TheCamera;` di `Camera.cpp:24`, dan simbol terdefinisi
di `build-host/libgtarev.a` berukuran `0xdb0` (nm -S, TERAMATI).
Di binary asli `TheCamera` @0xBBA8D0 berukuran 3504 = 0xDB0
(readelf, TERAMATI). Jadi storage-nya utuh; yang sempit hanya
deklarasi di TU ini.

Per lokasi panggil (14 warning di :437 ter-inline dari sini,
ditambah 2 akses langsung :1053/:1060):

| Lokasi | Akses | Field kanonik (Camera.h) | Dalam 0xDB0? |
|---|---|---|---|
| `GetIsBoundingBoxOnScreen` :1053/:1060 | 2× `RwV3d` @+0xB80 (24 B, s.d. 0xB98) | `m_vecFrustumWorldNormals[0..1]` (:574) | ya |
| idem :1073 | `CVector` @0xB80+i·0xC, i=0,1 | idem | ya |
| idem :1074 | `float` @0xBE0+i·4 | `m_fFrustumPlaneOffsets[0..1]` (:576) | ya |
| idem :1079 | `uint8` @0x968 | `m_bMirrorActive` (:564) | ya |
| idem :1084 | `CVector` @0xBB0+i·0xC | `m_vecFrustumWorldNormals_Mirror[0..1]` (:575) | ya |
| idem :1085 | `float` @0xBF0+i·4 (maks 0xBF4) | `m_fFrustumPlaneOffsets_Mirror[0..1]` (:577) | ya |
| `PreRender` :1228 | `CVector` @0x970 | awal `m_cameraMatrix` (:566, VALIDATE_OFFSET 0x970) | ya |
| `PointVisibleAgainst` :2447, `IsEntityOccluded` :2487 | `CMatrix` @0xA10 (0x50 B, s.d. 0xA60) | `m_viewMatrix` (VALIDATE_OFFSET 0xA10) | ya |

Disassembly asli `GetIsBoundingBoxOnScreen` @0x4CD360
mengonfirmasi offset yang sama dari base kamera: `add x3, x8,
#0xb80` (2×), `add x25, …, #0xbb8`, `add x26, …, #0xbf0`,
`ldrb w8, [x21, #0x968]` (TERAMATI). Tidak ada offset yang
melewati ukuran objek asli, dan tidak ada penulisan — semua
bacaan. **Bukan OOB sungguhan, bukan beda perilaku.**

Risiko laten yang tetap ada (bukan bug aktif):

- Secara formal ini pelanggaran ODR antar-TU: `CCamera`
  terdefinisi 0xF8 di TU peng-include `BaseModelInfo.h`/
  `ColAccel.h`/`Collision.h` dan 0xDB0 di TU peng-include
  `Camera.h`. Linker host memilih definisi yang menang per
  binary; di `libgtarev.a` yang menang 0xDB0.
- Test yang mendefinisikan stub kecil memang ada, mis.
  `test_base_model_info` `TheCamera` berukuran 0xF8 (nm -S,
  TERAMATI) — aman hanya karena binary itu tidak memanggil
  fungsi Entity di atas. Test yang **memanggilnya**,
  `test_entity` (:878 PreRender, :1079-1110 occluded/bbox),
  mendefinisikan stub 0xC80 > akses maksimum 0xBF4. Kalau
  suatu saat test berstub <0xBF4 memanggil fungsi-fungsi itu,
  barulah jadi OOB sungguhan di host. ASan juga akan menandai
  pola ini bila definisi yang menang yang parsial.

## 2. EmuLighting.cpp:47-53 — quirk asli, OOB formal

`SetVec4(dst, src)` (:46-55) membandingkan lalu menyalin 4
float. 36 warning semuanya ter-inline dari 6 situs `SetVec4`
di `emu_glMaterialfv` (:318 ambient, :322 diffuse, :326
specular, :330 emissive, :338/:340 ambient-and-diffuse), yang
sendiri ter-inline ke `emu_glMaterialf` (:303-308):

```cpp
void emu_glMaterialf(uint32 face, uint32 pname, float param) {
    emu_glMaterialfv(face, pname, &param);  // tanpa gate pname
}
```

Untuk pname vektor (0x1200/0x1201/0x1202/0x1600/0x1602),
`src[1..3]` membaca 12 byte sesudah objek `param` 4 byte —
OOB sungguhan secara formal (UB C++), bukan sekadar deklarasi
sempit. Tapi ini **persis perilaku asli**, TERAMATI disassembly
`_Z15emu_glMaterialfjjf` @0x24D5D4 (36 byte, utuh):

```asm
sub  sp, sp, #0x20
stp  x29, x30, [sp, #0x10]
add  x29, sp, #0x10
sub  x2, x29, #0x4        ; &param di stack
stur s0, [x29, #-0x4]
bl   emu_glMaterialfv     ; tanpa cek pname sama sekali
```

dan `emu_glMaterialfv` @0x24D5F8 membaca pasangan float dari
pointer itu (`ldp s0, s1, [x2]`, `ldp s3, s2, [x2, #0x8]`),
jadi komponen 1..3 di asli adalah isi stack sesudah slot param
(saved x29/x30). Komentar di kode (:304-306) sudah mencatat
quirk ini. Kontras yang menguatkan: `emu_glLightf` (:175-181)
punya gate scalar-only (`pname - 0x1205 > 4` → drop) sehingga
tidak memancarkan warning — asimetri Materialf/Lightf itu dari
aslinya, bukan kelalaian reverse.

Jangkauan praktis: pemanggil sah `glMaterialf` hanya untuk
pname skalar `GL_SHININESS` (0x1601, jalur `SetScalar`,
params[0] saja); pname vektor lewat varian `f` adalah
penggunaan GL tidak valid. Di `source/` tidak ada pemanggil
`emu_glMaterialf` sama sekali (grep, TERAMATI); satu-satunya
pemanggil di repo adalah `tests/test_emu_lighting.cpp:141,145`
dengan 0x1601. Nilai sampah komponen 1..3 pun tidak bisa
direproduksi persis (layout stack host ≠ asli), jadi yang
dipertahankan adalah bentuk perilakunya, bukan nilainya.
**Vonis: bukan bug beda-perilaku; jangan di-clamp/di-nol-kan
tanpa mencatatnya sebagai penyimpangan yang disengaja.**
Catatan risiko: UB formal berarti compiler berhak
mengoptimasi atas asumsi tidak-OOB dan ASan akan flag bila
jalur vektor-lewat-f pernah dieksekusi; sejauh ini GCC
mengemisi bacaan apa adanya.

## Draft patch

Tidak ada patch bug-nyata karena tidak ada bug nyata. Di bawah
hanya opsi penenang noise untuk integrator, keduanya
BELUM TERBUKTI terkompilasi (source tidak boleh diedit di tugas
ini) — verifikasi compile + ctest saat diterapkan.

### Opsi A (Entity, lokal, tanpa menyentuh header bersama)

Akses offset lewat alias `char[]` seperti pola yang sudah
dipakai `Renderer.cpp`/`Shadows.cpp` dkk.
(`extern char ext_TheCamera[] asm("TheCamera")`), sehingga GCC
tidak lagi membandingkan dengan ukuran tipe parsial. Jalur
`&TheCamera` untuk `CameraIsSphereVisible` tidak berubah.

```diff
--- a/source/game/Core/Entity.cpp
+++ b/source/game/Core/Entity.cpp
@@
+// Raw view of TheCamera (0xDB0 in the original) for the
+// offset accesses below: the CCamera visible in this TU is
+// the partial 0xF8 declaration from BaseModelInfo.h, which
+// makes -Warray-bounds flag every field past +0xF4 even
+// though all offsets used here are inside the real object.
+extern char TheCameraRaw[] asm("TheCamera");
+
 template <typename T>
 T CameraField(std::size_t offset) {
-    return *reinterpret_cast<const T*>(
-        reinterpret_cast<const char*>(&TheCamera) + offset);
+    return *reinterpret_cast<const T*>(TheCameraRaw + offset);
 }
@@ GetIsBoundingBoxOnScreen (2 situs, :1053 dan :1060)
-                         reinterpret_cast<const RwV3d*>(
-                             reinterpret_cast<const char*>(&TheCamera) +
-                             0xB80));
+                         reinterpret_cast<const RwV3d*>(
+                             TheCameraRaw + 0xB80));
```

(`CameraPositionRef` :425-432 memakai pola yang sama di offset
kecil 0x8/0x18 dan tidak memancarkan warning; boleh sekalian
dialihkan agar konsisten, tidak wajib.) Perbaikan akar —
dedupe `CCamera` parsial di `BaseModelInfo.h`/`ColAccel.h`/
`Collision.h` ke `Camera.h` kanonik — sudah tercatat sebagai
konflik integrasi di `Camera.h:36-47` dan `Entity.h:48-50`;
itu menyentuh file bersama dan semua peng-include-nya, di luar
draft lokal ini.

### Opsi B (EmuLighting, pragma sempit, quirk utuh)

```diff
--- a/source/game/Renderer/EmuLighting.cpp
+++ b/source/game/Renderer/EmuLighting.cpp
@@
+#pragma GCC diagnostic push
+#pragma GCC diagnostic ignored "-Warray-bounds"
 void emu_glMaterialf(uint32 face, uint32 pname, float param) {
     // Forwarded unconditionally; for vector pnames
     // emu_glMaterialfv reads past the single float, as in
     // the original.
     emu_glMaterialfv(face, pname, &param);
 }
+#pragma GCC diagnostic pop
```

Alternatif yang **mengubah** perilaku (hanya bila integrator
memutuskan menyimpang dari quirk demi determinisme/keamanan,
dan wajib dicatat sebagai penyimpangan): ganti `&param` dengan
`float buffer[4] = {param, 0.0f, 0.0f, 0.0f};` — komponen
1..3 jadi nol, bukan sampah stack seperti asli. Tidak
direkomendasikan diam-diam; perilaku sah (SHININESS) identik
di kedua pilihan.
