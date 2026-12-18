# Fix 16 label asm kelas B di WaterLevel.cpp (asm-label-audit.md)

HEAD awal `775114c`, 2026-12-19. Host saja, ADB offline, tidak ada
commit/push. Hijau host BUKAN verified; pekerjaan ini tidak menaikkan
verified. Klaim dilabeli TERAMATI / INFERENSI / BELUM TERBUKTI.

Catatan: tree sedang diubah worker paralel lain (FileLoader, Stats,
Automobile, AudioEngine, dll. + `tests/collision_stubs.cpp` bersama);
file di bawah hanya yang disentuh tugas ini.

## Ringkasan

- 16/16 label salah di `source/game/Core/WaterLevel.cpp` diganti ke
  mangling benar per tabel audit; `nm -u WaterLevel.o` (host dan
  arm64) kini memuat 16 undefined bersimbol benar dan 0 bersimbol
  salah (TERAMATI).
- Ke-16 simbol benar terdefinisi di `build-host/libgtarev.a` dan
  `build-android/libgtarev.a`: 12 fungsi `T`, 3 data `B`
  (`TheCamera`, `CWeather::UnderWaterness`,
  `CBoat::apFrameWakeGeneratingBoats`), 1 data `D`
  (`CPostEffects::m_fWaterFXStartUnderWaterness`) (TERAMATI `nm`,
  sebelum dan sesudah rebuild arsip host).
- Tidak ada kelas C di file ini; tidak ada definisi lokal invented
  yang perlu dibuat.

## Per simbol

### Signature disesuaikan mengikuti ledger (bukan sekadar label)

| Helper | Salah → Benar | Penyesuaian |
|---|---|---|
| `CFileMgr_CloseFile` | `_ZN8CFileMgr9CloseFileEPv` → `_ZN8CFileMgr9CloseFileEy` | `void(void*)` → `int32(unsigned long long)` (FileMgr.h:63); call site cast handle `void*` → `unsigned long long` |
| `CFileLoader_LoadLine` | `_ZN11CFileLoader8LoadLineEPv` → `_ZN11CFileLoader8LoadLineEy` | `char*(void*)` → `char*(unsigned long long)` (FileLoader.h:90); call site cast sama |
| `CTxdStore_SetCurrentTxd` | `…EiP14RwTexDictionary` → `_ZN9CTxdStore13SetCurrentTxdEiPKc` | argumen ke-2 `void*` → `const char* dbname` (TxdStore.h:140); satu-satunya call site mengoper `nullptr`, aman |
| `CWorldScan_ScanWorld` | `…EPK9CVector2DiPFviiE` → `_ZN10CWorldScan9ScanWorldEP5RwV2diPFviiE` | `const CVector2D*` → `CVector2D*` (ledger `RwV2d*` non-const, WorldScan.h:73; layout sama 2 float, dicatat di komentar). Call site `scanPoints` non-const |

`CFileMgr_OpenFile` tidak diubah (labelnya sudah benar); return
helper tetap `void*` walau ledger `unsigned long long` — nilai yang
sama diteruskan lewat cast di dua call site di atas.

### Rw* polos → mangling C++ ledger (8)

Signature helper opaque dipertahankan (pola sama dengan
`Renderer/Clouds.cpp`/`Glass.cpp` untuk simbol yang sama); hanya
label yang berubah, register ABI identik:

`RwTextureRead` → `_Z13RwTextureReadPKcS0_`,
`RwTextureDestroy` → `_Z16RwTextureDestroyP9RwTexture`,
`RwRenderStateSet` → `_Z16RwRenderStateSet13RwRenderStatePv`,
`RwIm3DTransform` → `_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj`,
`RwIm3DRenderIndexedPrimitive` → `_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti`,
`RwIm3DRenderPrimitive` → `_Z21RwIm3DRenderPrimitive15RwPrimitiveType`,
`RwIm3DEnd` → `_Z9RwIm3DEndv`,
`RwV3dTransformPoints` → `_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag`.
Komentar "C symbols" di file diperbaiki.

### Length-prefix / scope invented (4)

- `_ZN8CWeather13UnderWaternessE` → `_ZN8CWeather14UnderWaternessE`
- `_ZN12CPostEffects28m_fWaterFXStartUnderWaternessE` →
  `_ZN12CPostEffects29m_fWaterFXStartUnderWaternessE`
- `_ZN7CCamera9TheCameraE` → `TheCamera` (global polos,
  `Camera.cpp:24`)
- `_ZN5CBoat27apFrameWakeGeneratingBoatsE` →
  `_ZN5CBoat26apFrameWakeGeneratingBoatsE`

## Stub test terkait

- `tests/test_water_level.cpp` (stub kuat khusus file ini): 16 label
  + signature CloseFile/LoadLine/SetCurrentTxd/ScanWorld disesuaikan
  sama seperti source. Di binary `test_water_level` ke-16 simbol
  tampil 12 `T` + 3 `B` + 1 `D` (TERAMATI) — ini stub kuat test,
  bukan definisi asli; bukti definisi asli adalah `nm` arsip di atas.
- `tests/collision_stubs.cpp` (weak stub bersama): 16 entri
  bersimbol salah dihapus (32 baris): `stub_thescr_62`
  (CloseFileEPv) dan `stub_wl_18`–`25` (8 Rw* polos), `stub_wl_47`
  (ScanWorld), `stub_wl_48` (LoadLine), `stub_wl_50` (WaterFX),
  `stub_wl_56` (Boat), `stub_wl_59` (TheCamera), `stub_wl_61`
  (UnderWaterness), `stub_wl_64` (SetCurrentTxd).
  Weak stub bersimbol **benar** sudah ada di file yang sama untuk
  14/16 simbol dan dibiarkan (menghapusnya, mis. `TheCamera`,
  akan menarik TU Camera/Boat/Weather/PostEffects ke semua test
  yang mereferensikannya). Dua yang tidak punya weak stub benar —
  `_Z16RwRenderStateSet13RwRenderStatePv` dan
  `_ZN5CBoat26apFrameWakeGeneratingBoatsE` — kini resolve langsung
  ke definisi asli di arsip saat WaterLevel.o ditarik link.
- Di luar cakupan, tidak disentuh: stub polos `RwTextureRead` di
  `tests/test_widget_player_info.cpp` (pasangan label salah
  `WidgetPlayerInfo.cpp:63`, kelas B file itu) dan
  `RwRenderStateSet`/`RwTextureDestroy` polos di
  `tests/test_bike.cpp`. Sisa undefined salah di arsip sesudah
  rebuild (`RwRenderStateSet`, `RwTextureDestroy`,
  `_ZN8CFileMgr9CloseFileEPv`) berasal dari TU lain, bukan
  WaterLevel.o (TERAMATI `nm -u` per-objek bersih).

## Verifikasi (TERAMATI)

```sh
# baseline sebelum perubahan: standalone hijau
g++ -std=c++17 -Wall -Wextra -O2 -Isource tests/test_water_level.cpp \
    source/game/Core/WaterLevel.cpp -o /tmp/test_water_level_base
/tmp/test_water_level_base   # all water level tests passed, exit 0

g++ -std=c++17 -Wall -Wextra -O2 -Isource -c source/game/Core/WaterLevel.cpp
# exit 0; nm -u: 16 undefined = mangling benar, 0 simbol salah
aarch64-linux-android26-clang++ (NDK 26.2.11394342) -O2 -std=gnu++17 \
    -Isource -c source/game/Core/WaterLevel.cpp
# exit 0; llvm-nm -u: 16/16 mangling benar

# standalone sesudah perubahan: hijau; nm 12 T + 3 B + 1 D
cmake --build build-host --target test_water_level test_foundation \
    test_clouds test_boat test_weather -j4   # semua Built, exit 0
./build-host/test_water_level  # all water level tests passed, exit 0
./build-host/test_foundation   # all foundation tests passed, exit 0
./build-host/test_clouds       # all checks passed, exit 0
./build-host/test_boat         # all checks passed, exit 0
./build-host/test_weather      # all checks passed, exit 0
nm build-host/libgtarev.a      # 16 simbol benar: 12 T, 3 B, 1 D
nm build-android/libgtarev.a   # idem (arsip sebelum rebuild)
```

Satu percobaan build pertama gagal karena worker paralel membangun
di `build-host` yang sama (`ranlib: IKChain.cpp.o: file truncated`,
`libgtarev.a` terhapus); build ulang sesudah dir bebas hijau.
Suite penuh tidak dijalankan (build dir bersama worker lain);
integrator sebaiknya menjalankan suite penuh sebelum commit.

## Batas / sisa untuk integrator

- Perilaku runtime jalur-jalur ini (muat water.dat, tekstur air,
  ScanThroughBlocks, wake boat, fog bawah air) BELUM TERBUKTI di
  perangkat; ADB offline, hijau host ≠ verified.
- File berubah tugas ini: `source/game/Core/WaterLevel.cpp`,
  `tests/test_water_level.cpp`, `tests/collision_stubs.cpp`
  (16 entri weak stub salah dihapus), laporan ini.
  Tidak ada commit/push.
