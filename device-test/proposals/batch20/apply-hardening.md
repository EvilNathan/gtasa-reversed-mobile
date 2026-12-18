# `apply_verified.py` hardening (batch20, antrean 4)

HEAD `06d105c`, host saja (ADB mati). **Tidak ada perangkat,
tidak ada commit, ledger tidak diubah** (sha256
`ledger/status-overrides.csv` + `ledger/functions-arm64.csv`
identik sebelum/sesudah semua uji; satu-satunya file repo yang
berubah `device-test/tools/apply_verified.py`, 89 → 445 baris,
plus dokumen ini). Basis: `proposals/batch19/next-queue.md` §4
dan risiko §4 `proposals/batch10/apply-verified-audit.md`.
CLI lama kompatibel persis: `apply_verified.py results.jsonl
[YYYY-MM-DD]` tetap jalan; semua perilaku baru opt-in atau
laporan, kecuali penolakan input rusak (fail-closed, di bawah)
dan exit code baru.

## Yang berubah (TERAMATI di tree)

- **`--dry-run`** — validasi + laporan penuh (baris
  `DRY-RUN would raise <simbol> case <group>/<case>` per kenaikan,
  termasuk baris qualified baru), file overrides tidak disentuh.
  Baris akhir tetap format lama di depan
  (`passing symbols=N claims=M raised=R verified_total=T`)
  ditambah `already_verified= refused= unresolved=
  veto_candidates= vetoed= dry_run=`; di dry-run `raised`/
  `verified_total` adalah angka *akan* sesudah apply.
- **Laporan veto pass-vs-fail per simbol** — simbol yang pass di
  satu case tapi `fail`/`crash`/`timeout` di case lain file yang
  sama dicetak
  `VETO-CANDIDATE <simbol> pass=<cases> nonpass=<status:case,...>
  action=...`. Cocok persis klaim (alamat qualified
  dinormalisasi `0x%X`, jadi `dup@0x5000` vs `dup@0X5000` sama)
  dan cocok nama-saja (pass qualified vs fail bare nama sama,
  ditandai `(as <klaim>)`) dua-duanya dilaporkan. Default
  **laporan saja, tetap naik** (keputusan next-queue §4: veto
  tidak otomatis, koordinator memutuskan); flag **`--veto`**
  memblokir kenaikan simbol konflik. Simbol yang sudah
  `verified` lalu kini fail juga dilaporkan
  (`pass=- ... already verified, left as-is`) dan **tidak pernah
  diturunkan otomatis**, dengan atau tanpa `--veto`.
  Batas jujur: konflik hanya terlihat **dalam satu file**;
  pass di file A vs fail di file B tetap tidak terdeteksi apply
  (mitigasi tetap summary/run-log per grup, risiko 2 audit
  batch10). Menjalankan `--veto` per file tidak mengubah itu.
- **Validasi summary** — baris
  `{"summary":"DONE cases=.. pass=.. fail=.. crash=.. timeout=..
  checks=.. failures=.."}` (format persis `loader.cpp`) bila ada
  wajib: bisa diparse, tepat satu, record terakhir, dan ketujuh
  angka cocok persis hitungan record case di file
  (`checks`/`failures` dijumlah dari `detail` case pass/fail
  saja, meniru akuntansi loader; crash/timeout tidak menyumbang).
  Tidak cocok = abort, tidak ada yang diterapkan. Tanpa summary
  = file parsial: tetap diterapkan dengan `WARNING no summary`
  (parsial sah menurut RUN-PLAN), kecuali **`--require-summary`**
  menjadikannya error. Record sesudah summary (file gabungan/
  konkatenasi) = abort — apply tetap satu file per run.
- **Fail-closed input** — abort exit 2, **tanpa tulis sama
  sekali**, pesan `ERROR: ...` bersih (tanpa traceback) untuk:
  baris JSON rusak/terpotong, record bukan objek / kunci tak
  dikenal, status tak dikenal (termasuk `Pass` kapital yang dulu
  diam-diam diabaikan), case tanpa `group`/`case` string,
  `symbols` bukan list string (dulu string diiterasi per
  karakter), record `fatal`, file kosong / tanpa record case,
  tanggal bukan `YYYY-MM-DD`, file hasil/ledger tak terbaca,
  kolom CSV wajib hilang, `address_arm64` rusak. Record
  pass/fail wajib `detail.checks`/`detail.failures` integer dan
  konsisten aturan loader (`pass` ⇔ checks>0 ∧ failures=0;
  `fail` dengan checks>0 ∧ failures=0 juga ditolak) — menutup
  risiko 1 audit batch10 sejauh yang bisa dicek apply
  (`pass` checks=0/failures=5 dulu tetap naik; sekarang abort).
  Yang **tidak** bisa dicek apply tetap: 1 check lulus yang
  mengklaim puluhan simbol (kejujuran klaim adapter).
- **Per-simbol tetap tidak abort file**: klaim bare nama
  duplikat dan qualified cocok ≠1 baris ledger tetap `REFUSED`
  seperti dulu; baru dilaporkan juga klaim bare simbol tak ada
  di ledger (`REFUSED ... unknown symbol`, dulu diam-diam
  terhitung `passing` tapi tak naik) dan simbol unik di ledger
  tanpa baris override (`UNRESOLVED ...`, tidak dibuatkan baris
  bare — konservatif, koordinator cek). Kunci override duplikat
  untuk nama unik kini `WARNING duplicate override key` (perilaku
  naik-semua dipertahankan; data sekarang hanya 3 nama jpeg
  `_ZL*` yang terlindungi REFUSED bare).
- **Tulis aman** — hanya menulis bila ada baris berubah (run
  ulang idempoten kini tidak menyentuh file sama sekali, bukan
  menulis ulang ±4,9 MB), atomik via file sementara + `os.replace`
  di direktori yang sama (crash di tengah tulis tidak memotong
  overrides), **`--backup`** menyalin dulu ke
  `status-overrides.csv.bak`. Baris `RAISED <simbol> case ...`
  per kenaikan jadi jejak audit di log checkpoint.
- **Exit code**: `0` bersih; `2` input tidak valid, tidak ada
  yang ditulis; `3` diterapkan (atau dry-run) tapi ada
  `REFUSED`/`UNRESOLVED`/`VETO-CANDIDATE` yang butuh keputusan
  koordinator. Loop checkpoint RUN-PLAN/RUN-PLAN-BATCH §8 tidak
  memakai `set -e`, jadi exit 3 tidak menghentikan file
  berikutnya — hanya membuat log bisa di-grep; jangan tambahkan
  `set -e` ke loop itu tanpa sadar konsekuensinya.
- **Lain-lain**: default tanggal kini hari ini (dulu basi
  `2026-12-17`; tetap beri `"$(date +%F)"` eksplisit di
  checkpoint), docstring basi soal propagasi qualified
  diperbaiki (generate_ledger sudah mengecek kunci qualified
  lebih dulu), `--root DIR` untuk fixture sintetis (default repo
  script sendiri), nama perangkat di notes tetap hardcode
  `SM-A5560`.

## Verifikasi host (TERAMATI, 2026-12-19)

Fixture sintetis di `/tmp/apply-hardening-fixture/` (ledger mini
8 baris: 4 unik, 1 pasangan duplikat `dup@0x5000/0x6000`, 1 unik
tanpa override, 1 sudah verified; script dijalankan dengan
`--root` ke fixture, ledger repo tidak disentuh), harness
`/tmp/test_apply_hardening.py`: **40/40 lulus**, meliputi:

- Happy path: dry-run tidak menulis (hash sama) + laporan
  would-raise; apply nyata menaikkan bare + membuat baris
  qualified `dup@0x5000` tanpa menyentuh baris bare `dup`;
  `--backup` membuat `.bak`; tidak ada file tmp tertinggal;
  run ulang `raised=0` dan file byte-identik.
- Veto: pass+fail simbol sama → `VETO-CANDIDATE`, default tetap
  naik exit 3; `--veto` memblokir hanya simbol konflik;
  pass qualified vs fail bare nama sama terdeteksi name-only dan
  terblokir `--veto`; sudah-verified lalu crash dilaporkan,
  status dipertahankan.
- Summary: `cases`/`pass`/`checks` meleset dan summary sampah →
  exit 2 tanpa tulis; parsial tanpa summary diterapkan +
  WARNING, ditolak `--require-summary`; record sesudah summary
  abort.
- Fail-closed (masing-masing exit 2, hash overrides utuh, tanpa
  traceback): JSON terpotong, `symbols` string, status `Pass`,
  pass failures=5, pass checks=0, pass tanpa detail, `fatal`,
  record tak dikenal, `group` kosong, file kosong, hanya
  `loaded`, file hilang, tanggal rusak; default tanggal = hari
  ini masuk notes.
- Refused/unresolved: bare duplikat, qualified alamat salah,
  simbol tak dikenal → `REFUSED` ×3; unik tanpa override →
  `UNRESOLVED` ×1; simbol baik di case yang sama tetap naik,
  exit 3, hitungan baris akhir cocok.
- Dry-run terhadap ledger repo asli (file sintetis `/tmp`,
  simbol reversed unik `_ZN14CCollisionDataC1Ev` pass+fail
  konflik + `_ZN7CVector9NormaliseEv` sudah verified):
  `VETO-CANDIDATE` tercetak, `raised=1 verified_total=12637
  already_verified=1 veto_candidates=1 dry_run=1`, exit 3,
  sha256 kedua file ledger **OK identik** sesudahnya.
- `python3 -m py_compile` bersih. Perubahan slice ini hanya
  `device-test/tools/apply_verified.py` + dokumen ini (file lain
  yang kotor di tree adalah worker batch20 paralel).

## Yang BELUM ada / BELUM TERBUKTI

1. **Belum pernah jalan atas hasil perangkat nyata** sesudah
   hardening ini (ADB mati). Risiko regresi utama: file hasil
   lama/nyata yang formatnya menyimpang dari asumsi loader
   (mis. detail pass tanpa checks/failures, summary dari loader
   versi lain) kini abort exit 2 alih-alih diterapkan sebagian.
   Itu disengaja (fail-closed), tapi koordinator checkpoint
   pertama wajib membaca baris `ERROR` apa adanya, bukan
   mengedit file hasil agar lolos.
2. Veto lintas file dan tier bukti notes (item 3 next-queue)
   belum dikerjakan; `verified_total` tetap hitungan baris
   override, bukan angka ledger — angka resmi tetap dari
   `docs/PROGRESS.md` sesudah regen.
3. RUN-PLAN/RUN-PLAN-BATCH belum diperbarui menyebut flag/exit
   code baru (di luar scope slice ini; usulan: checkpoint
   pertama jalankan `--dry-run` dulu per file, simpan stdout,
   baru apply; catat exit 3). Keputusan `--veto` jadi default
   atau tidak = koordinator/Farhan, bukan slice ini.
