# Batch22 — tier wave15 di notes `apply_verified.py`

HEAD `0853d64`, host saja: ADB mati, tidak ada perangkat, tidak ada
commit, **verified tidak diubah** (tetap 12.636/18.265; sha256
`ledger/status-overrides.csv` `fcb97556…` dan
`ledger/functions-arm64.csv` `c7a359d5…` identik sebelum/sesudah
semua uji). Basis: usulan §"Pemakaian tier saat apply" di
`proposals/batch21/wave15-rw-strengthen.md` +
`proposals/batch21/wave15-tiers.csv` (325 entry: L 119, S 134,
S+ 72 — dihitung ulang dari CSV, cocok tabel batch21).
Keputusan yang diterapkan: **label saja, kenaikan tidak ditahan**
— alternatif keras batch21 (tahan tier L) TIDAK diambil.

File yang diubah slice ini: `device-test/tools/apply_verified.py`
(+116/−14) dan dokumen ini. CLI lama kompatibel persis.

## Perilaku (TERAMATI di tree)

- Saat case penaik yang disebut di notes adalah grup `wave15`
  dan case-nya ada di `wave15-tiers.csv`, notes baris overrides
  mendapat akhiran persis usulan batch21:
  `device A/B pass <tgl> SM-A5560 case wave15/rw15_matfx_02 (device-test); wave15 tier=L (batch21)`.
  Semua tier — **L termasuk** — naik persis seperti sebelumnya;
  tidak ada yang ditahan, diturunkan, atau diberi exit code baru.
- Pencocokan **case + mangled sekaligus**: tier hanya ditempel
  bila mangled CSV untuk case itu sama dengan simbol yang diklaim
  (nama qualified `mangled@0xADDR` dicocokkan nama depannya).
  Case wave15 yang tidak ada di CSV (mis. PluginAttach `_00`
  yang memang dikecualikan audit batch21, atau case baru) dan
  case yang mangled CSV-nya beda dari klaim (CSV basi) tetap
  **naik tanpa tier** + baris `WARNING ... raised without tier
  label` — tidak pernah label tebakan/salah tempel.
- Case penaik = case pass **pertama** yang mengklaim simbol itu
  (semantik notes lama dipertahankan). Simbol yang pass duluan di
  grup lain lalu wave15: notes menyebut case lain, tanpa tier.
  Sebaliknya wave15 duluan: label tier tetap menempel meski case
  lain juga pass di file yang sama (label konservatif, notes
  memang menyebut case wave15-nya). Di populasi nyata wave15
  1 simbol/case dan tak diklaim case lain (batch21), jadi ini
  hanya soal urutan file campuran.
- Baris yang sudah `verified` tidak disentuh dan **tidak
  dilabeli retroaktif**; run ulang idempoten (`raised=0`, file
  byte-identik, hitungan tier 0).
- Jejak log: baris `RAISED/DRY-RUN would raise ... tier=L|S|S+`
  per kenaikan berlabel, dan baris ringkasan akhir ditambah
  `wave15_tier_L=N wave15_tier_S=N wave15_tier_Splus=N`
  (hitungan simbol berlabel yang dinaikkan run itu; di dry-run
  angka *akan*). Format lama di depan ringkasan tidak berubah.
- Sumber CSV: default `proposals/batch21/wave15-tiers.csv`
  relatif terhadap lokasi script (bukan cwd, bukan `--root`,
  jadi fixture `--root` tetap memakai CSV asli).
  `--wave15-tiers PATH` mengganti; `--wave15-tiers none`
  mematikan pelabelan. CSV rusak (kolom wajib hilang, tier di
  luar L/S/S+, case duplikat, field kosong) atau PATH eksplisit
  tidak ada = abort exit 2 tanpa tulis, konsisten fail-closed
  batch20 — tabel tier korup tidak boleh diam-diam salah label.
  Satu-satunya degradasi lunak: file default hilang (script
  disalin keluar repo) → `WARNING` + naik tanpa label.

## Verifikasi host (TERAMATI, 2026-12-19)

Fixture sintetis `/tmp/apply-tier-fixture/` (ledger mini,
simbol wave15 asli untuk S+/L/S: `rw15_matfx_01/02/14`),
harness `/tmp/test_apply_tier.py`: **32/32 lulus**, meliputi:

- CSV default termuat 325 baris, hitungan L119/S134/S+72.
- Dry-run: 3 label `tier=S+/L/S` di baris would-raise,
  `wave15_tier_L=1 wave15_tier_S=1 wave15_tier_Splus=1`,
  hash overrides tidak berubah.
- Apply: **tier L naik** (tidak ditahan); akhiran notes persis
  `; wave15 tier=L|S|S+ (batch21)`; case non-wave15, case
  wave15 tak dikenal CSV, dan klaim mangled-mismatch semuanya
  naik tanpa tier (dua terakhir + `WARNING`, tepat 2 warning);
  baris sudah-verified utuh tanpa label retroaktif.
- Run ulang: `raised=0`, hitungan tier 0, file byte-identik.
- `--wave15-tiers none`: naik tanpa label, tanpa warning.
  PATH eksplisit hilang / tier tak dikenal / case duplikat /
  kolom hilang / field kosong: masing-masing exit 2, hash
  overrides utuh.
- Interaksi veto: L pass wave15 + fail grup lain → default
  tetap naik berlabel exit 3; `--veto` memblokir, hitungan
  tier 0. Provenance urutan pass dua arah (di atas).
- Klaim qualified membuat baris override baru berlabel
  `tier=S` (CSV eksplisit), baris bare duplikat tak disentuh.
- Regresi batch20: summary mismatch tetap abort exit 2 tanpa
  tulis; `python3 -m py_compile` bersih.
- Dry-run terhadap ledger repo asli (file sintetis `/tmp`,
  3 simbol wave15 reversed nyata `rw15_matfx_01/02/14`):
  `tier=S+/L/S`, `raised=3 verified_total=12639
  wave15_tier_L=1 wave15_tier_S=1 wave15_tier_Splus=1
  dry_run=1`, exit 0, sha256 kedua file ledger identik
  sesudahnya.

## Yang BELUM ada / BELUM TERBUKTI

1. **Belum jalan atas hasil perangkat nyata** (ADB mati) —
   label pertama yang benar-benar masuk ledger menunggu run
   wave15 berikutnya + apply koordinator. Perilaku di atas
   terbukti hanya di fixture host + dry-run ledger asli.
2. Simbol wave15 yang sudah terlanjur `verified` sebelum slice
   ini (7 PluginAttach) tidak berlabel tier dan tidak akan
   dilabeli ulang oleh apply; kalau koordinator mau label
   retroaktif untuk kenaikan wave15 lama, itu edit ledger
   terpisah dengan bukti run-nya, bukan pekerjaan apply.
3. Tier adalah label bukti satu fixture (definisi batch21),
   bukan status baru: `verified_total`/PROGRESS tidak
   membedakan tier. Pembaca ledger yang peduli kekuatan bukti
   harus membaca notes; grep `wave15 tier=L` di overrides
   sesudah apply pertama memberi daftar persisnya.
