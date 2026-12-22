# Vehicle batch65 (worker slice)

Basis: HEAD `5343bed`, verified 15.979/18.265. Hasil batch64
`vehicle_wave14.jsonl`: 604 case, 525 pass / 1 fail / 74 crash /
4 timeout; 405 simbol/entry, 401 all-pass, 2 pass-but-vetoed,
2 belum pernah pass.

Perubahan status batch64 (TERAMATI):

- `e127` `CHeli::SearchLightCone`: `_am`/`_an`/`_ao` pass
  (fix clip `t` komponen z terbukti), `_ap` fail (checks 180,
  failures 4, first diff aux @579 orig `bf` rev `3f`).
- `e209` `CTrain::SkipToNextAllowedStation`: `_ao`/`_ap` pass
  (fix nama `ms_pArrayBase` terbukti, ekor LoadScene jalan).
- `e354` `CHeli::GenerateHeli`: 21 crash (termasuk `_ap`).
- `e380` `CTrain::CreateMissionTrain`: 17 crash, 4 timeout
  (timeout hanya varian lama `_ah`–`_ak`; `_ap` crash).

Delta case: **604 → 571** (−36 pensiun veto, +3 varian `_aq`
mode 22). Plafon potensi: +2 verified dari pensiun veto
(e127/e209, syarat case pass tersisa pass lagi di rerun dan
`_ap` e127 tidak lagi fail sesudah fix di bawah) +2 bila
e354/e380 `_aq` pass. Worker tidak mengklaim verified.

## Pensiun veto (36 case)

Semua varian crash lama milik dua simbol yang kini pass:

- e127: 17 case (base, `_v`, `_w`, `_x`, `_z`, `_aa`–`_al`).
  Tersisa `_am`/`_an`/`_ao` (pass), `_ap` (fail, dipertahankan
  untuk rerun fix CrossProduct), `_aq` baru.
- e209: 19 case (base, `_v`, `_w`, `_x`, `_z`, `_aa`–`_an`).
  Tersisa `_ao`/`_ap` (pass).

Verifikasi set case terhadap jsonl batch64 (host, regex
`DT_TEST`): 571 case unik, yang hilang persis 36 crash di
atas, yang baru persis 3 `_aq`, non-pass tersisa hanya
e354/e380 semua varian + e127 `_ap`.

## Akar + fix

### e127 `_ap` fail — swap CrossProduct batch64 salah (TERAMATI)

Aux @579 = byte tanda `ellipseSide.x` (slot x ketiga di
aux+0x240, komponen x). Host geometry lane `_ap`
(source (0,0,10), target (10,10,0), radius 5,
startRadius 0,05):

- Rev batch64 (`axisA = z × dir`, `axisB = dir × axisA`):
  `ellipseSide = (+0,7466, −0,7466, 0)`, byte tanda x `3f`;
  `ellipseForward = (−1,2086, −1,2086, 0)`.
- Orig (`axisA = dir × z`, `axisB = axisA × dir`):
  `ellipseSide = (−0,7466, +0,7466, 0)`, byte tanda x `bf`;
  `ellipseForward` identik.

Cocok persis dengan diff perangkat (side.x beda tanda,
forward tidak beda — first diff di @579, sesudah region
forward aux+0x200). Jadi `CrossProduct` orig adalah
standar a × b (fnmsub = hasil kali − hasil kali tersimpan,
sesuai catatan `Maths.cpp`), dan klaim batch64 "b × a"
salah. Fix di `source/game/Vehicles/Heli.cpp`: kembalikan
urutan argumen asli kedua call
(`axisA = CrossProduct(dir, z)`,
`axisB = CrossProduct(axisA, dir)`); definisi global
`CrossProduct` tidak diubah. `_aq` e127 = lane `_ap` yang
sama di mode 22 (seedVariant22 no-op untuk SearchLight),
jadi `_ap`+`_aq` sama-sama menguji fix ini.

BELUM TERBUKTI: bit-exact float ellipse sesudah fix
(urutan FMA rev vs orig bisa beda kecil; framework
near-miss menoleransi float dekat).

### e354/e380 generasi — akar BELUM TERBUKTI, lane mode 22 (INFERENSI)

Fakta pembanding (TERAMATI): `_ap` slot-1 ter-seed tetap
crash, jadi keadaan slot nol bukan akar (atau bukan
satu-satunya). Ctor heli/train pass di mode lama
(`_af`/`_ae`, model 417/537), Teleport dan train
ProcessControl pass; generasi memakai model 497/449,
createdBy 4, lalu ekor `CWorld::Add` (heli) /
ProcessControl+Remove+Add (train) atas objek hasil ctor
dengan clump hidup — kombinasi yang belum pernah pass.

Dua lane `seedVariant22` (hanya e354/e380, di atas
mode 21):

1. **Slot 1 dinolkan pra-ctor.** Alokasi tetap ke slot 1
   (snapshot-compared, diskriminatif), tetapi keadaan
   ter-seed slot 1 yang tidak ditimpa rantai ctor
   (driver/tow/audio-vtable/node lanes) dihilangkan —
   keadaan slot pool segar. Bila `_aq` pass, akar ada di
   lane ter-seed itu; bila tetap crash, akar di ekor
   generasi.
2. **Storage khusus pool node.** TERAMATI dari fixture:
   kesepuluh shared pool memakai `storage = entBuf`.
   Alokasi node sektor/moving-list di `CWorld::Add`
   (`CPtrNodeDoubleLink` 0x18, `CEntryInfoNode` 0x28)
   menulis item/prev/next menimpa lane model-info di
   entBuf (colModel +0x30, structure +0x90, warna
   +0x658) yang dibaca ekor generasi sesudahnya.
   Mode 22 memberi pool single-link/double-link/
   entry-info storage sendiri di aux+0x900 (bebas:
   frame arg berakhir 0x8D8, col model di 0xC00),
   ukuran 8 slot (8×0x10 + 8×0x18 + 8×0x28 = 0x280,
   berakhir 0xB80). Pointer node tetap ter-normalisasi
   sebagai offset aux yang sama di kedua sisi, dan isi
   node ikut snapshot aux — tetap diskriminatif, bukan
   masking. Flag/freeIndex memakai lane seedSide
   (slot 0 occupied).

Risiko lane 2: alokasi node >8 per pool dalam satu call
(sektor bound-rect radius 2,5 → 1–4 sektor; train
Remove membebaskan sebelum Add) akan menghabiskan pool
dan operator new mengembalikan null — crash baru yang
berbeda sebabnya. INFERENSI jumlah alokasi cukup;
BELUM TERBUKTI di perangkat.

## File diubah (hanya slice vehicle)

- `source/game/Vehicles/Heli.cpp`
  - urutan argumen dua CrossProduct SearchLightCone
    dikembalikan; komentar TERAMATI batch65.
- `device-test/native/tests/test_wave14.cpp`
  - header batch65;
  - `seedVariant22` + gate `mode >= 22` di `runEntry`;
  - pensiun 36 `DT_TEST` veto e127/e209;
  - 3 `DT_TEST` `_aq` mode 22 (e127/e354/e380) di akhir file.
- `device-test/proposals/batch65/vehicle.md` (file ini).

Tidak diubah: file bersama (CMakeLists, ledger, PROGRESS,
README, RESULTS), seeding/argumen mode<22. `cases.inc`
regen oleh integrator. Perubahan worker slice lain di
working tree tidak disentuh.

## Ekspektasi + catatan integrator

- Rerun A/B: e127 `_am`/`_an`/`_ao`/`_ap`/`_aq` dan e209
  `_ao`/`_ap` diharapkan pass semua → apply veto membuka
  +2 (e127/e209 keluar dari `reversed`).
- e354/e380 `_aq`: pass → +2 lagi (total plafon +4);
  fail → diff pertama menunjuk field ekor generasi;
  crash → akar bukan slot ter-seed maupun korupsi
  entBuf oleh node, isolasi per-callee
  (AudioService train / `CWorld::Add` cabang RW /
  FindGroundZ heli) jadi langkah batch berikutnya.
- Jangan klaim e354/e380 dari case lama: semua varian
  non-`_aq` masih crash/timeout dan tetap memveto sampai
  dipensiunkan sesudah `_aq` pass.

## Verifikasi worker

Syntax-check host + NDK 26.2.11394342
`aarch64-linux-android26-clang++ -std=c++17 -fsyntax-only
-Isource -Idevice-test/native` untuk `test_wave14.cpp`
dan `Heli.cpp`: keduanya exit 0. Set case diverifikasi
terhadap jsonl batch64 (di atas). Tidak ada build APK,
akses perangkat/ADB, atau commit/push.
