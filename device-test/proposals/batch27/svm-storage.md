# s_vm storage tunggal L28+L30 (batch27)

HEAD awal `95948c3`. Penghalang batch26
(`proposals/batch26/fake-jni-adapter.md` §Temuan penghalang):
`s_vm` anon-namespace ganda di rev L28+L30, mangling sama
`_ZN12_GLOBAL__N_14s_vmE`, dua storage lokal, `rev_…s_vmE`
tidak diekspor globalize (hanya definisi tunggal), jadi tidak
bisa disemai by-name dan env-fetch tidak terjangkau adapter.
**Keputusan: TERBUKTI asli satu storage → penyatuan
DITERAPKAN di slice ini. 0 klaim baru, verified tidak berubah,
ledger/TARGET/samptest tidak disentuh, tidak commit.**

## Bukti asli satu storage (TERAMATI, lib ab39a4ce)

Lib yang dipakai device-test, sha256
`ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355`
(selisih vs target terkunci `12527bfd…` tetap keputusan
terbuka, tidak diubah):

- Symtab: **tepat satu** entri s_vm —
  `00000000008bd520 8 OBJECT LOCAL _ZL4s_vm` (readelf;
  tetangganya `_ZL11s_jniEnvKey 0x8BD528` 4B). Nama `_ZL`
  = `static` C++, bukan anon-namespace. Tidak ada entri
  kedua di alamat mana pun.
- Disasm seluruh lib (1.308.249 baris, llvm-objdump):
  akses `[reg,#0x520]` dengan `adrp reg,0x8bd000` ada
  **tepat 4**, semuanya ke `0x8BD520` yang sama:

  | Alamat | Fungsi | Akses |
  |---|---|---|
  | `0x327F70` | `JNI_OnLoad` (L28, nv_event) | `str x20,[x9,#0x520]` |
  | `0x3281C8` | `NVThreadInit` (L30, nv_thread) | `str x0,[x8,#0x520]` |
  | `0x31DF54` | `NVThreadGetCurrentJNIEnv` (L30) | `ldr x0,[x8,#0x520]` |
  | `0x332150` | `NVThreadSpawnProc` (L30) | `ldr x8,[x8,#0x520]` (Detach) |

- Tidak ada `bl` ke `NVThreadInit` di seluruh lib: penulis
  internal satu-satunya dalam praktik adalah `JNI_OnLoad`.
  `globalVM` storage lain (GOT `0x8504A8`, ditulis
  `0x327F6C` terpisah) — tidak dicampur.

## Divergensi rev sebelum perbaikan (TERAMATI source)

- L28: `_JavaVM *s_vm;` anon, hanya ditulis `JNI_OnLoad`,
  tidak pernah dibaca di TU itu (write-only mati).
- L30: `JavaVM* s_vm` anon lain, ditulis `NVThreadInit`,
  dibaca `NVThreadGetCurrentJNIEnv`/`NVThreadSpawnProc`.
- Akibat: sesudah `JNI_OnLoad(vm)` saja, orig
  `NVThreadGetCurrentJNIEnv()` Attach; rev lama membaca
  salinan L30 yang masih nullptr → log "could not find
  JVM!" + return nullptr. Case perangkat selama ini
  menutupinya dengan setup `NVThreadInit(fakeVm)` kedua
  sisi (batch26 diag + wave20/32/34/35/36/40).

## Penyatuan yang diterapkan

Pola preseden repo untuk storage `_ZL` bersama antar-TU
(mis. `gGta3ImageIndex asm("_ZL15gGta3ImageIndex")`
Streaming.cpp, `extern … asm("_ZL…")` RQES2ShaderBuilderFree.h):

- **`source/library/nv_libs/L30NvMisc.cpp`** (pemilik,
  TU nv_thread): definisi tunggal keluar anon-namespace,
  `JavaVM* s_vm asm("_ZL4s_vm") = nullptr;`
- **`source/library/nv_libs/L28NvEventQuat.cpp`**: definisi
  anon dihapus; `extern _JavaVM *s_vm asm("_ZL4s_vm");`
  di file scope. Badan `JNI_OnLoad` tidak berubah
  (`s_vm = vm;` kini menulis storage bersama, persis
  `str` orig — sengaja bukan panggilan `NVThreadInit`,
  yang tidak ada di disasm orig).
- **`device-test/native/fake_jni_adapter.h`**: dua baris
  s_vm → `revName "rev__ZL4s_vm"`, flag
  `kRevMerged|kOrigShared` (satu slot rev, dedup);
  seedable 136→**138**, tak-seedable tinggal 34 L02.
  `kRevAnonDup` dipertahankan sebagai flag (0 baris)
  agar nilai flag lain tidak bergeser.
- **`device-test/native/tests/test_batch26_fakejni_diag.cpp`**:
  hitungan 138/34/0; case onload kini ikut menyemai +
  restore slot s_vm (`ByOrigAddr(0x8BD520)`), jalur
  `NVThreadInit` di seed_call tetap sah apa adanya.
- Tes host: stub definisi `_ZL4s_vm` + `CHECK(s_vm == &vm)`
  sesudah `JNI_OnLoad` di `test_lib_l28_nv_libs.cpp`;
  extern + `CHECK(s_vm == &g_vm)` sesudah `NVThreadInit`
  di `test_lib_l30_nv_libs.cpp`.

Alternatif yang ditolak: L28 memanggil `NVThreadInit(vm)`
+ hapus salinannya (storage L30 anon tunggal lalu
ter-globalize). Perilaku sama, tapi menambah `bl` yang
tidak ada di orig dan nama ekspor tetap anon-mangled
bukan `_ZL4s_vm` asli.

## Verifikasi host (TERAMATI)

- `test_lib_l28_nv_libs` + `test_lib_l30_nv_libs`:
  **ALL PASS** keduanya (termasuk CHECK s_vm baru);
  build penuh `build-host` exit 0 dan
  `ctest -R "l28|l30|jni"` 3/3 passed (ctest penuh
  urusan integrator).
- Kompilasi arm64 NDK 26.2.11394342 kedua TU
  (`-O2 -fPIC -Wall -Wextra -Werror`) bersih; nm objek:
  L28 `U _ZL4s_vm`, L30 `B _ZL4s_vm`.
- Rebuild inkremental `build-android/libgtarev.a`:
  **tepat satu** definisi `B _ZL4s_vm` di arsip (sebelum:
  dua `b _ZN12_GLOBAL__N_14s_vmE`). Karena sudah global,
  redefine prefix build_apk menghasilkan `rev__ZL4s_vm`
  dan version-script `rev_*` mengekspornya; globalize
  tidak diperlukan (simulasi awk build_apk: tidak masuk
  daftar globalize, sesuai harapan).
- Smoke adapter host (`/tmp`, tidak masuk repo):
  inventory 172, seedable 138, anonDup 0; seed 2 baris
  s_vm kedua sisi simulasi → seeded 2, **slots 1**
  (dedup), nilai = `fakejni::Vm()`, restore nullptr.
- Smoke link host (`/tmp`): tulis `s_vm` lewat extern
  asm-label (pola penulis L28) **tanpa** `NVThreadInit`
  → `NVThreadGetCurrentJNIEnv()` Attach 1× dan return
  env; sebelum tulis return nullptr. Ini persis jalur
  yang dulu putus antar-TU.
- Objek arm64 diag batch26 terkompilasi bersih, 3 simbol
  `dtcase_fakejni_*` terdefinisi.

## BELUM TERBUKTI / untuk integrator

- Perangkat: `rev__ZL4s_vm` ter-resolve di libdtrev hasil
  build baru + seeding/restore slotnya baru terbukti saat
  diag batch26 jalan di perangkat (inventory case kini
  memeriksanya sebagai nama seedable; gagal di sana =
  build libdtrev belum memuat penyatuan ini).
- `s_envKey` (orig `_ZL11s_jniEnvKey 0x8BD528`) tetap
  anon L30 — definisi tunggal, hanya dipakai TU itu,
  di luar scope slice ini; diag masih menyemainya manual
  seperti batch26.
- Klaim tidak bergerak: `JNI_OnLoad`/`NVThreadInit`/
  `NVThreadGetCurrentJNIEnv` status ledger apa adanya;
  perbaikan ini menyamakan storage, bukan bukti A/B baru.
