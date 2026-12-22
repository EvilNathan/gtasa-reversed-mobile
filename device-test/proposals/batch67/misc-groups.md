# Batch67 — MISC-GROUPS (triase batch66)

- Slice: events, tasks, models, core15, fx_wave5,
  wave23, wave30, world, world2 (di luar 10 slice
  utama hud/vehicle/platform/save/animation/
  renderware/library/coremath/audio/dorman).
- Basis TERAMATI: HEAD `a91f7cb`, jsonl
  `~/workspace/gtasa-results/2026-12-22-batch66/`
  + `run-log.tsv` (summary jsonl = run-log untuk
  kesembilan grup, cocok persis).
- Tanpa perangkat/build/commit; tidak ada file
  kode yang diubah worker ini (alasan di bawah).
  **Tidak ada klaim verified**; verified hanya
  sesudah rerun A/B perangkat oleh integrator.

## Angka per grup (batch66)

| grup | case | pass | fail | crash | timeout | checks | failures | simbol di case |
|---|---|---|---|---|---|---|---|---|
| events | 81 | 81 | 0 | 0 | 0 | 9.953 | 0 | 885 |
| tasks | 223 | 223 | 0 | 0 | 0 | 159.822 | 0 | 1.191 |
| models | 24 | 24 | 0 | 0 | 0 | 2.026 | 0 | 153 |
| core15 | 318 | 318 | 0 | 0 | 0 | 87.733 | 0 | 318 |
| fx_wave5 | 156 | 156 | 0 | 0 | 0 | 14.797 | 0 | 327 |
| wave23 | 10 | 10 | 0 | 0 | 0 | 320 | 0 | 37 |
| wave30 | 15 | 15 | 0 | 0 | 0 | 449 | 0 | 25 |
| world | 9 | 9 | 0 | 0 | 0 | 49.307 | 0 | 117 |
| world2 | 131 | 129 | 1 | 1 | 0 | 87.436 | 53 | 409 |
| **total** | **967** | **965** | **1** | **1** | **0** | **411.843** | **53** | **3.462** |

- 8 dari 9 grup tuntas 100% pass di batch66:
  tidak ada fail/crash/timeout tersisa, tidak ada
  case duplikat, `failures=0` di semua detail
  case pass. nearMisses (float dalam toleransi,
  bukan failure): world 2.659, fx_wave5 1.552,
  tasks 182, events 6, core15 1, models/wave23/
  wave30 0 — tidak ada aksi.
- wave23/wave30 case terlama 5.325/3.514 ms tapi
  pass; bukan timeout, tidak ada aksi.
- Simbol di case pass: 3.450/3.462. Sisa 12
  simbol ada di 2 case world2 di bawah.

## Frontier nyata: world2 (2 case, 12 simbol)

1. **sprite_gxt_geometry_4 fail 53/275**,
   firstFail `IsPointInsideLine (orig=0 rev=1)`.
   Simbol: MakeLowerCase,
   DoesInfiniteLineCrossFiniteLine,
   DoesInfiniteLineTouchScreen, IsPointInsideLine,
   CalcNewDeltaVal, IsPointWithinArbitraryArea.
   Bagian _1.._3 pass karena simbol geometri
   di-stub simetris di slice itu (pwPairSym);
   hanya _4 yang mengaktifkan keenamnya.
2. **glass_shadows_wind_fx_2 crash signal 11**.
   Simbol: CGlass::CalcAlphaWithNormal,
   CGlass::HasGlassBeenShatteredAtCoors,
   CShadows::Shutdown, CShadows::
   CalcPedShadowValues, CShadows::
   AffectColourWithLighting, CShadows::
   UpdateStaticShadows. Bagian lain pass karena
   CShadows::Shutdown hanya aktif di slice _2.

## Status fix: SUDAH dikerjakan worker coremath

Kedua case di atas sudah ditriase + difix di
working tree batch67 oleh worker coremath
(lihat `device-test/proposals/batch67/
coremath.md` butir 2–3), jadi worker ini tidak
mengedit ulang file bersama
`test_platform_world.cpp` / source:

- sprite: bug source sign-flip FNMSUB
  (Sd,Sn,Sm,Sa = Sn*Sm-Sa, bukan Sa-Sn*Sm) di
  `IsPointInsideLine` (OcclusionFree.cpp/.h) dan
  `IsPointWithinArbitraryArea` (MiscFree7.cpp).
  Verifikasi independen worker ini: simulasi
  distribusi input adapter (uniform ±100, 40
  iterasi) memprediksi fail IsPointInsideLine
  ~39,7/40 + ArbitraryArea ~10,0/40 (titik dalam
  kotak ±50, p=0,25) = ~49,6 total, teramati 53
  (dalam ~1,2 sd) — konsisten bahwa seluruh 53
  failure berasal dari dua fungsi itu, nol dari
  LineCross/TouchScreen/CalcNewDeltaVal/
  MakeLowerCase. LineCross/TouchScreen invarian
  tanda (produk dua side), benar tidak diubah.
  `CActiveOccluder::IsPointWithinOcclusionArea`
  mewarisi fix lewat panggilan IsPointInsideLine.
- glass: adapter hanya men-seed fakeTex
  (refCount 1.000.000) ke 12 global tekstur orig;
  global rev null -> CShadows::Shutdown rev deref
  refCount null. Fix men-seed kedua sisi; aman
  karena refCount besar (24 destroy total tidak
  mencapai 0) dan slot bersama pun idempoten.

## Rerun diminta integrator

- world2 case `sprite_gxt_geometry_4` dan
  `glass_shadows_wind_fx_2` (12 simbol kandidat
  verified bila pass; jangan naikkan verified
  sebelum rerun itu).
- Regresi flip tanda: world2 `cull_zones_2..4`
  (pass di batch66, tapi jalur
  IsPointWithinOcclusionArea berubah tanda;
  sudah diminta juga di coremath.md).
- 8 grup lain tidak perlu rerun untuk slice ini
  (100% pass batch66); rerun penuh hanya bila
  integrator memang menjalankan semua grup.
