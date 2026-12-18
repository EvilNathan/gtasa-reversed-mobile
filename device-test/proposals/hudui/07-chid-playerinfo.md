# Kelompok 07 HUD/UI — CHID / CWidgetPlayerInfo / kawan-kawan (65 entri ledger)

DRAFT proposal adapter device-test. Bukan kode terintegrasi, bukan bukti
verified. Tidak ada file bersama yang diubah oleh draft ini.

Sumber: `ledger/functions-arm64.csv` (`subsystem='HUD/UI'`,
`status!='verified'`, kelas di bawah), source reversed di
`source/game/HUD/{HID,WidgetPlayerInfo,WidgetListShop,SaveSelectScreen,
StartGameScreen,HIDJoystickAndroidTV,WidgetRegionSteeringSelection,
WidgetRegionArcadeStick,WidgetSlider,WidgetRaceResults}.{h,cpp}` plus
base `Widget/WidgetRegion/WidgetList/HIDJoystick/CharSelectScreen/
SelectScreen/FlowScreen/HoldEffect/TouchInterface`, dan pola adapter
`device-test/native/tests/test_hud_core2.cpp` (+ framework/README
device-test). Semua alamat di bawah = alamat ledger target terkunci.

## Ringkasan

65 entri ledger = 59 fungsi unik (6 pasang C1/C2 berbagi satu alamat:
CWidgetPlayerInfo, CWidgetListShop, CHIDJoystickAndroidTV,
CWidgetRegionSteeringSelection, CWidgetRegionArcadeStick, CWidgetSlider).

| Kelas | Entri | Bisa A/B | Parsial | Tidak bisa |
|---|---:|---:|---:|---:|
| CHID | 22 | 21 | 1 | 0 |
| CWidgetPlayerInfo | 15 | 5 | 7 | 3 |
| CWidgetListShop | 8 | 1 | 3 | 4 |
| SaveSelectScreen | 5 | 2 | 2 | 1 |
| StartGameScreen | 4 | 0 | 1 | 3 |
| CHIDJoystickAndroidTV | 3 | 3 | 0 | 0 |
| CWidgetRegionSteeringSelection | 3 | 0 | 0 | 3 |
| CWidgetRegionArcadeStick | 2 | 2 | 0 | 0 |
| CWidgetSlider | 2 | 0 | 0 | 2 |
| CWidgetRaceResults | 1 | 0 | 0 | 1 |
| **Total entri** | **65** | **34** | **14** | **17** |
| Total fungsi unik | 59 | 32 | 13 | 14 |

Definisi klasifikasi (kurasi bermakna, bukan sekadar "tidak crash"):

- **Bisa A/B** — adapter terisolasi dapat memanggil original + reversed
  dengan state yang di-seed identik per sisi, menjalankan cabang utama
  fungsi, dan membandingkan return/side-effect secara bitwise (toleransi
  float framework). Tanpa GL/font/texture-DB/file/cloud/ped hidup.
- **Parsial** — hanya subset bergate yang aman dan bermakna: early-out
  (flash-off, alpha/menu gate, 0 entri), dispatch ke fake vtable,
  empty-state D0 di heap, atau cabang tanpa layanan eksternal. Jalur
  utama (render/font/texture/file/cloud/input hidup) tidak teruji;
  kalau integrator tetap mengkreditkannya ke `verified` mengikuti
  preseden alpha-0 Draw di `test_hud_core2.cpp`, cakupan parsial ini
  wajib dicatat apa adanya.
- **Tidak bisa** — tidak ada gate aman: badan fungsi langsung menyentuh
  texture DB / render queue / font buffer / file / cloud / game state
  destruktif, atau ctor memaksa load texture hardcoded. Crash di kedua
  sisi bukan bukti perilaku.

### Peringatan overlap wave 15 (in-flight)

Saat draft ini ditulis ada `device-test/native/tests/test_wave15_hud.cpp`
belum ter-commit (worker lain) yang secara generik empty-state sudah
menyebut 63/65 simbol kelompok ini di daftar DT_TEST-nya (pengecualian:
2 D0 SaveSelectScreen/StartGameScreen, sesuai catatan eksklusi D0 di
header file itu). Itu percobaan generik buffer-nol, bukan adapter
kurasi: banyak fungsi di bawah akan crash/early-out kosong di sana
(mis. ctor bertexture hardcoded, Draw tanpa gate, LoadFromFile).
Integrator wajib memilih satu jalur per simbol (wave15 generik ATAU
adapter kurasi proposal ini) agar tidak ada duplikat DT_TEST, dan
tidak menganggap simbol "ter-cover" hanya karena namanya tercantum.
Karena overlap itu belum jelas, draft ini **tidak** menyertakan `.cpp`.

## Strategi fixture bersama (mengikuti pola test_hud_core2)

1. **Seed global per sisi, snapshot/restore.** Seperti `WG`/`seedWG` +
   `seedScreen` di test_hud_core2: resolve global lewat `dt::Ctx::pair`
   (original vs `rev_`), seed identik sebelum tiap operasi, restore
   sesudah case. Global yang hanya direferensikan reversed (tidak
   didefinisikan di libdtrev) terikat ke salinan original = **shared**:
   mutasi sisi original terlihat sisi reversed, jadi urutan panggil
   harus original→snapshot→re-seed→reversed, atau global itu di-seed
   ulang di antara kedua panggilan. `RsGlobal` sebaliknya ada per sisi
   (`rev_RsGlobal` dari Skeleton.cpp) — seed keduanya (1920x1080 dan
   640x448).
2. **Objek widget tanpa ctor derived bertexture.** Preseden kind `S`
   test_hud_core2: bangun base per sisi dengan texture `nullptr`
   (`CWidget`/`CWidgetRegion` ctor, nama null = tidak load texture DB),
   lalu seed tail derived dengan pola identik + sprite pointer null.
   Bandingkan objek dengan `expectObj` (vtable di-mask; pointer chain/
   hold-effect di-mask per offset).
3. **Fake CHID instance.** Buffer 0x28+ dengan vptr ke vtable adapter
   21 slot (slot CHID: 0 Implements, 1 Replaces, 2 IsDoubleTapped,
   3 IsJustPressed, 4 IsPressed, 5 IsReleased, 6 GetInputType,
   7 CacheAnalogValues, 8 DrawHelpIcon, 9 GetHelpSprite,
   10 IsReleasedPositive, 11 IsReleasedNegative, 12 IsPressedPositive,
   13 IsPressedNegative, 14 MappingIsAnalog, 15 GetMappingWeight,
   16 FlushQueuedText, 17 RemoveQueuedText, 18 Update, 19/20 dtor).
   Fake yang sama dipakai kedua sisi; yang diuji adalah dispatch
   facade: pilihan slot, argumen, gate dead-frames, pilihan instance.
   Fake mencatat (slot, mapping, argumen) dan mengembalikan nilai
   deterministik dari mapping; reset catatan sebelum tiap sisi.
   Ini tidak mengkreditkan `Internal*` (kelompok Platform/Input).
4. **CText ter-seed.** Preseden segmen CText test_hud_core2: objek
   TheText 0xAB0 per sisi, tabel entri hash-ascending (hash via
   `CKeyGen::GetUppercaseKey` original hanya untuk seeding), nilai
   GxtChar dikenal. Tanpa ini `CText::Get` mengembalikan string error
   yang alamatnya berbeda antar sisi.
5. **Fake ped/wanted/player-info.** `CWorld::Players` stride 0x1D8,
   ped pointer di +0x00, maxHealth +0x18B, maxArmour +0x18C, money
   +0xF4; CPed health +0x6AC, armour +0x6B4, playerData +0x540
   (breath +0x58), weapon slot +0x730 stride 0x20 (type +0, clip +8,
   total +0xC), current slot int8 +0x8DC; CWanted level +0x2C,
   levelBeforeParole +0x30, lastChange +0x0C. Semua buffer adapter,
   di-seed identik; jangan pakai ped hidup.
6. **Pointer lane.** Return pointer ke string literal / tabel global /
   sprite anggota dibandingkan sebagai offset relatif terhadap basis
   yang dikenal (instance, `ms_SlotFileName` row, buffer statis),
   bukan alamat mentah. Byte sesudah NUL pada string hasil strcpy
   (MappingPair, m_szTitle) tidak dibandingkan — di original memang
   tidak terinisialisasi.
7. **Case kecil.** Pisah per kelompok logika (≤8 simbol/case, preseden
   wave 9–15) supaya satu crash tidak memblokir simbol lain; fork-per-
   case framework sudah mengisolasi crash.

## CHID (22) — bisa 21, parsial 1

Facade statis + tabel nama mapping. State: `CHID::m_pInstance[4]`,
`currentInstanceIndex`, `m_nDeadFrames`, `m_MappingPairs`
(OSArray<MappingPair>: numAlloced/numEntries/dataPtr),
`m_GamepadType[4]`, `bAllowKeyboardInstance`. Semua di-seed per sisi;
fake instance (fixture 3) dipasang di slot yang diuji.

| Fungsi (alamat) | Kelas | Alasan / kebutuhan state / strategi |
|---|---|---|
| `CHID::CHID()` C2 (0x342384) | Bisa | Buffer `this` 8 byte nol per sisi; seed `m_MappingPairs={0,0,nullptr}`, `m_nDeadFrames=7`. Sesudah ctor: deadFrames 0, numEntries 109, numAlloced hasil growth `(needed*4)/3+3`, tiap entri `m_Mapping==index` dan nama strcmp sama (termasuk prefix `HID_` di 98..103). Mask dataPtr; jangan bandingkan byte sesudah NUL. Ulangi ctor kedua pada tabel yang sama (kapasitas dipertahankan, numEntries dibangun ulang) dan varian kapasitas awal cukup besar (tanpa realloc). `free(dataPtr)` kedua sisi di akhir, restore global. |
| `GetMappingByName` (0x346688) | Bisa | Tabel dari ctor di atas atau hand-seed OSArray sendiri (termasuk duplikat: yang pertama menang). Input: nama persis, huruf kecil/campuran (strcasecmp), `HID_MAPPING_BLOCK`, tanpa prefix untuk 98..103 (miss → 0), `MAPPING_UNKNOWN` (→0, ambigu dengan miss), string kosong, nama tak dikenal. Return = indeks tabel, bukan `m_Mapping` (quirk). `nullptr` crash di kedua sisi — jangan diuji. |
| `Implements` (0x3466F0), `Replaces` (0x34672C), `MappingIsAnalog` (0x346A58) | Bisa | Tanpa gate dead-frames: uji deadFrames >0 tetap dispatch. Instance null → false; fake di slot current → return fake; mapping -1/0/1/108/109/1000 diteruskan apa adanya (catatan fake). |
| `IsDoubleTapped` (0x346768), `IsJustPressed` (0x346800), `IsReleased` (0x3468A0), `IsReleasedPositive` (0x346928), `IsReleasedNegative` (0x346974), `IsPressedPositive` (0x3469C0), `IsPressedNegative` (0x346A0C) | Bisa | Gate: deadFrames 1/100 → false dan fake **tidak** dipanggil; deadFrames 0/-5 → dispatch; instance null → false. Bandingkan return + catatan slot/mapping. |
| `IsPressed(mapping, float*)` (0x34684C) | Bisa | Seperti di atas plus out-param: fake menulis `*value` bila non-null; uji value non-null (nilai awal sentinel, hasil dibandingkan) dan `nullptr` diteruskan; saat gate dead-frames, `*value` tidak disentuh. |
| `GetMappingWeight` (0x3468EC) | Bisa | Instance null → 1.0f persis; fake → weight deterministik per mapping (termasuk negatif/NaN dari fake untuk memastikan diteruskan); deadFrames tidak menggate. |
| `GetInputType` (0x3472C8) | Bisa | Instance null → 0 (TOUCH, quirk pointer null sebagai enum); fake mengembalikan 0/1/2 dan nilai liar 99 (diteruskan). |
| `DrawHelpIcon` (0x346A94) | Bisa (dispatch) | Instance null → no-op; fake mencatat name (isi string), mapping, x/y/z (termasuk NaN/Inf), type, flag. Rendering sungguhan ada di `InternalDrawHelpIcon` subclass, bukan fungsi ini. |
| `GetHelpSprite` (0x346AE0) | Bisa (dispatch) | Instance null → nullptr dan pos/size tidak disentuh; fake menulis pos/size dan mengembalikan pointer sentinel relatif ke instance — bandingkan offset + isi pos/size; uji pos/size null diteruskan. |
| `FlushQueuedText` (0x346B34), `RemoveQueuedText` (0x346B60) | Bisa | Null → no-op; fake mencatat slot 16/17; deadFrames tidak menggate. |
| `Use360ClassicVitalStatsHack` (0x3467B4) | Bisa | Selalu false; panggil dengan instance null/terpasang. |
| `Update` (0x3467BC) | Bisa | deadFrames 3→2, 1→0, 0→0, -5→0 (clamp); dispatch slot 18 hanya bila instance ada; decrement terjadi juga tanpa instance. |
| `CheckForInputChange` (0x346B8C) | **Parsial** | Hanya empty-state tanpa perangkat: semua `m_pInstance` null, `m_GamepadType={-1,0,0,0}`, `bAllowKeyboardInstance` true/false; fungsi membaca `OS_PointerGetNumber/LIB_PointerGetButton/LIB_KeyboardPressed/OS_GamepadIsConnected` shared original — di proses test tanpa pointer/keyboard/gamepad hasilnya no-op, snapshot instance/type/allow dibandingkan. Cabang aktif **tidak bisa**: membuat instance keyboard/joystick sungguhan (ctor subclass load texture `ButtonsXbox360` dsb.), menghapus instance, bergantung perangkat input hidup. Prasyarat: pastikan tidak ada gamepad/keyboard terpasang di perangkat test, atau case ini dilewati; jangan pasang fake instance non-touch (jalur hapus instance akan `delete` fake). |

Catatan: `currentInstanceIndex` di luar 0..3 mengakses `m_pInstance`
di luar batas — jangan diuji. Uji pemilihan slot: fake berbeda di
slot 0..3, current diganti-ganti.

## CWidgetPlayerInfo (15 entri, 14 unik) — bisa 5, parsial 7, tidak 3

Objek 0xD8 dibangun via fixture 2 (base `CWidget` texture null,
flags/mapping di-seed seperti ctor: flags 0x402, mapping 14; tail:
m_LastWanted +0xA4, m_LastBreathTime +0xA8, m_RectWeapon +0xAC,
m_fSwipeLeftTime +0xBC, m_fSwipeRightTime +0xC0, m_SpriteSwipe +0xC8
null, m_bAltDrawingMode +0xD0). Offset base penting: m_Color +0x55
(alpha +0x58), m_bEnabled +0x59, m_fTapHoldTime +0x50, m_nTouchIndex
+0x84, m_nFlags +0x8C, m_pHoldEffect +0x98, m_fHoldEffectPeriod +0xA0,
m_RectScreen +0x2C, m_HIDMapping +0x08.

| Fungsi (alamat) | Kelas | Alasan / kebutuhan state / strategi |
|---|---|---|
| Ctor C1+C2 (0x37CCE0) | **Tidak bisa** (×2 entri) | Walau textureName null, badan ctor memaksa `SetTexture(m_SpriteSwipe,"SwipeArrow",force=true)` dan `CreateHoldEffect("SquareTick",…)` → texture DB (`LoadTextureDB`/`CSprite2d::SetTexture`/`SetTextureStatic`). Preseden test_hud_core2 mengecualikan ctor persis seperti ini (SteeringSelection, Slider, Look). Tidak ada gate; sprite anggota di-default-construct sehingga tidak bisa di-preseed nama texture agar early-out. |
| `Update` (0x37CD98) | Bisa | Seed rect screen, `CDraw::ms_fAspectRatio` per sisi (1.33 / 1.9 persis / 2.4 → fraksi weapon rect 0.4 vs 0.35), elapsed/fade/enabled untuk ManageAlpha, touch statics (initial bukan this), `CTouchInterface::m_pWidgets[180]` null vs dummy enabled/disabled (m_bAltDrawingMode), m_pHoldEffect null vs buffer fake CHoldEffect (m_RectScreen +0x18, m_fProgress +0x28 di-seed; bandingkan sesudahnya, mask pointer prev/next +0x00/+0x08). m_fTapHoldTime di bawah/di atas 0.5 menguji reset progress. Bandingkan objek penuh (mask vtable + m_pHoldEffect). |
| `CoordsAreInsideWidget` (0x37CE9C) | Bisa | Murni terhadap m_RectWeapon, flag padded diabaikan (quirk): titik di dalam, tepat di 4 tepi (inklusif), di luar tiap sisi, rect terbalik/degenerate, NaN. Uji padded true/false hasil sama. |
| `Draw` (0x37CEFC) | **Parsial** | Gate aman: `FrontEndMenuManager[0x19]==0` atau `CTheScripts::bDisplayHud==0` → sesudah decay swipe timer langsung return (GammaSet shared dipanggil 1 lalu 0, tidak dibandingkan). Seed initial-touch bukan this, m_fSwipeLeft/RightTime bervariasi, m_fElapsedTime; `FindPlayerPed(-1)==nullptr` (Players null) membuat SwipeArrowsRed true tetapi timer ≤0 sesudah decay agar tidak ada SpriteDraw; atau timer positif dengan sprite null tetap memanggil CSprite2d::Draw — hindari. Bandingkan objek (timer ter-decay/clamp 0). Jalur penuh (jam, uang, bar, weapon icon, ammo, wanted, font/sprite) tidak bisa. |
| `RenderHealthBar` (0x37D770) | **Parsial** | Gate: `CHud::m_ItemToFlash==4` dan `CTimer::m_snTimeInMilliseconds%350<151` → return sebelum deref ped (player index liar pun aman di jalur ini, tapi tetap pakai 0). Jalur kedua: fake ped health ≤9 + flash-off → return. Non-gate memanggil `CSprite2d::DrawBarChart` + `CStats::GetStatValue` + HudColours = render, tidak diuji. |
| `RenderArmorBar` (0x37D93C) | **Parsial** | Fake ped armour ≤1 dan ItemToFlash≠3 → return; ItemToFlash==3 + flash-off → return (armour berapa pun). Quirk armour≤1 tetap gambar saat flashing tidak diuji (render). |
| `RenderBreathBar` (0x37DAE4) | **Parsial** | Hanya gate ItemToFlash==10 + flash-off (return sebelum deref playerData). Selain itu DrawBarChart + GetFatAndMuscleModifier. |
| `DrawWeaponIcon` (0x37DC3C) | **Tidak bisa** | Tanpa gate: `RwRenderStateSet(9,2)` dulu, lalu GetWeaponInfo/modelId; modelId<1 pun menggambar `CHud::Sprites[0]`, modelId≥1 load texture icon via texture DB + RwTextureRead + RenderOneXLUSprite. Semua render/texture. |
| `DrawAmmo` (0x37DE18) | **Parsial** | Early-out dengan fake ped: reserve `total-clip` ≥9999 → return; tipe weapon dalam bitmask tersembunyi (mis. 0) → return sebelum font. Jalur FrenzyOnGoing dan field CWeaponInfo bergantung global/tabel shared — boleh dicoba dengan seed global frenzy bila simbolnya ter-resolve per sisi, kalau shared cukup satu nilai lingkungan dicatat. Jalur gambar (sprintf gString, CFont) tidak diuji; snapshot gString/gGxtString harus tidak berubah di jalur early-out. |
| `DrawWanted` (0x37E118) | **Parsial** | Fake wanted via Players[PlayerInFocus]: level 0 + parole 0 → return; level berubah dari m_LastWanted (m_LastWanted ter-update, frame pertama tidak gambar bila parole ≤0) → return. Bandingkan m_LastWanted. Gambar bintang CFont tidak diuji. Perhatikan `FindPlayerWanted(-1)` dipanggil berulang — seed Players konsisten. |
| `IsHeldDown` (0x37E528) | Bisa | Fake/null CHID (Implements(14) dipanggil, hasil diabaikan — catatan fake membuktikan panggilan), m_fTapHoldTime vs m_fHoldEffectPeriod: di bawah, sama persis, di atas, NaN. |
| `IsSwipedLeft` (0x37E55C) | Bisa | Fake HID mengendalikan Replaces(16)/Implements(16)/IsJustPressed(16) semua kombinasi; fallback `CWidget::IsSwipedLeft`: m_pSwipedWidget[touch]==this vs bukan, posisi sentuh cached vs anchor ± SWIPE_DISTANCE (tepat di batas = false). |
| `IsSwipedRight` (0x37E5C0) | Bisa | Sama untuk mapping 15, plus quirk: GetInputType fake 0 + `IsReleased(nullptr)` true → true. Seed jalur IsReleased: flags tanpa ALT_INPUT_BACK, Replaces/Implements mapping 14 dari fake, m_pReleasedWidget. GetInputType 1/2 melewati quirk. |
| `DrawHelpIcon` (0x37E644) | **Parsial** | Implements(14) true → dispatch CHID::DrawHelpIcon dicatat fake (name,x,y,z,type,false). Implements false + FindPlayerPed(-1) null → no-op. Implements false + ped ada → DrawWeaponIcon (render) tidak diuji. |

## CWidgetListShop (8 entri, 7 unik) — bisa 1, parsial 3, tidak 4

Objek 0x12210 (base CWidgetList 0x12108: m_ItemData[256] +0xA8,
m_RectClient +0x120A8, m_RectScissor +0x120B8, m_nEntries +0x120C8,
m_fRowHeight +0x120CC, m_fScroll +0x120D0, m_nSelectedItem +0x120D8;
derived m_szTitle +0x12108, m_bShowThumbs +0x12208). Buffer statis
≥0x12210 per sisi (preseden expectObj 0x13000). Global
`m_FileEntry[800]` (0x11300 byte) di-snapshot/restore bila disentuh.

| Fungsi (alamat) | Kelas | Alasan / kebutuhan state / strategi |
|---|---|---|
| Ctor C1+C2 (0x37AC04) | **Parsial** (×2 entri) | Hanya `numEntries==0`: loop AssignImage tidak jalan, sehingga tidak ada texture DB. TextureName null, title null/pendek/panjang <256, showThumbs true/false, RsGlobal height 448/1080 (m_fRowHeight = h/448*40). Bandingkan objek (mask vtable; m_fTextScale tidak diinisialisasi base — mask offset +0x120E0; byte judul sesudah NUL tidak dibandingkan). Entri >0 memanggil AssignImage per entri → LoadAllTextureDBs, tidak diuji. |
| `AssignImages` (0x37AEE0) | **Parsial** | Hanya m_nEntries==0 (no-op, objek tidak berubah). >0 = AssignImage → texture DB. |
| `Update` (0x37AF3C) | Bisa | Objek ter-seed fixture 2/list: enabled false→true paksa, CWidgetList::Update dengan HID null (GetInputType 0, IsReleased/pressed false), touch tidak down / initial bukan this, rect screen, rowHeight, entries, scroll/velocity, selected -1/0/terakhir. Bandingkan objek penuh termasuk m_RectClient/m_RectScissor hasil quirk (scissor diperluas satu baris). Jalur sentuh-scroll dan navigasi HID bisa ditambah dengan fake HID + cached touch, tetap tanpa render. |
| `Draw` (0x37AFCC) | **Tidak bisa** | Tanpa gate alpha/entri: RenderFontBuffer, DrawRect background, CFont, CWidgetList::Draw, SetScissor (render queue), TextGet/PrintString, thumbnail sprite/CARCOL. Bahkan 0 entri menggambar background + judul. |
| `LoadFromFile` (0x37B854) | **Tidak bisa** | File IO `data/ShopUVs.dat` via CFileMgr/CFileLoader, hasil OpenFile tidak di-null-check, sscanf %s tak terbatas, menulis global m_FileEntry[800]. File tidak ada di APK test; menyalin subset cache game pun mengubah state CFileMgr shared dan berisiko crash pada handle invalid. Butuh fixture file + isolasi CFileMgr yang belum ada. |
| `AssignImage` (0x37BB9C) | **Tidak bisa** | Selalu `LoadAllTextureDBs/UnloadAllTextureDBs` (Register GetDatabase("mobile"/"txd")) walau tidak ada entri cocok (quirk), dan SetTexture sprite bila cocok. Tidak ada gate aman. |
| `AddItem` (0x37BC58) | **Tidak bisa** | `CWidgetList::AddItem` lalu selalu `AssignImage(m_nEntries-1)` → texture DB. Quirk REMCLT mematikan thumbnail tidak dapat diisolasi dari panggilan itu. |

## SaveSelectScreen (5) — bisa 2, parsial 2, tidak 1

Objek 0x60; SaveSelection 0x18 (slotNum +0x10, autosave +0x14).
Global: `UseCloudSaves`, `CGenericGameStorage::ms_Slots[9]`,
`ms_SlotFileName[9][260]` GxtChar, `TheText`, `gString`. Seed per
sisi bila simbol ter-resolve; bila shared, seed ulang di antara sisi
dan snapshot gString.

| Fungsi (alamat) | Kelas | Alasan / kebutuhan state / strategi |
|---|---|---|
| `Render(int)` (0x366270) | **Tidak bisa** | Tail-call CharSelectScreen::Render: panel sprite (texture karakter) + SelectScreen::Render (DrawText judul, scissor, item). Countdown ≤0 menghilangkan sprite panel tetapi SelectScreen::Render tetap menggambar teks/scissor — tidak ada gate penuh. |
| `IsSaveLoadDeleteScreen` (0x366274) | Bisa | Selalu true; buffer this nol/pola. |
| `~SaveSelectScreen` D0 (0x36627C) | **Parsial** | Alokasi heap (malloc 0x60) per sisi, bukan fixture statis: items OSArray +0x20 / selected +0x30 kosong, arrowTex +0x08 null, cur/newCharTex null → SelectScreen dtor + operator delete. Varian fake item: items.dataPtr array malloc berisi objek MenuSelection heap dengan fake vtable D0 pencatat, selected.dataPtr malloc — membuktikan loop delete + free. Texture karakter sungguhan tidak diuji. Preseden wave15 mengecualikan D0 fixture; malloc kurasi ini yang membuatnya parsial, bukan bisa penuh. |
| `SaveSelection::GetColor` (0x3662A8) | Bisa | Semua kombinasi autosave × slotNum (0,5,6,7,8) × UseCloudSaves 0/1: autosave atau slot cloud 6/7+cloud → (255,255,128,255), selain itu putih. Return CRGBA non-trivial (sret) — adapter struct RGBA ber-dtor seperti test_hud_core2. |
| `SaveSelection::GetTitle` (0x3662F8) | **Parsial** | Seed ms_Slots/ms_SlotFileName + TheText ter-seed (MOB_ASV, FEM_SL1..9, FEM_CS7/8, FEM_NC): slot terisi (ms_Slots==0) → pointer row ms_SlotFileName (bandingkan offset+isi); slot kosong biasa → FEM_SL{slot+1}; autosave → prefix MOB_ASV + spasi di buffer statis chars (bandingkan isi, bukan alamat); slot 6/7 + UseCloudSaves → cabang IsSCCloudAvailable shared original (di test tanpa layanan SC hasilnya apa adanya, kemungkinan FEM_NC — cabang FEM_CS tidak dapat dipaksa tanpa stub). slotNum di luar 0..8 mengakses array unchecked — jangan diuji. |

## StartGameScreen (4) — parsial 1, tidak 3

| Fungsi (alamat) | Kelas | Alasan |
|---|---|---|
| `OnNewGameCheck` (0x365EA0) | **Tidak bisa** | Statis destruktif: Menu_NewGame, Menu_DrawLoadScreen, MobileMenu::Unload, menghapus semua screen di stack gMobileMenu, Menu_SwitchOffToGame, skipFrame. State game/menu shared; sisi kedua tidak lagi melihat keadaan awal. Tidak ada gate. |
| `OnLoadGame` (0x365F40) | **Tidak bisa** | UpdateCloudSaves (cloud), Menu_PopulateSaves (slot save/file), AddMenuStat, `new LoadScreen` (ctor CharSelectScreen mengambil texture karakter dari texture DB + rand), PushPending ke gMobileMenu shared. |
| `OnDeleteGame` (0x365FD4) | **Tidak bisa** | AddMenuStat, ctor CharSelectScreen texture, Menu_PopulateSaves, alokasi item per slot, PushPending shared. GameToSKip/UseCloudSaves hanya mengubah jumlah item, tidak menghilangkan dependensi itu. |
| `~StartGameScreen` D0 (0x36611C) | **Parsial** | Seperti D0 SaveSelect: malloc 0x78, items OSArray kosong, cur/new/presents texture null → FlowScreen dtor + operator delete. Varian fake item FlowScreen (itemTex null) untuk loop. Texture sungguhan tidak diuji. Layout items/texture offset diambil dari FlowScreen.h saat integrasi. |

## CHIDJoystickAndroidTV (3 entri, 2 unik) — bisa 3

Objek 0x28: m_Mappings OSArray +0x08 (entri JoystickButtonMapping
0x14: button +0, mapping +4, flag analog +8/+9, fLastAnalogValue +0xC,
fLastReleaseTime +0x10), m_Sprite +0x18, m_bContextButtonActive +0x20.

| Fungsi (alamat) | Kelas | Alasan / kebutuhan state / strategi |
|---|---|---|
| Ctor C1+C2 (0x3486FC) | Bisa (×2 entri) | Nama `nullptr`: base CHIDJoystick tidak load texture, lalu 99 AddMapping. Bandingkan numEntries 99, numAlloced growth, seluruh array entri (button/mapping/flag/nilai), sprite null, context false, dan static m_bInstanceEverCreated false→true per sisi (seed dulu). Mask dataPtr + vtable; free dataPtr sesudahnya. Nama non-null = texture DB, dikecualikan dan dicatat (sama seperti ctor widget texture null). |
| `FindUVsFromMapping` (0x348D58) | Bisa | Hand-seed m_Mappings: semua button id bercell (0..3,6..13,64..69), tanpa cell (4,5,14..63,70+,negatif), duplikat mapping (entri terakhir bercell menang, scan tanpa break), daftar kosong. Nama: nullptr, tiap substring widget_ped_move_left/right, widget_vehicle_steer_left/right, widget_ped_move_up, widget_ped_move_down (row saja, kolom dipertahankan — quirk), nama lain (kolom=1, row dipertahankan), substring di tengah string, urutan prioritas bila dua substring hadir. negated true/false sama. Return CRect cell 0.125 dibandingkan persis. |

## CWidgetRegionSteeringSelection (3 entri, 2 unik) — tidak 3

| Fungsi (alamat) | Kelas | Alasan |
|---|---|---|
| Ctor C1+C2 (0x384804) | **Tidak bisa** (×2) | Enam SetTexture hardcoded force=true (white, hud_analognub, hud_circle, hud_left, hud_right, Arrow) → texture DB. Preseden kind S test_hud_core2: objek untuk metode lain di-seed via base, ctor dikecualikan. BuildRects di dalam ctor sudah verified terpisah. |
| `DrawButtons` (0x385564) | **Tidak bisa** | Tanpa gate alpha-0 (berbeda dari Draw): selalu CSprite2d::Draw/DrawRotated ×8 ke render queue (RwIm2DRenderPrimitive + RwRenderStateSet), sprite null pun tetap dipanggil. Snapshot maVertices hanya menangkap quad terakhir dan tetap menjalankan render queue tanpa konteks GL — tidak direkomendasikan sebagai bukti. |

## CWidgetRegionArcadeStick (2 entri, 1 unik) — bisa 2

| Fungsi (alamat) | Kelas | Alasan / kebutuhan state / strategi |
|---|---|---|
| Ctor C1+C2 (0x380298) | Bisa (×2) | Base CWidgetRegion texture null + m_nCellX/Y (0xA4/0xA8) = 1,1. Variasikan pos, flags, mapping; bandingkan objek 0xB0 (mask vtable). Nama texture non-null dikecualikan. Metode lain kelas ini sudah verified. |

## CWidgetSlider (2 entri, 1 unik) — tidak 2

| Fungsi (alamat) | Kelas | Alasan |
|---|---|---|
| Ctor C1+C2 (0x387B20) | **Tidak bisa** (×2) | Sesudah matematika notch, `SetTexture(m_SpriteThumb,"SliderThumb",true)` + `SetTexture(m_SpriteNotch,"White",true)` → texture DB, tanpa gate. Preseden test_hud_core2 persis: "ctor excluded: force-loads SliderThumb/White". Quirk numNotches==1 (NaN) dan >100 (overflow array 100) berada sebelum load texture tetapi objek tidak dapat dibandingkan sesudah crash/load; jangan diuji. Metode lain sudah verified via objek ter-seed. |

## CWidgetRaceResults (1) — tidak 1

| Fungsi (alamat) | Kelas | Alasan |
|---|---|---|
| `RenderTitleText` (0x37F4EC) | **Tidak bisa** | Tanpa gate: CFont setter, TextGet(m_szTitle), GetStringWidth/GetHeight, PrintString + RenderFontBuffer (font buffer/GL). Judul kosong pun tetap PrintString/RenderFontBuffer. Snapshot CFont RenderState hanya membuktikan setter, bukan fungsi ini secara utuh — tidak direkomendasikan. Draw/Update/ctor kelas ini sudah verified dengan gate/seed lain. |

## Usulan pembagian case adapter (untuk integrator)

Nama grup bebas (mis. `hud7`), tetapi jangan duplikat simbol dengan
wave15 — pilih jalur kurasi ini **atau** hapus simbol terkait dari
daftar generik wave15. Simbol parsial hanya dimasukkan bila integrator
menerima preseden kredit parsial dan mencatat cakupannya.

1. `chid_ctor_mapping` — CHID C2, GetMappingByName.
2. `chid_facade_bool` — Implements, Replaces, IsDoubleTapped,
   IsJustPressed, IsPressed, IsReleased, IsReleasedPositive,
   IsReleasedNegative. (8)
3. `chid_facade_misc` — IsPressedPositive, IsPressedNegative,
   MappingIsAnalog, GetMappingWeight, GetInputType, DrawHelpIcon,
   GetHelpSprite, FlushQueuedText. (8)
4. `chid_facade_update` — RemoveQueuedText, Use360ClassicVitalStatsHack,
   Update, CheckForInputChange (parsial, prasyarat tanpa perangkat).
5. `playerinfo_logic` — Update, CoordsAreInsideWidget, IsHeldDown,
   IsSwipedLeft, IsSwipedRight.
6. `playerinfo_gates` (parsial) — Draw, RenderHealthBar,
   RenderArmorBar, RenderBreathBar, DrawAmmo, DrawWanted, DrawHelpIcon.
7. `listshop_logic` — ctor C1, ctor C2, AssignImages (parsial 0 entri),
   Update.
8. `saveselect_logic` — IsSaveLoadDeleteScreen, GetColor, GetTitle
   (parsial), D0 (parsial heap).
9. `startgame_d0` (parsial) — D0 saja; tiga On* tidak dimasukkan.
10. `androidtv` — ctor C1, ctor C2, FindUVsFromMapping.
11. `arcadestick_ctor` — ctor C1, ctor C2.

Tidak dimasukkan ke DT_TEST mana pun (17 entri): PlayerInfo ctor×2 +
DrawWeaponIcon; ListShop Draw/LoadFromFile/AssignImage/AddItem;
SaveSelect Render; StartGame OnNewGameCheck/OnLoadGame/OnDeleteGame;
SteeringSelection ctor×2 + DrawButtons; Slider ctor×2;
RaceResults RenderTitleText.

## Yang membuka kunci kelompok tidak-bisa (di luar draft ini)

- Texture DB mobile/txd benar-benar termuat di APK test (data game
  read-only disalin ke files dir app sesuai README device-test) +
  konteks RW/GL: membuka ctor PlayerInfo/Steering/Slider, AssignImage/
  AddItem, DrawWeaponIcon, DrawButtons, RenderTitleText, Render
  SaveSelect, Draw ListShop — tetap butuh snapshot render/font buffer
  yang deterministik untuk membandingkan, bukan sekadar tidak crash.
- Fixture file `ShopUVs.dat` + isolasi direktori CFileMgr: LoadFromFile.
- Stub/layanan SC cloud + save slot fixture: cabang FEM_CS GetTitle,
  OnLoadGame/OnDeleteGame (tetap destruktif ke gMobileMenu, perlu
  snapshot/restore penuh menu + screen stack).
- Perangkat input hidup yang dapat diskrip (gamepad/keyboard virtual):
  cabang aktif CheckForInputChange.
- OnNewGameCheck pada dasarnya tidak cocok A/B sekuensial karena
  memulai game; hanya masuk akal di proses terpisah per sisi dengan
  state game segar.

## Risiko / catatan integrasi

- **Shared vs per-sisi global** adalah sumber false-fail utama (lihat
  fixture 1). Khusus: `UseCloudSaves`, `ms_Slots/ms_SlotFileName`,
  `gString`, `TheText`, `FrontEndMenuManager`, `gMobileMenu` (plus
  alias mangled `_Z11gMobileMenu` yang dibaca sebagian kode reversed —
  seed keduanya, preseden test_hud_core2/wave15), `CHud::m_ItemToFlash`,
  `CTimer::m_snTimeInMilliseconds`, `CDraw::ms_fAspectRatio`,
  `CWorld::Players/PlayerInFocus`. Resolve per simbol saat integrasi;
  jangan asumsikan.
- Fungsi shared original yang dipanggil kedua sisi (`IsSCCloudAvailable`,
  OS_/LIB_ input, `FindPlayerPed/Wanted`, `emu_GammaSet`) membuat hasil
  bergantung lingkungan perangkat; catat nilai lingkungan di hasil,
  dan jangan jadikan cabang yang tidak terpicu sebagai bukti.
- `rand()` di ctor CharSelectScreen adalah alasan tambahan OnLoad/
  OnDelete tidak deterministik.
- Objek ListShop 0x12210 dan m_FileEntry 0x11300: buffer statis, bukan
  stack; fork-per-case menanggungnya.
- D0 parsial wajib heap; memanggil D0 pada fixture statis akan
  `operator delete` memori statis (alasan eksklusi wave15).
- Semua klaim perilaku di draft ini berasal dari membaca source
  reversed + ledger (TERAMATI dari kode), **belum** dijalankan di
  perangkat oleh worker ini; tidak ada status ledger yang diubah.
