# Batch57 HUD — mode-19 `_an`, pensiun veto 53, 4 fix source

Basis: HEAD `6863ee5`, verified 15.546/18.265.
Batch56: `hud_wave15` 2.166 case = 1.060 pass /
79 fail / 1.026 crash / 1 timeout, 656 simbol,
34 belum pernah pass. Tidak ada klaim verified di
sini; verified hanya dari rerun A/B di perangkat
oleh integrator sesudah regen `cases.inc`. Tanpa
commit/push/perangkat/file bersama/samptest/lib/
aset/TARGET.md; syntax-check NDK saja (bawah).
File kotor slice lain di tree (coremath, vehicle,
Camera/Cam/Fire/World) tidak disentuh. Disasm dari
lib lokal samptest (hash beda dari target terkunci,
alamat simbol sama persis ledger; hanya struktur
panggilan yang dipakai, bukan offset baru).

## Triase batch56 (TERAMATI dari jsonl)

- Mode-18 `_am` (55 case): **21 pass / 23 fail /
  11 crash**. 21 pass pertama: Menu_RetryMission,
  Menu_RetryMissionWrapped, CMenuManager C1/C2,
  FillGridWithCarColours, 16 CMenuSystem
  (Find/GetCarColourFromGrid, GetMenuPosition,
  HighlightOneItem, Input, IsCarColourInGrid,
  SetActiveMenuItem, SetColumnHeader/Orientation/
  Width, SetDPadInput, SetHeaderOrientation,
  ActivateOneItem, InsertMenu, InsertOneMenuItem
  (+WithNumber)).
- Pensiun veto: **53 varian non-pass** dihapus
  (Retry 18 + Wrapped 18 + FillGrid 17), klaim
  pass dipertahankan (`_am` ketiganya + FillGrid
  `_al`). Hanya 3 simbol ini yang ledger-nya
  masih `reversed` di antara simbol yang sudah
  pernah pass; 190 simbol verified lain masih
  punya 437 varian non-pass (crash frontier
  terbesar, tapi tidak memveto verified dan
  dipertahankan sebagai cakupan regresi, pola
  batch56). Plafon apply veto batch57 dari
  pensiun ini: **+3**.
- 34 belum pernah pass semuanya dapat varian
  mode-19 `_an` (indeks e19, e25, e80, e130,
  e138, e298, e311, e337, e380, e389, e398,
  e400, e401, e431, e453, e456, e475, e497-e499,
  e502, e503, e512, e525, e527, e539, e553,
  e596, e597, e626, e644, e645, e649, e650).
  Case 2.166 -> **2.147** (-53 +34).

## Akar fail `_am` (label jujur)

- TERAMATI (TextGet/HudColourGet kosong):
  DrawControllerSetupScreen orig
  TextGet(FEC_FIR)... rev TextGet() x20;
  SaveStatsToFile orig TextGet(ITBEG) rev kosong;
  SmallMessageScreen orig HudColourGet(5) rev
  HudColourGet(0); DrawWindowedText orig
  TextGet(test) rev kosong. Deklarasi rev di
  MenuManager.cpp kehilangan `this` member
  (CText/CHudColours), key/index mendarat di x0
  bukan x1 — kelas bug sama FxSetQuality
  batch56. Fix: `TextGet(TheTextRaw, key)`,
  TextLoad/TextLoadMissionText/
  GetNameOfLoadedMissionText sama,
  `HudColoursGetRGBA(HudColourRaw, idx)`, dan
  C_PcSave PopulateSlotInfo/DeleteSlot/SaveSlot
  `this=PcSaveHelperRaw` (cf. SaveScreen.cpp
  yang sudah benar). 77 titik panggilan.
  DrawWindowedText DrawRect bottom orig 75785
  rev 57785 INFERENSI ikut pulih (GetTextRect
  atas teks kosong vs "test"); `_an` membedakan.
- TERAMATI+disasm (MessageScreen): orig
  SetRecipNearClip/SpriteInit/FontInit/
  DefinedState2d/DrawRect, rev DrawRect di depan
  juga. Disasm 0x516408: rect pertama hanya di
  jalur !inFrame sesudah RsCameraBeginUpdate
  (tbz black -> blok init); rev tanpa syarat.
  Fix: rect pertama masuk blok !inFrame.
- TERAMATI+disasm (Menu_MapUpdate/MapInitPause):
  orig PointerGetWheel x3 + HidIsPressed(96),
  rev wheel x2. Disasm 0x36914c: zoom-out if
  terpisah sesudah badan zoom-in, rev else-if.
  Fix MobileMenuMapFree.cpp: else-if -> if.
- TERAMATI+disasm (StreamRadarSections): orig
  GetTexture(radar00) rev radar00.target. Format
  lib hanya "radar%02d" (strings; snprintf
  0x528404). Fix Radar.cpp LoadSectionTexture +
  Initialise (format sama, dibuang di sana).
- TERAMATI (fake mode-18 ABI salah, bukan
  source): FontSetColor R beda di semua draw
  fail (248/216/184/144/120 orig vs
  208/200/176/136/104 rev, G/B/A sama) = fake
  membaca byte alamat pointer CRGBA (invisible
  reference x0) sebagai warna; GetRGBA sret x8
  tidak ditulis fake (caller baca slot sret tak
  terinisialisasi); DrawControllerBound
  ControllerText(597470248) vs (358952124) =
  alamat this dilog sebagai action (member,
  action di w1); PointerGetWheel fake int w0
  vs float s0; DrawTextDirect alpha 182 = byte
  alamat colour. installMode19 patch ulang slot
  GOT yang sama dengan fake ABI benar (deref
  CRGBA*, sret struct ber-dtor, this+action+order,
  float wheel, return CVector2D). Mode 18 beku,
  `_am` tidak berubah perilakunya dari sisi fake
  (source fix di atas tetap berlaku untuk `_am`).
- Library (bukan source HUD): Menu_RateGame
  (OpenLink obj vs NewStringUTF+OpenLink),
  OS_ApplicationPreinit + CHIDJoystick::
  InternalIsPressed (GetDeviceInfo(1) orig saja)
  — sama batch53-56, triase slice library.
- BELUM TERBUKTI: CHud::DrawRadar, CRadar::
  DrawMap/DrawRadarMap, MobileMenu::InitForPause,
  CMenuManager::CheckMissionPackValidMenu,
  FlowScreen::Render — jni-log identik sampai
  truncasi 200 char. Mode-19 melaporkan jendela
  first-diff (diff@N + len + 160 char dari
  diff-40) agar rerun berikutnya menunjukkan
  divergensinya. MenuSelection::Render orig
  DrawTextDirect teks kosong tanpa TextGet,
  rev TextGet(test): disasm GetTitle 0x3611E0
  orig memang tail-call CText::Get(TheText, tag);
  kenapa tidak ter-log/kosong di orig BELUM
  TERBUKTI (tag self kini di-seed eksplisit
  aux+0x610 "FEH_BRI" mode-19 untuk membedakan).

## Akar crash `_am` 11 + mode-19

- TERAMATI pola seed: Delete/Load/Save/
  SettingSelection HandleInput + RadioSelection/
  SettingSelection Render membaca slotNum/
  forSetting di self+0x10 yang belum ter-seed
  (lane pola) -> indeks ms_Slots/
  MobileSettings_settings OOB. Self-seed mode-19:
  tag +0x08 = aux+0x610, +0x10 = 0, autosave
  +0x14 = 0, shouldConfirm +0x15 = 1, slider
  +0x18/+0x1C, sliding +0x20 = 0.
- BriefScreen Update/Render: numBriefs +0x64
  tertimpa pointer seed items FlowScreen mode-3
  (win 0x70 >= 0x68) dan PreviousBriefs orig
  basi (InsertNumber(1,16842853,...)) vs rev nol
  (langsung CharSelect Render). Seed mode-19:
  fBriefDisplay=50, numBriefs=2, 2 brief terisi
  (pMessage/numbers/pShortMessage) kedua sisi.
- Sink GOT baru installMode19: EnterSocialCLub
  (OnSocialClub), KeyboardControlsScreen
  IsConflictedControl/GetMappingFromTag
  (KeyboardMappingSelection::Render, argumen
  screen lane SelectScreen generik),
  C_PcSave::SaveSlot (Save/ConfirmSave),
  CFileLoader::LoadLine (LoadFromFile jalur
  sandbox), CharSelectScreen C1/C2 +
  SelectScreen::AddItem + MobileMenu::
  ProcessPending (konstruksi YesNo/Ok/CloudWait
  di HandleInput/Save; fake ctor membiarkan heap
  screen apa adanya kedua sisi, AddItem/
  ProcessPending log saja — kontrak ciptaan
  seperti mode-16/17/18, bukan bukti ctor nyata).
- seedVariant19: PreviousBriefs 2 entri,
  ms_Slots nol (slot kosong -> HandleInput lanjut
  ke push YesNo), string tag aux+0x610.
  Seeding/argumen mode<19 tidak berubah.

BELUM TERBUKTI: HandleInput sesudah push YesNo
dapat jatuh ke heap operator new / dtor screen;
DrawFrontEnd/DrawWindow/DrawController* dapat
jatuh ke lane tekstur FrontEndMenuManager di
luar jendela seed; FlowScreen items lane generik.

## Perubahan

- `source/game/HUD/MenuManager.cpp`: this
  TheText/HudColour/PcSaveHelper (8 deklarasi,
  77 panggilan) + MessageScreen rect pertama
  hanya !inFrame.
- `source/game/HUD/MobileMenuMapFree.cpp`:
  zoom-out if terpisah.
- `source/game/HUD/Radar.cpp`: "radar%02d" x2.
- `device-test/native/tests/test_wave15_hud.cpp`:
  header batch57, installMode19+seedVariant19+
  self-seed mode-19+dispatch mode 19, jendela
  first-diff jni-log mode>=19, 53 case veto
  dipensiunkan, 34 case `_an` baru.
- `device-test/proposals/batch57/hud.md` — file ini.

## Verifikasi lokal

- Script jsonl x DT_TEST: 2.147 case unik tanpa
  duplikat; 34 `_an` indeks/simbol = pool
  belum-pass persis, mode 19 semua, indeks cocok
  kEntries; 53 pensiun tidak ada lagi; Retry x2 +
  FillGrid masing-masing masih punya klaim pass.
- Syntax-check NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17
  -fPIC -Wall -Wextra -Idevice-test/native
  -fsyntax-only test_wave15_hud.cpp`: exit 0
  (3 warning unused-const lama).
- Syntax-check NDK sama untuk MenuManager.cpp,
  MobileMenuMapFree.cpp, Radar.cpp (`-Isource`):
  OK ketiganya.

## Permintaan integrator

1. Regen `cases.inc` (2.147 case hud_wave15).
2. Rerun grup HUD di perangkat; klaim hanya dari
   A/B pass + apply veto (plafon pensiun +3,
   `_an` 34).
3. Triase library: Menu_RateGame /
   OS_ApplicationPreinit / InternalIsPressed
   jni-log tetap fail sampai slice library fix.
