# HUD/UI kelompok 06 — draft verifikasi CRadar/MenuScreen dkk (65 fungsi)
Status: DRAFT proposal, belum dijalankan di device, tidak mengubah ledger/status. Sumber: `ledger/functions-arm64.csv` subsystem=`HUD/UI` + status efektif `ledger/status-overrides.csv` (65 fungsi `reversed`: CRadar 23, MenuScreen 14, SettingsScreen 8, CharSelectScreen 5, ControlsScreen 4, CHIDJoystickAmazon 3, CWidgetRegionSprint 3, CWidgetRadar 2, CWidgetRegionHydraulics 2, CWidgetListText 1), `source/game/HUD/{Radar,MenuScreen,SettingsScreen,CharSelectScreen,ControlsScreen,HIDJoystickAmazon,WidgetRegionSprint,WidgetRadar,WidgetRegionHydraulics,WidgetListText}.cpp`, pola `device-test/native/tests/test_hud_core2.cpp`, `test_hud_weapons.cpp`, `test_scripting.cpp`.
## Ringkasan
- **bisa-A/B: 8** — adapter curated dapat menjalankan badan fungsi secara bermakna dengan state seeded, hasil/mutasi observable, tanpa texture/font/render/file/ped live.
- **parsial: 35** — subset aman bermakna (gate/menu-mode/fake texture-widget-pool/maVertices/font-state), tetapi cabang render/live utama tidak teramati; jangan naikkan ke `verified` hanya dari subset ini tanpa keputusan koordinator yang eksplisit soal cakupan.
- **tidak-bisa: 22** — tidak ada eksekusi isolated yang aman+bermakna pada pola sekarang (texture DB tanpa gate, file IO, deref ped, render queue, atau D0 trap).
## 1. Peringatan tumpang tindih wave15 (in-flight)
`device-test/native/tests/test_wave15_hud.cpp` (untracked saat draft ini ditulis) sudah mendaftar **61/65** simbol kelompok ini (semua kecuali 4 D0: MenuScreen/SettingsScreen/ControlsScreen/CharSelectScreen) dalam adapter generik empty-state. Itu bukti parsial menurut definisi di sini: self zeroed, texture/alpha kosong, gate kosong; badan yang deref texture/ped/widget tanpa syarat akan crash per-case. Koordinator harus memilih: (a) draft curated di sini menggantikan entri wave15 untuk simbol yang sama, atau (b) mempertahankannya sebagai varian z/s terpisah. Jangan mendaftarkan simbol yang sama dua kali tanpa keputusan itu. Tiga D0 Settings/Controls/CharSelect di draft .cpp adalah tambahan baru; MenuScreen D0 tetap dikecualikan (trap).
## 2. Definisi klasifikasi
- **bisa-A/B**: seluruh badan (atau jalur sah penuhnya, mis. InitFrontEndMap mode menu, ctor Amazon name=null) jalan; return/mutasi dibandingkan exact/near-float framework.
- **parsial**: subset yang disebutkan di kolom strategi saja. Early-out trivial (widget null, stack kosong, trace kosong) sendirian **tidak** dihitung bukti; harus ada mutasi/return bermakna.
- **tidak-bisa**: crash kedua sisi / efek file / render queue bersama bukan perbandingan; tetap `reversed` dengan alasan.
## 3. Kebutuhan state bersama + prasyarat probe
- **Per-side globals di-seed identik** (pola core2): `RsGlobal` (rev punya salinan sendiri; seed width+8/height+0xC kedua sisi), `gMobileMenu` plain **dan** mangled `_Z11gMobileMenu` (rev Radar membaca yang mangled), `CTouchInterface::m_pWidgets` (radar widget slot 161), `CRadar::ms_RadarTrace/MapLegendList/MapLegendCounter/m_radarRange/vec2DRadarOrigin/m_radarRect/ArrowBlipColour`, `CWorld::Players/PlayerInFocus`, `CGame::currArea`, `CTimer::m_snTimeInMillisecondsPauseMode`, `TheCamera`, `TheText`, font RenderState. Global yang hanya direferensikan rev (HudColour, OS_*) bind ke salinan original = shared; jangan seed seolah per-side.
- **Fake texture**: buffer 0x68, raster+0x00=null, refCount+0x64 seeded. Cukup untuk DrawSprite/DrawSlider/panel CharSelect/section radar; **tidak** cukup untuk ctor yang memanggil texture DB.
- **Fake widget radar**: buffer >=0x60, rect float +0x2C/+0x30/+0x34/+0x38, alpha byte +0x58; pasang di m_pWidgets[161] kedua sisi.
- **Fake ped**: buffer >=0x710, matrix+0x18=null, pos+0x8, heading+0x14, interior byte+0x4B, in-vehicle byte+0x585 bit0, vehicle ptr+0x708; `CWorld::Players[0]` stride 0x1D8.
- **Observable render**: `CSprite2d::maVertices`/`maVertices` (8 vertex) + mutasi array caller + legend/stack/global. Yang **tidak** teramati: RwRenderStateSet, RwIm2DRenderPrimitive/Indexed, urutan draw antar-quad (quad awal tertimpa), piksel akhir.
- **Prasyarat probe (fork-per-case, satu case dulu)**: apakah RwRenderStateSet+RwIm2D aman tanpa GL context di test APK, dan apakah CFont::PrintString/RenderFontBuffer + CWidget::SetScissor aman dengan font/render-queue kosong. Adapter lama sengaja mengecualikan Draw alpha>0, SetScissor, dan ListText::Draw; sampai probe lulus, semua parsial render/font tetap parsial dan tidak boleh diklaim.
- **Statics per-TU** (flash YouAreHere/Legend, runway airstrip, gTransformSin/Cos): tidak bisa di-seed; sinkronkan via fork segar + urutan call/timer identik, atau set sin/cos lewat mode menu (sin=0, cos=1) seperti core2. `rand()` shared: srand(seed) sebelum tiap sisi bila kelak menyentuh GetCharTex.
- **D0**: hanya pada heap object seeded (operator delete); vtable sisi masing-masing; jangan delete lewat vtable MenuScreen asli (D0 trap).
## 4. Tabel 65 fungsi
### CRadar (23: bisa 1, parsial 21, tidak 1)
| Fungsi | Kelas | Alasan + kebutuhan state (texture/map/render) | Strategi adapter |
|---|---|---|---|
| `CRadar::LoadTextures()` 0x523480 | tidak-bisa | CTxdStore "hud" + 64 `RadarBlipSprites[].SetTexture` + `circleTex` "target256": TXD/texture DB live, tanpa gate. | Jangan adapter isolated; butuh fixture TXD hud terisi (di luar pola sekarang). |
| `CRadar::DrawMap()` 0x523578 | parsial | Gate aman: menu-mode (byte gMobileMenu+0x8C=1, sin/cos cache), vehicle null/remote, `currArea!=0` menghindari DrawRadarMap + deref ped. Observable `m_radarRange`+`vec2DRadarOrigin`. Cabang vehicle speed/plane + draw map tidak teramati. | Seed gMobileMenu (plain+mangled), CWorld::Players/PlayerInFocus, RadarZoomValue, currArea; sweep zoom/remote/coop-null. Upgrade: fixture vehicle. |
| `CRadar::DrawRadarMap()` 0x5239C8 | parsial | Berat: DrawRadarMask (render) + StreamRadarSections (load/destroy texture) + 9x DrawRadarSection + gang overlay. Hanya aman bila 3x3 section texture fake non-null (stream no-op), gang inactive, vehicle null. | Prasyarat probe render (lihat §3) + fake `gRadarTextures[144]`; bandingkan m_radarRect+maVertices. Transisi streaming nyata tidak teruji. |
| `CRadar::InitFrontEndMap()` 0x523D34 | bisa-A/B | Mode menu adalah jalur sahnya (SetMapCentreToPlayerCoords menyetel byte menu dulu): CalculateCachedSinCos tanpa kamera; sisanya reset origin/range/legend/ArrowBlipColour, semua observable. | Seed byte menu=1 di kedua salinan gMobileMenu + pattern global CRadar; bandingkan exact; probe sin/cos via transform terverifikasi. Draft .cpp. |
| `CRadar::DrawBlips(float)` 0x523EA8 | parsial | Trace kosong/non-tracking + widget null + menu-mode: SetupAirstripBlips no-op, north sprite dilewati, waypoint kosong, DrawYouAreHereSprite menambah legend. Blip terisi = render sprite/trace. | Seed ms_RadarTrace (tracking off/display off), legend, timer pause, fake ped untuk heading; bandingkan legend/airstrip state. Populated = parsial lanjutan. |
| `CRadar::SetupAirstripBlips()` 0x524654 | parsial | Vehicle null: cabang airstrip_blip -1→0, 0 return, id valid→clear trace, semua observable. Cabang plane (nearest airstrip, alloc blip) butuh fixture vehicle+matrix. | Seed airstrip_blip/location + trace; sweep 3 keadaan null-vehicle. Plane: fixture vehicle type=4. |
| `CRadar::DrawRadarSprite(unsigned short, float, float, unsigned char)` 0x524B6C | parsial | Widget radar fake (m_pWidgets[161], rect+0x2C..0x38, alpha+0x58) + sprite textureless: maVertices + legend dedupe (menu) observable; `currArea!=0`+mask sprite menghindari deref ped. Render call sendiri tidak teramati. | Fake widget, sprite<64, sweep allowed-mask/menu/non-menu; snapshot maVertices+legend. Widget null = early-out trivial, jangan jadikan bukti tunggal. |
| `CRadar::DrawCoordBlip(int, unsigned char, int, float)` 0x524E04 | parsial | Trace seeded: gate contact/mission, sprite-vs-bDrawBlip, display flag, short-range, revealed; jalur penuh menu-mode ke DrawRadarSprite/ShowRadarTraceWithHeight+legend. Warna via HudColour shared. | Seed trace 0x30 (flags@0x29), origin/range, menu centre/scale, widget fake; bandingkan legend+maVertices+trace (marker scale). |
| `CRadar::DrawEntityBlip(int, unsigned char, int, float)` 0x5252C0 | parsial | Type default→return; pool car/char/object bisa fake pool {base,flags} stride 0xC68/0x9C8/0x220 + entity buffer. Searchlight/pickup/airstrip/zoom-object fixture lebih berat (array script/pickup, statics runway). | Mulai gate+fake-pool entity; bandingkan legend/maVertices. Airstrip/searchlight/pickup = tahap 2. |
| `CRadar::DrawYouAreHereSprite(float, float)` 0x5262A0 | parsial | Statics LastFlash/ToDisplayPlayer per-TU tidak bisa di-seed, hanya disinkronkan via urutan call+timer pause; draw butuh fake ped (heading, deref tanpa null-check) + widget fake. Legend append unconditional observable. | Fork segar, urutan timer menaik identik kedua sisi (501/201ms), fake ped Players[0], widget fake; bandingkan legend+maVertices. |
| `CRadar::DrawRotatingRadarSprite(CSprite2d*, float, float, float, float, CRGBA)` 0x5263B8 | parsial | Widget fake + CSprite2d fake textureless: sudut/pojok quad masuk maVertices observable; MenuClamp menu-mode ikut teruji. Render call tidak teramati. | Sweep angle/size/colour, menu on/off; snapshot maVertices. Widget null early-out saja tidak cukup. |
| `CRadar::ShowRadarMarker(CVector, unsigned int, float)` 0x5266D4 | parsial | Lemah: satu-satunya efek 4x ScriptDebugLine3D yang stub kosong; hanya baca sumbu TheCamera+0x970/0x990. A/B lulus trivial, tidak membuktikan argumen segmen. | Jangan klaim verified dari ini saja; perlu call-capture (tidak ada di pola sekarang) atau terima sebagai parsial-lemah. |
| `CRadar::ShowRadarTraceWithHeight(float, float, unsigned int, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char)` 0x5268B8 | parsial | Widget fake: height 0/1/2 polygon/rect + faktor alpha widget masuk maVertices; height lain no-draw. Widget null return sesudah 2 render-state. | Sweep height/scale/alpha, menu clamp; snapshot maVertices. |
| `CRadar::DrawLegend(int, int, int)` 0x526E78 | parsial | code>=0: sprite textureless ke maVertices. code<0: statics flash per-TU (urutan call+timer), ArrowBlipColour seeded, polygon/rect. | Sweep code -5..63, timer sequence 600ms; snapshot maVertices. |
| `CRadar::SetMapCentreToPlayerCoords()` 0x5271D4 | parsial | Ped null return; fake ped (Players[0], matrix null, pos+0x8, flag+0x585) + hide/off-map flags: centre menu + InitFrontEndMap observable. GetPositionRelativeToOutsideWorld ikut jalan. | Fake ped 0x710, seed menu scale, sweep HideAllFrontEndMapBlips/bPlayerIsOffTheMap; bandingkan gMobileMenu+0x7C/0x80 + global radar. |
| `CRadar::Draw3dMarkers()` 0x5272DC | parsial | Trace kosong/display-off/contact-gate aman; penempatan marker observable di C3dMarkers::m_aMarkerArray tapi PlaceMarkerCone/Set fixture berat (kamera, pool, colmodel, roof line-of-sight). | Mulai gate kosong; tahap 2 contact+fake ped, lalu car/char/object fake pool. Jangan klaim dari kosong saja. |
| `CRadar::ShowRadarTrace(float, float, unsigned int, unsigned char, unsigned char, unsigned char, unsigned char)` 0x527FEC | parsial | DrawRect hitam lalu warna: maVertices akhir hanya rect dalam (luar tertimpa); MenuClamp teruji. Render call tidak teramati. | Sweep scale/alpha/menu; snapshot maVertices. |
| `CRadar::StreamRadarSections(int, int)` 0x528340 | parsial | Lemah: hanya konfigurasi no-op aman (dalam 3x3 fake non-null, luar null). Transisi nyata = LoadSectionTexture (DB "gta3", refCount deref) / RwTextureDestroy(fake) tidak aman. | Snapshot array gRadarTextures pada konfigurasi no-op + pusat di tepi; jangan klaim transisi streaming. |
| `CRadar::DrawRadarSection(int, int, int)` 0x528A44 | parsial | Out-of-bounds/off-map: warna polos tanpa texture; dalam batas: fake texture raster null. Clip poly + UV + maVertices observable; count=0 early-out. | Seed origin/range/sin-cos menu, widget/menu transform, fake texture; sweep x/y/alpha/off-map. |
| `CRadar::DrawRadarSectionMap(int, int, CRect, float)` 0x528DB4 | parsial | OOB/texture null early-out; fake texture: SetVertices rect+alpha ke maVertices. | Sweep rect/alpha incl. >1/<0; snapshot maVertices. |
| `CRadar::DrawAreaOnRadar(CRect const&, CRGBA const&, bool)` 0x528EC4 | parsial | flag=false di luar m_radarRect early-out; clip+screen quad observable. Hindari menu-mode: UV uninitialised di original (rev zero-init, BELUM TERBUKTI sama). | Non-menu + widget fake, seed m_radarRect/origin/range; sweep rect dalam/sebagian/luar. |
| `CRadar::DrawRadarGangOverlay(bool)` 0x5291BC | parsial | GangWars inactive / 0 zone / info gate: early-out berlapis. Aktif penuh butuh NavigationZoneArray+ZoneInfoArray fake + CanPlayerStartAGangWarHere + DrawAreaOnRadar. | Mulai gate; tahap 2 fake zone/info gangType 1/2 + timer pulse. |
| `CRadar::DrawRadarMask()` 0x5293F8 | parsial | Menu-mode transform: mask vertices akhir (fan sudut) di maVertices observable; 10 render-state + indexed primitive tidak teramati. Non-menu widget null = titik stale/uninit, hindari. | Menu centre/scale seeded; snapshot maVertices; prasyarat probe render. |

### MenuScreen (14: bisa 0, parsial 12, tidak 2)
| Fungsi | Kelas | Alasan + kebutuhan state (texture/map/render) | Strategi adapter |
|---|---|---|---|
| `MenuScreen::MenuScreen(bool)` 0x35387C | tidak-bisa | `TextureDatabaseGetTexture("menu_selector")` lalu `arrowTex->refCount++` tanpa null-check: DB kosong crash kedua sisi. | Butuh fixture texture DB berisi menu_selector; pola seeded-object yang ada tidak menolong ctor ini. |
| `MenuScreen::~MenuScreen()` 0x35390C | tidak-bisa | D0 ukuran 4 byte = `brk #1` trap di original (abstract); rev mengemit D0 normal. Memanggil orig = crash case, bukan perbandingan. D1/D2 sudah verified terpisah. | Jangan adapter; tetap reversed dengan alasan trap (preseden CWidget::D0). |
| `MenuScreen::DrawBack(bool)` 0x3539BC | parsial | Berat: CTextGet + DrawTextDirect alpha 255 (PrintString) + CHID Implements/GetInputType + arrowTex/help sprite + pointer hover state gMobileMenu. | Fake arrowTex, seed pointerMode/coords/state, IsDownloadBack, map-mode flags; prasyarat probe font/render. Snapshot maVertices+font state. |
| `MenuScreen::DrawText(char const*, TextAlign, int, CRGBA, bool, CVector2D, CVector2D, bool)` 0x35417C | parsial | Wrapper CTextGet(tag)+DrawTextDirect; TheText kosong = tag miss. Return CVector2D + font state observable; PrintString hanya bila colour.a!=0. | Seed RsGlobal per sisi, opacity, tag miss; sweep align/font/alpha 0 vs >0 (alpha>0 prasyarat probe font). |
| `MenuScreen::DrawSprite(RwTexture*, CRGBA, CVector2D, CVector2D, CVector2D, CVector2D)` 0x35422C | parsial | Fake RwTexture (raster null) cukup: alpha diskala opacity, quad+UV ke maVertices. tex null crash (tex->raster di MobileMenu::DrawSprite). | Fake tex 0x68, sweep opacity/uv/colour; snapshot maVertices. |
| `MenuScreen::DrawSprite(RwTexture*, CVector2D*, CVector2D*, CRGBA*, bool)` 0x354390 | parsial | Pos ditransform in-place + alpha in-place (kecuali keepAlpha): mutasi array caller observable penuh; quad ke maVertices. | Fake tex, array pos/uv/colour seeded; bandingkan array sesudah + maVertices. |
| `MenuScreen::PopScreen(bool)` 0x3546DC | parsial | Stack kosong: LinkPrevious+RemoveTopScreen no-op. n>=2 onlyTop=false: pending=stack[n-2] observable tanpa delete. onlyTop=true menghapus top via vtable D0 (trap bila vtable asli) dan n=1 masuk Exit/Unload. | Seed gMobileMenu stack; hanya kosong + onlyTop=false, atau fake vtable recording untuk delete n>=3. Jangan n=1. |
| `MenuScreen::DrawQuad(CVector2D, CVector2D, CRGBA*)` 0x354858 | parsial | Alpha 4 warna diskala in-place + MobileMenu::DrawQuad ke maVertices; transform 640x480→layar teruji. | Seed RsGlobal+opacity; bandingkan colours sesudah + maVertices. |
| `MenuScreen::DrawQuad(CVector2D, CVector2D, CRGBA)` 0x354A30 | parsial | FillQuad langsung: maVertices observable, texture null. Kandidat probe render pertama (paling sederhana). | Sweep rect/colour/opacity/screen size; snapshot maVertices. |
| `MenuScreen::DrawQuad(CVector2D*, CRGBA*)` 0x354B74 | parsial | Pos+alpha ditransform in-place, quad ke maVertices. | Array seeded; bandingkan pos/colours sesudah + maVertices. |
| `MenuScreen::DrawSprite(RwTexture*, CRGBA, CVector2D, CVector2D, bool)` 0x354FF4 | parsial | Fake tex raster null; keepAlpha on/off membedakan skala alpha; quad UV 0..1 ke maVertices. | Sweep keepAlpha/opacity; snapshot maVertices. |
| `MenuScreen::DrawTextDirect(unsigned short*, TextAlign, int, CRGBA, bool, CVector2D, CVector2D, bool, int*)` 0x3552F8 | parsial | Logika layout penuh observable (return, numLines, font state) dengan colour.a=0 menghindari PrintString; GetStringWidth/GetHeight sudah terbukti jalan (DoesTextWrap verified). Print cabang alpha>0 belum. | GXT seeded, sweep align/wrap/shadow/alpha0, numLines null vs isi; bandingkan return+numLines+RenderState font. |
| `MenuScreen::DrawText(unsigned short*, TextAlign, int, CRGBA, bool, CVector2D, CVector2D, bool)` 0x3555A8 | parsial | Wrapper tipis DrawTextDirect numLines=nullptr; sama seperti di atas. | Sama; pastikan return diteruskan apa adanya. |
| `MenuScreen::DrawSlider(CVector2D, CVector2D, float, bool, unsigned char, bool)` 0x3555DC | parsial | Butuh fake sliderEmpty/Full/Nub di gMobileMenu+0x40/0x48/0x50 (null crash); segmen left/mid/right + teks persen; alpha=0 menghindari PrintString tapi RenderFontBuffer tetap dipanggil. | Fake 3 tex, sweep frac 0..1/nub; snapshot maVertices akhir + font state; prasyarat probe RenderFontBuffer. |

### SettingsScreen (8: bisa 1, parsial 0, tidak 7)
| Fungsi | Kelas | Alasan + kebutuhan state (texture/map/render) | Strategi adapter |
|---|---|---|---|
| `SettingsScreen::SettingsScreen()` 0x35A76C | tidak-bisa | FlowScreen ctor → MenuScreen ctor deref texture DB (menu_selector) sebelum 5 AddItem. | Fixture texture DB; seeded-object tidak menolong. |
| `SettingsScreen::OnAdjustControls()` 0x35AB3C | tidak-bisa | AddMenuStat + alloc ControlsScreen ctor (CharSelect→menu_char texture + rand loop) + PushScreen. Ctor sub-screen crash isolated. | Tidak isolated; hanya bila fixture texture DB ada. |
| `SettingsScreen::OnGameOptions()` 0x35ABB4 | tidak-bisa | Sama: sub-screen GameScreen ctor (texture) sesudah AddMenuStat. | Idem. |
| `SettingsScreen::OnDisplayOptions()` 0x35AC2C | tidak-bisa | Sama: DisplayScreen ctor. | Idem. |
| `SettingsScreen::OnSoundOptions()` 0x35ACA4 | tidak-bisa | Sama: AudioScreen ctor. | Idem. |
| `SettingsScreen::OnLanguageOptions()` 0x35AD1C | tidak-bisa | Sama: LanguageScreen ctor. | Idem. |
| `SettingsScreen::~SettingsScreen()` 0x35AD94 | bisa-A/B | D0 implicit = FlowScreen dtor + operator delete; texture null + items kosong/array malloc: seluruh badan jalan, preseden FlowScreen D0 verified. | Heap object 0x78 seeded vtable sisi masing-masing, tex null, items dataPtr malloc numEntries 0. Draft .cpp. |
| `SettingsScreen::OnBack()` 0x35ADB8 | tidak-bisa | Menu_SaveSettings() file IO tanpa gate di baris pertama, baru link stack + RemoveTopScreen. | Jangan isolated (efek file); butuh sandbox settings file. |

### CharSelectScreen (5: bisa 2, parsial 2, tidak 1)
| Fungsi | Kelas | Alasan + kebutuhan state (texture/map/render) | Strategi adapter |
|---|---|---|---|
| `CharSelectScreen::CharSelectScreen(char const*, bool)` 0x35B124 | tidak-bisa | SelectScreen→MenuScreen texture deref + GetCharTex menu_char%d rand loop (tex null = loop tak berhenti/crash). | Fixture texture DB + srand per sisi bila kelak ada. |
| `CharSelectScreen::Update(float)` 0x35B510 | parsial | Countdown tetap >=0: decrement dt*0.5 + SelectScreen::Update (items kosong, hasBack=false) observable. Swap (negatif/NaN) = rand+GetCharTex texture DB. | Seed countdown/opacity/panelFlip; sweep dt non-swap. Swap tidak diklaim. |
| `CharSelectScreen::Render(int)` 0x35B634 | parsial | Panel alpha/UV terhitung, tapi satu sprite selalu digambar (cur atau new) + SelectScreen::Render (PrintString, RenderFontBuffer, SetScissor render queue). | Fake cur/new tex, panelFlip 0..2, countdown sweep, items kosong; prasyarat probe font/scissor/render. |
| `CharSelectScreen::GetMenuLeft()` 0x35B8E8 | bisa-A/B | Konstan 245.0f, tanpa state. | Call langsung seeded object; draft .cpp. |
| `CharSelectScreen::~CharSelectScreen()` 0x35B9F0 | bisa-A/B | D0 implicit = SelectScreen dtor + operator delete; cur/new tex sengaja tidak dihancurkan (quirk tak teramati langsung). | Heap 0x60, tex sentinel null, items kosong; draft .cpp. |

### ControlsScreen (4: bisa 1, parsial 0, tidak 3)
| Fungsi | Kelas | Alasan + kebutuhan state (texture/map/render) | Strategi adapter |
|---|---|---|---|
| `ControlsScreen::ControlsScreen()` 0x35AE0C | tidak-bisa | CharSelectScreen("FEC_RED") → texture DB menu_selector+menu_char, lalu AddItem per CHID input type. | Fixture texture DB. |
| `ControlsScreen::OnKeyboardControls(SelectScreen*, int)` 0x35B3B8 | tidak-bisa | Alloc KeyboardControlsScreen 0x2B0 ctor (CharSelect texture) lalu push pending. | Fixture texture DB. |
| `ControlsScreen::DoAdjustableHUD(SelectScreen*, int)` 0x35B424 | tidak-bisa | Tail-call CAdjustableHUD::Toggle: cabang create = texture DB, cabang delete = dtor SaveToDisk file IO. Dua-duanya tidak isolated. | Jangan adapter; argumen memang diabaikan tapi efeknya nyata. |
| `ControlsScreen::~ControlsScreen()` 0x35B4EC | bisa-A/B | D0 implicit = SelectScreen dtor + operator delete; items/selected kosong atau array malloc. | Heap 0x60 seeded; draft .cpp. |

### CHIDJoystickAmazon (3: bisa 3, parsial 0, tidak 0)
| Fungsi | Kelas | Alasan + kebutuhan state (texture/map/render) | Strategi adapter |
|---|---|---|---|
| `CHIDJoystickAmazon::CHIDJoystickAmazon(char const*)` 0x347F08 | bisa-A/B | name=nullptr: base ctor melewati texture, 88 AddMapping alloc array observable exact (entries 0x14). Cabang name non-null milik base CHIDJoystick, bukan badan Amazon. | C1+C2 null name; bandingkan object mask vtable/dataPtr + 88 entry; free array. Draft .cpp. |
| `CHIDJoystickAmazon::CHIDJoystickAmazon(char const*)` 0x347F08 | bisa-A/B | name=nullptr: base ctor melewati texture, 88 AddMapping alloc array observable exact (entries 0x14). Cabang name non-null milik base CHIDJoystick, bukan badan Amazon. | C1+C2 null name; bandingkan object mask vtable/dataPtr + 88 entry; free array. Draft .cpp. |
| `CHIDJoystickAmazon::FindUVsFromMapping(char const*, HIDMapping, bool)` 0x3484B4 | bisa-A/B | Murni atas m_Mappings + nama: scan tanpa break, override strstr widget_*, negated diabaikan; return CRect. | Seed mappings via ctor null / array manual; sweep mapping -2..120, nama null+6 override+substring, negated dua-duanya. Draft .cpp. |

### CWidgetRegionSprint (3: bisa 0, parsial 0, tidak 3)
| Fungsi | Kelas | Alasan + kebutuhan state (texture/map/render) | Strategi adapter |
|---|---|---|---|
| `CWidgetRegionSprint::CWidgetRegionSprint(char const*, WidgetPosition const&)` 0x383514 | tidak-bisa | SetTexture force "CornerGradient"+"sprint" via texture DB, tanpa gate nama null. Preseden core2: ctor derived texture-load dikecualikan. | Fixture texture DB widget. |
| `CWidgetRegionSprint::CWidgetRegionSprint(char const*, WidgetPosition const&)` 0x383514 | tidak-bisa | SetTexture force "CornerGradient"+"sprint" via texture DB, tanpa gate nama null. Preseden core2: ctor derived texture-load dikecualikan. | Fixture texture DB widget. |
| `CWidgetRegionSprint::Update()` 0x3835B0 | tidak-bisa | FindPlayerPed(-1) dideref unchecked untuk intelligence→GetTaskSwim; ped null crash. SetTexture icon + pad/bone/water/energy butuh fixture ped penuh. Preseden core2 mengecualikan Update ini. | Upgrade parsial hanya sesudah fixture ped+intelligence+pad terbukti; disabled+no-touch saja tidak cukup karena deref di awal. |

### CWidgetRadar (2: bisa 0, parsial 0, tidak 2)
| Fungsi | Kelas | Alasan + kebutuhan state (texture/map/render) | Strategi adapter |
|---|---|---|---|
| `CWidgetRadar::CWidgetRadar(char const*, WidgetPosition const&)` 0x37FCE0 | tidak-bisa | CreateHoldEffect("hud_ticks") + SetTexture crosshair/crosshaira force-load texture. | Fixture texture DB. |
| `CWidgetRadar::CWidgetRadar(char const*, WidgetPosition const&)` 0x37FCE0 | tidak-bisa | CreateHoldEffect("hud_ticks") + SetTexture crosshair/crosshaira force-load texture. | Fixture texture DB. |

### CWidgetRegionHydraulics (2: bisa 0, parsial 0, tidak 2)
| Fungsi | Kelas | Alasan + kebutuhan state (texture/map/render) | Strategi adapter |
|---|---|---|---|
| `CWidgetRegionHydraulics::CWidgetRegionHydraulics(char const*, WidgetPosition const&)` 0x384024 | tidak-bisa | SetTexture force "fadeinbox"+"lock" via texture DB (ResetHydraulicRegion-nya sendiri sudah verified terpisah). | Fixture texture DB. |
| `CWidgetRegionHydraulics::CWidgetRegionHydraulics(char const*, WidgetPosition const&)` 0x384024 | tidak-bisa | SetTexture force "fadeinbox"+"lock" via texture DB (ResetHydraulicRegion-nya sendiri sudah verified terpisah). | Fixture texture DB. |

### CWidgetListText (1: bisa 0, parsial 0, tidak 1)
| Fungsi | Kelas | Alasan + kebutuhan state (texture/map/render) | Strategi adapter |
|---|---|---|---|
| `CWidgetListText::Draw()` 0x37BE00 | tidak-bisa | Tanpa early-out alpha: CWidgetList::Draw + SetScissor menulis render queue global (cursor bersama) + font buffer/PrintString. Preseden core2 eksplisit mengecualikan. | Butuh fixture render queue+font; entries kosong pun tetap SetScissor. |

## 5. Draft .cpp (subset bisa saja)
`06-cradar-menuscreen.cpp` di folder yang sama: 3 case curated untuk 8 fungsi bisa-A/B (Amazon C1/C2+FindUVsFromMapping, CharSelect GetMenuLeft, D0 Settings/Controls/CharSelect, CRadar::InitFrontEndMap). Belum terintegrasi ke `device-test/native/tests/` dan belum dijalankan di device; hanya syntax-check host. Lima simbolnya tumpang tindih wave15 (lihat §1) — koordinator yang memutuskan pendaftaran DT_TEST final. Tidak ada .cpp untuk parsial: prasyarat probe §3 belum terbukti, menulisnya sekarang akan mengklaim lebih dari buktinya.
## 6. Urutan yang disarankan
1. Integrasikan draft .cpp subset bisa (8) sesudah menyelesaikan tumpang tindih wave15; jalankan fork-per-case.
2. Probe render/font satu case (MenuScreen::DrawQuad colour + DrawTextDirect alpha 0) untuk membuka/menutup 35 parsial.
3. Parsial tanpa render dulu: PopScreen gate, CharSelect::Update non-swap, SetupAirstripBlips null-vehicle, DrawMap gate, SetMapCentre fake ped.
4. Parsial maVertices (Menu Draw*, radar sprite/trace/section/mask) hanya bila probe lulus; label cakupan eksplisit di DT_TEST.
5. Tidak-bisa tetap reversed; buka lagi hanya dengan fixture texture DB / settings-file sandbox / render-queue / ped penuh.
