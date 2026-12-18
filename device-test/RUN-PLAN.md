# RUN-PLAN — run perangkat wave19 sisa + wave20–31 + varian

Status saat rencana ditulis: HEAD `c4043b2`, verified **12.636/18.265
(69,18%)**. Wave20–31 host-verified saja, belum pernah jalan di
perangkat (ADB tunnel mati sejak wave19). Rencana ini menjalankan
semua yang pending dalam batch ≤15 menit, pull hasil per grup, lalu
apply + regen + commit sekali di akhir (atau per batch bila tunnel
tidak stabil — lihat §7).

## 1. Cakupan (dihitung dari `DT_TEST` di `native/tests/*.cpp`)

- **78 grup filter, 9.576 case** pending, terbagi 11 batch (B1–B11)
  + 1 run `structural`.
- Sumber pending:
  - Wave19 sisa yang belum jalan (RESULTS.md: tunnel mati tengah
    batch): `emuimm gl2 libalc library rwstuff worldaudio` (B1).
  - Adapter baru wave20–31: 1.022 case baru sejak commit run
    terakhir `c9a8b13` (diff DT_TEST `c9a8b13..HEAD`), tersebar di
    grup baru dan grup lama (B2–B4).
  - Varian/fix wave20–26 di file lama: `hud_wave15` mode-5 (+214),
    `vehicle_wave14` mode-3 (+189), `ped_wave13` mode-3 (+47),
    `tasks_wave11` laneMode-5 (+7), `platform15` (+42),
    `save_wave15` (+59), `wave15` diag s19 (+8), `core15` (+1),
    `wave15al` (+1), plus fix logika tanpa case baru di
    `animation_wave15`, `audio15`, `ped_wave12` (parent-chain),
    `wave15png/jpg/mpg` (fix png/jpeg/OpenAL) (B5–B11).
- Filter loader hanya cocok **persis nama grup atau nama case**
  (`loader.cpp`: `filter != cs.group && filter != cs.name`), satu
  string per run. Jadi grup lama yang dapat case baru harus di-run
  utuh (case lama ikut jalan lagi — tidak berbahaya:
  `apply_verified.py` hanya menaikkan yang belum verified).
- Grup besar tidak bisa dipecah per filter kecuali per nama case;
  `hud_wave15` (2.420 case) karena itu batch sendiri (B11).
- Klaim unik yang belum verified di cakupan ini: ±1.943 simbol
  (grup baru/sisa) + ±1.258 (varian) — itu plafon kenaikan verified
  run ini, bukan janji; yang naik hanya case `status=pass`.

## 2. Aturan main (dari pelajaran wave14/17/19)

1. `results.jsonl` **ditimpa tiap run** (`fopen "w"`) → pull +
   rename sesudah **setiap grup**, bukan sesudah batch.
2. Hasil disimpan di luar `/tmp` (VM restart pernah memakan run):
   `~/workspace/dt-results-<tanggal>/`.
3. `am start` tidak menunggu selesai dan launchMode standar →
   start kedua = thread kedua yang menimpa file yang sama. Wajib
   `force-stop` sebelum tiap grup + poll `progress.txt` sampai
   baris `DONE`.
4. Timeout per case 25 dtk (structural 120 dtk) di loader; case
   timeout tidak menghentikan grup.
5. Cache `/sdcard/GTASA` hanya dibaca, tidak diubah. APK ini
   `com.evilnathan.gtasareversed.test`, bukan samptest.
6. Verified hanya dari case pass di file hasil yang selamat
   ter-pull. Run yang mati di tengah: file parsial tetap sah untuk
   case yang sudah tertulis (emit di-flush per case).

## 3. Persiapan: tunnel + foreground (cek sebelum SETIAP batch)

Perangkat: SM-A5560 (Galaxy A55), Tailscale `100.103.107.67`,
ADB tcpip 5555, tunnel lokal `127.0.0.1:15022`.

```sh
adb devices                       # harus ada 127.0.0.1:15022  device
adb connect 127.0.0.1:15022       # kalau kosong/offline: connect ulang dulu
adb -s 127.0.0.1:15022 shell getprop ro.product.model   # SM-A5560
```

Cek foreground — Farhan sedang memakai HP = **tunda batch**,
kerjakan host saja, jangan rebut layar:

```sh
adb -s 127.0.0.1:15022 shell dumpsys power | grep -E 'mWakefulness='
adb -s 127.0.0.1:15022 shell dumpsys activity activities | grep -E 'topResumedActivity|ResumedActivity'
adb -s 127.0.0.1:15022 shell dumpsys window windows | grep -E 'mCurrentFocus|mFocusedApp'
```

Lanjut hanya bila layar mati (`Asleep`/`Dozing`) atau foreground
launcher/aplikasi test sendiri. Aplikasi Farhan di foreground
(Roblox, WhatsApp, game, dll.) = tunda, cek lagi nanti; jangan
`force-stop` aplikasi Farhan, jangan kirim keyevent untuk
membangunkan layar yang sedang dipakai.

## 4. Build + install (sekali, sebelum B1)

```sh
cd ~/workspace/gtasa-reversed-mobile
git status --short                # tree bersih; catat HEAD
cd device-test
GTASA_LIB_DIR=$HOME/workspace/samptest/app/src/main/jniLibs/arm64-v8a ./build_apk.sh
# wajib: baris "libGTASA.so sha256: ab39a4ce...073355" cocok ledger;
# gen_includes.py di dalam build menolak klaim bare-name duplikat
adb -s 127.0.0.1:15022 install -r build/gtarev-test.apk
mkdir -p ~/workspace/dt-results-$(date +%F)
```

Build gagal di `gen_includes.py` (klaim duplikat) atau sha256 beda
= berhenti, perbaiki di host dulu; jangan install APK lama lalu
menganggapnya build ini. Verifikasi APK terpasang adalah build ini:
`adb -s 127.0.0.1:15022 shell dumpsys package com.evilnathan.gtasareversed.test | grep -E 'lastUpdateTime|versionCode'`.

## 5. Run per grup (pola yang sama untuk semua batch)

```sh
DEV=127.0.0.1:15022
OUT=~/workspace/dt-results-$(date +%F)
run_group() {
  g=$1
  adb -s $DEV shell am force-stop com.evilnathan.gtasareversed.test
  adb -s $DEV shell am start -n com.evilnathan.gtasareversed.test/.MainActivity --es filter "$g"
  # poll sampai DONE (cek tiap 10 dtk; batas tunggu 15 mnt per grup)
  for i in $(seq 1 90); do
    sleep 10
    p=$(adb -s $DEV shell cat /sdcard/Android/data/com.evilnathan.gtasareversed.test/files/progress.txt 2>/dev/null)
    echo "$g: $p" | head -2
    case "$p" in DONE*) break;; esac
  done
  adb -s $DEV pull /sdcard/Android/data/com.evilnathan.gtasareversed.test/files/results.jsonl "$OUT/$g.jsonl"
  tail -1 "$OUT/$g.jsonl"         # baris {"summary":"DONE cases=..."}
  wc -l "$OUT/$g.jsonl"           # = case grup + 2 (loaded + summary)
}
```

Catatan pola di atas:

- `progress.txt` format: `<n> cases done, running <grup>/<case>`
  + hitungan pass/fail/crash/timeout; selesai = satu baris `DONE`.
- Batas 90×10 dtk hanya batas tunggu koordinator, bukan batas run:
  grup belum DONE sesudah 15 mnt → jangan force-stop membabi buta;
  lihat laju `cases done` antar poll, ekstrapolasi sisa, putuskan
  tunggu atau pull parsial (file parsial sah, §2.6) lalu lanjut
  grup berikut dan catat grup itu belum tuntas untuk diulang.
- Sesudah pull, cocokkan `cases=` di summary dengan jumlah case
  grup di tabel §6. Beda = run tidak tuntas/tertimpa; ulang grup.
- Urutan dalam batch = urutan tabel. Antar batch: ulangi cek
  foreground §3.

Smoke test dulu sebelum B1 (validasi pipa end-to-end ±1 menit):

```sh
run_group structural   # 1 case, timeout 120 dtk; failures = structural missing (terakhir 73)
run_group ai_small     # 1 case wave20; membuktikan filter+pull+summary jalan
```

`ai_small` juga masuk B2 — hasil smoke boleh dipakai, B2 tetap
menjalankannya lagi tidak masalah (atau lewati di B2 bila smoke
sudah DONE dan ter-pull; catat pilihan di laporan).

## 6. Daftar grup + urutan batch (≤15 menit per batch)

Estimasi durasi berbasis jumlah case (fork-per-case, timeout
25 dtk/case): batch dibatasi ≤±1.350 case kecuali B11. Belum ada
pengukuran detik-per-case tercatat di repo, jadi batch pertama
(B1+B2, case kecil) sekaligus kalibrasi: catat waktu nyata per
grup dari poll, dan bila laju nyata membuat batch berikut >15 mnt,
pecah batch itu di batas grup (jangan pecah grup) sebelum mulai.

### B1 wave19 sisa — 6 grup, 83 case
| Grup filter | Case | Klaim unik | File |
|---|---:|---:|---|
| `emuimm` | 9 | 121 | wave19 |
| `gl2` | 11 | 83 | wave19 |
| `libalc` | 11 | 68 | wave19 |
| `library` | 22 | 142 | lib_media,wave19,wave20 |
| `rwstuff` | 4 | 27 | wave19,wave20 |
| `worldaudio` | 26 | 85 | wave17,wave19,wave21 |

### B2 wave20/21/23/25 grup kecil — 42 grup, 512 case
| Grup filter | Case | Klaim unik | File |
|---|---:|---:|---|
| `ai_small` | 1 | 5 | wave20 |
| `audio` | 21 | 62 | audio_util,wave20,wave23 |
| `audio_w08` | 4 | 7 | wave20,wave23 |
| `audiohw` | 1 | 2 | wave20 |
| `collision_misc` | 3 | 9 | wave20 |
| `coremath` | 22 | 42 | wave19,wave20,wave21,wave23 |
| `coremath10` | 1 | 1 | wave20 |
| `coremath8` | 2 | 5 | wave20 |
| `coremath_g02` | 3 | 4 | wave20 |
| `coremath_g03` | 4 | 5 | wave20 |
| `coremath_g06` | 4 | 6 | wave20 |
| `coremath_g09` | 4 | 6 | wave20 |
| `entity` | 31 | 116 | entity,models_misc,wave18,wave25 |
| `entity_misc` | 2 | 6 | wave20 |
| `events` | 55 | 881 | events,wave25 |
| `fclass` | 10 | 20 | wave25 |
| `fx10` | 2 | 2 | wave21 |
| `gameanim` | 18 | 95 | wave17,wave20 |
| `gameother` | 5 | 8 | wave20 |
| `hudui` | 4 | 16 | wave21 |
| `hudui05` | 1 | 2 | wave20 |
| `hudui06` | 1 | 3 | wave20 |
| `lib2os` | 6 | 45 | wave25 |
| `lib2war` | 2 | 6 | wave25 |
| `libjpegd` | 5 | 23 | wave20 |
| `libnv` | 8 | 21 | wave20,wave23 |
| `libpngread` | 3 | 5 | wave20 |
| `library1` | 13 | 64 | wave20 |
| `libsrcbuf` | 4 | 19 | wave20 |
| `models` | 19 | 151 | models_misc,wave25 |
| `pedvehicle` | 2 | 9 | wave20 |
| `pedvehicle06` | 7 | 11 | wave20 |
| `pedvehicle07` | 2 | 10 | wave21 |
| `pedvehicle08` | 4 | 11 | wave20 |
| `pedvehicle10` | 3 | 6 | wave20 |
| `platform` | 153 | 623 | platform_world,wave17,wave20 |
| `platform9` | 1 | 3 | wave20 |
| `skin_hanim` | 2 | 2 | wave20 |
| `vehicle2` | 52 | 151 | ped_vehicle_audio,wave20 |
| `weapon_ai` | 3 | 19 | wave18,wave21 |
| `world_postfx` | 19 | 88 | wave18,wave21,wave23 |
| `worldaudio06` | 5 | 21 | wave23 |

### B3 wave22-24 — 9 grup, 73 case
| Grup filter | Case | Klaim unik | File |
|---|---:|---:|---|
| `w22core` | 11 | 37 | wave22 |
| `w22pipe` | 8 | 53 | wave22 |
| `w22pipes` | 5 | 75 | wave22 |
| `w22rq` | 10 | 69 | wave22 |
| `w22skin` | 2 | 6 | wave22 |
| `w22texdb` | 4 | 18 | wave22 |
| `w22vis` | 6 | 43 | wave22 |
| `wave23` | 10 | 37 | wave23 |
| `wave24` | 17 | 186 | wave24 |

### B4 wave26-31 + global ctor — 6 grup, 196 case
| Grup filter | Case | Klaim unik | File |
|---|---:|---:|---|
| `globalctor` | 145 | 145 | wave26 |
| `wave27` | 12 | 51 | wave27 |
| `wave28` | 12 | 94 | wave28 |
| `wave29` | 11 | 73 | wave29 |
| `wave30` | 7 | 19 | wave30 |
| `wave31` | 9 | 42 | wave31 |

### B5 varian lib/core/audio — 6 grup, 1164 case
| Grup filter | Case | Klaim unik | File |
|---|---:|---:|---|
| `wave15al` | 89 | 88 | wave15_lib |
| `wave15png` | 216 | 216 | wave15_lib |
| `wave15jpg` | 56 | 56 | wave15_lib |
| `wave15mpg` | 72 | 72 | wave15_lib |
| `core15` | 339 | 306 | wave15_core |
| `audio15` | 392 | 360 | wave15_audio |

### B6 varian anim/RW — 2 grup, 1128 case
| Grup filter | Case | Klaim unik | File |
|---|---:|---:|---|
| `animation_wave15` | 636 | 318 | wave15_anim |
| `wave15` | 492 | 332 | wave15_rw |

### B7 varian platform/save — 2 grup, 911 case
| Grup filter | Case | Klaim unik | File |
|---|---:|---:|---|
| `platform15` | 451 | 308 | wave15_platform |
| `save_wave15` | 460 | 305 | wave15_save |

### B8 varian ped — 2 grup, 1331 case
| Grup filter | Case | Klaim unik | File |
|---|---:|---:|---|
| `ped_wave12` | 657 | 349 | wave12 |
| `ped_wave13` | 674 | 351 | wave13 |

### B9 varian tasks — 1 grup, 766 case
| Grup filter | Case | Klaim unik | File |
|---|---:|---:|---|
| `tasks_wave11` | 766 | 326 | wave11 |

### B10 varian vehicle — 1 grup, 992 case
| Grup filter | Case | Klaim unik | File |
|---|---:|---:|---|
| `vehicle_wave14` | 992 | 412 | wave14 |

### B11 varian hud — 1 grup, 2420 case
| Grup filter | Case | Klaim unik | File |
|---|---:|---:|---|
| `hud_wave15` | 2420 | 656 | wave15_hud |

Urutan eksekusi: smoke (`structural`, `ai_small`) → B1 → B2 → B3 →
B4 → B5 → B6 → B7 → B8 → B9 → B10 → B11. Alasan urutan: sisa
wave19 dan adapter baru (klaim belum verified terbanyak per case)
dulu, varian grup raksasa terakhir — kalau tunnel/HP bermasalah di
tengah, kenaikan verified terbesar sudah ter-pull lebih dulu.
B11 `hud_wave15` sendiri: 2.420 case, historis crash-heavy
(712/2.206 crash wave19); pantau laju poll 2 menit pertama, bila
proyeksi >15 mnt biarkan jalan sampai DONE selama foreground aman
(file parsial tetap bisa di-pull kapan pun), jangan dibunuh hanya
demi batas batch.

## 7. Tunnel mati di tengah jalan

Gejala: `adb devices` kosong/`offline`, poll `cat progress.txt`
gagal, pull gagal. Run di HP **tetap jalan** (thread aplikasi,
bukan sesi adb) — jangan panik restart grup.

1. `adb connect 127.0.0.1:15022` ulang; cek `adb devices`.
   (Koneksi ADB sering putus sendiri walau tunnel hidup.)
2. Masih gagal → cek proses tunnel, nyalakan ulang bila mati:

   ```sh
   pgrep -af adb_tunnel.py
   setsid nohup python3 ~/workspace/adb_tunnel.py 15022 100.103.107.67 5555 >> ~/workspace/adb_tunnel.log 2>&1 < /dev/null &
   sleep 2; adb connect 127.0.0.1:15022; adb devices
   ```

3. Tersambung lagi → **sebelum run apa pun**, pull keadaan grup
   terakhir: `progress.txt` (sudah DONE?) + `results.jsonl` ke
   `$OUT/<grup>.jsonl`. DONE + summary cocok = grup tuntas, lanjut
   grup berikutnya. Belum DONE tapi aplikasi masih jalan = tunggu
   poll lagi. Aplikasi mati/force-stop = file parsial sah untuk
   case tertulis; ulang grup itu utuh agar tidak ada case hilang
   diam-diam (apply dari file parsial + file ulang aman, yang
   sudah verified tidak turun).
4. Tunnel tidak bisa hidup lagi (proxy CONNECT gagal terus, HP
   tidak menjawab di 5555): berhenti run perangkat. Kemungkinan
   HP reboot → tcpip 5555 mati → butuh port wireless-debug +
   pairing baru dari Farhan; jangan pairing sendiri, jangan
   simpulkan HP mati dari satu `adb devices` kosong. Laporkan
   grup terakhir yang tuntas + yang parsial, lalu kerjakan §8
   untuk hasil yang sudah ter-pull (apply parsial sah) dan
   sisanya menunggu Farhan.

## 8. Apply + regen + commit (sesudah semua batch, atau parsial §7.4)

```sh
cd ~/workspace/gtasa-reversed-mobile
OUT=~/workspace/dt-results-$(date +%F)
for f in "$OUT"/*.jsonl; do
  echo "== $f"
  python3 device-test/tools/apply_verified.py "$f" "$(date +%F)"
done
# perhatikan baris REFUSED (klaim bare duplikat / qualified tidak
# cocok ledger): catat apa adanya, jangan paksa naik manual.
# Baris akhir tiap file: passing symbols=.. claims=.. raised=.. verified_total=..

python3 tools/generate_ledger.py \
  --lib ~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so \
  --samptest ~/workspace/samptest
python3 tools/generate_progress_svg.py
grep -E 'verified \|' docs/PROGRESS.md | head -3
```

Lalu perbarui manual, dengan angka nyata dari summary per grup
(jangan karang): `device-test/RESULTS.md` (tabel wave baru:
cases, pass/fail/crash/timeout, verified sebelum→sesudah,
structural failures, grup belum tuntas + alasan), `README.md`
(badge + baris "Verified on device" + kalimat jumlah verified —
badge saat ini masih 9.075, sudah basi sebelum run ini).

Commit + push (identitas harness, koordinator tunggal):

```sh
git add ledger/status-overrides.csv ledger/functions-arm64.csv \
        docs/PROGRESS.md docs/assets/progress.svg \
        device-test/RESULTS.md README.md
git status --short   # pastikan tidak ada .so/.apk/results jsonl ikut
git -c user.name=EvilNathan -c user.email=egaaziaa@gmail.com \
  commit -m "Verified wave20-31 + variants: <N> verified on-device A/B"
gh auth switch --user EvilNathan && git push origin main
gh auth switch --user NathanKanaeru
git log --oneline -1; git status --short
```

Angka `<N>` = `verified_total` akhir apply / PROGRESS sesudah
regen, bukan estimasi §1. Klaim qualified `mangled@0xADDR`
(wave30) kini didukung `generate_ledger.py` (lookup
`name@0xADDR` sebelum bare name) — verifikasi sesudah regen bahwa
baris wave30 yang pass benar-benar naik di
`ledger/functions-arm64.csv`; bila tidak, laporkan sebagai belum
terpropagasi, jangan edit CSV ledger manual.

## 9. Laporan akhir koordinator

- Per batch: grup, case, pass/fail/crash/timeout (dari summary),
  waktu nyata, grup tidak tuntas + alasan.
- Verified sebelum 12.636 → sesudah (angka regen), structural
  failures, baris REFUSED bila ada.
- Commit hash + push terverifikasi, atau status parsial §7.4
  dengan daftar grup tersisa persis.
