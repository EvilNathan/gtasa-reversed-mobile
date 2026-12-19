# Run-checklist — run perangkat berikutnya (sesudah B0+B1 parsial)

Audit host read-only 2026-12-19, HEAD `fb6169a`, ADB offline —
**tidak ada ADB/run yang dijalankan untuk audit ini**. Sumber:
`RUN-PLAN-BATCH.md` (termasuk header batch25), `proposals/batch10/
b0-checklist.md`, commit `4d66f88` + `fb6169a`, `RESULTS.md`,
`build_apk.sh`, `native/loader.cpp`, `tools/apply_verified.py
--help`, hitungan `DT_TEST` di HEAD, dan hasil mentah
`~/workspace/gtasa-results/2026-12-19-c3d931c/`.

## Keadaan awal (TERAMATI)

- Verified **12.710/18.265 (69,59%)** (`4d66f88`: B0+B1 parsial,
  apply multi-file veto `raised=74 refused=0`, 12.636→12.710).
  Tuntas ter-pull: `batch25` diag 3 case (2 pass/1 fail),
  `structural` 1 fail (**failures=79**, naik dari 73 lama),
  `ai_small` pass, `w58_hide_damaged` pass, `w134_plain` **crash
  signal 11**, `emuimm` 9 case (5/4), `gl2` 11 case (7/4).
  ADB mati lagi sesudah `gl2` (tunnel hidup, CONNECT ditolak).
  Hasil mentah: `~/workspace/gtasa-results/2026-12-19-c3d931c/`
  (7 file + `run-log.tsv`, tiap run ±8–9 dtk).
- `fb6169a` (batch29, sesudah run itu): loader plain-name fallback
  (`firstStartTime` dll: `_Z<len><name>` tanpa suffix → coba nama
  polos orig / `rev_<polos>`, exact match tetap menang, tetap
  fail-closed) + diagnostik `cmpOut` gl2 (first-diff rets/vals/
  bytes) + label `imm snapshot #<i>` emuimm. APK build OK
  `cases=16184`; APK di disk `device-test/build/gtarev-test.apk`
  60.621.808 byte, sha256 `7dadde9b…a785909` (audit ini). APK yang
  terpasang di HP adalah build `c3d931c` lama → **install ulang
  wajib** sebelum rerun, kalau tidak fallback/diagnostik tidak ada.
- Inventaris HEAD (hitung `DT_TEST` audit ini): **298 grup,
  16.184 case**. Koreksi atas angka RUN-PLAN-BATCH (inventaris
  `0fb8b60`, 16.112 case): `rwstuff` kini **3 case** (bukan 4),
  `wave24` **18 case** (bukan 17; B2 jadi 538 case), dan split
  wave18 batch25 membuat grup B21 `rwstuff_vis` **44 case**
  (bukan 6) + `rqtexdb` **34 case** (bukan 6) — klaimnya sama,
  case per-simbol. Semua grup B2–B20/B22 lain cocok hitungan
  case-nya dengan RUN-PLAN §6. Angka klaim per grup di RUN-PLAN
  adalah pra-kenaikan 74 → pakai sebagai urutan/densitas saja,
  bukan sisa persis. Plafon inventaris tetap 18.236/18.265
  (29 baris tak terklaim); sisa terklaim belum-verified
  18.236−12.710 = **5.526** (INFERENSI dari plafon lama +
  `symbols=26454` tak berubah; bukan janji realisasi).
- Filter loader cocok **persis nama grup ATAU nama case**, satu
  string per run (`loader.cpp:281`); timeout 25 dtk/case
  (structural 120 dtk), fork-per-case. `results.jsonl` ditimpa
  tiap run → pull + rename sesudah **setiap** grup. Hasil di
  `/sdcard/Android/data/com.evilnathan.gtasareversed.test/files/`
  (`results.jsonl` + `progress.txt`, selesai = baris `DONE`).
  Nol permission manifest; jangan `pm grant` apa pun. Bukan
  samptest; jangan sentuh samptest selama run.

Urutan eksekusi persis:
**§0 gerbang+install → §1 rerun batch25/emuimm/gl2/w134 →
§2 sisa B1 → §3 B2–B9c → §4 checkpoint apply → §5 B21 →
§6 B10–B14 → checkpoint → §7 B15–B20 → checkpoint final →
§8 B22 opsional.**

## 0. Gerbang: tunnel, foreground, build/install

```sh
cd ~/workspace/gtasa-reversed-mobile
git log --oneline -1; git status --short   # HEAD fb6169a; kode kotor = berhenti, lapor
DEV=127.0.0.1:15022
PKG=com.evilnathan.gtasareversed.test
OUT=~/workspace/gtasa-results/$(date +%F)-$(git rev-parse --short HEAD)
mkdir -p "$OUT"                            # JANGAN pakai ulang dir c3d931c lama

adb devices                                # harus: 127.0.0.1:15022  device
adb connect 127.0.0.1:15022                # kosong/offline: connect ulang dulu
adb -s $DEV shell getprop ro.product.model # harus SM-A5560
adb -s $DEV shell df -h /data | tail -1    # bebas >= ±300 MB
```

Tunnel mati: `pgrep -af adb_tunnel.py`, bila perlu
`setsid nohup python3 ~/workspace/adb_tunnel.py 15022 100.103.107.67 5555 >> ~/workspace/adb_tunnel.log 2>&1 < /dev/null &`
lalu connect ulang. CONNECT terus ditolak = dugaan HP reboot,
tcpip 5555 mati → butuh port wireless-debug + pairing **dari
Farhan**; jangan pairing/tebak port sendiri, berhenti di sini.
Sesudah pairing baru: tunnel ke port yang ia beri,
`adb pair 127.0.0.1:<port-pairing>`, `adb tcpip 5555`, kembalikan
tunnel `15022 -> 100.103.107.67:5555`, verifikasi SM-A5560.

Foreground (ulangi sebelum **setiap** batch §1–§8):

```sh
adb -s $DEV shell dumpsys power | grep -E 'mWakefulness='
adb -s $DEV shell dumpsys activity activities | grep -E 'topResumedActivity|ResumedActivity'
adb -s $DEV shell dumpsys window windows | grep -E 'mCurrentFocus|mFocusedApp'
```

Lanjut hanya bila layar `Asleep`/`Dozing` atau foreground
launcher/aplikasi test sendiri. Aplikasi Farhan di foreground =
tunda, jangan rebut layar/force-stop aplikasinya/kirim keyevent.

Build/install — bila HEAD masih `fb6169a` dan sha APK di disk
`7dadde9b…a785909`, APK itu yang di-install; HEAD sudah bergerak
atau sha beda → rebuild dulu:

```sh
sha256sum device-test/build/gtarev-test.apk
# rebuild bila perlu (gen_includes + cek header GL + sha libGTASA):
(cd device-test && GTASA_LIB_DIR=$HOME/workspace/samptest/app/src/main/jniLibs/arm64-v8a ./build_apk.sh)
# keluaran wajib: libGTASA.so sha256 ab39a4ce…073355 (catat apa adanya;
# beda = berhenti, lapor — hash terkunci 12527bfd… keputusan Farhan)
# dan cases=16184 symbols=26454 ledger=18265 di HEAD fb6169a.

# Selamatkan sisa hasil lama di HP sebelum install:
adb -s $DEV shell ls -la /sdcard/Android/data/$PKG/files/ 2>/dev/null
adb -s $DEV pull /sdcard/Android/data/$PKG/files/results.jsonl \
  "$OUT/pre-run-results.jsonl" 2>/dev/null || echo "tidak ada results lama (wajar)"

adb -s $DEV install -r device-test/build/gtarev-test.apk   # harus: Success
adb -s $DEV shell dumpsys package $PKG | grep -E 'lastUpdateTime|versionCode'
# lastUpdateTime harus barusan; versionCode kosong itu normal.
```

`INSTALL_FAILED_UPDATE_INCOMPATIBLE`: pull `results.jsonl`+
`progress.txt` dulu (uninstall menghapus `Android/data/$PKG/`),
baru uninstall + install tanpa `-r`, catat di laporan.
`INSTALL_FAILED_INSUFFICIENT_STORAGE`: bebaskan ruang, jangan
hapus `/sdcard/GTASA` tanpa perintah Farhan.

Pola run per grup (semua §1–§8; hapus progress/results sebelum
start agar `DONE` basi tidak terbaca — pelajaran b0-checklist §D):

```sh
run_group() {   # $1 = nama grup ATAU nama case persis; $2 = batas tunggu dtk (default 1200)
  g=$1; limit=${2:-1200}; t0=$(date +%s)
  adb -s $DEV shell am force-stop $PKG
  adb -s $DEV shell rm -f /sdcard/Android/data/$PKG/files/progress.txt \
                          /sdcard/Android/data/$PKG/files/results.jsonl
  adb -s $DEV shell am start -n $PKG/.MainActivity --es filter "$g" >/dev/null
  while :; do
    sleep 5
    p=$(adb -s $DEV shell cat /sdcard/Android/data/$PKG/files/progress.txt 2>/dev/null)
    case "$p" in DONE*) break;; esac
    if [ $(( $(date +%s) - t0 )) -ge $limit ]; then
      echo "TIMEOUT-TUNGGU $g sesudah ${limit}s; progress: $p"
      adb -s $DEV pull /sdcard/Android/data/$PKG/files/results.jsonl \
        "$OUT/$g.partial.jsonl" 2>/dev/null
      echo -e "$g\tTIMEOUT-TUNGGU\t$p" >> "$OUT/run-log.tsv"
      return 1
    fi
  done
  adb -s $DEV pull /sdcard/Android/data/$PKG/files/results.jsonl "$OUT/$g.jsonl"
  echo -e "$g\t$(( $(date +%s) - t0 ))s\t$(tail -1 "$OUT/$g.jsonl")" >> "$OUT/run-log.tsv"
  wc -l "$OUT/$g.jsonl"; tail -1 "$OUT/$g.jsonl"   # baris = case+2; summary DONE cases=..
}
```

Sesudah tiap pull: cocokkan `cases=` summary dengan angka di
checklist ini. Beda/tanpa summary = tidak tuntas/tertimpa: catat,
ulang grup itu sebelum batch berikut. `{"fatal":...}` di JSONL =
pipa rusak, berhenti. Timeout-tunggu: jangan force-stop membabi
buta, jangan start run kedua di atas run yang masih jalan; cek
laju `cases done` + `adb -s $DEV shell pidof $PKG`, file
`.partial.jsonl` sah untuk case tertulis. Tunnel mati di tengah:
run di HP tetap jalan; sambung ulang lalu pull progress+results
grup terakhir **sebelum** run apa pun (RUN-PLAN §7); tidak pulih
= apply hasil ter-pull (§4) + laporkan grup tersisa persis.

Smoke install (murah, ±9 dtk/run kemarin): `run_group ai_small 180`
(1 case, bukti pipa APK baru) dan `run_group structural 360`
(1 case; baseline failures=79, catat selisihnya). Keduanya tidak
menaikkan verified baru yang berarti; jangan hitung sebagai §1.

## 1. Rerun sesudah fb6169a — batch25, emuimm, gl2, w134

`batch25` diag dulu (header RUN-PLAN batch25: sebelum case
berklaim bergantung GOT), lalu dua grup yang diagnostiknya
diperbaiki, lalu oracle crash:

```sh
run_group batch25     180   # 3 case diag, 0 klaim
run_group emuimm      300   # 9 case
run_group gl2         300   # 11 case
run_group w134_plain  180   # 1 case (grup wave134)
```

- `batch25`: kemarin `timerand_diag_telemetry` fail
  `global firstStartTime` (2 pass/1 fail) — persis yang fallback
  polos `fb6169a` targetkan; pass sekarang = fallback terbukti di
  perangkat (BELUM TERBUKTI sampai run ini). Tetap fail = catat
  `firstFail` persis, lanjut (diag 0 klaim, bukan gerbang B1).
- `emuimm`: kemarin 5/4, fail `append_w19_c..f` semua
  `imm snapshot (first diff @2178: ff vs a5)` tanpa indeks
  snapshot. Rerun menilai label baru `imm snapshot #<i>` —
  catat indeks + offset per case; pass/fail apa adanya, jangan
  ubah ekspektasi agar hijau.
- `gl2`: kemarin 7/4, fail `gl2_light_getters/gl2_light_model/
  gl2_render_state/gl2_rt_clear` dengan `cmpOut` lama yang
  menyembunyikan lane divergen. Rerun menilai first-diff baru
  rets/vals/bytes — catat lane+indeks+nilai orig/rev per case.
- `w134_plain`: kemarin crash signal 11 (`checks=0`), klaim
  `_ZN17CVehicleModelInfo19SetAtomicRendererCBEP8RpAtomicPv`.
  Tidak ada klaim `fb6169a` memperbaikinya; rerun = cek apakah
  fallback polos mengubahnya. Crash lagi = catat, grup utuh
  `wave134` tetap jalan di B9; bukan alasan berhenti.
- File rerun masuk `$OUT` baru; file lama `c3d931c` **jangan**
  ikut apply lagi bersama file baru grup yang sama (veto
  lintas-file: pass baru vs fail lama = VETO-CANDIDATE dan
  terblokir `--veto`). Apply hanya file terbaru per filter.

## 2. Sisa B1 — libalc, library, rwstuff, worldaudio (63 case)

```sh
for g in libalc library rwstuff worldaudio; do run_group $g 600 || break; done
```

Urutan + case: `libalc` 12, `library` 22, `rwstuff` **3**
(RUN-PLAN menulis 4 — basi, summary wajib `cases=3`),
`worldaudio` 26. Klaim pra-kenaikan RUN-PLAN: 68/55/27/48.
Foreground check dulu; `break` = selesaikan grup gagal/timeout
itu (ulang/catatan parsial) sebelum lanjut §3.

## 3. B2–B9c grup kecil — 221 grup, ±1.719 case

Format `nama(case/klaim-pra-kenaikan)`; jalankan per batch
dengan loop di bawah tiap daftar, foreground check antar-batch.
Kalibrasi: batch >±15 menit menurut `run-log.tsv` → pecah di
batas grup (titik seimbang B2 sesudah 12 grup pertama =
`batch2_gameplatform`), jangan pecah grup.

- **B2** (24 grup, 538 case): `renderware(51/195) wave24(18/186)
  wave28(12/94) batch2(29/90) world_postfx(19/80) batch(23/79)
  batch4_coremath(8/77) w22pipes(5/75) wave29(11/73) batch3(53/71)
  w22rq(10/69) batch2_gameplatform(68/68) batch4world(66/66)
  library1(13/64) batch3_coremath(7/60) wave34(11/53) w22pipe(8/53)
  wave27(12/51) batch4(34/48) lib2os(6/45) batch_small(44/44)
  w22vis(6/43) gameother(15/43) wave31(9/42)`
- **B3** (24 grup, 346 case): `batch2world(40/41) wave32(7/40)
  batch5(10/40) wave35(9/39) batch_coremath(6/39) batch3world(39/39)
  w22core(11/37) wave23(10/37) batch_audio(37/37) batch2_coremath(8/36)
  wave36(7/32) batch_platform(31/31) batch8_gate(29/29) wave30(7/25)
  libjpegd(5/23) batch2_small(22/22) libnv(8/21) worldaudio06(5/21)
  fclass(10/20) libsrcbuf(4/19) weapon_ai(3/19) w22texdb(4/18)
  batchworld(17/17) batch3_gameplatform(17/17)`
- **B4** (24 grup, 238 case): `batch5_coremath(6/17) wave33(14/16)
  hudui(4/16) batch5_small(16/16) wave41(15/15) wave51(15/15)
  wave99(8/15) models(19/13) wave44(12/12) wave52(12/12) wave40(11/11)
  wave47(11/11) pedvehicle06(7/11) pedvehicle08(4/11) wave38(11/10)
  wave46(10/10) wave53(10/10) wave98(6/10) pedvehicle07(2/10)
  wave106(9/9) wave39(9/9) wave43(9/9) wave50(9/9) wave60(9/9)`
- **B5** (24 grup, 175 case): `wave100(5/9) wave37(4/9)
  collision_misc(3/9) pedvehicle(2/9) batch5world(9/9) wave45(8/8)
  wave48(8/8) wave54(8/8) wave55(8/8) wave56(8/8) wave57(8/8)
  wave58(8/8) wave59(8/8) wave61(8/8) wave62(8/8) wave63(8/8)
  wave64(8/8) wave65(8/8) wave66(8/8) wave67(8/8) wave68(8/8)
  wave69(8/8) wave70(8/8) wave71(8/8)`
- **B6** (24 grup, 194 case): `wave72(8/8) wave73(8/8) wave74(8/8)
  wave75(8/8) wave76(8/8) wave78(8/8) wave79(8/8) wave80(8/8)
  wave81(8/8) wave82(8/8) wave83(8/8) wave84(8/8) wave85(8/8)
  wave86(8/8) wave87(8/8) wave88(8/8) wave89(8/8) wave90(8/8)
  wave92(8/8) batch4_gameplatform(2/8) gameanim(18/7) wave102(7/7)
  wave104(7/7) wave77(8/8)`
- **B7** (24 grup, 90 case): `wave93(7/7) audio_w08(4/7) wave97(6/6)
  coremath_g06(4/6) coremath_g09(4/6) pedvehicle10(3/6)
  entity_misc(2/6) lib2war(2/6) w22skin(2/6) batch7(5/6) wave91(5/5)
  wave94(5/5) wave95(5/5) wave96(5/5) coremath_g03(4/5) wave101(4/5)
  libpngread(3/5) coremath8(3/5) ai_small(1/5) batch6(1/5)
  wave108(4/4) wave139(4/4) wave140(4/4) coremath_g02(3/4)`
  (`ai_small` boleh dilewati bila smoke §0 DONE ter-pull; catat.)
- **B8** (24 grup, 56 case): `wave111(2/4) batch4_small(4/4)
  wave105(3/3) wave107(3/3) wave109(3/3) wave112(3/3) wave137(3/3)
  wave151(3/3) wave152(3/3) hudui06(1/3) platform9(1/3) fx10(2/2)
  skin_hanim(3/3) wave103(2/2) wave114(2/2) wave115(2/2) wave119(2/2)
  wave122(2/2) wave123(2/2) wave124(2/2) wave125(2/2) wave126(2/2)
  wave127(2/2) wave128(2/2)`
- **B9** (24 grup, 48 case): `wave129(2/2) wave130(2/2) wave131(2/2)
  wave133(2/2) wave134(2/2) wave136(2/2) wave138(2/2) wave141(2/2)
  wave150(2/2) wave153(2/2) wave154(2/2) wave155(2/2) wave156(2/2)
  wave157(2/2) wave158(2/2) wave159(2/2) wave160(2/2) wave161(2/2)
  wave162(2/2) wave163(2/2) wave164(2/2) wave165(2/2) wave166(2/2)
  wave167(2/2)`
- **B9b** (24 grup, 28 case): `wave168(2/2) wave169(2/2) wave170(2/2)
  wave171(2/2) audiohw(1/2) hudui05(1/2) coremath10(1/1) wave110(1/1)
  wave113(1/1) wave116(1/1) wave117(1/1) wave118(1/1) wave120(1/1)
  wave121(1/1) wave132(1/1) wave135(1/1) wave142(1/1) wave143(1/1)
  wave144(1/1) wave145(1/1) wave146(1/1) wave147(1/1) wave148(1/1)
  wave149(1/1)`
- **B9c** (5 grup, 6 case): `batch3_small(1/1) wave172(1/1)
  batch8(2/2) batch9(1/1) batch23(1/1)` — `batch23/beach_toys`
  menilai `HandleBeachToysStuff`; `batch8` memuat
  `b_gdtor_pointers` klaim qualified (verifikasi propagasi §4).

```sh
# pola per batch, contoh B2 (ganti daftar per batch di atas):
for g in renderware wave24 wave28 batch2 world_postfx batch batch4_coremath \
  w22pipes wave29 batch3 w22rq batch2_gameplatform batch4world library1 \
  batch3_coremath wave34 w22pipe wave27 batch4 lib2os batch_small w22vis \
  gameother wave31; do run_group $g 900 || break; done
```

Risiko khas yang tetap berlaku (RUN-PLAN §6): `batch6`
all-or-nothing 1 case/5 klaim; `batch8`+`wave30` klaim qualified
`__cxx_global_array_dtor@0x…`; `batch8_gate` fail di
`b8_ae_play_track` = regresi fix PlayTrack; trap/fault oracle
batch5 (`brk #1`, SIGSEGV `si_addr=0x8`) bergantung handler —
crash case terisolasi fork-per-case, catat polanya.

## 4. Checkpoint apply (sesudah B9c; pola sama sesudah B14 + B20)

Satu invokasi **multi-file** untuk semua file tahap ini (veto
lintas-file batch25; loop per-file RUN-PLAN §8 lama sudah
digantikan header batch25). Hanya file terbaru per filter,
tanpa `.partial`, tanpa file dir `c3d931c` lama:

```sh
cd ~/workspace/gtasa-reversed-mobile
ls "$OUT"/*.jsonl | grep -v partial   # periksa daftar: rerun+B1+B2..B9c (+smoke)
FILES=$(ls "$OUT"/*.jsonl | grep -v partial)
python3 device-test/tools/apply_verified.py --dry-run --veto \
  --require-summary --date "$(date +%F)" $FILES; echo "exit=$?"
# Baca VETO-CANDIDATE / REFUSED / UNRESOLVED apa adanya.
# exit 0 bersih; 3 = ada yang butuh keputusan koordinator;
# 2 = input invalid, TIDAK ada yang tertulis (fail-closed).
python3 device-test/tools/apply_verified.py --veto --backup \
  --require-summary --date "$(date +%F)" $FILES; echo "exit=$?"
# Baris akhir: passing symbols=.. claims=.. raised=.. verified_total=.. files=N
```

- File parsial sah (run mati, tanpa summary) di-apply terpisah
  **tanpa** `--require-summary`, sesudah keputusan koordinator;
  jangan campur diam-diam ke agregat `--require-summary`.
- `--veto` wajib: pass-vs-fail/crash/timeout lintas file tidak
  naik. REFUSED (bare duplikat/qualified tak cocok) jangan paksa
  naik manual; antrean perbaikan klaim qualified wave berikut.
- Idempoten: baris verified tidak diubah/diturunkan; apply ulang
  aman, tetapi file lama grup yang sama tetap jangan dimasukkan
  (§1) karena veto-nya nyata.
- Klaim qualified (`globalctor`, `wave30`, `batch8`): sesudah
  regen verifikasi baris `mangled@0xADDR` benar naik di
  `ledger/functions-arm64.csv`; belum naik = laporkan belum
  terpropagasi, jangan edit CSV generator manual.
- `coverage.py` opsional triase: `python3 device-test/tools/
  coverage.py "$OUT/<grup>.jsonl"` (klaim qualified tampil
  unknown di sana — bukan bukti gagal).

```sh
python3 tools/generate_ledger.py \
  --lib ~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so \
  --samptest ~/workspace/samptest
python3 tools/generate_progress_svg.py
grep -E 'verified \|' docs/PROGRESS.md | head -3
# Perbarui manual angka nyata: device-test/RESULTS.md (per batch:
# case pass/fail/crash/timeout, detik run-log.tsv, verified
# sebelum->sesudah, structural failures vs 79, grup belum tuntas,
# hasil rerun §1) + README.md (badge + baris verified).
git add ledger/status-overrides.csv ledger/functions-arm64.csv \
        docs/PROGRESS.md docs/assets/progress.svg \
        device-test/RESULTS.md README.md
git status --short   # pastikan tidak ada .so/.apk/*.jsonl/proposals ikut
git -c user.name=EvilNathan -c user.email=egaaziaa@gmail.com \
  commit -m "Verified <tahap>: <N> verified on-device A/B"
gh auth switch --user EvilNathan && git push origin main
gh auth switch --user NathanKanaeru
git log --oneline -1; git status --short
```

Commit+push hanya koordinator tunggal; `<N>` =
`verified_total`/PROGRESS sesudah regen, bukan estimasi.
Hasil mentah tetap di `~/workspace/gtasa-results/`, tak di-commit.
Checkpoint berikutnya pola persis sama: sesudah **B14** (hasil
B21+B10–B14 digabung, atau apply sendiri sesudah B21 bila mau
angka cepat) dan sesudah **B20** final (B22 digabung/apply
sendiri, 0 kenaikan diharapkan). Di checkpoint lanjutan, `$FILES`
= file tahap itu saja (yang belum pernah di-apply), bukan semua
file `$OUT` lagi.

## 5. B21 luar-pending — 25 run, 188 case (sesudah checkpoint B9c, sebelum B10)

Case counts terkoreksi split wave18 (`rwstuff_vis` 44,
`rqtexdb` 34); klaim pra-kenaikan di komentar. TU-berubah dulu
(65 klaim berpeluang berbalik), sisanya 159 klaim
diekspektasikan deterministik gagal — tetap jalan, murah.
Run per-case wajib summary `cases=1`.

```sh
run_group pedvehicle_water_train 600  # 39 case, 35 klaim
run_group rqtexdb                600  # 34 case (split), 32 klaim
run_group ws01                   300  # 7 case, 19 klaim
run_group gameanim8              300  # 10 case, 9 klaim
run_group zlib_inflate_trees_internal 180  # case lib2, 3 klaim all-or-nothing
run_group corepipe_conv          180  # 1 case, 3 klaim
run_group streaming_statics_7_f  180  # case world2, CStreaming::Init
run_group rwstuff_vis            600  # 44 case (split), 40 klaim
run_group collision              300  # 21 case, 29 klaim
run_group entity_break_proc      300  # 9 case, 24 klaim
run_group collision_core         300  # 7 case, 15 klaim
run_group tasks_w8_create_0_1    180
run_group tasks_w8_create_0_2    180
run_group fx_w5_meth_4_5         180
for g in tasks_w10_e24 tasks_w10_e25 tasks_w10_e26 tasks_w10_e41 \
  tasks_w10_e67 tasks_w10_e194 tasks_w10_e234 tasks_w10_e237 \
  tasks_w10_e286 tasks_w10_e369 tasks_w10_e374; do
  run_group $g 180 || break   # 11 run/klaim tasks_wave10 varian-e; e374 TU berubah
done
```

Fail/crash di 159 klaim utuh = konfirmasi status lama, bukan
regresi; fail baru di grup dulu-sebagian-pass (mis. `collision`)
= regresi eksplisit. `streaming_statics_7_f` gagal tapi
penasaran: fallback `streaming_statics_7` satu run tambahan,
plafon tak berubah. B21b opsional sesudah B20:
`run_group tasks_wave10` (1.632 case) hanya bila ada varian-e
pass/near-miss atau waktu longgar — run yang sama dengan B22
raksasa, jangan jalan dua kali.

## 6. B10–B14 medium — 18 grup, 3.094 case

```sh
# B10 (637): wave15 globalctor   B11 (460): save_wave15
# B12 (647): platform15 platform coremath audio
# B13 (798): audio15 wave15png wave42 wave49 events entity wave15jpg
# B14 (552): wave15al vehicle2 core15 wave15mpg
for g in wave15 globalctor; do run_group $g 1800 || break; done          # B10
run_group save_wave15 1800                                               # B11
for g in platform15 platform coremath audio; do run_group $g 1800 || break; done  # B12
for g in audio15 wave15png wave42 wave49 events entity wave15jpg; do
  run_group $g 1800 || break; done                                       # B13
for g in wave15al vehicle2 core15 wave15mpg; do run_group $g 1800 || break; done  # B14
```

Case/klaim pra-kenaikan: `wave15(492/325) globalctor(145/145)`
(klaim qualified `mangled@0xADDR`, §4), `save_wave15(460/92)`,
`platform15(451/83) platform(153/41) coremath(22/41) audio(21/39)`,
`audio15(392/30) wave15png(216/29) wave42(24/24) wave49(24/24)
events(55/23) entity(31/20) wave15jpg(56/8)`,
`wave15al(89/5) vehicle2(52/4) core15(339/2) wave15mpg(72/0)`.
B14 nilai utamanya regresi/fix. Foreground check antar-batch.
**Checkpoint apply §4 sesudah B14** (file B21+B10–B14).

## 7. B15–B20 varian raksasa — 6 grup, 6.145 case, satu grup/batch

```sh
run_group animation_wave15 2400   # B15 636 case (fix-only)
run_group ped_wave12       2400   # B16 657 case (fix-only)
run_group ped_wave13       2400   # B17 674 case
run_group tasks_wave11     2400   # B18 766 case
run_group vehicle_wave14   2400   # B19 992 case
run_group hud_wave15       7200   # B20 2.420 case, historis crash-heavy
```

Foreground check sebelum tiap grup. `hud_wave15` hampir pasti
>15 menit: pantau laju 2 menit pertama, pull salinan parsial
tiap ±10 menit **tanpa** menghentikan run
(`adb -s $DEV pull /sdcard/Android/data/$PKG/files/results.jsonl "$OUT/hud_wave15.partial-$(date +%H%M).jsonl"`),
biarkan sampai DONE selama foreground aman. Jangan pecah per
nama case kecuali Farhan mengambil HP kembali — saat itu pull
parsial terakhir, catat `cases done`, grup belum tuntas.
**Checkpoint apply final §4 sesudah B20.**

## 8. B22 regresi fix-only batch11–19 — 23 grup, 4.896 case, OPSIONAL

Sesudah B20, 0 klaim baru, plafon tak berubah; boleh dilewati
bila waktu/tunnel terbatas (catat pilihan di `run-log.tsv`),
korbankan raksasa dulu, jangan korbankan §1–§7 demi B22.
Format `nama[case/verified-tersentuh]`.

Inti (18 grup, 775 case): `lib2[79/130] rw2[77/125] camera[9/91]
world2[131/50] core2[25/46] hud3[64/41] ped3[49/40] fx_wave5[156/38]
scripting[12/34] vehicle[4/31] hud2[9/28] audio2[50/27]
tasks_wave6[86/16] saveload[3/13] rwcore[5/10] lib[5/8] pipes[3/5]
world[8/5]`. Raksasa (5 grup, 4.121 case): `tasks_wave9[1821/18]
tasks[223/13] tasks_wave10[1632/11] tasks_wave8[276/5]
tasks_wave7[169/5]` (`tasks_wave10` = B21b, jangan dua kali).

```sh
for g in lib2 rw2 camera world2 core2 hud3 ped3 fx_wave5 scripting \
  vehicle hud2 audio2 tasks_wave6 saveload rwcore lib pipes world; do
  run_group $g 1800 || break; done
for g in tasks_wave9 tasks tasks_wave10 tasks_wave8 tasks_wave7; do
  run_group $g 3600 || break; done
```

Pass = tak ada regresi teramati; fail/crash baru = regresi
eksplisit (batch11–14 fix nyata, batch15–19 kosmetik/stub),
bukan kenaikan verified. Apply sesudahnya pola §4 (0 kenaikan
diharapkan) atau gabung checkpoint final bila urutan diubah
koordinator — catat.

## Triase + laporan akhir

Per grup dari summary + `run-log.tsv`: pass/fail/crash/timeout,
detik nyata, grup tak tuntas + alasan. Pass → verified via §4.
Fail → divergensi nyata/ekspektasi adapter salah, antrean host
(disasm dulu). Crash/timeout massal `checks=0` satu grup =
fixture rusak, bukan ratusan bug. Regresi (dulu pass kini
fail/crash; terutama rerun §1, B14, fix-only, oracle) dilaporkan
eksplisit. Structural failures vs baseline 79 dicatat selisihnya.
Laporan: verified 12.710 → sesudah (angka regen), VETO/REFUSED,
commit hash tiap checkpoint + push terverifikasi, atau status
parsial dengan daftar grup tersisa persis + kebutuhan
port/pairing Farhan bila tunnel tak pulih.

BELUM TERBUKTI sampai run jalan: fallback polos menyelesaikan
`timerand_diag_telemetry`, hasil rerun emuimm/gl2/w134, laju
detik-per-case batch besar, pass-rate B2–B22, dan apakah
tunnel/pairing pulih tanpa port baru dari Farhan. Host suite
hijau bukan verified.
