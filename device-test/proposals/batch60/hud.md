# Batch60 HUD — mode-22 `_aq`, pensiun veto 34, fix AddAllItems

Basis: HEAD `f99ea01`, verified 15.660/18.265.
Batch59: `hud_wave15` 1.701 case = 1.186 pass /
20 fail / 495 crash, 649 simbol, 3 belum pernah
pass (ledger reversed): OnSocialClub e401 crash,
FlowScreen::Render e596 fail, MobileMenu::
InitForPause e626 fail. `_ap` e298/e431 pass.
Tidak ada klaim verified di sini; verified hanya
dari rerun A/B di perangkat oleh integrator sesudah
regen `cases.inc`. Tanpa commit/push/perangkat/file
bersama/samptest; disasm baca saja dari lib lokal
samptest (hash beda dari target terkunci, alamat
simbol sama persis ledger; hanya struktur yang
dipakai). File kotor slice lain di tree tidak
disentuh.

## Triase batch59 (TERAMATI dari jsonl)

- Mode-21 `_ap` (5 case): **2 pass** (e298
  Menu_MapUpdate, e431 Menu_MapInitPause) /
  2 fail (e596, e626) / 1 crash (e401).
- Pensiun veto: **34 varian non-pass** e298+e431
  (masing-masing 17: base/`_v`/`_v_w` + `_x`..`_ak`)
  dihapus, klaim pass `_al`..`_ap` keduanya
  dipertahankan (terverifikasi script jsonl x
  DT_TEST). Plafon apply veto batch60: **+2**,
  syarat klaim pass tetap pass di rerun.
- 3 belum pernah pass dapat varian mode-22 `_aq`
  (e401, e596, e626). Case 1.701 -> **1.670**
  (-34 +3). Varian lama 3 simbol itu tidak
  disentuh (pensiun sesudah `_aq` pass, pola
  batch59); plafon frontier **+3**, total slice
  **+5** = sisa reversed HUD di grup ini.
- Fail lain batch59 (20) semua simbol verified
  lama (AssignImage, HelpText queue, AddItem,
  PlayerInfo Update, hudui curated): bukan veto
  klaim baru, tidak disentuh slice ini.

## Akar + fix

- TERAMATI+disasm (InitForPause e626): `_ap` fail
  diff@5301 lenO=5327 lenR=5301, orig berakhir
  `GetTexture(menu_mainplay);GetTexture(
  menu_mainquit);`, rev tanpa quit. Disasm
  MainMenuScreen::AddAllItems 0x358010: cabang
  pause (isPauseScreen +0x15) Resume/Settings/
  Stats/[Briefs]/Start lalu 0x358480 `b 0x358624`
  ke add Quit bersama; cabang title jatuh ke
  titik yang sama sesudah Settings. Jadi Quit
  tanpa syarat. Fix `MainMenuScreen.cpp`: AddItem
  menu_mainquit/FEP_QUI/OnExit dipindah keluar
  if/else. `_aq` e626 pass diharapkan; varian
  `_al`..`_ap` e626 juga harusnya ikut pass.
- TERAMATI+disasm (FlowScreen::Render e596):
  `_ao`/`_ap` fail sama persis diff@1508,
  PrintString y orig 991.125 vs rev 1060.0
  (koreksi header batch59 yang menulis orig
  985.5). Clamp 438 TERBUKTI: disasm 0x359218
  s9=438.0, fcmp fY,s9, `b.ge` mempertahankan
  s9=438, di bawahnya fY dihitung ulang ke s9.
  Tetapi call site DrawTextDirect orig 0x3592c0
  `mov v1,v9` menaruh fY ter-clamp di size.x
  (s2, menimpa load 640 di 0x3592a0) dan pos.y
  (s1) tidak pernah di-set sesudah panggilan
  CRGBA ctor + TextGet: pos.y orig = sisa s1
  caller-saved (440.5 teramati), quirk register
  orig. Rev y 1060 = fY tak ter-clamp 471.1 x
  2.25: clamp batch59 belum efektif di build
  perangkat itu (BELUM TERBUKTI sebabnya; objek
  rev hasil compile lokal memuat `fmin s1,fY,438`).
  Adapter mode-22: fake TextGet22 (khusus
  FlowScreen, kedua DSO) mengembalikan buffer
  sama lalu asm `fmov s1, 438.0f` sebelum ret
  (terverifikasi di objek hasil compile: fmov
  tepat sebelum ret), emulasi pos.y yang dimaksud
  orig. Rev meng-set s1 sendiri sesudah TextGet,
  tidak terpengaruh. Risiko: bila clamp rev tetap
  tak efektif di build rerun, `_aq` fail dengan
  orig y 985.5 vs rev 1060 — itu bukti build rev
  basi/tak memuat clamp, bukan regresi. size.x
  orig 438 vs rev 640 tidak berpengaruh selama
  width fake 56 < sizeX kedua sisi (wrapx 1920
  sama di log `_ap`).
- INFERENSI (OnSocialClub e401 crash): disasm
  0x3634fc hanya AddMenuStat(0x16,1) +
  SetAndroidPaused(1) + store SigningOutfromApp
  via GOT 0x851900 + IsSCCloudAvailable +
  tail EnterSocialCLub; semua sink sudah fake
  mode<=21, sisa store GOT. Relokasi
  SigningOutfromApp = GLOB_DAT di DT_RELA
  (readelf lib lokal), jadi scan patchDataGot
  harus menemukannya; yang belum terbukti:
  mprotect halaman RELRO berhasil (return
  diabaikan mode20/21, panjang ps+8 bisa
  menyentuh halaman tak terpetakan). Mode-22:
  patchDataGot mprotect tepat 1 halaman +
  readback (return false bila tak terpasang),
  installMode22 `c.check` kedua sisi + marker
  sandbox `mode22_got<orig><rev>` di sandboxDir[0]
  (crash menghilangkan hasil check; marker
  membedakan patch gagal vs crash di tempat
  lain). BELUM TERBUKTI sampai rerun: bila marker
  `mode22_got11` dan tetap crash, akar bukan
  store GOT; bila `got00/01/10`, mprotect RELRO
  ditolak perangkat dan perlu jalur lain
  (mis. definisi simbol fixture di DSO tes).

## Perubahan

- `source/game/HUD/MainMenuScreen.cpp`:
  AddAllItems Quit tanpa syarat + komentar quirk.
- `source/game/HUD/FlowScreen.cpp`: komentar
  TitleSafeFontTop saja (clamp terbukti disasm,
  quirk s1 orig, koreksi y 991.125); tanpa ubah
  perilaku.
- `device-test/native/tests/test_wave15_hud.cpp`:
  header batch60, patchDataGot exact-page +
  readback, installMode22 + dispatch mode 22
  (check GOT + marker + fake TextGet22 asm s1),
  34 case veto dipensiunkan, 3 case `_aq` baru.
- `device-test/proposals/batch60/hud.md` — file ini.

## Verifikasi lokal

- Script jsonl x DT_TEST: 1.670 case hud_wave15
  unik, yang hilang persis 34 veto, yang baru
  persis 3 `_aq`, klaim pass e298/e431 utuh.
- Syntax-check NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17
  -fPIC -Wall -Wextra -Idevice-test/native
  -fsyntax-only test_wave15_hud.cpp`: exit 0
  (3 warning unused-const lama).
- Syntax-check sama MainMenuScreen.cpp +
  FlowScreen.cpp (`-Isource`): exit 0 keduanya.
- Compile objek test: fakeTextGet22 berakhir
  `fmov s1, 0x43db0000` (438.0f) sebelum ret.

## Ekspektasi + risiko veto/regresi

- Plafon klaim: **+2** veto e298/e431 (syarat
  `_al`..`_ap` tetap pass) + **+3** frontier bila
  `_aq` e401/e596/e626 pass; sesudah itu varian
  lama 3 simbol frontier masih ter-veto sampai
  dipensiunkan batch berikut, jadi +3 hanya
  ter-apply bila integrator menghitung pass `_aq`
  tanpa veto lama atau memensiunkannya sekalian.
- `_aq` e626: pass diharapkan (fix langsung
  disasm/log). Regresi source: menu pause kini
  punya item Quit seperti orig; title tidak
  berubah.
- `_aq` e596: pass bila clamp rev efektif di
  build rerun dan s1 asm mencapai call site orig
  (TextGet fake terpasang sebelum Render jalan;
  mode22 hanya untuk case mode 22, case lama
  tidak berubah). Fail 985.5 vs 1060 = clamp rev
  belum di build; crash = asm/fake bermasalah.
- `_aq` e401: pass bila mprotect exact-page
  akar crash; marker sandbox wajib dicek bila
  tetap crash sebelum menyimpulkan.
- patchDataGot exact-page berlaku juga mode20/21
  (hanya SigningOutfromApp): `_ao`/`_ap` e401
  bisa ikut berubah hasil, itu bukti tambahan,
  bukan regresi case lain.

## Permintaan integrator

1. Regen `cases.inc` (1.670 case hud_wave15).
2. Rerun grup HUD di perangkat; klaim hanya dari
   A/B pass + apply veto (plafon +2, frontier +3).
3. Bila e401 `_aq` crash: laporkan marker
   `mode22_got*` di sandbox hud45_o.
4. Bila e596 `_aq` fail 985.5 vs 1060: cek build
   rev memuat clamp FlowScreen batch59.
