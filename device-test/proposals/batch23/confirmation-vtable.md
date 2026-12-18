# Batch23: vtable ConfirmationScreen — audit + fix key function

HEAD `d76ccd1`, host saja: ADB mati, tidak ada perangkat, tidak ada
commit. Basis: `proposals/batch22/asan-ubsan.md` §2 (29/106 test
ASan/UBSan gagal link `undefined reference to vtable for
ConfirmationScreen`). Label TERAMATI / INFERENSI / BELUM TERBUKTI.
Verified tidak berubah (host bukan bukti perangkat).

## Vonis

TERAMATI: akar masalahnya bukan sanitizer semata —
`ConfirmationScreen` adalah satu-satunya class di rantai
SelectScreen yang destruktornya **terdeklarasi tapi tidak pernah
terdefinisi di source**. Fix aman: definisi kosong
`ConfirmationScreen::~ConfirmationScreen() {}` di
`source/game/HUD/ConfirmationScreen.cpp` (pola yang sama persis
dengan CharSelectScreen/YesNoScreen/OkScreen/CloudWaitScreen/
SaveSelectScreen), plus pembaruan dua komentar basi. Sesudah fix,
subset ASan yang sebelumnya gagal link (termasuk
`test_init_overlay`) ter-link; kegagalan run yang tersisa adalah
kelas lama batch22 §3 (vptr fake-object/downcast), bukan temuan
baru dari fix ini. Perilaku tidak berubah (§3).

## 1. Audit (TERAMATI)

- Deklarasi: `LoadScreen.h` (definisi minimal class, size 0x68,
  public CharSelectScreen) mendeklarasikan berurutan
  `~ConfirmationScreen() override;`, `Render(int) override;`,
  `GetStartY() override;`. Menurut Itanium C++ ABI, key function
  adalah virtual non-inline non-pure **pertama** yang
  dideklarasikan — jadi destruktor. Vtable + typeinfo hanya
  di-emit TU yang mendefinisikan key function.
- Definisi: `ConfirmationScreen.cpp` hanya mendefinisikan
  `GetStartY` (0x367538) dan `Render` (0x367544). Destruktor tidak
  terdefinisi di `source/` mana pun. `nm libgtarev.a` (build-host
  pra-fix): `ConfirmationScreen.cpp.o` hanya `T Render/GetStartY`;
  referensi tak terpenuhi di lib: 7× `U _ZN18ConfirmationScreenD2Ev`
  (OkScreen/CloudWaitScreen/YesNoScreen/DeleteScreen/SaveScreen/
  DownloadScreen/LoadScreen TU), 3× `U _ZTI18ConfirmationScreen`
  (Ok/CloudWait/YesNo — typeinfo base di vtable turunan), 0
  definisi `_ZTV/_ZTI/D1/D2/D0`.
- Kenapa build normal lulus: (a) tidak ada referensi `_ZTV` di
  build biasa — ctor inline hanya memasang vptr turunan;
  (b) `U D2` dan `U _ZTI` ditambal weak stub di
  `tests/collision_stubs.cpp` (`stub_we_loadscreen__6` no-op untuk
  D2, `stub_wy_ti_confirmation[64]` kosong untuk typeinfo);
  (c) 8 test screen mendefinisikan sendiri
  `ConfirmationScreen::~ConfirmationScreen() {}` (load/save/
  download/delete/yes_no/confirmation/ok/cloud_wait), dan
  `--allow-multiple-definition` (CMakeLists) membuat duplikat
  strong tidak error.
- Kenapa UBSan gagal: instrumentasi `-fsanitize=vptr` di ctor
  inline (`LoadScreen.h:107`, dipanggil ctor inline
  YesNo/Ok/CloudWait) memaksa referensi eksplisit ke
  `_ZTV18ConfirmationScreen` untuk cek tipe dinamis subobjek base.
  Reproduksi batch23 pra-fix di build dir batch22
  (`~/tmp-big/gtarev-asan-batch22`, flag persis batch22):
  `make test_init_overlay` gagal link dengan
  `undefined reference to vtable for ConfirmationScreen` dari
  `LoadScreen.h:107` via `SaveScreen.cpp.o` — sama seperti §2
  batch22.
- Asli (TERAMATI, dari header yang ada): di build terkunci tidak
  ada simbol ctor/dtor/vtable/typeinfo ConfirmationScreen sama
  sekali; ctor inline, destruktor implisit, class tidak pernah
  diinstansiasi langsung (hanya lewat YesNo/Ok/CloudWait), dan
  D0 turunan memanggil `SelectScreen::~SelectScreen` langsung.
  `Render`/`GetStartY` weak (inline di class asli).

## 2. Fix (3 file, +27/−5 baris)

1. `source/game/HUD/ConfirmationScreen.cpp`: tambah definisi
   kosong `ConfirmationScreen::~ConfirmationScreen() {}` dengan
   komentar alasan (key function, batch22, rantai destruksi).
2. `source/game/HUD/ConfirmationScreen.h`: catatan integrasi
   diperbarui — TU ini kini meng-emit vtable/typeinfo/D1/D2/D0
   yang tidak punya padanan simbol di asli.
3. `source/game/HUD/LoadScreen.h`: komentar basi
   `// external, D0 only` diganti keterangan implisit-di-asli +
   definisi kosong di ConfirmationScreen.cpp.

Sengaja **tidak** diubah: 8 definisi destruktor di test dan 2 weak
stub di `collision_stubs.cpp`. Keduanya kini kalah/ter-shadow oleh
definisi strong di lib (weak stub) atau identik kosong
(`--allow-multiple-definition`, definisi test yang menang di
binary test itu) — menghapusnya adalah churn 9 file tanpa
perubahan perilaku; kandidat cleanup integrator bila mau, bukan
syarat fix. Rekomendasi batch22 §5 `-fno-sanitize=vptr` untuk run
penuh tetap berlaku untuk kelas vptr lain (13/19 gagal run
batch22), tapi kelas gagal-link 29 test ini sekarang hilang dari
sumbernya, bukan dibungkam flag.

## 3. Kenapa perilaku tidak berubah (INFERENSI kuat, berdasar §1)

- Badan kosong: compiler hanya meng-generate panggilan destruktor
  base `CharSelectScreen::~CharSelectScreen` (kosong, terdefinisi
  di CharSelectScreen.cpp), yang berantai ke
  `SelectScreen::~SelectScreen` (badan nyata, SelectScreen.cpp).
  Net destruksi YesNo/Ok/CloudWait = SelectScreen dtor — persis
  D0 asli. Sebelum fix, jalur yang sama di test tanpa definisi
  sendiri berhenti di weak stub no-op (rantai SelectScreen
  **terlewat**); fix mengembalikan rantai yang dimaksud, bukan
  menambah perilaku baru. Di 8 test screen, definisi kosong
  mereka sudah berantai sama persis.
- Simbol baru `_ZTV/_ZTI/_ZTS/D0/D1/D2 ConfirmationScreen` tidak
  ada di asli — sama seperti yang sudah diterima untuk
  CharSelectScreen (implisit di asli, D0 saja) dan
  YesNo/Ok/CloudWait/SaveSelectScreen yang semuanya mendefinisikan
  destruktor kosong dan meng-emit vtable. Ledger tidak berubah:
  tidak ada simbol ledger baru yang diklaim reversed/verified;
  dua simbol ledger ConfirmationScreen tetap Render/GetStartY.
- Layout/vtable slot tidak berubah: deklarasi class tidak
  disentuh selain komentar; `VALIDATE_SIZE 0x68` tetap.

## 4. Verifikasi (TERAMATI)

ASan/UBSan subset (build dir batch22, flag batch22 persis:
`-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all`,
`ASAN_OPTIONS=detect_leaks=0:detect_odr_violation=0`):

- Link: 11/11 target ter-link — 3 yang termasuk 29 gagal-link
  batch22 (`test_init_overlay`, `test_birds`, `test_physical`)
  + 8 test screen (confirmation/yes_no/ok/cloud_wait/load/save/
  download/delete). Pra-fix `test_init_overlay` gagal link
  (reproduksi §1); pasca-fix lulus link.
- Run: 4 lulus penuh (confirmation, load, save, delete).
  7 gagal di error pertama, semuanya kelas lama batch22 §3,
  tidak satu pun menyentuh ConfirmationScreen/destruktor:
  downcast vptr fake-probe (yes_no/ok/cloud_wait/download),
  member-access vptr (physical), SEGV runtime ubsan
  `checkTypeInfoEquality` (init_overlay — jadi quirk
  `version_name` InitOverlay batch22 §4 **masih BELUM TERBUKTI**
  di bawah sanitizer, butuh `-fno-sanitize=vptr`), dan
  `test_birds` global-buffer-overflow alias
  `TempVertexBuffer` saat static-init — catatan: saat run ini
  `WaterLevel.cpp` sedang diubah worker batch23 lain di tree yang
  sama, jadi hasil birds terkontaminasi edit bersamaan dan tidak
  diklaim sebagai temuan bersih; di luar scope fix ini.
- `nm` pasca-fix pada `libgtarev.a` ASan dan objek arm64
  (NDK 26 `aarch64-linux-android26-clang++ -c
  ConfirmationScreen.cpp`, kompilasi bersih): TU ini kini
  meng-emit `T D0/D1/D2` dan `_ZTV/_ZTI/_ZTS`
  ConfirmationScreen (`V` vague-linkage di host GCC, `D/D/R`
  di arm64 clang) di samping Render/GetStartY.

Referensi `U` di lib ASan pasca-fix (7× D2, 7× `_ZTI`, 5×
`_ZTV` — yang terakhir hanya muncul karena instrumentasi vptr)
kini semuanya terpenuhi definisi di `ConfirmationScreen.cpp.o`
dalam arsip yang sama.

## 5. Host normal + batas

TERAMATI: build host normal dari nol di dir sendiri
(`~/tmp-big/gtarev-batch23-host`, tanpa sanitizer), subset 11
test yang sama: **11/11 ter-link dan lulus run** (init_overlay,
birds, physical, confirmation, yes_no, ok, cloud_wait, load,
save, download, delete — semua exit 0). Jadi fix tidak
mematahkan jalur normal, termasuk 8 test yang mendefinisikan
destruktornya sendiri dan weak stub yang kini ter-shadow.

Batas jujur: subset 11 test, bukan 29 penuh dan bukan run penuh
1.313; 26 test task-* dari daftar 29 batch22 tidak di-link ulang
satu per satu (INFERENSI: sebab link-nya identik satu simbol yang
sama, kini terdefinisi — tapi itu inferensi, bukan 26 bukti link).
Tidak ada perangkat, verified tidak berubah. Tree bersama:
`WaterLevel.cpp` + `test_batch23_beachtoys.cpp` adalah edit worker
lain, tidak disentuh worker ini.
