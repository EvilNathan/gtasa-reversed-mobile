# RUN-PLAN-BATCH — eksekusi run perangkat wave20–sekarang, per grup terfilter

Pengganti `RUN-PLAN.md` (wave32, basi). Ditulis saat HEAD `19e95df`
(wave171), **diperbarui di HEAD `e5fcd87`** (batch4 library; batch1
347 + batch2 306 + batch3 241 + batch4 227 = **1.121 klaim baru**
sejak wave172, 613 case), verified tetap **12.636/18.265 (69,18%)**,
ADB offline sejak wave19 (proxy closed saat CONNECT ke cloud phone
SM-A5560 `100.103.107.67:5555`, tunnel lokal `15022`). Batch5 sedang
dikerjakan worker paralel atas sisa belum terklaim (§1) — grupnya
belum masuk rencana ini; sisipkan lewat inventaris ulang §3.0 bila
sudah ter-commit sebelum run. Rencana ini siap dijalankan **seketika
ADB pulih**, tanpa riset ulang. Semua angka di bawah hasil
inventaris `DT_TEST` di `device-test/native/tests/*.cpp` +
`ledger/functions-arm64.csv` pada HEAD `e5fcd87` (TERAMATI dari
grep/parse regex `gen_includes.py`, bukan dari run perangkat).

## 1. Cakupan pending (cara hitung + angka)

Definisi pending = grup yang (a) memuat case baru sejak commit run
terakhir `c9a8b13` ("Wave 19 verified: 12,636"), atau (b) sisa wave19
yang belum jalan (RESULTS.md), atau (c) file adapter lama yang
berubah sesudah `c9a8b13` tanpa case baru (fix logika/varian —
grupnya wajib run ulang utuh).

- Inventaris total HEAD `e5fcd87`: **226 file test, 286 grup filter,
  15.991 case**, 18.100 klaim unik (semua ter-resolve tepat 1 baris
  ledger), 5.464 klaim unik belum verified. Sisa benar-benar belum
  terklaim **165 baris/43.176 byte** (hitung ulang worker BATCH5;
  angka koordinator 204 baris/49.612 byte tidak cocok — selisih 39
  baris, lihat AUDIT-BATCH §7). Di dalam 165 itu: 27 fragmen
  `e843419@`, 8 baris `__cxx_global_array_dtor` duplikat (dari 46
  total; 38 sudah terklaim qualified), 31 baris 4 byte (gate/trap).
- Sejak `c9a8b13`: 1.785 case baru di 209 grup; 152 file test baru;
  12 file test lama berubah; 52 file `source/` berubah (fix).
- **Pending rencana ini: 241 grup, 10.953 case** yang akan jalan
  (grup lama jalan utuh, case lama ikut lagi — tidak berbahaya,
  `apply_verified.py` hanya menaikkan yang belum verified).
  Klaim belum verified unik di cakupan ini **5.240** — plafon
  verified bila semua case pending lulus: **17.876/18.265
  (97,87%)** (plafon, bukan janji; yang naik hanya `status=pass`).
  Plafon batch1–4 saja: 12.636 + 1.121 = **13.757 (75,32%)**;
  plafon seluruh inventaris: **18.100 (99,10%)**, sisa 165 baris
  tidak terjangkau case mana pun saat ini.
- Sisa wave19 (belum pernah jalan): `emuimm gl2 libalc library
  rwstuff worldaudio` — 83 case.
- Fix-only (tanpa case baru): `animation_wave15 audio15 ped_wave12
  wave15png wave15jpg wave15mpg` — 2.029 case.
- `test_batch*.cpp` batch1–4: **30 file, 613 case, 1.121 klaim**,
  sudah disisipkan ke B2–B9b (§6, urut klaim belum-verified
  menurun, 24 grup/batch; rincian AUDIT-BATCH §2/§6). Grup batch
  baru: `renderware batch batch2 batch2_coremath
  batch2_gameplatform batch2_small batch2world batch_audio
  batch_coremath batch_platform batch_small batchworld` (batch1/2)
  + `batch3 batch3_coremath batch3_gameplatform batch3_small
  batch3world` (batch3) + `batch4 batch4_coremath
  batch4_gameplatform batch4_small batch4world` (batch4) +
  `wave172(1/1)`; `renderware` membengkak 31/114 → **47/191**
  (batch3 9 case/53 klaim + batch4 7/24 ikut grup yang sama),
  `gameother` 5/8 → 15/43. Batch5 yang sedang jalan belum masuk:
  sebelum build inventaris ulang (§3 langkah 0); grup baru yang
  muncul disisipkan ke batch kecil (B2–B9b) urut klaim
  belum-verified terbanyak, jangan mengubah urutan batch lain.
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
ls device-test/native/tests/test_batch*.cpp 2>/dev/null    # batch1-4: 30 file; batch5 tentatif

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
  `cases=... symbols=... ledger=18265`. Di HEAD `e5fcd87` yang
  diharapkan `cases=15991`. Cocokkan `cases=` dengan inventaris
  ulang §3.0; beda = ada file test yang tidak ter-parse (atau
  batch5 sudah masuk — sisipkan grupnya dulu, §1), berhenti dan
  periksa.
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
lagi di batch kecilnya (B5/B8) — duplikasi tidak berbahaya.
`ai_small` juga muncul di B7; boleh dilewati di sana bila smoke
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

### B2–B9b grup kecil — 211 grup, 1.631 case, 3.276 klaim belum-verified
Diurut klaim belum-verified menurun (grup batch1–4 + `wave172`
disisipkan; urutan relatif grup lama dipertahankan, `renderware`
naik ke depan sesudah membengkak jadi 47/191). Banyak grup batch
ber-case >20 (`batch2_gameplatform` 68, `batch4world` 66, `batch3`
53, `renderware` 47, `batch_small` 44, `batch2world` 40,
`batch3world` 39, `batch_audio` 37, `batch4` 34,
`batch_platform` 31, `batch2` 29, `batch` 23, `batch2_small` 22)
sehingga B2/B3 jauh di atas definisi "kecil ≤20 case" semula —
aturan sisip §1 memang mengarahkan grup baru ke sini demi klaim
terbanyak ter-pull paling awal. Bila kalibrasi B1 menunjukkan B2
>±15 menit, pecah B2 di batas grup: titik seimbang sesudah 12 grup
pertama (`batch2_gameplatform`) = B2a 302 case/1.153 klaim, B2b
231 case/612 klaim.

- **B2** (24 grup, 533 case, 1.765 klaim): `renderware(47/191)
  wave24(17/186) wave28(12/94) batch2(29/90) world_postfx(19/80)
  batch(23/79) batch4_coremath(8/77) w22pipes(5/75) wave29(11/73)
  batch3(53/71) w22rq(10/69) batch2_gameplatform(68/68)
  batch4world(66/66) library1(13/64) batch3_coremath(7/60)
  wave34(11/53) w22pipe(8/53) wave27(12/51) batch4(34/48)
  lib2os(6/45) batch_small(44/44) w22vis(6/43) gameother(15/43)
  wave31(9/42)`
- **B3** (24 grup, 325 case, 656 klaim): `batch2world(40/41)
  wave32(7/40) wave35(9/39) batch_coremath(6/39) batch3world(39/39)
  w22core(11/37) wave23(10/37) batch_audio(37/37)
  batch2_coremath(8/36) wave36(7/32) batch_platform(31/31)
  libjpegd(5/23) batch2_small(22/22) libnv(8/21) worldaudio06(5/21)
  fclass(10/20) wave30(7/19) libsrcbuf(4/19) weapon_ai(3/19)
  w22texdb(4/18) batchworld(17/17) batch3_gameplatform(17/17)
  wave33(14/16) hudui(4/16)`
- **B4** (24 grup, 212 case, 257 klaim): `wave41(15/15)
  wave51(15/15) wave99(8/15) models(19/13) wave44(12/12)
  wave52(12/12) wave40(11/11) wave47(11/11) pedvehicle06(7/11)
  pedvehicle08(4/11) wave38(11/10) wave46(10/10) wave53(10/10)
  wave98(6/10) pedvehicle07(2/10) wave106(9/9) wave39(9/9)
  wave43(9/9) wave50(9/9) wave60(9/9) wave100(5/9) wave37(4/9)
  collision_misc(3/9) pedvehicle(2/9)`
- **B5** (24 grup, 192 case): `wave45 wave48 wave54 wave55 wave56
  wave57 wave58 wave59 wave61 wave62 wave63 wave64 wave65 wave66
  wave67 wave68 wave69 wave70 wave71 wave72 wave73 wave74 wave75
  wave76` (masing-masing 8/8)
- **B6** (24 grup, 178 case): `wave78 wave79 wave80 wave81 wave82
  wave83 wave84 wave85 wave86 wave87 wave88 wave89 wave90 wave92`
  (8/8), `batch4_gameplatform(2/8) gameanim(18/7) wave102(7/7)
  wave104(7/7) wave77(7/7) wave93(7/7) audio_w08(4/7) wave97(6/6)
  coremath_g06(4/6) coremath_g09(4/6)`
- **B7** (24 grup, 79 case): `pedvehicle10(3/6) entity_misc(2/6)
  lib2war(2/6) w22skin(2/6) wave91 wave94 wave95 wave96` (5/5),
  `coremath_g03(4/5) wave101(4/5) libpngread(3/5) coremath8(2/5)
  ai_small(1/5) wave108 wave139 wave140` (4/4), `coremath_g02(3/4)
  wave111(2/4) batch4_small(4/4) wave105 wave107 wave109 wave112
  wave137` (3/3)
- **B8** (24 grup, 48 case): `wave151 wave152` (3/3), `hudui06(1/3)
  platform9(1/3) fx10(2/2) skin_hanim(2/2) wave103 wave114 wave115
  wave119 wave122 wave123 wave124 wave125 wave126 wave127 wave128
  wave129 wave130 wave131 wave133 wave134 wave136 wave138` (2/2)
- **B9** (24 grup, 45 case): `wave141 wave150 wave153 wave154
  wave155 wave156 wave157 wave158 wave159 wave160 wave161 wave162
  wave163 wave164 wave165 wave166 wave167 wave168 wave169 wave170
  wave171` (2/2), `audiohw(1/2) hudui05(1/2) coremath10(1/1)`
- **B9b** (19 grup, 19 case): `wave110 wave113 wave116 wave117
  wave118 wave120 wave121 wave132 wave135 wave142 wave143 wave144
  wave145 wave146 wave147 wave148 wave149 batch3_small wave172`
  (masing-masing 1/1)

Catatan filter grup batch gabungan: `renderware` (batch1+2+3+4),
`batch`/`batch2`/`batch3`/`batch4` (audioweap+library seangkatan)
masing-masing satu grup — bagian per angkatan tidak bisa di-run
terpisah kecuali per nama case. Kegagalan setup khas satu angkatan
akan muncul di run yang sama dengan case angkatan lain grup itu;
hasil per case tetap terpisah di `results.jsonl`.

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

Total: B0 smoke/oracle + B1–B20 = **241 grup, 10.953 case**
(+4 run B0), plafon kenaikan 5.240 klaim → 17.876. Risiko run
penuh tanpa filter (jangan lakukan): satu file hasil untuk 15.991
case, mati di tengah = semua hasil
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
tunnel mati lagi: sesudah **B9b** (kecil), sesudah **B14** (medium),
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
  commit -m "Verified wave20-172 batch1-4 <tahap>: <N> verified on-device A/B"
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
  ≤15 menit/batch, laju detik-per-case, pass-rate klaim wave20–172 + batch1–4 (613 case/1.121 klaim),
  dan apakah tunnel/pairing pulih tanpa port baru dari Farhan.
