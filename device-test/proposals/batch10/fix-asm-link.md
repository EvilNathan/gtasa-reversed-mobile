# Fix link build-host sesudah fix label asm (integrator)

HEAD awal `775114c` + 45 file fix label asm belum commit, 2026-12-19.
Host saja, ADB offline, tidak ada commit/push. Hijau host BUKAN
verified; pekerjaan ini tidak menaikkan verified.

Status: TUNTAS — build penuh hijau, ctest penuh 1313/1313.

## Undefined yang terkumpul (TERAMATI)

`cmake --build build-host -j4` gagal link (exit 2), lalu
`cmake --build build-host -j4 -- -k` (keep-going, ±10 mnt) untuk
daftar lengkap. Hanya **3 simbol** undefined, di **9 target**:

| Simbol undefined (salah) | Referensi | TU pemanggil |
|---|---|---|
| `RwRenderStateSet` (polos, extern "C") | 81 | `source/game/HUD/Radar.cpp` |
| `RwTextureDestroy` (polos, extern "C") | 72 | `Radar.cpp`, `source/game/Peds/ClothesBuilder.cpp` |
| `CFileMgr::CloseFile(void*)` = `_ZN8CFileMgr9CloseFileEPv` | 18 | `source/game/Scripts/TheScripts.cpp` |

Target gagal: `test_automobile`, `test_event_handler`,
`test_init_overlay`, `test_ped_group_default_task_allocator_chat`,
`test_ped_group_default_task_allocator_stand_still`,
`test_ped_group_default_task_allocators`, `test_script10_free`,
`test_script12_free`, `test_script6_free`.

## Akar masalah (TERAMATI)

Bukan stub benar yang hilang: weak stub bersimbol **salah** di
`tests/collision_stubs.cpp` (`stub_wl_22/23` Rw* polos,
`stub_thescr_62` CloseFileEPv) dihapus worker fix-asm — benar,
karena simbolnya salah kelas B — tetapi 3 TU pemanggil di atas
belum disentuh worker mana pun dan masih mendeklarasikan simbol
salah itu. Stub bersimbol benar saja tidak akan menyelesaikan
link (undefined-nya bernama salah); deklarasi pemanggil harus
dibetulkan ke simbol benar, pola sama dengan WaterLevel
(fix-asm-waterlevel.md). Simbol benar sudah terdefinisi `T` di
`build-host/libgtarev.a` (TERAMATI `nm`):

- `_Z16RwTextureDestroyP9RwTexture`
- `_Z16RwRenderStateSet13RwRenderStatePv`
- `_ZN8CFileMgr9CloseFileEy` (`FileMgr.h:63`,
  `CloseFile(unsigned long long)`)

## Perbaikan (tanpa mengembalikan simbol salah, tanpa revert fix asm)

1. `source/game/HUD/Radar.cpp` — `RwTextureDestroy` +
   `RwRenderStateSet` keluar dari `extern "C"`, deklarasi asm
   label mangling benar.
2. `source/game/Peds/ClothesBuilder.cpp` — `RwTextureDestroy`
   sama; deklarasi Rw* lain di blok `extern "C"` tidak disentuh
   (tidak undefined; di luar cakupan).
3. `source/game/Scripts/TheScripts.cpp` —
   `CFileMgr::CloseFile(void*)` → `CloseFile(unsigned long long)`;
   2 call site cast handle `void*` → `unsigned long long`
   (pola WaterLevel/FileLoader).
4. `tests/collision_stubs.cpp` — weak stub bersimbol **benar**
   baru untuk `_Z16RwRenderStateSet13RwRenderStatePv`
   (`stub_RwRenderStateSet`, di samping weak
   `_Z16RwTextureDestroyP9RwTexture` yang sudah ada; weak
   `_ZN8CFileMgr9CloseFileEy` juga sudah ada). Weak agar definisi
   test/arsip menang dan TU pendefinisi tidak tertarik ke semua
   test yang mereferensikan Radar/ClothesBuilder/TheScripts.
   Simbol salah (`RwRenderStateSet` polos, `RwTextureDestroy`
   polos, `_ZN8CFileMgr9CloseFileEPv`) TIDAK dikembalikan.
5. Stub lokal test disesuaikan ke simbol benar:
   - `tests/test_radar.cpp` — kedua stub Rw* ber-asm-label benar.
   - `tests/test_clothes_builder.cpp` — stub penghitung
     `g_texDestroy` pindah keluar `extern "C"` + asm label benar.
   - `tests/test_the_scripts.cpp` — `CloseFile(unsigned long long)`.
   - `tests/test_clothes_builder_free.cpp` sudah weak mangling
     benar, tidak diubah.

Catatan cakupan: `Radar.cpp`/`ClothesBuilder.cpp` +
`test_radar.cpp`/`test_clothes_builder.cpp` adalah file baru di
luar 45 file fix-asm awal — perluasan minimal yang terpaksa,
karena di situlah deklarasi salah tersisa.

## Verifikasi

- Gerbang (TERAMATI): `cmake --build build-host -j4 --target`
  9 target gagal di atas + `test_radar`, `test_clothes_builder`,
  `test_clothes_builder_free`, `test_the_scripts` → exit 0, tanpa
  undefined/multiple-definition.
- Build penuh (TERAMATI): `cmake --build build-host -j4` →
  exit 0, `[100%]`, 0 undefined reference.
- ctest penuh (TERAMATI): `ctest -j4` di `build-host` → exit 0,
  `100% tests passed, 0 tests failed out of 1313`
  (Total Test time 11,07 dtk).
- arm64 (TERAMATI, aturan AGENTS.md): `aarch64-linux-android26-
  clang++` (NDK 26.2.11394342) `-O2 -std=gnu++17 -Isource -c`
  untuk `Radar.cpp`, `ClothesBuilder.cpp`, `TheScripts.cpp` →
  3/3 OK; `llvm-nm -u` ketiganya memuat mangling benar
  (`_Z16RwRenderStateSet13RwRenderStatePv`,
  `_Z16RwTextureDestroyP9RwTexture`, `_ZN8CFileMgr9CloseFileEy`)
  dan 0 simbol polos/CloseFileEPv. (`TheScripts.o` juga memuat
  `_Z16RwRenderStateSetiPv` dari deklarasi lain — varian salah
  yang masih ter-stub weak, lihat sisa di bawah.)

## Sisa di luar cakupan (tidak undefined, tidak disentuh)

Varian salah lain masih ter-stub weak sehingga link lolos, mis.
`_Z16RwRenderStateSetiPv` (4 undefined di arsip),
`_ZN8CFileMgr9CloseFileEm` (2), `_Z9CloseFiley` (1) — TERAMATI
`nm -u build-host/libgtarev.a`. Itu pekerjaan audit label
berikutnya, bukan penghalang link ini.
