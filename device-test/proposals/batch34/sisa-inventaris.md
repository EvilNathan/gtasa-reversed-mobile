# Inventaris sisa belum-verified — gtasa-reversed-mobile (HEAD b842614)

Verified **14.039 / 18.265 (76,86%)**, sisa **4.226** baris ledger
(game 3.552 + library/CRT 674). Audit read-only 2026-12-19; tidak ada
source/ledger/TARGET/samptest diubah, tidak ada commit.

## Metode (TERAMATI)

- Sisa = baris `status != verified` di `ledger/functions-arm64.csv`
  pada HEAD `b842614` (verified a9adef7 B1–B22 + batch33 host).
- Klaim = `DT_TEST(...)` di `device-test/native/tests/*.cpp`, regex
  persis `gen_includes.py`: **16.184 case, 298 grup, 26.454 instans
  klaim, 18.236 baris ledger terklaim, 0 klaim tak ter-resolve**.
  Klaim qualified `mangled@0xADDR` dipetakan ke tepat 1 baris.
- Hasil hari ini = `~/workspace/gtasa-results/2026-12-19-58cd5be/*.jsonl`:
  **304 file, 12.520 record case** (pass 5.957 / fail 1.754 /
  crash 4.643 / timeout 166). Dedupe label `group/case` (525 record
  duplikat: `ped_wave12.partial` vs file penuh, `pre-run-results`
  = salinan 4 case libalc, rerun case tunggal; **0 konflik status**)
  → **11.995 label unik** (pass 5.659 / fail 1.745 / crash 4.489 /
  timeout 102), 11.994 di inventaris + `structural/ledger_symbols`.
  File tanpa summary: `libalc.partial` (4 case), `wave47.partial`
  (9 case), `ped_wave12.partial`, `pre-run-results`.
- Apply log yang tersedia: `apply-b20.log` (6 file raksasa,
  raised=8, vetoed=133) + `apply-b22.log` (18 file inti B22,
  raised=0, vetoed=0). Vetoed tahap sebelumnya direkonstruksi dari
  jsonl (lihat §b) dan cocok persis dengan total 195 di RESULTS.md.
- Bucket library = fungsi `bucket()` `tools/generate_ledger.py`.
- Label: angka hitungan file = **TERAMATI**; tafsir penyebab/
  prioritas = **INFERENSI** (ditandai).

## Rekonsiliasi sisa 4.226 (kategori eksklusif, TERAMATI)

| Kategori | Jumlah | % sisa |
|---|---:|---:|
| (a) nonpass-only hari ini (fail/crash/timeout, tanpa pass) | **3.960** | 93,7% |
| (b) vetoed exact: pass + nonpass hari ini | **177** | 4,2% |
| (b) vetoed name-only: pass exact, nonpass nama sama alamat lain (`__cxx_global_array_dtor@…`) | **18** | 0,4% |
| pass-only tapi belum di-apply (wave47 partial) | **5** | 0,1% |
| (c) terklaim, case-nya tidak jalan hari ini (libalc 35 + wave47 2) | **37** | 0,9% |
| (d) tak terklaim case mana pun | **29** | 0,7% |
| **Total** | **4.226** | 100% |

Cek silang: terklaim belum-verified 4.197 (= 18.236 terklaim −
14.039 verified) + tak terklaim 29 = 4.226. Plafon inventaris
18.236/18.265 (99,84%) tidak berubah.

### (a) Fail/crash/timeout hari ini: 4.137 baris sisa

Sisa dengan ≥1 case nonpass hari ini = 3.960 + 177 = **4.137
(97,9% sisa)**. Tumpang tindih antar-status (satu baris bisa kena
beberapa): fail ≥1 = **2.037**, crash ≥1 = **2.094**, timeout ≥1 =
**34**. Set status eksklusif nonpass-only: fail-saja 1.997,
crash-saja 1.917, timeout-saja 22, crash+fail 15, crash+timeout 6,
fail+timeout 3. Vetoed-exact: crash+pass 152, fail+pass 19,
crash+fail+pass 3, pass+timeout 2, crash+pass+timeout 1.

Timeout terkonsentrasi: 102 case timeout unik, terbesar
`ped_wave12` 68 case, `batch_audio` 8, `tasks_wave11` 8,
`ped_wave13` 6, `vehicle_wave14` 6; baris sisa kena timeout hanya
34 (Ped 13, Audio 8, RenderWare 6, Vehicle 3, World 2, lain 2) —
timeout case kebanyakan mengklaim baris yang sudah verified/
terklaim case lain. INFERENSI: timeout bukan antrean tersendiri
besar; ia menempel di grup raksasa ped/vehicle.

Case nonpass yang mengklaim sisa: 4.801 case, 6.391 instans klaim
sisa. Sufiks case nonpass: `_v` 1.417, `_w` 620, `_x/_y/_z` 786,
lain 3.513 (vs pass: `_v` 753, `_w` 166, `_x/_y/_z` 150) —
INFERENSI: varian mode `_v/_w` sistematis lebih sering nonpass
daripada case dasar; triase varian ≠ triase fungsi satu-satu.

### (b) Vetoed 195 = 177 exact + 18 name-only (TERAMATI)

- `apply-b20.log`: vetoed **133** (HUD/UI 55, Ped 36, Vehicle 35,
  Tasks 7) dari 6 grup raksasa; veto_candidates 773 (640 sisanya
  already-verified, tidak di-downgrade).
- Sisa **62** vetoed tahap B1–B14 direkonstruksi dari jsonl:
  exact 44 (Platform/Input 28, World/Streaming 9, RenderWare 3,
  Audio 2, LIB game service 2) + name-only gdtor 18.
  133 + 62 = **195**, cocok RESULTS.md. `apply-b22.log` vetoed 0.
- Name-only 18: klaim qualified `__cxx_global_array_dtor@0x…`
  (17 di `wave30/w30_array_dtor_bare_ret` pass + 1
  `batch8/b_gdtor_pointers` pass) ter-veto karena
  `apply_verified.py:conflicts()` mencocokkan nama tanpa alamat:
  case fail `batch2/4_gameplatform`, `gameother` mengklaim alamat
  `__cxx_global_array_dtor@…` **lain**. Dua klaim nama unik
  (`.24@0x2348D0`, `.16@0x2375C0`) + `.42` ter-raise normal.
  Ini keputusan kebijakan/apply, bukan bukti A/B gagal atas 18
  baris itu — koordinator yang memutuskan (exact-address pass
  cukup, atau tetap veto nama).
- Pass belum di-apply 5: `wave47.partial` pass
  `_Z7psTimerv`, `_Z12psInitializev`, `_Z18InitialiseLanguagev`,
  `_Z11UpdateInputv`, `_Z24OS_ApplicationInitializeiPPKc` —
  file parsial tidak masuk agregat apply mana pun yang tercatat.
  INFERENSI: ini 5 verified termurah (apply parsial / rerun
  wave47 utuh), asal koordinator menerima bukti parsial.

### (c) Belum jalan hari ini: 37 baris sisa — B22 raksasa tasks menyembunyikan 0 sisa

Case inventaris yang labelnya absen dari hasil hari ini:
**4.190 case / 21 grup**. Rinciannya membantah dugaan bahwa sisa
besar bersembunyi di grup yang belum jalan:

| Grup belum jalan (utuh) | Case absen | Baris terklaim unik | Sisa di antaranya | Sisa eksklusif grup ini |
|---|---:|---:|---:|---:|
| tasks_wave9 | 1.821 | 474 | 0 | 0 |
| tasks_wave10 | 1.621 | 388 | 11 | 0 (11 itu jalan crash hari ini via 11 case tunggal `tasks_w10_e*`) |
| tasks_wave8 | 274 | 433 | 0 | 0 (2 case jalan pass) |
| tasks | 223 | 1.191 | 0 | 0 |
| tasks_wave7 | 169 | 338 | 0 | 0 |
| **Subtotal B22 raksasa tasks** | **4.108** | — | **11** | **0** |
| maths/animation/core/library2/hud_fx/weapon2/rwworld/corepipe_*/batch26/ped2/ped/weapon/mobileui | 72 | — | 0 | 0 |
| libalc (parsial, macet `alc1_append_device_lists`) | 8 | 35 | **35** | **35** |
| wave47 (parsial, macet `w47_app_tick`) | 2 | 2 | **2** | **2** |

Jadi (c) = **37** (OpenAL Soft 35, Platform/Input 1
`_Z18OS_ApplicationTickf`, Game/Other 1 `_Z13RsKeyToOSWKey10RsKeyCodes`).
Menjalankan B22 raksasa tasks (4.108 case) hanya regresi verified —
**0 kenaikan verified yang mungkin** dari sana (TERAMATI).
libalc: 4/12 case jalan (3 crash, 1 fail; 33 baris sisa kena
nonpass), 8 case/35 baris belum tersentuh. wave47: 9/11 jalan
(5 pass belum apply, 4 fail), 2 case/2 baris belum tersentuh.

### (d) Tak terklaim 29 (504 byte, TERAMATI)

27 fragmen `e843419@…` × 8 byte (Game/Other, 216 byte) +
`_Z10IdleThreadPv` 4 byte (Core/Math) +
`_ZN11CPlayerSkin22RenderFrontendSkinEditEv` 284 byte
(World/Streaming). Sama persis inventaris batch24/RUN-PLAN-BATCH;
tidak ada adapter rutin jujur — hanya jalur reklasifikasi
kebijakan (fragmen/IdleThread) atau infra sink (RenderFrontendSkinEdit).

## Per subsistem / library (TERAMATI)

| Grup | Sisa | nonpass-only | vetoed (exact+name) | pass blm apply | norun | unclaimed |
|---|---:|---:|---:|---:|---:|---:|
| RenderWare | 972 | 967 | 5 (3+2) | 0 | 0 | 0 |
| World/Streaming | 371 | 359 | 11 (9+2) | 0 | 0 | 1 |
| Core/Math | 334 | 332 | 1 (0+1) | 0 | 0 | 1 |
| Platform/Input | 281 | 248 | 31 (28+3) | 1 | 1 | 0 |
| Vehicle | 270 | 234 | 36 (35+1) | 0 | 0 | 0 |
| Audio | 249 | 246 | 3 (2+1) | 0 | 0 | 0 |
| Ped | 225 | 187 | 38 (36+2) | 0 | 0 | 0 |
| HUD/UI | 216 | 158 | 58 (55+3) | 0 | 0 | 0 |
| LIB OpenAL Soft | 179 | 144 | 0 | 0 | 35 | 0 |
| Game/Other | 153 | 121 | 0 | 4 | 1 | 27 |
| Entity/Physics | 103 | 103 | 0 | 0 | 0 | 0 |
| LIB OSWrapper Android | 91 | 91 | 0 | 0 | 0 | 0 |
| LIB jpeg | 89 | 89 | 0 | 0 | 0 | 0 |
| LIB mpg123 | 75 | 75 | 0 | 0 | 0 | 0 |
| LIB nv libs | 71 | 71 | 0 | 0 | 0 | 0 |
| Collision | 64 | 64 | 0 | 0 | 0 | 0 |
| LIB game service | 61 | 59 | 2 (2+0) | 0 | 0 | 0 |
| Events | 57 | 57 | 0 | 0 | 0 | 0 |
| Weapons | 47 | 45 | 2 (0+2) | 0 | 0 | 0 |
| Models | 47 | 47 | 0 | 0 | 0 | 0 |
| FX | 46 | 46 | 0 | 0 | 0 | 0 |
| LIB war_media | 41 | 41 | 0 | 0 | 0 | 0 |
| SaveLoad | 40 | 40 | 0 | 0 | 0 | 0 |
| Tasks | 39 | 32 | 7 (7+0) | 0 | 0 | 0 |
| LIB libpng | 25 | 25 | 0 | 0 | 0 | 0 |
| Animation | 22 | 22 | 0 | 0 | 0 | 0 |
| LIB zlib | 20 | 20 | 0 | 0 | 0 | 0 |
| LIB global ctors / other | 14 | 14 | 0 | 0 | 0 | 0 |
| AI/Population | 11 | 11 | 0 | 0 | 0 | 0 |
| LIB OSWrapper base | 6 | 6 | 0 | 0 | 0 | 0 |
| Scripting | 2 | 2 | 0 | 0 | 0 | 0 |
| Camera | 2 | 2 | 0 | 0 | 0 | 0 |
| LIB OSWrapper other | 2 | 1 | 1 (0+1) | 0 | 0 | 0 |
| Mobile UI | 1 | 1 | 0 | 0 | 0 | 0 |
| **Total** | **4.226** | **3.960** | **195 (177+18)** | **5** | **37** | **29** |

RenderWare sendiri 23,0% sisa; 5 grup teratas (RenderWare,
World, Core/Math, Platform, Vehicle) = 2.228 = 52,7% sisa.

## Densitas per grup run (TERAMATI)

Densitas = baris sisa yang **eksklusif** terblokir grup ini
(semua case nonpass-nya di grup ini) per case pemblokir
(case nonpass yang mengklaim ≥1 sisa). 216 grup punya sisa
eksklusif >0; jumlah eksklusif 4.130 (7 baris terblokir >1 grup).
Top-10 grup = 1.492 eksklusif (35,3% sisa), top-20 = 2.132
(50,4%), top-50 = 3.182 (75,3%).

| Grup | Sisa ekskl. | Case pemblokir | Densitas | Case run (p/f/c/t) |
|---|---:|---:|---:|---|
| wave15 | 324 | 324 | 1,00 | 492 (159/298/34/1) |
| hud_wave15 | 214 | 1.222 | 0,18 | 2.420 (778/19/1.623/0) |
| vehicle_wave14 | 188 | 717 | 0,26 | 992 (256/89/641/6) |
| renderware | 181 | 45 | 4,02 | 51 (6/30/15/0) |
| ped_wave13 | 131 | 272 | 0,48 | 674 (386/19/263/6) |
| wave24 | 103 | 9 | 11,44 | 18 (9/4/5/0) |
| save_wave15 | 92 | 243 | 0,38 | 460 (0/0/460/0) |
| ped_wave12 | 89 | 253 | 0,35 | 657 (347/14/228/68) |
| batch2 | 87 | 29 | 3,00 | 29 (0/23/6/0) |
| platform15 | 83 | 176 | 0,47 | 451 (269/8/174/0) |
| batch | 79 | 23 | 3,43 | 23 (0/14/9/0) |
| batch4_coremath | 77 | 8 | 9,62 | 8 (0/0/8/0) |
| batch3 | 71 | 53 | 1,34 | 53 (0/49/4/0) |
| batch2_gameplatform | 68 | 68 | 1,00 | 68 (0/68/0/0) |
| batch4world | 66 | 66 | 1,00 | 66 (0/66/0/0) |
| batch3_coremath | 60 | 7 | 8,57 | 7 (0/0/7/0) |
| world_postfx | 60 | 14 | 4,29 | 19 (5/11/3/0) |
| wave28 | 54 | 6 | 9,00 | 12 (6/3/3/0) |
| wave34 | 53 | 11 | 4,82 | 11 (0/0/11/0) |
| library | 52 | 10 | 5,20 | 22 (12/9/1/0) |
| batch4 | 48 | 34 | 1,41 | 34 (0/31/3/0) |
| w22pipe | 47 | 7 | 6,71 | 8 (1/0/7/0) |
| emuimm | 45 | 4 | 11,25 | 9 (5/4/0/0) |
| wave31 | 42 | 8 | 5,25 | 9 (0/0/9/0) |
| wave29 | 41 | 6 | 6,83 | 11 (5/2/4/0) |
| wave32 | 40 | 7 | 5,71 | 7 (0/7/0/0) |
| batch_coremath | 39 | 6 | 6,50 | 6 (0/0/6/0) |
| batch3world | 39 | 39 | 1,00 | 39 (0/33/6/0) |
| wave35 | 39 | 9 | 4,33 | 9 (0/0/9/0) |
| batch5 | 38 | 9 | 4,22 | 10 (1/4/5/0) |
| platform | 37 | 9 | 4,11 | 153 (141/11/1/0) |
| wave23 | 37 | 10 | 3,70 | 10 (0/10/0/0) |
| batch2_coremath | 36 | 8 | 4,50 | 8 (0/0/8/0) |
| gameother | 36 | 11 | 3,27 | 15 (4/10/1/0) |
| wave27 | 36 | 9 | 4,00 | 12 (3/7/2/0) |
| gl2 | 34 | 4 | 8,50 | 11 (7/4/0/0) |
| libalc (parsial) | 33 | 4 | 8,25 | 4 (0/1/3/0) |
| animation_wave15 | 32 | 64 | 0,50 | 636 (276/281/79/0) |
| w22vis | 32 | 3 | 10,67 | 6 (3/2/1/0) |
| batch_platform | 31 | 31 | 1,00 | 31 (0/0/31/0) |

Keluarga (pengelompokan nama grup, INFERENSI batasnya):
wave*/RW-infra 1.299 ekskl./577 pemblokir (2,25) ·
raksasa wave14/15-family 1.225/3.462 (0,35) ·
batch* 916/535 (1,71) · library/lib* 183/37 (4,95) ·
grup subsistem kecil lain 507/190 (2,67).

Case nonpass tunggal terpadat (sisa per case): `wave24/w24_worldobj`
crash 24, `wave28/w28_lights` crash 23, `events/events_compute_simple`
crash 23, `emuimm/append_w19_e` fail 20, `wave24/w24_pure_misc`
crash 19, `w22rq/w22_rq_pure` fail 17, `library/openal_efx_livecontext`
crash 17, `wave34/w34_gs_void_noargs` crash 16, `wave24/w24_skin`
fail 16, `libjpegd/jpegd_mem_mgr` crash 16.

Grup pass=0 sistematis (≥10 case): save_wave15 460 crash,
batch2_gameplatform 68 fail, batch4world 66 fail, batch3 53,
batch4 34, batch3world 39, batch_platform 31 crash, batch2 29,
wave49 24 crash, batch 23, batch2_small 22 — INFERENSI: pola
semua-gagal/semu-crash menunjuk fixture/infra bersama, bukan
68 bug fungsi terpisah; buktikan per keluarga sebelum mengklaim.

## Antrean triase berikutnya (urut densitas klaim, INFERENSI prioritas)

0. **Tanpa run baru (keputusan koordinator):** wave47 pass 5
   (apply parsial/rerun) + veto name-only gdtor 18 (kebijakan
   exact-address vs nama). Potensi +23 tanpa adapter baru.
1. **RW/GL infra padat:** wave24+renderware+w22vis/w22pipe/w22rq+
   emuimm+gl2 = **469 ekskl. / 75 pemblokir (6,25)**. Satu akar
   fixture/GL/texture-db bisa membuka puluhan klaim per case
   (w24_worldobj 24, w22_rq_pure 17).
2. **batch\*coremath:** **229 / 35 (6,54)**, semua 35 case crash —
   INFERENSI satu-dua akar crash bersama (camera/renderer/loaders).
3. **wave kecil 23/27–36:** **374 / 73 (5,12)**, mayoritas
   crash/fail total per grup (wave34/31/35 crash semua, wave32/23
   fail semua).
4. **library/lib\* + libalc:** **183 / 37 (4,95)** + 35 norun
   libalc + hang `alc1_append_device_lists`/`w47_app_tick`
   (2 case macet menahan 37 norun + 5 pass wave47).
5. **batch inti + gameplatform/world/platform:** batch/2/3/4/5
   **323/148 (2,18)** dan gameplatform+world+platform
   **283/276 (1,03)**; pass=0 sistematis — triase per keluarga
   fixture, bukan per case.
6. **Vetoed exact 177:** hud_wave15 55, ped_wave13 36,
   vehicle_wave14 35, platform15 28(+2 audio15 tumpang),
   worldaudio 9, tasks_wave11 7, rwstuff_vis 3. INFERENSI:
   putuskan apakah pass varian `_x/_y/_z` cukup bukti vs crash
   base/`_v/_w`, atau fixture varian nonpass yang diperbaiki —
   jangan naikkan tanpa keputusan itu.
7. **Raksasa wave14/15:** **1.205 ekskl. / 3.439 pemblokir
   (0,35)** — terbesar absolut tapi termahal per klaim.
   Sub-antrean: save_wave15 (460/460 crash, 92 sisa — fixture
   sistematis), wave15 (324 sisa, 298 fail, 1,00/case),
   hud/vehicle/ped crash-varian, ped_wave12 timeout 68 case.
8. **Jangan prioritaskan untuk verified:** B22 raksasa tasks
   4.108 case (0 sisa eksklusif, murni regresi) dan tak terklaim
   29 (kebijakan). Keduanya tidak menaikkan verified apa adanya.

Catatan kejujuran: densitas = klaim terblokir per case pemblokir,
bukan janji lulus; case padat yang lulus parsial tidak boleh
menaikkan ledger melebihi buktinya. Semua angka di atas dihitung
ulang dari file pada HEAD b842614 + hasil 58cd5be, bukan disalin
dari audit lama.
