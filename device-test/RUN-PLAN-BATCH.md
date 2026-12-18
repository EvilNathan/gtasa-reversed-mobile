# RUN-PLAN-BATCH — eksekusi run perangkat wave20–sekarang, per grup terfilter

Pengganti `RUN-PLAN.md` (wave32, basi). Ditulis saat HEAD `19e95df`
(wave171), verified **12.636/18.265 (69,18%)**, ADB offline sejak
wave19 (proxy closed saat CONNECT ke cloud phone SM-A5560
`100.103.107.67:5555`, tunnel lokal `15022`). Rencana ini siap
dijalankan **seketika ADB pulih**, tanpa riset ulang. Semua angka di
bawah hasil inventaris `DT_TEST` di `device-test/native/tests/*.cpp`
+ `ledger/functions-arm64.csv` pada HEAD tersebut (TERAMATI dari
grep/parse, bukan dari run perangkat).

## 1. Cakupan pending (cara hitung + angka)

Definisi pending = grup yang (a) memuat case baru sejak commit run
terakhir `c9a8b13` ("Wave 19 verified: 12,636"), atau (b) sisa wave19
yang belum jalan (RESULTS.md), atau (c) file adapter lama yang
berubah sesudah `c9a8b13` tanpa case baru (fix logika/varian —
grupnya wajib run ulang utuh).

- Inventaris total HEAD `19e95df`: **195 file test, 263 grup filter,
  15.377 case**, 16.978 klaim unik, 4.342 klaim unik belum verified.
- Sejak `c9a8b13`: 1.785 case baru di 209 grup; 152 file test baru;
  12 file test lama berubah; 52 file `source/` berubah (fix).
- **Pending rencana ini: 218 grup, 10.339 case** yang akan jalan
  (grup lama jalan utuh, case lama ikut lagi — tidak berbahaya,
  `apply_verified.py` hanya menaikkan yang belum verified).
  Klaim belum verified di cakupan ini ±3.9–4.0 ribu unik (plafon
  kenaikan, bukan janji; yang naik hanya `status=pass`).
- Sisa wave19 (belum pernah jalan): `emuimm gl2 libalc library
  rwstuff worldaudio` — 83 case.
- Fix-only (tanpa case baru): `animation_wave15 audio15 ped_wave12
  wave15png wave15jpg wave15mpg` — 2.029 case.
- `test_batch_*.cpp`: **tidak ada** saat inventaris ini (tentatif —
  worker paralel bisa menambah). Sebelum build, inventaris ulang
  (§3 langkah 0); grup baru yang muncul disisipkan ke batch kecil
  (B2–B9) urut klaim belum-verified terbanyak, jangan mengubah
  urutan batch lain.
- Di luar cakupan: 45 grup tanpa case baru/fix sejak `c9a8b13`
  (termasuk raksasa `tasks_wave9` 1.821 case/0 klaim belum verified,
  `tasks_wave10`, `tasks`, `rw2`) — tidak di-run; verified mereka
  sudah tercatat. `structural` tetap di-run sebagai smoke (§5).

Filter loader hanya cocok **persis nama grup atau nama case**
(`loader.cpp`: `filter != cs.group && filter != cs.name`), satu
string per run; grup tidak bisa dipecah kecuali per nama case.
Timeout per case 25 dtk (structural 120 dtk), fork-per-case: crash
satu case tidak menghentikan grup.

## 2. Aturan main (pelajaran wave14/17/19, tetap berlaku)

1. `results.jsonl` **ditimpa tiap run** (`fopen "w"`) → pull +
   rename sesudah **setiap grup**, bukan sesudah batch.
2. Hasil disimpan di `~/workspace/gtasa-results/<tanggal>-<HEAD>/`
   (di luar `/tmp`; VM restart pernah memakan run), satu file
   `<grup>.jsonl` per grup + `run-log.tsv`.
3. `am start` tidak menunggu selesai; start kedua = thread kedua
   menimpa file sama. Wajib `force-stop` sebelum tiap grup + poll
   `progress.txt` sampai baris `DONE`.
4. Cache `/sdcard/GTASA` hanya dibaca. APK
   `com.evilnathan.gtasareversed.test`, bukan samptest; jangan
   sentuh samptest/proposals selama run.
5. Verified hanya dari case `pass` di file hasil yang selamat
   ter-pull. Run mati di tengah: file parsial sah untuk case yang
   sudah tertulis (emit di-flush per case); grup itu tetap dicatat
   belum tuntas dan diulang utuh bila waktu memungkinkan.
6. Farhan sedang memakai HP (foreground aplikasinya) = **tunda**,
   jangan rebut layar, jangan `force-stop` aplikasi Farhan, jangan
   kirim keyevent membangunkan layar yang sedang dipakai.

## 3. Persiapan: tunnel, foreground, inventaris ulang

Perangkat: SM-A5560 (Galaxy A55), Tailscale `100.103.107.67`, ADB
tcpip 5555, tunnel `127.0.0.1:15022`.

```sh
# 0. inventaris ulang (grup/case bisa bertambah sesudah rencana ini)
cd ~/workspace/gtasa-reversed-mobile
git log --oneline -1; git status --short
grep -rhoE 'DT_TEST\(\s*[A-Za-z0-9_]+' device-test/native/tests/*.cpp \
  | sed -E 's/DT_TEST\(\s*//' | sort | uniq -c | sort -rn | head -30
ls device-test/native/tests/test_batch_*.cpp 2>/dev/null   # tentatif

# 1. tunnel + perangkat
adb devices                       # harus ada 127.0.0.1:15022  device
adb connect 127.0.0.1:15022       # kosong/offline: connect ulang dulu
adb -s 127.0.0.1:15022 shell getprop ro.product.model   # SM-A5560

# 2. foreground (ulangi sebelum SETIAP batch)
adb -s 127.0.0.1:15022 shell dumpsys power | grep -E 'mWakefulness='
adb -s 127.0.0.1:15022 shell dumpsys activity activities | grep -E 'topResumedActivity|ResumedActivity'
adb -s 127.0.0.1:15022 shell dumpsys window windows | grep -E 'mCurrentFocus|mFocusedApp'
```

Lanjut hanya bila layar mati (`Asleep`/`Dozing`) atau foreground
launcher/aplikasi test sendiri. Aplikasi Farhan di foreground =
tunda batch, kerjakan host, cek lagi nanti.

Tunnel mati (proxy closed CONNECT / `adb devices` kosong berulang):

```sh
pgrep -af adb_tunnel.py
setsid nohup python3 ~/workspace/adb_tunnel.py 15022 100.103.107.67 5555 \
  >> ~/workspace/adb_tunnel.log 2>&1 < /dev/null &
sleep 2; adb connect 127.0.0.1:15022; adb devices
tail -5 ~/workspace/adb_tunnel.log
```

- Koneksi ADB sering putus sendiri walau tunnel hidup — `adb
  connect` ulang dulu, jangan simpulkan HP mati dari satu
  `adb devices` kosong.
- Tunnel hidup tapi CONNECT ke `100.103.107.67:5555` terus ditolak/
  tertutup: kemungkinan HP reboot → tcpip 5555 mati → butuh port
  wireless-debug + kode pairing baru **dari Farhan**. Jangan pairing
  sendiri, jangan tebak port. Laporkan: grup terakhir tuntas +
  parsial, lalu apply hasil yang sudah ter-pull (§8) dan berhenti
  run perangkat sampai Farhan memberi port/kode.
- Sesudah pairing baru dari Farhan: tunnel ke port wireless-debug
  yang ia beri, `adb pair 127.0.0.1:<port-pairing>` dengan kodenya,
  lalu `adb tcpip 5555` agar port stabil, kembalikan tunnel ke
  `15022 -> 100.103.107.67:5555`, verifikasi model SM-A5560.

## 4. Build + install (sekali, sebelum B0)

```sh
cd ~/workspace/gtasa-reversed-mobile
git status --short                # tree bersih kecuali proposals/ untracked; catat HEAD
cd device-test
GTASA_LIB_DIR=$HOME/workspace/samptest/app/src/main/jniLibs/arm64-v8a ./build_apk.sh
```

- `build_apk.sh` menjalankan `tools/gen_includes.py` (menolak nama
  case duplikat + klaim bare-name duplikat; klaim duplikat wajib
  `mangled@0xADDR`), mencetak `libGTASA.so sha256:`, lalu
  `cases=... symbols=... ledger=18265`. Cocokkan `cases=` dengan
  inventaris ulang §3.0; beda = ada file test yang tidak ter-parse,
  berhenti dan periksa.
- Sha256 yang diharapkan dari RESULTS.md: `ab39a4ce…073355`. Catat
  sha aktual apa adanya. Beda dari itu = berhenti, lapor koordinator
  (hash terkunci `12527bfd…` di `docs/TARGET.md`/`AGENTS.md` vs file
  `ab39a4ce…` yang dipakai ledger adalah keputusan Farhan yang belum
  diambil — jangan putuskan sendiri di tengah run).
- Build gagal di `gen_includes.py`/kompilasi = perbaiki di host
  dulu; jangan install APK lama lalu menganggapnya build ini.

```sh
adb -s 127.0.0.1:15022 install -r build/gtarev-test.apk
adb -s 127.0.0.1:15022 shell dumpsys package com.evilnathan.gtasareversed.test \
  | grep -E 'lastUpdateTime|versionCode'    # pastikan build ini yang terpasang
mkdir -p ~/workspace/gtasa-results/$(date +%F)-$(git -C .. rev-parse --short HEAD)
```

## 5. Pola run per grup (semua batch)

```sh
DEV=127.0.0.1:15022
OUT=~/workspace/gtasa-results/$(date +%F)-$(git rev-parse --short HEAD)
PKG=com.evilnathan.gtasareversed.test
run_group() {   # $1 = nama grup ATAU nama case persis
  g=$1; t0=$(date +%s)
  adb -s $DEV shell am force-stop $PKG
  adb -s $DEV shell am start -n $PKG/.MainActivity --es filter "$g" >/dev/null
  for i in $(seq 1 240); do          # poll 5 dtk, batas tunggu 20 mnt/grup
    sleep 5
    p=$(adb -s $DEV shell cat /sdcard/Android/data/$PKG/files/progress.txt 2>/dev/null)
    case "$p" in DONE*) break;; esac
  done
  adb -s $DEV pull /sdcard/Android/data/$PKG/files/results.jsonl "$OUT/$g.jsonl"
  echo -e "$g\t$(( $(date +%s) - t0 ))s\t$(tail -1 "$OUT/$g.jsonl")" >> "$OUT/run-log.tsv"
  tail -1 "$OUT/$g.jsonl"            # {"summary":"DONE cases=.. pass=.. ..."}
  wc -l "$OUT/$g.jsonl"              # = case grup + 2 (loaded + summary)
}
```

- `progress.txt`: `<n> cases done, running <grup>/<case>` +
  `pass=/fail=/crash=/timeout=`; selesai = baris `DONE`.
- Sesudah pull cocokkan `cases=` summary dengan jumlah case grup di
  tabel §6. Beda/tidak ada summary = run tidak tuntas/tertimpa:
  catat, ulang grup itu sebelum lanjut batch berikut.
- Grup belum DONE sesudah batas tunggu: jangan force-stop membabi
  buta. Lihat laju `cases done` antar-poll, ekstrapolasi sisa;
  pull salinan parsial ke `$OUT/<grup>.partial.jsonl` (run tetap
  jalan), putuskan tunggu atau tandai belum tuntas.
- Antar batch: ulangi cek foreground §3.2 + `adb devices`.

### B0 smoke + oracle (wajib pertama, ±beberapa menit)

```sh
run_group structural        # 1 case, timeout 120 dtk; failures terakhir 73
run_group ai_small          # 1 case wave20; bukti pipa filter+pull+summary
run_group w58_hide_damaged  # oracle wave58, belum run ulang sesudah fix HideDamaged wave133
run_group w134_plain        # belum run ulang sesudah refactor helper wave135
```

`w58_hide_damaged` (grup `wave58`) dan `w134_plain` (grup `wave134`)
dijalankan per nama case lebih dulu sebagai oracle: keduanya
menilai fix yang jadi fondasi klaim wave133–135. Hasilnya dicatat
apa adanya (pass/fail/crash) di laporan; grup utuhnya tetap jalan
lagi di batch kecilnya (B3/B7) — duplikasi tidak berbahaya.
`ai_small` juga muncul di B5; boleh dilewati di sana bila smoke
sudah DONE ter-pull, catat pilihan di `run-log.tsv`.

## 6. Batch (urutan eksekusi B0 → B20)

Prinsip urutan: sisa wave19 + grup kecil/klaim baru terbanyak dulu
(kenaikan verified terbesar ter-pull paling awal bila tunnel mati
lagi), medium berikutnya, varian raksasa terakhir, `hud_wave15`
paling akhir. Format grup: `nama(case/klaim-belum-verified)`.
Estimasi ≤±15 menit/batch adalah **target perencanaan, BELUM
TERBUKTI** — belum ada pengukuran detik-per-case tercatat. Batch
kecil dibatasi 24 grup (overhead force-stop+start+poll per grup
mendominasi), medium ≤±800 case, raksasa satu grup per batch.
Kalibrasi dari B1+B2: catat detik nyata per grup dari
`run-log.tsv`; bila laju nyata membuat batch berikut >15 menit,
pecah batch itu di batas grup sebelum mulai (jangan pecah grup,
kecuali catatan hud di B20).

### B1 sisa wave19 — 6 grup, 83 case
`emuimm(9/84) gl2(11/63) libalc(11/68) library(22/55) rwstuff(4/27)
worldaudio(26/48)`

### B2–B9 grup kecil (≤20 case) — 188 grup, 1.017 case
Diurut klaim belum-verified menurun.

- **B2** (24 grup, 222 case): `wave24(17/186) wave28(12/94)
  world_postfx(19/80) w22pipes(5/75) wave29(11/73) w22rq(10/69)
  library1(13/64) wave34(11/53) w22pipe(8/53) wave27(12/51)
  lib2os(6/45) w22vis(6/43) wave31(9/42) wave32(7/40) wave35(9/39)
  w22core(11/37) wave23(10/37) wave36(7/32) libjpegd(5/23)
  libnv(8/21) worldaudio06(5/21) fclass(10/20) wave30(7/19)
  libsrcbuf(4/19)`
- **B3** (24 grup, 223 case): `weapon_ai(3/19) w22texdb(4/18)
  wave33(14/16) hudui(4/16) wave41(15/15) wave51(15/15)
  wave99(8/15) models(19/13) wave44(12/12) wave52(12/12)
  wave40(11/11) wave47(11/11) pedvehicle06(7/11) pedvehicle08(4/11)
  wave38(11/10) wave46(10/10) wave53(10/10) wave98(6/10)
  pedvehicle07(2/10) wave106(9/9) wave39(9/9) wave43(9/9)
  wave50(9/9) wave60(9/9)`
- **B4** (24 grup, 174 case): `wave100(5/9) wave37(4/9)
  collision_misc(3/9) pedvehicle(2/9) wave45 wave48 wave54 wave55
  wave56 wave57 wave58 wave59 wave61 wave62 wave63 wave64 wave65
  wave66 wave67 wave68 wave69 wave70 wave71 wave72` (masing-masing
  8/8 kecuali empat pertama)
- **B5** (24 grup, 195 case): `wave73 wave74 wave75 wave76 wave78
  wave79 wave80 wave81 wave82 wave83 wave84 wave85 wave86 wave87
  wave88 wave89 wave90 wave92` (8/8), `gameother(5/8)
  gameanim(18/7) wave102(7/7) wave104(7/7) wave77(7/7) wave93(7/7)`
- **B6** (24 grup, 84 case): `audio_w08(4/7) wave97(6/6)
  coremath_g06(4/6) coremath_g09(4/6) pedvehicle10(3/6)
  entity_misc(2/6) lib2war(2/6) w22skin(2/6) wave91 wave94 wave95
  wave96` (5/5), `coremath_g03(4/5) wave101(4/5) libpngread(3/5)
  coremath8(2/5) ai_small(1/5) wave108(4/4) wave139(4/4)
  wave140(4/4) coremath_g02(3/4) wave111(2/4) wave105(3/3)
  wave107(3/3)`
- **B7** (24 grup, 51 case): `wave109 wave112 wave137 wave151
  wave152` (3/3), `hudui06(1/3) platform9(1/3) fx10(2/2)
  skin_hanim(2/2) wave103 wave114 wave115 wave119 wave122 wave123
  wave124 wave125 wave126 wave127 wave128 wave129 wave130 wave131
  wave133` (2/2)
- **B8** (24 grup, 48 case): `wave134 wave136 wave138 wave141
  wave150 wave153 wave154 wave155 wave156 wave157 wave158 wave159
  wave160 wave161 wave162 wave163 wave164 wave165 wave166 wave167
  wave168 wave169 wave170 wave171` (masing-masing 2/2)
- **B9** (20 grup, 20 case): `audiohw(1/2) hudui05(1/2)
  coremath10 wave110 wave113 wave116 wave117 wave118 wave120
  wave121 wave132 wave135 wave142 wave143 wave144 wave145 wave146
  wave147 wave148 wave149` (masing-masing 1/1 kecuali dua pertama)

### B10–B14 medium (21–500 case) — 18 grup, 3.094 case
- **B10** (637 case): `wave15(492/325) globalctor(145/145)` —
  `globalctor` klaim qualified `mangled@0xADDR`; lihat §8.
- **B11** (460 case): `save_wave15(460/92)`
- **B12** (647 case): `platform15(451/83) platform(153/41)
  coremath(22/41) audio(21/39)`
- **B13** (798 case): `audio15(392/30) wave15png(216/29)
  wave42(24/24) wave49(24/24) events(55/23) entity(31/20)
  wave15jpg(56/8)`
- **B14** (552 case): `wave15al(89/5) vehicle2(52/4) core15(339/2)
  wave15mpg(72/0)` — klaim hampir semua sudah verified; nilai run
  ini regresi/fix, bukan kenaikan.

### B15–B20 varian raksasa — 6 grup, 6.145 case, satu grup/batch
- **B15** `animation_wave15(636/32)` (fix-only)
- **B16** `ped_wave12(657/95)` (fix-only)
- **B17** `ped_wave13(674/132)`
- **B18** `tasks_wave11(766/22)`
- **B19** `vehicle_wave14(992/189)`
- **B20** `hud_wave15(2420/214)` — historis crash-heavy
  (712/2.206 crash wave19). Hampir pasti >15 menit: pantau laju
  2 menit pertama, pull salinan parsial tiap ±10 menit ke
  `$OUT/hud_wave15.partial-<jam>.jsonl` **tanpa** menghentikan run,
  biarkan sampai DONE selama foreground aman. Jangan pecah per
  nama case (2.420 run terpisah, overhead jauh lebih besar) kecuali
  Farhan mengambil HP kembali — saat itu pull parsial terakhir,
  catat `cases done` terakhir, dan grup dinyatakan belum tuntas.

Total: B0 smoke/oracle + B1–B20 = **218 grup, 10.339 case**
(+4 run B0). Risiko run penuh tanpa filter (jangan lakukan):
satu file hasil untuk 15.377 case, mati di tengah = semua hasil
belum ter-pull hilang/tertimpa, tanpa titik simpan per grup —
persis kegagalan wave14 (full run mati dua kali).

## 7. Tunnel mati di tengah batch

Run di HP **tetap jalan** (thread aplikasi, bukan sesi adb).

1. `adb connect 127.0.0.1:15022` ulang; cek `adb devices`.
2. Masih gagal → nyalakan ulang tunnel (§3), tunggu, connect lagi.
3. Tersambung → **sebelum run apa pun**, pull `progress.txt` +
   `results.jsonl` grup terakhir ke `$OUT/<grup>.jsonl`. DONE +
   `cases=` cocok = tuntas, lanjut grup berikut. Belum DONE tapi
   aplikasi jalan = tunggu poll. Aplikasi mati = file parsial sah;
   ulang grup utuh, catat di `run-log.tsv`.
4. Tidak bisa hidup lagi (CONNECT terus gagal): berhenti run
   perangkat, apply hasil ter-pull (§8, parsial sah), laporkan
   daftar grup tersisa persis + dugaan tcpip mati butuh
   port/pairing Farhan (§3). Jangan mengarang hasil grup yang
   belum jalan.

## 8. Apply + regen + commit (checkpoint per tahap)

Apply bersifat idempoten (baris verified tidak diubah lagi), jadi
aman diulang; lakukan per tahap agar kenaikan terkunci walau
tunnel mati lagi: sesudah **B9** (kecil), sesudah **B14** (medium),
sesudah **B20** (final). Commit+push di tiap checkpoint oleh
koordinator tunggal.

```sh
cd ~/workspace/gtasa-reversed-mobile
OUT=~/workspace/gtasa-results/<tanggal>-<HEAD>   # sesuaikan
for f in "$OUT"/*.jsonl; do
  case "$f" in *.partial*.jsonl) continue;; esac
  echo "== $f"
  python3 device-test/tools/apply_verified.py "$f" "$(date +%F)"
done
# Catat baris REFUSED apa adanya (klaim bare duplikat / qualified
# tidak cocok ledger) — jangan paksa naik manual.
# Baris akhir tiap file: passing symbols=.. claims=.. raised=.. verified_total=..

python3 tools/generate_ledger.py \
  --lib ~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so \
  --samptest ~/workspace/samptest
python3 tools/generate_progress_svg.py
grep -E 'verified \|' docs/PROGRESS.md | head -3
```

- Klaim qualified `mangled@0xADDR` (`globalctor`, wave30, dst):
  `apply_verified.py` hanya membuat/menaikkan baris override
  berkunci qualified; verifikasi sesudah regen bahwa baris itu
  benar naik di `ledger/functions-arm64.csv`. Belum naik =
  laporkan belum terpropagasi, jangan edit CSV ledger manual
  (hasil generator).
- `coverage.py` opsional per file untuk triase subsistem:
  `python3 device-test/tools/coverage.py "$OUT/<grup>.jsonl"`.
  Perhatian: ia mengunci bare mangled, jadi klaim qualified tampil
  sebagai unknown — bukan bukti gagal.
- Perbarui manual dengan angka nyata summary (jangan karang):
  `device-test/RESULTS.md` (tabel wave baru: cases,
  pass/fail/crash/timeout, verified sebelum→sesudah, structural
  failures, grup belum tuntas + alasan, hasil oracle B0),
  `README.md` (badge + baris verified — badge lama sudah basi).

```sh
git add ledger/status-overrides.csv ledger/functions-arm64.csv \
        docs/PROGRESS.md docs/assets/progress.svg \
        device-test/RESULTS.md README.md
git status --short   # pastikan tidak ada .so/.apk/*.jsonl/proposals ikut
git -c user.name=EvilNathan -c user.email=egaaziaa@gmail.com \
  commit -m "Verified wave20-171 batch <tahap>: <N> verified on-device A/B"
gh auth switch --user EvilNathan && git push origin main
gh auth switch --user NathanKanaeru
git log --oneline -1; git status --short
```

`<N>` = `verified_total` akhir apply/PROGRESS sesudah regen, bukan
estimasi §1. Hasil mentah tetap di `~/workspace/gtasa-results/`,
tidak di-commit.

## 9. Triase hasil per batch

Dari summary + `run-log.tsv`, per grup catat pass/fail/crash/
timeout dan detik nyata, lalu kelompokkan:

- **Pass** → naik verified lewat §8; tidak ada tindak lanjut.
- **Fail** (checks>0, failures>0) → divergensi perilaku nyata atau
  ekspektasi adapter salah; antrean triase host (disasm dulu),
  jangan ubah ekspektasi hanya agar hijau.
- **Crash/timeout** → fixture/setup atau simbol butuh state
  game/render/audio; periksa pola: crash massal `checks=0` satu
  grup = fixture rusak (preseden wave15/17), bukan 600 bug sumber.
- **Regresi**: grup yang dulu pass kini fail/crash (terutama B14,
  fix-only B13/B15/B16, oracle B0) dilaporkan eksplisit sebagai
  regresi, bukan ditelan angka total.
- **REFUSED** dari apply → klaim ambigu; perbaiki klaim jadi
  qualified di adapter pada wave berikutnya, verified tidak naik
  untuk simbol itu sekarang.
- Structural failures berubah dari 73 → catat selisihnya; naik =
  simbol hilang di salah satu sisi, periksa sebelum commit final.

## 10. Laporan akhir koordinator

- Per batch: grup, case, pass/fail/crash/timeout (dari summary),
  detik nyata, grup tidak tuntas + alasan.
- Verified 12.636 → sesudah (angka regen), structural failures,
  hasil oracle `w58_hide_damaged` + `w134_plain`, baris REFUSED.
- Commit hash tiap checkpoint + push terverifikasi, atau status
  parsial §7.4 dengan daftar grup tersisa persis.
- BELUM TERBUKTI sampai run benar-benar jalan: estimasi
  ≤15 menit/batch, laju detik-per-case, pass-rate klaim wave20–171,
  dan apakah tunnel/pairing pulih tanpa port baru dari Farhan.
