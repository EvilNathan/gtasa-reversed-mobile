# Batch25: cleanup weak stub ketiga ConfirmationScreen (GetStartY)

HEAD `828ef6c`, host saja, tidak ada commit. Lanjutan
`proposals/batch24/confirmation-cleanup.md` §3: weak stub ketiga
`stub_restore_ag_confirmationscreen_0`
(`_ZN18ConfirmationScreen9GetStartYEv`, dulu
`tests/collision_stubs.cpp:8124`) sengaja ditinggalkan batch24
sebagai kandidat cleanup berikutnya, "INFERENSI aman … belum
teruji". Batch ini mengujinya. Label TERAMATI / INFERENSI /
BELUM TERBUKTI. Verified tidak berubah; ledger/TARGET tidak
disentuh.

## Vonis

TERAMATI: aman dihapus, dan sudah dihapus (satu-satunya edit:
`tests/collision_stubs.cpp`, 2 baris stub → komentar penanda
batch25, pola batch24). Tidak ada file test yang perlu diubah.
Subset screen 28/28 lulus ctest sesudah build subset (§3).
Berbeda dari cleanup dtor/typeinfo batch24, penghapusan ini
tidak menarik TU lib ke binary mana pun di subset: stub itu
ternyata tidak dirujuk sama sekali di 19 binary yang
memuatnya, dan ter-shadow definisi strong di 9 sisanya.

## 1. Kenapa batch24 hati-hati, dan kenapa di sini beda

Urutan link CMake: `test.o`, `collision_stubs.o`, baru
`libgtarev.a`, plus `--allow-multiple-definition` global untuk
host test (CMakeLists.txt:1362). Weak stub yang terlihat
sebelum arsip memenuhi referensi `U` dan mencegah linker
menarik TU lib — itulah yang membuat penghapusan dtor test
saja di batch24 jadi regresi diam-diam (rantai destruksi
terlewat). Untuk GetStartY risikonya terbalik arah: bila ada
`U GetStartY` yang selama ini dipenuhi weak stub, menghapus
stub menarik `ConfirmationScreen.cpp.o` (definisi strong
`GetStartY() { return 140.0f; }`,
`source/game/HUD/ConfirmationScreen.cpp:59`, batch23) beserta
Render/dtor/vtable-nya. Itu bisa mengubah perilaku test yang
mengandalkan stub — apalagi stub `return nullptr` salah ABI
untuk return `float` (xmm0 tak terdefinisi), jadi test yang
benar-benar memanggilnya selama ini membaca nilai sampah.

## 2. Bukti tidak ada yang mengandalkan stub (TERAMATI)

- Definisi strong yang sudah menang sebelum cleanup: 7 double
  test (load/save/download/delete return 0.0f;
  yes_no/ok/cloud_wait return 140.0f — semuanya strong, bukan
  weak, jadi tidak ada kasus weak→strong seperti
  test_ok_screen di batch24 §2), lib di test_confirmation,
  dan lib di test_init_overlay. `grep ConfirmationScreen
  tests/*.cpp` hanya mengenai 8 file test screen itu +
  collision_stubs sendiri.
- Di `libgtarev.a`, satu-satunya member dengan
  `U _ZN18ConfirmationScreen9GetStartYEv` adalah
  OkScreen/CloudWaitScreen/YesNoScreen `.cpp.o`;
  ConfirmationScreen.cpp.o memuat definisi `T`-nya.
- `nm` subset sebelum edit: 9/28 binary `T` (yang di atas,
  semuanya juga memuat `_ZTV18ConfirmationScreen`), 19/28
  `W` tanpa vtable ConfirmationScreen — definisi weak hanya
  ikut ter-link karena collision_stubs.o selalu ter-link.
- Scan `nm` semua binary `test_*` yang ada di build-host
  sebelum edit: tidak ada satu pun binary dengan `W`
  GetStartY sekaligus vtable turunan
  (`_ZTV8OkScreen`/`_ZTV11YesNoScreen`/
  `_ZTV15CloudWaitScreen`), yaitu tidak ada binary yang
  menarik TU turunan ber-`U GetStartY` lalu dipenuhi stub.

## 3. Verifikasi sesudah edit (TERAMATI, host)

- Baseline pra-edit: `ctest -R "screen|init_overlay"` 28/28.
- Build subset saja: `cmake --build build-host -j4 --target`
  ke-28 target screen/init_overlay (collision_stubs.o
  ter-compile ulang, 28 binary ter-relink), exit 0.
- `ctest -R "screen|init_overlay"` sesudahnya: **100% tests
  passed, 0 failed out of 28**.
- `nm` sesudah edit membuktikan arah kontrafaktualnya: 19
  binary yang tadinya `W` kini simbolnya **absent** dan tetap
  tanpa `_ZTV18ConfirmationScreen` — kalau ada referensi `U`
  tersembunyi, link pasti menarik TU lib (vtable muncul)
  atau gagal; tidak terjadi, jadi memang tidak ada rujukan.
  9 binary `T` tetap `T` (alamat double test tak berubah;
  test_confirmation/test_init_overlay bergeser −0x10 karena
  badan stub hilang dari layout). Perilaku teramati identik:
  GetStartY yang terpanggil tetap double test / 140.0f lib.

## 4. Batas jujur

- Full ctest tidak dijalankan (scope tugas: subset screen
  28). collision_stubs.o ter-link ke semua host test, jadi
  relink penuh tetap gerbang integrator. INFERENSI aman
  untuk test non-screen, berdasar §2: rujukan `U GetStartY`
  hanya bisa datang dari 3 TU turunan di arsip atau file
  test yang menyebut ConfirmationScreen (hanya 8 test screen
  di atas), dan scan semua binary lama tidak menemukan
  kombinasi `W` + vtable turunan — tapi binary build-host
  bisa lebih tua dari HEAD untuk target di luar subset, jadi
  itu inferensi, bukan bukti relink penuh.
- Double Render/GetStartY test dipertahankan semua (beberapa
  sengaja beda dari lib: return 0.0f); menghapusnya mengubah
  perilaku test, bukan cleanup — sama seperti batch24 §3.
- Tidak ada perangkat; verified tidak berubah, tidak ada
  simbol baru diklaim. Edit worker lain di tree bersama
  tidak disentuh.
