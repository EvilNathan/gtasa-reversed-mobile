# Proposal A/B — HUD/UI kelompok 04: MobileMenu + HID joystick + SelectScreen + MobileSettings + widget sisa

Status: DRAFT proposal (belum diintegrasikan, belum dijalankan di perangkat,
tidak ada `.cpp` pendamping — alasannya di §6).
Sumber: `ledger/functions-arm64.csv` filter `subsystem='HUD/UI'`,
`status!='verified'`, class in (MobileMenu 27, CHIDJoystick 12,
SelectScreen 7, MobileSettings 5, CWidgetRegionRhythmSelect 4,
CHIDJoystickXbox360Standard 3, GameScreen 2, CWidgetButtonSprint 2,
CWidgetRegionMove 2, CWidgetButtonAttack 1);
source `source/game/HUD/{MobileMenu,HIDJoystick,HIDJoystickXbox360Standard,
SelectScreen,MobileSettings,WidgetRegionRhythmSelect,GameScreen,
WidgetButtonSprint,WidgetRegionMove,WidgetButtonAttack}.{h,cpp}`;
pola adapter `device-test/native/tests/test_hud_core2.cpp`
(seed global per-side `resolveWG/seedWG/seedScreen`, `expectObj` mask vtable,
objek seeded + vtable asli `case_menu_select`, early-out render/alpha-0,
ctor texture-hardcoded = seeded-only kind `S`),
`test_hud_weapons.cpp` (srand-sync, snapshot `maVertices`),
`test_lib2.cpp` (`LIB_GamepadState`/`LIB_KeyboardIsDown` no-device),
dan `test_wave15_hud.cpp` (lihat peringatan tumpang-tindih §1).

## Hitungan

65 baris ledger = **61 fungsi unik** (4 pasang C1/C2 alias satu alamat:
`CHIDJoystickXbox360Standard` ctor `0x34BA00`,
`CWidgetButtonSprint` ctor `0x3761B4`, `CWidgetRegionMove` ctor `0x381EA0`,
`CWidgetRegionRhythmSelect` ctor `0x382B08`). Semua status `reversed`.

| Klasifikasi | MobileMenu (27) | CHIDJoystick (12) | SelectScreen (7) | MobileSettings (5) | RhythmSelect (4) | Xbox360Std (3) | GameScreen (2) | Sprint (2) | RegionMove (2) | Attack (1) | Total baris |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| bisa-A/B | 4 | 6 | 0 | 2 | 0 | 3 | 0 | 0 | 0 | 0 | **15** |
| parsial | 12 | 6 | 6 | 3 | 2 | 0 | 1 | 0 | 0 | 0 | **30** |
| tidak-bisa | 11 | 0 | 1 | 0 | 2 | 0 | 1 | 2 | 2 | 1 | **20** |

Per fungsi unik: bisa 14, parsial 30, tidak-bisa 17.

Definisi:
- **bisa-A/B**: adapter langsung dengan pola terbukti (seed state per-side,
  fake vtable perekam, srand-sync, snapshot global) menjangkau cabang utama
  fungsi; output/objek/global bisa dibandingkan. Cabang yang memang butuh
  perangkat fisik (nama texture non-null, chip perangkat lain) dicatat
  sebagai pengecualian kecil, bukan penentu.
- **parsial**: hanya sebagian jalur yang aman/teramati diisolasi
  (early-out, stack kosong, no-input/no-device, texture null, dt=0,
  jalur pointer saja), atau efek samping utamanya (render/font/audio)
  shared-original dan tidak teramati. Lulus dari jalur parsial saja
  melebih-lebihkan bukti — integrator memutuskan per fungsi apakah
  simbolnya didaftarkan di `DT_TEST`.
- **tidak-bisa**: jalur utama mutlak butuh texture DB / render queue /
  Social Club / file handle asli yang tidak bisa direproduksi terisolasi,
  dan tidak ada jalur no-call yang bermakna. Beberapa bisa naik kelas
  bila probe §5 membuktikan callee-nya inert di test APK.

## 1. Fakta harness yang menentukan (TERAMATI dari source/adapter)

- **Tumpang-tindih wave15**: `test_wave15_hud.cpp` (belum ter-commit saat
  draft ini ditulis) sudah mendaftarkan **64 dari 65** simbol kelompok ini
  dalam driver generik empty-state (self buffer nol + vtable asli/generik,
  argumen kecil, snapshot global); satu-satunya yang dikecualikan di sana
  adalah `GameScreen::~GameScreen` (D0). Jadi proposal ini adalah
  **analisis triase/pengganti terarah** untuk hasil wave15, bukan adapter
  kedua yang didaftarkan bersamaan: simbol yang sama tidak boleh
  didaftarkan dua kali, dan kegagalan/crash generik di fungsi
  `tidak-bisa` di bawah adalah yang diprediksi, bukan regresi baru.
  Sebaliknya lulus generik empty-state pada fungsi `parsial` tidak
  membuktikan cabang utamanya.
- **Shared vs per-side**: callee yang hanya direferensikan reversed
  (tidak didefinisikan) terikat ke salinan original dan **shared** kedua
  sisi: seluruh input platform (`LIB_GamepadState`, `OS_GamepadAxis`,
  `LIB_KeyboardIsDown`, `OS_GetDeviceInfo`, `LIB_PointerGetButton/
  Coordinates`, `OS_PointerGetType`, `Back/Left/Right/Up/DownPressed`),
  render (`RwRenderStateSet`, `RwIm2DRenderPrimitive_BUGFIX`,
  `DefinedState2d`), texture DB (`TextureDatabaseRuntime::*`),
  `OS_TimeAccurate/OS_TimeMS`, `OS_SystemChip/Form/Device`,
  `OS_ScreenGetWidth/Height`, `Menu_IsPlayingGame/Menu_Switch*`,
  `NeedsAmazonDownload`, `EnterSocialCLub`. Di test APK tidak ada
  gamepad/keyboard/sentuhan/game yang berjalan, jadi semua itu
  mengembalikan keadaan no-input/no-game yang sama untuk kedua sisi —
  deterministik, tetapi cabang "pressed/playing" tidak terjangkau.
  Global yang **didefinisikan** reversed punya salinan `rev_` per-side
  dan harus di-seed identik: `MobileSettings::settings` (37×0x28) +
  `loaded`, `CHID::m_pInstance[4]` + `currentInstanceIndex`,
  `CCheat::m_bShowMappings`, `CHIDJoystick::m_bInstanceEverCreated`,
  `RsGlobal` (lebar +8, tinggi +0xC), `CTouchInterface`/`CWidget`
  statics (pola `resolveWG`), `CTheScripts::pActiveScripts`,
  `AudioEngine`/`AEAudioHardware` (buffer beat-info).
- **`gMobileMenu` dua nama**: original plain `gMobileMenu`, reversed
  mendefinisikan mangled `_Z11gMobileMenu` (komentar di
  `test_hud_core2.cpp:1986`). `pairData(c,"gMobileMenu",…)` mengambil
  plain di original dan `rev_gMobileMenu` di reversed (mungkin stub
  `.comm` dari `gen_stubs.py`, bukan objek reversed yang sebenarnya);
  yang dibaca kode reversed adalah `rev__Z11gMobileMenu`. Adapter wajib
  seed **ketiganya** (plain, `rev_gMobileMenu`, `rev__Z11gMobileMenu`)
  dan membandingkan plain vs mangled, seperti pola radar yang ada.
  Hal yang sama berlaku untuk global plain lain yang dibaca TU ini:
  `lastDevice`, `mapModeOpacity`, `skipFrame`, `maVertices`,
  `hasTouchScreen`, `RQCaps[16]`, `TheText`, `AudioEngine` — seed ulang
  sebelum tiap sisi + snapshot di antara sisi bila ditulis.
- **`rand()` libc shared**: `srand(seed)` sebelum tiap sisi (pola
  `test_hud_weapons`) untuk `GetRandomBGCoords`/`Initialize`/
  `MobileMenu::Update` (RandomiseBG) — deterministik penuh.
- **Texture DB adalah tembok utama kelompok ini**: ctor yang memanggil
  `SetTexture("…hardcoded…")`/`SetFillSprite("sprint",…)`/
  `LoadTextureDB`/`GetTexture` lalu men-deref `tex->refCount` tidak
  punya jalur null yang aman (nama null hanya aman bila diteruskan ke
  base ctor, seperti ctor widget lain yang sudah verified).
  `test_hud_core2` sudah menetapkan presedennya: Sprint/RhythmSelect/
  RegionMove ctor = kind `S` seeded-only, `CWidgetButtonAttack::Update`
  dikecualikan (forced texture), RhythmSelect Update/Draw dikecualikan
  (audio beat state).

## 2. Klasifikasi per fungsi

### CHIDJoystick (12) — bisa 6, parsial 6

Objek 0x28: `m_Mappings` OSArray di +0x08 (alloc +0x08, entries +0x0C,
data +0x10; entri stride 0x14: buttonID +0x00, mapping +0x04,
bAnalogPressed +0x08, bAnalogReleased +0x09, fLastAnalogValue +0x0C,
fLastReleaseTime +0x10), `m_Sprite` +0x18 (texture ptr di +0x18),
`m_bContextButtonActive` +0x20. Builder adapter: isi entri langsung +
alloc/data palsu per-side (atau lewat `AddMapping` kedua sisi), seed
`currentInstanceIndex=0`, `m_bShowMappings` kedua sisi.

| Fungsi | Kelas | Alasan / kebutuhan state |
|---|---|---|
| ctor `0x34737C` | bisa | `name=nullptr`: sprite ctor, mappings kosong, `m_bInstanceEverCreated=true` (seed false dulu, bandingkan), context=false. `name` non-null = `LoadTextureDB`+`SetTexture` — dikecualikan. |
| `AddMapping` `0x347D54` | bisa | Murni OSArray growth `(needed*4)/3+3`; sweep 0..130 entri, bandingkan alloc/entries/isi, mask pointer data. |
| `InternalReplaces` `0x347568` | bisa | Sweep mapping 0..108 × `m_bShowMappings` 0/1 × mappings seeded; daftar pengecualian tetap + fallback `InternalImplements`. |
| `InternalUpdate` `0x347B84` | bisa | Kosong (4 byte). |
| `InternalIsDoubleTapped` `0x3476FC` | bisa | Digital: no-device = released, seed `fLastReleaseTime` relatif jam shared (baca `OS_TimeAccurate` original di adapter dulu: `now`, `now-0.1`, `now-1`); analog: `fLastAnalogValue>0.5` + axis 0. Kedua hasil true/false terjangkau. |
| `InternalGetHelpSprite` `0x3474D0` | bisa | Fake vtable slot 21 `FindUVsFromMapping` perekam yang mengembalikan CRect diketahui (sret): bandingkan `*pos=(left,bottom)`, `*size=(right,top)`, return `this+0x18`, dan argumen rekaman; pos/size null juga. Atau objek Xbox360Standard asli. |
| `InternalDrawHelpIcon` `0x3473FC` | parsial | Hanya jalur texture null (early-out). Texture non-null → `CSprite2d::Draw` render shared, tidak teramati. |
| `InternalCacheAnalogValues` `0x3475AC` | parsial | No-device: digital released menulis `fLastReleaseTime=now` (bandingkan dalam jendela waktu, bukan bitwise), analog axis 0: crossing turun terjangkau, crossing naik (`axis>0.5`) tidak. Flag pressed/released + `fLastAnalogValue=0` teramati. |
| `InternalIsJustPressed` `0x347818` | parsial | Analog: flag seeded menentukan (termasuk first-match-false). Digital state==2 tidak terjangkau tanpa gamepad. |
| `InternalIsPressed` `0x3478D0` | parsial | Semua jalur false + `*value` 0 (analog axis 0, digital state 0, fallback F1 up; `OS_GetDeviceInfo(1)` apa pun hasilnya tetap false). Cabang pressed + context-button-true tidak terjangkau. |
| `InternalIsReleased` `0x347A78` | parsial | Analog flag + digital released=true terjangkau; digital not-released dan fallback context-clear tidak. |
| `InternalIsReleasedPositive` `0x347C10` | parsial | `fLastAnalogValue>0.5` + axis 0 → true; ≤0.5/digital/no-match → false. Cabang `fabs(axis)>=0.5` tidak terjangkau. |

### CHIDJoystickXbox360Standard (3 baris) — bisa 3

| Fungsi | Kelas | Alasan / kebutuhan state |
|---|---|---|
| ctor C1/C2 `0x34BA00` | bisa | `name=nullptr` lalu tepat 100 `AddMapping` (digital 0..13, analog 64..69, duplikat disengaja): bandingkan seluruh isi mappings + alloc growth + vtable-mask. Ini sekaligus bukti urutan mapping. |
| `FindUVsFromMapping` `0x34C06C` | bisa | Murni: seed mappings sembarang (duplikat last-wins, button 14..63/>69/negatif tidak mengubah sel, no-match sel (0,0)) × nama null/substring `widget_ped_move_*`/`widget_vehicle_steer_*` × negated 0/1; bandingkan CRect eksak (sel 0.125f). |

### MobileMenu (27) — bisa 4, parsial 12, tidak-bisa 11

Objek 0xD0: bgUVSize +0x00, bgTarget/Cur/StartCoords +0x08/+0x10/+0x18,
screenStack +0x20 (alloc/entries/data +0x20/+0x24/+0x28),
pendingScreen +0x30, texture +0x38..+0x60, pointerMode +0x8E,
isMouse +0x8F, pointerCoords[4] +0x90, pointerState[4] +0xB0,
pointerPress[4] +0xC0. Fake `MenuScreen`: buffer heap 0x18+ dengan
vtable perekam urutan slot DWARF (`~D1,~D0,Update,Render,GainedFocus,
SetPreviousScreen,IsFlowScreen,IsPauseScreen,IsSaveLoadDeleteScreen,
OnBack,DrawBack,IsFlow`), opacity +0x10, hasBack +0x14; log panggilan
per sisi dibandingkan sebagai indeks screen, bukan pointer. D0 palsu
membebaskan heap-nya sendiri agar `delete` di ProcessPending/
RemoveTopScreen aman.

| Fungsi | Kelas | Alasan / kebutuhan state |
|---|---|---|
| `AddScreen` `0x3545F8` | bisa | Fake screen: non-immediate → pending; immediate → push + `GainedFocus` terekam; pending lama → `ProcessPending` dulu. Bandingkan stack/pending/log. |
| `ProcessPending` `0x356920` | bisa | Dua cabang: pending == stack[n-2] (pop+delete top, focus baru) dan push biasa (+pointerMode dimatikan). Fake vtable cukup. |
| `Initialize` `0x355B74` | bisa | Seed `RsGlobal` kedua sisi (termasuk tinggi 0 → ditulis 2436×1125), srand-sync; bandingkan bgUVSize/Cur/Start/Target (target selalu (0,0), quirk). |
| `GetRandomBGCoords` `0x355D38` | bisa | srand-sync + seed bgUVSize (termasuk >1, negatif, NaN); bandingkan Vec2 eksak. |
| `RemoveTopScreen` `0x354738` | parsial | Cabang aman: kosong, `onlyTop` dengan sisa stack, non-onlyTop dengan entries≠1 (pending=stack[n-2]), `keepIfEmpty=true`. Cabang terakhir-kosong+keep=false menjalankan ekor `Exit()` inline → `Unload()` texture DB: dikecualikan. |
| `PopAllScreens` `0x356A40` | parsial | Hanya stack kosong yang aman; ≥1 screen berakhir di ekor Exit/Unload yang sama. |
| `UpdateDownload` `0x352E04` | parsial | pending≠null early-return dan `finished=false` menulis progress di `screenStack[0]+0x60` (fake screen buffer ≥0x68) teramati penuh. `finished=true` membangun MainMenuScreen asli (FlowScreen ctor + AddAllItems): dikecualikan. |
| `DrawQuad` ×2 `0x35491C/0x354CA4` | parsial | Isi vertex `maVertices[0..3]` teramati via snapshot-reseed di antara sisi; `RwRenderStateSet`+`RwIm2DRenderPrimitive_BUGFIX` shared render tidak teramati (dan inert-nya belum terbukti, §5). |
| `DrawSprite` ×3 `0x354DA4/0x354EC4/0x355144` | parsial | Sama, plus fake `RwTexture` dengan `raster` ptr seeded (hanya dibaca untuk render-state). Vertex/UV/warna teramati, submit tidak. |
| `PrepareToRender` `0x356818` | parsial | State `CFont` per-side (alphaFade/background/wrapx/orientation/centre/proportional) + `CSprite2d::InitPerFrame` teramati; `DefinedState2d`+8×`RwRenderStateSet` shared tidak. Seed `RsGlobal`. |
| `Render` `0x355DFC` | parsial | Hanya gate stack kosong + pending null (early-return). Terisi butuh bgTex asli, PrepareToRender, top->Render, font buffer, adjustable-HUD: tidak terisolasi. |
| `Update` `0x356A7C` | parsial | Kaya tapi terbatas: stack kosong (escape tidak ditekan), dan terisi dengan dt=0 deterministik (lastTime statik awal 0 → delta>0.1 → dt=0; hati-hati panggilan kedua dalam case yang sama), pointer shared nol, fake top (Update/IsFlow terekam), pending opacity, bg pan/clamp, srand-sync untuk RandomiseBG, `mapModeOpacity` decay, adjustable-HUD null. Cabang map-mode butuh `Menu_IsPlayingGame(true)` + HID released: tidak terjangkau. Seed ketiga salinan gMobileMenu + `lastDevice`/`mapModeOpacity`/`skipFrame`. |
| `Unload` `0x3574EC` | parsial | Jalur texture semua null: hanya `GetDatabase("menu")`+Unregister+UpdateStreaming+`CTimer::EndUserPause` shared. Naik/turun kelas tergantung probe inert §5; texture non-null = `RwTextureDestroy` asli, dikecualikan. |
| `Load` `0x35729C` | tidak-bisa | `GetTexture`×6 lalu `tex->refCount++` tanpa cek null: tanpa texture DB menu = crash/UB. |
| `Exit` `0x357224` | tidak-bisa | Selalu `Unload()` dulu (texture DB) + delete semua screen + `Menu_SwitchOffToGame`. Tidak ada jalur aman kecuali probe §5 membuktikan Unload-null inert, maka naik parsial (stack kosong/fake). |
| `InitForTitle/Download/SignedOut/Pause/Save/Retry/Nag`, `LoadFailed`, `SaveFailed` (9) | tidak-bisa | Semuanya memanggil `Load()` (Nag sesudah cek Amazon shared yang di perangkat non-Amazon false) lalu membangun screen asli (MainMenu/Download/CharSelect/YesNo/Ok + AddItem + `Menu_PopulateSaves`/`CachePlayerControls`/audio/cutscene). Tidak terisolasi. |

### SelectScreen (7) — parsial 6, tidak-bisa 1

Objek 0x48: titleTag +0x18, items OSArray +0x20, selected OSArray<float>
+0x30, selectedItem +0x40, renderLastAtBottom +0x44, opacity +0x10,
hasBack +0x14. Fake item: vtable perekam `MenuSelection`
(`~D1,~D0,Render,GetTextPercent,GetColor,GetTitle,HandleInput,
SetDefault,Deselected`), tag +0x08; ActionSelection OnSelect +0x10/
data +0x18; SettingSelection forSetting +0x10, curMoveReq +0x14,
sliderX1/X2 +0x18/+0x1C, sliding +0x20. Seed `MobileSettings::settings`
kedua sisi, ketiga gMobileMenu (pointerMode/Coords/State),
`lastDevice` (reseed tiap sisi), `RsGlobal`, `TheText` kosong.

| Fungsi | Kelas | Alasan / kebutuhan state |
|---|---|---|
| `Update` `0x35BA38` | parsial | Hover pointer terjangkau penuh (seed pointerCoords/state, item fake Deselected/HandleInput terekam, quirk pointerState 0→1, selected decay/clamp, opacity, renderLastAtBottom, scissor nol). Navigasi Back/Down/Up shared no-input: cabang loop/clamp selectedItem tidak terjangkau. ReportEvent → audio shared, tidak teramati. |
| `Render` `0x35BF40` | parsial | Item fake Render terekam + highlight quad vertex snapshot + hasBack/DrawBack fake; tetapi `CTextGet`/`DrawTextDirect`/`RenderFontBuffer`/`CWidget::SetScissor` shared font/render. Inert-nya probe §5. |
| `MenuSelection::Render` `0x3612CC` | parsial | Hanya `DrawTextDirect` shared; yang teramati hanya argumen turunan GetTextPercent/GetTitle/GetColor bila fake vtable-nya perekam — teks yang digambar tidak. |
| `SettingSelection::Render` `0x361C3C` | parsial | sliderX1/X2 tertulis teramati (type=1), cabang type=0/1/lain terjangkau via seed settings; DrawSlider/DrawTextDirect shared tidak teramati. |
| `ActionSelection::HandleInput` `0x361BA8` | parsial | Jalur pointer: pointerState≠0 return, =0 → OnSelect perekam(screen,data) teramati. Jalur HID `Implements(0x40)&&IsReleased(0x40)` tidak terjangkau (instance null). |
| `SettingSelection::HandleInput` `0x361E70` | parsial | Hampir bisa: type=0 increment+wrap via pointerState=0, type=1 loop curMoveReq seeded melewati ±1, slider pointer (coords/state/sliding/Deselected), apply-switch untuk setting aman (hindari TouchLayout/SFX/Music/DefaultStation/HRTF yang menyentuh audio/layout shared, atau terima sebagai efek tak teramati). Left/Right/HID tidak terjangkau. |
| `OnSocialClub` `0x3634FC` | tidak-bisa | `AddMenuStat`+`SetAndroidPaused(1)`+`SigningOutfromApp=true`+`EnterSocialCLub` shared: efek samping sesi/aplikasi, tidak teramati dan tidak aman diulang. |

### GameScreen (2) — parsial 1, tidak-bisa 1

| Fungsi | Kelas | Alasan / kebutuhan state |
|---|---|---|
| ctor `0x36334C` | tidak-bisa | `CharSelectScreen` ctor memanggil `GetCharTex()` texture DB dalam loop `while (newCharTex == curCharTex)`: tanpa DB keduanya null = **loop tak berujung** (timeout, bukan sekadar crash). Item yang ditambah (4 Setting + MOB_SCI bila `hasTouchScreen` + MOB_RTD) tidak pernah terjangkau. |
| D0 `0x36353C` | parsial | Heap copy seeded (items kosong, arrowTex null): `SelectScreen::~SelectScreen`+operator delete aman, bandingkan tidak-crash + global tak berubah; terisi item fake D0 perekam juga bisa. Objek terhapus tidak bisa dibandingkan sesudahnya. Ini satu-satunya simbol kelompok ini yang tidak didaftarkan wave15. |

### MobileSettings (5) — bisa 2, parsial 3

`settings[37]` stride 0x28 (name +0x00, values +0x08, value +0x10,
defaultValue +0x14, min +0x18, max +0x1C, visible +0x20, pad21 +0x21,
type +0x24) + `loaded` per-side; `setupValues/defaultName/defaultValues`
per-side dengan pointer berbeda — normalisasi name/values ke isi string /
indeks array, jangan bandingkan pointer mentah. Seed pola penuh dulu
agar pad21 yang tidak pernah ditulis ikut terbanding.

| Fungsi | Kelas | Alasan / kebutuhan state |
|---|---|---|
| `GetMaxResWidth` `0x36AC24` | bisa | Tail-call `OS_ScreenGetWidth` shared; kedua sisi harus sama persis. |
| `SetRendererDefaults` `0x36AC88` | bisa | Seed `RQCaps[4/5/14]` shared (reseed+restore) × `loaded` 0/1 × settings pola: cabang slow-GPU/ATC/PVR + salin default→value terjangkau; hanya pengecualian chip AmazonFire yang tergantung perangkat. |
| `Initialize` `0x36A984` | parsial | Hanya cabang chip perangkat uji yang terjangkau (`OS_SystemChip/Form/Device/ScreenGetWidth` shared tetap); 10+ cabang chip lain + rescale Tegra tidak. Isi settings ternormalisasi terbanding penuh untuk cabang itu. |
| `SaveToFile` `0x36AC28` | parsial | Handle 0: `CFileMgr::Write` shared gagal inert (belum terbukti, §5), settings tak berubah. Bukti isi file (count 37 + 37 int32) butuh handle file asli: `Ctx` tidak membawa path sandbox, dan semantik `u_native` handle belum diprobe. |
| `LoadFromFile` `0x36AD40` | parsial | Handle 0: `loaded=true` teramati per-side, count tetap 0 bila `OS_FileRead` gagal inert (probe §5). Jalur baca nilai/forceDefault/overrun count>37 butuh file asli; count>37 jangan diuji (overrun settings). |

### Widget sisa (9 baris) — parsial 2, tidak-bisa 7

| Fungsi | Kelas | Alasan / kebutuhan state |
|---|---|---|
| `CWidgetRegionRhythmSelect::Update` `0x382C50` | parsial | Objek seeded via base `CWidgetButton(nullptr,…)` + tail 0xC4..0x110 di-seed. `GetBeatInfo` shared selalu mengosongkan beat-info (tanpa decoder): hanya jalur no-beat — script `lowgame`/`bdisply` di `pActiveScripts` (nama +0x10) menyalakan `bRhythm`, pointer button shared 0 → `nCurrDir=-1`. Scoring/arah beat/`SetTexture` arah tidak terjangkau. Statik `nBeatTime/bScore/nLastBeatNumber/bAnchorSet` per-side tidak bisa di-seed by-name: urutan panggilan dalam case harus identik kedua sisi. |
| `CWidgetRegionRhythmSelect::Draw` `0x38333C` | parsial | `bRhythm=false` early-return; `true` dengan sprite texture null: `m_Color.a=255` teramati, `CSprite2d::Draw` null-texture + pointer 0 melewati DrawRotated. Gambar asli tidak teramati. |
| `CWidgetRegionRhythmSelect` ctor C1/C2 `0x382B08` | tidak-bisa | `SetTexture("cring")` + 3×`SetTexture("up")` hardcoded texture DB, tanpa gate null. |
| `CWidgetButtonSprint` ctor C1/C2 `0x3761B4` | tidak-bisa | Base null aman, lalu `SetFillSprite("sprint",0.12,0.88)` hardcoded. (Update/IsDoubleTapped/DrawHelpIcon-nya sudah verified lewat objek seeded.) |
| `CWidgetRegionMove` ctor C1/C2 `0x381EA0` | tidak-bisa | `SetTexture(m_SpriteIndicator,"hud_analognub",true)` force-load. (Seluruh method lain sudah verified seeded.) |
| `CWidgetButtonAttack::Update` `0x374488` | tidak-bisa | `SetTexture(m_Sprite, GetTextureName(), force=true)` tiap frame — "shoot" pun tetap load texture DB; cabang jetpack/keyboard juga butuh ped+input type. |

## 3. Strategi adapter (bila integrator mengganti/menambah wave15)

Satu file terarah, mis. `test_hud_mobilemenu.cpp`, group `hud4`, case
≤8 simbol dan per-entri untuk yang berisiko (preseden wave5+), urutan
risiko naik: HID murni → MobileSettings → stack MobileMenu → SelectScreen
pointer → Draw/Render parsial terakhir. Fixture bersama:

1. **Fake vtable perekam** (MenuScreen, MenuSelection, CHIDJoystick
   slot 21): tabel statik adapter `{0,0,slot0,…}`, vptr = `&table[2]`;
   tiap slot mencatat (indeks objek, slot, argumen skalar) ke log global
   adapter; reset log sebelum tiap sisi, bandingkan log persis.
   Return fake harus meniru kontrak: `IsFlow/IsPauseScreen/...` dari
   field seed di buffer objek, `GetTextPercent/GetColor/GetTitle`
   nilai seed, `FindUVsFromMapping` CRect seed lewat sret.
2. **Builder objek seeded**: pola `fillPattern` identik → ctor base asli
   bila aman (widget/HID null-name) atau seed manual field per offset
   di §2; `expectObj` mask vtable + pointer array (stack/mappings/items
   data) lalu bandingkan isi array terpisah; heap copy untuk D0/delete.
3. **Snapshot-reseed global shared**: `lastDevice`, `mapModeOpacity`,
   `skipFrame`, `maVertices[8]` (vertex 0x20? — pakai ukuran
   `RwOpenGLVertex` dari Sprite2d.h), `RQCaps[4/5/14]`, `hasTouchScreen`,
   `SigningOutfromApp` (jangan disentuh: OnSocialClub tidak diuji).
   Seed ulang sebelum sisi reversed, snapshot sesudah tiap sisi,
   restore di akhir case agar case lain tidak tercemar.
4. **Seed per-side**: ketiga salinan gMobileMenu, `RsGlobal`,
   `MobileSettings::settings+loaded` (normalisasi pointer name/values),
   CHID statics, `CCheat::m_bShowMappings`, `pActiveScripts` (buffer
   nama script bersama), `AudioEngine` beat-info (dikosongkan callee),
   `CTouchInterface/CWidget` statics via pola `resolveWG/seedWG`,
   `TheText` kosong, `CFont` statics untuk PrepareToRender.
5. **Input**: terima keadaan no-input sebagai fixture; jangan berpura-pura
   menginjeksi gamepad/touch. Yang bisa divariasikan hanya state cache
   di objek (flag analog, fLastAnalogValue, pointerCoords/State di
   gMobileMenu, curMoveReq, sliding) — di situlah cabang parsial hidup.
6. **Waktu/rand**: srand-sync; untuk `fLastReleaseTime`/dt bandingkan
   jendela/kelas hasil, bukan bitwise; `MobileMenu::Update` hanya
   panggilan pertama per case (dt=0) atau terima dt kecil tak tentu
   dengan toleransi float framework.

Usulan pemecahan case (simbol `bisa` + `parsial` terpilih saja;
`tidak-bisa` tidak didaftarkan):

- `hud4_joystick_pure`: CHIDJoystick ctor/AddMapping/Replaces/Update/
  DoubleTapped/GetHelpSprite + Xbox ctor C1/C2/FindUVs (9 → pecah 2 case).
- `hud4_joystick_noinput`: CacheAnalog/JustPressed/Pressed/Released/
  ReleasedPositive/DrawHelpIcon-null (6, parsial).
- `hud4_mobilesettings`: Initialize/GetMaxResWidth/SetRendererDefaults
  (+Save/Load handle-0 hanya bila probe §5 inert) (3–5).
- `hud4_menumenu_stack`: AddScreen/ProcessPending/RemoveTopScreen-aman/
  UpdateDownload-progress/Initialize/GetRandomBGCoords (6).
- `hud4_menumenu_draw`: DrawQuad×2/DrawSprite×3/PrepareToRender/
  Render-kosong/Update-dt0 (8, parsial, terakhir).
- `hud4_select_pointer`: SelectScreen Update/Render/MenuSelection::Render/
  SettingSelection::Render/Action::HandleInput/Setting::HandleInput (6, parsial).
- `hud4_widget_sisa`: RhythmSelect Update/Draw + GameScreen D0 (3, parsial).

## 4. Kebutuhan state ringkas

- **Input device**: tidak ada yang bisa diinjeksi; semua cabang
  pressed/axis/touch/keyboard/escape adalah no-input tetap. State cache
  di objek/gMobileMenu adalah satu-satunya tuas.
- **Render**: tidak ada GL/font/texture DB; yang teramati hanya isi
  vertex buffer, state CFont, dan tulisan field sebelum submit.
  Fake `RwTexture` cukup berisi `raster` pointer seed.
- **Game/audio/script**: ped null, `Menu_IsPlayingGame` false,
  beat-info kosong, script hanya nama di `pActiveScripts`.
- **File**: tidak ada path/handle; Save/Load MobileSettings mentok di
  handle 0 sampai semantik `u_native` diprobe.

## 5. Probe yang menentukan naik/turun kelas

Jalankan sebagai case terpisah per simbol (fork-per-case sudah
mengisolasi crash) sebelum mendaftarkan simbol parsialnya:

1. `MobileMenu::Unload`/`Exit` stack kosong texture null — bila
   `GetDatabase("menu")`/Unregister/UpdateStreaming inert, Exit naik
   parsial dan PopAllScreens/RemoveTopScreen cabang terakhir ikut aman.
2. `DrawQuad` satu panggilan — bila `RwIm2DRenderPrimitive_BUGFIX`
   inert tanpa GL, kelima DrawQuad/DrawSprite + highlight SelectScreen
   aman sebagai parsial vertex; bila crash, turun tidak-bisa.
3. `PrepareToRender` + `SelectScreen::Render` item kosong — inert-nya
   `DefinedState2d`/`DrawTextDirect`/`SetScissor`/`RenderFontBuffer`.
4. `MobileSettings::SaveToFile(0)`/`LoadFromFile(0)` — inert-nya
   `CFileMgr::Write`/`OS_FileRead` handle 0; sekalian probe apakah
   handle dari `CFileMgr::OpenFileForWriting` (ms_dirName di-seed ke
   direktori sandbox) bisa dibuat dan dibaca balik untuk bukti isi file.
5. Hasil wave15 generik untuk 64 simbol ini adalah probe gratis
   pertama: crash di fungsi `tidak-bisa` = prediksi terkonfirmasi;
   lulus di fungsi `parsial` = empty-state saja, bukan bukti cabang utama.
   `GameScreen` ctor di wave15 diprediksi timeout (loop GetCharTex).

## 6. Kenapa tidak ada `.cpp` pendamping

Adapter terarahnya jelas bentuknya (§3), tetapi mendaftarkannya sekarang
akan menduplikasi 64 simbol yang sudah didaftarkan `test_wave15_hud.cpp`
yang belum ter-commit/tertriase. Keputusan integrator: (a) biarkan
wave15 generik jadi bukti empty-state dan tambahkan case §3 hanya untuk
simbol `bisa` yang gagal/kurang bukti di sana, atau (b) ganti entri
generik kelompok ini dengan case §3. Draft ini tidak menyentuh file
bersama, ledger, source reversed, dan tidak menjalankan ADB.
