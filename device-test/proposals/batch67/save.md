# Batch67 — SAVE (save_wave15): pensiun diagad e62

Basis: HEAD `a91f7cb`, rerun batch66
`gtasa-results/2026-12-22-batch66/save_wave15.jsonl`:
**356 pass / 2 fail / 0 crash, 358 case** (TERAMATI).
File diubah hanya
`device-test/native/tests/test_wave15_save.cpp` dan
file ini; tanpa commit/perangkat/file bersama/source.
Syntax-check host `g++ -std=c++17 -fsyntax-only
-Wall -Wextra -I device-test/native` bersih;
arm64/perangkat BELUM TERBUKTI (integrator).

## Akar 2 fail + fix

- Kedua fail BUKAN simbol: `save_w15_diagad_e62_o/r`
  probe tanpa klaim batch66 yang sengaja
  `c.check(false, label)` untuk melokalisasi sisi
  crash e62 (TERAMATI source + jsonl). Tujuan probe
  tercapai penuh di rerun batch66:
  - `save_w15_ad_e62`
    (`CCarCtrl::CreateCarForScript`) **pass**,
    20 check, 0 failure — fix batch66 (mi+0x50=0,
    pool txd fixture, mask aux CWorld::Add) terbukti.
  - `save_w15_x_e61` (`CAutomobile::Save`) **pass**,
    24 check — mask pad work batch66 terbukti,
    veto batch65 gugur.
  - diagad o/r dua sisi survive identik:
    `retCls=2137192 vehFlag0=0 miType=0` (o dan r
    sama persis).
- Fix: pensiunkan 2 case diagad + helper
  `runCaseDiagAD` (tak ada pemakai lain; cabang label
  probe CreateCarForScript di runEntry dibiarkan
  sebagai infrastruktur diag generik). Grup
  358 → **356 case**, tanpa nama duplikat
  (terverifikasi skrip).
- 305 simbol unik pass di jsonl batch66 = slice
  tuntas 305/305 (TERAMATI hitung jsonl); tak ada
  simbol tersisa di slice ini. 14 case pass dengan
  nearMisses (1–5) dibiarkan apa adanya — bukan
  fail, tak disentuh.

## Plafon jujur rerun

- Ekspektasi rerun: **356/356 pass, 0 fail/crash**
  (INFERENSI: satu-satunya perubahan menghapus 2
  case sengaja-fail; 356 case lain identik dengan
  yang hijau batch66).
- Verified: **+0 baru** dari slice ini. e62 sudah
  terhitung di verified batch66 (16.079); e61
  mempertahankan verified-nya. Worker tak menaikkan
  verified sendiri.

## Integrator

1. Regen `cases.inc` (file bersama, di luar izin
   worker) — nama hilang `save_w15_diagad_e62_o/r`.
2. Rerun grup `save_wave15` saja (356 case).
3. Bila 356/356: slice SAVE tuntas, tak perlu
   worker save batch berikut kecuali regresi.
