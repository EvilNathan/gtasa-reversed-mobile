# Proposal A/B — GAME/OTHER kelompok 8/10: widgets + routes + render-statics

Status: DRAFT proposal (belum diintegrasikan, belum dijalankan di perangkat).
Sumber: `ledger/functions-arm64.csv` filter `subsystem='Game/Other'`,
`status != verified` (via `ledger/status-overrides.csv`), kelas =
CWidgetList (6) + CWidgetPlayerInfo (4) + CWidgetRouletteSpin (3) +
CWidgetListShop (2) + CWidgetHelpText (1) + MobileSettings (2) +
CPlantSurfPropMgr (6) + FurnitureManager_c (4) + CPatrolRoute (4) +
CPointRoute (2) + CNodeRoute (2) + CCarEnterExit (4) +
CCarFXRenderer (2) + CCustomBuildingRenderer (2) +
CCustomCarEnvMapPipeline (1) = **45 baris ledger** (43 alamat unik;
CPlantSurfPropMgr C1/C2 dan D1/D2 alias satu alamat). Tidak satu pun
dari 45 mangled ini disebut di `device-test/native/tests/*.cpp` saat ini
(TERAMATI, grep). Header/source yang dicek: `source/game/HUD/{Widget,
WidgetList,WidgetPlayerInfo,WidgetRouletteSpin,WidgetListShop,
WidgetHelpText,MobileSettings,SelectScreen}.h/.cpp`,
`Renderer/{PlantSurfPropMgr,CarFXRenderer,CustomBuildingRenderer,
CustomCarEnvMapPipeline}.h/.cpp`, `Buildings/{FurnitureManager,
FurnitureSubGroup}.h/.cpp`, `Fx/FxList.h`, `Control/PatrolRoute.h/.cpp`,
`Task/{PointRoute,NodeRoute,TaskCarUtils}.h/.cpp`, `Core/{Pools,Clock}.h`.
Pola adapter: `device-test/native/framework.h` (`dt::Ctx::pair`,
`DT_TEST`), fake-CPool `test_tasks.cpp`, seeding global per-side +
snapshot `test_wave15_hud.cpp` (GlobDef) / proposal platform 04,
pengecualian D0 wave 13–15.

Draft adapter: `08-widgets-routes-render.cpp` di direktori yang sama
(10 kasus `gameanim8_*`, mengklaim 44 dari 45 baris; 1 baris sengaja
tidak diklaim, lihat tidak-bisa).

## Hitungan

| Klasifikasi | Jumlah | Isi |
|---|---:|---|
| bisa-A/B-langsung | **41** | semua kecuali 4 D0 di bawah |
| parsial | **3** | D0 CWidgetListShop, CWidgetPlayerInfo, CWidgetRouletteSpin |
| tidak-bisa | **1** | D0 CWidgetList (`brk #1` di original) |

Definisi sama seperti proposal 04: *langsung* = pola yang sudah terbukti
(buffer self ter-seed identik dua sisi, global per-side di-seed +
di-snapshot, fake pool, normalisasi pointer ke index/token, string
dibandingkan isinya); *parsial* = hanya sebagian bukti yang bisa
dibandingkan (di sini: efek samping global D0, isi self tidak bisa
dibaca sesudah `operator delete`); *tidak-bisa* = tidak ada jalur aman
yang bermakna, atau badannya memang sengaja berbeda.

Inti temuan: slice ini **bukan** Draw/Render — semua fungsi HUD/UI dan
RenderWare kelas-kelas ini berada di subsistem lain. Yang tersisa di
Game/Other adalah sisa header-inline: getter/setter, `GetName`, dtor,
pool operator route, dan fungsi statis murni atas global yang bisa
di-seed. Tidak ada yang butuh GL/font/texture hidup, file game, atau
pool game hidup. Satu-satunya jebakan nyata adalah 4 deleting
destructor.

## Fakta kunci untuk adapter (TERAMATI dari source)

- **CWidgetList D0 (0x37AB80, 4 byte) adalah `brk #1` telanjang** di
  original (kelas abstrak, `GetName` pure; catatan di WidgetList.h).
  Reversed-nya men-delete normal (quirk sengaja tidak dipertahankan).
  Memanggil sisi original = SIGTRAP deterministik, sisi reversed =
  `operator delete` atas buffer fixture. **Jangan diklaim, jangan
  dipanggil.** Tetap `reversed` selamanya kecuali quirk dipertahankan
  di source (di luar wewenang proposal ini).
- 3 D0 lain (ListShop 0x37BCCC, PlayerInfo 0x37E73C, RouletteSpin
  0x3877B0) adalah dtor inline biasa + `operator delete(this)`. Fixture
  harus heap (`malloc` ukuran kelas per sisi), bukan buffer statis —
  pola pengecualian D0 wave 13–15. Sesudah free, isi self tidak boleh
  dibaca; yang bisa dibandingkan hanya statik CWidget yang dibersihkan
  base dtor + fakta kembali tanpa crash. Itu sebabnya parsial.
- D2 widget (List/PlayerInfo/RouletteSpin) aman empty-state: semua
  `CSprite2d` bertekstur null (`Delete()` no-op bila null,
  Renderer/Sprite2d.cpp), `m_pHoldEffect` null, dan `~CWidget` hanya
  men-null-kan entri `m_pInitialTouchWidget/m_pReleasedWidget/
  m_pSwipedWidget[4]` + `m_pPinchZoomWidget` yang == this lalu
  `delete m_pHoldEffect`. Seed statik itu per sisi (campuran
  this/dummy bersama/null), bandingkan sesudahnya dengan this
  dinormalisasi ke token. Lane vptr (+0x00) berbeda per sisi sesudah
  dtor (vtable base masing-masing lib) — normalisasi, jangan
  bandingkan mentah. Ukuran self: List 0x12108 (256 ItemData sprite di
  +0xA8+i*0x120+0x100 harus null), PlayerInfo 0xD8, RouletteSpin 0xB8,
  ListShop 0x12210.
- `CWidgetList::IsSwiped` dispatch virtual ke `IsSwipedLeft/Right`
  (simbol HUD/UI, bukan slice ini) → self **wajib** memakai vtable asli
  per sisi (`_ZTV11CWidgetList` + 0x10), bukan generic vtable wave15
  (generic = selalu 0, bukti kosong). Jalurnya membaca
  `CWidget::m_pSwipedWidget[m_nTouchIndex]`, `m_vecTouchAnchor[]`,
  `SWIPE_DISTANCE`, `CTouchInterface::m_vecCachedPos[]` (GetTouchPosition
  tanpa bounds check), dan `CoordsAreInsideWidget` (rect
  `m_RectScreen` +0x2C, atau lingkaran bila `m_nFlags` +0x8C bit
  circular → RsGlobal). `m_nTouchIndex` (+0x84) di luar 0..3 = OOB ke
  statik tetangga: jangan diuji.
- Getter/setter list murni offset: `GetWidgetValue` =
  `(float)m_nSelectedItem` (+0x120D8), `SetWidgetValue` =
  `m_nSelectedItem = (int32)value`, `SetEquippedItem` menulis
  +0x120DC. NaN/>INT_MAX pada SetWidgetValue adalah UB di C++ tetapi
  `fcvtzs` AArch64 deterministik (NaN→0, saturasi) — draft memasukkannya
  sebagai iter terpisah; bila mismatch, itu temuan, bukan crash.
- `GetName` ×4 mengembalikan literal: HelpText `"Help"`, ListShop
  `"ListShop"`, PlayerInfo `"PlayerInfo"`, RouletteSpin `"Rte Spin"`
  (quirk TERAMATI, bukan "Roulette Spin"). Bandingkan `strcmp`, bukan
  pointer (literal beda lib). Badan mengabaikan `this`; tetap beri
  buffer nol, jangan andalkan null-this.
- `MobileSettings::IsFreeAimMode/IsLockOnMode` membaca
  `settings[MS_Targeting=6].value` (stride 0x28, value +0x10 →
  settings+0xC8) dan, hanya pada cabang tertentu,
  `CGameLogic::IsCoopGameGoingOn` = `CWorld::Players[0].pPed &&
  Players[1].pPed` (stride CPlayerInfo 0x1D8, pPed +0x00). Seed
  keduanya per sisi; nilai targeting −1/0/1/2/INT_MAX × 4 kombinasi
  coop. Quirk: IsLockOnMode nilai nonzero apa pun (bukan hanya 1)
  jatuh ke coop.
- `CWidgetPlayerInfo::PassesDisplayConditions` murni gerbang global,
  tanpa render: `settings[MS_DebugCam=22].value` (settings+0x380) +
  `CTimer::m_UserPause|m_CodePause` → `m_nFrameCount` (+0x88) > 5;
  `gMobileMenu+0x30` (pendingScreen) non-null → false;
  `FrontEndMenuManager[0x19]` 0 → false; `CTheScripts::bDisplayHud` 0
  → false; `CWeapon::ms_bTakePhoto` → false; `gMobileMenu+0x24`
  (stack count) nonzero → false; `gbCineyCamProcessedOnFrame ==
  CTimer::m_FrameCounter` → false; terakhir `TheCamera[0x43]`
  (m_WideScreenOn) == 0. Semua global di-seed per sisi yang ter-resolve;
  yang hanya ada di satu lib (unmangled `gMobileMenu`,
  `FrontEndMenuManager`, `TheCamera`, `gbCineyCamProcessedOnFrame`
  berpotensi shared) di-reseed sebelum tiap sisi + snapshot di antara
  sisi, pola GlobDef wave15. Tabel kebenaran: baseline lolos, lalu
  toggling satu gerbang per iter.
- Route pool operator (6 fungsi) identik pola CPool: scan dari
  `m_nFreeIndex+1`, wrap sekali, penuh → nullptr dan freeIndex
  tertinggal 0; slot bebas = flag bit7, klaim membersihkan bit7 dan
  menaikkan generasi 7-bit (0x7F→0); argumen size diabaikan; delete
  hanya set bit7 + menarik freeIndex mundur, **tanpa** cek null/bounds.
  Fake pool per sisi (layout storage+0x00, flags+0x08, size+0x10,
  freeIndex+0x14; pola `FakePool` test_tasks) dipasang ke
  `CPools::ms_p{Point,Patrol,Node}RoutePool`, stride 0x64/0x1A4/0x24.
  Return dibandingkan sebagai index. Jangan uji delete(nullptr)/OOB —
  crash dua sisi tanpa bukti. Pulihkan pointer global sesudah kasus
  (fork-per-case membuat ini tidak wajib, tapi iter berikutnya di kasus
  yang sama memasang ulang).
- `CPatrolRoute::Reverse` murni data: size <2 no-op (negatif termasuk),
  swap pasangan titik (+0x144, CVector[8]) dan string anim (+0x4,
  descriptor 0x28: nama 24 + grup 16) via `strcpy` — byte sesudah NUL
  di tujuan **tidak** ikut tersalin, jadi pola byte ekor berbeda per
  elemen membuktikan quirk itu. Size >8 tanpa cap = OOB melewati kedua
  array (anim[8] menimpa wilayah titik): jangan diuji. D2-nya `ret`
  telanjang: buffer berpola harus utuh.
- Furniture: `GetFurniture/GetRandomId` menelusuri
  `m_groups[group].m_subGroupList` (manager 0x40F0, grup 9×0x18 di
  +0x0, List_c head+0x00/tail+0x08/count+0x10) mencari `m_id` (+0x10
  subgroup 0x38), lalu tail-call subgroup (simbol kelas lain, ikut
  terlatih tapi tidak diklaim di sini). Tanpa cek bounds grup — grup
  di luar 0..8 membaca wilayah `m_furnitureEntities`, jangan diuji.
  Node subgroup/furniture (0x20: m_refId+0x12, ratingMin/Max
  +0x16/+0x17) dibangun manual ter-link identik dua sisi; return
  dinormalisasi ke index item. Jalur acak (id<0 / GetRandomId) memakai
  `rand()` libc bersama → `srand(seed)` sebelum tiap sisi (pola
  test_events). Jebakan: `GetRandomId` rating 0xFF + daftar furniture
  kosong = deref null di callee (quirk TERAMATI) — kombinasi itu
  dikecualikan; `GetFurniture` id<0 kosong aman (nullptr), rating
  terfilter kosong → −1/nullptr dan `rand()` tetap dipanggil.
- Ctor C2 FurnitureManager_c: mengkonstruksi 9 grup (List_c nol),
  512 entitas (hanya ListItem_c prev/next nol; m_pData/tile tidak
  disentuh), pool List_c di +0x40D8. Buffer 0x40F0 berpola penuh →
  bandingkan utuh membuktikan field mana yang ditulis. D2 kebalikannya
  no-op total (List_c/ListItem_c dtor kosong) → buffer berpola utuh.
  Hanya C2/D2 yang ada (tanpa C1/D1) — panggil via mangled langsung,
  jangan deklarasi variabel kelas di adapter.
- CPlantSurfPropMgr: C1/C2/D1/D2/Shutdown semua kosong; Shutdown
  **tidak** membersihkan tab/count (quirk) — seed statik berpola dan
  buktikan utuh. `GetSurfProperties(id)`: id>177 → nullptr, selain itu
  `m_SurfPropPtrTab[id]` apa adanya (178 pointer). Seed tab per sisi
  dengan sentinel/null; id 0/1/177/178/255/65535. (Initialise/
  AllocSurfProperties/LoadPlantsDat adalah subsistem RenderWare, bukan
  slice ini.)
- CCarEnterExit ×4 murni offset atas buffer vehicle palsu (≥0x73C) +
  handling palsu (≥0xE0): `IsVehicleHealthy` byte +0x5A & 0xF8 != 0x28;
  tiga lainnya bergantung `IsAlternate` = baseVehicleType (+0x734)==9
  **atau** handling mFlags (+0xCC) & 0x200 — perhatikan short-circuit:
  baseType 9 tidak membaca handling, selain itu handling ptr (+0x4A8)
  wajib valid. Driver +0x5A0, penumpang +0x5A8+i*8 (sentinel bersama,
  bandingkan identitas), animGroup handling+0xDE (15/16 khusus
  slow-jack), pintu −1/0/7/8/9/10/11/18/19/100. Argumen ped
  IsCarSlowJackRequired tidak pernah dibaca.
- Render-statis tanpa GL: `CCarFXRenderer::Set/GetFxEnvMapLightMult`
  hanya float statik `CCustomCarEnvMapPipeline::m_EnvMapLightingMult`
  per sisi (uji bit pattern termasuk −0/Inf/NaN, bandingkan bitwise).
  `CCustomBuildingRenderer::UpdateDayNightBalanceParam` dan `Update`
  badan identik: baca jam CClock per sisi (hours/minutes u8, seconds
  u16 yang dimuat sebagai fp16 — quirk: detik menyumbang hampir nol)
  → tulis `CCustomBuildingDNPipeline::m_fDNBalanceParam`. Kasus batas
  05:59/06:00/06:30/07:00/12:00/20:00/20:30/21:00/23:59, jam >23
  (u8), detik besar untuk quirk fp16. `SetCustomEnvMapPipeMaterialDataDefaults`
  menulis struct 0x10 (scale/trans 8, shininess 0xFF, frame 0, texture
  null) dan **tidak** menulis __pad0 +0x05 — buffer berpola + guard
  byte membuktikannya.

## bisa-A/B-langsung (41) — draft di 08-widgets-routes-render.cpp

| Kasus draft | Fungsi | Input konkret |
|---|---|---|
| `gameanim8_widget_value_name` | CWidgetList GetWidgetValue/SetWidgetValue/SetEquippedItem; GetName ×4 (HelpText/ListShop/PlayerInfo/RouletteSpin) | selected −1/0/1/255/INT_MAX/INT_MIN; set −1.9/−0.5/0/2.9/255.9 (+NaN/1e30 iter terpisah); equipped −1/0/255; strcmp literal |
| `gameanim8_widget_list_swipe` | CWidgetList::IsSwiped | vtable asli; touchIndex 0..3; swiped=this/other/null; anchor vs cachedPos kiri/kanan/pas batas; di dalam rect vs di luar; flag circular + RsGlobal 1920×1080 |
| `gameanim8_widget_dtors` | D2 List/PlayerInfo/RouletteSpin | self nol ukuran kelas, statik CWidget ter-seed this/dummy/null, bandingkan self (vptr dinormalisasi) + statik |
| `gameanim8_mobile_settings` | MobileSettings IsFreeAimMode/IsLockOnMode | targeting −1/0/1/2/INT_MAX × coop 4 kombinasi |
| `gameanim8_playerinfo_display` | CWidgetPlayerInfo::PassesDisplayConditions | baseline lolos + toggling tiap gerbang + cabang DebugCam-pause frameCount 0/5/6 |
| `gameanim8_plant` | CPlantSurfPropMgr C1/C2/D1/D2/Shutdown/GetSurfProperties | buffer+statik berpola utuh; ptrTab sentinel, id 0/1/177/178/255/65535 |
| `gameanim8_furniture` | FurnitureManager_c C2/D2/GetFurniture/GetRandomId | buffer 0x40F0 berpola; grup 0/4/8, subgroup cocok/tidak/kosong, id ≥0 cocok/miss, id<0 acak rating 0xFF/terfilter (srand sync), kecuali GetRandomId 0xFF+kosong |
| `gameanim8_routes` | operator new/delete ×3 kelas, CPatrolRoute D2/Reverse | fake pool: freeIndex −1/tengah/akhir, wrap, penuh, generasi 0x7F, size arg 0/huge; delete hint mundur/tidak; Reverse size −5/0/1/2/3/7/8, string kosong/panjang maks, byte ekor berpola |
| `gameanim8_car_enter_exit` | CCarEnterExit ×4 | healthy byte variasi; alternate via baseType9 / flags 0x200 / normal; animGroup 0/15/16/255; pintu −1..100; driver/penumpang sentinel/null |
| `gameanim8_render_statics` | CCarFXRenderer Set/Get, CCustomBuildingRenderer Update+UpdateDayNightBalanceParam, CCustomCarEnvMapPipeline SetDefaults | float bit pattern; jam batas + quirk fp16 detik; struct berpola + guard |

## parsial (3)

| Fungsi | Bukti yang bisa | Yang tidak bisa |
|---|---|---|
| CWidgetListShop D0 0x37BCCC | heap fixture 0x12210 nol per sisi + statik CWidget ter-seed: statik dibersihkan identik, kembali tanpa crash (256 sprite null + base dtor + free) | isi self sesudah free; apakah `operator delete` benar-benar dipanggil (libc bersama, tidak teramati) |
| CWidgetPlayerInfo D0 0x37E73C | sama, 0xD8 | sama |
| CWidgetRouletteSpin D0 0x3877B0 | sama, 0xB8 | sama |

Draft memasukkan ketiganya di `gameanim8_widget_d0_heap` dengan klaim
DT_TEST — integrator memutuskan apakah bukti parsial ini cukup untuk
`verified` (preseden wave 13–15: D0 dikecualikan, bukan diklaim).
Alternatif konservatif: keluarkan dari daftar klaim, tetap jalankan
sebagai smoke.

## tidak-bisa (1)

| Fungsi | Alasan |
|---|---|
| CWidgetList D0 0x37AB80 | Original `brk #1` (trap, kelas abstrak), reversed men-delete normal — badan sengaja berbeda (WidgetList.h). Memanggil = crash sisi original + free fixture sisi reversed. Tidak ada input yang membuatnya A/B. |

## Risiko crash / catatan integrasi

- Jangan pernah panggil: CWidgetList D0; D0 lain atas buffer non-heap;
  route `operator delete` null/OOB; `Reverse` size >8; furniture grup
  di luar 0..8 dan GetRandomId rating 0xFF daftar kosong; IsSwiped
  touchIndex di luar 0..3; CCarEnterExit handling null saat baseType
  ≠9. Semua itu crash/OOB dua sisi tanpa nilai bukti.
- Global unmangled (`gMobileMenu`, `FrontEndMenuManager`, `TheCamera`,
  `gbCineyCamProcessedOnFrame`, `RsGlobal`) mungkin shared antar sisi
  bila hanya satu lib yang mendefinisikannya: adapter draft me-resolve
  per sisi secara opsional, men-seed semua salinan yang ter-resolve
  sebelum tiap panggilan, dan men-snapshot di antara sisi. Mangled
  data yang dipakai draft dihitung dari nama kelas/member di header
  (mis. `_ZN17CPlantSurfPropMgr16m_SurfPropPtrTabE`,
  `_ZN24CCustomCarEnvMapPipeline20m_EnvMapLightingMultE`,
  `_ZTV11CWidgetList`) — integrator verifikasi dengan `nm` kedua lib
  sebelum jalan; resolusi gagal tercatat sebagai failure kasus, bukan
  crash.
- Kasus widget memakai buffer self besar (ListShop 0x12210) di
  static storage draft, bukan stack. Fork-per-case framework
  mengisolasi crash per kasus; urutan kasus draft: nilai/nama dulu,
  D0 heap terakhir.
- Callee di luar slice yang ikut terlatih (tidak diklaim):
  CWidget::IsSwipedLeft/Right + CoordsAreInsideWidget,
  CGameLogic::IsCoopGameGoingOn, FurnitureSubGroup_c::GetFurniture/
  GetRandomId, List_c/ListItem_c ctor/dtor (sudah verified),
  CSprite2d dtor, ~CWidget.
