# RUN-PLAN-BATCH — eksekusi run perangkat wave20–sekarang, per grup terfilter

Pengganti `RUN-PLAN.md` (wave32, basi). Ditulis saat HEAD `19e95df`
(wave171), **diperbarui di HEAD `39a0939`** (batch10 host; inventaris
adapter sama persis dengan HEAD `7ede7ab` — batch10 hanya fix test
host + arsip proposals, tanpa case/klaim baru; batch1–9 =
**1.249 klaim**, 695 case), verified tetap
**12.636/18.265 (69,18%)**, ADB offline sejak wave19 (proxy closed
saat CONNECT ke cloud phone SM-A5560 `100.103.107.67:5555`, tunnel
lokal `15022`). Batch6–9 (`a34a7d9`/`54b569f`/`5fa58a9`/`a2fd7ef`)
sudah disisipkan ke B3/B7/B9c (§6); build fix `7ede7ab` menghasilkan
APK 60.384.240 byte. Host suite: **1.313/1.313 terbukti run penuh
2026-12-19** (sesudah fix 4 target merah batch10, `39a0939`; klaim
1.313/1.313 lama di `11f1e1d` adalah inferensi dan sempat tidak
ter-reproduksi, 1.309/1.313) — hijau host **bukan** verified;
verified tetap wajib bukti A/B perangkat. Rencana ini siap
dijalankan **seketika ADB pulih**, tanpa riset ulang. **B21
disisipkan batch17 host di HEAD `cf875b9`** (audit
`proposals/batch16/outside-pending224.md`): 25 run/90 case grup
non-pending, dieksekusi sesudah checkpoint B9c sebelum B10 (§6),
plafon rencana naik 18.004 → **18.228/18.265 (99,80%)**. Angka
`cases`/`symbols` disesuaikan sesudah batch16 menjadi **16.078
case/26.453 symbols** (ditandai di §1/§4); klaim unik/plafon tidak
diinventaris ulang pada sisipan ini. Semua angka
di bawah hasil inventaris `DT_TEST` di
`device-test/native/tests/*.cpp` + `ledger/functions-arm64.csv`
pada HEAD `39a0939` (TERAMATI dari grep/parse regex
`gen_includes.py`, bukan dari run perangkat). Riwayat pembaruan
batch6–9 yang dulu §11–§12 dokumen ini ada di git log
`5fa58a9`/`a2fd7ef` dan `proposals/batch10/runplan-update.md`.

## 1. Cakupan pending (cara hitung + angka)

Definisi pending = grup yang (a) memuat case baru sejak commit run
terakhir `c9a8b13` ("Wave 19 verified: 12,636"), atau (b) sisa wave19
yang belum jalan (RESULTS.md), atau (c) file adapter lama yang
berubah sesudah `c9a8b13` tanpa case baru (fix logika/varian —
grupnya wajib run ulang utuh).

- Inventaris total HEAD `39a0939`, **disesuaikan sesudah batch16
  (HEAD `cf875b9`) hanya pada `cases`/`symbols`**: **236 file test,
  295 grup filter** (angka `39a0939`, belum diinventaris ulang),
  **16.078 case** (16.077 + 1 batch16), **26.453 instans klaim**
  (26.446 + 7; `symbols=`; gen yang diharapkan
  `cases=16078 symbols=26453 ledger=18265`),
  **18.228 klaim unik** (semua ter-resolve tepat 1 baris ledger,
  0 tak ter-resolve, 0 bare duplikat; tidak diinventaris ulang
  sesudah batch16), 5.592 klaim unik belum
  verified (12.636 sudah verified, semuanya terklaim). Sisa
  benar-benar belum terklaim **37 baris/728 byte**: 27 fragmen
  `e843419@` (216 byte), 7 `__cxx_global_array_dtor` duplikat tanpa
  badan rev callable (152 byte: 128 + 6×4), `HandleBeachToysStuff`
  72 byte, `RenderFrontendSkinEdit` 284 byte, `IdleThread` 4 byte.
  Tidak ada adapter rutin jujur tersisa atas 37 ini
  (`proposals/batch10/unclaimed37.md`). APK terbangun:
  `device-test/build/gtarev-test.apk` 60.384.240 byte (build
  `7ede7ab`, cases 16.077, 0 error link) — APK lama, wajib rebuild
  untuk inventaris 16.078 case sesudah batch16 (§4).
- Sejak `c9a8b13` (snapshot `e5fcd87`): 1.785 case baru di 209
  grup; 152 file test baru; 12 file test lama berubah; 52 file
  `source/` berubah (fix). Batch5 menambah 45 case/5 file test
  baru/4 grup filter baru di atas snapshot itu; fix source batch5
  + host triage sesudahnya belum diinventaris ulang per grup
  fix-only (catatan pending di bawah).
- **Pending rencana ini: 250 grup, 11.038 case** yang akan jalan
  (grup lama jalan utuh, case lama ikut lagi — tidak berbahaya,
  `apply_verified.py` hanya menaikkan yang belum verified).
  Klaim belum verified unik di cakupan ini **5.368** (= 5.326
  rencana lama + 42 batch6–9) — plafon verified bila semua case
  pending lulus: **18.004/18.265 (98,57%)** (plafon, bukan janji;
  yang naik hanya `status=pass`). Plafon batch1–9 saja:
  12.636 + 1.249 = **13.885 (76,02%)**; batch6–9 saja +42 =
  12.678 (69,41%); plafon seluruh inventaris: **18.228 (99,80%)**,
  sisa 37 baris tidak terjangkau case mana pun saat ini. Di luar
  pending ada 224 klaim belum-verified unik yang hanya
  terjangkau grup non-pending (5.592 − 5.368) — kini di-cover
  **B21: 25 run/90 case** (§6, sesudah checkpoint B9c sebelum
  B10), sehingga cakupan rencana keseluruhan 5.368 + 224 =
  **5.592 klaim** dan **plafon rencana baru 18.228/18.265
  (99,80%)** = plafon inventaris. Ekspektasi jujur B21: hanya 65
  dari 224 klaim yang TU source-nya berubah sejak run terakhir
  (peluang berbalik); **159 klaim source + adapter utuh
  diekspektasikan deterministik gagal** (hasil sama seperti run
  wave ≤19) — plafon 18.228 bukan janji realisasi. Catatan: fix source
  batch5 + host triage sejak `e5fcd87` (27 file `source/`) belum
  diinventaris ulang sebagai grup fix-only baru; grup lama yang
  menyentuh TU ter-fix bisa saja layak run regresi di luar
  250 grup ini (cek §3.0 sebelum build). Fix source sejak
  `d9fc4e2` tidak menambah grup fix-only baru di luar pending:
  OpenAL L37/L38 (`a34a7d9`) ter-cover `batch6` + `libalc`/
  `library` B1, `L40AndMainService` (`54b569f`) ter-cover
  `batch7`, AND bool `CAEAudioHardware::PlayTrack` (`5fa58a9`)
  ter-cover `batch8_gate/b8_ae_play_track`, dan
  `library/openal_efx_livecontext` fail-closed (`a2fd7ef`) ada di
  grup `library` B1.
- Sisa wave19 (belum pernah jalan): `emuimm gl2 libalc library
  rwstuff worldaudio` — 83 case.
- Fix-only (tanpa case baru): `animation_wave15 audio15 ped_wave12
  wave15png wave15jpg wave15mpg` — 2.029 case.
- `test_batch*.cpp` batch1–9: **40 file, 695 case, 1.249 klaim**,
  sudah disisipkan ke B2–B9c (§6, urut klaim belum-verified
  menurun, 24 grup/batch; rincian AUDIT-BATCH §2/§6/§11/§12).
  Grup batch baru: `renderware batch batch2 batch2_coremath
  batch2_gameplatform batch2_small batch2world batch_audio
  batch_coremath batch_platform batch_small batchworld` (batch1/2)
  + `batch3 batch3_coremath batch3_gameplatform batch3_small
  batch3world` (batch3) + `batch4 batch4_coremath
  batch4_gameplatform batch4_small batch4world` (batch4) +
  `batch5 batch5_coremath batch5_small batch5world` (batch5) +
  `batch6 batch7 batch8_gate batch8 batch9` (batch6–9) +
  `wave172(1/1)`; `renderware` membengkak 31/114 → **51/195**
  (batch3 9 case/53 klaim + batch4 7/24 + batch5 4/4 ikut grup
  yang sama), `gameother` 5/8 → 15/43. Posisi sisip batch6–9:
  `batch8_gate(29/29)` di B3, `batch7(5/6)` + `batch6(1/5)` di B7,
  `batch8(1/1)` + `batch9(1/1)` di B9c baru (§6). Empat case yatim
  kini masuk `kCases` sesudah fix `gen_includes.py` (`a2fd7ef`;
  klaimnya semua sudah terklaim case lain, klaim unik tak
  bertambah): `lib/jpeg_huffman_dct_helpers` (grup `lib` di luar
  pending), `coremath8/wanted_crimes` (`coremath8` kini 3/5),
  `skin_hanim/generic_matrix_blend` (`skin_hanim` kini 3/3),
  `wave77/w77_nv_texture` (`wave77` kini 8/8). Karena itu pending
  +40 case = 37 batch6–9 + 3 yatim grup pending, dan klaim unik
  pending +42 persis klaim batch6–9.
- Di luar cakupan pending: 45 grup/5.039 case tanpa case baru/fix
  sejak `c9a8b13` (angka inventaris `39a0939`). Dari 45 itu, 14
  grup masuk B21 (90 case jalan; grup raksasa per nama case, §6);
  31 grup sisanya memuat 0 klaim belum-verified di luar pending
  (termasuk raksasa `tasks_wave9` 1.821 case, `tasks`, `rw2`) —
  tidak di-run, regresi murni; verified mereka sudah tercatat.
  `structural` tetap di-run sebagai smoke (§5).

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
ls device-test/native/tests/test_batch*.cpp 2>/dev/null    # batch1-9: 40 file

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
  `cases=... symbols=... ledger=18265`. Sesudah batch16 (HEAD
  `cf875b9`) yang diharapkan `cases=16078 symbols=26453
  ledger=18265` (di `39a0939`: 16077/26446, APK 60.384.240 byte;
  ukuran APK rebuild belum diketahui). Cocokkan `cases=` dengan inventaris ulang
  §3.0; beda = ada file test yang tidak ter-parse, berhenti dan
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

## 6. Batch (urutan eksekusi B0 → B9c → B21 → B10 → B20)

Label B21 dipertahankan agar penomoran B10–B20 tidak bergeser,
tetapi eksekusinya sesudah checkpoint apply B9c (§8) dan sebelum
B10: densitas 224 klaim/90 case jauh di atas medium B10–B14, dan
hasilnya ter-pull sebelum grup raksasa B15–B20 yang paling
berisiko tunnel mati.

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

### B2–B9c grup kecil — 220 grup, 1.716 case, 3.406 klaim belum-verified
Diurut klaim belum-verified menurun (grup batch1–9 + `wave172`
disisipkan; urutan relatif grup lama dipertahankan, grup baru
ditaruh sesudah grup lama berklaim sama, `renderware` tetap
di depan sesudah membengkak jadi 51/195). Posisi sisip batch5:
`batch5(10/40)` di B3 sesudah `wave32(7/40)`,
`batch5_coremath(6/17)` di B4 (tergeser dari akhir B3 oleh
batch8_gate), `batch5_small(16/16)` di B4 sesudah
`hudui(4/16)`, `batch5world(9/9)` di B5 sesudah `pedvehicle(2/9)`,
dan 4 case renderware batch5 ikut `renderware` di B2. Posisi sisip
batch6–9: `batch8_gate(29/29)` di B3 posisi 13/24 sesudah
`batch_platform(31/31)`, sebelum `libjpegd(5/23)`;
`batch7(5/6)` di B7 posisi 10/24 sesudah `w22skin(2/6)`, sebelum
`wave91(5/5)`; `batch6(1/5)` di B7 posisi 20/24 sesudah
`ai_small(1/5)`, sebelum `wave108(4/4)`; `batch8(1/1)` +
`batch9(1/1)` di B9c baru posisi 3–4/4 sesudah
`batch3_small(1/1)` + `wave172(1/1)` yang tergeser dari B9b.
Grup sesudah titik sisip bergeser antar-batch mengikuti batas
24 grup (daftar kecil 220 grup = 9×24 + 4; B9b kini 24 grup,
B9c 4 grup/4 case/4 klaim). Lima belas grup lama bergeser batch:
`batch5_coremath` B3→B4, `wave100` B4→B5, `wave72` B5→B6,
`wave93` B6→B7, `wave111`+`batch4_small`+`wave105` B7→B8,
`wave129`+`wave130`+`wave131` B8→B9,
`wave168`+`wave169`+`wave170` B9→B9b,
`batch3_small`+`wave172` B9b→B9c. B0, B1, B2, B10–B20 tak
berubah isinya; `ai_small` tetap di B7 (catatan smoke §5 tetap
sah). Angka grup lama di daftar bawah sudah termasuk 3 case
yatim grup pending (`wave77` 8/8, `coremath8` 3/5, `skin_hanim`
3/3). Klaim per-grup B2–B9c 3.406 adalah jumlah per grup, bukan
unik (unik pending keseluruhan tetap 5.368; selisihnya
tumpang-tindih antar-grup, mis. klaim `skin_hanim` juga di
`wave15`). Banyak grup batch ber-case >20 (`batch2_gameplatform`
68, `batch4world` 66, `batch3` 53, `renderware` 51, `batch_small`
44, `batch2world` 40, `batch3world` 39, `batch_audio` 37,
`batch4` 34, `batch_platform` 31, `batch2` 29, `batch` 23,
`batch2_small` 22) sehingga B2/B3 jauh di atas definisi "kecil
≤20 case" semula — aturan sisip §1 memang mengarahkan grup baru
ke sini demi klaim terbanyak ter-pull paling awal. Bila kalibrasi
B1 menunjukkan B2 >±15 menit, pecah B2 di batas grup: titik
seimbang sesudah 12 grup pertama (`batch2_gameplatform`) = B2a
306 case/1.157 klaim, B2b 231 case/612 klaim.

- **B2** (24 grup, 537 case, 1.769 klaim): `renderware(51/195)
  wave24(17/186) wave28(12/94) batch2(29/90) world_postfx(19/80)
  batch(23/79) batch4_coremath(8/77) w22pipes(5/75) wave29(11/73)
  batch3(53/71) w22rq(10/69) batch2_gameplatform(68/68)
  batch4world(66/66) library1(13/64) batch3_coremath(7/60)
  wave34(11/53) w22pipe(8/53) wave27(12/51) batch4(34/48)
  lib2os(6/45) batch_small(44/44) w22vis(6/43) gameother(15/43)
  wave31(9/42)`
- **B3** (24 grup, 346 case, 693 klaim): `batch2world(40/41)
  wave32(7/40) batch5(10/40) wave35(9/39) batch_coremath(6/39)
  batch3world(39/39) w22core(11/37) wave23(10/37)
  batch_audio(37/37) batch2_coremath(8/36) wave36(7/32)
  batch_platform(31/31) batch8_gate(29/29) libjpegd(5/23)
  batch2_small(22/22) libnv(8/21) worldaudio06(5/21) fclass(10/20)
  wave30(7/19) libsrcbuf(4/19) weapon_ai(3/19) w22texdb(4/18)
  batchworld(17/17) batch3_gameplatform(17/17)`
- **B4** (24 grup, 238 case, 286 klaim): `batch5_coremath(6/17)
  wave33(14/16) hudui(4/16) batch5_small(16/16) wave41(15/15)
  wave51(15/15) wave99(8/15) models(19/13) wave44(12/12)
  wave52(12/12) wave40(11/11) wave47(11/11) pedvehicle06(7/11)
  pedvehicle08(4/11) wave38(11/10) wave46(10/10) wave53(10/10)
  wave98(6/10) pedvehicle07(2/10) wave106(9/9) wave39(9/9)
  wave43(9/9) wave50(9/9) wave60(9/9)`
- **B5** (24 grup, 175 case, 197 klaim): `wave100(5/9)
  wave37(4/9) collision_misc(3/9) pedvehicle(2/9)
  batch5world(9/9) wave45(8/8) wave48(8/8) wave54(8/8)
  wave55(8/8) wave56(8/8) wave57(8/8) wave58(8/8) wave59(8/8)
  wave61(8/8) wave62(8/8) wave63(8/8) wave64(8/8) wave65(8/8)
  wave66(8/8) wave67(8/8) wave68(8/8) wave69(8/8) wave70(8/8)
  wave71(8/8)`
- **B6** (24 grup, 194 case, 189 klaim): `wave72(8/8) wave73(8/8)
  wave74(8/8) wave75(8/8) wave76(8/8) wave78(8/8) wave79(8/8)
  wave80(8/8) wave81(8/8) wave82(8/8) wave83(8/8) wave84(8/8)
  wave85(8/8) wave86(8/8) wave87(8/8) wave88(8/8) wave89(8/8)
  wave90(8/8) wave92(8/8) batch4_gameplatform(2/8) gameanim(18/7)
  wave102(7/7) wave104(7/7) wave77(8/8)`
- **B7** (24 grup, 90 case, 128 klaim): `wave93(7/7)
  audio_w08(4/7) wave97(6/6) coremath_g06(4/6) coremath_g09(4/6)
  pedvehicle10(3/6) entity_misc(2/6) lib2war(2/6) w22skin(2/6)
  batch7(5/6) wave91(5/5) wave94(5/5) wave95(5/5) wave96(5/5)
  coremath_g03(4/5) wave101(4/5) libpngread(3/5) coremath8(3/5)
  ai_small(1/5) batch6(1/5) wave108(4/4) wave139(4/4)
  wave140(4/4) coremath_g02(3/4)`
- **B8** (24 grup, 56 case, 62 klaim): `wave111(2/4)
  batch4_small(4/4) wave105(3/3) wave107(3/3) wave109(3/3)
  wave112(3/3) wave137(3/3) wave151(3/3) wave152(3/3)
  hudui06(1/3) platform9(1/3) fx10(2/2) skin_hanim(3/3)
  wave103(2/2) wave114(2/2) wave115(2/2) wave119(2/2)
  wave122(2/2) wave123(2/2) wave124(2/2) wave125(2/2)
  wave126(2/2) wave127(2/2) wave128(2/2)`
- **B9** (24 grup, 48 case, 48 klaim): `wave129(2/2) wave130(2/2)
  wave131(2/2) wave133(2/2) wave134(2/2) wave136(2/2)
  wave138(2/2) wave141(2/2) wave150(2/2) wave153(2/2)
  wave154(2/2) wave155(2/2) wave156(2/2) wave157(2/2)
  wave158(2/2) wave159(2/2) wave160(2/2) wave161(2/2)
  wave162(2/2) wave163(2/2) wave164(2/2) wave165(2/2)
  wave166(2/2) wave167(2/2)`
- **B9b** (24 grup, 28 case, 30 klaim): `wave168(2/2) wave169(2/2)
  wave170(2/2) wave171(2/2) audiohw(1/2) hudui05(1/2)
  coremath10(1/1) wave110(1/1) wave113(1/1) wave116(1/1)
  wave117(1/1) wave118(1/1) wave120(1/1) wave121(1/1)
  wave132(1/1) wave135(1/1) wave142(1/1) wave143(1/1)
  wave144(1/1) wave145(1/1) wave146(1/1) wave147(1/1)
  wave148(1/1) wave149(1/1)`
- **B9c** (4 grup, 4 case, 4 klaim): `batch3_small(1/1)
  wave172(1/1) batch8(1/1) batch9(1/1)`

Catatan filter grup batch gabungan: `renderware` (batch1+2+3+4+5),
`batch`/`batch2`/`batch3`/`batch4` (audioweap+library seangkatan)
masing-masing satu grup — bagian per angkatan tidak bisa di-run
terpisah kecuali per nama case. Batch5 library berdiri sendiri
sebagai grup `batch5` (10 case/40 klaim, tanpa audioweap), dan
`batch5_coremath`/`batch5_small`/`batch5world` grup terpisah.
Kegagalan setup khas satu angkatan akan muncul di run yang sama
dengan case angkatan lain grup itu; hasil per case tetap terpisah
di `results.jsonl`.

Risiko khas batch6–9: `batch6` all-or-nothing — satu case
`case_batch6_mixer` memegang 5 klaim sekaligus
(`aluMixData`/`CalcSourceParams`/`CalcNonAttnSourceParams`/
`MixSource`/`opensl_callback`), 1 case gagal = 0/5 naik;
`batch8` klaim qualified — apply hanya menaikkan baris
`__cxx_global_array_dtor.42@0x2324E4`, verifikasi propagasi di
ledger sesudah regen (§8); `batch8_gate` menilai fix PlayTrack
di source, fail di `b8_ae_play_track` = regresi fix itu, bukan
adapter saja. `batch7(5/6)`: ClumpCollisionStreamRead/
CTempColModels::Shutdown/RxRenderStateVector/load_file/
NVEventAppMain/MainLoopThreadFunc; `batch9(1/1)`:
`b9_rasterfast`, `_rwOpenGLRasterRenderFast`.

Risiko setup batch5 yang khas (rincian AUDIT-BATCH §9): oracle
trap/fault — 7 D0 `brk #1` di `batch5_small` + D0 RQTexture dan
jalur `brk` RQ_CheckError/rqBuildShader di `renderware` +
OS_DebugBreak di `batch5` semuanya bergantung handler SIGTRAP
dengan `si_addr` persis, dan `textureCompare` bergantung oracle
SIGSEGV `si_addr=0x8`; handler yang tertelan runtime mengubahnya
jadi crash case (fork-per-case menahan ke case itu). Di `batch5`
(library): model BackendFuncs rev (pointer `0x20` vs inline orig
`0x90`, ukuran memset backend dinormalisasi oracle) dan layout
GzStream DWARF `0xb8` hasil fix source — bila layout/slot di
perangkat beda dari model DWARF `ab39a4ce`, case gz/alc gagal
setup eksplisit atau fail, dan 8 case multi-klaim library
memegang 38/40 klaim grup itu.

### B21 luar-pending224 — 25 run, 90 case, +224 klaim (sesudah checkpoint B9c, sebelum B10)

Satu-satunya rute dari plafon pending 18.004 ke plafon inventaris
**18.228/18.265 (99,80%)**; sisa sesudahnya hanya 37 baris tak
terklaim. Audit: `proposals/batch16/outside-pending224.md`
(14 grup asal, tanpa tumpang-tindih klaim antar-grup; grup raksasa
di-run per nama case). Urutan TU-berubah dulu: 7 run pertama +
`tasks_w10_e374` memuat 65 klaim yang TU source-nya berubah sejak
run terakhir `c9a8b13` (satu-satunya subset dengan alasan mekanis
hasil bisa berbalik); sisanya **159 klaim source + adapter utuh
diekspektasikan deterministik gagal** (hasil sama; tetap di-run
karena murah dan membuktikan statusnya di APK yang sama, bukan
asumsi). Aturan main §2/§5 berlaku utuh (force-stop + poll DONE +
pull + rename per run; hasil per-case di-apply sama seperti
per-grup). Cocokkan `cases=` summary: grup utuh sesuai komentar,
run per-case `cases=1`.

```sh
# B21 — 25 run, 90 case, plafon +224 klaim (TU-berubah dulu)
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

Catatan apply/triase B21: file hasil `<nama>.jsonl` per run;
apply §8 idempoten — gabungkan ke checkpoint B14, atau apply
sendiri sesudah B21 bila mau angka cepat. `zlib_inflate_trees_internal`
all-or-nothing 3 klaim; `streaming_statics_7_f` gagal tapi
penasaran: fallback `streaming_statics_7` (6 klaim, 5 sudah
verified) satu run tambahan, plafon tak berubah. Fail/crash di
159 klaim utuh = konfirmasi status lama, antrean triase
adapter/source wave berikut, bukan regresi B21; fail baru di grup
yang dulu sebagian pass (mis. `collision` 63/92 klaim sudah
verified) dilaporkan sebagai regresi eksplisit per §9. B21b
opsional sesudah B20: `run_group tasks_wave10` (1.632 case,
8 varian sisa × 11 klaim) hanya bila ada varian-e B21 yang
pass/near-miss atau waktu longgar; plafon tetap 18.228.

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

Total: B0 smoke/oracle + B1–B20 = **250 grup, 11.038 case**
(+4 run B0), plafon kenaikan 5.368 klaim → 18.004; **dengan B21
(25 run/90 case, dieksekusi sesudah B9c sebelum B10) total jalan
11.128 case, plafon kenaikan 5.592 klaim → 18.228/18.265
(99,80%)**. Risiko run
penuh tanpa filter (jangan lakukan): satu file hasil untuk 16.078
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
tunnel mati lagi: sesudah **B9c** (kecil; checkpoint ini yang
mendahului B21), sesudah **B14** (medium; hasil B21 digabung di
sini, atau apply sendiri sesudah B21 bila mau angka cepat),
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
  commit -m "Verified wave20-172 batch1-9 <tahap>: <N> verified on-device A/B"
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
  ≤15 menit/batch, laju detik-per-case, pass-rate klaim wave20–172 + batch1–9 (695 case/1.249 klaim),
  dan apakah tunnel/pairing pulih tanpa port baru dari Farhan.
  Host suite 1.313/1.313 terbukti run penuh 2026-12-19 tidak
  mengubah verified dan tidak membuktikan pass-rate perangkat.
