# Sisa antrean host bernilai sesudah batch24 — audit next-queue × batch20–23

HEAD `0fb8b60` (batch23), host saja: ADB mati, tidak ada perangkat,
tidak ada commit, tidak ada file bersama diubah selain dokumen ini.
Basis: `proposals/batch19/next-queue.md` (12 item), hasil batch20
(apply-hardening, inflation-library, split-cases, runplan refresh),
batch21 (wave15-rw-strengthen, spot-audit-rw, a2-hud-platform-rw,
fake-jnienv), batch22 (apply-tier, asan-ubsan, beachtoys,
decision-package), batch23 (beachtoys-apply, confirmation-vtable,
b22-mapping, warnings-p3), dan hitung ulang ledger × klaim
`DT_TEST` di HEAD ini (regex persis `tools/gen_includes.py`,
parse read-only). Label TERAMATI / INFERENSI / BELUM TERBUKTI.
Usaha dalam slice worker.

**Batas jujur:** isi slice batch24 lain yang sedang jalan tidak
diketahui penulis; audit ini adalah keadaan di HEAD batch23.
Sebelum menugaskan item di bawah sebagai batch25+, koordinator
wajib cek diff batch24 agar tidak duplikasi — persis peringatan
yang sama di next-queue batch19.

## Angka HEAD ini (TERAMATI, hitung ulang)

237 file test, 296 grup, **16.112 case, 26.454 instans klaim,
18.236 baris ledger terklaim** (0 tak ter-resolve, 0 ambigu),
**29 belum terklaim** (27 fragmen `e843419@` 8B + `IdleThread` 4B
+ `RenderFrontendSkinEdit` 284B), verified tetap
**12.636/18.265 (69,18%)**, klaim belum-verified **5.600**,
plafon inventaris **18.236/18.265 (99,84%)**.

Perubahan sejak next-queue (18.235/30/5.599): tepat satu baris —
`HandleBeachToysStuff` tertutup batch23 (source teramati +
adapter `batch23/beach_toys`), persis jalur yang diramalkan
next-queue §37 + riset batch22. Konsentrasi pending tak berubah
material: RenderWare 1.523, Library/CRT 1.005, World/Streaming
489, Core/Math 422, Vehicle 311, Platform/Input 288, Audio 284,
Ped 245, HUD/UI 244. Case massal ≥10 tetap 254; 848 baris
pending hanya terklaim case massal (batch21: 831; selisih dari
split/perpindahan klaim batch20–23, bukan klaim baru).

RUN-PLAN-BATCH sudah basi lagi secara kecil (TERAMATI): §1 masih
16.078 case/295 grup/18.235/30/5.599 dan grup `batch23` belum
masuk urutan run mana pun; prosedur checkpoint belum menyebut
`--dry-run`/`--veto`/tier/exit 3 (batch20/22). B22 sudah
diperbarui batch23. Ini item host P0 terakhir yang murah.

## Vonis 12 item next-queue

| # | Item next-queue | Status di HEAD ini | Sisa |
|---|---|---|---|
| 1 | Inventaris + refresh RUN-PLAN | Selesai batch20, drift batch20–23 | Refresh kecil lagi (S1) |
| 2 | Keraskan inflasi library | Selesai batch20 (a sudah lama fail-closed; b 2 lubang ditutup; c klaim dipindah + bug slot ResetPlayback terfix) | Robustness kecil saja (S9) |
| 3 | Wave15 RW lemah | Hardening + tier L119/S134/S+72 batch21; label tier di apply batch22 | Fixture tier-L lanjutan (S4); keputusan tahan-L (Farhan) |
| 4 | `apply_verified.py` hardening | Selesai batch20 + tier batch22 | Veto lintas file (S2); keputusan veto-default (Farhan) |
| 5 | Spot-audit RW + massal | Selesai batch21 (tidak ada klaim tak-dipanggil di massal pending) | `nodename_pre_attach` 2 simbol (S8); split massal hanya bila crash run |
| 6 | Triase A2 HUD/Platform/RW | Dokumen selesai batch21 (761 simbol; 581 sudah punya varian belum-run) | Draft fixture §4 langkah 1–3 (S5/S7), sebagian tebakan pra-run |
| 7 | Split water/train-door | Selesai batch20 (7→39 case, 39 simbol) | — |
| 8 | Integrasi time-rand + GL | Header + penjaga build_apk selesai batch19; 0 case memakainya (TERAMATI grep) | Installer GOT + hash vertex + case diagnostik (S6), klaim gerbang perangkat |
| 9 | Fake-JNIEnv | Desain + draft + smoke host + 11 nama pendek terverifikasi batch21 | Adapter + inventaris global per TU (S6); pilihan fake-vs-ART gerbang D1/D2 |
| 10 | Paket keputusan 30 + hash | Paket selesai batch22; Beach tertutup batch23 di luar paket | 4 keputusan Farhan, angka paket basi 30→29 (S1) |
| 11 | Host ASan/UBSan | Subset 106 selesai batch22 (0 bug memori baru); vtable ConfirmationScreen terfix batch23 | Run penuh 1.313 konfigurasi §5 batch22 (S3) |
| 12 | Warning kosmetik P3 | class-memaccess/ignored-qualifiers/cast-function-type 0 batch23; strict-aliasing sisa 13 baris terpetakan batch19 | `png_error` noreturn L12/L19 (S10); bit_cast subset (kosmetik) |

Kesimpulan besar (INFERENSI kuat): antrean next-queue pada
dasarnya **habis sebagai pekerjaan adapter/hardening bernilai
tinggi**. Yang tersisa tanpa perangkat adalah (a) satu refresh
run-plan, (b) satu run sanitizer penuh, (c) pengerasan bukti
tier-L dan split interpretabilitas, (d) infra fallback
(GL/JNI/time-rand) yang payoff-nya gerbang perangkat, dan
(e) kosmetik. Nilai marjinal host berikutnya jauh di bawah nilai
run perangkat pertama: 5.600 klaim pending tidak bergerak oleh
slice host mana pun di bawah.

## Yang benar-benar tersisa tanpa perangkat (urutan slice)

### S1. Refresh RUN-PLAN-BATCH + paket keputusan (P0, 1 slice)

Satu-satunya item yang sebaiknya selesai sebelum ADB pulih.
Perbarui §1 ke angka HEAD (16.112/296/18.236/29/5.600, plafon
99,84%), masukkan grup `batch23` (1 case `beach_toys`) ke urutan
pending eksplisit, catat split water 39 case di hitungan grupnya,
dan tulis prosedur checkpoint batch20/22: `--dry-run` dulu per
file + simpan stdout, baca `VETO-CANDIDATE`/exit 3, label tier
wave15 otomatis, `--veto` sesuai keputusan Farhan §4 paket.
Sekalian perbarui decision-package: 30→29 baris, opsi 1D
separuh selesai (Beach terklaim, reklasifikasi belum), opsi 3A
sudah terimplementasi (label), 3B masih bisa dipilih sebelum run
wave15. Murni dokumen; tanpa ini run pertama mengutip plafon
salah dan grup beach_toys bisa terlewat.

### S2. Veto lintas file di apply (P1, 1 slice)

Satu-satunya lubang apply yang diakui batch20/22: pass di file A
vs fail/crash di file B tidak terdeteksi; checkpoint run-plan
memproses banyak file per grup. Host: mode multi-file/agregator
yang mengumpulkan konflik pass-vs-nonpass lintas file sebelum
apply mana pun (dry-run gabungan + laporan veto yang sama),
uji fixture sintetis pola batch20. Nilai: mencegah kenaikan
konflik yang lolos karena pemotongan file — persis risiko
checkpoint pertama. Tidak mengubah CLI satu-file yang kompatibel.

### S3. ASan/UBSan run penuh 1.313 (P1, 1–2 slice, komputasi berat)

Subset batch22 (106 test, 77 jalan) menemukan 0 bug memori baru;
sisa 1.236 test BELUM TERBUKTI. Konfigurasi sudah ditentukan
batch22 §5 (`-fno-sanitize=vptr`, `detect_leaks=0`,
`detect_odr_violation=0`, build di `~/tmp-big`, link-run-hapus
per batch; ekstrapolasi link ±45–60 menit INFERENSI). Batch23
menutup sebab 29 gagal-link (vtable ConfirmationScreen kini
terdefinisi), jadi run penuh juga memverifikasi 26 test task-*
yang di batch23 baru INFERENSI ter-link, `test_init_overlay`
quirk `version_name` yang masih BELUM TERBUKTI di bawah
sanitizer, dan observasi terkontaminasi `test_birds`
global-buffer-overflow `TempVertexBuffer` (tree bergerak saat
itu). Ekspektasi jujur: mayoritas temuan artefak weak-stub + UB
formal setia-asli; payoff adalah kepastian tidak ada bug memori
laten di 92% suite yang belum tersentuh sanitizer.

### S4. Perkuat fixture tier-L wave15, subset terpilih (P1–P2, 1–2 slice)

119 entry L akan naik berlabel lemah bila lulus apa adanya
(keputusan 3A/3B Farhan menentukan ditahan atau tidak).
Usulan batch21 §Usulan terurut nilai/usaha: (1) seed chunk
stream-read valid 19 L — nilai terbesar, usaha+risiko crash
parse terbesar; (2) snapshot heap create ukuran diketahui
17+11 L — mulai tipe calloc/freelist-nol; (3) probe pool
CTxdStore sebagian 24 L; (4) snapshot globals engine — risiko
false-fail tertinggi, uji diagnostik tanpa klaim dulu;
(5) lookup-miss 5 L bergantung (3). Rekomendasi audit ini:
kerjakan (3)+(2-subset calloc) saja pra-run; (1)/(4) sesudah
diag s19 membuktikan akar RpWorldCreate, karena hardening
batch21 sendiri belum terbukti di perangkat dan menambah
fixture di atas fixture yang belum run memperbanyak sebab
false-fail yang tak terpisahkan. Trade-off dinyatakan apa
adanya: menunda (1) berarti 19 L naik lemah atau tertahan.

### S5. Split case massal A2 RW wave18 (P2, 1–2 slice, mekanis)

Langkah 1 a2 batch21 §4: pecah `rwstuff_vis` 40 + `rqtexdb` 32
(A2 never-pass) jadi per-simbol pola split water batch20, tanpa
ubah seed/orakel. Payoff interpretabilitas: satu crash tidak
memblokir 72 simbol dan hasil run bisa diatribusikan. Bukan
pengerasan bukti (spot-audit batch21: driver massal pending
memanggil tiap simbol; masalahnya konsentrasi vonis). Keluarga
A1 (wave19/22) jangan di-split membabi buta — rekomendasi
batch21 tetap: split lanjutan hanya bila run pertama crash di
case massal terbesar pending (`events_compute_simple`,
`w22_pipes_ctors`, `plugin_accessors`).

### S6. Infra fallback: GL installer + JNI adapter + time-rand diag (P2, 2–3 slice)

Semua host, semua payoff klaim gerbang perangkat:
(a) installer GOT GL fail-closed 148 slot + hash tertunda
vertex-attrib + case diagnostik tanpa klaim (batch19
gl-recorder-integrate §BELUM 1–3); (b) adapter fake-JNIEnv +
inventaris global methodID/receiver per TU untuk penyemaian
(batch21 fake-jnienv §4/§6) — hanya terpakai bila attach-di-fork
D1/D2 gugur atau untuk tabel RegisterNatives; (c) case
diagnostik time-rand tanpa klaim. Urutan di dalam S6: (c)
termurah, lalu (a), (b) terakhir karena paling bergantung hasil
D1/D2. Tidak ada klaim baru dari S6 sebelum bukti GOT/attach di
perangkat — gelembung verified, dilarang sejak infra-cd.

### S7. Draft seed A2 langkah 2–3 (P2–P3, 2–3 slice, risiko tebakan)

Pola global-bersama (ScriptParams, `_rxPipelineGlobalsOffset`,
`m_FileEntry` HUD) + seed satu lane (pool CCarCtrl 29, bytecode
script minimal, dictionary TXD ber-isi) dari a2 batch21 §4–5.
Audit ini menurunkannya di bawah S4–S6: dokumen asalnya sendiri
menyatakan menerapkan fix fixture sebelum hasil `_z`/`_w`/s19
adalah tebakan, dan 581/761 simbol A2 sudah punya varian
belum-run yang akan mendiskriminasi sebab. Bentuk yang masih
bernilai pra-run: draft patch terpisah per klaster (tidak
diterapkan), siap tempel sesudah hasil run — bukan integrasi
langsung ke adapter.

### S8. Sisa kecil terpetakan (P3, gabung 1 slice pengisi)

- `nodename_pre_attach` 2 simbol lemah (batch21 spot-audit):
  pola openEngine + `NodeNamePluginAttach` per sisi, atau
  ekspor `_ZL13gPluginOffset`; sampai itu kandidat tahan/label
  lemah di run pertama.
- Robustness library batch20: `jpegd_mem_mgr` return `c.pair`
  diabaikan (pair gagal sudah fail-closed, panggilan null
  sesudahnya crash sekunder menutupi sebab) — bail pola wave29.
- Label tier retroaktif 7 PluginAttach wave15 yang sudah
  verified sebelum batch22 — edit ledger terpisah, butuh bukti
  run-nya; keputusan koordinator, bukan apply.

### S9. UB formal dari sanitizer (P3, 1 slice)

`Script9Free.cpp` reference misaligned `Field<uint64>` offset
0x44/0x34 → `memcpy` dengan bukti byte-identical per situs;
`mpg123_copy_string` `memcpy(dst,nullptr,0)` guard null.
`IKChain` null-this adalah perilaku asli terdokumentasi —
jangan diubah, cukup suppression. Kosmetik/UB-formal; kerjakan
hanya bila S3 dijalankan dan ingin suite sanitizer bersih.

### S10. `png_error` noreturn L12/L19 (P3, 1 slice, bukan kosmetik)

Paket batch23 §4: stub test L12/L19 jadi throw pola L15/L16/L20,
sesuaikan CHECK sesudah error, terima perubahan codegen
(terbukti objek berubah), ctest penuh. Semantik asli memang
noreturn (longjmp) jadi ini hardening jujur + membungkam
maybe-uninitialized 2 — tapi mengubah codegen, jadi keputusan
integrator terpisah, bukan P3 nol-codegen. Di bawahnya lagi:
uji subset `__builtin_bit_cast` VehicleModelInfo 773/786
(batch19) — murni warning.

## Gerbang run / perangkat / keputusan (bukan antrean host)

1. **Run itu sendiri**: B0–B22 RUN-PLAN-BATCH atas 5.600 klaim
   pending; plafon rencana 18.236 bila semua lulus (bukan janji;
   B21 saja 159 klaim diekspektasikan deterministik gagal).
   Di dalamnya, bukti termahal per case: diag s19 → wave15
   (akar RpWorldCreate, 325 simbol), HUD `_z` 214, platform/save
   `_w` 101, `beach_toys` pertama kali, sisa wave19 83 case.
2. **Checkpoint apply pertama nyata**: hardening batch20/22 belum
   pernah jalan atas hasil perangkat; format menyimpang = abort
   exit 2 fail-closed, baca ERROR apa adanya.
3. **Wave26 GOT** (GL/time-rand): patch/mprotect/RELRO di fork
   child BELUM TERBUKTI; seluruh payoff klaim S6 menunggu ini.
4. **JNI D1/D2**: attach-di-fork + FindClass stub ART; hasilnya
   menentukan fake-JNIEnv dipakai atau arsip.
5. **Diskriminasi A2**: kandidat bug batch21 §3 (ItemData tail,
   AssignImage rectUVs, WorldOpen early-return, CreateTask
   static-vs-member, ptrLike save) — jangan fix source/adapter
   sebelum hasil `_z`/`_w`/s19 memisahkan deviasi nyata dari
   seeding; mask `_z`/fabrikasi world-globals wajib dicatat di
   notes bila simbol naik lewat jalur itu.
6. **Keputusan Farhan** (decision-package batch22, angka
   diperbarui S1): 1 reklasifikasi 29 (28 non-fungsi +
   RenderFrontendSkinEdit tetap di dalam pada opsi sempit),
   2 hash target `12527bfd…` vs `ab39a4ce…`, 3 tahan tier-L
   (label 3A sudah jalan; 3B masih terbuka pra-run), 4 veto
   jadi default/`--veto` wajib. Pekerjaan lanjutannya mekanis
   sesudah dipilih; tidak satu pun menaikkan verified tanpa run.

## Yang sengaja tidak masuk antrean

- Adapter baru F/C/D atau atas baris yang sudah terklaim —
  pool habis sejak next-queue; 29 sisa tidak punya adapter jujur
  (fragmen/IdleThread bukan fungsi, RenderFrontendSkinEdit
  crash `0x8` sebelum sink). Plafon hanya bergerak lewat
  keputusan reklasifikasi.
- Klaim dari GL/JNI/time-rand/fake sebelum bukti perangkat;
  pass fake = kontrak karangan, wajib notes eksplisit.
- "Fix" quirk setia-asli (EmuLighting OOB, stringop
  fixed-width, strict-aliasing reference-cast sisa 13 baris,
  IKChain null-this, padding garbage) — mengubah semantik/bukti.
- Split massal menyeluruh, variasi iter-2 wave15 (223 entry satu
  data point) membabi buta, dan seed A2 terintegrasi pra-run —
  semua menunggu sinyal run pertama agar usaha menunjuk klaster
  yang benar-benar gagal.
- Warning kelas yang sudah 0 (batch15–23) dan Rope
  never-defined — terpetakan, tanpa payoff bukti.

## Urutan slice yang disarankan

```
Pra-ADB (isi batch25 bila ADB masih mati):
  S1 run-plan+paket  →  S2 veto lintas file  →  S3 ASan penuh
  → S4 tier-L subset (CTxdStore + heap calloc)  →  S5 split wave18
  → S6c time-rand diag → S6a GL installer → S8 pengisi
  (S6b JNI adapter, S7 draft A2, S9/S10 hanya bila antrean di
   atas habis atau Farhan memilihnya)

Begitu ADB pulih: berhenti menambah host, jalankan S1-nya
rencana (diag s19 dulu), checkpoint dengan prosedur S1/S2,
lalu antrean berikutnya ditulis dari hasil run — bukan dari
dokumen ini.
```

Estimasi total sisa host bernilai: ±6–9 slice untuk S1–S6+S8,
sesudah itu antrean host praktis kosong dan satu-satunya
penggerak verified adalah perangkat + 4 keputusan Farhan.
