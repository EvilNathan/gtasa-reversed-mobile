# Pemetaan batch59 — WORLD/STREAMING + ENTITY (sisa 266+100)

- Basis: HEAD `6a89b52` (batch57, verified 15.566/18.265) +
  tree kotor batch58 (worker lain, tidak disentuh).
- READ-ONLY: file ini satu-satunya tulisan slice pemetaan.
  Tanpa edit source/test, commit, push, perangkat.
  **Tidak ada klaim verified** — verified hanya dari rerun
  A/B perangkat + apply veto integrator.
- Metode (TERAMATI, script sekali jalan, tidak disimpan):
  `ledger/functions-arm64.csv` status `reversed` per
  subsystem × klaim `DT_TEST` di `device-test/native/tests/*.cpp`
  × hasil terakhir per simbol dari 670 file jsonl
  `~/workspace/gtasa-results/` (urut mtime; 120.371 record).
  Caveat: urutan mtime antar-dir lama bisa meleset untuk
  run yang disalin ulang; angka di bawah konsisten dengan
  isi dir batch47/batch57 yang dicek manual.

## Keadaan sisa (TERAMATI)

| Subsystem | Total | Verified | Reversed (sisa) |
|---|---:|---:|---:|
| World/Streaming | 887 | 621 | **266** |
| Entity/Physics | 156 | 56 | **100** |

- Semua 366 sisa: notes ledger `host tests pass; device
  A/B pending`. Ini bukan kerja reverse baru — ini utang
  A/B: case sudah ada, belum pass.
- 359/366 sudah terklaim `DT_TEST`; hanya 7 belum
  (daftar di bawah). Jadi batch59 = fix adapter/source
  case yang ada, bukan menulis case baru massal.
- Hasil terakhir per simbol sisa:
  - World: fail 167, crash 83, timeout 4, pass 9,
    never-run 3.
  - Entity: fail 54, crash 42, never-run 4.
- **Data basi (penting):** grup world terakhir direrun
  batch47 (`batch2world/batch4world/batch5world/
  world_postfx`, 143 simbol) dan 19 Des `58cd5be`
  (102 simbol); sejak batch48 rerun integrator hanya
  12 grup (hud/ped/vehicle/coremath/library/
  batch3world/wave23) — grup world/entity di bawah
  **tidak ikut rerun batch48–57**. File test-nya juga
  tidak berubah sejak `ada8068` (batch47). Sebaliknya
  Entity sebagian segar: 22 simbol crash/fail di
  batch57 lewat grup `batch2`/`batch3` (audioweap)
  yang memang selalu direrun.
- 9 simbol World pernah pass tapi tetap `reversed`
  (CShadowCamera C1/C2/GetRwRenderRaster/
  GetRwRenderTexture/RasterBlur, CRealTimeShadow
  C1/C2/GetShadowCamera, CStaticShadow::Free — semua
  `worldaudio` 19 Des): kandidat veto lintas-case.
  Cek dulu apakah varian non-pass-nya bisa dipensiun
  (pola hud batch58) sebelum fix apa pun; plafon +9
  tanpa fix source, syarat klaim pass tetap pass di
  rerun dan tidak ada case lain mengklaim simbol sama.
- Duplikat baris ledger: World 266 baris = 262 alamat
  unik; Entity 100 baris = 81 alamat unik (19 baris
  ekstra, pasangan C1/C2/D1/D2 alamat sama). Satu case
  pass menaikkan semua baris sealamat yang diklaimnya;
  jangan hitung plafon dari alamat unik.

## Cluster

| # | Cluster | Simbol | Fail/Crash/TO/Pass/Never | Case | Grup utama (file test) |
|---|---|---:|---|---:|---|
| W1 | Streaming/IPL: CStreaming 34, CIplStore 5, CStreamingInfo 3 | 42 | 14/28/0/0/0 | 36 | `batch4world` 26 (`test_batch4_world.cpp`), `ws01` 8 (`test_wave17.cpp`), `batch5world` 4 |
| W2 | Interior: Interior_c 9, InteriorGroup_c 7, InteriorManager_c 5, FurnitureManager_c 2 | 23 | 12/9/2/0/0 | 23 | `batch2world` 10, `wave48` 5, `batch4world` 4 |
| W3 | Shadows: CShadows 18, CShadowCamera 13, CRealTimeShadow(Mgr) 14, CStaticShadow 1 | 46 | 31/6/0/9/0 | 34 | `worldaudio` 16 (`test_wave17/19/21.cpp`), `batch4world` 10, `wave106` 6 |
| W4 | PostFX/Sprite/Font: CPostEffects 14, CSprite 11, CSprite2d 11, CFont 11, CCredits 5, CDraw 2, RenderBuffer 1, CPlayerSkin 1 | 56 | 38/17/0/0/1 | 23 | `world_postfx` 39 (`test_wave18/21/23.cpp`), `wave102` 4 |
| W5 | Markers/FX/misc renderer (32 kelas: C3dMarkers 9, free 8, CGlass 7, CClouds 6, plate 6, CCoronas 5, roadsign 5, CSpecialFX 5, CWaterCannon(s) 8, CMirrors 4, dst) | 99 | 72/23/2/0/2 | 82 | `batch4world` 17, `batch2world` 14, `worldaudio` 10, `batchworld` 8, ekor wave* 1–6/grup |
| E1 | CObject | 38 | 13/23/0/0/2 | 19 | `entity` 12 (`test_wave18.cpp` dkk), `batch2` 11, `batch3` 7, `wave53` 4 |
| E2 | Break: BreakObject_c 12, BreakManager_c 11, free 3 | 26 | 19/7/0/0/0 | 12 | `entity_break_proc` 19 (`test_wave18.cpp`), `batch3` 2 |
| E3 | Proc: ProcSurfaceInfo_c 8, ProcObjectMan_c 3 | 11 | 10/1/0/0/0 | 7 | `entity_break_proc` 5, `wave104` 4, `batch3` 2 |
| E4 | CDummyObject 8, CCutsceneObject 5, CBuilding 4, CProjectile 4, CHandObject 3, CObjectData 1 | 25 | 12/11/0/0/2 | 14 | `wave29` 6, `entity` 4, `wave50` 4, `animation_wave15` 4, `wave101` 3 |

Sumber per cluster (notes ledger): W1 `Core/Streaming.cpp`
39 + `Buildings/IplStore.cpp` 5; W2 `Core/Interior.cpp` 16
+ `Buildings/InteriorManager.cpp` 5; W3 `Renderer/Shadows.cpp`
18, `ShadowCamera.cpp` 13, `RealTimeShadow*.cpp` 14;
W4 `Renderer/PostEffects.cpp` 14, `Sprite.cpp`/`Sprite2d.cpp`
11+11, `HUD/Font.cpp` 11; E1 `Objects/Object.cpp` 38;
E2+E3 `Objects/ProcObjects.cpp` 34; E4 `Buildings/Building.cpp`
17, `Objects/Projectile.cpp` 4, `HandObject.cpp` 3.

## Pola akar dari firstFail (TERAMATI) → adapter/fix

Detail crash jsonl hanya `signal 11` tanpa PC — akar crash
**BELUM TERBUKTI** sampai repro qemu-aarch64 manual-loader
per case (metode ped batch58) atau rerun perangkat dengan
detail lebih. Pola fail yang berulang:

1. **`slot GOT orig _Z...`** (W3/W4/W5/E3, ≥20 simbol:
   `RwRasterCreate`, `CFont::AddStandardTexture`,
   `CShadowCamera::InvertRaster`, `CEscalator::Update`,
   `CRealTimeShadow::SetShadowedObject`,
   `ProcSurfaceInfo_c::Exit/AddObjects`,
   `ProcObjectMan_c::LoadDataFile`, `BreakObject_c::Render`,
   `CAESound::~CAESound`): sink PLT orig tidak ada di
   daftar perekam case, atau rev meng-inline callee
   satu-TU sehingga fake GOT tidak terpanggil (pola
   persis hud batch58 KeyboardMappingSelection).
   Adapter: tambah sink ke daftar perekam kedua DSO;
   bila rev inline terbukti disasm orig PLT, fix source
   `__attribute__((noinline))` pada callee rev.
   Ini kelas fix termurah dan paling mekanis.
2. **State snapshot `first diff @N: orig=xx rev=yy`**
   (W4 sprite/font/credits/postfx, E2 BreakManager/
   BreakObject C1 `orig=da/e2`, W3 AddPermanentShadow,
   E1 CObject pool ops): global/statik/vtable-lane tidak
   ter-seed simetris. Cek berurutan: (a) statik rev wajib
   prefix `rev_` di revName (pelajaran batch58
   playercam); (b) objek list inline bukan pointer
   (pelajaran batch58 alpha sentinel); (c) lane vtable
   ctor C1/C2 — diff di byte awal objek hampir pasti
   vtable/pool-flag seed; (d) statik TU orig tak
   ter-resolve by-name, seed alamat aslinya (pelajaran
   ped batch58 `gPlayerImageDir`).
3. **`model hilang/asing`** (W1 RemoveLeastUsedModel,
   DeleteLeastUsedEntityRwObject, LoadIpls; E1
   CreateRwObject/ObjectFireDamage): oracle mengharap
   panggilan sink yang tidak terjadi di satu sisi —
   biasanya cabang gate beda (seed flag/model-info) atau
   source rev beda gerbang. Bedakan lewat disasm gerbang
   sebelum mengubah oracle; jangan longgarkan oracle.
4. **Log beda di tengah** (`log beda @N`, W2/W5/E2):
   urutan/isi panggilan sink beda — kandidat fix source
   nyata (quirk urutan alloc, konstanta, gerbang) hanya
   sesudah disasm membuktikan; pola coremath batch58.
5. **Timeout** (W2 FurnishShop/Shop_FurnishAisles,
   W5 CCoronas::Update + CRegisteredCorona::Update):
   FurnishShop/Aisles sudah dicatat audit
   `test_batch3_world.cpp` — rev `Shop_FurnishAisles/
   FurnishShop` tampak tidak lengkap vs disasm orig
   (848 B, banyak AddGotoPt/rand/PlaceEdgeUnits vs rev
   satu AddGotoPt). Itu fix source dulu (disasm + host
   test), bukan adapter. Coronas: INFERENSI loop
   update tanpa batas waktu fixture; buktikan qemu.

Per cluster:

- **W1 Streaming (crash terberat, 28/42):** Update/
  LoadRequestedModels/ProcessLoadingChannel/LoadScene/
  RequestModel*/StreamZoneModels/ReInit/Flush* semua
  crash batch47; ws01 request_core/sort_requests crash
  19 Des. INFERENSI kuat akar sama dengan yang sudah
  dipecahkan ped batch58 RebuildCutscenePlayer: state
  CdStream null (`gpReadInfo`, queue, `gNumChannels`,
  `cdSemaphore`), tak ada worker thread sehingga
  `CdStreamSync` blok, `gCdImageNames` kosong
  (`strchr(name,'\\')+1` → pointer 1), direktori image
  kosong → `RequestGeometry` posn/size tak terinisialisasi
  di orig. Adapter W1 = port seed ped mode-15 itu
  (2 channel + queue, GOT-patch `OS_SemaphorePost`
  kedua nama PLT plain+`rev_`, seed `gCdImageNames`
  32 entri, entri direktori nyata, chunk header fail
  bersih) ke `test_batch4_world.cpp`/`test_wave17.cpp`.
  BELUM TERBUKTI untuk case W1 sampai repro qemu.
- **W2 Interior:** batch3world interior furnisher sudah
  39/39 pass (batch54–57) — sisa W2 adalah Exit/
  Unfurnish/Update/SetupPeds/FindClosest/UpdateOfficePeds
  (crash) + FurnishShop/Aisles (timeout, fix source di
  atas). Adapter furnisher batch3 (handler placefurn/
  onwall/incorner, seed statik lastPlacement/placedWater)
  adalah pola yang terbukti; port ke case crash W2
  sebelum menulis handler baru.
- **W3 Shadows:** mulai dari 9 pass-veto (pensiun
  varian). Fail dominan `CamDistComp orig=-N rev=N`
  (4, tanda comparator/seed jarak kamera) dan
  AddPermanentShadow quirk state; crash sector-list
  Cast*ShadowSectorList + StoreRealTimeShadow —
  INFERENSI seed CPtrList/sector + entitas fabrikasi
  vtable (pola batch3world DeleteRwObjects*SectorList
  yang sudah pass).
- **W4 PostFX/Sprite/Font:** satu grup `world_postfx`
  18 case menanggung 43 simbol; 3 case crash
  (w21_sprite_draw_b = 10 CSprite2d Draw*, w21_postfx_
  filters = 6 CPostEffects, w23_wa03_roadsign_plate)
  dan fail state sprite/font/credits. INFERENSI seed
  RwIm2D/render-state globals + raster/texture fixture;
  satu akar adapter bisa membuka belasan simbol
  sekaligus. CFont 11/11 fail (wa03 font) — cek seed
  font texture/standard texture dulu (slot GOT
  AddStandardTexture di wave102 terkait).
- **W5 ekor panjang:** 99 simbol/82 case, jangan
  dikerjakan per kelas; kelompokkan per pola firstFail
  (slot GOT → state diff → model hilang) lintas grup
  wave kecil. CGlass 7/7 fail padahal glass batch3world
  pass — bandingkan adapter-nya dulu. CWaterLevel/
  CWaterCannon(s) crash satu case `wmf_water*` =
  8 simbol, satu akar.
- **E1 CObject (segar, crash batch57):**
  b2_object_dtor_ctor/behaviour, b3_object_ctor_dummy/
  create/create_dummy/process_control/explode crash
  sig11 di rerun batch57 — grup `batch2/batch3` selalu
  direrun, jadi fix di sini langsung terukur tanpa
  menambah grup integrator. INFERENSI akar ctor:
  pool CObject (stride 0x220 per notes), model-info/
  RwObject fixture, vtable lane. Repro qemu satu case
  ctor dulu; 23 simbol crash kemungkinan 1–2 akar.
- **E2+E3 Break/Proc (fail dominan, termurah):**
  37 simbol, hanya 8 crash, firstFail konkret
  (ctor first-diff, IsPtInTriangle2D outZ 5,
  slot GOT, alloc tak dibersihkan di surf exit).
  Cocok slice pertama: fix adapter seed + sink,
  tanpa infrastruktur baru.
- **E4:** wave29 satu case crash = CDummyObject C1/C2/
  D1/D2 + CProjectile D1/D2 (6 simbol); wave101
  CHandObject ctor/PreRender crash; CBuilding 4/4 fail
  `object_building_pools` (pool seed, pola E1);
  CCutsceneObject dtor crash di animation_wave15
  (grup besar 636 case — jangan rerun penuh hanya
  untuk 4 simbol; titipkan ke rerun wave15 yang ada).

## Belum terklaim (7) — keputusan eksplisit

- `__cxx_global_array_dtor` + `.3` (World, 4 B,
  Effect2dFree.cpp): audit batch3world sengaja melewati
  dtor 4 B. Klaim hanya bila integrator menerima case
  gate/dtor; kalau tidak, 2 simbol ini plafon permanen
  subsystem — catat, jangan diam-diam dikejar.
- `CPlayerSkin::RenderFrontendSkinEdit` (284 B): ditolak
  di audit batch3world. Butuh case baru + fixture
  frontend; prioritas terakhir W4.
- `CObject::CObject()` C1/C2 (64 B) dan
  `CProjectile::CProjectile(int)` C1/C2 (152 B): ctor
  default belum terklaim padahal ctor lain E1/E4 ada.
  Tambahkan ke case ctor E1/E4 yang sama sesudah akar
  crash ctor ketemu — nyaris gratis, +4 baris.

## Urutan kerja yang disarankan

0. **Integrator:** masukkan grup `batch2world,
   batch4world, batch5world, batchworld, world_postfx,
   ws01, worldaudio, entity, entity_break_proc` +
   wave ekor yang disentuh ke set rerun batch59
   (sekarang absen sejak batch48). Tanpa ini fix apa
   pun di W1–W5/E2–E4 tidak terukur. Sekalian cek
   pensiun-veto 9 simbol W3 dari hasil rerun itu.
1. **E2+E3 Break/Proc** (37 simbol, fail dominan,
   firstFail konkret) — slice pemanasan, pola slot-GOT
   + seed ctor.
2. **E1 CObject ctor crash** (23 crash, segar batch57,
   grup sudah direrun) — qemu b2_object_dtor_ctor,
   satu akar untuk ctor/create/behaviour; sekalian
   klaim CObject() C1/C2.
3. **W4 world_postfx** (43 simbol/18 case satu grup) —
   seed RwIm2D/font/postfx; 3 case crash = 22 simbol.
4. **W3 Shadows** — pensiun veto 9, lalu CamDistComp +
   sector-list.
5. **W1 Streaming** — port adapter CdStream ped
   mode-15; crash terberat, kerjakan sesudah pola
   adapter terbukti di 1–4. ws01 sesudah batch4world.
6. **W2 Interior** — port adapter batch3world ke case
   crash; FurnishShop/Aisles fix source terpisah
   (disasm + host test, jangan campur adapter).
7. **E4 + W5 ekor** — per pola firstFail lintas grup,
   bukan per kelas; CBuilding pool ikut pola E1,
   wave29/wave101 ctor ikut akar E1/E4.

Plafon kasar per langkah adalah jumlah simbol cluster;
realisasi BELUM TERBUKTI sampai rerun perangkat.
Jangan naikkan verified dari qemu/host/syntax-check.

## Risiko / catatan

- Hasil terakhir W1–W5 berumur batch47/19 Des: source
  bersama (Physical/World batch58, sink preset
  coremath) bisa sudah mengubah perilaku; rerun
  baseline langkah 0 bisa menaikkan/menurunkan angka
  sebelum fix apa pun. Jangan triase dari jsonl lama
  saja sesudah baseline baru ada.
- Case multi-simbol: satu crash menahan semua simbol
  case-nya (mis. w21_sprite_draw_b 10 simbol); urutan
  di atas menimbang itu, bukan hanya jumlah simbol.
- Veto lintas file: simbol yang pass di satu grup tapi
  fail di grup lain tetap ter-veto (apply_verified
  --veto multi-file). Pensiun varian hanya untuk
  varian yang terbukti artefak adapter, klaim pass
  dipertahankan — pola hud batch58.
- Adapter CdStream GOT-patch dan chunk-header fail
  bersih adalah pembentukan fixture, bukan bukti jalur
  load DFF/IMG asli (caveat ped batch58 berlaku sama
  untuk W1).
