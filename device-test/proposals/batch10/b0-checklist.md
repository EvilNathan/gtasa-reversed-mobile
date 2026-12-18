# B0 checklist — install + smoke/oracle seketika ADB pulih

Audit host 2026-12-19 (HEAD `8defc66`, ADB offline, **tidak ada yang
di-install/dijalankan di perangkat**). Sumber: `RUN-PLAN-BATCH.md`
§2–§5 (B0), `build_apk.sh`, `AndroidManifest.xml`, `MainActivity.java`,
`native/loader.cpp`, dan verifikasi langsung APK di host (di bawah).
Urutan wajib: §A gerbang → §B install → §C foreground → §D B0 empat
run → §E sesudah B0. Jangan lompat ke B1 sebelum §D tuntas ter-pull.

## Fakta APK terverifikasi di host (TERAMATI)

- `device-test/build/gtarev-test.apk`: **60.384.240 byte**, mtime
  2026-12-18 18:12 UTC, sha256
  `6343da47ba6593d43e16e639bd2888ec17fd5c6d42d9d90d6f4a215f2af451c5`.
  Ukuran persis angka RUN-PLAN-BATCH §1/§4 (build `7ede7ab`).
- Kode sejak build tidak berubah: `git diff 7ede7ab..HEAD` atas
  `source/`, `device-test/native|src`, manifest, `build_apk.sh`,
  `ledger/` kosong (batch10 hanya host-fix test + docs/proposals).
  Jadi APK ini mewakili HEAD `8defc66`; **rebuild tidak wajib**
  sebelum B0. Bila koordinator tetap rebuild, angka yang diharapkan:
  `cases=16077 symbols=26446 ledger=18265`, APK 60.384.240 byte.
- `apksigner verify`: **Verifies**, v2+v3 true, 1 signer,
  DN `C=US, O=Android, CN=Android Debug`, cert SHA-256
  `4027eaca2360ab967e65675c474814f75e759cde9b1112d87793b0389558f995`
  = keystore persisten `~/.android/debug.keystore` (yang dipakai
  `build_apk.sh` default `KEYSTORE`). `zipalign -c -p 4` OK.
- `aapt2 dump badging`: package
  `com.evilnathan.gtasareversed.test`, launchable
  `.MainActivity` (exported, MAIN/LAUNCHER), minSdk 26,
  targetSdk 35, native-code `arm64-v8a` saja.
  **`versionCode`/`versionName` kosong** (manifest tidak
  mendeklarasikannya) — cek "build ini yang terpasang" hanya bisa
  lewat `lastUpdateTime`, bukan versionCode (RUN-PLAN §4 grep
  keduanya; yang bermakna hanya `lastUpdateTime`).
- Isi zip: `classes.dex` 5.496 B + `lib/arm64-v8a/`:
  `libGTASA.so` 49.783.136 B sha256 `ab39a4ce…073355` (persis file
  samptest saat ini + angka RESULTS.md; **bukan** hash terkunci
  `12527bfd…` di `docs/TARGET.md` — keputusan Farhan belum diambil,
  catat apa adanya, jangan putuskan di tengah run),
  `libSCAnd.so` 8.589.752, `libOpenAL64.so` 18.165.648,
  `libdtrev.so` 105.893.360, `libdtloader.so` 5.549.544,
  `libc++_shared.so` 1.822.720. Semua ter-deflate +
  `extractNativeLibs=true` → saat install ter-ekstrak ±188 MB;
  pastikan ruang bebas `/data` ≥ ±300 MB sebelum install.
- `native/cases.inc` ter-embed: **16.077 case**; filter B0 semua ada
  persis: grup `ai_small` (1 case `wanted_cargen_trace`),
  case `w58_hide_damaged` (grup `wave58`), case `w134_plain`
  (grup `wave134`). Filter loader cocok persis nama grup **atau**
  nama case, satu string per run (`loader.cpp:248`).

## Permission / storage (TERAMATI dari manifest + kode)

- Manifest: **nol `<uses-permission>`** (`aapt2 dump permissions`
  hanya mencetak nama package). Tidak ada yang perlu di-grant;
  jangan `pm grant` apa pun.
- Hasil ditulis ke `getExternalFilesDir(null)` =
  `/sdcard/Android/data/com.evilnathan.gtasareversed.test/files/`
  (`results.jsonl` + `progress.txt`). Direktori app-specific ini
  tidak butuh permission storage di targetSdk 35, dan bisa di-pull
  adb shell (terbukti run wave ≤19). App tidak `debuggable` →
  `run-as` tidak bisa; jangan andalkan itu.
- `/sdcard/GTASA` **tidak dibaca APK ini**: tidak ada literal
  `"/sdcard/GTASA…"` di `native/` (grep kosong; yang ada hanya
  komentar + string sintetis `GTASA4`/`GTASAsf`). Kalaupun ada case
  yang mencoba path itu, scoped storage Android 15 + nol permission
  = ditolak — dan itu memang desainnya (README: cache read-only,
  salin subset ke external files dir bila perlu; B0 tidak perlu).
  Jangan beri `MANAGE_EXTERNAL_STORAGE`/all-files-access.
- `results.jsonl` ditimpa (`fopen "w"`) tiap run dan `progress.txt`
  ditulis ulang per case; selesai = baris `DONE cases=…` di
  keduanya. Emit di-flush per case → file parsial sah.

## A. Gerbang sebelum menyentuh perangkat

```sh
cd ~/workspace/gtasa-reversed-mobile
git log --oneline -1            # catat HEAD (audit ini: 8defc66)
git status --short              # proposals/ untracked boleh; kode kotor = berhenti, lapor
sha256sum device-test/build/gtarev-test.apk   # harus 6343da47…451c5 (atau rebuild tercatat)
$HOME/Android/Sdk/build-tools/35.0.0/apksigner verify --print-certs \
  device-test/build/gtarev-test.apk | grep 'SHA-256'   # harus 4027eaca…f995

adb devices                     # harus: 127.0.0.1:15022  device
adb connect 127.0.0.1:15022     # kosong/offline: connect ulang dulu (sering putus sendiri)
adb -s 127.0.0.1:15022 shell getprop ro.product.model   # harus SM-A5560
adb -s 127.0.0.1:15022 shell df -h /data | tail -1       # bebas ≥ ±300 MB
```

Tunnel mati / CONNECT terus gagal → RUN-PLAN §3 (nyalakan ulang
`adb_tunnel.py 15022 100.103.107.67 5555`; tetap gagal = dugaan HP
reboot, tcpip 5555 mati, butuh port wireless-debug + pairing baru
dari Farhan — jangan pairing/tebak port sendiri, berhenti di sini).

## B. Install (sekali)

```sh
DEV=127.0.0.1:15022
PKG=com.evilnathan.gtasareversed.test
cd ~/workspace/gtasa-reversed-mobile
OUT=~/workspace/gtasa-results/$(date +%F)-$(git rev-parse --short HEAD)
mkdir -p "$OUT"

# Selamatkan hasil lama di HP sebelum install menimpa apa pun:
adb -s $DEV shell ls -la /sdcard/Android/data/$PKG/files/ 2>/dev/null
adb -s $DEV pull /sdcard/Android/data/$PKG/files/results.jsonl \
  "$OUT/pre-b0-results.jsonl" 2>/dev/null || echo "tidak ada results lama (wajar)"

adb -s $DEV install -r device-test/build/gtarev-test.apk   # harus: Success
adb -s $DEV shell dumpsys package $PKG | grep -E 'lastUpdateTime|versionCode|codePath'
# lastUpdateTime harus barusan; versionCode kosong itu normal (lihat fakta APK).
```

- `INSTALL_FAILED_UPDATE_INCOMPATIBLE` = APK lama di HP ditandatangani
  kunci lain. **Jangan langsung uninstall**: uninstall menghapus
  `Android/data/$PKG/` (hasil belum ter-pull hilang). Pull dulu
  `results.jsonl`+`progress.txt` di atas, baru
  `adb -s $DEV uninstall $PKG` lalu install ulang tanpa `-r`, dan
  catat kejadian ini di laporan. Dengan cert `4027eaca` yang sama
  seperti build sebelumnya, ini seharusnya tidak terjadi.
- `INSTALL_FAILED_INSUFFICIENT_STORAGE` → bebaskan ruang (jangan
  hapus `/sdcard/GTASA` tanpa perintah Farhan), ulangi install.
- Jangan install/sentuh samptest; package ini bukan samptest.

## C. Foreground check (sebelum B0, ulangi sebelum tiap batch)

```sh
adb -s $DEV shell dumpsys power | grep -E 'mWakefulness='
adb -s $DEV shell dumpsys activity activities | grep -E 'topResumedActivity|ResumedActivity'
adb -s $DEV shell dumpsys window windows | grep -E 'mCurrentFocus|mFocusedApp'
```

Lanjut hanya bila layar `Asleep`/`Dozing` atau foreground
launcher/aplikasi test sendiri. Aplikasi Farhan di foreground =
**tunda**, jangan rebut layar, jangan force-stop aplikasinya,
jangan kirim keyevent membangunkan layar. Selama run jangan sentuh
layar (recreate activity = thread kedua menimpa file yang sama).

## D. B0 — empat run, pull sesudah SETIAP run

Perbedaan dari pola RUN-PLAN §5: `progress.txt`+`results.jsonl`
**dihapus sebelum start**. Tanpa itu, `DONE` basi run sebelumnya
membuat poll langsung "selesai" dan yang ter-pull hasil lama —
risiko nyata terutama run pertama sesudah install `-r` (file lama
bertahan). Pull lama sudah diselamatkan di §B.

```sh
run_b0() {   # $1 = filter (grup/case persis), $2 = batas tunggu detik
  g=$1; limit=${2:-180}; t0=$(date +%s)
  adb -s $DEV shell am force-stop $PKG
  adb -s $DEV shell rm -f /sdcard/Android/data/$PKG/files/progress.txt \
                          /sdcard/Android/data/$PKG/files/results.jsonl
  adb -s $DEV shell am start -n $PKG/.MainActivity --es filter "$g"
  # output harus memuat: Starting: Intent { ... cmp=.../.MainActivity ... }
  # "Error"/"does not exist" = berhenti, periksa install §B.
  while :; do
    sleep 5
    p=$(adb -s $DEV shell cat /sdcard/Android/data/$PKG/files/progress.txt 2>/dev/null)
    case "$p" in DONE*) break;; esac
    if [ $(( $(date +%s) - t0 )) -ge $limit ]; then
      echo "TIMEOUT-TUNGGU $g sesudah ${limit}s; progress terakhir: $p"
      adb -s $DEV pull /sdcard/Android/data/$PKG/files/results.jsonl \
        "$OUT/$g.partial.jsonl" 2>/dev/null
      return 1   # jangan force-stop membabi buta; lihat §E
    fi
  done
  adb -s $DEV pull /sdcard/Android/data/$PKG/files/results.jsonl "$OUT/$g.jsonl"
  echo -e "$g\t$(( $(date +%s) - t0 ))s\t$(tail -1 "$OUT/$g.jsonl")" >> "$OUT/run-log.tsv"
  wc -l "$OUT/$g.jsonl"; tail -1 "$OUT/$g.jsonl"
}

run_b0 structural        360   # 1 case, timeout case 120 dtk; dlopen libdtrev 106 MB di awal
run_b0 ai_small          180   # 1 case; bukti pipa filter+pull+summary
run_b0 w58_hide_damaged  180   # oracle wave58 (fix HideDamaged wave133)
run_b0 w134_plain        180   # oracle wave134 (refactor helper wave135)
cat "$OUT/run-log.tsv"
```

Yang diharapkan tiap run (dari `loader.cpp`): file **3 baris**
(`{"loaded":true,…}`, 1 baris case, `{"summary":"DONE cases=1 …"}`),
summary `cases=1`. Beda = run tidak tuntas/tertimpa: catat, ulang
run itu sebelum lanjut.

- `structural`: `failures` terakhir tercatat **73** → status case
  `fail` itu **diharapkan historis**, bukan kegagalan pipa. Yang
  dinilai: DONE tercapai + angka failures dicatat apa adanya
  (berubah dari 73 = laporkan selisihnya, RUN-PLAN §9).
- `ai_small`: DONE + summary ter-pull = pipa terbukti, apa pun
  pass/fail case-nya. Grup ini muncul lagi di B7; boleh dilewati di
  sana bila smoke ini DONE, catat di `run-log.tsv`.
- Oracle `w58_hide_damaged`/`w134_plain`: catat pass/fail/crash apa
  adanya (fondasi klaim wave133–135); grup utuh `wave58`/`wave134`
  tetap jalan lagi di B5/B9. Fail oracle bukan alasan berhenti,
  tapi wajib dilaporkan eksplisit sebagai kemungkinan regresi.
- Baris `{"fatal":"dlopen …"}` di JSONL = pipa rusak (library tidak
  ter-load): berhenti, jangan lanjut B1, laporkan baris fatal persis.

## E. Sesudah B0 / bila macet

- Empat file `$OUT/{structural,ai_small,w58_hide_damaged,w134_plain}.jsonl`
  + `run-log.tsv` ada dan summary `cases=1` → B0 tuntas, lanjut B1
  (RUN-PLAN §6) dengan pola §5 + penghapusan progress/results
  sebelum start seperti §D, foreground check §C diulang.
- `TIMEOUT-TUNGGU`: cek apakah aplikasi masih hidup dan laju
  `cases done` bergerak (`progress.txt` + `adb shell pidof $PKG`);
  file `.partial.jsonl` sudah ter-pull dan sah untuk case tertulis.
  Jangan start run kedua di atas run yang masih jalan.
- Tunnel mati di tengah: run di HP tetap jalan; ikuti RUN-PLAN §7 —
  sambung ulang, pull progress+results grup terakhir **sebelum**
  run apa pun.
- Verified tidak naik dari B0 smoke ini kecuali case oracle/ai_small
  yang `pass` lewat apply §8 RUN-PLAN; `structural` tidak pernah
  menaikkan verified (bukti cakupan, bukan perilaku).

## Risiko tersisa (BELUM TERBUKTI sampai ADB pulih)

1. Pass/fail nyata keempat run + laju detik-per-case: belum ada
   pengukuran; batas tunggu §D perkiraan aman, bukan janji.
2. Apakah tunnel/pairing pulih tanpa port baru dari Farhan
   (tcpip 5555 bisa mati bila HP reboot).
3. APK lama di HP bisa saja berkunci lain → jalur uninstall §B
   (hasil lama wajib ter-pull dulu).
4. Hash `libGTASA.so` di APK `ab39a4ce…` vs terkunci `12527bfd…`:
   keputusan Farhan belum diambil; B0 jalan dengan file yang ada
   dan dicatat apa adanya.
5. `versionCode` kosong: tidak ada pembeda versi selain
   `lastUpdateTime` + sha256 APK di host; jangan andalkan
   `dumpsys` untuk membuktikan build mana yang terpasang selain itu.
