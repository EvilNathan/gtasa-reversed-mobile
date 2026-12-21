# Batch62 HUD — fix briefsEnd e596, marker sink e401

Basis: HEAD `67acde9`, verified 15.821/18.265.
Batch61: `hud_wave15` 1.655 case = 1.184 pass /
17 fail / 454 crash, 656 simbol. `_ar`: e596
FlowScreen::Render fail **beda** (failures 8→4,
jni-log cocok, sisa diff memori @68), e401
SelectScreen::OnSocialClub crash signal 11 tetap,
e626 InitForPause `_al`..`_aq` pass (veto sudah
pensiun batch61, tidak ada veto baru). Sisa
reversed HUD 2 simbol (e401+e596; DrawWeaponIcon
belum pernah pass di grup ini tapi sudah verified
dari case lama, 8 crash-nya bukan veto klaim
baru). Tidak ada klaim verified di sini; verified
hanya dari rerun A/B di perangkat oleh integrator
sesudah regen `cases.inc`. Tanpa commit/push/
perangkat/file bersama/samptest; disasm baca saja
dari lib lokal samptest (decode manual encoding
arm64; hash beda dari target terkunci, alamat
simbol sama persis ledger; hanya struktur yang
dipakai). File kotor slice lain di tree
(VisibilityPlugins.cpp) tidak disentuh.

## Triase batch61 (TERAMATI dari jsonl)

- e596 `_ar`: failures 8 (`_ao`..`_aq`, log+memori)
  → 4, firstFail bukan lagi jni-log melainkan
  `(first diff @68: orig=aa rev=54)`. Artinya
  mode-23 bekerja: fake GetHeight 120 membuat
  kedua sisi cabang recompute, PrintString y cocok,
  wilayah clamp 438 terhindari. Sisa satu diff
  memori per iter di offset 68 = 0x44 = `briefsEnd`
  (layout FlowScreen.h; statsStart @0x40 cocok,
  diff mulai tepat sesudahnya).
- e401 `_ar`: crash signal 11 sama seperti semua
  varian lama (24 crash total simbol ini). Marker
  `mode23_sinks*`/`mode22_got*` tidak dilaporkan
  integrator, jadi patch mana yang terpasang tetap
  BELUM TERBUKTI.
- Fail lain batch61 (16 selain e596 `_ar`) semua
  simbol verified lama / hudui curated: bukan veto
  klaim baru, tidak disentuh. Crash 454 hampir
  semua varian lama simbol verified.
- Tidak ada pensiun veto batch ini: tidak ada
  simbol yang baru pass mode terbaru di batch61
  (e626 sudah pensiun batch61). Varian lama
  e401/e596 tetap veto sampai `_as` pass.

## Akar + fix

- TERAMATI+disasm (e596, akar terbukti): Render
  lib lokal 0x359388 `stp s1,s0,[x19,#64]` menulis
  statsStart (@0x40) dan briefsEnd (@0x44) dari
  **dua register berbeda**; sebelumnya keduanya
  `fdiv` oleh s1 lalu `fadd` +s9 (0x359364..
  0x359370). Byte teramati: rev 0x54 = -106.6667f
  = 320−240·(1920/1080) float32 persis, orig 0xaa
  = 746.6666f = 320+240·(1920/1080) float32 persis
  (byte0 kedua nilai cocok hitungan float32,
  termasuk urutan operasi 320±240·(w/h)). Jadi
  statsStart tepi kiri, briefsEnd tepi kanan;
  source lama `statsStart = briefsEnd = -240*w/h
  + 320` salah. Fix `source/game/HUD/FlowScreen.cpp`:
  `statsStart = 320.0f - 240.0f * (w / h);
  briefsEnd = 320.0f + 240.0f * (w / h);` +
  koreksi komentar quirk. Quad map x1 ikut berubah
  ke nilai orig (log fake DrawQuad hanya mencatat
  (1,1), jadi tidak mengubah log).
- BELUM TERBUKTI (e401): badan orig 0x3634fc
  (decode manual) hanya AddMenuStat(22,1) +
  SetAndroidPaused(1) + store SigningOutfromApp
  via GOT 0x851900 (GLOB_DAT) + IsSCCloudAvailable
  + tail EnterSocialCLub; semua sink sudah fake
  mode≤23 dan re-patch mode-23 dicek return-nya,
  tapi marker tidak dilaporkan sehingga belum
  terbukti patch terpasang, sisi mana yang crash,
  dan sink terakhir tercapai. Mode-24 (`_as`):
  re-patch 4 sink ke fake marker (baris log sama
  persis) yang menulis file sandbox
  `mode24_sink<idx>_<count>` tiap panggilan, plus
  `seedVariant24` menulis `mode24_pre<o|r><iter>`
  sebelum tiap sisi/iter dan marker
  `mode24_sinks<hex>` bits patch. Crash tetap
  meninggalkan bukti: pre-marker terakhir = sisi/
  iter crash, sink-marker terakhir = titik crash;
  tanpa sink-marker sama sekali = patch pertama
  tak terpasang atau crash sebelum badan fungsi.

## Perubahan

- `device-test/native/tests/test_wave15_hud.cpp`:
  header batch62, installMode24 + 4 fake marker +
  seedVariant24 + dispatch mode 24, 2 case `_as`
  baru (e401+e596 mode 24; e596 = mode-23 +
  fix briefsEnd). Case 1.655 → **1.657** (+2,
  tanpa pensiun).
- `source/game/HUD/FlowScreen.cpp`: fix
  statsStart/briefsEnd + komentar.
- `device-test/proposals/batch62/hud.md` — file ini.

## Verifikasi lokal

- Script jsonl × DT_TEST: 1.657 case hud_wave15
  unik, yang baru persis 2 `_as`, yang hilang
  tidak ada.
- Hitungan float32: 320−240·(1920/1080) byte0 0x54
  (rev teramati, statsStart orig cocok),
  320+240·(1920/1080) byte0 0xaa (orig teramati).
- Syntax-check host `g++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Idevice-test/native -fsyntax-only
  test_wave15_hud.cpp`: exit 0, tanpa warning.
- Syntax-check sama FlowScreen.cpp (`-Isource`):
  exit 0, tanpa warning. (NDK tidak tersedia di VM
  ini; compile arm64 oleh integrator.)

## Ekspektasi + risiko veto/regresi

- Plafon klaim: **+2** frontier bila `_as`
  e401/e596 pass; sesudah itu varian lama kedua
  simbol masih ter-veto sampai dipensiunkan batch
  berikut (pola batch sebelumnya).
- `_as` e596: pass diharapkan (log sudah cocok
  `_ar`, satu-satunya diff briefsEnd terfix akar
  terbukti). Fail @68 lagi = nilai w/h perangkat
  beda dari 1920/1080 atau urutan operasi orig
  beda; laporkan byte orig/rev.
- `_as` e401: pass hanya bila crash ternyata
  terkait fake lama; ekspektasi utama diagnostik.
  Bila crash: marker menentukan jalur berikut —
  sink0 tak ada = patch GOT/AddMenuStat; sink3
  ada = crash di return/harness sesudah badan;
  pre `r` tanpa sink = rev yang crash sebelum
  sink pertama (patch rev `rev_` tak terpasang).
- Fix briefsEnd mengubah perilaku source di jalur
  map-mode Render saja; risiko regresi rendah,
  rerun grup penuh tetap wajib.

## Permintaan integrator

1. Regen `cases.inc` (1.657 case hud_wave15).
2. Rerun grup HUD di perangkat; klaim hanya dari
   A/B pass (plafon frontier +2).
3. Bila e401 `_as` crash: laporkan daftar file
   `mode24_*` (dan `mode23_sinks*` lama) di
   sandbox hud45_o.
4. Bila e596 `_as` fail: laporkan firstFail
   lengkap.
