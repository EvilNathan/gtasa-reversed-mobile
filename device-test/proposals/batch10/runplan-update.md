# RUN-PLAN-BATCH update batch6–batch9 — inventaris HEAD `7ede7ab`

Worker host, 2026-12-19. Tanpa perangkat/ADB, tanpa commit/push,
tanpa edit file bersama. Parse `DT_TEST` memakai pola regex persis
`device-test/tools/gen_includes.py` HEAD (separator komentar `//` +
konkatenasi string), klaim di-resolve ke baris
`ledger/functions-arm64.csv` (bare = tepat 1 baris; qualified
`mangled@0xADDR` = pasangan mangled+alamat). Semua angka TERAMATI
dari parse; pass-rate perangkat BELUM TERBUKTI, verified tetap
**12.636/18.265 (69,18%)**.

Koreksi premis: badan §1–§10 `RUN-PLAN-BATCH.md` memang masih
keadaan HEAD `d9fc4e2`, tetapi §11 (batch6–8, masuk di `5fa58a9`)
dan §12 (batch9, masuk di `a2fd7ef`) sudah ditempel di akhir.
Angka §12 terkonfirmasi persis oleh hitung ulang ini; satu angka
§11 salah (lihat B9c di §3 bawah). `AUDIT-BATCH.md` §11 juga
terkonfirmasi, tetapi belum punya §12 batch9.

## 1. Inventaris ulang HEAD `7ede7ab`

| | `d9fc4e2` (§1 lama) | `7ede7ab` sekarang | Δ |
|---|---|---|---|
| file test `native/tests/*.cpp` | 231 | **236** | +5 (batch6 1, batch7 1, batch8 2, batch9 1) |
| grup filter | 290 | **295** | +5 (`batch6 batch7 batch8_gate batch8 batch9`) |
| case | 16.036 | **16.077** | +41 = 37 batch6–9 + 4 yatim ter-parse |
| instans klaim (`symbols=`) | — | **26.446** | gen yang diharapkan: `cases=16077 symbols=26446 ledger=18265` |
| klaim unik (baris ledger) | 18.186 | **18.228** | +42, semua ter-resolve tepat 1 baris, 0 tak ter-resolve, 0 bare duplikat |
| klaim unik belum verified | 5.550 | **5.592** | +42 |
| klaim unik sudah verified | 12.636 | 12.636 | semua baris verified terklaim |
| belum terklaim | 79 baris | **37 baris / 728 byte** | −42 |
| plafon inventaris | 18.186 (99,57%) | **18.228/18.265 (99,80%)** | |
| pending rencana | 245 grup / 10.998 case / 5.326 klaim | **250 grup / 11.038 case / 5.368 klaim** | +5 grup, +40 case, +42 klaim |
| plafon pending | 17.962 (98,34%) | **18.004/18.265 (98,57%)** | |
| di luar cakupan | 45 grup | **45 grup / 5.039 case** | tak berubah jumlah grupnya |

APK terbangun di HEAD ini: `device-test/build/gtarev-test.apk`
**60.384.240 byte** (TERAMATI `ls -l`; commit `7ede7ab` mencatat
build penuh cases 16.077, 0 error link). Host suite
**1.313/1.313** (`11f1e1d`), bukan lagi 1.311/1.313.

Sisa 37 belum terklaim (728 byte): 27 fragmen `e843419@`
(216 byte), 7 `__cxx_global_array_dtor` duplikat tanpa badan rev
callable (152 byte: 128 + 6×4), `HandleBeachToysStuff` 72 byte,
`RenderFrontendSkinEdit` 284 byte, `IdleThread` 4 byte. Tidak ada
adapter rutin jujur tersisa atas 37 ini (sesuai §11/§12).

4 case yatim yang kini masuk `kCases` sesudah fix
`gen_includes.py` (`a2fd7ef`): klaimnya semua sudah terklaim case
lain, jadi klaim unik tak bertambah karenanya; yang berubah hanya
jumlah case grupnya:

- `lib/jpeg_huffman_dct_helpers` (+7 klaim, semua juga di
  `libjpegd`/`wave139`/`batch2`) — grup `lib` **di luar pending**,
  jadi pending hanya +3 case yatim, bukan +4.
- `coremath8/wanted_crimes` — `coremath8` 2→**3 case**, klaim
  belum-verified tetap 5 (4 klaimnya sudah verified via `core15`).
- `skin_hanim/generic_matrix_blend` — `skin_hanim` 2/2→**3/3**
  (klaimnya juga di `wave15`, jadi unik pending tak naik).
- `wave77/w77_nv_texture` — `wave77` 7/7→**8/8** (klaimnya juga
  di `batch2`).

Karena itu pending +40 case = 37 batch6–9 + 3 yatim grup pending,
dan klaim unik pending +42 persis klaim batch6–9. Di luar pending
masih ada 224 klaim belum-verified unik yang hanya terjangkau grup
non-pending (5.592 − 5.368) — plafon pending 18.004 bukan plafon
inventaris 18.228.

`test_batch*.cpp` batch1–9: **40 file, 695 case, 1.249 klaim**,
plafon batch1–9 saja 12.636 + 1.249 = **13.885 (76,02%)**.
Batch6–9 saja: 5 file, 37 case, 42 klaim → 12.678 (69,41%).

Fix source sejak `d9fc4e2` tidak menambah grup fix-only baru di
luar pending: OpenAL L37/L38 (`a34a7d9`) ter-cover `batch6` +
`libalc`/`library` B1, `L40AndMainService` (`54b569f`) ter-cover
`batch7`, AND bool `CAEAudioHardware::PlayTrack` (`5fa58a9`)
ter-cover `batch8_gate/b8_ae_play_track`, dan
`library/openal_efx_livecontext` fail-closed (`a2fd7ef`) ada di
grup `library` B1. Catatan lama §1 soal 27 file `source/` fix
batch5+host-triage yang belum diinventaris fix-only tetap berlaku
apa adanya.

## 2. Batch6–9: grup, case, klaim

| commit | file | grup (case/klaim belum-verified) |
|---|---|---|
| batch6 `a34a7d9` | `test_batch6_mixer.cpp` | `batch6(1/5)` — `case_batch6_mixer` memegang 5 klaim sekaligus (`aluMixData`/`CalcSourceParams`/`CalcNonAttnSourceParams`/`MixSource`/`opensl_callback`): all-or-nothing, 1 case gagal = 0/5 naik |
| batch7 `54b569f` | `test_batch7_sisa.cpp` | `batch7(5/6)` — ClumpCollisionStreamRead/CTempColModels::Shutdown/RxRenderStateVector/load_file/NVEventAppMain/MainLoopThreadFunc |
| batch8 `5fa58a9` | `test_batch8_gate.cpp` + `test_batch8_gdtor.cpp` | `batch8_gate(29/29)` 1 klaim/case (termasuk PlayTrack sesudah fix AND bool) + `batch8(1/1)` qualified `__cxx_global_array_dtor.42@0x2324E4` |
| batch9 `a2fd7ef` | `test_batch9_rasterfast.cpp` | `batch9(1/1)` — `b9_rasterfast`, `_rwOpenGLRasterRenderFast` |
| build `7ede7ab` | `build_apk.sh` + `gen_includes.py` | 0 case/klaim baru; APK 60.384.240 byte, cases 16.077 |

## 3. Penempatan di B0–B20

Aturan §1/§6 dipertahankan: grup baru masuk daftar kecil urut
klaim belum-verified menurun, di belakang grup lama berklaim sama,
urutan relatif grup lama tak berubah, batas 24 grup/batch,
grup sesudah titik sisip bergeser antar-batch. Hasilnya:

- **`batch8_gate(29/29)` → B3**, posisi 13/24, sesudah
  `batch_platform(31/31)`, sebelum `libjpegd(5/23)`.
- **`batch7(5/6)` → B7**, posisi 10/24, sesudah `w22skin(2/6)`
  (grup 6-klaim lama terakhir), sebelum `wave91(5/5)`.
- **`batch6(1/5)` → B7**, posisi 20/24, sesudah `ai_small(1/5)`
  (grup 5-klaim lama terakhir), sebelum `wave108(4/4)`.
- **`batch8(1/1)` + `batch9(1/1)` → B9c baru**, posisi 3–4/4,
  sesudah `batch3_small(1/1)` + `wave172(1/1)` yang tergeser dari
  B9b. Daftar kecil jadi 220 grup = 9×24 + 4, jadi **B9c berisi
  4 grup/4 case/4 klaim** — bukan 1 grup seperti tertulis di §11
  (koreksi; §11 juga belum menghitung batch9).
- B0, B1, B2, B10–B20 tak berubah isinya. `ai_small` tetap di B7
  (catatan smoke §5 tetap sah). 15 grup lama bergeser batch:
  `batch5_coremath` B3→B4, `wave100` B4→B5, `wave72` B5→B6,
  `wave93` B6→B7, `wave111`+`batch4_small`+`wave105` B7→B8,
  `wave129`+`wave130`+`wave131` B8→B9,
  `wave168`+`wave169`+`wave170` B9→B9b,
  `batch3_small`+`wave172` B9b→B9c.

Daftar kecil baru utuh (siap tempel menggantikan daftar B2–B9b
§6; format `nama(case/klaim-belum-verified)`, angka grup lama
sudah termasuk 3 case yatim):

- **B2** (24 grup, 537 case, 1.769 klaim): tak berubah.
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

Total kecil B2–B9c: **220 grup, 1.716 case, 3.405 klaim
belum-verified per-grup** (unik pending keseluruhan tetap 5.368;
selisihnya tumpang-tindih antar-grup, mis. klaim `skin_hanim`
juga di `wave15`). B1 6/83/345, medium B10–B14 18 grup/3.094
case, raksasa B15–B20 6 grup/6.145 case — ketiganya tak berubah.
Total B1–B20 = 250 grup/11.038 case (+4 run B0).

Catatan risiko khas batch6–9 untuk §6: `batch6` all-or-nothing
5 klaim/1 case; `batch8` klaim qualified — apply hanya menaikkan
baris `__cxx_global_array_dtor.42@0x2324E4`, verifikasi propagasi
di ledger sesudah regen (§8); `batch8_gate` menilai fix PlayTrack
di source, fail di `b8_ae_play_track` = regresi fix itu, bukan
adapter saja.

## 4. Daftar edit persis untuk koordinator ke `RUN-PLAN-BATCH.md`

Nomor baris = keadaan HEAD `7ede7ab` (604 baris).

1. **Judul/intro (baris 3–21)**: `diperbarui di HEAD d9fc4e2`
   → `diperbarui di HEAD 7ede7ab`; `1.207 klaim baru sejak
   wave172, 658 case` → `1.249 klaim batch1–9, 695 case`;
   kalimat `Batch6 sedang diport … grupnya belum masuk rencana
   ini` → batch6–9 (`a34a7d9`/`54b569f`/`5fa58a9`/`a2fd7ef`)
   sudah disisipkan ke B3/B7/B9c (§6), build fix `7ede7ab` APK
   60.384.240 byte; `1.311/1.313 … sisa l32/l47 sedang ditriase`
   → `1.313/1.313 (11f1e1d)`; `pada HEAD d9fc4e2` → `7ede7ab`.
2. **§1 inventaris (baris 31–50)**: ganti seluruh bullet dengan
   angka tabel §1 di atas: 236 file, 295 grup, 16.077 case,
   18.228 klaim unik, 5.592 belum verified, sisa 37 baris/728
   byte (27 fragmen 216 + 7 gdtor 152 + HandleBeachToys 72 +
   RenderFrontendSkinEdit 284 + IdleThread 4); hapus komposisi
   lama 79 baris (Calc/Mix/aluMix, NVEvent, load_file sudah
   terklaim batch6/7).
3. **§1 pending (baris 52–66)**: 245→**250 grup**, 10.998→
   **11.038 case**, 5.326→**5.368** (= 5.326 lama + 42 batch6–9),
   plafon 17.962 (98,34%)→**18.004 (98,57%)**, plafon batch1–5
   13.843→plafon batch1–9 **13.885 (76,02%)**, plafon inventaris
   18.186 (99,57%)→**18.228 (99,80%)**, sisa 79→37 baris; sebutan
   `245 grup ini`→250. Catatan fix-only 27 file tetap.
4. **§1 batch (baris 71–89)**: `batch1–5: 35 file, 658 case,
   1.207 klaim, B2–B9b` → `batch1–9: 40 file, 695 case, 1.249
   klaim, B2–B9c`; tambah grup baru `batch6 batch7 batch8_gate
   batch8 batch9` ke daftar grup batch; hapus kalimat `Batch6
   yang sedang diport belum masuk …` (baris 84–88), ganti dengan
   posisi sisip §3 di atas; tambah catatan 4 case yatim
   (`wave77` 8/8, `coremath8` 3/5, `skin_hanim` 3/3, `lib` di
   luar pending).
5. **§1 di luar cakupan (baris 90–93)**: tetap 45 grup; tambah
   `5.039 case` bila mau lengkap.
6. **§3.0 (baris 131)**: komentar `# batch1-5: 35 file; batch6
   tentatif` → `# batch1-9: 40 file`.
7. **§4 build (baris 184–188)**: `Di HEAD d9fc4e2 … cases=16036`
   → `Di HEAD 7ede7ab yang diharapkan cases=16077
   symbols=26446 ledger=18265, APK 60.384.240 byte`; hapus
   parenthetical `(atau batch6 sudah masuk — sisipkan grupnya
   dulu, §1)`.
8. **§6 heading kecil (baris 273–291)**: `B2–B9b … 215 grup,
   1.676 case, 3.362 klaim` → `B2–B9c … 220 grup, 1.716 case,
   3.405 klaim`; paragraf posisi sisip batch5 diganti/ditambah
   posisi sisip batch6–9 + 15 grup bergeser (§3); `B9b kini 23
   grup` → `B9b kini 24 grup, B9c 4 grup`. Titik pecah B2
   (B2a 306/1.157, B2b 231/612) tak berubah.
9. **§6 daftar B3–B9b (baris 301–361)**: ganti dengan daftar
   B3–B9c §3 di atas persis (B2 baris 293–300 tak berubah).
10. **§6 catatan sesudah daftar (baris 363–383)**: tambah catatan
    risiko batch6 all-or-nothing + `batch8` qualified + PlayTrack
    (§3 akhir); catatan batch5 tetap.
11. **§6 total (baris 412–415)**: `245 grup, 10.998 case …
    5.326 klaim → 17.962 … 16.036 case` → `250 grup, 11.038 case
    (+4 run B0), plafon 5.368 klaim → 18.004 … 16.077 case`.
12. **§8 checkpoint (baris 440)**: `sesudah B9b (kecil)` →
    `sesudah B9c (kecil)`.
13. **§8 commit (baris 485)**: `batch1-5` → `batch1-9`.
14. **§10 (baris 525–528)**: `batch1–5 (658 case/1.207 klaim)` →
    `batch1–9 (695 case/1.249 klaim)`; `Host suite 1.311/1.313
    (sisa l32/l47 ditriase)` → `1.313/1.313`.
15. **§11–§12 (baris 530–604)**: sesudah edit 1–14, kedua bagian
    ini redundan — hapus, atau pertahankan sebagai riwayat dengan
    koreksi `B9c 1 grup`→4 grup dan catatan build APK batch8/9
    kini selesai (60.384.240 byte di `7ede7ab`). Rekomendasi:
    hapus, riwayatnya ada di git log `5fa58a9`/`a2fd7ef`.
16. **`AUDIT-BATCH.md`** (di luar tugas edit RUN-PLAN, untuk
    koordinator): judul masih `batch1–batch5 … HEAD d9fc4e2`,
    §11 berhenti di batch8 — tambah §12 batch9 (1 case/1 klaim,
    sisa 37, plafon 18.228) + 4 case yatim, atau perbarui judul
    jadi batch1–9 HEAD `7ede7ab` (40 file/695 case/1.249 klaim,
    plafon 13.885).

Tidak berubah: §2 aturan main, §3 tunnel/foreground, §5 pola run
+ B0, B1, B2, B10–B20, §7, §9. ADB tetap offline — semua klaim
batch6–9 BELUM TERBUKTI sampai run perangkat.
