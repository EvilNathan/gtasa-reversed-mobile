# Batch61 HUD — mode-23 `_ar`, pensiun veto e626

Basis: HEAD `cef0446`, verified 15.773/18.265.
Batch60: `hud_wave15` 1.670 case = 1.182 pass /
16 fail / 472 crash, 656 simbol. `_aq`: e626
MobileMenu::InitForPause **pass**, e596
FlowScreen::Render fail sama persis `_ao`/`_ap`
(diff@1508, PrintString y orig 991.125 rev
1060.0), e401 SelectScreen::OnSocialClub crash.
Sisa reversed HUD tinggal 3 simbol itu (DrawAmmo/
DrawWeaponIcon belum pernah pass di grup ini tapi
sudah verified dari case lama). Tidak ada klaim
verified di sini; verified hanya dari rerun A/B
di perangkat oleh integrator sesudah regen
`cases.inc`. Tanpa commit/push/perangkat/file
bersama/samptest; disasm baca saja dari lib lokal
samptest (capstone; hash beda dari target
terkunci, alamat simbol sama persis ledger; hanya
struktur yang dipakai). File kotor slice lain di
tree tidak disentuh.

## Triase batch60 (TERAMATI dari jsonl)

- e626 pass `_al`..`_aq` (6x), ter-veto **17 varian
  crash lama** (`78_2`, `78_2_v`, `78_1_v_w`,
  `e626_x`..`e626_ak`): pensiun semua 17, klaim
  pass dipertahankan. Plafon apply veto **+1**,
  syarat klaim pass tetap pass di rerun.
- e401+e596 dapat varian mode-23 `_ar`. Case
  1.670 -> **1.655** (-17 +2). Varian lama kedua
  simbol tidak disentuh (pensiun sesudah `_ar`
  pass, pola batch sebelumnya); plafon frontier
  **+2**, total slice **+3** = sisa reversed HUD.
- Fail lain batch60 (16) semua simbol verified
  lama / hudui curated: bukan veto klaim baru,
  tidak disentuh slice ini. Crash 472 hampir
  semua varian lama simbol verified.

## Akar + fix

- TERAMATI+disasm (koreksi batch60, e596):
  Render 0x359218 s9=438.0, fcmp fY,s9, `b.ge`
  mempertahankan s9=438; call site 0x3592c0
  `mov v1,v9` menaruh fY ter-clamp di **pos.y**
  (s1), bukan size.x (s2 dimuat 640 di 0x3592a0,
  s3=27 size.y; AAPCS DrawTextDirect pos s0/s1,
  size s2/s3). Jadi fake TextGet22 asm s1=438
  tertimpa `mov` itu dan tidak pernah berpengaruh
  — itu sebab `_aq` fail identik `_ao`/`_ap`.
- BELUM TERBUKTI (e596): pos.y teramati orig
  440.5 (991.125/2.25) dan rev 471.1 (1060/2.25,
  fY tak ter-clamp dari fake GetHeight 20 di
  h=1080) dua-duanya tidak cocok clamp 438
  (985.5). Kandidat: konstanta clamp target
  terkunci beda dari lib lokal, adj pos.y di
  DrawTextDirect (width>sizeX; width fake 56 <
  1440, jadi tak terbukti), atau clamp rev tak
  efektif di build perangkat. Mode-23 menghindari
  wilayahnya: fake GetHeight23=120 kedua DSO
  (log sama `FontGetHeight(%d);`) => fY =
  (1080-120)*480/1080 = 426.7 < 438, cabang
  recompute (SetScale+GetHeight ulang) jalan
  identik kedua sisi per disasm, PrintString y
  diharapkan 960.0 kedua sisi. `c.check` patch
  GOT + marker sandbox `mode23_gh<bit>`.
- INFERENSI (e401 crash): disasm 0x3634fc hanya
  AddMenuStat(0x16,1) + SetAndroidPaused(1) +
  store SigningOutfromApp via GOT 0x851900
  (GLOB_DAT, readelf lib lokal) +
  IsSCCloudAvailable + tail EnterSocialCLub;
  semua sink sudah fake mode<=21 dan orig dlopen
  RTLD_NOW sukses, jadi GOT ter-resolve. Yang
  belum pernah terbukti: patch mana yang benar
  terpasang (return patchGot diabaikan semua mode
  lama; marker mode22_got* tidak dilaporkan).
  Mode-23: re-patch 4 sink + data-GOT kedua DSO
  dengan return dicek (`c.check` bits==0x3FF)
  dan marker sandbox `mode23_sinks<hex>` — crash
  tetap meninggalkan bukti patch mana yang gagal.
  Sekalian `patchGot` diperbaiki mprotect tepat
  1 halaman + readback (sama perbaikan
  patchDataGot batch60; ps+8 bisa menyentuh
  halaman tak terpetakan dan gagal diam-diam) —
  ini kandidat akar bila ada fake yang selama ini
  tak terpasang.

## Perubahan

- `device-test/native/tests/test_wave15_hud.cpp`:
  header batch61, patchGot exact-page + readback,
  installMode23 + dispatch mode 23 (GetHeight23
  FlowScreen; re-patch sink OnSocialClub + marker),
  17 case veto e626 dipensiunkan, 2 case `_ar` baru.
- `source/game/HUD/FlowScreen.cpp`: komentar
  TitleSafeFontTop saja (koreksi pos.y, status
  BELUM TERBUKTI); tanpa ubah perilaku, clamp 438
  dipertahankan per disasm lib lokal.
- `device-test/proposals/batch61/hud.md` — file ini.

## Verifikasi lokal

- Script jsonl x DT_TEST: 1.655 case hud_wave15
  unik, yang hilang persis 17 veto e626, yang baru
  persis 2 `_ar`, klaim pass e626 `_al`..`_aq` utuh.
- Syntax-check host `g++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Idevice-test/native -fsyntax-only
  test_wave15_hud.cpp`: exit 0, tanpa warning.
- Syntax-check sama FlowScreen.cpp (`-Isource`):
  exit 0, tanpa warning. (NDK tidak tersedia di VM
  ini; compile arm64 oleh integrator.)

## Ekspektasi + risiko veto/regresi

- Plafon klaim: **+1** veto e626 (syarat `_al`..
  `_aq` tetap pass) + **+2** frontier bila `_ar`
  e401/e596 pass; sesudah itu varian lama kedua
  simbol frontier masih ter-veto sampai
  dipensiunkan batch berikut.
- `_ar` e596: pass diharapkan (kedua sisi cabang
  recompute yang sama). Fail y beda = GetHeight23
  tak terpasang satu sisi (cek marker mode23_gh)
  atau adj DrawTextDirect nyata; crash = patch
  GOT bermasalah.
- `_ar` e401: pass bila akar crash fake yang tak
  terpasang (patchGot ps+8). Bila tetap crash:
  marker `mode23_sinks3ff` = semua patch terpasang,
  akar di badan fake/harness/return; bit hilang =
  patch itu yang gagal, jalur berikutnya definisi
  simbol fixture / patch PLT langsung.
- patchGot exact-page berlaku semua mode: fake
  yang dulu gagal terpasang kini terpasang, hasil
  case lama bisa berubah ke arah yang dimaksud
  fixture; risiko regresi rendah tapi rerun grup
  penuh wajib, bukan hanya `_ar`.

## Permintaan integrator

1. Regen `cases.inc` (1.655 case hud_wave15).
2. Rerun grup HUD di perangkat; klaim hanya dari
   A/B pass + apply veto (plafon +1, frontier +2).
3. Bila e401 `_ar` crash: laporkan marker
   `mode23_sinks*` (dan `mode22_got*` lama) di
   sandbox hud45_o.
4. Bila e596 `_ar` fail: laporkan marker
   `mode23_gh*` + firstFail y kedua sisi.
