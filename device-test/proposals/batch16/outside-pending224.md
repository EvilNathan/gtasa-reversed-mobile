# Outside-pending 224 — audit + usulan grup run B21 (batch16 host)

HEAD `30e4cf4`, verified **12.636/18.265**, plafon B0–B20 **18.004**.
ADB mati; dokumen ini audit host saja, tanpa run perangkat.
Metode: parse `DT_TEST` persis regex `device-test/tools/gen_includes.py`
atas `device-test/native/tests/*.cpp` + `ledger/functions-arm64.csv`,
grup pending diambil dari daftar §6 `RUN-PLAN-BATCH.md`
(B1–B20; B0 oracle grupnya sudah di dalam daftar itu kecuali
`structural`). Hasil reproduksi persis angka §1 rencana:
16.077 case, 26.446 instans klaim, 295 grup, 18.228 klaim unik,
5.592 belum verified, pending 250 grup/11.038 case/5.368 klaim
belum-verified unik, **di luar pending 224 klaim**. Semua angka di
bawah TERAMATI dari parse itu + `git log/diff c9a8b13..HEAD`;
status pass/fail/crash historis per case BELUM TERBUKTI (hasil
jsonl wave ≤19 tidak ada di repo).

## 1. Kesimpulan

**224 klaim ini TIDAK ter-cover regresi B0–B20.** By construction
tidak ada case pending yang mengklaimnya; run B0–B20 sempurna pun
mentok 18.004. Satu-satunya jalan ke plafon inventaris
**18.228/18.265 (99,80%)** adalah me-run grup non-pending di bawah
(sisa sesudahnya hanya 37 baris tak terklaim, `batch10/unclaimed37.md`).

**Layak sebagai B21 murah**: 224 klaim terjangkau hanya **25 run /
90 case** bila grup raksasa di-run per nama case (filter loader
cocok nama case persis, §1 rencana). Ekspektasi jujur: sebagian
besar kemungkinan tetap gagal — lihat §3. Nilai B21 adalah
(a) satu-satunya rute plafon 18.228, (b) 65/224 klaim TU source-nya
berubah sejak run terakhir sehingga hasil bisa berbalik, dan
(c) biaya kecil dibanding B10–B20 (90 case vs 9.239 case
medium+raksasa).

## 2. Daftar grup (14 grup, jumlah per-grup = 224 persis)

Tidak ada tumpang-tindih antar-grup: jumlah klaim luar-pending
per grup = 224 unik. Kolom "TU berubah" = klaim yang file source
di notes ledger-nya berubah pada `c9a8b13..HEAD` (178 file
`source/` berubah total). Urutan tabel = urutan run usulan §4.

| # | grup / run | case grup | case pembawa | klaim luar | TU berubah | file test (sentuhan terakhir) |
|---|---|---:|---:|---:|---:|---|
| 1 | `pedvehicle_water_train` | 7 | 6 | 35 | 29 | test_wave17.cpp (bb628c4, wave17) |
| 2 | `rqtexdb` | 6 | 4 | 32 | 16 | test_wave18.cpp (ce52838, wave18) |
| 3 | `ws01` | 7 | 5 | 19 | 10 | test_wave17.cpp (bb628c4) |
| 4 | `gameanim8` | 10 | 2 | 9 | 4 | test_wave17.cpp (bb628c4) |
| 5 | `lib2` per case `zlib_inflate_trees_internal` | 79 | 1 | 3 | 3 | test_lib2.cpp (53f56c9, wave11) + test_wave19.cpp |
| 6 | `corepipe_conv` | 1 | 1 | 3 | 1 | test_wave18.cpp (ce52838) |
| 7 | `world2` per case `streaming_statics_7_f` | 131 | 1 dari 2 | 1 | 1 | test_platform_world.cpp (16bf30a, wave14) |
| 8 | `rwstuff_vis` | 6 | 6 | 40 | 0 | test_wave18.cpp + test_wave19.cpp (c9a8b13) |
| 9 | `collision` | 21 | 7 | 29 | 0 | test_collision.cpp (d7ce0a7, wave4) + test_wave17.cpp |
| 10 | `entity_break_proc` | 9 | 7 | 24 | 0 | test_wave18.cpp (ce52838) |
| 11 | `collision_core` | 7 | 4 | 15 | 0 | test_wave18.cpp (ce52838) |
| 12 | `tasks_wave8` per case ×2 | 276 | 2 | 2 | 0 | test_wave8.cpp (16bf30a) |
| 13 | `fx_wave5` per case `fx_w5_meth_4_5` | 156 | 1 | 1 | 0 | test_wave5.cpp (16bf30a) |
| 14 | `tasks_wave10` per case ×11 varian-e | 1.632 | 11 dari 99 | 11 | 1 | test_wave10.cpp (16bf30a) |

Rincian TU klaim: `rwstuff_vis` 40× VisibilityPlugins.cpp;
`pedvehicle_water_train` 29× WaterLevel.cpp + 6× TrainDoor.cpp;
`rqtexdb` RQTexture 8 + TextureDatabaseRuntime 8 +
TextureListing 5 + ES2Shader 4 + lain-lain 7; `collision`
ColModel 12 + ColAccel 9 + ColStore 8; `entity_break_proc`
24× ProcObjects.cpp; `ws01` Streaming 10 + renderer lain 9;
`collision_core` Collision 8 + ColModel 7; `gameanim8`
FurnitureManager 4 + renderer 5; `corepipe_conv` BaConvGl 2 +
BaIntoGl 1; `lib2` 3× L48ZlibInf.cpp (`huft_build`,
`inflate_trees_bits`, `inflate_trees_dynamic`, satu case
all-or-nothing); `world2` `CStreaming::Init()` (diklaim 2 case:
`streaming_statics_7` 6 klaim dan `streaming_statics_7_f` 1 klaim
— run yang `_f` saja); `tasks_wave8`
`CTaskComplexTreatAccident::CreateTask()` +
`CTaskSimpleGiveCPR::CreateTask()`; `fx_wave5`
`FxEmitterBP_c::CreateInstance()`; `tasks_wave10` 11 method
Tasks (ProcessPed/AimGun/FireGun/SetUpIK/StartAnim dst), tiap
klaim diklaim 9 case varian (e/s/p + y/z/w ×i1/i2).

Subsistem 224: RenderWare 75, Collision 44, Vehicle 35,
Entity/Physics 24, World/Streaming 19, Tasks 13, Game/Other 9,
Library/CRT 3, Core/Math 1, FX 1. Scope: 221 game + 3 library.

31 grup non-pending sisanya (45 − 14, termasuk `tasks_wave9`
1.821 case dan `structural`) memuat **0** klaim belum-verified di
luar pending — run-nya regresi murni, tidak perlu untuk plafon;
`structural` sudah jadi smoke B0.

## 3. Kenapa non-pending, dan peluang berbalik

Definisi pending §1 rencana berbasis *perubahan* sejak run
terakhir `c9a8b13`, bukan berbasis *belum pass*. Ke-14 grup ini
gagal ketiga kriteria pending (TERAMATI):

- (a) tidak ada case baru sejak `c9a8b13` — semua file test
  pembawanya **tidak berubah sama sekali** pada `c9a8b13..HEAD`
  (sentuhan terakhir wave4–wave19, tabel §2);
- (b) bukan sisa wave19 yang belum jalan (itu
  `emuimm gl2 libalc library rwstuff worldaudio`, sudah B1;
  `rwstuff_vis` ≠ `rwstuff` dan `lib2` ≠ `library`);
- (c) bukan fix-only — file adapter-nya tidak berubah sesudah
  `c9a8b13`.

Jadi 224 klaim ini adalah sisa case yang pada run wave ≤19 tidak
menghasilkan pass ter-apply (fail/crash/timeout/hasil hilang —
per case BELUM TERBUKTI mana), lalu tersisih dari rencana karena
tidak ada yang berubah di adapter-nya. Itu celah definisi, bukan
keputusan bahwa klaimnya tidak layak.

Peluang berbalik sekarang, per kelompok (INFERENSI):

- **65 klaim TU source berubah** sejak `c9a8b13` (baris 1–7 + 1
  di tasks_wave10): WaterLevel.cpp kena fix label asm
  (`1f041e6`, `f1f3f3e` wave161 FlushTempBuffer, `509934f`),
  Streaming.cpp (`aeea557`), RQTexture.cpp (`ca98680` batch5),
  TextureDatabaseRuntime.cpp (`330856e` batch11),
  FurnitureManager.cpp (`aeea557`/`a9606b2`), L48ZlibInf.cpp
  (`e263084`/`a9606b2`), BaIntoGl.cpp (`23bdeea`). Perubahan TU
  belum tentu menyentuh fungsi terklaim, tapi ini satu-satunya
  subset dengan alasan mekanis hasil bisa beda. Prioritas B21.
- **159 klaim source + adapter utuh** sejak run terakhir
  (termasuk blok terbesar `rwstuff_vis` 40, `collision` 29,
  `entity_break_proc` 24, `collision_core` 15): ekspektasi
  deterministik hasil sama. Satu-satunya perubahan bersama:
  `framework.h` aditif (pairAt) dan `loader.cpp` OrigSym
  fail-closed untuk nama duplikat — tidak ada yang mengubah
  semantik case lama ke arah pass. Tetap di-run karena murah
  (56 case untuk 159 klaim di 4 grup kecil) dan membuktikan
  statusnya di APK yang sama dengan B0–B20, bukan asumsi.
- `tasks_wave10`: 11 klaim × 9 varian fixture. B21 mengambil
  1 varian (e) per klaim = 11 run. Varian lain (88 case) hanya
  bernilai bila varian-e menunjukkan fixture hidup tapi gagal
  sempit; run grup utuh 1.632 case adalah regresi 1.621 case
  demi 11 klaim — tidak diusulkan kecuali waktu longgar sesudah
  B20 (label B21b, plafon sama).

## 4. Usulan B21: urutan, case, plafon baru

**Posisi eksekusi**: sesudah checkpoint apply B9c, sebelum B10 —
densitas 224 klaim/90 case jauh di atas medium B10–B14, dan hasil
ter-pull sebelum grup raksasa B15–B20 yang paling berisiko tunnel
mati. (Label tetap B21 agar tidak menggeser penomoran rencana;
bila koordinator mau urutan dokumen strict, jalankan sesudah B20,
plafon sama.) Aturan main §2/§5 rencana berlaku utuh
(force-stop + poll DONE + pull + rename per run; hasil per-case
di-apply sama seperti per-grup).

**Plafon baru**: 18.004 + 224 = **18.228/18.265 (99,80%)** =
plafon inventaris; sisa 37 baris tak terklaim di luar jangkauan
case mana pun. Plafon, bukan janji — yang naik hanya `pass`,
dan §3 memberi alasan mengharap realisasi jauh di bawah 224,
terutama 159 klaim utuh.

Perintah siap tempel (asumsi `run_group` §5 rencana sudah
terdefinisi, `$OUT`/`$DEV`/`$PKG` sama):

```sh
# B21 — 25 run, 90 case, plafon +224 klaim (urutan §2: TU-berubah dulu)
run_group pedvehicle_water_train          # 7 case, 35 klaim (29 TU berubah)
run_group rqtexdb                         # 6 case, 32 klaim (16)
run_group ws01                            # 7 case, 19 klaim (10)
run_group gameanim8                       # 10 case, 9 klaim (4)
run_group zlib_inflate_trees_internal     # case lib2, 3 klaim all-or-nothing (3)
run_group corepipe_conv                   # 1 case, 3 klaim (1)
run_group streaming_statics_7_f           # case world2, CStreaming::Init (1)
run_group rwstuff_vis                     # 6 case, 40 klaim (0, utuh)
run_group collision                       # 21 case, 29 klaim (0)
run_group entity_break_proc               # 9 case, 24 klaim (0)
run_group collision_core                  # 7 case, 15 klaim (0)
run_group tasks_w8_create_0_1             # CTaskComplexTreatAccident::CreateTask
run_group tasks_w8_create_0_2             # CTaskSimpleGiveCPR::CreateTask
run_group fx_w5_meth_4_5                  # FxEmitterBP_c::CreateInstance
# tasks_wave10 varian-e, 1 run/klaim (11 klaim):
run_group tasks_w10_e24                   # CTaskSimpleCarSetPedInAsDriver::ProcessPed
run_group tasks_w10_e25                   # CTaskSimpleCarSetPedInAsPassenger::ProcessPed
run_group tasks_w10_e26                   # CTaskSimpleCarSetPedOut::ProcessPed
run_group tasks_w10_e41                   # CTaskSimpleDoHandSignal::ProcessPed
run_group tasks_w10_e67                   # CTaskSimpleKillPedWithCar::ProcessPed
run_group tasks_w10_e194                  # CTaskSimplePlayHandSignalAnim::StartAnim
run_group tasks_w10_e234                  # CTaskSimpleUseGun::AimGun
run_group tasks_w10_e237                  # CTaskSimpleSwim::ApplyRollAndPitch
run_group tasks_w10_e286                  # CTaskSimpleGangDriveBy::FireGun
run_group tasks_w10_e369                  # CTaskComplexLeaveCarAsPassengerWait::SetPedInZerothPassengerSeat
run_group tasks_w10_e374                  # CTaskSimpleGoTo::SetUpIK (TU berubah)
```

Catatan apply/triase B21:

- Cocokkan `cases=` summary: grup utuh sesuai tabel §2, run
  per-case `cases=1`. File hasil `<nama>.jsonl` per run seperti
  biasa; apply §8 rencana idempoten, gabungkan ke checkpoint
  B14 (atau apply sendiri sesudah B21 bila mau angka cepat).
- `zlib_inflate_trees_internal` all-or-nothing 3 klaim;
  `streaming_statics_7_f` gagal tapi penasaran: fallback
  `streaming_statics_7` (6 klaim, 5 sudah verified) satu run
  tambahan, plafon tak berubah.
- Fail/crash di 159 klaim utuh = konfirmasi status lama, catat
  sebagai antrean triase adapter/source wave berikut, bukan
  regresi B21. Fail baru di grup yang dulu sebagian pass
  (mis. `collision` 63/92 klaim sudah verified) dilaporkan
  sebagai regresi eksplisit per §9 rencana.
- B21b opsional sesudah B20: `run_group tasks_wave10`
  (1.632 case, 8 varian sisa × 11 klaim) hanya bila ada
  varian-e B21 yang pass/near-miss atau waktu longgar;
  plafon tetap 18.228.
