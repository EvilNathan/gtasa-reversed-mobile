# Batch24: cleanup ConfirmationScreen — 8 dtor test + 2 weak stub

HEAD `0fb8b60`, host saja: ADB mati, tidak ada perangkat, tidak ada
commit. Lanjutan `proposals/batch23/confirmation-vtable.md` §2
("menghapusnya adalah churn 9 file … kandidat cleanup integrator").
Label TERAMATI / INFERENSI / BELUM TERBUKTI. Verified tidak berubah.

## Vonis

TERAMATI: kesepuluh definisi ter-shadow bisa dihapus semua — 8
definisi `ConfirmationScreen::~ConfirmationScreen() {}` di test
(load/save/download/delete/yes_no/confirmation/ok/cloud_wait) dan
2 weak stub di `tests/collision_stubs.cpp` (`stub_we_loadscreen__6`
untuk `_ZN18ConfirmationScreenD2Ev`, `stub_wy_ti_confirmation[64]`
untuk `_ZTI18ConfirmationScreen`) — **asal dihapus bersamaan** dan
dengan satu penyesuaian di `test_ok_screen` (weak→strong, §2).
Sesudah cleanup satu-satunya definisi dtor di tree adalah
`source/game/HUD/ConfirmationScreen.cpp:56` (batch23). Subset
screen 28/28 lulus ctest (§4). Perilaku test tidak berubah:
Render/GetStartY double tiap test tetap yang menang, rantai
destruksi tetap sampai `SelectScreen::~SelectScreen` double.

## 1. Kenapa harus bersamaan (TERAMATI)

Urutan link CMake (`link.txt`): `test.o`, `collision_stubs.o`,
baru `libgtarev.a`. Jadi weak stub D2/typeinfo yang terlihat
**sebelum** arsip memenuhi referensi `U D2/_ZTI` dan mencegah
linker menarik `ConfirmationScreen.cpp.o` dari arsip — weak stub
itu bukan sekadar ter-shadow, ia aktif menahan TU lib di test yang
Render/GetStartY-nya sudah di-double kuat (load/save/download/
delete/yes_no/cloud_wait).

Bukti kontrafaktual: `test_yes_no_screen` baru (dtor test dihapus)
di-link melawan `collision_stubs.o` lama (weak stub masih ada)
**gagal run**: `FAIL log_ == "selectDtor;"` — D2 jatuh ke weak
no-op, rantai CharSelect→SelectScreen terlewat. Menghapus dtor
test saja tanpa weak stub = regresi diam-diam. Sebaliknya
menghapus keduanya: `U D2/_ZTI` menarik `ConfirmationScreen.cpp.o`,
dtor kosong lib berantai ke CharSelect/SelectScreen double test
persis seperti definisi test lama. `nm` kedelapan binary hasil:
semuanya kini memuat `T D0/D1/D2` + `V _ZTV/_ZTI
ConfirmationScreen` dari lib; Render/GetStartY tetap alamat
double test (kecuali test_confirmation, memang lib).

## 2. Penyesuaian yang terpaksa: test_ok_screen weak→strong

TERAMATI: `test_ok_screen` satu-satunya yang Render/GetStartY
double-nya **weak** (log `confirmRender;` / 140.0f). Begitu TU lib
tertarik untuk dtor/vtable, Render **strong** lib mengalahkan
double weak. Kontrafaktual teruji: varian weak dipertahankan →
link lulus, run gagal `FAIL log_ == "confirmRender;"` (Render asli
jalan). Perbaikan: double dijadikan strong, pola yang sama persis
dengan test_yes_no/cloud_wait yang sudah strong — definisi test
menang atas lib lewat `--allow-multiple-definition` + urutan link,
perilaku teramati identik (log + 140.0f). Tanpa penyesuaian ini
dtor test_ok tidak aman dihapus; dengan penyesuaian, aman.

## 3. Perubahan (9 file test, +98/−38 baris)

1. 8 file `tests/test_{load,save,download,delete,yes_no,
   confirmation,ok,cloud_wait}_screen.cpp`: definisi dtor dihapus,
   komentar basi diperbarui (termasuk klaim lama "reversed TU
   deliberately does not provide one" di test_confirmation yang
   sejak batch23 salah — standalone build-nya bahkan sudah gagal
   link multiple-definition sebelum cleanup ini, TERAMATI).
2. `tests/collision_stubs.cpp`: 2 weak stub dihapus, diganti
   komentar penanda batch24 di kedua lokasi.
3. Resep build standalone di header 7 test ditambah
   `ConfirmationScreen.cpp` + `-Wl,--allow-multiple-definition`
   (test_confirmation tidak perlu flag: tidak ada duplikat).
   Empat test yang belum punya double untuk referensi Render TU
   lib (load/save/delete/ok: `CText::Get`, `DrawTextDirect`,
   `TheText`) diberi double weak inert — tidak pernah dipanggil,
   Render lib ter-shadow double strong test; di link CMake
   referensi yang sama juga masih ditambal weak stub lama
   (`stub_ext_137`, `stub_sel_10`, `stub_ext_data_8`).

Sengaja **tidak** dihapus: weak stub ketiga
`stub_restore_ag_confirmationscreen_0`
(`_ZN18ConfirmationScreen9GetStartYEv`, collision_stubs.cpp:8124).
Ia juga ter-shadow definisi strong lib sejak sebelum batch23,
tapi di luar scope "2 weak stub" batch23/batch24; kandidat
cleanup berikutnya (INFERENSI aman dengan alasan yang sama:
`U GetStartY` menarik TU yang sama — belum teruji, jangan klaim).
Double Render/GetStartY test juga dipertahankan semua: beberapa
sengaja beda dari lib (return 0.0f, log), menghapusnya mengubah
perilaku test, bukan cleanup.

## 4. Verifikasi (TERAMATI, host)

- Baseline pra-edit: 8 binary screen lama di build-host run exit 0.
- Link+run manual persis flags/urutan `link.txt` melawan
  `build-host/libgtarev.a`: **28/28 PASS** (27 test `*screen*` +
  `test_init_overlay`, korban gagal-link batch22/23).
- CMake + ctest subset yang sama sesudahnya:
  `ctest -R "screen|init_overlay"` → **100% tests passed, 0 failed
  out of 28**.
- Standalone per resep header: **8/8 link + run exit 0**
  (sebelum cleanup test_confirmation standalone gagal link).
- Kontrafaktual: weak stub dipertahankan → yes_no gagal
  `selectDtor;`; double weak ok dipertahankan → ok gagal
  `confirmRender;` (§1–2). Jadi kedua penyesuaian terbukti perlu,
  bukan churn.

## 5. Batas jujur

- Full ctest 1.313 **tidak** dijalankan (scope tugas: subset
  screen). `collision_stubs.o` ter-link ke semua test, jadi
  relink penuh adalah gerbang integrator. INFERENSI aman: test
  non-screen yang menarik TU ber-`U D2/_ZTI` (7 TU lib per
  batch23 §1) akan menarik `ConfirmationScreen.cpp.o` dengan
  cara yang sama, dan referensi tambahannya tertambal lib/weak
  stub yang masih ada — tapi itu inferensi, bukan 1.285 bukti.
- Tidak ada perangkat; verified tidak berubah. Ledger tidak
  disentuh; tidak ada simbol baru diklaim.
- Tree bersama: edit worker lain (`device-test/RUN-PLAN-BATCH.md`,
  libpng L12/L19 + test-nya, proposal batch24 lain) tidak disentuh
  worker ini. Build subset di build-host ikut me-relink target
  screen + init_overlay saja.
