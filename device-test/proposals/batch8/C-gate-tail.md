# Batch8 slice C — kelayakan adapter gate/tail/skeleton

HEAD `54b569f`, verified 12.636/18.265 (69,18%), ADB offline —
host saja, tidak ada build/run perangkat, tidak ada commit.
Label: TERAMATI = hitung/baca langsung dari repo;
INFERENSI = penilaian kelayakan; BELUM TERBUKTI di §5.

## 1. Identifikasi sisa (TERAMATI)

Parse `ledger/functions-arm64.csv` (18.265 baris) × klaim
`DT_TEST` di `device-test/native/tests/*.cpp` dengan regex
persis `device-test/tools/gen_includes.py` (klaim qualified
`mangled@0xADDR` dihitung per baris): 16.042 case, 18.149
klaim bare unik + 48 qualified, **sisa belum terklaim tepat
68 baris / 1.608 byte** = 79 (AUDIT-BATCH §7 di `d9fc4e2`)
− 5 batch6 − 6 batch7, persis. Komposisi 68:

| Kelompok | Baris | Byte | Slice |
|---|---:|---:|---|
| fragmen `e843419@…` | 27 | 216 | B |
| `__cxx_global_array_dtor` duplikat | 8 | 280 | B |
| **gate/tail/skeleton** | **33** | **1.112** | **C (file ini)** |

33 gate/tail = daftar "Ditolak tetap" di header
`test_batch7_sisa.cpp`, terkonfirmasi satu-satu dari hitung
ulang di atas (alamat di tabel §3).

## 2. Kriteria penilaian (INFERENSI dari preseden)

Batch7 menolak ke-33-nya sebagai "gate/tail murni", tetapi
preseden yang sama-sama sudah terintegrasi membuktikan
kelas ini bisa sah: `test_batch5_small.cpp` mengklaim
**9 tail murni** via GOT-recorder (RsTimer, RsWindowSetText,
RsCameraShowRaster/BeginUpdate, RsPathnameDestroy/Create,
CNetworkPC D0, `__on_dlclose`, `atexit`) dan 7 D0 trap
4-byte; `test_batch7_sisa.cpp` mengklaim gate dua cabang
`RxRenderStateVectorGetDefaultRenderStateVector`. Kriteria
yang dipakai di sini, konsisten dengan kedua preseden:
**A/B langsung sah bila seluruh badan terlatih persis** —
semua cabang dijalankan skrip, argumen/return/store/global
teramati lewat GOT-recorder, fake-vtable, atau snapshot
ternormalisasi, dan isi seberang sink tidak diklaim.
Parsial = sebagian badan/jalur tidak teramati atau ada
divergensi rev yang diketahui, sehingga lulus case akan
menaikkan ledger melebihi buktinya. Mustahil = badan tidak
bisa dijalankan/diisolasi sama sekali di harness.

Hasil: **28 A/B langsung, 3 parsial/gate, 2 mustahil**
(28+3+2 = 33). Draft lengkap 28-nya di `C-draft.cpp`
(28 case `batch8_gate`, satu `DT_TEST` per fungsi, 28
klaim unik, masing-masing tepat 1 baris ledger `reversed`,
0 duplikat dengan klaim terdaftar — TERAMATI dari parse
ulang; `g++ -std=c++17 -fsyntax-only -Wall -Wextra` hijau
di host, itu bukan bukti perangkat).

## 3. Per baris (33)

### 3a. A/B langsung sah — 28, draft di `C-draft.cpp`

Pola semua: alamat orig wajib base+alamat ledger, slot GOT
sink wajib ≥1 per sisi (nama polos + `rev_`), global rev
wajib ter-resolve, selain itu setup gagal eksplisit dan
klaim tidak naik; preset sink/flag/argumen diubah antar
panggilan; log sink + return + snapshot dibandingkan
persis orig vs rev.

| Alamat | Ukuran | Fungsi | Badan (source/) + sudut A/B |
|---|---:|---|---|
| 0x26150C | 4 | `RQ_Command_rqSwapBuffers` | tail `OS_ScreenSwapBuffers()`, `p` utuh dicek (RQES2MiscFree.cpp) |
| 0x261510 | 12 | `RQ_Command_rqDebugMarker` | `glHint(0x8192,0x1100)` PLT recorder, `p` utuh |
| 0x26151C | 44 | `ES2RQShaderBinding::Setup` | forwarding+store `uniformID` (+0x00), isDirty/pad utuh via hash objek, preset −1/42/0 (ES2RQShaderBinding.cpp) |
| 0x265434 | 4 | `ES2BindActiveTextures` | tail `ES2Texture::BindActiveTextures` (RQES2Texture.cpp:190) |
| 0x38B210 | 4 | `customCarPipelineSetupAtomicCB` | tail PLT `CustomPipeAtomicSetup(atomic)` (header MiscFree3.h: PLT/GOT TERAMATI), data diabaikan, return callee; klaim `_ZL` by-name infra alias wave24 |
| 0x38B4FC | 36 | `CCustomBuildingRenderer::Initialise` | gate short-circuit + boolify DN; 4 skrip preset (0/1/2/−1 × 0/−3/5) melatih semua cabang |
| 0x38B520 | 20 | `CCustomBuildingRenderer::Shutdown` | dua `DestroyPipe` berurutan, urutan log dibandingkan |
| 0x39B2A0 | 8 | `CStreaming::RequestSpecialChar` | `RequestSpecialModel(model+290,name,flags)`; model 0/−1/12345 |
| 0x39C3DC | 48 | `CCollision::SortOutCollisionAfterLoad` | vec `TheCamera+0x9A0` di-seed per sisi → `LoadCollision(pos,false)` (float bits) + `LoadAllRequestedModels(false)` |
| 0x3A3DB4 | 12 | `CCollisionPlugin::SetModelInfo` | store global murni `gpCollisionModelInfo` (orig 0x976088, rev anon-namespace `rev__ZN12_GLOBAL__N_120gpCollisionModelInfoE`, pola batch7); snapshot sesudah tiap store incl. nullptr |
| 0x46D234 | 20 | `CAEAudioHardware::LoadSoundBank` | gate byte `this+1`, `m_pBankLoader` +0xB78 → recorder non-virtual; gate 0/1/2 |
| 0x46D368 | 20 | `CAEAudioHardware::LoadSound` | sama, 3 argumen |
| 0x46D3A4 | 32 | `CAEAudioHardware::StartTrackPlayback` | dispatch virtual slot 0x30 pada `m_pStreamingChannel` +0xB98, fake-vtable recorder, argumen `(0,m_cTrackFlags+0xD94,1.0f)`; flags 0/−5/127 |
| 0x52BB88 | 64 | `Interior_c::Furnish` | dispatcher switch `m_box(+0x28)->m_type(+0)` 0–4 + default 5/255; 5 sink recorder, `FurnishShop(0)` |
| 0x53C74C | 4 | `CObject::CreateRwObject` | tail `CEntity::CreateRwObject(this)`, this objek + nullptr |
| 0x6BFAC8 | 4 | `CWaterLevel::RenderTransparentWater` | tail `CGame::CanSeeWaterFromCurrArea`, hasil dibuang, preset 0/1 |
| 0x6BFF48 | 32 | `CWaterLevel::ChangeWaterConfiguration` | gate sama→diam, beda→store `m_nWaterConfiguration` (0xCBCD04) + `WaterLevelInitialise`; snapshot global |
| 0x6C896C | 56 | `SetCustomCarPlateCB` | `RpGeometryForAllMaterials(atomic->geometry+0x30, SetCarPlateMatCB, data)`, return atomic; identitas callback orig 0x6C8ECC; klaim `_ZL` by-name |
| 0x6C89E4 | 52 | `SetCustomCarPlateAfterUpgradeCB` | data diabaikan, geometry jadi data callback `SetCarPlateMatAfterUpgradeCB` (0x6C8FBC); klaim `_ZL` by-name |
| 0x6CA4D4 | 4 | `CMovingThings::Render_BeforeClouds` | tail `CPlaneTrails::Render` |
| 0x6D59B4 | 16 | `CPlayerSkin::Shutdown` | `RemoveTxdSlot((int)m_txdSlot)` global 0xCE9C0C di-seed 7/0/0xFFFFFFFF/0x80000000 |
| 0x6D68C0 | 40 | `CPostEffects::RasterCreatePostEffects` | shuffle argumen `RwRasterCreate(rect.w,rect.h,Scene.camera(+8)->raster(+0x80)->depth(+0x20),5)`, rantai global difabrikasi per sisi |
| 0x6D6E30 | 4 | `CPostEffects::Initialise` | tail `SetupBackBufferVertex` |
| 0x6DADC0 | 40 | `CPostEffects::NightVisionSetLights` | gate `m_bNightVision`(0xCEA6A4) && `!m_bInCutscene`(0xCEA6A3), 4 kombinasi |
| 0x6DAF3C | 40 | `CPostEffects::InfraredVisionSetLightsForHeatObjects` | gate `m_bInfraredVision`(0xCEA6B4) && `!m_bInCutscene`, 4 kombinasi |
| 0x6DB020 | 40 | `CPostEffects::InfraredVisionRestoreLightsForHeatObjects` | sama, sink restore |
| 0x6DB048 | 40 | `CPostEffects::InfraredVisionSetLightsForDefaultObjects` | sama, sink default |
| 0x6E7958 | 16 | `RemoveRefsForAtomic` | `RpClumpForAllAtomics(clump, RemoveRefsCB@0x6E7930, nullptr)`, hasil dibuang |

Catatan ukuran: header `MiscFree3.h` menyebut
`customCarPipelineSetupAtomicCB` 12 byte, ledger 4 byte —
draft hanya memeriksa alamat awal, bukan ukuran; selisih
itu urusan ledger, bukan adapter (TERAMATI dua-duanya).

### 3b. Hanya parsial/gate — 3, TIDAK boleh naik verified

| Alamat | Ukuran | Fungsi | Alasan |
|---|---:|---|---|
| 0x2423DC | 12 | `_rwOpenGLRasterRenderFast` | forwarding konstan `(out,in,0,1)` ke `OpenGLRasterRenderFunc`, tapi callee `_ZL22…` lokal direct-bl — tidak ada slot GOT untuk recorder di kedua DSO (TERAMATI mangling `_ZL` di ledger). Satu-satunya jalan: jalankan callee asli 1.460B dengan fabrikasi render/GL penuh (sudut load_file batch7), yang membuktikan forwarding hanya lewat log sink GL callee dan butuh fixture render tersendiri; tanpa itu case hanya membuktikan sebagian. Callee-nya sendiri sudah terklaim adapter lain. |
| 0x46D38C | 24 | `CAEAudioHardware::PlayTrack` | store `m_cTrackFlags` + tail `m_streamThread.PlayTrack`, tetapi divergensi diketahui (header batch5_small, TERAMATI disasm): orig meng-AND bool `w5/w6 #1`, rev hasil kompilasi tidak. Skrip bool 0/1 saja = parsial; skrip bool >1 akan fail jujur. Naik kelas A/B hanya sesudah fix source normalisasi bool (di luar izin tulis slice ini) + adapter yang melatih bool >1. |
| 0x6BB94C | 72 | `CWaterLevel::HandleBeachToysStuff` | skeleton: guard statik + inisialisasi `prevBeachBallCreatedPos` + `FindPlayerPed(-1)` hasil dibuang (WaterLevel.cpp:1161, badan selebihnya teroptimasi hilang). Yang teramati hanya panggilan `FindPlayerPed(-1)`; guard/pos statik tidak bisa di-seed/dibandingkan per sisi (simbol lokal, keadaan awal orig bergantung riwayat proses), jadi lulus case membuktikan kurang dari badannya. |

### 3c. Mustahil diisolasi — 2

| Alamat | Ukuran | Fungsi | Alasan |
|---|---:|---|---|
| 0x4D7B84 | 4 | `IdleThread` | satu instruksi `b .` (MainFree.cpp:124) — tidak pernah kembali, tanpa sink/store/return. Oracle PC/timeout hanya membuktikan loop, bukan isi badan; tidak ada keadaan yang bisa dibandingkan A/B. |
| 0x6D5A64 | 284 | `CPlayerSkin::RenderFrontendSkinEdit` | selalu deref alamat `0x8` sebelum sink/angle-update apa pun (PlayerSkin.cpp, quirk TERAMATI; batch7: disasm 0x6D5AD8 sesudah `w10=8`). Alamat 0x8 tidak bisa di-seed fabrikasi global; SIGSEGV oracle hanya membuktikan crash, badan substantif (rotasi, RwFrame*, render) tidak pernah terlatih di kedua sisi. Butuh state game/render hidup yang justru tidak ada (clump nullptr di badan aslinya). |

## 4. Draft + integrasi

`C-draft.cpp` (28 case grup `batch8_gate`): b8_rq_swap_buffers,
b8_rq_debug_marker, b8_es2_shader_binding_setup,
b8_es2_bind_active_textures, b8_custom_car_pipeline_cb,
b8_custom_building_initialise, b8_custom_building_shutdown,
b8_request_special_char, b8_sort_out_collision_after_load,
b8_collision_plugin_set_model_info, b8_ae_load_sound_bank,
b8_ae_load_sound, b8_ae_start_track_playback,
b8_interior_furnish, b8_object_create_rw_object,
b8_render_transparent_water, b8_change_water_configuration,
b8_set_custom_car_plate_cb,
b8_set_custom_car_plate_after_upgrade_cb,
b8_moving_things_render_before_clouds, b8_player_skin_shutdown,
b8_raster_create_post_effects, b8_post_effects_initialise,
b8_night_vision_set_lights, b8_infrared_set_lights_heat,
b8_infrared_restore_lights_heat, b8_infrared_set_lights_default,
b8_remove_refs_for_atomic.

Integrator: pindahkan ke `device-test/native/tests/`
(mis. `test_batch8_gate.cpp`), ganti include menjadi
`../framework.h`, regen `cases.inc`/`ledger.inc` via
`device-test/tools/gen_includes.py`, build+run di
perangkat, `apply_verified` hanya yang lulus. Bila semua
28 lulus: plafon inventaris naik 18.197 → 18.225/18.265
(99,78%), sisa belum terklaim tinggal 40 baris
(27 fragmen + 8 gdtor + 3 parsial + 2 mustahil).

Risiko setup-gagal eksplisit (pola batch5/7, INFERENSI):
slot GOT sink sisi rev hilang bila badan rev meng-inline/
direct-call callee-nya; global rev beda nama dari kandidat
di draft (terutama `gpCollisionModelInfo` anon-namespace
dan `Scene`); identitas callback plate rev bila
`revFn(_ZL…)` tak ter-resolve (draft menag pointer asing
non-null di posisi callback — UNCHECKED, preseden
wrapperTag batch5_small); gate byte audio bernilai 2
melatih jalur di luar bool — bila orig membandingkan
`==1` persis, case fail jujur dan klaim tidak naik.
Reentransi tidak dilatih (badan tanpa callback ke klaim).

## 5. BELUM TERBUKTI

- Tidak satu pun dari 28 case draft dibangun/dijalankan di
  perangkat (ADB offline); pass-rate dan realisasi plafon
  §4 belum terukur. Syntax-check host bukan bukti A/B.
- Keberadaan slot GOT tiap sink di kedua DSO, nama global
  rev, dan alamat global orig (dari source/komentar test
  lama, basis `ab39a4ce`) belum terverifikasi di perangkat;
  kesetaraan terhadap target terkunci `12527bfd` juga
  belum terbukti (catatan yang sama di semua header batch).
- Penilaian 28/3/2 adalah INFERENSI dari badan source +
  preseden batch5_small/batch7; keputusan akhir klaim
  gate/tail murni tetap di integrator/koordinator.
