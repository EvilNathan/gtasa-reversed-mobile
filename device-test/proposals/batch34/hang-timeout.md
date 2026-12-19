# Triase hang/timeout — run 2026-12-19-58cd5be (HEAD b842614, verified 14.039/18.265)

Slice: 2 case macet total (`libalc/alc1_append_device_lists`,
`wave47/w47_app_tick`, partial tanpa summary) + case `timeout` biasa
(batch_audio 8, ped_wave12 68, worldaudio/w22vis/batch7/coremath_g03
masing-masing 1). READ-ONLY; ini usulan, bukan edit.

## 1. Fakta dasar

- TERAMATI: mekanisme timeout per-case **bekerja** untuk hang biasa.
  `RunForked` (device-test/native/loader.cpp:122-172): parent poll
  `waitpid(WNOHANG)` tiap 50 ms, pada iterasi ke-500 (25 dtk)
  `kill(pid, SIGKILL)` + `waitpid(pid, 0)`, status `timeout`, lanjut
  case berikut. Bukti waktu grup ≈ 25 dtk × jumlah timeout + overhead:
  batch_audio 217 dtk/8 timeout, coremath_g03 30 dtk/1, batch7 31 dtk/1,
  w22vis 31 dtk/1, worldaudio 36 dtk/1, ped_wave13 249 dtk/6.
  Total run: 102 timeout di semua grup ≈ 2.550 dtk (±42 mnt) hanya
  untuk menunggu case yang sudah diketahui macet.
- TERAMATI: hanya 2 grup yang tidak pernah pulih dari 303 baris
  run-log: `libalc TIMEOUT-TUNGGU 4 cases done, running
  libalc/alc1_append_device_lists` dan `wave47 TIMEOUT-TUNGGU 9 cases
  done, running wave47/w47_app_tick`. Keduanya grup kecil (12 dan 11
  case); batas tunggu runner default 1.200 dtk (proposals/batch30/
  run-checklist.md `run_group`), jadi parent tidak menghasilkan satu
  baris pun selama ≥ batas itu — jauh melewati 25 dtk per-case.
  `ped_wave12.partial.jsonl` BUKAN macet: grup yang sama tuntas di
  `ped_wave12.jsonl` (657 case, DONE, 68 timeout di dalamnya).
- TERAMATI: tidak ada artefak diagnostik kematian proses di hasil run
  (tanpa logcat, pidof, exit-info, tombstone). Runner hanya pull
  `.partial.jsonl`. Jadi penyebab persis 2 macet total **tidak bisa
  dibedakan dari artefak yang ada** — di bawah ini dibatasi ke
  mekanisme yang secara kode mungkin, diurutkan.

## 2. Kenapa timeout 25 dtk tidak memulihkan 2 case itu

Hang di child saja (loop tak berujung, deadlock mutex/futex, tidur
lama) **tidak cukup** menjelaskan: SIGKILL membunuh child termasuk
semua thread-nya, dan itu terbukti 102 kali di run yang sama. Parent
gagal pulih hanya lewat salah satu jalur ini:

1. **Parent mati/dibunuh (INFERENSI, kandidat teratas).** Kalau proses
   aplikasi mati saat case jalan, tidak ada yang menjalankan
   kill/waitpid/emit — persis gejala partial + progress berhenti di
   case itu. Pemicu yang masuk akal untuk dua case ini:
   - LMK/OOM: fork dari proses Android besar (libGTASA + libdtrev
     ter-map) lalu child menyentuh banyak halaman COW; atau thread
     sungguhan yang ter-launch mengalokasi dunia game.
   - `w47_app_tick`: adapter mengandalkan patch GOT 43 sink
     (test_wave47.cpp header + setup). Kalau satu slot di satu DSO
     tidak ter-patch (BL langsung, bukan PLT), cabang mainThread-null
     menjalankan `OS_ThreadLaunch(&MainGameFunc,...)` +
     `while (!OS_ThreadIsRunning) OS_ThreadSleep(1000)` sungguhan
     (source/game/Core/Osw.cpp:558-563) — thread game asli di child,
     bisa mengalokasi besar / menyentuh JNI/audio. `popQueue`
     recThreadIsRunning juga ber-fallback 0 bila antrean habis
     (test_wave47.cpp:683-686, 855-862): loop Tick tak berujung bila
     antrean preset tidak cocok dengan jumlah panggilan nyata — tapi
     itu hang child biasa, tetap harusnya kena SIGKILL.
   - `alc1_append_device_lists`: badan rev murni realloc/memcpy
     (L32Alc.cpp AppendList, L36AlConfigListener.cpp:827
     alc_opensl_probe hanya append "OpenSL"), tanpa OpenSL/JNI nyata.
     Yang berisiko di adapter: `expectDevList` memindai tanpa batas
     `while (o[n] || o[n+1]) ++n;` (test_wave19.cpp:1921-1923) — daftar
     yang tidak double-null-terminated membuat child membaca terus
     sampai segfault (crash, bukan hang) atau memindai memori raksasa.
     Tetap hang/crash child, bukan parent.
   - BELUM TERBUKTI mana dari LMK / crash parent / ANR / freezer
     Android yang terjadi; tidak ada buktinya di artefak.
2. **Child di D-state (uninterruptible sleep) + `waitpid(pid,0)`
   blocking tanpa batas (TERAMATI di kode loader.cpp:151-152;
   INFERENSI sebagai penyebab).** SIGKILL hanya pending selama child
   di D-state (kernel/binder/audio HAL); parent lalu menggantung di
   waitpid blocking selamanya — tidak ada deadline kedua. Ini satu-
   satunya jalur di kode parent yang bisa menggantung tanpa batas
   sesudah timeout terpicu. Kurang cocok untuk libalc (tanpa panggilan
   audio nyata di jalur rev; orig alcGetString hanya ProbePlayback
   bila daftar null, dan append jalan duluan) — lebih cocok bila
   orig probe menyentuh backend sungguhan.
3. **Loop baca pipe kelaparan timeout (TERAMATI di kode
   loader.cpp:143-159).** Deadline dihitung dari jumlah iterasi
   (`waited >= timeoutSec*20`), dan tiap iterasi menguras pipe dengan
   `while (read(...) > 0)` tanpa batas. Penulis pipe terus-menerus
   (thread/cucu proses yang mewarisi fd pipe dan menulis ke nomor fd
   itu) membuat iterasi tidak pernah selesai sehingga `waited` tidak
   pernah naik; `data` juga tumbuh tanpa batas (tekanan memori →
   kandidat LMK parent). Child normal hanya menulis sekali di akhir,
   jadi ini butuh fd pipe tertimpa/ditulis kode case — BELUM TERBUKTI
   terjadi, tapi lubangnya nyata dan murah ditutup.
4. Bukan penyebab: cucu proses memegang pipe (parent membaca
   nonblocking; drain akhir juga nonblocking), child SIGSTOP
   (SIGKILL tetap membunuh), `waitpid` ECHILD/auto-reap (timeout
   branch tetap terpicu), mutex fork-anak (hang child biasa).

Kesimpulan akar: **bukan timeout-nya yang kurang lama** — menaikkan
25 dtk tidak menolong. Yang hilang: (a) deadline keras sesudah
SIGKILL, (b) bukti kematian parent, (c) batas baca pipe. Dua case
itu kemungkinan besar parent mati atau parent terkunci di waitpid
blocking; artefak run tidak cukup untuk memutuskan.

## 3. Klasifikasi timeout biasa (yang pulih, tapi mahal)

- ped_wave12: 68 timeout / 40 simbol unik, pola berpasangan
  `_v`/`_w` = simbol sama diulang. Dominan traversal daftar task
  (CPedIntelligence::GetTask*/FindTaskByType/AddTask*, CPed::
  GetHoldingTask/GetEntityThatThisPedIsHolding/CanThrow...,
  CPopulation::ManageAllPopulation) — INFERENSI: daftar ter-seed
  siklik/tidak berujung-null sehingga walk tidak terminasi di satu
  atau kedua sisi. Biaya ±1.700 dtk untuk grup ini saja.
- batch_audio 8: BankLoadingThread, CAEMP3BankLoader::Service,
  LoadTask::Load, OALBuffer ctor preloop ×2, OALSource::
  UnqueueBuffers/ObtainSource, CAEAudioHardware::GetBeatInfo —
  INFERENSI: menunggu thread/semaphore/konteks OpenAL hidup yang
  tidak pernah di-seed selesai (service/thread loop memang tidak
  terminasi tanpa sinyal berhenti).
- worldaudio `wmf_coronas_update`, w22vis `w22_vis_render_lists`:
  INFERENSI traversal daftar render/corona siklik.
- batch7 `case_batch7_loadfile`, coremath_g03
  `ccam_keep_track_speed`: satu-satunya di grupnya; BELUM TERBUKTI
  loop di sisi mana — perlu diag per sisi (lihat §4.4).

## 4. Usulan fix persis (urutan prioritas)

### 4.1 Harness loader.cpp `RunForked` — deadline keras + fail-fast
1. Deadline wall-clock `CLOCK_MONOTONIC`, bukan hitungan iterasi.
2. Batasi drain pipe per iterasi (mis. maks 16 read) dan total `data`
   (mis. 1 MiB; lebih = potong + tandai). Menutup jalur §2.3.
3. Child `setsid()`; parent `kill(-pid, SIGKILL)` (grup proses:
   thread + cucu), child `prctl(PR_SET_PDEATHSIG, SIGKILL)`.
4. Sesudah SIGKILL, reap **berbatas** (poll WNOHANG maks 5 dtk).
   Bila belum ter-reap (D-state): emit baris case `timeout` dengan
   detail `{"timeout":"dstate-unreaped"}`, tulis summary parsial,
   lalu `_exit(3)` — runner sudah force-stop + start per grup, jadi
   grup berikut mulai dari proses bersih dalam ±30 dtk, bukan
   menunggu batas 1.200 dtk. Jangan lanjut fork di atas child
   D-state yang bocor.
5. Tulis pid child + epoch mulai ke progress.txt
   (`running grup/case pid=N since=T`) agar runner bisa memeriksa
   /proc tanpa menebak.

### 4.2 Runner (run_group) — bedakan parent-mati vs parent-hidup
1. Poll `pidof $PKG` bersama progress. Pid hilang + tanpa DONE =
   `PARENT-DIED` seketika (jangan tunggu limit): pull partial +
   `adb shell dumpsys activity exit-info $PKG` (ApplicationExitInfo:
   LMK/crash/ANR + timestamp), `logcat -d -t 2000` saring
   lowmemorykiller/AndroidRuntime/tombstone, simpan sebagai
   `$g.death.txt`.
2. Progress basi > 60 dtk tapi pid hidup: capture
   `/proc/<pid>/status`, `task/*/stat`+`wchan` (D-state terlihat),
   lalu partial + force-stop. Ini yang membedakan §2.1 vs §2.2 pada
   kejadian berikutnya.
3. Batas tunggu grup kecil diturunkan dari default 1.200 dtk ke
   perkiraan `25 × sisa-case + 120` — libalc/wave47 akan ketahuan
   macet dalam ±7 mnt, bukan 20 mnt, walau tanpa 4.1.

### 4.3 Biaya timeout biasa
1. Turunkan timeout per-case 25 → 10 dtk (override per-case untuk
   yang sah lambat; structural tetap 120). Bukti: grup tanpa timeout
   selesai 9-10 dtk total termasuk startup untuk belasan case, jadi
   case sah jauh di bawah 10 dtk. Hemat ±1.530 dtk per run penuh
   (102 timeout), ped_wave12 saja ±1.020 dtk.
2. Karantina: daftar skip case timeout-diketahui untuk rerun regresi
   (filter exclude), supaya rerun tidak membayar ulang 68×25 dtk
   ped_wave12 sebelum adapter-nya diperbaiki. Case karantina tetap
   `reversed`, tidak naik verified.

### 4.4 Adapter — terminasi dijamin, bukan diharapkan
1. `expectDevList` (test_wave19.cpp:1918): batasi pindai maks
   4.096 byte; lewat = check gagal eksplisit, bukan baca tanpa batas.
   Pisah `alc1_append_device_lists` jadi append-saja dan
   opensl_probe(0) agar sisi/penyebab terisolasi bila macet lagi.
2. Sink antrean wave47: `popQueue` fallback 0 untuk IsRunning
   berbahaya (loop Tick tak berujung). Ganti: antrean habis =
   `abort()`/check gagal keras di perekam (crash cepat terdiagnosis
   <1 dtk), dan verifikasi di setup bahwa slot GOT IsRunning/Launch/
   Sleep benar-benar ter-patch di kedua DSO (baca balik isi slot ==
   alamat perekam) sebelum script jalan.
3. ped_wave12/batch_audio/worldaudio/w22vis: seed daftar dengan
   terminator null eksplisit + panjang terbatas; untuk service/thread
   (BankLoadingThread, MP3 Service, LoadTask, OAL Obtain/Unqueue,
   GetBeatInfo) sink-kan primitif tunggu (semaphore/mutex/OpenAL)
   atau turunkan klaim ke cabang non-blocking — jangan panggil loop
   service sungguhan mengharap timeout.
4. Diag satu kali untuk batch7 load_file + coremath KeepTrackOfTheSpeed
   + dua case macet: jalankan sebagai filter case-tunggal dengan
   runner §4.2 (pidof + exit-info + wchan) — hasil diag menentukan
   §2.1 vs §2.2 sebelum fix adapter ditebak.

## 5. Yang tidak diusulkan

- Menaikkan timeout per-case (memperparah biaya, tidak menyentuh akar).
- Retry otomatis grup macet tanpa capture kematian (mengulang
  1.200 dtk tanpa bukti baru).
- Mengklaim simbol dari 2 case macet / 102 timeout: semuanya tetap
  `reversed` sampai A/B tuntas di perangkat.
