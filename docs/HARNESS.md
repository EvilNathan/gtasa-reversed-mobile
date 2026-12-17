# Harness — never-stop coding

Mandat Farhan 2026-12-13: "lanjutkan fase dan lakukan harness never
stop coding", dengan skill **ponytail** (solusi terkecil yang lengkap)
dan **scrapling** untuk research web. Cloudphone tidak tersedia;
**tes real di perangkat dilakukan Farhan sendiri** — harness tidak
memakai cloudphone dan tidak menaikkan status apa pun ke `verified`.

## Ikatan scope (yang boleh dan tidak boleh)

Boleh, tanpa tanya lagi:

- Reverse class demi class mengikuti urutan roadmap (daun dulu),
  dari disassembly/DWARF build terkunci di `docs/TARGET.md`.
- Tulis kode di repo ini, tes host, cek kompilasi arm64 (NDK),
  regenerasi ledger, commit + push ke `EvilNathan/gtasa-reversed-mobile`.
- Research web dengan scrapling (`~/tools/scrapling-venv/bin/scrapling
  extract get <url> out.md --ai-targeted`) untuk referensi logika
  (gta-reversed PC, plugin-sdk, ShadowHook) — bukan sumber offset/layout.
- Spawn subagent paralel per class bila batch besar.

Tidak boleh:

- Cloudphone / ADB / install ke perangkat apa pun.
- Status `verified` — itu hanya sesudah tes real Farhan.
- Mengubah samptest atau repo lain; integrasi host uji menunggu
  perintah terpisah.
- Commit `libGTASA.so`/aset, kredensial, atau dump binary.
- Rilis/publish APK — tidak ada di proyek ini.

Berhenti hanya bila Farhan bilang stop. Saat stop: hentikan cron
harness, commit checkpoint apa adanya dengan bagian merah dilabeli
jujur, jangan jadwalkan check-in lanjutan.

## Satu batch = satu class (atau satu file sumber asli)

1. `git pull` dulu. Baca ledger: pilih class berikutnya di subsistem
   aktif roadmap yang statusnya belum `reversed`.
2. Baca disassembly + DWARF fungsi-fungsinya dari
   `~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`
   (llvm-objdump NDK; hash harus cocok `docs/TARGET.md`).
3. Tulis ulang ponytail-style: kode minimum yang setara, quirk asli
   dipertahankan, `VALIDATE_SIZE`/`VALIDATE_OFFSET` untuk struct.
4. Tes host untuk logika murni; `cmake --build build-host` hijau;
   kompilasi arm64 bersih.
5. Naikkan status ke `reversed` di `ledger/status-overrides.csv`
   dengan catatan bukti (alamat disassembly), regenerasi ledger.
6. Commit + push dengan identitas EvilNathan <egaaziaa@gmail.com>
   (perintah Farhan 2026-12-13 18:06 WIB; akun gh switch EvilNathan
   untuk push, kembalikan aktif ke NathanKanaeru sesudahnya). Laporan singkat: class, jumlah fungsi,
   total reversed/16.157, commit.

Kalau batch gagal di tengah: jangan push setengah jadi ke main;
catat kegagalan apa adanya di laporan dan lanjut class berikutnya
pada run berikutnya.

## Mekanisme

Tanpa jeda (perintah Farhan 2026-12-13 17:59 WIB: "gausah per satu
jam lanjut aja langsung terus gausah nunggu apapun"): koordinator
menjalankan batch back-to-back, batch berikutnya mulai begitu batch
sebelumnya ter-push. Worker paralel per class boleh, tapi integrasi
+ commit + push diserialkan koordinator supaya repo tidak bertabrakan.

Cron `gtasa-reversed-harness` turun peran jadi keeper tiap 30 menit:
kalau commit terakhir < 25 menit lalu atau working tree kotor oleh
pekerja aktif, keeper lewati; kalau harness utama mati (commit
terakhir >= 25 menit dan tree bersih), keeper menjalankan satu batch
untuk menghidupkannya lagi.

Spawn subagent tanpa batas diotorisasi Farhan 2026-12-16 18:47 WIB
("boleh spawn subagent sebanyak-banyaknya ... mau 100, 1000, atau
berapapun boleh"): fan-out seagresif yang runtime sanggup, puluhan
worker paralel per gelombang, satu class/file sumber asli per worker,
gelombang berikutnya spawn begitu ada slot kosong. Anti-tabrakan:
worker tidak commit/push dan tidak mengedit file bersama
(CMakeLists.txt, ledger/*, docs/PROGRESS.md, tests/collision_stubs.cpp);
koordinator satu-satunya integrator (tes host + arm64, regenerasi
ledger, commit+push EvilNathan <egaaziaa@gmail.com>) serial per
batch/gelombang. Gerbang kualitas tidak berubah: status maksimal
reversed, verified hanya Farhan sesudah tes real.

## Fase library/CRT (mandat Farhan 2026-12-17 09:32 WIB)

Game scope tuntas 16.157/16.157 reversed (Wave BV, 0f6ee34).
Farhan memerintahkan lanjut: reverse sisa library/CRT 2.108 fungsi
(libpng, zlib, jpeg, mpg123, OpenAL Soft, OSWrapper Android/base,
nv libs, war_media, game service, global ctors) sampai total ledger
18.265/18.265 reversed. Denominator dilaporkan terpisah di
docs/PROGRESS.md: game 16.157, library/CRT 2.108, total 18.265.

Aturan fase ini: fan-out tanpa batas per kelompok koheren (per file
sumber DWARF/library), worker tidak menyentuh file bersama,
koordinator integrator tunggal. Fungsi library standar yang
semantiknya identik dengan platform/stdlib ditulis sebagai
wrapper/alias tipis yang jujur + catatan; quirk/penyimpangan dari
standar wajib dipertahankan dan dilabeli
TERAMATI/INFERENSI/BELUM TERBUKTI dari disassembly. Kode library
baru di `source/library/<bucket>/`.

Hash lib yang dikerjakan saat ini
`ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355`
(ledger sudah memakainya sejak Wave AY); target terkunci di
docs/TARGET.md masih `12527bfd...` dan pembaruannya belum
diputuskan Farhan — docs/TARGET.md tidak diubah fase ini.
Status maksimal reversed; verified hanya Farhan sesudah tes real.

Fase library/CRT TUNTAS 2026-12-17: library 2.108/2.108 reversed,
total ledger 18.265/18.265 reversed (verified tetap 0). Gelombang:
BX feb5090, BY c6f5959, BZ 078877a, CA 421dd5e, CB 7450979, dan
chunk terakhir L33 alSource. Tes host library 47/47 lulus,
kompilasi arm64 bersih. Langkah berikut menunggu keputusan Farhan:
keeper cron dimatikan / Fase 5 (x32+standalone) / tes perangkat
untuk status verified.

## Fase verified (mandat Farhan 2026-12-17 19:23 + 20:30 WIB)

Farhan memerintahkan unit test semua hasil reversed dengan APK khusus
sendiri (bukan samptest), lalu "lanjutkan dan start harness never stop
lagi dan terus update projek". Ini mengubah dua larangan fase
sebelumnya: perangkat SM-A5560 (ADB tunnel 127.0.0.1:15022) BOLEH
dipakai harness, dan status `verified` BOLEH dinaikkan — hanya untuk
fungsi yang A/B langsung lulus di perangkat lewat `device-test/`
(APK `com.evilnathan.gtasareversed.test`, fork-per-case, original
libGTASA.so hash `ab39a4ce…` dibundel lokal saja, tidak di-commit).
Cache `/sdcard/GTASA` hanya dibaca. docs/TARGET.md tetap tidak diubah.

Putaran pertama (c8a663c): 99 case, 41 lulus/45 gagal/11 crash/
2 timeout, verified 238/18.265 (1,30%). Detail device-test/RESULTS.md.

Mandat fase ini, back-to-back tanpa jeda:
1. Triase case gagal/crash/timeout per kelompok: bug reversed nyata vs
   deviasi perilaku asli (quirk, catat di ledger notes) vs state global
   belum terinisialisasi vs bug harness. Perbaiki yang nyata, buktikan
   A/B ulang. Jangan ubah semantik reversed hanya agar test lulus.
2. Perluas cakupan A/B ke Tasks, Events, Models, SaveLoad,
   Entity/Physics, Camera, Mobile UI, dan sisa kelompok; labeli bukti
   A/B langsung / parsial / tidak teruji + alasan.
3. Verified naik hanya dari A/B lulus; regenerasi ledger+PROGRESS+
   dashboard SVG+README+RESULTS tiap gelombang.
4. Fan-out subagent tanpa batas per kelompok; koordinator satu-satunya
   integrator build/install/run/commit/push EvilNathan; worker tidak
   menyentuh file bersama (CMakeLists, ledger/*, docs/PROGRESS.md,
   device-test/native/cases.inc+ledger.inc hasil generator).
5. Cek foreground sebelum run perangkat: Farhan aktif memakai HP =
   tunda run, kerjakan host saja. Berhenti hanya atas kata stop Farhan;
   keeper cron `gtasa-verified-harness` menghidupkan batch berikut bila
   koordinator berakhir (tree harus bersih+ter-push sebelum berakhir).
