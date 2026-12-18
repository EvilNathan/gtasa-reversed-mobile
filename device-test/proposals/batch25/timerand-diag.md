# S6c — case diagnostik time-rand tanpa klaim (batch25)

HEAD `828ef6c`, host saja (ADB mati). Basis:
`proposals/batch24/remaining-queue.md` S6 urutan (c) —
termurah di S6 — dan `proposals/batch19/time-rand-integrate.md`
"Langkah berikutnya": case diagnostik tanpa klaim dulu
(fungsi pemanggil `gettimeofday` 2× ala Telemetry, uji
sensitivitas `kAdvance16ms` vs `kJump`), baru adapter per
target berklaim. Desain/risiko:
`proposals/batch17/time-rand-recorder.md`.

**Tidak ada klaim, verified tidak berubah, tidak ada
commit.** SendTelemetry hanya pemicu; klaim atas fungsi itu
tetap milik case `hud_wave15` yang sudah ada.

## Perubahan (1 file adapter baru + dokumen ini)

`device-test/native/tests/test_batch25_timerand_diag.cpp`
(503 baris, grup `batch25`, 2 case, **0 simbol klaim** —
makro case tanpa daftar mangled, pola diagnostik
`streaming_diag_*`):

1. **`timerand_diag_slots`** — tanpa memanggil target:
   `GotSet::Install(anchor, expectMask=gettimeofday)` di
   kedua DSO (anchor = `Telemetry::SendTelemetry` orig/rev,
   hanya untuk `dladdr` base), `presentMask` keenam fungsi
   dicetak ke stderr child, slot yang ada wajib menunjuk
   perekam persis, `Restore()` wajib mengembalikan nilai
   lama persis. `expectMask` sengaja hanya `gettimeofday`:
   absennya lima fungsi lain dicatat di mask, bukan
   digagalkan — `expectMask` realistis per target adalah
   keputusan klaim masa depan (batch17 prasyarat 3), dan
   diagnostik ini justru alat untuk menentukannya.
   Ini bukti terpisah (bila lulus di perangkat) untuk
   mprotect GOT RELRO + parse ELF in-memory jalur
   `time_rand.h`, melengkapi prasyarat wave26.
2. **`timerand_diag_telemetry`** — `SendTelemetry` kedua
   sisi di bawah `kAdvance16ms` dan `kJump`:
   - Sink `TelemetryDataSend`/`TelemetryDataFlush`/
     `OS_SystemGetBuildinfo` di-patch GOT kedua DSO ke
     perekam buffer-tetap (tanpa alokasi/snprintf di dalam
     jendela patch); slot sink absen di satu sisi = abort
     berlabel **sebelum** target dipanggil (sink asli tidak
     boleh jalan).
   - Global `firstStartTime`/`DailyUse`/`TimeInBackground`/
     `strforjson` di-resolve per sisi (orig mangled, rev
     `rev_`), disimpan, di-seed identik, dipulihkan.
     Seed: `firstStartTime` = base skenario − 5 hari
     (days=5, count=6), `DailyUse[i]=(i+1)*10`,
     `TimeInBackground[i]=(i+1)*100` untuk i<6, jadi log
     sink ekspektasi diketahui persis:
     `Send(usage={"u":35,"i":350});Info(0);Info(0);Info(1);
     Info(2);Send(device={"and_info0_info1_info2"});Flush();`
     — seed yang tidak sampai ke satu sisi langsung
     terlihat, bukan sekadar "sama antar sisi".
   - Per skenario dicek: hitungan `gettimeofday` 2/2,
     total panggilan perekam 2/2, `Compare()` perekam sama
     antar sisi, log sink sama antar sisi **dan** sama
     ekspektasi seed, `strforjson` akhir sama.
   - Sensitivitas: hash perekam `kAdvance16ms` wajib beda
     dari `kJump`. Output fungsi sendiri diekspektasikan
     **sama** antar skenario (TERAMATI dari source:
     `SendTelemetry` hanya membaca `tv_sec` panggilan
     kedua, `tv_usec` dibuang, base skenario tepat batas
     detik dan +16 ms tidak menyeberang detik) — jadi
     kesamaan output bukan bukti jalur tak ter-patch; hash
     perekam (delta panggilan kedua 16 ms vs 0) yang
     membedakannya. Hash sama antar skenario = jalur
     `gettimeofday` target tidak melewati slot ter-patch,
     klaim masa depan lewat modul ini dilarang sampai
     sebabnya dijelaskan (batch17 integrasi butir 2).
   - `this` dummy 256B diberikan persis ABI member
     function walau badan teramati tidak membaca member.

Registrasi: tidak ada file bersama yang diubah tangan.
`cases.inc` adalah hasil generate gitignored
(`build_apk.sh` menjalankan `tools/gen_includes.py` tiap
build); menjalankan generator sesudah adapter ditambah
memberi `cases=16114 symbols=26454 ledger=18265` — dari
16.112 case baseline remaining-queue: **+2 case, +0
instans klaim** (kedua case masuk `kCases` dengan
`nsyms=0`), ledger tetap 18.265. Angka ini keadaan tree
saat generator dijalankan; slice batch25 paralel lain
sedang mengubah file wave, jadi koordinator wajib hitung
ulang saat integrasi — invarian slice ini hanya
"+2 case / +0 klaim dari file ini".

Tidak disentuh: `time_rand.h`, `framework.h`, `loader.cpp`,
ledger/status/TARGET, source rev, samptest.

## Verifikasi (host saja, TERAMATI)

- `g++ -std=c++17 -Wall -Wextra -fsyntax-only` bersih;
  `aarch64-linux-android26-clang++` (NDK 26.2.11394342)
  `-fsyntax-only` bersih dan compile objek arm64 sukses,
  `llvm-nm` menunjukkan `dtcase_timerand_diag_slots` +
  `dtcase_timerand_diag_telemetry` terdefinisi.
- Selftest header diulang: `DT_TIMERAND_SELFTEST` 10/10
  LULUS, exit 0 (urutan identik 2 sisi di 2 skenario,
  hitungan, beda jumlah/urutan/srand terdeteksi, delta
  16 ms persis, beku diam, rand >0x7FFF).
- Harness host subset: adapter di-link dengan `Ctx` yang
  resolvernya mengembalikan nullptr (tanpa DSO perangkat)
  → kedua case gagal-terlabel
  (`timerand diag anchor orig ada`, checks=2 failures=2
  per case), bukan crash dan bukan lulus. Ini hanya bukti
  fail-closed jalur anchor-hilang + simbol case bisa
  dipanggil, bukan bukti perilaku perangkat.
- `grep ,verified ledger/status-overrides.csv` = 12.636
  sebelum dan sesudah; verified tetap
  **12.636/18.265 (69,18%)**.

## BELUM TERBUKTI / risiko run pertama

- Semua perilaku perangkat: slot GOT keenam fungsi di
  kedua DSO (khusus `clock`), mprotect RELRO, SELinux,
  parse `DT_JMPREL` in-memory `GotSet::FindSlots`
  (asumsi `d_ptr`+base yang sama dengan wave26 — bila
  asumsi itu salah di perangkat, `Install` gagal
  berlabel di case slots, bukan lulus diam-diam).
- Simbol data global orig (`_Z14firstStartTime` dll.)
  mungkin tidak ada di `.dynsym` libGTASA.so; resolver
  loader hanya fallback ke alamat ledger untuk baris
  ledger, dan global ini bukan baris ledger — maka
  `resolveGlobal` gagal berlabel dan target tidak
  dipanggil. Jalur perbaikan bila itu terjadi (keputusan
  integrator terpisah): alamat global dari DWARF/symtab
  offline + cek base, bukan tebakan offset.
- Slot sink bisa absen di satu DSO (panggilan langsung/
  inlined); abort berlabel per sink per sisi membedakan
  sebabnya dari kegagalan perekam waktu.
- `presentMask`/hash dicetak ke stderr child; apakah
  stderr child sampai ke logcat di perangkat BELUM
  TERBUKTI — label check yang gagal tetap membawa mask/
  badKind di `firstFail` JSON, tapi mask saat lulus hanya
  ada di stderr.
- Batas batch17 tetap berlaku: hanya slot PLT
  `DT_JMPREL`; adapter ikut terintersep selama jendela
  (file ini tidak memanggil keenam fungsi di dalam
  jendela; perekam sink buffer tetap); errno/clockid tak
  dimodelkan; satu thread; log cap 512.
- Lulus kedua diagnostik ini **bukan** izin klaim:
  adapter per target tetap butuh ≥2 skenario maju +
  notes klaim "waktu+rand skrip GOT (skenario X+Y),
  hitungan panggilan sama" (batch17 butir 3–4), dan
  `expectMask` per target dari mask teramati run ini.

## Urutan run yang disarankan (saat ADB pulih)

Filter grup `batch25` (atau per nama case) **sebelum**
case berklaim mana pun yang bergantung GOT: slots dulu,
telemetry kedua. Hasilnya menentukan S6a/S6b dan
`expectMask` klaim time-rand pertama; gagal di slots =
seluruh payoff klaim S6 tetap gerbang, persis
remaining-queue gerbang 3.
