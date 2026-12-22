# Batch67 — AUDIT TAK-TERKLAIM / SISA BELUM-VERIFIED (read-only)

Basis TERAMATI: HEAD `a91f7cb`, verified **16.079/18.265
(88,03%)**, sisa **2.186** baris `reversed`. Audit ini hanya
membaca file; tidak ada edit kode/file lain, perangkat, build,
atau commit. Working tree saat audit berisi edit batch67 worker
paralel, jadi klaim `DT_TEST` diparse dari **HEAD** (`git show`),
bukan dari disk.

## Metode

- Sisa = baris `status != verified` di
  `ledger/functions-arm64.csv` (18.265 baris; hitungan per baris
  ledger, bukan nama unik — ada nama mangled duplikat, mis.
  `__cxx_global_array_dtor` ×32 baris).
- Silang `ledger/status-overrides.csv` (18.256 baris: 16.079
  `verified` + 2.177 `reversed`, termasuk 26 kunci qualified
  `mangled@0xADDR` dan 3 kunci bare jpeg duplikat): lookup
  qualified-dulu-lalu-bare per baris ledger menghasilkan
  **0 mismatch status** dan 0 baris tanpa override. Selisih
  2.186 vs 2.177 murni efek baris duplikat/qualified, bukan
  drift ledger.
- Klaim = daftar mangled di `DT_TEST(...)` pada
  `device-test/native/tests/*.cpp` **di HEAD**, regex persis
  `device-test/tools/gen_includes.py`: 241 file, **14.254 case,
  24.359 instans klaim, 298 grup**, 0 klaim tak ter-resolve,
  **18.236 baris ledger terklaim, 29 tak-terklaim**. Semua
  16.079 verified terklaim; 0 verified tak-terklaim.
- Pass/veto tidak ada di ledger (notes sisa semuanya
  `device A/B pending`, 0 `device A/B pass`), jadi kelas
  (a)/(b) dihitung dari arsip hasil A/B
  `~/workspace/gtasa-results/`: r17, r18, run penuh
  `2026-12-19-58cd5be`, batch34–66 (+batch59-dormant).
  Simbol hasil di-resolve ke baris ledger yang sama seperti
  klaim (qualified eksak, bare unik).
  - **(a) pernah pass tapi ter-veto** = terklaim, belum
    verified, dan ≥1 case pengklaimnya berstatus `pass` di
    arsip, tetapi raise-nya terhalang case non-pass pengklaim
    yang sama (veto `apply_verified.py --veto`) — atau, 1
    kasus, pass tanpa raise (anomali di bawah).
  - **(b) belum pernah pass** = terklaim, belum verified, dan
    tidak ada `pass` di seluruh arsip r17–batch66. Batas
    jujur: pass yang hanya terjadi sebelum arsip r17 dan
    ter-veto saat itu akan terbaca (b); tidak ada bukti
    per-simbol untuk menyangkalnya dari file yang ada.
  - **(c) tak-terklaim** = tidak ada case `DT_TEST` di HEAD
    yang mengklaim barisnya.

## Ringkasan sisa 2.186

| Kelas | Jumlah | Arti |
|---|---:|---|
| (a) pernah pass, ter-veto | **17** | 16 pass+non-pass pada bukti terakhir + 1 pass-only anomali |
| (b) terklaim, belum pernah pass (arsip) | **2.140** | masalah fixture/badan, bukan ketiadaan adapter |
| (c) tak-terklaim | **29** | plafon inventaris 18.236/18.265 (99,84%) |
| **Total sisa** | **2.186** | 17 + 2.140 + 29 |

Bukti terakhir per baris sisa: non-pass-only 2.140,
pass+veto 16, pass-only 1, tanpa bukti arsip 29 (persis kelas
(c) — ketiganya cocok). Dari 2.157 sisa terklaim, hanya
**339** yang grup pengklaimnya ikut rerun batch66 (39 grup);
**1.818 dorman** (grupnya tidak jalan di batch66) dan bukti
terakhirnya tersebar: run penuh 19 Des 1.127, batch34 280,
a61c600 195, batch47 184, batch42/43/39/fb6169a 32.
Artinya frontier aktif batch66 hanya menyentuh ±15% sisa;
massa sisa adalah grup dorman yang belum pernah pass.

## Per scope

| Scope | Total | Verified | Sisa | (a) veto | (b) never-pass | (c) tak-terklaim |
|---|---:|---:|---:|---:|---:|---:|
| game | 16.157 | 14.351 (88,82%) | 1.806 | 14 | 1.763 | 29 |
| library | 2.108 | 1.728 (81,97%) | 380 | 3 | 377 | 0 |
| **total** | **18.265** | **16.079** | **2.186** | **17** | **2.140** | **29** |

## Per subsystem

| Subsystem | Total | Verified | Sisa | (a) | (b) | (c) |
|---|---:|---:|---:|---:|---:|---:|
| RenderWare | 2.341 | 1.933 | 408 | 0 | 408 | 0 |
| Library/CRT | 2.108 | 1.728 | 380 | 3 | 377 | 0 |
| World/Streaming | 887 | 623 | 264 | 9 | 254 | 1 |
| Core/Math | 1.364 | 1.161 | 203 | 0 | 202 | 1 |
| Game/Other | 620 | 480 | 140 | 0 | 113 | 27 |
| Audio | 820 | 681 | 139 | 0 | 139 | 0 |
| Platform/Input | 991 | 853 | 138 | 3 | 135 | 0 |
| Entity/Physics | 156 | 60 | 96 | 0 | 96 | 0 |
| Ped | 896 | 804 | 92 | 0 | 92 | 0 |
| Vehicle | 749 | 671 | 78 | 2 | 76 | 0 |
| Collision | 148 | 85 | 63 | 0 | 63 | 0 |
| FX | 437 | 393 | 44 | 0 | 44 | 0 |
| Weapons | 101 | 60 | 41 | 0 | 41 | 0 |
| Models | 223 | 188 | 35 | 0 | 35 | 0 |
| Tasks | 3.852 | 3.824 | 28 | 0 | 28 | 0 |
| Events | 929 | 909 | 20 | 0 | 20 | 0 |
| AI/Population | 32 | 21 | 11 | 0 | 11 | 0 |
| Animation | 277 | 271 | 6 | 0 | 6 | 0 |
| HUD/UI | 1.147 | 1.147 | 0 | 0 | 0 | 0 |
| SaveLoad | 159 | 159 | 0 | 0 | 0 | 0 |
| Camera / Mobile UI / Scripting | 28 | 28 | 0 | 0 | 0 | 0 |

## Per library (scope library, bucket `tools/generate_ledger.py`
dari `source_file_dwarf`)

| Library | Total | Verified | Sisa | (a) | (b) | (c) |
|---|---:|---:|---:|---:|---:|---:|
| OpenAL Soft | 424 | 336 | 88 | 1 | 87 | 0 |
| jpeg | 210 | 128 | 82 | 1 | 81 | 0 |
| mpg123 | 272 | 211 | 61 | 0 | 61 | 0 |
| nv libs | 160 | 114 | 46 | 0 | 46 | 0 |
| war_media | 50 | 10 | 40 | 0 | 40 | 0 |
| OSWrapper Android | 168 | 135 | 33 | 0 | 33 | 0 |
| global ctors / other | 143 | 131 | 12 | 0 | 12 | 0 |
| libpng | 438 | 432 | 6 | 0 | 6 | 0 |
| OSWrapper base | 76 | 70 | 6 | 0 | 6 | 0 |
| zlib | 76 | 73 | 3 | 0 | 3 | 0 |
| OSWrapper other | 3 | 1 | 2 | 1 | 1 | 0 |
| game service | 88 | 87 | 1 | 0 | 1 | 0 |

## Kelas (a): 17 pernah-pass ter-veto, terurai

Segar dari batch66 (6) — sudah ditangani slice batch67
vehicle/platform/library yang berjalan:

| Simbol | Pass | Veto batch66 |
|---|---|---|
| `CHeli::GenerateHeli` (e354) | `_ar` mode-23 | 22 varian lama crash |
| `CTrain::CreateMissionTrain` (e380) | `_ar` mode-23 | 18 crash + 4 timeout lama |
| `CEntryExit::TransitionFinished` | `_ad` | 8 varian lama crash |
| `CShopping::Init`, `CRoadBlocks::Init` | `_ad` | masing-masing 2 varian lama crash |
| `JPegDecompressToVramFromBuffer` | `jpeg_vram0` | `jpeg_vram1` fail 1 |

Dorman (11) — belum disentuh slice mana pun di batch67:

| Simbol | Bukti pass | Veto |
|---|---|---|
| 9 simbol shadow World/Streaming: `CShadowCamera` ctor C1/C2, `GetRwRenderRaster`, `GetRwRenderTexture`, `RasterBlur`, `CRealTimeShadow` ctor C1/C2, `GetShadowCamera`, `CStaticShadow::Free` | case curated `worldaudio/wa04_w19_shadowcamera` (5), `wa04_w19_realtimeshadow` (3), `wa04_w19_free` (1) pass 19 Des | case generik `wa04_ctor_getters_free` (13 simbol) fail run yang sama; grup `worldaudio` (26 case, 26 sisa) tidak jalan lagi sejak itu |
| `alcRenderSamplesSOFT` (OpenAL) | `wave15al/w15_al_misc_render_0_w` pass batch39 | varian base `w15_al_misc_render_0` fail batch39; grup dorman sejak itu, satu-satunya sisa grupnya |
| `__cxx_global_array_dtor@0x232464` (OSWrapper other) | `batch8/b_gdtor_pointers` pass 19 Des (244 checks) — **pass-only, tanpa veto teramati** | tidak ada override qualified untuk baris ini; raise-nya terlewat/tertolak saat itu (INFERENSI: veto name-only bare-vs-qualified di agregat run penuh). Anomali ledger, bukan masalah fixture |

## Kelas (c): 29 tak-terklaim (504 byte, semua game)

- 27 fragmen `e843419@…` Game/Other, 8 byte masing-masing
  (216 byte) — tanpa simbol asli untuk di-dlsym.
- `CPlayerSkin::RenderFrontendSkinEdit()` 0x6D5A64, 284 byte,
  World/Streaming.
- `IdleThread(void*)` 0x4D7B84, 4 byte, Core/Math.

Tidak berubah dari inventaris batch24 (`RUN-PLAN-BATCH.md`):
tidak ada adapter rutin jujur atas 29 ini; jalurnya
reklasifikasi kebijakan (keputusan Farhan), bukan slice
batch68. Plafon verified tanpa keputusan itu: **18.236**.

## Cocok dengan frontier batch66

| Slice batch66 | Klaim frontier | Angka audit HEAD | Cocok? |
|---|---|---|---|
| hud | pensiun veto 378 + mode-27; 656 simbol hud_wave15 semua verified | HUD/UI sisa **0**; grup `hud_wave15` 1.259 case/656 simbol, 0 belum-verified; crash40/fail15 batch66 semuanya di simbol verified | ya — plafon klaim +0, murni pensiun veto |
| vehicle | e354/e380 pass mode-23, veto lama 44 case | Vehicle sisa 78 = (a) **2** persis e354/e380 + (b) 76 di grup lain; grup `vehicle_wave14` sisa tepat 2 | ya |
| platform | `_ad` 3 pass, 7 never-pass | Platform/Input sisa 138 = (a) **3** persis `_ad` + (b) 135; grup `platform15` sisa 10 = 3 veto + 7 never-pass persis | ya |
| animation | cutscene_23/31 crash, 33/35 fail | Animation sisa 6 = 4 cutscene itu (grup `animation_wave15`) + 2 D0 dorman `batch_small` (`CAnimatedBuilding`/`CAnimBlendAssociation` D0, fail 19 Des) | ya, +2 di luar frontier |
| renderware | normBuf/snapx/guard; grup `renderware` 27p/16f/7c/1t | RenderWare sisa **408**, semua (b); grup `renderware` 111 sisa/51 case, sisanya 297 dorman di grup RW lain | ya — slice aktif hanya 111 dari 408 |
| save | e62 pass, e61 pass, diag probe | SaveLoad sisa **0**; grup `save_wave15` 0 belum-verified | ya — tuntas, sisa kerja pensiun probe |
| library | storage tunggal; sisa 380 | Library sisa **380** = (a) 3 + (b) 377; yang grupnya jalan batch66 hanya 13 (batch2/3/4/5), **367 dorman** | ya — frontier library menyentuh 13 dari 380 |
| dorman | events/models/wave92/93/111 tuntas | kelima grup 0 belum-verified; tapi Events sisa 20 ada di `wave85/94/95/96/97` (jalan batch66, mayoritas fail/crash) dan Models sisa 35 di grup dorman (`batch2_small`, `wave57/58/108/134`, `batch_small`) | ya untuk grupnya; subsystem-nya belum tuntas |
| audio / coremath | audio 0 tak-terklaim; coremath plafon +94 | Audio sisa 139 semua (b) terklaim; Core/Math sisa 203 = (b) 202 + (c) 1 (`IdleThread`) | ya |

## Massa dorman terbesar (grup pengklaim, simbol unik)

Grup dorman = tidak ikut rerun batch66. Hanya 4 sisa terklaim
yang diklaim >1 grup, jadi angka antar-grup praktis aditif.

| Grup | Case | Sisa (b, kecuali worldaudio) | Bukti terakhir |
|---|---:|---:|---|
| `ped_wave12` | 657 | **89** (Ped 89 dari sisa subsystem 92) | run penuh 19 Des: crash-dominan (351 crash/42 timeout/21 fail instans case atas 89 simbol) |
| `batch` | 23 | 74 (library 57 + vehicle/weapons 14 + lain 3) | batch34 |
| `wave24` | 18 | 73 (RenderWare) | a61c600 |
| `batch2_gameplatform` | 68 | 68 (CCarCtrl 39, CCheat 17, lain 12) | batch34, **semua fail** (0 crash) |
| `batch4world` | 66 | 60 (World/Streaming) | batch47 |
| `library` | 22 | 52 | run penuh 19 Des |
| `w22pipe` | 12 | 47 (RenderWare) | a61c600, semua crash |
| `world_postfx` | 18 | 43 | dorman |
| `wave29` / `wave31` / `wave32` | 11/13/7 | 41 / 40 (FX) / 40 (library) | dorman |
| `platform` | 153 | 37 (Platform/Input di luar platform15) | dorman |
| `wave27` / `wave28` / `w22rq` | 12/12/10 | 36 / 31 / 27 (RenderWare) | 19 Des / a61c600 / 19 Des |
| `worldaudio` | 26 | 26 = (a) 9 + (b) 17 | run penuh 19 Des |

Keluarga RenderWare dorman (`wave24`+`w22pipe`+`wave28`+
`w22rq`+`wave27`) = **214 sisa dalam 62 case** multi-simbol;
total RW dorman 297 dari 408.

## Rekomendasi slice batch68 (terbesar yang jujur)

Urutan ini plafon, bukan janji delta: verified hanya naik
dari rerun A/B perangkat bersih tanpa veto, per aturan
integrator yang sama.

1. **Pensiun veto dorman kelas (a) — plafon +11, termurah.**
   `worldaudio`: pensiun/split case generik
   `wa04_ctor_getters_free` yang memveto 9 simbol shadow yang
   case curated-nya sudah pass; `wave15al`: pensiun varian
   base `w15_al_misc_render_0`; `batch8`: rerun
   `b_gdtor_pointers` + apply qualified
   `__cxx_global_array_dtor@0x232464` (cek veto name-only).
   Tiga grup kecil (26 + 89 + grup batch8), bukti pass sudah
   ada; syaratnya hanya rerun bersih sesudah veto pensiun.
2. **`ped_wave12` — slice dorman satu-grup terbesar, plafon
   +89.** Menutup 89 dari 92 sisa Ped sekaligus; `ped_wave13`
   sudah 493/493 pass batch66 jadi pola fixture ped terbukti
   di grup saudaranya. Ekspektasi jujur: bukti terakhir
   crash-dominan dari 19 Des, jadi ini triage fixture
   bertahap (CPed 40, CPlayerPed 17, CPedIntelligence 12,
   CPopulation 12), bukan satu rerun langsung hijau.
3. **Keluarga RenderWare dorman — terbesar sebagai keluarga,
   plafon +214** (`wave24` 73 dulu, lalu `w22pipe` 47,
   `wave28` 31, `w22rq` 27, `wave27` 36), melengkapi slice
   `renderware` aktif (111) menuju sisa RW 408. Risiko:
   case multi-simbol crash/fail, satu case gagal memveto
   banyak simbol sekaligus; urut per grup, jangan digabung
   satu agregat veto besar.
4. **`batch2_gameplatform` — plafon +68, semua fail tanpa
   crash** (CCarCtrl 39 + CCheat 17): triage log-diff
   kemungkinan lebih murah daripada slice crash-dominan,
   tapi bukti terakhir batch34 sehingga firstFail bisa
   bergeser jauh.

Yang **tidak** direkomendasikan sebagai slice klaim baru:
hud/save/audio15/events/models/dorman (0 sisa di grupnya,
kerja pensiun veto saja), dan 29 tak-terklaim (jalur
reklasifikasi kebijakan Farhan; plafon tetap 18.236 sampai
keputusan itu ada).

## Batas audit

- Kelas (b) = "tidak ada pass di arsip r17–batch66", bukan
  bukti mutlak belum pernah pass sebelum arsip itu.
- Angka grup dorman memakai klaim HEAD; edit batch67 worker
  paralel di working tree (pensiun veto hud/vehicle/platform,
  dll.) belum masuk hitungan dan akan mengubah angka grup
  terkait sesudah integrator rerun.
- Tidak ada klaim verified dari dokumen ini.
