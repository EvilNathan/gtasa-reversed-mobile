# Batch58 HUD — mode-20 `_ao`, pensiun veto 336, 3 fix source

Basis: HEAD `6a89b52`, verified 15.566/18.265.
Batch57: `hud_wave15` 2.147 case = 1.156 pass /
79 fail / 911 crash / 1 timeout, 649 simbol,
12 belum pernah pass (ledger reversed) + 2 verified
DrawAmmo/DrawWeaponIcon tanpa pass di grup ini.
Tidak ada klaim verified di sini; verified hanya
dari rerun A/B di perangkat oleh integrator sesudah
regen `cases.inc`. Tanpa commit/push/perangkat/file
bersama/samptest/lib/aset/TARGET; syntax-check NDK
saja (bawah). File kotor slice lain di tree tidak
disentuh. Disasm dari lib lokal samptest (hash beda
dari target terkunci, alamat simbol sama persis
ledger; hanya struktur panggilan yang dipakai).

## Triase batch57 (TERAMATI dari jsonl)

- Mode-19 `_an` (34 case): **18 pass / 15 fail /
  1 crash** (OnSocialClub).
- Pensiun veto: **336 varian non-pass** dari 21
  simbol ledger `reversed` yang sudah pernah pass
  dihapus, semua klaim pass dipertahankan
  (terverifikasi script). Termasuk `_an` fail
  e497/e498/e499/e503: digantikan `_ao` karena
  fail-nya artefak fake/inline (bawah), bukan
  bukti source salah. Plafon apply veto batch58
  dari pensiun ini: **+21**, syarat klaim pass
  tetap pass dan `_ao` e497-e503 pass (kalau
  `_ao` fail, 4 simbol itu tetap ter-veto).
- 12 belum pernah pass + e497/e498/e499/e503 dapat
  varian mode-20 `_ao` (e19, e25, e80, e298, e401,
  e431, e453, e497-e499, e503, e553, e596, e597,
  e626, e649). Case 2.147 -> **1.827** (-336 +16).

## Akar fail `_an` + fix

- TERAMATI+disasm (Menu_MapUpdate/MapInitPause/
  InitForPause, radar sequence): orig
  GetTexture(radar25/37/49...), rev radar52...,
  log orig lebih panjang (4.619 vs 2.640). Loop
  akhir MapUpdate disasm 0x3698cc: syarat atas
  `y0 > (float)map_limit_top - amount` (s3 =
  [sp,0x2c] = w25 = 225/0), rev memakai literal
  224. Fix MobileMenuMapFree.cpp. Tiga syarat lain
  cocok disasm (320-amount-offset, right, bottom).
- TERAMATI+disasm (CTouchInterface::LoadFromFile):
  orig LoadLine(0)/SetDir()/CloseFile(0) sesudah
  OpenFile gagal, rev berhenti. Disasm 0x36c2e4:
  `cbnz file -> lanjut; tbnz isDefault -> lanjut`;
  hanya non-default yang SetDir("")+return. Rev
  selalu return. Fix TouchInterface.cpp.
- TERAMATI+disasm (KeyboardMappingSelection::
  Render): orig GetMappingFromTag(FEH_BRI) lalu
  DrawTextDirect(KEY), rev TextGet(KEY_UNK). Orig
  memanggil IsConflictedControl/GetMappingFromTag
  via PLT (0x360fec/0x361060), rev meng-inline
  keduanya (satu TU) sehingga fake GOT mode-19
  tidak pernah melihat panggilan rev dan kode asli
  rev jalan. Fix: `__attribute__((noinline))` pada
  kedua definisi; terverifikasi relokasi CALL26 di
  objek hasil compile Render.
- TERAMATI (library, bukan source HUD):
  Menu_RateGame/OS_ApplicationPreinit/
  InternalIsPressed sama batch53-57: orig
  OS_ServiceRateApp/OS_GetDeviceInfo (source/library)
  mencapai JNI (NewStringUTF+OpenLink,
  GetDeviceInfo(1)=1), rev tidak. Adapter mode-20
  fake kedua OS_* di kedua DSO dengan log persis
  impl library orig. Triase library tetap terbuka;
  fake ini hanya menyamakan kontrak panggilan HUD,
  bukan bukti impl library rev benar.
- TERAMATI+disasm (inline orig vs out-of-line rev):
  RadioSelection::Render orig DrawSprite lalu
  RwRenderStateSet(1,0)/Im2DPrimitive(4,1,4) per
  quad (DrawQuad ter-inline, disasm hanya PLT
  CRGBA ctor/DrawSprite/RwRenderStateSet/
  RwIm2DRenderPrimitive_BUGFIX), rev DrawQuad fake.
  FlowScreen::Render orig font setup +
  FontGetStringWidth sesudah TextGet(FEDS_TB)
  (DrawTextDirect ter-inline), rev DrawTextDirect
  fake. DrawFrontEnd/DrawControllerBound/
  DrawWindowedText rev FontGetStringWidth ekstra
  (orig meng-inline GetStringWidth/GetTextRect).
  Adapter mode-20: restore GOT DrawQuad (3
  overload)/DrawTextDirect/DrawText ke badan asli
  kedua sisi (sink font/Rw tetap fake),
  GetStringWidth senyap (return n*8 sama seperti
  fake lama), GetTextRect fake kedua sisi
  (rect deterministik dari argumen).
- TERAMATI (MenuSelection::Render): orig
  DrawTextDirect(1,,0,2,29) tanpa TextGet, rev
  TextGet(FEH_BRI)+alpha 255. Vtable
  MenuSelection orig TIDAK diekspor (dynsym hanya
  Action/Setting/KeyboardMapping/RadioSelection),
  jadi self orig jatuh ke generic vtable. Adapter
  mode-20: copy vtable generik + slot 3/4/5
  (GetTextPercent/GetColor/GetTitle, disasm
  0x3612f8/0x361338/0x361324) dari simbol masing-
  masing sisi.
- INFERENSI (OnSocialClub crash): AddMenuStat/
  SetAndroidPaused/IsSCCloudAvailable/
  EnterSocialCLub semua sudah fake/real aman;
  sisa `SigningOutfromApp = true` — import
  libSCAnd.so tanpa definisi di kedua DSO, slot
  data-GOT orig tak ter-resolve. Adapter mode-20:
  patchDataGot (DT_RELA) kedua sisi ke bool
  fixture. BELUM TERBUKTI sampai rerun.
- BELUM TERBUKTI: DrawControllerSetupScreen orig
  DrawRect(780000,192857,1860000,168750,172,203,
  241,255) yang tidak ada di rev sesudah FET_CFT;
  jendela first-diff mode-20 diperlebar ke 400
  char agar rerun menunjukkan konteksnya.

## Perubahan

- `source/game/HUD/MobileMenuMapFree.cpp`:
  predikat atas map_limit_top.
- `source/game/HUD/TouchInterface.cpp`:
  LoadFromFile isDefault fallthrough.
- `source/game/HUD/KeyboardControlsScreen.cpp`:
  noinline IsConflictedControl/GetMappingFromTag.
- `device-test/native/tests/test_wave15_hud.cpp`:
  header batch58, patchDataGot, installMode20 +
  dispatch mode 20, vtable copy MenuSelection
  mode>=20, jendela first-diff 400 char mode>=20,
  336 case veto dipensiunkan, 16 case `_ao` baru.
- `device-test/proposals/batch58/hud.md` — file ini.

## Verifikasi lokal

- Script jsonl x DT_TEST: 1.827 case hud_wave15,
  16 `_ao` unik mode 20, 336 pensiun tidak ada
  lagi, semua klaim pass 21 simbol tetap ada.
- Syntax-check NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17
  -fPIC -Wall -Wextra -Idevice-test/native
  -fsyntax-only test_wave15_hud.cpp`: exit 0
  (3 warning unused-const lama).
- Syntax-check sama MobileMenuMapFree.cpp,
  TouchInterface.cpp, KeyboardControlsScreen.cpp
  (`-Isource`): OK ketiganya.
- Compile objek KeyboardControlsScreen.cpp:
  Render kini relokasi CALL26 ke
  IsConflictedControl/GetMappingFromTag.

## Ekspektasi + risiko regresi

- `_ao` e19/e25/e80: pass bila sisa badan cocok
  (log library kini sama persis).
- `_ao` e298/e431/e626: urutan radar menyatu bila
  predikat map_limit_top akar tunggalnya; risiko
  syarat 320 di rev juga beda dari s8 orig
  (BELUM TERBUKTI, jendela 400 char membedakan).
- `_ao` e553/e597: pass diharapkan (fix source
  langsung dari disasm/log).
- `_ao` e453/e596/e497-e503: badan asli
  DrawQuad/DrawTextDirect kedua sisi; risiko rev
  DrawQuad/DrawTextDirect beda urutan sink atau
  crash di state font/opacity seed — fail/crash
  di sini adalah bukti baru, bukan regresi case
  lama (mode<20 tidak berubah).
- `_ao` e401: pass bila SigningOutfromApp akar
  crash; kalau tetap crash, akar di AddMenuStat
  real/global lain.
- `_ao` e649: pass bila slot vtable benar.
- Regresi source: LoadFromFile default-path kini
  memanggil LoadLine(file=0) seperti orig (quirk
  dipertahankan); map predicate mengubah section
  yang di-request di tepi atas sesuai orig;
  noinline hanya codegen.
- Case mode<20 tidak berubah perilakunya dari
  sisi fake; fix source berlaku juga untuk `_an`
  e298/e431/e553/e597/e626 yang masih ada.

## Permintaan integrator

1. Regen `cases.inc` (1.827 case hud_wave15).
2. Rerun grup HUD di perangkat; klaim hanya dari
   A/B pass + apply veto (plafon pensiun +21,
   `_ao` 16).
3. Triase library: OS_GetDeviceInfo/
   OS_ServiceRateApp rev tidak mencapai JNI
   (fake mode-20 menutupi di grup HUD saja).
