# RUN-PLAN-BATCH — eksekusi run perangkat wave20–sekarang, per grup terfilter

> **Update batch25 (HEAD sesudah 828ef6c):** inventaris kini
> `cases=16181 symbols=26454 ledger=18265` (TERAMATI gen_includes):
> +69 case/0 klaim dari 16.112 = split wave18 +66 (rwstuff_vis/
> rqtexdb per-simbol), 3 case diagnostik grup `batch25` tanpa klaim
> (timerand_diag_slots, timerand_diag_telemetry, gl_installer_diag —
> jalankan grup batch25 SEBELUM case berklaim bergantung GOT),
> nodename pindah wave19->wave24 net 0. Grup filter 297. Angka
> 16.112 di bawah = inventaris batch24. Checkpoint apply: pakai
> SATU invokasi multi-file apply_verified per grup (veto lintas
> file batch25), --dry-run dulu, baca VETO-CANDIDATE/exit 3.

Pengganti `RUN-PLAN.md` (wave32, basi). Ditulis saat HEAD `19e95df`
(wave171), **diinventaris ulang penuh di HEAD `0fb8b60`** (batch24
host, `proposals/batch24/inventory-refresh.md`; inventaris
sebelumnya HEAD `06d105c` batch19/20): parse `DT_TEST`
di `device-test/native/tests/*.cpp` (regex persis
`gen_includes.py`) × `ledger/functions-arm64.csv` = **237 file
test, 296 grup, 16.112 case, 26.454 instans klaim (`symbols=`),
18.236 klaim unik** (0 tak ter-resolve, 0 bare ambigu), **29 baris
belum terklaim/504 byte**, verified tetap **12.636/18.265
(69,18%)**, klaim belum-verified terklaim **5.600**, plafon
inventaris **18.236/18.265 (99,84%)**. Drift dari `06d105c`
(16.078/26.453, 30 tak terklaim): +34 case/+1 instans klaim =
split `pedvehicle_water_train` 7→39 case batch20 (klaim sama
39, di B21), +1 case `libalc/alc1_opensl_close` batch20 (klaim
`opensl_close_playback` pindah case, grup tetap 68 klaim), dan
grup baru **`batch23(1/1)`** `beach_toys` batch23 (klaim baru
`HandleBeachToysStuff`, tak terklaim 30→29; posisi run B9c, §6).
Batch1–9 tetap **696 case/1.250 klaim** (batch16 menambah 1 case/1 klaim
`batch8/b_gdtor_pointers` + 6 klaim di case lama `wave30`, total
+7 klaim menutup 7 `__cxx_global_array_dtor` terakhir: 37 → 30
tak terklaim). ADB offline sejak wave19 (proxy closed saat CONNECT
ke cloud phone SM-A5560 `100.103.107.67:5555`, tunnel lokal
`15022`). Host suite **1.313/1.313** (batch10–19, ctest; hijau host
**bukan** verified — verified tetap wajib bukti A/B perangkat).
Rencana ini siap dijalankan **seketika ADB pulih**, tanpa riset
ulang; APK di disk build lama (`7ede7ab`, 60.384.240 byte, 16.077
case) **wajib rebuild** (§4). **B21** (batch17, audit
`proposals/batch16/outside-pending224.md`): 25 run/122 case grup
non-pending sesudah checkpoint B9c sebelum B10 (§6). **B22**:
regresi opsional grup fix-only batch11–19 di luar pending/B21
(§6, sesudah B20, plafon tak berubah; batch11–14 dipetakan
batch23, `proposals/batch23/b22-mapping.md`). Semua angka di bawah
TERAMATI dari inventaris HEAD `0fb8b60`, bukan dari run perangkat.
Riwayat pembaruan batch6–9 ada di git log `5fa58a9`/`a2fd7ef` dan
`proposals/batch10/runplan-update.md`.

## 1. Cakupan pending (cara hitung + angka)

Definisi pending = grup yang (a) memuat case baru sejak commit run
terakhir `c9a8b13` ("Wave 19 verified: 12,636"), atau (b) sisa wave19
yang belum jalan (RESULTS.md), atau (c) file adapter lama yang
berubah sesudah `c9a8b13` tanpa case baru (fix logika/varian —
grupnya wajib run ulang utuh).

- Inventaris total HEAD `0fb8b60` (inventaris ulang batch24,
  `proposals/batch24/inventory-refresh.md`):
  **237 file test, 296 grup filter, 16.112 case, 26.454 instans
  klaim** (`symbols=`; gen yang diharapkan
  `cases=16112 symbols=26454 ledger=18265`, terverifikasi jalan),
  **18.236 klaim unik**
  (semua ter-resolve tepat 1 baris ledger, 0 tak ter-resolve, 0
  bare ambigu), **5.600 klaim unik belum verified** (12.636 sudah
  verified, semuanya terklaim). Sisa benar-benar belum terklaim
  **29 baris/504 byte**: 27 fragmen `e843419@` (216 byte),
  `RenderFrontendSkinEdit` 284 byte, `IdleThread` 4 byte.
  `HandleBeachToysStuff` (72 byte, satu-satunya baris yang keluar
  dari daftar sejak `06d105c`) kini terklaim `batch23/beach_toys`
  (batch23, `0fb8b60`; BELUM TERBUKTI sampai A/B perangkat).
  Tujuh `__cxx_global_array_dtor`
  terakhir tertutup batch16 (`cf875b9`: badan source L03/L05/L44 +
  klaim qualified `batch8/b_gdtor_pointers` 1 + `wave30` +6).
  Tidak ada adapter rutin jujur tersisa atas 29 ini
  (`proposals/batch19/next-queue.md` §37-baris: fragmen+IdleThread
  hanya jalur reklasifikasi kebijakan, RenderFrontendSkinEdit
  crash `0x8` sebelum sink). APK
  terbangun di disk build lama `7ede7ab` (60.384.240 byte, 16.077
  case) — wajib rebuild untuk inventaris 16.112 case (§4).
- Sejak `c9a8b13` (snapshot `e5fcd87`): 1.785 case baru di 209
  grup; 152 file test baru; 12 file test lama berubah; 52 file
  `source/` berubah (fix). Batch5 menambah 45 case/5 file test
  baru/4 grup filter baru di atas snapshot itu; fix source batch5
  + host triage sesudahnya belum diinventaris ulang per grup
  fix-only (catatan pending di bawah).
- **Pending rencana ini: 251 grup, 11.041 case** yang akan jalan
  (11.039 inventaris `06d105c` + 1 case `libalc` batch20 +
  1 case/grup baru `batch23` batch23 di B9c; grup lama jalan utuh, case
  lama ikut lagi — tidak berbahaya, `apply_verified.py` hanya
  menaikkan yang belum verified). Klaim belum-verified unik di
  cakupan ini **5.376** (= 5.375 inventaris `06d105c` + 1 klaim
  `batch23`; case `libalc` baru tidak menambah klaim unik, split
  `pedvehicle_water_train` di luar pending; tumpang-tindih B21 = 0)
  — plafon verified bila
  semua case pending lulus: **18.012/18.265 (98,61%)** (plafon,
  bukan janji; yang naik hanya `status=pass`). Plafon batch1–9
  saja: 12.636 + 1.250 = **13.886 (76,03%)**; plafon seluruh
  inventaris: **18.236 (99,84%)**, sisa 29 baris tidak terjangkau
  case mana pun saat ini. Di luar pending ada 224 klaim
  belum-verified unik yang hanya terjangkau grup non-pending
  (5.600 − 5.376) — di-cover **B21: 25 run/122 case** (§6, sesudah
  checkpoint B9c sebelum B10; 90→122 semata split
  `pedvehicle_water_train` 7→39 case, klaim tetap 224), sehingga
  cakupan rencana
  keseluruhan 5.376 + 224 = **5.600 klaim** (seluruh klaim
  belum-verified terklaim, 0 tak ter-cover) dan **plafon rencana
  18.236/18.265 (99,84%)** = plafon inventaris. Ekspektasi jujur
  B21: hanya 65 dari 224 klaim yang TU source-nya berubah sejak
  run terakhir (peluang berbalik); **159 klaim source + adapter
  utuh diekspektasikan deterministik gagal** (hasil sama seperti
  run wave ≤19) — plafon 18.236 bukan janji realisasi.
- **Fix-only batch15–19** (`30e4cf4`/`cf875b9`/`39de363`/`4cdb8f4`/
  `06d105c`; inventaris batch20): 61 file `source/` berubah,
  1.938 baris ledger ber-TU di file itu (peta `source/...` di
  notes ledger; 18.263/18.265 baris terpetakan), disentuh **91
  grup** klaim. Sifat diff dominan kosmetik/stub (unused-function/
  var, stub consistency, array-bounds stub, split tipe L38,
  strict-aliasing `memcpy` batch19) — bukan fix logika; pengecualian
  badan baru gdtor batch16 (klaimnya masuk pending `batch8`/
  `wave30`). Dari 91 grup: **78 sudah di pending B1–B20**,
  `entity_break_proc` utuh di B21, dan **12 grup hanya ter-cover
  sebagian/tidak sama sekali** (`lib2`/`world2`/`fx_wave5` satu
  case B21; `rw2 ped3 hud2 vehicle hud3 audio2 rwcore pipes lib`
  di luar rencana) — ke-12-nya jadi **B22 regresi opsional**
  sesudah B20 (§6; 632 case, 408 baris verified tersentuh TU
  berubah, 0 klaim belum-verified baru di luar pending+B21,
  plafon tak berubah). Header `.h` berubah bisa menyentuh TU
  peng-include di luar peta notes — B22 adalah lantai regresi,
  bukan bukti tak ada regresi lain.
- **Fix-only batch11–14** (batch23, `proposals/batch23/
  b22-mapping.md`; rentang persis `39a0939..6715210` = ekor
  batch10 + audit label asm + batch11–14): 81 file `source/`
  berubah, 2.321 baris ledger ber-TU di file itu (1.418
  verified), disentuh 123 grup klaim. Sifat diff fix nyata
  (label asm/mangling, CarCtrl/Ped/Automobile, vtable
  DeleteScreen/scanner, semantik alcOpenDevice), bukan
  kosmetik seperti batch15–19. Dari 123 grup: 100 sudah di
  pending, 3 utuh di B21, 9 sudah di B22 lama, dan **11 grup
  tambahan** masuk B22 (inti `camera core2 scripting
  tasks_wave6 saveload world` 143 case; raksasa `tasks_wave9
  tasks_wave10 tasks tasks_wave8 tasks_wave7` 4.121 case).
  B22 gabungan batch11–19: **23 grup, 4.896 case, 790 baris
  verified tersentuh, 0 klaim baru** (§6).
- Sisa wave19 (belum pernah jalan): `emuimm gl2 libalc library
  rwstuff worldaudio` — 84 case (`libalc` 11→12 batch20:
  `alc1_opensl_close`, klaim `opensl_close_playback` dipindah dari
  case gabungan, grup tetap 68 klaim belum-verified).
- Fix-only (tanpa case baru): `animation_wave15 audio15 ped_wave12
  wave15png wave15jpg wave15mpg` — 2.029 case.
- `test_batch*.cpp` batch1–9: **40 file, 696 case, 1.250 klaim**
  (696/1.250 sesudah +1 case batch16 di `test_batch8_gdtor.cpp`;
  +6 klaim batch16 lain di `test_wave30.cpp`, bukan file batch),
  ditambah batch23: 1 file `test_batch23_beachtoys.cpp`, grup
  `batch23(1/1)` — total `test_batch*.cpp` **41 file, 697 case,
  1.251 klaim**. Semuanya
  sudah disisipkan ke B2–B9c (§6, urut klaim belum-verified
  menurun, 24 grup/batch; rincian AUDIT-BATCH §2/§6/§11/§12).
  Grup batch baru: `renderware batch batch2 batch2_coremath
  batch2_gameplatform batch2_small batch2world batch_audio
  batch_coremath batch_platform batch_small batchworld` (batch1/2)
  + `batch3 batch3_coremath batch3_gameplatform batch3_small
  batch3world` (batch3) + `batch4 batch4_coremath
  batch4_gameplatform batch4_small batch4world` (batch4) +
  `batch5 batch5_coremath batch5_small batch5world` (batch5) +
  `batch6 batch7 batch8_gate batch8(2/2) batch9` (batch6–9+16) +
  `wave172(1/1)`; `renderware` membengkak 31/114 → **51/195**
  (batch3 9 case/53 klaim + batch4 7/24 + batch5 4/4 ikut grup
  yang sama), `gameother` 5/8 → 15/43. Posisi sisip batch6–9:
  `batch8_gate(29/29)` di B3, `batch7(5/6)` + `batch6(1/5)` di B7,
  `batch8(2/2)` + `batch9(1/1)` + `batch23(1/1)` di B9c (§6;
  `batch8` 1→2 case
  batch16, `wave30` 7/19 → 7/25 klaim di B3). Empat case yatim
  kini masuk `kCases` sesudah fix `gen_includes.py` (`a2fd7ef`;
  klaimnya semua sudah terklaim case lain, klaim unik tak
  bertambah): `lib/jpeg_huffman_dct_helpers` (grup `lib` di luar
  pending), `coremath8/wanted_crimes` (`coremath8` kini 3/5),
  `skin_hanim/generic_matrix_blend` (`skin_hanim` kini 3/3),
  `wave77/w77_nv_texture` (`wave77` kini 8/8). Karena itu pending
  +40 case = 37 batch6–9 + 3 yatim grup pending, dan klaim unik
  pending +42 persis klaim batch6–9; batch16 kemudian +1 case/
  +7 klaim unik pending (saat itu 11.039 case/5.375 klaim;
  batch20/23 kemudian +2 case pending/+1 klaim = 11.041/5.376).
- Di luar cakupan pending: 45 grup/5.071 case (inventaris ulang
  HEAD `0fb8b60`: 5.039 di `06d105c` + 32 split
  `pedvehicle_water_train` batch20; grup baru `batch23` masuk
  pending, jadi jumlah grup luar tetap 45).
  Dari 45 itu, 14 grup asal masuk B21 (122 case jalan; grup raksasa
  per nama case, §6) dan 23 grup masuk B22 regresi opsional
  fix-only batch11–19 (4.896 case, §6; 3 di antaranya juga asal
  B21, raksasa `tasks_wave9`/`tasks_wave10`/`tasks` kini di B22
  raksasa); 11 grup sisanya memuat 0 klaim belum-verified di luar
  pending+B21 dan tidak tersentuh diff fix-only — tidak di-run;
  verified mereka sudah tercatat.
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
ls device-test/native/tests/test_batch*.cpp 2>/dev/null    # batch1-9+23: 41 file, 697 case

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
  `cases=... symbols=... ledger=18265`. Di HEAD `0fb8b60` yang
  diharapkan persis **`cases=16112 symbols=26454 ledger=18265`**
  (APK lama `7ede7ab`: 16077/26446, 60.384.240 byte; ukuran APK
  rebuild belum diketahui). Sejak batch19 build juga berhenti
  bila header perekam GL stale (`gl_recorder_gen.py --check-header`
  + `--check-orig` atas import gl*/egl* orig) — gagal di cek itu =
  perbaiki generator/header di host, jangan lewati ceknya.
  Cocokkan `cases=` dengan inventaris ulang §3.0; beda = ada file
  test yang tidak ter-parse, berhenti dan periksa.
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

## 6. Batch (urutan eksekusi B0 → B9c → B21 → B10 → B20 → B22 opsional)

Label B21 dipertahankan agar penomoran B10–B20 tidak bergeser,
tetapi eksekusinya sesudah checkpoint apply B9c (§8) dan sebelum
B10: densitas 224 klaim/122 case jauh di atas medium B10–B14, dan
hasilnya ter-pull sebelum grup raksasa B15–B20 yang paling
berisiko tunnel mati. B22 (regresi fix-only batch11–19, 0 klaim
baru) paling akhir sesudah B20 dan boleh dilewati bila waktu/
tunnel terbatas — catat pilihan di `run-log.tsv`.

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

### B1 sisa wave19 — 6 grup, 84 case
`emuimm(9/84) gl2(11/63) libalc(12/68) library(22/55) rwstuff(4/27)
worldaudio(26/48)`

### B2–B9c grup kecil — 221 grup, 1.718 case, 3.414 klaim belum-verified
Diurut klaim belum-verified menurun (grup batch1–9 + `batch23` + `wave172`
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
`ai_small(1/5)`, sebelum `wave108(4/4)`; `batch8(2/2)` +
`batch9(1/1)` di B9c posisi 3–4/5 sesudah
`batch3_small(1/1)` + `wave172(1/1)` yang tergeser dari B9b;
**`batch23(1/1)` (`beach_toys`, klaim `HandleBeachToysStuff`)
di B9c posisi 5/5 paling akhir** (batch24: grup 1 klaim sekelas
`batch9`, ditaruh sesudah grup lama berklaim sama agar urutan
menurun + batas 24 grup tak bergeser; checkpoint apply sesudah
B9c ikut menilai klaim beachtoys ini).
Grup sesudah titik sisip bergeser antar-batch mengikuti batas
24 grup (daftar kecil 221 grup = 9×24 + 5; B9b kini 24 grup,
B9c 5 grup/6 case/6 klaim sesudah batch23; `wave30` naik
7/19 → 7/25 klaim dan digeser di dalam B3 sesudah `batch8_gate`
agar urutan klaim menurun tetap sah, tanpa pindah batch). Lima belas grup lama bergeser batch:
`batch5_coremath` B3→B4, `wave100` B4→B5, `wave72` B5→B6,
`wave93` B6→B7, `wave111`+`batch4_small`+`wave105` B7→B8,
`wave129`+`wave130`+`wave131` B8→B9,
`wave168`+`wave169`+`wave170` B9→B9b,
`batch3_small`+`wave172` B9b→B9c. B0, B1, B2, B10–B20 tak
berubah isinya; `ai_small` tetap di B7 (catatan smoke §5 tetap
sah). Angka grup lama di daftar bawah sudah termasuk 3 case
yatim grup pending (`wave77` 8/8, `coremath8` 3/5, `skin_hanim`
3/3). Klaim per-grup B2–B9c 3.414 adalah jumlah per grup, bukan
unik (unik pending keseluruhan 5.376; selisihnya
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
- **B3** (24 grup, 346 case, 699 klaim): `batch2world(40/41)
  wave32(7/40) batch5(10/40) wave35(9/39) batch_coremath(6/39)
  batch3world(39/39) w22core(11/37) wave23(10/37)
  batch_audio(37/37) batch2_coremath(8/36) wave36(7/32)
  batch_platform(31/31) batch8_gate(29/29) wave30(7/25)
  libjpegd(5/23) batch2_small(22/22) libnv(8/21) worldaudio06(5/21)
  fclass(10/20) libsrcbuf(4/19) weapon_ai(3/19) w22texdb(4/18)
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
- **B9c** (5 grup, 6 case, 6 klaim): `batch3_small(1/1)
  wave172(1/1) batch8(2/2) batch9(1/1) batch23(1/1)` — case
  `batch23/beach_toys` menilai fix `HandleBeachToysStuff`
  (sink `FindPlayerPed(-1)` sebelum guard statik; risiko khas:
  guard rev `rev__ZGVZ…prevBeachBallCreatedPos` wajib ter-globalize
  unik oleh `build_apk.sh`, setup fail-closed bila tidak ada —
  rincian `proposals/batch23/beachtoys-apply.md`); case kedua `batch8`
  adalah `b_gdtor_pointers` batch16 (klaim qualified
  `__cxx_global_array_dtor@0x232464`, pola GOT-free-patch sama
  dengan case `.42`; risiko §batch6–9 di bawah berlaku untuk
  keduanya).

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
`batch8` 2 klaim qualified — apply hanya menaikkan baris
`__cxx_global_array_dtor.42@0x2324E4` dan
`__cxx_global_array_dtor@0x232464`, verifikasi propagasi di
ledger sesudah regen (§8); `wave30` memuat 6 klaim qualified
bare-ret batch16 (`@0x2329C4`/`@0x232C34`/`@0x2332A0`/`@0x236B80`/
`@0x237320`/`@0x238280`) dengan verifikasi yang sama; `batch8_gate` menilai fix PlayTrack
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

### B21 luar-pending224 — 25 run, 122 case, +224 klaim (sesudah checkpoint B9c, sebelum B10)

Satu-satunya rute dari plafon pending 18.012 ke plafon inventaris
**18.236/18.265 (99,84%)**; sisa sesudahnya hanya 29 baris tak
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
# B21 — 25 run, 122 case, plafon +224 klaim (TU-berubah dulu)
run_group pedvehicle_water_train          # 39 case, 35 klaim belum-verified (split batch20 dari 7 case/39 klaim unik, 4 sudah verified; hitung ulang batch24)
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
pass/near-miss atau waktu longgar; plafon tetap 18.236.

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

### B22 regresi fix-only batch11–19 — 23 grup, 4.896 case, opsional (sesudah B20)

Grup di luar pending yang klaimnya menyentuh TU `source/` berubah
batch11–19 (§1; batch11–14 dipetakan
`proposals/batch23/b22-mapping.md`; format
`nama[case/baris-verified-tersentuh-gabungan]` — kurung siku agar
tak tercampur token pending `nama(case/klaim)` B1–B20, diurut
tersentuh menurun). Inti (18 grup, 775 case, 738 verified
tersentuh): `lib2[79/130] rw2[77/125] camera[9/91] world2[131/50]
core2[25/46] hud3[64/41] ped3[49/40] fx_wave5[156/38]
scripting[12/34] vehicle[4/31] hud2[9/28] audio2[50/27]
tasks_wave6[86/16] saveload[3/13] rwcore[5/10] lib[5/8]
pipes[3/5] world[8/5]`. Raksasa (5 grup, 4.121 case, 52 verified
tersentuh — opsional terakhir): `tasks_wave9[1821/18]
tasks[223/13] tasks_wave10[1632/11] tasks_wave8[276/5]
tasks_wave7[169/5]`; `tasks_wave10` adalah run yang sama dengan
B21b opsional di atas — jangan jalan dua kali. Total 4.896 case,
790 baris verified tersentuh, **0 klaim belum-verified baru**
(semua klaim belum-verified grup ini sudah ter-cover pending+B21).
Nilai run ini murni regresi: batch15–19 kosmetik/stub/memcpy,
batch11–14 fix nyata label asm/logika/vtable (§1) — pass = tak
ada regresi teramati di grup ini, fail/crash baru = regresi
eksplisit (§9), bukan kenaikan verified; fail di TU batch11–14
belum tentu regresi fix (baris verified-nya lulus sebelum fix,
jalur adapter bisa baru). `lib2`/`world2`/`fx_wave5` di B21
hanya jalan 1 case — B22 menjalankan grup utuhnya. Potong di
batas grup bila tunnel/waktu terbatas (raksasa dulu yang
dikorbankan); jangan mengorbankan B0–B21 demi B22.

Total: B0 smoke/oracle + B1–B20 = **251 grup, 11.041 case**
(+4 run B0), plafon kenaikan 5.376 klaim → 18.012; **dengan B21
(25 run/122 case, dieksekusi sesudah B9c sebelum B10) total jalan
11.163 case, plafon kenaikan 5.600 klaim → 18.236/18.265
(99,84%)**; B22 opsional +4.896 case regresi (inti 775),
plafon sama. Risiko run
penuh tanpa filter (jangan lakukan): satu file hasil untuk 16.112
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
sesudah **B20** (final; B22 opsional digabung ke checkpoint
final atau apply sendiri sesudahnya — 0 kenaikan yang diharapkan). Commit+push di tiap checkpoint oleh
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
  ≤15 menit/batch, laju detik-per-case, pass-rate klaim wave20–172 + batch1–9 (696 case/1.250 klaim)
  + `batch23/beach_toys` (1 case/1 klaim),
  dan apakah tunnel/pairing pulih tanpa port baru dari Farhan.
  Host suite 1.313/1.313 terbukti run penuh 2026-12-19 tidak
  mengubah verified dan tidak membuktikan pass-rate perangkat.
