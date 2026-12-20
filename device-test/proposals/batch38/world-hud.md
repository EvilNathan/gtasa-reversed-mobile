# Batch38 slice D — Sisa unverified World/HUD/Ped/Vehicle/Tasks/Animation

HEAD `a61c600`, verified 14.098/18.265 (77,19%). Analisis HOST
saja: ledger HEAD + hasil `2026-12-19-58cd5be` + rerun batch34 +
proposals batch36/37. Rerun batch35–37 untuk slice ini BELUM
jalan (hasil `2026-12-21-a61c600` hanya batch25 diag 3 case) —
semua fix batch35–37 di bawah statusnya BELUM TERBUKTI di
perangkat. Tidak ada source/file bersama disentuh, tidak
commit/push/ADB. Label: TERAMATI / INFERENSI / BELUM TERBUKTI.

## Angka slice (TERAMATI, hitung ulang ledger HEAD)

Sisa slice = **1.137 baris** dari 4.167 sisa total (27,3%):
World/Streaming 367, Vehicle 268, Ped 225, HUD/UI 216,
Tasks 39, Animation 22. Plafon bila slice habis: 15.235
(83,4%) — bukan target realistis, lihat estimasi.

Bucket per nama unik (1.131; 6 baris nama duplikat), status
terbaik di hasil terakhir. Gate = fail setup/slot-GOT/checks≤4
(badan belum jalan); body = fail log/state badan jalan.

| Subsistem | veto pass+nonpass | gate | body | crash-only | lain |
|---|---:|---:|---:|---:|---:|
| World/Streaming | 10 | 161 | 142 | 50 | 3 |
| HUD/UI | 56 | 0 | 1 | 157 | 0 |
| Ped | 36 | 3 | 17 | 164 | 3 |
| Vehicle | 35 | 45 | 38 | 148 | 1 |
| Tasks | 7 | 0 | 9 | 23 | 0 |
| Animation | 0 | 0 | 2 | 20 | 0 |

Sisa eksklusif per grup pemblokir (baris, di luar 150 veto):
hud_wave15 158, vehicle_wave14 153, ped_wave13 95,
ped_wave12 89, batch4world 65, world_postfx 60,
batch3world 39, wave23 37, batch2world 36,
pedvehicle_water_train 23, animation_wave15 20,
worldaudio 17, tasks_wave11 15, ws01 14, batchworld 11,
tasks_wave10 11, batch5world 7.

## Cluster 1 — Veto varian usang: 150 baris, termurah

TERAMATI pola persis: varian fixture kaya lulus, varian
generik lama crash, `--veto` memblokir semuanya. HUD 55
exact: `_z` (mode-5 enriched) pass, base/`_v`/`_w`/`_x`/`_y`
crash (mis. AudioScreen ctor, CWidget::Visualize). Ped 36:
base pass, `_v` crash. Vehicle 35: `_x` pass, base/`_v`/`_w`
crash. Tasks 7: base pass. World 11 (termasuk name-only
gdtor). Total exact raksasa 133, cocok batch34 §b.

Fix konkret (keputusan koordinator dulu, jangan apply
parsial diam-diam):

1. Untuk simbol yang varian kayanya pass, pensiunkan varian
   generik superseded dari klaim: hapus entri DT_TEST
   base/`_v`/`_w`/`_x`/`_y` simbol itu, sisakan varian
   lulus; atau turunkan varian crash jadi diag 0-klaim
   agar regresi fixture tetap terpantau tanpa memveto.
   Justifikasi jujur: crash varian generik sudah
   terdiagnosis akar fixture-nya di header adapter
   (test_wave15_hud: registered[] kosong, renderQueue
   null, pure-virtual, FILE* null) — bukan bukti badan
   rev salah. Bila koordinator tidak menerima justifikasi
   itu per keluarga, alternatifnya perbaiki fixture
   varian generik sampai tidak crash, jauh lebih mahal.
2. Rerun subset 4 grup (hud_wave15 `_z`, ped_wave13 base,
   vehicle_wave14 `_x`, tasks_wave11 base) + apply
   multi-file `--veto` seperti biasa.

Estimasi: **+110–140** (dari 150; sisanya name-only gdtor
dan simbol yang rerun-nya berubah). Ini kenaikan terbesar
per satuan kerja di slice ini.

## Cluster 2 — World gate/setup: ±158 baris, fix sudah di tree

batch4world 65 + batch3world 39 + batch2world 36 +
batchworld 11 + batch5world 7, mayoritas fail checks=1–4
(setup/slot GOT/sink), badan belum pernah jalan. Fix-nya
sudah masuk batch35 (batch4world staticLocal/overlap),
batch36 (typo mangled, nama sink, revName `_ZL…`, sink
Interior direct-bl keluar recorder, gd1 CStreaming,
StreakVertices storage), batch37 (CrossProduct keluar
recorder, want model, konteks log-beda). Yang kurang hanya
rerun perangkat.

Fix konkret: tidak ada kode baru sebelum rerun. Urutan
rerun: batch4world → batch3world → batch2world →
batch5world → batchworld, lalu triase lapis berikutnya
dari firstFail baru (konteks log batch37 membuat akar
terbaca). Jangan tebak seeding sebelum hasil itu.

Estimasi jujur: gate terbuka ≠ pass; pengalaman lapis
batch34–37, 30–50% simbol gate lulus di lapis pertama
sesudahnya. **+50–80**, BELUM TERBUKTI sampai rerun.

## Cluster 3 — Crash-only raksasa: 541 baris, terbesar absolut

hud_wave15 158 + vehicle_wave14 153 + ped_wave12/13 184 +
tasks 26 + animation 20 (eksklusif, di luar veto). Per
class crash-only: CPed 39, CClothesBuilder 24, CPlayerPed
16, CPopulation 11, CPedIntelligence 10; CVehicle 28,
CBike 20, CAutomobile 19, CHeli 11, CBoat/CMonsterTruck/
CTrailer/CTrain 9; HUD (tanpa class) 34, CMenuManager 20,
MobileMenu 13, CLoadingScreen 9; CCutsceneMgr 12,
CMemoryHeap 4, CAnimManager 3.

INFERENSI akar (dari batch36/37 + header adapter): badan
menyentuh state hidup — GL/font/file/cloud/audio (HUD),
clump/world/streaming + ctor/dtor subclass (Vehicle),
ped intelligence/population/clothes texture (Ped),
file cutscene/anim (Animation), ped+vehicle+anim
sekaligus (Tasks car-enter/swim/player-on-foot). Sebagian
jujur tidak bisa di-A/B tanpa infra live; jangan klaim
fixture murah.

Fix konkret berurutan:

1. **Lokalisasi sisi crash dulu**: diag 0-klaim per entry
   orig-saja/rev-saja + checkpoint per tahap untuk
   ped_wave12/13 dan vehicle_wave14 (usulan batch36 yang
   belum dieksekusi). Crash yang juga terjadi di orig
   dengan seed sama = varian invalid, pensiunkan seperti
   Cluster 1; crash rev-saja = bug rev/fixture nyata.
   Tanpa langkah ini seeding massal adalah tebakan.
2. **Pola mode-5 HUD ke Ped/Vehicle**: satu mode fixture
   kaya per class (seed per-class: intelligence/population
   untuk CPed, clump/dummy untuk subclass Vehicle,
   texture-db untuk CClothesBuilder), bukan varian generik
   `_v`/`_w` baru — pola itu terbukti menyelamatkan 55 HUD
   dan `_x` menyelamatkan 35 Vehicle.
3. HUD sisa: pisahkan yang jujur-live (cloud/GL/file,
   tandai plafon) dari yang fixture (widget tail
   padding/uninit 11 fail batch37 — buktikan per struct
   sebelum masking, jangan mask dulu).

Estimasi satu batch kerja penuh cluster ini: **+30–70**,
dengan plafon jujur yang belum diketahui sebelum langkah 1.

## Cluster 4 — Body/log fail: World 142, Vehicle 38, Ped 17

Badan jalan, log/state beda — ini antrean bug rev/fixture
nyata, bukan gate. Terbesar: CStreaming 35 (InitImageList
log CdStreamOpen, batch3world), CPostEffects 14
(world_postfx), CShadows 13 (worldaudio), CGlass 10
(CrossProduct — fix batch37, menunggu rerun), C3dMarkers
8, CFont 5; CVehicle 13 (ctor self @1314 orig=50 rev=00,
INFERENSI seed fixture batch36), CWaterLevel 7
(pedvehicle_water_train statics @18), CSpecialPlateHandler
3, dtor subclass log FxKill/CObjectD2 (batch); Ped:
CPedGeometryAnalyser 5 (ComputeEntityHitSide orig=2
rev=-1), CPedAttractorManager 2, CGroupEventHandler 2,
CPedIntelligence 2.

Fix konkret: rerun dulu yang sudah difix batch36/37
(CGlass, Radar range, HIDJoystick padding, radio stat,
VectorInBox NaN, hudui01 seed per sisi, anim `_v`
normBytes — yang terakhir menyelamatkan case, bukan
simbol Animation baru: 20 crash Animation adalah
cutscene/heap, tidak tersentuh fix itu). Sisa body-fail
ditriase per class dari firstFail rerun; wa04
(CRealTimeShadowManager 4 + CamDistComp) di-split
per-entry sesuai usulan batch36 agar 1 check tidak
menahan belasan simbol.

Estimasi dari rerun fix yang sudah ada: **+10–30** di luar
Cluster 2; sisanya kerja per class.

## Cluster 5 — world_postfx 60 + wave23 37 + ws01 14

PostEffects/Shadows/Sprite/Font + streaming info-list.
Sebagian gate (world_postfx 20 gate), sebagian body
(CPostEffects 14, credits 320 vs 240). Fix konkret:
rerun world_postfx + wave23 + ws01 sesudah Cluster 2
(berbagi fixture streaming/render), triase dari konteks
log baru. Estimasi **+15–35**, tumpang tindih sebagian
dengan Cluster 2/4 — jangan dijumlah dobel.

## Ekor keras — Tasks 39, Animation 22

Di luar veto Tasks 7, sisanya ProcessPed car-enter/swim/
jetpack/player + cutscene load/build/skip + MemoryHeap
move. Semua butuh ped/vehicle/anim/file hidup bersamaan;
densitas klaim per case rendah. Rekomendasi: jangan
prioritaskan batch38; ambil veto-nya saja (Cluster 1),
sisanya sesudah pola fixture kaya Cluster 3 terbukti di
Ped/Vehicle. Estimasi batch38: **+0–7**.

## Estimasi kenaikan realistis batch38

| Langkah | Kenaikan | Syarat |
|---|---:|---|
| Rerun fix batch35–37 (Cluster 2+4+5, tanpa kode baru) | +60–120 | ADB hidup, 1 run penuh slice |
| Keputusan veto + pensiun varian (Cluster 1) | +110–140 | keputusan koordinator + rerun subset |
| Satu batch fixture kaya Ped/Vehicle/HUD (Cluster 3) | +30–70 | diag sisi-crash dulu |
| **Total realistis** | **+200–330** | |

Verified sesudahnya ≈ **14.300–14.430 (78,3–79,0%)**.
Angka di atas INFERENSI dari pola lapis sebelumnya, bukan
janji: verified hanya naik dari A/B perangkat yang lulus
dan lolos veto. Urutan eksekusi yang disarankan: rerun
dulu (bukti termurah, membuka lapis berikutnya), keputusan
veto paralel, fixture kaya terakhir dengan data rerun di
tangan.
