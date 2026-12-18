# Batch25 S2 — veto lintas file di `apply_verified.py`

HEAD `828ef6c`, host saja: ADB mati, tidak ada perangkat, tidak ada
commit, **verified tidak diubah** (tetap 12.636/18.265; sha256
`ledger/status-overrides.csv` `fcb97556…` dan
`ledger/functions-arm64.csv` `c7a359d5…` identik sebelum/sesudah
semua uji). Basis: `proposals/batch24/remaining-queue.md` §S2,
lubang yang diakui `proposals/batch20/apply-hardening.md`
("konflik hanya terlihat dalam satu file; pass di file A vs fail di
file B tetap tidak terdeteksi") dan tidak ditutup batch22
(`apply-tier.md`, label tier saja).

File slice ini: `device-test/tools/apply_verified.py`
(547 → 652 baris), test persisten baru
`device-test/tools/test_apply_verified.py` (318 baris; harness
batch20/22 dulu hanya di `/tmp`), dan dokumen ini. File kotor lain
di tree adalah worker batch25 paralel.

## Perilaku (TERAMATI di tree)

- **Mode agregator multi-file**:
  `apply_verified.py [--dry-run] [--veto] [--require-summary]
  [--backup] [--root DIR] [--wave15-tiers PATH|none]
  [--date YYYY-MM-DD] a.jsonl b.jsonl [c.jsonl ...] [YYYY-MM-DD]`.
  Semua file diparse + divalidasi **sebelum** apply mana pun
  (summary dicek per file, `--require-summary` berlaku per file),
  bukti pass vs non-pass dikumpulkan lintas file, dan overrides
  ditulis paling banyak sekali di akhir (atomik, seperti batch20).
  Urutan argumen tidak menentukan vonis: fail di file pertama +
  pass di file kedua tetap konflik (teruji), karena tidak ada yang
  diterapkan sebelum seluruh agregat terbaca.
- **Veto lintas file format sama**: baris tetap
  `VETO-CANDIDATE <simbol> pass=<cases> nonpass=<status:case,...>
  action=...`, cocok persis klaim maupun name-only
  (`dup@0x5000` pass vs `dup` bare fail, ditandai `(as dup)`),
  default laporan saja tetap naik, `--veto` memblokir hanya simbol
  konflik, sudah-verified yang kini fail di file lain dilaporkan
  dan tidak pernah diturunkan. Satu-satunya beda label di mode
  multi-file: label case di log dikualifikasi sumbernya
  (`pass=f1:g/a nonpass=fail:f2:h/b`, dengan baris header
  `FILE f1 <path> cases=.. pass=.. ... summary=yes|no` per input)
  supaya konflik lintas file terbaca dari baris veto-nya sendiri;
  **notes ledger tetap bentuk polos** `case g/a`, dan baris
  ringkasan akhir hanya ditambah ` files=N` di ujung.
  `--dry-run` dengan banyak file adalah dry-run gabungan persis
  itu: laporan veto + would-raise seluruh agregat, tanpa tulis.
- **Kompatibel CLI satu-file** (TERAMATI, di bawah): positional
  tanggal lama tetap jalan, termasuk di belakang banyak file
  (`a.jsonl b.jsonl 2026-12-19`); `--date` eksplisit juga ada.
  Aturan pisahnya: satu positional selalu file; dengan beberapa
  positional, yang terakhir berbentuk `YYYY-MM-DD` adalah tanggal
  (tanggal mustahil `2026-99-99` tetap error tanggal exit 2),
  selain itu semua positional adalah file. Konsekuensi jujur:
  file hasil yang namanya persis berbentuk tanggal tidak bisa
  jadi positional terakhir tanpa `--date` — dan positional kedua
  yang dulu bukan tanggal kini dibaca sebagai file kedua (hilang =
  exit 2 `cannot read`, tetap tanpa tulis).
- **Fail-closed atas agregat**: satu file rusak (JSON terpotong,
  summary mismatch, record sesudah summary, status tak dikenal,
  dst — seluruh penolakan batch20 per file) membatalkan **seluruh**
  agregat exit 2 tanpa tulis, pesan `ERROR: <path>: ...` menamai
  file yang salah (mode satu-file mempertahankan bunyi error lama
  persis). File yang sama dinamai dua kali — termasuk lewat alias
  `./a.jsonl` — ditolak exit 2, tidak pernah dihitung dobel.
  Label `group/case` yang sama di file berbeda (rerun grup yang
  terpotong file) memberi `WARNING duplicate case label ... in
  files f1,f2`; buktinya tetap digabung, jadi pass+fail label sama
  lintas file tetap veto, dan case penaik di notes adalah pass
  pertama menurut urutan argumen (semantik lama).
- Tier wave15 batch22 tidak berubah: label menempel dari case
  penaik pertama di agregat, teruji di mode multi-file.

## Verifikasi host (TERAMATI, 2026-12-19)

- `python3 device-test/tools/test_apply_verified.py`:
  **16/16 lulus** (fixture sintetis pola batch20: ledger mini
  8 baris — 4 unik, pasangan duplikat `dup@0x5000/0x6000`, 1 unik
  tanpa override, 1 sudah verified, 1 wave15; `--root` ke fixture
  temp, hash overrides dicek tiap skenario fail-closed/dry-run).
  Cakupan: veto lintas file dry-run gabungan + `--veto` apply
  (hanya simbol konflik tertahan, notes polos), fail-file-dulu
  tetap veto, name-only lintas file, sudah-verified fail di file
  lain, label duplikat lintas file, summary mismatch + JSON rusak
  di file kedua membatalkan semuanya, `--require-summary` per
  file (+ parsial tanpa flag diterapkan dengan warning berpath),
  file sama dua kali/alias ditolak, tanggal trailing multi-file +
  `--date`, `REFUSED`/`UNRESOLVED` berlabel `f2:`, tier wave15
  multi-file, rerun multi idempoten byte-identik, dan dua cek
  kompatibilitas satu-file.
- **Output satu-file byte-identik vs versi HEAD**: 4 skenario
  fixture (happy+qualified, veto+refused+unresolved+unknown,
  `--veto`, `--dry-run`) dijalankan ke salinan script asli dan
  script baru — stdout, stderr, exit code, dan byte overrides
  identik 4/4.
- Dry-run gabungan terhadap ledger repo asli (2 file sintetis
  `/tmp`, simbol nyata batch20 `_ZN14CCollisionDataC1Ev` pass di
  f1 vs fail di f2 + `_ZN7CVector9NormaliseEv` sudah verified,
  `--dry-run --veto`): `VETO-CANDIDATE _ZN14CCollisionDataC1Ev
  pass=f1:g/a nonpass=fail:f2:h/b action=vetoed, not raised`,
  ringkasan `raised=0 verified_total=12636 already_verified=1
  veto_candidates=1 vetoed=1 dry_run=1 files=2`, exit 3, sha256
  kedua file ledger **OK identik** sesudahnya.
- `python3 -m py_compile` bersih.

## Yang BELUM ada / BELUM TERBUKTI

1. **Belum jalan atas hasil perangkat nyata** (ADB mati) — sama
   seperti hardening batch20/22; checkpoint pertama tetap wajib
   `--dry-run` dulu (kini bisa sekali untuk semua file grup itu)
   dan membaca `ERROR`/`VETO-CANDIDATE` apa adanya.
2. Agregator hanya melihat file yang **diberikan dalam satu
   invokasi** (INFERENSI dari desain, bukan keterbatasan
   tersembunyi): checkpoint yang tetap meng-apply per file dalam
   loop terpisah tidak mendapat veto lintas file — koordinator
   harus mengganti loop per-file RUN-PLAN menjadi satu invokasi
   per grup/checkpoint agar S2 ini berpayoff (perubahan RUN-PLAN
   di luar scope slice ini; S1 batch24 tempatnya). Keputusan
   `--veto` jadi default tetap milik Farhan/koordinator
   (decision-package batch22 §4), tidak diubah slice ini.
3. Bukti pass/fail dari run yang **tidak** ikut diberikan (file
   checkpoint sebelumnya yang sudah ter-apply) tetap di luar
   jangkauan apply — simbol yang sudah verified lalu fail di
   agregat berikutnya dilaporkan, tapi pass lama yang belum
   ter-apply dan tidak disertakan tidak bisa diveto.
