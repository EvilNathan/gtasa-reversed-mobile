# Pemetaan batch59-next — GAME/OTHER (146) + COLLISION (63)

- HEAD awal: `6a89b52` (verified 15.566/18.265); tree kotor batch58
  worker lain tidak disentuh.
- READ-ONLY: file ini satu-satunya tulisan. Tanpa edit source/test/
  ledger, tanpa commit, tanpa perangkat.
- Slice ini **tidak mengklaim verified**. Verified hanya naik
  sesudah rerun A/B di perangkat + veto integrator.

## Angka dasar (TERAMATI, dihitung ulang dari disk)

- Ledger: Game/Other sisa `reversed` **146 baris** (620 total,
  474 verified), Collision **63 baris** (148 total, 85 verified).
- Klaim case di `device-test/native/cases.inc` (termasuk klaim
  qualified `mangled@0xADDR`): **182 dari 209 baris terklaim**
  oleh **94 case** (188 klaim-baris; 6 baris IK diklaim 2× oleh
  varian `_v`). Collision 63/63 terklaim; Game/Other 119/146.
- 27 baris tak terklaim = semua fragmen `e843419@…` 8B
  (lihat cluster 9 — plafon jujur, bukan antrean fix).
- Hasil terakhir per case (dari `~/workspace/gtasa-results/`):
  **94/94 belum pass** — 66 fail, 28 crash. Tapi 92 dari 94
  hasil terakhir berasal dari run 19 Des (`58cd5be`/`batch34`),
  sebelum batch39–58; grup-grup ini tidak pernah di-rerun sejak
  itu. Pengecualian segar: IK `animation_wave15` crash di
  batch45 dan `wave47/w47_main_game` fail. Jadi signature di
  bawah adalah titik awal triase, **bukan** vonis HEAD sekarang.

## Cluster + adapter/fix + urutan

### 0. Baseline rerun dulu (wajib, sebelum fix apa pun)

Satu run perangkat apa adanya untuk semua grup pemilik 94 case:
`batch2_gameplatform batch3_gameplatform batch4_gameplatform
batch2_small batch3_small batch5_small batch7 batch_small
collision collision_core collision_misc gameanim gameanim8
gameother wave29 wave33 wave47 wave50 wave67 wave70 wave71
wave72 wave74 wave76 wave77 wave112 wave166 animation_wave15`.
Alasan: fix framework/seed/source batch39–58 (mis. pola statics
`rev_` batch58) bisa sudah membalik sebagian fail 19 Des;
memperbaiki dari signature basi membuang siklus. INFERENSI:
yield baseline >0, terutama cluster 1. Semua cluster di bawah
diurutkan sesudah baseline; case yang pass di baseline langsung
keluar antrean (tetap lewat veto agregat, lihat catatan veto).

### 1. Gerbang infra adapter — checks=1, badan belum teruji (~41 baris)

Signature seragam "belum sampai badan fungsi":

- `batch2_gameplatform`+`batch3_gameplatform`: 17 case/17 baris
  (CdStream*, Rs*Preset/EventHandler, DoGameState/Restart,
  GetModelFromName, SetIfInteriorIpl, 2 events_gdtor) —
  `rev global tidak resolve`, checks=1.
- `gameother` GOT-data: `bgo_cdstream`(2) `bgo_rs_message`(2)
  `bgo_rs_init_term`(3) `bgo_rs_load_preset`(1) —
  `global+slot GOT data`, checks=3.
- `gameanim`: `cdstream_status`(2, `_ZL12lastPosnRead`),
  `memory_mgr`(4, `_ZL9gMainHeap`) — statics `_ZL` rev tak
  terpetakan; `gameother/ipl_required_callbacks`(2,
  `CIplStore::SetIplsRequired`), `batch4_gdtor_l05`(4, nama
  `rev__ZN13gtasa_lib_l05…` tak resolve),
  `collision/colaccel_ipl_cacheload`(3, `TheCamera`),
  `batch2_small/b2_ensure_collision`(1, GOT data).
- Fix: murni adapter/seed — pemetaan nama statics rev
  (prefix `rev_`, pecah `_ZL`/komponen seperti playercam
  batch58), tabel slot GOT data orig/rev, seed `TheCamera`.
  File: `test_batch2/3/4_gameplatform.cpp`,
  `test_batch_gameother.cpp`, `test_wave17.cpp` (gameanim/
  collision), `test_batch2_small.cpp`.
- Urutan: **pertama sesudah baseline** — termurah per baris,
  dan membuka badan 41 fungsi untuk triase nyata.

### 2. Collision byte-diff murni — wave17/wave18 (~42 baris)

Case jalan jauh, fail di diff byte/log kecil:

- `collision/collision_data_pure`(10 baris, 3821 checks/87
  fail, ctor diff@80 orig=`ff` rev=`00`),
  `collision_data_copy_remove`(2, Copy diff@27),
  `collision_core/colmodel_lifecycle`(7, operator= diff@19
  orig=`6d` rev=`00`), `colaccel_defs`(6, roundtrip diff@50
  orig=`5a` rev=`a5`), `colstore_required`(5, 1 fail),
  `colstore_loadcol_buffer`(1), `colstore_initialise_shutdown`
  (2, `firstFree orig=0 rev=1`), `wave166` LoadCol/
  LoadAllCollision(2), `batch7/case_batch7_collision`(2,
  `count=33`), `batch_small/bs_cstore_load_all_bounding`(1),
  `collision_misc/reset_made_invisible`(1, 10/15 fail),
  `wave33/w33_cache_start`(1, `loading orig=1 rev=2`).
- Dua sub-pola: (a) diff sentinel/padding (`ff/5a` vs `00/a5`)
  — INFERENSI adapter prefill vs ctor rev menolkan field yang
  orig biarkan; putuskan per field dari disasm, jangan
  longgarkan compare global. (b) kandidat source nyata:
  `bs_ccollision_init` alloc `newArr size orig=1200 rev=1152`
  (48 link × 24B di `Collision.cpp:178` vs 1200 = 50×24 atau
  elemen 25B — cek disasm `CCollision::Init` 0x39C2C0) dan
  `firstFree` (rev `m_nFirstFree=0` lalu `AddColSlot`
  menggesernya jadi 1; orig tetap 0).
- File: `test_wave17.cpp`, `test_wave18.cpp`, `test_wave20.cpp`,
  `test_wave33.cpp`, `test_wave166.cpp`, `test_batch7_sisa.cpp`,
  `test_batch_small.cpp`; source kandidat
  `source/game/Collision/{Collision,ColModel,ColStore,ColAccel}.cpp`.
- Urutan: sesudah cluster 1; mulai dari case 1-fail
  (`colstore_required`) lalu pola sentinel bersama.

### 3. Collision world/camera — crash seed sektor/entity (18 baris)

- `batch2_small`: 8 crash sig11 (SphereCastVsEntity/Caches,
  CheckCameraCollision Buildings/Vehicles/Objects, CheckPeds,
  BuildCacheOfCameraCollision, CameraConeCast) + 1 fail
  (`b2_check_camera_peds`, `isPlayerSink` hilang).
- `collision_core`: 3 crash (`collision_line_of_sight` 3 baris,
  `collision_triangle_planes_cache` 4, `collision_process_col_models`
  1 — ProcessColModels 7140B, fungsi terbesar di sisa ini).
- `batch3_small/b3_sphere_vs_entity`: fail 11/37, log beda @3
  (`getLinkPtrSink` rev vs ret orig).
- Fix: adapter berat — seed sektor dunia/entity/model-info/
  cache + sink GOT; perlu mode diag per case untuk tahu sisi
  mana crash (orig/rev) sebelum menyentuh source. BELUM
  TERBUKTI adapter vs source untuk semua crash ini.
- Urutan: **terakhir** — termahal, dan seed-nya terbantu pola
  cluster 2 (cache/link CCollisionData).

### 4. Singleton wave — 1 fail boundary/NaN per case (15 baris)

`wave70` can_add/near_camera, `wave71` mission/upside
(+bug_recv crash), `wave72` key_load/fade_alpha, `wave74`
panel_damage, `wave76` bugstar_config, `wave77` prune_refs
crash, `wave112` pool_dtor_octtree, `wave67` timecycle_update
(slot GOT), `wave50` audio_dtor (slot GOT, 17 fail),
`wave47` MainGameFunc (cameraSize seed `{0,0,1920}` vs
`{0,1920,1080}`), `batch5_small/b5_cnetwork_pc_d0` crash.
Signature dominan: ekspektasi adapter vs quirk orig di batas
NaN/negatif/overrun (`ret orig=0 rev=1` dsb) — per case
putuskan dari disasm: fix source quirk atau koreksi
ekspektasi, jangan dua-duanya. File per wave terpisah
(`test_waveNN.cpp`) sehingga aman diparalelkan per worker.
Urutan: paralel dengan cluster 2 (file tak bertabrakan).

### 5. wave29 — Skeleton/pools/math (21 baris)

- `w29_misc_math`(8, 18/167 fail; `GetZVal orig=1.069
  rev=-3.445` — INFERENSI seed statics `ext_ms_fFarClipZ/
  NearClipZ` tak sama antar sisi), `w29_skeleton_input`(7,
  3/1060 fail; tabel `RsKeyFromScanCode orig=91 rev=123`),
  `w29_pools_moving`(6, crash — Is*PointerValid + CPtrList
  dtor; seed pool).
- File: `test_wave29.cpp`; source `Skeleton.cpp`,
  `MiscFree7.cpp`, `PoolsTemplate.cpp`. Urutan: sesudah
  cluster 1 (pola seed statics yang sama).

### 6. gameanim8 + heap (10 baris)

`gameanim8_furniture`(4, ctor diff@20 — pola sentinel
cluster 2), `gameanim8_render_statics`(5, 12/76 fail;
`UpdateDayNightBalanceParam orig=0.4917 rev=0.5` — seed
waktu/statics), `gameanim/heap_blockdata_queries`(1).
File `test_wave17.cpp` — **tabrakan file dengan cluster
1/2**, jadi satu worker untuk ketiganya atau serialkan.
Urutan: gabung gelombang cluster 2.

### 7. gameother besar — gdtor stride, d0, securom (30 baris)

- `bgo_gdtor_a`(8, 1 fail: sink `CPtrListSingleLinkFlush`
  hilang di rev), `bgo_gdtor_b`(7, offset array beda:
  `m_aMarkerArray+5704` orig vs `+5768` rev, Δ64),
  `batch4_gdtor_l03`(4, `aGarages+12056` vs `+11972`, Δ84) —
  INFERENSI stride/elemen array rev beda dari orig; cek
  ukuran elemen per TU dari disasm sebelum ubah seed.
- `bgo_d0_deleters`(6, crash — deleting-dtor widget/bugstar/
  handobject/emergencyped), `bgo_securom_pad`(2, urutan sink
  sprintf vs AsciiToGxtChar), `bgo_rs_model_texture_path`(1,
  string `models/gta3/` vs `models/gta3/i`), `matrix_free_ops`
  (2, 30060 checks/2 fail diff@20 — padding, pola cluster 2a).
- File: `test_batch_gameother.cpp`, `test_batch4_gameplatform.cpp`.
  Urutan: sesudah cluster 1 (GOT/seed yang sama), sebelum 3.

### 8. IK — crash segar batch45 (6 baris, 12 case)

`animation_wave15` ikchain SetupBones/Update +
ikmanager CanAccept/CanAcceptLookAt/LookAt/PointArm, semua
crash sig11 di batch45 (hasil terbaru di seluruh sisa ini,
jadi bukan basi). Varian `_v` mengklaim baris yang sama —
keduanya harus pass (veto). Fix: seed ped/bone/frame-data
di `test_wave15_anim.cpp`; diag sisi crash dulu. Urutan:
sebelum cluster 3, sesudah 5 (pola seed ped).

### 9. Plafon jujur — 27 fragmen `e843419@…` (jangan diklaim)

TERAMATI (verdict `proposals/batch8/B-gdtor-fragmen.md`,
masih berlaku): 27 baris 8B = 1 instruksi + `b` ke tengah
fungsi induk; badan rev `NoSourceFree.cpp` berakhir `ret`.
Bukan fungsi yang bisa dipanggil A/B; mengklaimnya
menggelembungkan verified melebihi bukti. Plafon Game/Other
tanpa perubahan kebijakan klaim: **593/620**. Sisa 146 =
119 terklaim (cluster 1/4/5/6/7/8) + 27 plafon ini.

## Catatan veto & paralelisasi

- Case multi-simbol (terbesar `collision_data_pure` 10,
  `bgo_gdtor_a` 8, `w29_misc_math` 8): satu fail menahan
  semua baris case itu; apply wajib `--veto` agregat semua
  file run yang sama (pola batch25+), termasuk varian `_v` IK.
- Tabrakan file worker: `test_wave17.cpp` = cluster 1+2+6;
  `test_batch_gameother.cpp` = 1+7; `test_batch2_small.cpp`
  = 1+3. Cluster 4 (per-wave) dan 8 aman paralel penuh.
- Estimasi urutan yield (INFERENSI, bukan janji): baseline
  cluster 0 → 1 (~41 baris terbuka) → 4+6+2 (~66) → 7+5+8
  (~57) → 3 (18) → sisa plafon 27. Total terklaim 182 baris
  Collision+Game/Other; tidak ada klaim verified dari
  pemetaan ini.
