# Batch66 HUD — pensiun 378 crash superseded, mode-27 (_av) 24 simbol sisa

Basis: HEAD `cbe3621`, verified 16.029/18.265.
Batch65: `hud_wave15` 1.613 case = 1.189 pass /
10 fail / 414 crash, 656 simbol **semua verified**
(silang ledger: 656/656; e401 naik batch65, HUD
tuntas). Tidak ada klaim verified baru di sini —
plafon klaim +0; tujuan batch ini murni memangkas
crash frontier terbesar (414) tanpa menyembunyikan
bukti. Tanpa perangkat/ADB/build APK/commit/push/
file bersama/samptest.

## Triase batch65 (TERAMATI dari jsonl)

- `hudui01_menu_geometry_consts` fail → **pass**
  (6.283 cek): fix VectorInBox NaN max.x batch65
  terbukti di perangkat, tuple max.y NaN baru juga
  lolos.
- 10 case `DrawAmmo` (2) + `DrawWeaponIcon` (8)
  pass → **crash** lagi. Flaky antar-batch
  TERAMATI: pass batch62/63/64, crash batch60/65
  (batch61 campuran), elapsed crash ±259–265 ms
  vs pass ±108 ms. Dua simbol itu satu-satunya
  tanpa pass batch65 (654/656 has pass), tapi
  sudah verified dari pass sebelumnya.
- Crash 414 terurai persis (script jsonl ×
  `DT_TEST` × mode `runCase`):
  - **374** varian mode 0–3 (142/141/46/45) dari
    simbol yang sudah **pass di mode lebih tinggi**
    batch65 — fixture lama tanpa sink/seed kaya,
    superseded oleh varian pass-nya.
  - **4** varian generik `CMenuSystem::InputGridMenu`
    (19_1/19_1_v) + `ActivateItems` (43_4/43_4_v)
    yang ter-cover pass curated `hudui03_*`
    (5 + 1 case pass batch65).
  - **36** crash 24 simbol yang pass-nya hanya
    mode 0/1: 18 simbol crash `_v` mode-1 tunggal
    (mis. KeyboardControlsScreen ×5), DrawText/
    DrawTextDirect crash mode 1/2/3 (6 case),
    `Menu_LoadSettings`/`CMenuManager::LoadSettings`
    crash `_ai` mode-14 (2 case), + 10 flaky weapon
    di atas.
    Simbol-simbol ini tidak pernah dapat varian
    kaya karena pool mode lama hanya mengambil
    simbol belum-pernah-pass.
- Fail 10 sama seperti batch64 (diff memori
  `orig=<nonzero> rev=00` WidgetList/HelpText/
  HID/AssignImage + `CWidgetPlayerInfo::Update`).
  Akar BELUM TERBUKTI, simbol semua verified +
  punya pass; tidak disentuh (diff nyata, bukan
  crash — menghapusnya menyembunyikan bukti).

## Akar + fix (adapter saja, source tidak diubah)

### 1. Pensiun 378 crash superseded

- Pola pensiun veto batch43/47/65, kini tanpa
  klaim yang terblokir: 374 + 4 blok `DT_TEST`
  di atas dihapus. Verifikasi script: yang hilang
  persis 378 case crash, 0 pass/fail ikut hilang,
  setiap simbol yang case-nya dihapus tetap punya
  ≥1 pass tersisa (mode lebih tinggi / curated).
- Ini bukan menaikkan verified (sudah 656/656)
  dan bukan menyembunyikan regresi badan: varian
  yang dipertahankan fixture-nya lebih kuat
  (mode kumulatif: sink GOT + seed per-class).

### 2. Mode-27 (_av) untuk 24 simbol sisa

- 24 case baru `hud_w15_e{47,162,257,258,265,272,
  293,387,402,404,410,429,470,507,518,531,532,570,
  571,573,584,614,615,616}_av`, `runCase` mode 27
  kumulatif (installMode7–26 + seedVariant s.d.
  21), jadi 22 simbol non-weapon pertama kali
  dapat sink/seed mode16–21. Akar crash `_v`
  mereka INFERENSI: seed mode-1 membuka jalur
  lebih dalam yang menyentuh sink belum ter-seed;
  mode16–21 mem-patch sink render/font/HID/menu
  itu (terbukti mengangkat pool simbol lain di
  batch54–58).
- DrawAmmo/DrawWeaponIcon: varian tertinggi lama
  mode15/16, jadi belum pernah dapat fake
  `GetWeaponInfo` mode17 + seed ped type22 mode18
  — badan masih menyentuh tabel weapon-info asli
  yang state-nya tergantung case sebelumnya
  (INFERENSI akar flaky). `installMode27` khusus
  dua simbol itu: re-patch `GetWeaponInfo` ke fake
  info penuh (modelId +0xC=1, gate +0x14=2,
  clipSize +0x20=12; fake mode17 +0x14=0 membuat
  DrawAmmo early-return sebelum jalur font) +
  fake `CDarkel::FrenzyOnGoing` (return 0) +
  `CPed::GetWeaponSkill` (return 1), nama rev_
  dengan fallback nama polos (pola batch63),
  `c.check bits==0x3F` + marker sandbox
  `mode27_patch<bits>`. Flag installer hanya
  diset pada case weapon (case _av pertama bukan
  weapon). `seedVariant27` re-assert lane ped
  type22/clip12/total60 + nama model `"wicon"` di
  ped+0xC (`ms_modelInfoPtrs[1]` menunjuk ped itu
  sendiri sejak seed14, `DrawWeaponIcon` strcpy
  nama dari sana).
- 36 crash lama 24 simbol itu **tidak disentuh**:
  veto sampai `_av` pass di perangkat, pensiun
  batch berikut (pola batch sebelumnya).

Case 1.613 → **1.259** (−378 +24).

## Perubahan

- `device-test/native/tests/test_wave15_hud.cpp`:
  header batch66, hapus 378 `DT_TEST` crash
  superseded, `installMode27`/`seedVariant27` +
  wiring `runEntry`/`resetSide`, 24 `DT_TEST` _av
  di akhir file.
- `device-test/proposals/batch66/hud.md` — file ini.
- Source game tidak diubah: tidak ada akar bug
  badan yang terbukti batch ini.

## Verifikasi lokal

- Script jsonl × `DT_TEST`: 1.259 case unik;
  hilang persis 378 crash, tambah persis 24 _av,
  sisa teramati batch65 = 1.189 pass / 10 fail /
  36 crash; 0 simbol kehilangan pass satu-satunya.
- Silang ledger × jsonl batch65: 656 simbol,
  656 verified.
- Syntax-check host `g++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Idevice-test/native
  -fsyntax-only test_wave15_hud.cpp`: exit 0,
  tanpa warning. (Compile arm64 oleh integrator.)
- `git diff --check` bersih; hanya 1 file slice
  hud + proposal ini yang berubah.

## Ekspektasi + risiko veto/regresi

- Rerun diharapkan: 1.259 case = **1.213 pass**
  (1.189 + 24 _av) / 10 fail / **36 crash** bila
  semua _av pass; crash turun 414 → 36. Bila
  sebagian _av crash, crash = 36 + jumlah itu,
  tetap ≤60, dan simbolnya teridentifikasi persis
  untuk mode-28. Pass _av membuka pensiun 36 veto
  lama batch67 → crash HUD menuju 0 (fail 10
  tersisa).
- Risiko regresi rendah: penghapusan hanya case
  crash yang simbolnya pass di fixture lebih kuat;
  mode-27 hanya menambah case + installer/seed
  ter-guard simbol weapon (patch GOT weapon
  persisten sesudah case _av weapon pertama, tapi
  _av di akhir file — case sesudahnya hanya _av
  lain, dan fake-nya deterministik dua sisi).
- Risiko veto: tidak ada klaim baru; 36 crash lama
  sengaja dipertahankan sebagai veto sampai _av
  terbukti pass, jadi pass _av tidak bisa
  mengklaim apa pun secara diam-diam. DrawAmmo/
  DrawWeaponIcon tetap verified dari pass lama
  walau _av crash lagi — tapi itu akan membuktikan
  akar flaky bukan (hanya) tabel weapon-info.
- BELUM TERBUKTI sampai rerun: _av pass, bits
  mode27 = 0x3F (nama rev_ Frenzy/GetWeaponSkill
  belum pernah ter-patch; fallback polos menutup
  kasus UND, kegagalan tampil sebagai fail
  `mode27 sinks GOT` + marker, bukan crash senyap).

## Permintaan integrator

1. Regen `cases.inc` (1.259 case hud_wave15).
2. Rerun grup HUD di perangkat; laporkan status
   24 _av + marker `mode27_patch*` bila ada.
3. Bila _av pass semua: batch67 pensiun 36 veto
   lama. Bila DrawAmmo/DrawWeaponIcon _av crash:
   marker membedakan patch tak mendarat vs badan.
