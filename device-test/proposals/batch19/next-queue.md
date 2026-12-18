# Antrean host sesudah batch19 — audit sisa F/C/D + 37 tak terklaim

HEAD `4cdb8f4` (batch18), host saja: ADB mati, tidak ada perangkat,
tidak ada commit, tidak ada file bersama diubah selain dokumen ini.
Basis: `proposals/AUDIT-SISA.md` (bucket F/C/D snapshot `2705d6c`),
`proposals/batch14/infra-cd.md`, `device-test/AUDIT-BATCH.md`,
`device-test/RUN-PLAN-BATCH.md`, proposal batch14–18, dan hitung
ulang ledger × klaim `DT_TEST` di HEAD ini (regex persis
`device-test/tools/gen_includes.py`). Label TERAMATI / INFERENSI /
BELUM TERBUKTI. Usaha diukur dalam slice worker (1 slice ≈ 1 tugas
worker batch). Isi batch19 yang sedang jalan tidak diketahui penulis;
sebelum menugaskan item di bawah, koordinator wajib cek diff batch19
agar tidak duplikasi.

## Koreksi angka yang mengubah antrean (TERAMATI)

1. **37 tak terklaim sudah jadi 30.** Batch16 (`cf875b9`) menambah
   badan source + klaim qualified 7 `__cxx_global_array_dtor`
   terakhir (46/46 terklaim). Hitung ulang HEAD ini: 236 file test,
   **16.078 case, 26.453 instans klaim, 18.235 baris ledger
   terklaim** (0 tak ter-resolve, 0 ambigu), **30 belum terklaim /
   576 byte**, verified tetap **12.636/18.265**, klaim
   belum-verified **5.599**. RUN-PLAN-BATCH §1 masih menulis
   37/18.228 — dokumen itu sendiri mengaku angka klaimnya tidak
   diinventaris ulang sesudah batch16; sekarang terbukti basi.
   Plafon inventaris kini **18.235/18.265 (99,84%)**.
2. **Bucket F/C/D AUDIT-SISA sudah tidak menggambarkan pekerjaan
   adapter baru.** F 881 hampir seluruhnya terklaim sesudah audit
   (F RenderWare+World 497: 496 terklaim, batch14
   `f-bucket-renderware-world.md`); C 1.363 + D 374 juga praktis
   seluruhnya kini punya klaim `DT_TEST` (total sisa tak terklaim
   hanya 30). Jadi nilai host berikutnya **bukan adapter baru**,
   melainkan: (a) memastikan run perangkat pertama benar-benar
   menjangkau 5.599 klaim itu, (b) mengeraskan klaim yang orakelnya
   lemah/parsial sebelum lulusnya menaikkan ledger, (c) integrasi
   infra batch17–18 (time-rand, JNI, GL) sebagai penguat klaim
   parsial, bukan pembuka klaim baru, (d) kualitas source host.
   Estimasi infra-cd "terbuka 345–735 dari C+D" kini harus dibaca
   sebagai "klaim parsial yang buktinya bisa diperkuat", bukan
   baris tanpa adapter.
3. Konsentrasi klaim belum-verified (TERAMATI): RenderWare 1.523,
   Library/CRT 1.005, World/Streaming 489, Core/Math 422, Vehicle
   310, Platform/Input 288, Audio 284, Ped 245, HUD/UI 244.
   254 case mengklaim ≥10 simbol (terbesar 200); **849 baris
   belum-verified hanya terklaim case massal ≥10** — titik inflasi
   terbesar bila orakel case massal dangkal (satu pass menaikkan
   semuanya, `apply_verified.py` tidak memveto fail dari case lain).

## Antrean teratas (prioritas × usaha × gerbang)

| # | Pekerjaan host | Nilai / payoff | Usaha | Gerbang perangkat |
|---|---|---|---|---|
| 1 | Inventaris ulang + refresh RUN-PLAN-BATCH di HEAD pasca-batch19 | Run pertama tidak salah plafon/grup; 5.599 klaim | 1 slice | Tidak untuk tulis; eksekusi run ya |
| 2 | Keraskan 3 pola inflasi library (probe early-return, resolusi opsional, orakel massal sebagian) | Cegah verified > bukti sebelum run besar | 1–2 slice | Tidak |
| 3 | Perkuat entry lemah wave15 RW / catat tier bukti di apply | ±183 simbol lemah (est. spot-audit) | 2–4 slice | Tidak |
| 4 | `apply_verified.py` hardening (dry-run, laporan veto, validasi summary) | Keselamatan checkpoint run | 1 slice | Tidak |
| 5 | Spot-audit batch+wave19 RW + case massal ≥10 | Ukur inflasi nyata, bukan ekstrapolasi | 2 slice | Tidak |
| 6 | Triase A2 HUD/Platform/RW (keluarga belum ada dokumennya) | Siapkan fixture fix sebelum hasil run | 3 slice | Sebagian: fix final tunggu hasil `_x`/run |
| 7 | Split 7 case water/train-door + pola global-bersama (a2 §3 langkah 1–2) | 35 simbol tak lagi terblokir 1 crash | 1 slice | Tidak (mekanis) |
| 8 | Integrasi host time-rand + GL recorder (tanpa klaim baru) | Fondasi penguat parsial C | 2–3 slice | **Ya**: klaim tunggu bukti GOT wave26 |
| 9 | Desain fake-JNIEnv vtable + verifikasi 11 nama pendek JNI | Fallback bila fork+ART gagal | 1–2 slice | **Ya**: attach-di-fork BELUM TERBUKTI |
| 10 | Paket keputusan 30 tak terklaim + hash target terkunci | Tutup sisa ledger secara jujur | 1–2 slice | Tidak; keputusan Farhan |
| 11 | Host ASan/UBSan run + suppression quirk asli | Temukan bug laten source | 1–2 slice | Tidak |
| 12 | Sisa warning kosmetik terpetakan (strict-aliasing memcpy 7, png_error noreturn, Rope never-defined) | Kecil, kosmetik/UB-formal | 1 slice | Tidak |

Di bawah ini rincian + batas jujurnya. Urutan 1–4 adalah yang
sebaiknya selesai **sebelum** ADB pulih dan run besar dimulai;
5–12 mengisi antrean sesudahnya tanpa menunggu perangkat.

## Rincian

### 1. Inventaris ulang + refresh RUN-PLAN-BATCH (P0)

TERAMATI basi: §1 menulis 37 tak terklaim/18.228/5.592 dan APK
`7ede7ab`; batch16 menambah 1 case/7 klaim gdtor (grupnya harus
masuk rencana run eksplisit), batch15–18 mengubah source (L38,
stub CCamera/Fx_c, unused-var, array-bounds) tanpa inventaris
grup fix-only baru. Pekerjaan: parse ulang penuh (case/grup/klaim
unik/pending/B21), daftar grup fix-only dari diff source sejak
`39a0939`, perbarui plafon 18.235 dan urutan B0–B21, tandai APK
wajib rebuild. Murni host; tanpa ini run pertama berisiko
melewatkan grup atau mengutip plafon salah.

### 2. Keraskan pola inflasi library (P0, dari hostaudit-library)

Tiga pola TERAMATI, belum ada bukti sudah diperbaiki di batch15–18:
(a) probe early-return tetap pass — `openal_efx_livecontext`
17 klaim, perbaiki fail-closed sebelum run; (b) resolusi simbol
opsional wave29 (simbol hilang = check dilewati, klaim tetap naik);
(c) klaim massal orakel sebagian, contoh `opensl_close` di
`alc1_backend_tables`. Perbaikan host: check wajib per klaim atau
pecah klaim; verifikasi dengan baca kode + compile adapter, bukan
perangkat. Ini pekerjaan bernilai tertinggi per usaha karena
langsung mencegah verified melebihi bukti.

### 3. Wave15 RenderWare lemah (P0–P1, dari hostaudit-renderware)

Sampel 30 case: wave15 9/16 lemah (empty-state/non-null/input
degenerat), ekstrapolasi ±183 pasangan lemah dari 1.588 (INFERENSI,
interval lebar). `test_wave15_rw.cpp` kini 492 case/332 klaim.
Dua jalur, pilih satu per keluarga entry: perkuat fixture (isi
list dict sebelum ForAll, matriks beda untuk dua argumen setter,
seed tekstur TXD, snapshot heap/global hasil create, model
substring anti-vakum ala `script()`) atau catat tier bukti di
notes ledger saat apply menaikkan simbol dari driver generik.
Jangan turunkan label gelombang kuat (wave22/42) — masalah
terkonsentrasi di driver generik.

### 4. `apply_verified.py` hardening (P1, dari apply-verified-audit)

Vonis batch10: siap dipakai, 5 risiko. Yang layak dikerjakan host
sebelum checkpoint pertama: mode dry-run + backup overrides,
laporan simbol yang pass di satu case tapi fail/crash di case lain
(veto tidak otomatis — cukup dilaporkan agar koordinator memutuskan),
validasi baris summary vs isi file, default tanggal jangan basi,
dan dukungan notes tier bukti (item 3). Uji sintetis di /tmp seperti
audit batch10; ledger repo tidak disentuh saat pengembangan.

### 5. Spot-audit lanjutan (P1)

Dua keluarga belum tersampel: batch renderware + wave19
(±407 pasangan) — audit sampel khusus sebelum mengutip angka
inflasi total. Plus audit case massal ≥10 klaim (254 case; 849
baris hanya terklaim di sana): per case terbesar (events 200/104/
103, hud3 134, tasks 108) nilai apakah orakel menyentuh tiap
simbol atau hanya sebagian. Keluaran: daftar case yang klaimnya
perlu dipecah/dikeraskan (umpan item 2/3), bukan vonis global.

### 6. Triase A2 keluarga yang belum terdokumentasi (P1)

Batch14 hanya mentriase Vehicle 224 + Ped 227; batch15 menyusun
urutan run mode-3-nya. Keluarga never-pass besar lain belum punya
dokumen triase setara: RenderWare ±400, HUD/UI ±213, Platform/Input
±148 (angka AUDIT-SISA, INFERENSI masih relevan sebagai konsentrasi).
Pekerjaan host: klasifikasikan penyebab dugaan per keluarga
(seeding/global/deviasi nyata/gate) + draft patch fixture, format
sama a2-vehicle-ped. Batas jujur: menerapkan fix fixture membabi
buta sebelum hasil run `_x`/pending adalah tebakan — draft saja,
terapkan sesudah hasil run memisahkan deviasi nyata dari seeding.

### 7. Split water/train-door (P1, mekanis)

a2 §3 langkah 1–2 belum diterapkan (draft §4 "belum diterapkan",
tidak ada commit menyentuh file itu sesudahnya): pecah 7 case
berkelompok jadi per-simbol (35 simbol) + pola global-bersama
seed→orig→snapshot→seed ulang→rev untuk water. Tanpa mengubah
seed; hasil run jadi bisa ditafsirkan per simbol. Verifikasi
nama global turunan Itanium via nm sebelum integrasi (peringatan
proposal asal).

### 8. Integrasi infra time-rand + GL recorder — host saja, tanpa klaim (P1–P2)

Draft batch17 (time-rand) dan batch18 (GL recorder + generator)
sudah ada; langkah integrasi yang dinyatakan belum dikerjakan:
pindah tabel/generator GL ke `device-test/tools/`, perekam ke
`device-test/native/` sebagai modul bersama; installer fail-closed
148 slot GL + mutex/flag thread + hash tertunda vertex-attrib;
time-rand jadi header `device-test/native/time_rand.h` + masukkan
ke cek stale `build_apk.sh`; case diagnostik tanpa klaim untuk
keduanya. **Gerbang keras**: tidak ada klaim baru dari infra ini
sebelum run wave26 membuktikan GOT patch/mprotect di perangkat
(infra-cd §2–§3, §5). Payoff jujur sekarang: kesiapan, bukan angka
verified; payoff klaim (penguat parsial RW/FX/Models/Audio/Core)
BELUM TERBUKTI dan estimasi 150–350 GL tetap INFERENSI.

### 9. JNI: fallback fake-vtable + sisa inventaris (P2)

Batch17 menyelesaikan draft Java stub (10 file, compile host OK)
dan desain attach-di-fork, tapi menyisakan: desain rinci fake
JNIEnv/JavaVM vtable (fallback terkuat bila fork+ART gagal —
belum dibuat), verifikasi target pointer 11 nama pendek di
disassembly, inventaris global methodID/receiver per TU untuk
penyemaian, adapter native recorder. Semua host. Gerbang: stub
masuk APK dan klaim apa pun menunggu bukti attach-di-fork di
perangkat; fake-vtable pun membuktikan kontrak JNI karangan,
wajib dinyatakan di notes klaim.

### 10. Paket keputusan: 30 tak terklaim + hash target (P2, keputusan Farhan)

Lihat §"37 baris" di bawah. Host menyiapkan paket keputusan
(reklasifikasi fragmen+IdleThread, source-observable Beach,
hash `ab39a4ce…` vs target terkunci `12527bfd…` di
`docs/TARGET.md` beserta dampak alamat/klaimnya) — keputusan
kebijakan, bukan pekerjaan adapter; jangan dijanjikan naik.

### 11. Host ASan/UBSan (P2)

Warning sudah tertriase penuh di `-Wall -Wextra` (batch16–18:
array-bounds overlay selesai, L38 selesai, unused-var 0, sisa
stringop 21 + strict-aliasing 19 terpetakan setia-asli). Nilai
host berikutnya bukan warning lagi melainkan sanitizer run atas
ctest 1313 dengan suppression quirk asli yang sudah terdaftar
(EmuLighting OOB-read `params[1..3]`, szKeyword, version_name,
spawn name). Temuan baru = kandidat bug laten; quirk setia-asli
jangan "difix" diam-diam.

### 12. Sisa kosmetik terpetakan (P3, pengisi antrean)

Strict-aliasing value-read 7 lokasi via `memcpy` hanya bila
byte-identical terbukti per file di tree tenang (batch18 menunda
karena baseline bergerak); `[[noreturn]]` png_error sesudah
dipastikan tak ada stub test yang return darinya; Rope
never-defined 15; `-Wcast-function-type` lama L37. Manfaat
kosmetik/UB-formal — kerjakan hanya bila antrean di atas habis.

## Cek 37 baris tak terklaim: ada jalur baru?

TERAMATI di HEAD ini sisanya **30 baris/576 byte** (bukan 37):
27 fragmen `e843419@` (216B) + `HandleBeachToysStuff` 72B +
`RenderFrontendSkinEdit` 284B + `IdleThread` 4B. Tujuh gdtor
sudah tertutup batch16 dengan cara yang persis diramalkan audit
sebelumnya (badan source per baris + klaim qualified) — bukti
jalur "source dulu, adapter kemudian" bekerja. Untuk 30 sisa,
infra batch17–18 (GL recorder, JNI stub, time-rand) **tidak**
membuka jalur baru:

- **27 fragmen `e843419@`** — bukan fungsi (1 instruksi + `b` ke
  tengah induk, register = state hidup, kontrak panggil rev
  sengaja beda). GL/JNI/waktu tidak relevan. Satu-satunya jalan
  sah tetap keputusan kebijakan reklasifikasi baris non-fungsi di
  ledger; diagnostik identitas instruksi tanpa klaim sudah ada
  (`dropped_w20_e843_insn_identity`). Mengklaim dari situ =
  verified melebihi bukti.
- **`IdleThread` 0x4D7B84** — `b .` tak pernah kembali, tanpa
  sink/store/return. Oracle timeout/PC hanya membuktikan "belum
  kembali". Jalur baru yang jujur hanya sekelas fragmen:
  diagnostik identitas kata instruksi orig vs rev tanpa klaim +
  masuk paket reklasifikasi yang sama. Bukan adapter.
- **`HandleBeachToysStuff` 0x6BB94C** — tetap parsial: yang
  teramati hanya `FindPlayerPed(-1)`; guard + storage statik
  `prevBeachBallCreatedPos` tak punya simbol/storage yang bisa
  di-seed/dibandingkan per sisi (source sekarang `(void)`-cast,
  TERAMATI). Jalur baru yang mungkin (INFERENSI, pekerjaan source
  + riset host, bukan adapter): buktikan dari disasm/nm alamat
  guard+storage asli, lalu buat storage rev bernama/asm-label
  yang teramati simetris sehingga case membandingkan guard,
  isi pos, dan log panggilan sekaligus. Tanpa bukti disasm itu,
  jangan diklaim. Usaha 1 slice riset; payoff 1 baris — prioritas
  rendah, masuk paket item 10.
- **`RenderFrontendSkinEdit` 0x6D5A64** — selalu deref alamat
  `0x8` sebelum sink apa pun (quirk clump null, TERAMATI di
  source); GL recorder tidak menolong karena crash mendahului
  panggilan GL/RW mana pun, dan alamat 0x8 tak bisa di-seed.
  Oracle SIGSEGV `si_addr=0x8` hanya membuktikan crash awal,
  badan substantif (rotasi/frame/render) tak terlatih. Tetap
  tidak-bisa; jangan diklaim.

Kesimpulan: tidak ada adapter jujur baru untuk 30 sisa dalam
keadaan source sekarang. Plafon inventaris 18.235/18.265 hanya
bergerak lewat keputusan kebijakan (27+1 baris) atau source
teramati Beach (1 baris); `RenderFrontendSkinEdit` tetap tertutup.

## Yang sengaja tidak masuk antrean

- Adapter baru untuk F/C/D — pool-nya sudah terklaim (lihat koreksi
  angka); menulis adapter tambahan atas baris yang sama hanya
  bernilai bila case lama terbukti lemah (itu item 2/3/5).
- Klaim dari infra GL/JNI/time-rand sebelum bukti GOT/attach di
  perangkat — gelembung verified, dilarang infra-cd.
- "Fix" quirk setia-asli (EmuLighting OOB, stringop fixed-width,
  strict-aliasing reference-cast) — mengubah semantik/bukti.
- Run perangkat, commit, publish — di luar tugas host ini; run
  adalah gerbang item 1/6/8/9, bukan item antrean host.
