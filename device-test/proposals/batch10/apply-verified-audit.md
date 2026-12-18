# Audit kesiapan `apply_verified.py` untuk run B0–B20

HEAD diaudit: `7ede7ab`. Metode: baca `device-test/tools/apply_verified.py`
(89 baris), `RUN-PLAN-BATCH.md` §2/§5/§7/§8/§9, `loader.cpp` (format emit),
`tools/generate_ledger.py` (propagasi qualified), lalu uji sintetis di
`/tmp/applytest/` (ledger mini + salinan ledger asli) — **ledger repo tidak
disentuh** (`git status` tetap hanya `?? device-test/proposals/`).
Semua perilaku di bawah TERAMATI dari uji sintetis, kecuali ditandai lain.

**Vonis: SIAP dipakai untuk B0–B20** dengan prosedur §8 apa adanya, asal
koordinator sadar 5 risiko di §4 (terutama: klaim parsial ikut naik,
pass-lalu-fail tidak diveto, file `.partial` dilewati loop §8, baris
terpotong membatalkan satu file penuh, `verified_total` ≠ angka ledger).
Tidak ada perubahan script yang wajib sebelum run; perbaikan yang
disarankan bersifat laporan/validasi, bukan kebenaran kenaikan.

## 1. Cara pakai persis

```sh
cd ~/workspace/gtasa-reversed-mobile
python3 device-test/tools/apply_verified.py <results.jsonl> [YYYY-MM-DD]
```

- Argumen 1 wajib: satu file JSONL hasil satu grup (format loader:
  baris `{"loaded":...}`, per case
  `{"group","case","status","symbols":[...],"detail":{...}}`, baris akhir
  `{"summary":"DONE ..."}`). Argumen 2 opsional: tanggal untuk notes;
  **default `2026-12-17` (basi)** — selalu beri `"$(date +%F)"` seperti §8.
  Nama perangkat di notes ter-hardcode `SM-A5560`.
- Script selalu menulis `ledger/status-overrides.csv` di repo-nya sendiri
  (ROOT = `parents[2]` dari lokasi script), membaca
  `ledger/functions-arm64.csv` untuk cek duplikat. **Tidak ada dry-run,
  tidak ada backup, tidak ada flag lain.** Menjalankannya = langsung
  mengubah overrides.
- Prosedur checkpoint §8 (sesudah B9b / B14 / B20): loop semua
  `$OUT/*.jsonl` kecuali `*.partial*.jsonl`, catat baris `REFUSED`,
  lalu regen ledger + SVG, ambil angka verified dari `docs/PROGRESS.md`
  sesudah regen (bukan dari output apply — lihat risiko 5).
- Output per file: nol/lebih baris `REFUSED ...`, lalu satu baris
  `passing symbols=N claims=M raised=R verified_total=T`.
  `passing` = simbol unik di case `pass`; `claims` = sesudah penolakan
  ambigu; `raised` = baris override yang berubah/dibuat pada run ini;
  `verified_total` = baris `verified` di overrides sesudah tulis.
- Exit code 0 walau ada `REFUSED`; loop §8 tidak berhenti karenanya —
  REFUSED wajib dicatat manual dari stdout (§8/§9 sudah menginstruksikan).

## 2. Perilaku per status (TERAMATI sintetis)

| Status case | Perilaku |
|---|---|
| `pass` | **Semua** simbol di `symbols[]` dinaikkan ke `verified` (baris override bare yang ada), notes ditambah `; device A/B pass <tanggal> SM-A5560 case <group>/<case> (device-test)`. Simbol yang sama di beberapa case pass: case pass **pertama** yang jadi atribusi notes. |
| `fail` / `crash` / `timeout` | Diabaikan total: tidak menaikkan, **tidak memveto/menurunkan** simbol yang pass di case/file lain, tidak dilaporkan. |
| `loaded` / `summary` / `fatal` (tanpa `status`) | Diabaikan. Summary **tidak divalidasi** (cases=/pass= tidak dicocokkan). |
| status lain / kapital (`Pass`) | Diabaikan diam-diam (perbandingan persis `"pass"`). |
| sudah `verified` | Tidak diubah, notes tidak didobel; run ulang file yang sama = `raised=0` (idempoten, teruji). |
| file parsial tanpa summary | Case `pass` yang sudah tertulis **tetap diterapkan** — sesuai §2.5/§7 (parsial sah), tapi lihat risiko 3 soal loop §8. |
| `symbols` kosong/null/hilang | Case pass tanpa klaim (mis. `structural`) tidak berpengaruh. |

Loader sendiri hanya mengemit `pass` bila `checks>0 && failures==0`
(`loader.cpp` runOne); crash/timeout dari fork-per-case. Apply tidak
memeriksa ulang `detail` sama sekali (lihat risiko 1).

## 3. Qualified, duplikat, dan propagasi ke ledger

- Klaim `mangled@0xADDR`: diterima hanya bila `(mangled,address)` cocok
  **tepat 1** baris ledger; alamat dinormalisasi ke `0x%X` (huruf kecil/
  `0X`/nol depan aman). Membuat/menaikkan **hanya** baris override
  berkunci qualified itu (dibuat baru di akhir file bila belum ada);
  baris bare bersama keluarga duplikat tidak disentuh. Teruji dengan
  `_ZLdup@0x5631e4` dan salinan asli `__cxx_global_array_dtor@0x232464`.
- Klaim bare untuk nama yang duplikat di ledger (7 nama / 45 baris:
  `__cxx_global_array_dtor` ×32, `.3` ×3, `.10` ×2, `.4` ×2, 3 nama
  `_ZL*` jpeg ×2) → `REFUSED`, tidak naik. Qualified alamat salah →
  `REFUSED ... matches 0 ledger rows`. Keduanya fail-closed, exit tetap 0.
- **Propagasi qualified SUDAH jalan**: `generate_ledger.py` mengecek
  kunci `f"{name}@0x{addr:X}"` sebelum nama bare, jadi sesudah regen
  baris qualified naik di `functions-arm64.csv` dan saudara duplikatnya
  tetap status bare (`reversed`). Docstring `apply_verified.py` yang
  bilang qualified "inert until generate_ledger learns" **sudah basi** —
  jangan percaya docstring itu; verifikasi §8 sesudah regen tetap wajib
  sebagai bukti, tapi hasil yang diharapkan sekarang adalah naik.
  Saat audit: 0 baris qualified di overrides, 12.636 verified /
  5.594 reversed, 18.230 baris data.
- 3 kunci override duplikat yang ada persis 3 nama jpeg `_ZL*` (2 baris
  bare per nama) — terlindungi karena klaim bare-nya REFUSED. Tetapi
  secara umum script menaikkan **semua** baris override berkunci sama:
  kunci duplikat untuk nama unik-ledger akan `raised=2` dan
  `verified_total` +2 untuk 1 fungsi (teruji sintetis). Tidak terjadi
  pada data sekarang.
- Klaim qualified untuk nama yang **unik** di ledger juga diterima dan
  membuat baris qualified terpisah di samping baris bare (teruji):
  regen memprioritaskan qualified sehingga ledger benar 1 verified,
  tetapi bila kelak klaim bare-nya ikut pass, `verified_total` menghitung
  2 untuk 1 fungsi. Adapter seharusnya hanya meng-qualified keluarga
  duplikat (gen_includes menegakkan arah sebaliknya); koordinator cek
  `git diff` overrides untuk kunci `@0x` baru yang namanya bukan keluarga
  duplikat di atas.

## 4. Risiko (urut dampak)

1. **Klaim parsial ikut naik — risiko utama.** Apply menaikkan seluruh
   `symbols[]` case pass tanpa melihat `detail.checks/failures/
   nearMisses`: sintetis `pass` dengan `checks=0, failures=5` tetap naik
   (loader tidak akan mengemit itu, tapi 1 check lulus yang mengklaim
   puluhan simbol akan menaikkan semuanya). Satu-satunya penjaga adalah
   kejujuran klaim adapter (preseden `openal_efx_livecontext` §12,
   tier lemah wave15). Apply tidak bisa membedakan simbol yang benar-
   benar terpanggil vs ikut terklaim. Mitigasi tetap di triase adapter,
   bukan di apply.
2. **Tidak ada veto regresi.** Simbol pass di satu case lalu fail/crash
   di case/file lain (atau sudah verified lalu grupnya kini fail, mis.
   B14/fix-only/oracle B0) tetap verified, tanpa peringatan apa pun.
   Regresi hanya terlihat dari summary/run-log (§9) — jangan simpulkan
   "tidak ada regresi" dari output apply.
3. **Loop §8 melewati file parsial.** `case *.partial*.jsonl) continue`
   berarti hasil parsial yang sah menurut §2.5/§7.4 (tunnel mati,
   `hud_wave15.partial-<jam>.jsonl` B20) **tidak** diterapkan checkpoint
   kecuali koordinator menjalankannya eksplisit per file (atau rename
   sesudah memastikan isinya final). Catat keputusan itu di run-log agar
   tidak dobel/lupa; idempotensi membuat dobel tidak berbahaya.
4. **Satu baris JSON rusak membatalkan seluruh file.** Baris terakhir
   terpotong (pull saat loader menulis) atau case pass tanpa
   `group`/`case` → traceback, exit 1, **tidak ada** simbol file itu yang
   diterapkan (parse sebelum tulis, overrides utuh — fail-closed, tapi
   kehilangan semua pass file itu). Perbaikan manual: buang baris
   terpotong terakhir saja, jalankan ulang; jangan edit baris case.
   `symbols` berupa string (bukan list) diam-diam diiterasi per karakter
   dan tidak menaikkan apa-apa — format loader selalu list, jadi ini
   hanya relevan untuk file hasil editan tangan (jangan edit).
5. **`verified_total` bukan angka verified ledger.** Ia menghitung baris
   override: termasuk baris qualified baru, potensi dobel kunci
   (risiko §3), dan tidak tahu baris ledger tanpa override. Simbol pass
   yang tak dikenal / tak punya baris override bare **diam-diam tidak
   naik** tapi tetap terhitung di `passing`/`claims` (teruji: selisih
   `claims` vs `raised` tidak dijelaskan output — campuran sudah-
   verified, tak dikenal, tanpa override). Angka commit `<N>` wajib dari
   PROGRESS sesudah regen (§8 sudah benar); untuk rekonsiliasi per file,
   bandingkan `git diff` overrides sebelum/sesudah checkpoint.
6. **Tulis ulang penuh tanpa atomik/backup.** Tiap file hasil menulis
   ulang seluruh overrides (±4,9 MB; salinan asli teruji ±1,1 dtk/file,
   diff bersih hanya baris yang naik — quoting CSV stabil). Crash di
   tengah tulis bisa memotong file; git adalah backup-nya, jadi
   checkpoint hanya dari tree bersih dan periksa `git diff --stat`
   sebelum commit. Urutan glob §8 alfabetis, bukan urutan batch —
   atribusi notes = case pass pertama menurut urutan itu, bukan yang
   paling baru; kosmetik, bukan kebenaran.

## 5. Hasil uji sintetis (`/tmp/applytest/`, repo tak disentuh)

Ledger mini (12 baris ledger, 11 override) + salinan ledger asli:

- Main: pass/fail/crash/timeout/loaded/summary dalam satu file →
  `passing symbols=11 claims=9 raised=7 verified_total=8`; 2 REFUSED
  (bare duplikat, qualified alamat salah); fail/crash/timeout-only tetap
  `reversed`; pass-lalu-fail tetap naik; sudah-verified tak berubah;
  tak dikenal + tanpa-override diam-diam tak naik; kunci override
  duplikat naik dua-duanya; qualified huruf kecil ternormalisasi
  `0x5631E4`, baris bare saudara tak disentuh; qualified nama unik
  membuat baris terpisah. Rerun file sama: `raised=0`, notes tak dobel.
- Parsial tanpa summary: pass tetap diterapkan (`raised=1`).
- Baris terakhir terpotong: `JSONDecodeError`, exit 1, overrides utuh.
- `pass` checks=0/failures=5: tetap naik; `Pass` kapital + `fatal`:
  diabaikan.
- Pass tanpa group/case: `KeyError`, exit 1, overrides utuh.
- Tanpa argumen tanggal: notes `2026-12-17` (default basi).
- Salinan ledger asli (18.265 baris): pass `__on_dlclose` +
  `__cxx_global_array_dtor@0x232464` + bare jpeg duplikat →
  1 REFUSED, `raised=2 verified_total=12638`, ±1,1 dtk, ukuran file
  +170 byte (persis 2 kenaikan + 1 baris qualified baru).

## 6. Rekomendasi koordinator (tanpa mengubah script sebelum run)

1. Jalankan persis loop §8 + tanggal eksplisit; simpan stdout loop ke
   `$OUT/apply-<checkpoint>.log` agar REFUSED tak hilang.
2. File `.partial` yang diputuskan sah: apply eksplisit per file dan
   catat di run-log (risiko 3).
3. Sesudah tiap checkpoint: `git diff ledger/status-overrides.csv`
   diperiksa untuk kunci `@0x` baru (hanya keluarga duplikat §3) dan
   jumlah baris berubah vs total `raised`; angka resmi dari PROGRESS
   sesudah regen; verifikasi baris qualified benar naik di
   `functions-arm64.csv`.
4. Regresi dibaca dari summary per grup (§9), bukan apply (risiko 2).
5. Perbaikan script opsional pasca-run (bukan syarat): perbarui
   docstring basi soal propagasi qualified, laporkan simbol
   tak dikenal/tanpa-override dan konflik pass-vs-fail, tolak
   `detail.failures>0`, tulis atomik via file sementara. Jangan ubah
   perilaku kenaikan di tengah run B0–B20.
