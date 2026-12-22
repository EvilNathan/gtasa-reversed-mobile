# Vehicle batch67 (worker slice)

Basis: HEAD `a91f7cb`, verified 16.079/18.265. Hasil batch66
`vehicle_wave14.jsonl`: 573 case, 529 pass / 0 fail / 40 crash /
4 timeout; 405 simbol/entry, 403 all-pass, 2 pass-but-vetoed,
0 belum pernah pass.

Delta case: **573 → 529** (−44 pensiun veto, tanpa varian baru).
Plafon klaim: **+2 verified** (e354+e380) bila 529 case tersisa
pass semua di rerun batch67; sesudah itu frontier vehicle
wave14 tuntas 405/405 simbol. Worker tidak mengklaim verified.

## Triase crash tersisa (TERAMATI)

Seluruh 40 crash + 4 timeout adalah varian lama dua simbol
yang sama, dan keduanya kini pass di mode 23:

- `e354` `CHeli::GenerateHeli(CPed*, bool)`:
  `veh_w14_e354_ar` **pass** (checks 188, failures 0,
  nearMisses 8). 22 varian lama (base, `_v`, `_w`, `_x`, `_z`,
  `_aa`–`_aq`) semua crash signal 11.
- `e380` `CTrain::CreateMissionTrain(...)`:
  `veh_w14_e380_ar` **pass** (checks 184, failures 0,
  nearMisses 8). 22 varian lama: 18 crash signal 11 +
  `_ah`–`_ak` timeout 10s.

Jadi tidak ada akar crash baru: akar batch66 terbukti di
perangkat. `seedVariant23` (`nodeFrame(0)[3] |= 3`, root frame
sudah di dirty list engine) menghilangkan store ke `null+8`
di `RwFrameUpdateObjects` lewat `CWorld::Add`, dan ekor
generasi sesudahnya — alokasi node sektor/moving-list di
storage mode-22, `SetUpDriver` return null (heli), out-pointer
+ scan carriage (train) — berjalan penuh dan compare bersih
di kedua sisi. Risiko "akar kedua di ekor" dari proposal
batch66 gugur (TERAMATI, bukan INFERENSI lagi). Tidak ada
perubahan source/ yang diperlukan; tidak ada bug reversed
yang terbukti di slice ini.

## Pensiun veto (44 case)

Semua varian non-pass lama milik e354/e380 dihapus dari
`test_wave14.cpp`; klaim pass `_ar` mode 23 dipertahankan
sebagai satu-satunya case kedua simbol itu (pola yang sama
dengan 371 simbol wave14 lain yang berklaim tunggal).
Seeding mode 0–23, argumen, dan case 403 simbol lain tidak
disentuh, jadi rerun 529 case adalah pengulangan persis
case yang sudah pass di batch66.

## File diubah (hanya slice vehicle)

- `device-test/native/tests/test_wave14.cpp`
  - header batch67;
  - hapus 44 `DT_TEST` veto e354/e380 (daftar di atas).
- `device-test/proposals/batch67/vehicle.md` (file ini).

Tidak diubah: file bersama (CMakeLists, ledger, docs,
RESULTS.md), source/, slice lain. `cases.inc` regen oleh
integrator.

## Ekspektasi + risiko

- Rerun diharapkan 529/529 pass → integrator boleh klaim
  +2 verified (e354/e380) dan wave14 selesai. Fail/crash
  di rerun berarti regresi/flaky di case yang sudah pass,
  bukan frontier baru — isolasi dari diff/signal case itu.
- BELUM TERBUKTI: tidak ada yang tersisa di slice ini
  selain rerun itu sendiri; lane `_ar` adalah satu-satunya
  lane generasi yang teruji A/B (mode <23 memang crash by
  fixture, bukan perilaku fungsi), sama seperti klaim
  tunggal simbol lain.

## Verifikasi worker

- Set case terhadap jsonl batch66 (regex `DT_TEST`):
  529 case unik, yang hilang persis 44 non-pass
  (40 crash + 4 timeout e354/e380), tidak ada case baru,
  529 tersisa semuanya berstatus pass di batch66,
  e354/e380 tersisa persis `_ar`.
- Syntax-check host `g++ -std=c++17 -fsyntax-only
  -Isource -Idevice-test/native` dan NDK 26.2.11394342
  `aarch64-linux-android26-clang++` untuk
  `test_wave14.cpp`: keduanya exit 0.
- Tidak ada build APK, install, rerun device, commit,
  atau push.
