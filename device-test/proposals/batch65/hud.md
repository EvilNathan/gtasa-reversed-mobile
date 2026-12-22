# Batch65 HUD — pensiun veto e401 (+1), fix VectorInBox NaN max.x

Basis: HEAD `5343bed`, verified 15.979/18.265.
Batch64: `hud_wave15` 1.636 case = 1.198 pass /
11 fail / 427 crash, 656 simbol (silang ledger:
655 verified + 1 reversed = e401). Tidak ada
klaim verified di sini; verified hanya dari rerun
A/B di perangkat oleh integrator sesudah regen
`cases.inc`. Tanpa perangkat/ADB/build APK/
commit/push/file bersama/samptest.

## Triase batch64 (TERAMATI dari jsonl)

- e401 `SelectScreen::OnSocialClub` `_ar`/`_as`/
  `_at`/`_au` **semua pass** (checks 27/28/29/30,
  failures 0). Fix fallback nama polos
  `EnterSocialCLub` batch64 terbukti di perangkat;
  badan kedua sisi cocok utuh mode 23–26. Syarat
  pola batch sebelumnya terpenuhi: pass mode
  tertinggi (`_au` mode-26, patch semua sink
  terbukti mendarat bits `0x3FF`) sebelum pensiun
  veto.
- 656/656 simbol punya minimal satu case pass;
  e401 satu-satunya simbol reversed HUD. Crash/
  fail tersisa semua simbol verified lama, bukan
  veto klaim baru.
- Crash 427 = 23 varian e401 mode ≤22 (veto,
  dipensiunkan batch ini) + 404 varian lama simbol
  verified (mode dasar/`_v`/`_w`/`_x` tanpa fixture
  sink lengkap). Tidak disentuh: tidak ada klaim
  yang terblokir olehnya.
- Fail 11: `hudui01` VectorInBox edge (diperbaiki
  batch ini, di bawah) + 10 lain pola diff memori
  `orig=<nonzero> rev=00` (`CWidgetList::AddItem`,
  `CWidgetListShop::AddItem`/`AssignImage` ×2,
  `CWidgetHelpText::AddMessageToQueue`,
  `CWidgetPlayerInfo::Update`, curated
  hudui05/06/08/08-hid). Akar 10 itu BELUM
  TERBUKTI (dugaan field pointer/string yang tidak
  ternormalisasi di fixture); semua simbolnya
  sudah verified + punya case pass, jadi tidak
  memblokir klaim dan tidak diutak-atik batch ini.

## Akar + fix

### 1. Pensiun veto e401 (adapter)

- TERAMATI: 23 varian crash (`50_1`/`50_1_v`/
  `50_0_v_w` + `e401_x`..`e401_aq`, mode ≤22)
  crash karena fixture lama tidak mem-patch sink
  `EnterSocialCLub` UND dengan nama polos (akar
  batch63/64), bukan karena badan rev salah —
  terbukti `_ar`–`_au` pass sesudah patch benar.
- Fix: 23 blok `DT_TEST` itu dihapus. Tersisa
  `_ar` (mode 23), `_as` (24), `_at` (25), `_au`
  (26). Case 1.636 → **1.613** (−23, tanpa case
  baru). Plafon klaim batch65 **+1** (e401 →
  HUD 656/656 verified) bila keempatnya pass
  lagi di rerun.

### 2. VectorInBox NaN max.x (source HUD)

- TERAMATI: `hudui01_menu_geometry_consts` fail
  1 failure dari 6.282 cek, firstFail
  `VectorInBox edge (orig=1 rev=0)`. Deduksi
  tuple `kBox`: satu-satunya tuple yang bisa beda
  orig=1/rev=0 adalah `{{5,5},{0,0},{kNaN,10}}`
  (max.x NaN) — rev menolak via
  `!(pos.x <= max.x)`, orig lolos. Tuple NaN lain
  (pos.x/pos.y/min.x) rev=0 dan tidak jadi
  failure, jadi orig juga menolaknya; tuple
  finite + 500 rand pass, jadi orig tetap menolak
  `pos.x > max.x` finite.
- INFERENSI kuat (akar): cek ketiga orig bentuk
  tolak `pos.x > max.x` (`b.gt`; NaN tidak `>`),
  bukan negasi `pos.x <= max.x` (menolak NaN).
  Komentar batch36 "tiga fcmp b.lt" untuk cek
  ketiga tidak cocok dengan observasi ini.
- Fix `source/game/HUD/MobileMenuFree.cpp`:
  `!(pos.x <= max.x)` → `pos.x > max.x`. Untuk
  nilai non-NaN kedua bentuk identik; NaN pos.x
  tetap tertolak cek min sebelumnya; yang berubah
  hanya NaN max.x (0 → 1, sesuai orig). Simbol
  sudah verified; ini perbaikan quirk, bukan
  klaim baru.
- Adapter: tuple `{{5,5},{0,0},{10,kNaN}}`
  (max.y NaN) ditambah ke `kBox` hudui01 untuk
  mengunci guard `isnan(max.y)` yang selama ini
  belum teruji tuple edge (cset le batch36:
  orig diharapkan 1). BELUM TERBUKTI di perangkat
  sampai rerun; bila tuple baru ini fail
  orig=0, guard isnan yang salah, bukan fix
  max.x di atas.

## Perubahan

- `device-test/native/tests/test_wave15_hud.cpp`:
  header batch65, hapus 23 `DT_TEST` veto e401,
  +1 tuple kBox hudui01. Case 1.636 → 1.613.
- `source/game/HUD/MobileMenuFree.cpp`:
  `VectorInBox` cek ketiga `pos.x > max.x` +
  komentar akar batch65.
- `device-test/proposals/batch65/hud.md` — file ini.

## Verifikasi lokal

- Script jsonl × `DT_TEST`: 1.613 case unik;
  yang hilang persis 23 veto e401, tidak ada case
  baru/hilang lain.
- Silang ledger × jsonl batch64: 656 simbol =
  655 verified + 1 reversed (e401); 656/656 has
  pass.
- Syntax-check host `g++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Idevice-test/native
  -fsyntax-only test_wave15_hud.cpp`: exit 0,
  tanpa warning. `MobileMenuFree.cpp`
  `-fsyntax-only` host: exit 0. (Compile arm64
  oleh integrator.)
- `git diff --check` bersih; hanya 2 file slice
  hud + proposal ini yang berubah.

## Ekspektasi + risiko veto/regresi

- Rerun diharapkan: 1.613 case = **1.199 pass**
  (1.198 + hudui01) / 10 fail / 404 crash, dan
  klaim **+1** e401 (HUD tuntas 656/656) dari
  pass `_ar`/`_as`/`_at`/`_au` tanpa veto tersisa.
- Risiko regresi rendah: penghapusan hanya case
  crash e401 mode ≤22; perubahan source hanya
  perilaku NaN max.x VectorInBox; tuple baru
  hanya menambah 1 cek hudui01. Rerun grup penuh
  tetap wajib (klaim hanya dari A/B pass).

## Permintaan integrator

1. Regen `cases.inc` (1.613 case hud_wave15).
2. Rerun grup HUD di perangkat; klaim e401 +1
   hanya bila `_ar`/`_as`/`_at`/`_au` pass.
3. Bila hudui01 masih fail: firstFail membedakan
   tuple max.x NaN (fix source belum mendarat)
   vs max.y NaN (guard isnan salah).
