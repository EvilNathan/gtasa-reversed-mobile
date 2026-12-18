# Batch24 — refresh inventaris RUN-PLAN-BATCH (drift 06d105c → 0fb8b60)

Worker host, HEAD `0fb8b60`, ADB mati: tidak ada perangkat, tidak
ada commit. Hanya dua dokumen diubah: `device-test/RUN-PLAN-BATCH.md`
+ dokumen ini. Verified tetap **12.636/18.265 (69,18%)**; semua
klaim di bawah **BELUM TERBUKTI** sampai lulus A/B di perangkat.

## 1. Metode (TERAMATI)

Parse `DT_TEST` di `device-test/native/tests/*.cpp` dengan regex
persis `device-test/tools/gen_includes.py`, di-resolve ke
`ledger/functions-arm64.csv` (klaim bare = baris `mangled` unik,
klaim qualified `mangled@0xADDR` = baris persis). Inventaris lama
dihitung ulang dari tree `06d105c` dengan parser yang sama (bukan
menyalin angka dokumen lama), lalu dibandingkan per grup/case/
baris ledger. Konfirmasi silang: `python3
device-test/tools/gen_includes.py` di HEAD ini mencetak persis
`cases=16112 symbols=26454 ledger=18265`.

## 2. Angka inventaris

| | `06d105c` (batch19/20) | `0fb8b60` (batch24) | Δ |
|---|---|---|---|
| File test | 236 | 237 | +1 |
| Grup filter | 295 | 296 | +1 |
| Case | 16.078 | 16.112 | +34 |
| Instans klaim (`symbols=`) | 26.453 | 26.454 | +1 |
| Klaim unik (baris ledger) | 18.235 | 18.236 | +1 |
| Tak ter-resolve / bare ambigu | 0 / 0 | 0 / 0 | — |
| Belum terklaim | 30 baris/576 byte | **29 baris/504 byte** | −1/−72 |
| Klaim belum-verified terklaim | 5.599 | 5.600 | +1 |
| Verified | 12.636 | 12.636 | 0 |
| Plafon inventaris | 18.235 (99,84%) | 18.236 (99,84%) | +1 |

Jawaban pertanyaan drift: **ya, tak terklaim kini 29** (bukan 30).
Satu-satunya baris yang keluar dari daftar:
`_ZN11CWaterLevel20HandleBeachToysStuffEv` `0x6BB94C` 72 byte,
kini terklaim `batch23/beach_toys` (batch23). Tidak ada klaim yang
hilang. Sisa 29 = 27 fragmen `e843419@` (216 byte) +
`_ZN11CPlayerSkin22RenderFrontendSkinEditEv` `0x6D5A64` (284 byte)
+ `_Z10IdleThreadPv` `0x4D7B84` (4 byte) = 504 byte. Alamat 27
fragmen: `0x26A2C4 0x33546C 0x3622E4 0x3E9884 0x3E988C 0x3F7510
0x3F7518 0x403848 0x423750 0x42AB7C 0x431374 0x44F04C 0x468930
0x49C064 0x4C0D1C 0x4CEF10 0x4EC508 0x5297AC 0x5837F0 0x5837F8
0x5C89A0 0x60886C 0x608874 0x689748 0x696D5C 0x6B5F28 0x6CF214`.

## 3. Dekomposisi drift +34 case/+1 klaim (TERAMATI)

Hanya tiga grup berubah jumlah case-nya sejak `06d105c`:

1. **`pedvehicle_water_train` 7 → 39 case (+32), klaim sama.**
   Split batch20 (`f917381`, `proposals/batch20/split-cases.md`):
   7 case gabungan → 39 case per-simbol, multiset klaim identik
   (39 klaim unik, 35 belum-verified, 4 sudah verified — hitung
   ulang batch24). Grup ini di luar pending (run pertama B21),
   jadi B21 naik 90 → **122 case**, klaim B21 tetap 224.
2. **`libalc` 11 → 12 case (+1), klaim sama.** Case baru batch20
   `alc1_opensl_close`; klaim `opensl_close_playback` dipindah dari
   case gabungan ke case ini. Grup tetap 68 instans/68 klaim unik
   belum-verified. B1 naik 83 → **84 case**, `libalc(12/68)`.
3. **Grup baru `batch23` 0 → 1 case (+1), +1 klaim baru.**
   `beach_toys` (`test_batch23_beachtoys.cpp`, batch23 `0fb8b60`)
   mengklaim `HandleBeachToysStuff` — satu-satunya klaim unik baru
   di seluruh drift, dan satu-satunya penyebab tak-terklaim
   30 → 29 serta `symbols=` 26.453 → 26.454.

Batch1–9 tidak berubah: 40 file/696 case/1.250 klaim; dengan
batch23 total `test_batch*.cpp` = 41 file/697 case/1.251 klaim.

## 4. Posisi run grup `batch23` (keputusan batch24)

**B9c posisi 5/5 paling akhir**: `batch3_small(1/1) wave172(1/1)
batch8(2/2) batch9(1/1) batch23(1/1)` — B9c kini 5 grup/6 case/
6 klaim. Alasan mengikuti aturan sisip RUN-PLAN yang sudah ada
(grup kecil urut klaim belum-verified menurun, grup baru sesudah
grup lama berklaim sama): `batch23(1/1)` sekelas `batch9(1/1)`,
jadi ditaruh sesudahnya; batas 24 grup/batch dan urutan grup lama
tidak bergeser, dan checkpoint apply sesudah B9c (§8 RUN-PLAN)
ikut menilai klaim beachtoys sebelum B21. Risiko khas dicatat di
RUN-PLAN §6 B9c: guard rev `rev__ZGVZ…prevBeachBallCreatedPos`
wajib ter-globalize unik oleh `build_apk.sh`, setup adapter
fail-closed bila tidak ada (`proposals/batch23/beachtoys-apply.md`).

## 5. Angka RUN-PLAN sesudah refresh (cek aritmetika)

- Pending B1–B20: **251 grup, 11.041 case** (11.039 + 1 `libalc`
  + 1 `batch23`), klaim belum-verified unik **5.376** (5.375 + 1
  `batch23`), plafon pending **18.012/18.265 (98,61%)**.
  Rincian case: B1 84 + B2–B9c 1.718 (221 grup, 3.414 klaim
  per-grup) + B10–B14 3.094 + B15–B20 6.145 = 11.041. ✓
- B21: 25 run/**122 case**/+224 klaim (sesudah checkpoint B9c,
  sebelum B10). Total jalan dengan B21: **11.163 case**, plafon
  kenaikan 5.376 + 224 = 5.600 → **18.236/18.265 (99,84%)**. ✓
- Di luar pending: 45 grup/**5.071 case** (5.039 + 32 split;
  `batch23` masuk pending jadi grup luar tetap 45).
  251 + 45 = 296 grup; 11.041 + 5.071 = 16.112 case. ✓
- §4 build: yang diharapkan di HEAD ini persis
  `cases=16112 symbols=26454 ledger=18265`; APK lama `7ede7ab`
  (16.077 case) tetap wajib rebuild.

## 6. Yang sengaja tidak diubah

- **B22 tidak dipetakan ulang.** Peta regresi fix-only batch11–19
  (23 grup/4.896 case) dan audit B21 224 klaim (65 TU-berubah/159
  utuh) dipertahankan apa adanya; perubahan `source/` batch20–23
  (mis. fix `WaterLevel.cpp`/`ConfirmationScreen.*` batch23) di
  luar scope inventaris ini dan belum dinilai dampak regresinya
  ke grup B22 — pekerjaan pemetaan terpisah bila koordinator mau.
- Urutan/isi batch lain, aturan main, pola run, dan checkpoint
  apply tidak disentuh selain angka di atas.
- Ledger, `status-overrides.csv`, dan verified tidak disentuh;
  `beach_toys` naik verified hanya sesudah pass A/B perangkat.
