# Batch67 HUD — pensiun 17 veto _av pass, 5 fail _av terurai, mode-28 (_aw) 6 crash

Basis: HEAD `a91f7cb`, verified 16.079/18.265.
Batch66: `hud_wave15` 1.259 case = 1.204 pass /
15 fail / 40 crash, 656 simbol semua verified.
Tidak ada klaim verified baru — plafon klaim +0.
Tanpa perangkat/ADB/build APK/commit/push/file
bersama/samptest (lib samptest hanya dibaca
disasm, tidak diubah).

## Triase batch66 (TERAMATI dari jsonl)

- `_av` 24 case mode-27 = **13 pass / 5 fail /
  6 crash**. Non-_av = 1.191 pass / 10 fail lama /
  34 crash. DrawAmmo/DrawWeaponIcon case lama
  tidak crash lagi batch66 (flaky berhenti, akar
  flaky lama BELUM TERBUKTI); DrawWeaponIcon
  satu-satunya simbol tanpa pass batch66, tetap
  verified dari pass lama.
- 13 _av pass: RadioSelectionD2, YesNoScreen
  NoFunc, KeyboardControls OnBack, SelectScreen
  Update, SettingsScreen OnBack, StatsScreen
  Update, Menu_LoadSettings, DrawCrossHairs,
  CMenuManager LoadSettings, DrawRadarSprite,
  DrawText, DrawTextDirect, PopScreen. Crash veto
  lama mereka 17 case.
- 5 fail _av semua diff log sink, bukan crash:
  DrawAmmo/DrawWeaponIcon `GetWeaponInfo(<ptr
  low32>,1)` beda sisi; DrawHelpIcon
  `RenderOneXLU(...,255,255,255)` orig vs
  `...,255,255,0` rev; DrawRotatingRadarSprite
  `SpriteDraw8(...,255)` orig vs `...,28` rev;
  RouletteSpin `AsciiToGxt(<ptr low32>)`.
- 6 crash _av: SwitchOffMenu + Initialise +
  KeyboardControls DoOnFoot/DoVehicle/D2
  (signal 6), IsConflictedControl (signal 11).

## Akar + fix

### 1. Pensiun 17 crash veto (adapter)

17 `DT_TEST` crash lama 13 simbol _av pass
dihapus (pola batch66). Script jsonl × DT_TEST:
yang hilang persis 17 crash, 0 pass/fail ikut
hilang, tiap simbol tetap punya pass _av.
23 crash lain dipertahankan sebagai veto
(SwitchOff/Initialise 2+2, KeyboardControls 8,
DrawHelpIcon/Roulette/RadarRotating 1+1+1,
DrawWeaponIcon 8) sampai _av/_aw-nya pass.

### 2. Fail _av — 2 adapter, 2 source terbukti

- **DrawAmmo/DrawWeaponIcon (adapter):** ped
  argumen di aux+0xA00, lane weapon ped+0x730 =
  aux+0x1130; seeding slot argumen sesudah
  `resetSide` (aux+0x1000+j*0x80, lane pointer
  slot+0x20..) menimpanya dengan pointer
  aux+0x600 — type/clip/total yang dibaca badan
  adalah pointer low32, beda per sisi (TERAMATI
  aritmetika offset + log). Fix: `seedVariant27`
  di-assert ulang di `runEntry` sesudah marshaling
  argumen (mode ≥27), jadi type 22/clip 12/
  total 60 yang sampai ke badan.
- **RouletteSpin Draw (adapter):** lane draw
  mode-4 mengisi tail widget dengan pointer
  tekstur, termasuk `m_nBallNumber` +0xB0
  (offset TERAMATI header) — `sprintf("%d")`
  mencetak pointer low32. Fix: pin ball number
  7 sesudah seeding self (mode ≥27, simbol
  RouletteSpin Draw saja).
- **DrawHelpIcon (source, bug reversed):**
  disasm lib samptest `DrawWeaponIcon`
  0x37DC3C: `fcvtzs w4, s8` (alpha) di 0x37DD64,
  `w3=255` — RenderOneXLUSprite menerima
  intensity=255 (short, w3) dan alpha sebagai
  byte sesudah rhw (w4), sesuai deklarasi
  `Sprite.h`. Rev menukar keduanya
  (`(int16)alpha` sebagai intensity, 0 sebagai
  alpha). Fix `WidgetPlayerInfo.cpp`: intensity
  255, `(uint8)alpha` di posisi alpha; nama
  parameter deklarasi ext diluruskan.
- **DrawRotatingRadarSprite (source, bug
  reversed):** disasm orig 0x5263B8 menerima
  CRGBA sebagai pointer di x1 (invisible
  reference). Salinan CRGBA di `Radar.h` tidak
  punya dtor user-provided sehingga
  trivially-copyable (terverifikasi trait host)
  dan rev membaca warna dari register = pointer
  low32 adapter (alpha 28 = byte-3 alamat slot;
  INFERENSI nilai, TERAMATI mekanismenya).
  Semua salinan CRGBA HUD lain membawa
  `~CRGBA() {}`. Fix `Radar.h`: tambah dtor itu
  + koreksi komentar (klaim lama "user-declared
  ctor membuat non-trivial" salah).

### 3. Crash _av — mode-28 (_aw) seedVariant28

Akar TERAMATI dari seed yang ada, bukan badan:

- **SwitchOffMenu/Initialise:** badan `delete
  MenuNumber[menu]`; seed menaruh menu yang sama
  di aux+0x1A00 (non-heap) untuk kedua slot →
  invalid free, signal 6. Fix seed28: kedua slot
  menu heap `malloc(0x418)` terpisah,
  MenuInUse={1,1}, num_menus_in_use=2.
- **KeyboardControls DoOnFoot/DoVehicle/D2:**
  `m_MappingStructs` +0x48 tertimpa seed
  charSelect mode-5 (pointer tekstur di
  self+0x48/+0x50 = numAlloced/numEntries/
  dataPtr) → loop ~100 struct sampah membebaskan
  whitelist sampah, signal 6. Ctor yang sama
  pass di mode 2 (tanpa clobber mode-5) —
  konsisten. Fix seed28: mapping structs +
  items dikosongkan.
- **IsConflictedControl:** items +0x20 berisi 3
  entri (seed mode-3) dengan dataPtr null →
  `strcasecmp(items[i]->tag)` signal 11. Fix
  seed28: 2 item + 2 mapping struct terpopulasi
  (tag "test" sama, whitelist kosong; fake
  GetMappingFromTag mode-19 mengembalikan buffer
  yang sama → jalur konflik terlatih).

6 case baru `hud_w15_e{162,257,258,265,272,518}_aw`
mode 28 kumulatif. Case 1.259 → **1.248**
(−17 +6).

Fail 10 lama (diff memori pointer WidgetList/
HelpText/HID/AssignImage + PlayerInfo Update)
tidak disentuh, sama seperti batch sebelumnya:
diff nyata, simbol semua verified + punya pass.

## Perubahan

- `device-test/native/tests/test_wave15_hud.cpp`:
  header batch67, hapus 17 DT_TEST veto,
  `seedVariant28` + wiring `resetSide`, re-assert
  `seedVariant27` + pin ball number di `runEntry`,
  6 DT_TEST _aw di akhir file.
- `source/game/HUD/WidgetPlayerInfo.cpp`:
  urutan intensity/alpha RenderOneXLUSprite.
- `source/game/HUD/Radar.h`: `~CRGBA() {}`.
- `device-test/proposals/batch67/hud.md` — file ini.

## Verifikasi lokal

- Script jsonl × DT_TEST: 1.248 case unik; hilang
  persis 17 crash, tambah persis 6 _aw, sisa
  teramati batch66 = 1.204 pass / 15 fail /
  23 crash.
- Syntax-check host adapter `g++ -O2 -std=c++17
  -fPIC -Wall -Wextra -Idevice-test/native
  -fsyntax-only`: exit 0 tanpa warning.
  `Radar.cpp` + `WidgetPlayerInfo.cpp` host
  `g++ -std=c++17 -fsyntax-only`: exit 0 (warning
  offsetof lama di Placeable.h, bukan perubahan
  ini). Compile arm64 oleh integrator.
- `git diff --check` bersih untuk 3 file di atas.

## Ekspektasi + risiko veto/regresi

- Rerun diharapkan: 1.248 case = **1.215 pass**
  (1.204 + 5 fail _av + 6 _aw) / 10 fail /
  **23 crash** bila semua fix mendarat. Pass
  _av/_aw berikutnya membuka pensiun veto
  tersisa (23) batch68 → crash HUD menuju 0.
- Risiko regresi: fix source mengubah perilaku
  rev DrawWeaponIcon (alpha kini benar-benar
  sampai ke sprite) dan ABI semua pemakai CRGBA
  Radar.h (kini invisible-reference seperti
  orig) — case Radar lain yang pass bisa berubah
  bila ada yang selama ini lolos karena membaca
  pointer low32 yang kebetulan sama; itu justru
  bukti yang dicari, bukan disembunyikan.
  Re-assert ped/ball hanya mode ≥27 simbol
  terkait; seed28 hanya 6 simbol _aw.
- BELUM TERBUKTI sampai rerun: 5 fail _av jadi
  pass (terutama DrawAmmo jalur font penuh
  sesudah type/clip benar, dan D2 KeyboardControls
  dengan seed kumulatif mode-27), 6 _aw pass,
  tidak ada regresi case Radar/PlayerInfo lain.
- Risiko veto: tidak ada klaim baru; 23 crash
  veto + 10 fail lama dipertahankan apa adanya.

## Permintaan integrator

1. Regen `cases.inc` (1.248 case hud_wave15).
2. Rerun grup HUD di perangkat; laporkan status
   5 _av fail lama + 6 _aw.
3. Bila _av/_aw pass: batch68 pensiun 23 veto.
