# Batch60 dorman-lain — triase core15/world2/events/models/wave30/wave55

Basis: hasil batch59 `~/workspace/gtasa-results/2026-12-22-batch59/`,
HEAD f99ea01. Worker ini hanya mengedit file yang diizinkan;
`cases.inc` regen oleh integrator. Tidak ada klaim verified —
verified hanya dari rerun A/B perangkat koordinator.

## Kepemilikan grup (grep DT_TEST)

| grup | batch59 | pemilik case | diizinkan edit? |
|---|---|---|---|
| core15 | 316 pass / 1 fail / 22 crash (339) | test_wave15_core.cpp | ya |
| world2 | 124 / 1 / 6 (131) | **test_platform_world.cpp** | **tidak — catat saja** |
| events | 54 / 0 / 1 (55) | test_events.cpp (54) + **test_wave25.cpp (1 crash)** | crash-nya tidak |
| models | 17 / 0 / 2 (19) | test_models_misc.cpp (16) + **test_wave25.cpp (3, 2 crash)** | crash-nya tidak |
| wave30 | 5 / 1 / 1 (7) | test_wave30.cpp | ya |
| wave55 | 2 / 6 / 0 (8) | test_wave55.cpp | ya |

## core15 (test_wave15_core.cpp) — 339 → 318 case

- **Pensiun veto 19 case base** non-pass yang varian `_v`-nya pass
  batch59 (klaim `_v` tetap, rerun pass tidak lagi ter-veto):
  math_0_7/1_1/1_2/1_4/2_4 (FindPlayer*/GetFilename),
  cam_11_1 (LookLeft), player_30_0/1 (CPlayerPedData dtor),
  entity_31_0/31_3/31_4/32_0/32_1/32_7/33_7 (RemoveLighting/
  CDummy dtor/ReleasePickedUpObject), matrix_34_1/36_6/38_7
  (QuadTree AddItem/CPtrListDoubleLink Flush/
  RemoveReferencesToPlayer), core_41_2 (RemoveVehiclePedLights).
- **sortLODs `_v` crash — akar seed (TERAMATI source):**
  `vertexBufferRef` di-seed integer kecil 1/2, padahal itu handle
  `ArrayState*` yang dideref `emu_ArraysGetID` di +0x30
  (GPUresource; ImplArrays.cpp/ArrayState.h). Seed diperbaiki:
  menunjuk fake ArrayState di arg buffer, GPUresource = pointer
  palsu berbeda per argumen (id arg0 < arg1 kedua sisi).
  Case base (pass) + `_v` dipertahankan.
- **CWeaponInfo::Initialise — pensiun base/`_v`/`_w`** (semua crash;
  `_w` fixture file relatif cwd tidak cukup: cabang asset
  OS_FileOpen menderef AAssetManager null, pola wave13) →
  **varian `_x` mode 3** dengan lapisan file hud45 penuh:
  GOT-patch `AAssetManager_open`→nullptr kedua DSO,
  `AND_FileInitialize` per sisi/iter, `StorageRootBuffer`=sandbox/,
  `BasePath`="", `ms_dirName`/`ms_rootDirName` nol,
  `fileDataArea`=0, WEAPON.DAT kosong asli di sandbox
  (ejaan backslash literal + slash, ditulis ulang per sisi/iter).
  File kosong: LoadLine EOF, loop parse dilewati, yang dibandingkan
  default Initialise di aWeaponInfo + aim offsets (snapshot yang
  sudah ada). BELUM TERBUKTI sampai rerun.

## wave55 (test_wave55.cpp) — 8 case tetap

- **transition/shake/mirror fail hanya slot GOT orig hilang**
  untuk 3 sink self-call satu TU (StartTransition,
  ProcessShake(float), CopyCameraMatrixToRWCam; slot rev ada).
  Fallback **entry-hook** orig: branch absolut
  `ldr x16,#8; br x16; .quad recorder` (LR/argumen utuh,
  recorder menggantikan sink sepenuhnya, byte asli direstore
  saat Sides mati). mprotect ditolak → setup fail eksplisit
  seperti sebelumnya. BELUM TERBUKTI sampai rerun.
- **sound_distances 6 fail = lane entIn saja** (orig meneruskan
  lokal entity tak terinisialisasi: log batch59 entIn=BADPTR vs
  rev null). entIn tidak lagi dibandingkan, dilabeli di recorder;
  recorder tetap menimpa `*entity` dengan preset.
- **draw_borders = divergensi source rev, BUKAN adapter**
  (TERAMATI log batch59): rect bawah orig
  `CRect(0, height-bar, width, height)` = (0,525,800,600),
  rev `CRect(0, height, width, height-bar)` = (0,600,800,525).
  Ekspektasi adapter dikoreksi ke urutan orig; case tetap fail
  sampai integrator memperbaiki
  `source/game/Core/Camera.cpp` DrawBordersForWideScreen
  (di luar izin edit worker ini). Tidak dimasking.

## wave30 (test_wave30.cpp) — 7 → 15 case (8 diag tanpa klaim)

- jccoefct compress_output crash + jctrans compress_output
  fail 6/36 batch59, tanpa skenario teridentifikasi
  (firstFail hanya nama rev). Triase: label per-skenario di
  semua check, `CmpLog` melaporkan lane log pertama yang beda
  (indeks + nilai orig/rev) dan ukuran log, plus **8 case diag
  per skenario** (`w30_diag_jcc_co0..3`,
  `w30_diag_jctrans_co0..3`, tanpa klaim simbol) untuk
  mengisolasi crash/fail pada rerun. Dua case klaim
  address-qualified tetap satu-satunya klaim baris itu.
  Akar crash/fail BELUM TERBUKTI — rerun diag yang menentukan.

## world2 — TIDAK diedit (pemilik test_platform_world.cpp)

- `streaming_statics_7` + `_7_f` + `streaming_diag_init_rev*`
  (3 diag) crash: `CStreaming::Init` rev crash bahkan tanpa
  pieces — kandidat lapisan file/streaming belum ter-seed
  (pola hud45 seperti WeaponInfo `_x` di atas). Rekomendasi
  pemilik file: seed file layer + pisahkan Init per tahap.
- `glass_shadows_wind_fx_2` crash (6 simbol dalam 1 case):
  split per simbol seperti streaming_statics_7_a..f.
- `sprite_gxt_geometry_4` fail 53/275, firstFail
  `IsPointInsideLine (orig=0 rev=1)`: kandidat divergensi
  tanda/arah di source OcclusionFree.cpp (fnmsub) atau tuple
  adapter di luar domain; perlu tuple pertama yang beda
  dilog pemilik file sebelum menyimpulkan.

## events/models — crash di test_wave25.cpp, TIDAK diedit

- `events_compute_simple` crash (23 Compute*Response dalam
  1 case): split per fungsi/diag per entry agar crash
  terisolasi ke 1 simbol, bukan 23.
- `models_max_passengers` crash (1 simbol): offset adapter
  cocok header (vehType 0x6C/handlingId 0x7A/numDoors 0x7C/
  structure 0x90, TERAMATI); kandidat resolusi global
  `mod_HandlingManager`/`ms_modelInfoPtrs` sisi rev atau
  skenario doors=0 → m_positions. Split per skenario diag.
- `models_material_atomic_cb` crash (9 simbol): split per
  callback; kandidat MoveObjectsCB (RpAtomicSetFrame list RW)
  / SetupLightFlags.

## Syntax-check

`g++ -fsyntax-only -std=c++17` lolos untuk
test_wave15_core.cpp, test_wave30.cpp, test_wave55.cpp
(host; elf.h Elf64 tersedia). test_events.cpp /
test_models_misc.cpp tidak diubah (semua case-nya pass
batch59; crash grupnya milik test_wave25.cpp).
