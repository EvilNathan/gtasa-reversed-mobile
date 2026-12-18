# AUDIT-BATCH — klaim batch1+batch2 (653 simbol), HEAD `33c6557`

Audit read-only atas `device-test/native/tests/test_batch_*.cpp` (9 file,
batch1) + `test_batch2_*.cpp` (7 file, batch2), `ledger/functions-arm64.csv`,
regex `DT_TEST` persis `tools/gen_includes.py`, dan `RUN-PLAN-BATCH.md`
(ditulis di HEAD `19e95df`). Konteks: cases total **15.744**, verified
**12.636/18.265 (69,18%)**, ADB offline — tidak ada build/run di audit ini.
Label: TERAMATI = hasil parse/hitung langsung; INFERENSI = penilaian;
BELUM TERBUKTI di §9.

## 1. Ringkasan (TERAMATI)

- Batch1+batch2: **366 case, 653 klaim, 653 unik, 275.292 byte** baris
  ledger terklaim. Batch1 187 case/347 klaim; batch2 179 case/306 klaim.
- **Duplikat antar file: 0.** Tidak ada string klaim yang muncul dua kali
  di dalam batch, dan 0 tumpang tindih dengan 16.979 klaim unik non-batch.
  Nama case batch 366 unik, 0 tabrakan dengan non-batch.
- Semua 653 klaim ter-resolve ke **tepat 1 baris ledger**, semuanya status
  `reversed` (belum verified), 0 klaim bare bernama duplikat di ledger
  (yang ditolak `gen_includes.py`), 0 klaim tak ter-resolve.
- **17 klaim qualified** `mangled@0xADDR`, semuanya keluarga
  `__cxx_global_array_dtor` (§4). Sisanya 636 bare.
- **Case tak-terlihat regex di batch: 0** (366 token `DT_TEST(` = 366
  ter-match regex). Global masih ada 4 case nyata tak-terlihat (§5).
- Plafon verified bila semua 366 case batch lulus: **13.289/18.265
  (72,76%)** = 12.636 + 653 (§8).
- Sisa belum terklaim **669** menurut hitungan nama-bare; koreksi audit:
  **633 baris** yang benar-benar belum terklaim per baris, selisihnya 36
  baris yang sudah terklaim qualified (§7).

## 2. Inventaris per file (TERAMATI)

| File | Grup filter | Case | Klaim | Byte terklaim | Qualified |
|---|---|---:|---:|---:|---:|
| test_batch_audio.cpp | batch_audio | 37 | 37 | 22.388 | 0 |
| test_batch_coremath.cpp | batch_coremath | 6 | 39 | 10.996 | 0 |
| test_batch_gameother.cpp | gameother | 10 | 35 | 6.252 | 15 |
| test_batch_library.cpp | batch | 11 | 57 | 21.948 | 0 |
| test_batch_platform.cpp | batch_platform | 31 | 31 | 6.904 | 0 |
| test_batch_renderware.cpp | renderware | 19 | 65 | 11.560 | 0 |
| test_batch_small.cpp | batch_small | 44 | 44 | 1.896 | 0 |
| test_batch_wepentveh.cpp | batch | 12 | 22 | 4.136 | 0 |
| test_batch_world.cpp | batchworld | 17 | 17 | 9.572 | 0 |
| test_batch2_audioweap.cpp | batch2 | 22 | 49 | 28.264 | 0 |
| test_batch2_coremath.cpp | batch2_coremath | 8 | 36 | 12.376 | 0 |
| test_batch2_gameplatform.cpp | batch2_gameplatform | 68 | 68 | 53.464 | 2 |
| test_batch2_library.cpp | batch2 | 7 | 41 | 24.192 | 0 |
| test_batch2_renderware.cpp | renderware | 12 | 49 | 26.840 | 0 |
| test_batch2_small.cpp | batch2_small | 22 | 22 | 12.032 | 0 |
| test_batch2_world.cpp | batch2world | 40 | 41 | 22.472 | 0 |

Klaim per subsystem: RenderWare 114, Library/CRT 98, Platform/Input 91,
Core/Math 75, Audio 63, World/Streaming 58, Game/Other 43, Models 20,
Entity/Physics 17, Vehicle 16, Collision 14, Weapons 12, Tasks 8,
HUD/UI 7, Ped 6, Events 5, FX 3, Animation 3. Tidak ada case batch
tanpa klaim. `native/cases.inc` yang ada sudah memuat 15.744 entri
(konsisten dengan parse ini; audit tidak menjalankan `gen_includes.py`).

Catatan kecil: header `test_batch2_audioweap.cpp` menulis "mengklaim 48
simbol (Audio 26, Entity/Physics 11, Vehicle 7, Weapons 5)" — jumlah
rinciannya 49 dan klaim aktualnya 49. Typo header, bukan selisih klaim.

## 3. Duplikat (TERAMATI)

- String klaim duplikat di dalam batch1+batch2: **0** (653 kemunculan =
  653 unik). Antar batch1↔batch2: 0. Batch↔non-batch: 0, baik per string
  maupun per baris ledger. Jadi tidak ada klaim batch yang "sudah
  terwakili" case lama; 653-nya semua kenaikan potensial baru.
- Pengecualian semantik, bukan duplikat: **11 pasang alias C1/C2 atau
  D1/D2 sealamat** diklaim dua-duanya (mis. `_ZN7CObjectC1Eib` +
  `_ZN7CObjectC2Eib` di 0x53BC64; EmuShader C1/C2 + D1/D2; OALBuffer
  C1/C2 ×2 + D1/D2; ES2Shader D1/D2; TextureDatabaseRuntime D1/D2;
  CShadowCamera D1/D2; CObject D1/D2). Itu 22 klaim atas 11 badan/alamat
  yang sama — dua baris ledger berbeda, keduanya sah naik bila case-nya
  lulus, tapi bukti A/B-nya satu badan yang sama. Total badan unik
  terklaim batch = 642 alamat untuk 653 baris.

## 4. Klaim qualified (TERAMATI)

17 dari 653, semuanya `__cxx_global_array_dtor[.N]@0xADDR`, status
`reversed`, subsystem Game/Other:

- `test_batch_gameother.cpp`: 15 klaim di 2 case (`bgo_gdtor_a` 8,
  `bgo_gdtor_b` 7).
- `test_batch2_gameplatform.cpp`: 2 klaim (`events_gdtor_friends`
  `@0x233CD4`, `events_gdtor_group` `.2@0x233E94`).

Semua 17 pasangan (mangled, alamat) cocok tepat 1 baris ledger, tidak ada
yang diklaim case lain. Jalur apply-nya utuh di kode saat ini:
`gen_includes.py` menerima qualified yang valid dan menolak duplikatnya,
`apply_verified.py` hanya menaikkan/membuat baris override berkunci
`mangled@0xADDR`, dan `tools/generate_ledger.py` sudah mencari kunci
qualified itu sebelum nama bare (baris `qkey`) — jadi kenaikan qualified
terpropagasi ke ledger sesudah regen. (Docstring `apply_verified.py`
yang bilang generator "must learn" sudah basi terhadap kodenya.)
Peringatan lama tetap berlaku: `coverage.py` mengunci nama bare, jadi 17
klaim ini tampil unknown di sana — bukan bukti gagal.

## 5. Case tak-terlihat regex tersisa (TERAMATI)

Di 16 file batch: **0** — semua 366 `DT_TEST` ter-match regex
`gen_includes.py`. Global (212 file, 15.744 case ter-match) masih ada
**4 case nyata tak-terlihat** + 2 token `DT_TEST` di dalam komentar
(`test_wave15_audio.cpp:6`, `test_wave20.cpp:134`, bukan case):

| Case | File | Penyebab | Klaim di dalamnya |
|---|---|---|---:|
| `lib/jpeg_huffman_dct_helpers` | test_lib_compress.cpp:647 | konkatenasi literal tanpa koma | 7 |
| `coremath8/wanted_crimes` | test_wave20.cpp:4587 | komentar di tengah daftar argumen | 5 |
| `skin_hanim/generic_matrix_blend` | test_wave20.cpp:25477 | konkatenasi literal | 1 |
| `wave77/w77_nv_texture` | test_wave77.cpp:1290 | konkatenasi literal | 1 |

Keempatnya tidak ada di `cases.inc`, jadi tidak pernah jalan sebagai
case. Tetapi **tidak ada plafon yang hilang**: ke-14 simbol di dalamnya
sudah terklaim terlihat oleh case lain (5 simbol wanted_crimes bahkan
sudah verified lewat `core15`; trio `jpeg_fdct_float`,
`jpeg_make_c_derived_tbl`, `NvCreateTextureFromHHDDSImage` kini diklaim
`batch2/case_batch2_trio`). Yang hilang hanya bukti A/B dari 4 case itu
sendiri, bukan klaimnya.

## 6. Grup filter baru + penyisipan ke B2–B9 RUN-PLAN-BATCH

12 grup filter yang benar-benar baru (belum ada di rencana), format
`grup(case/klaim-belum-verified)`; semua klaimnya belum verified, jadi
angka kedua = jumlah klaim:

| Grup | Case/klaim | Sumber |
|---|---:|---|
| renderware | 31/114 | batch_renderware 19 + batch2_renderware 12 |
| batch2 | 29/90 | batch2_audioweap 22 + batch2_library 7 |
| batch | 23/79 | batch_library 11 + batch_wepentveh 12 |
| batch2_gameplatform | 68/68 | batch2_gameplatform |
| batch_small | 44/44 | batch_small |
| batch2world | 40/41 | batch2_world |
| batch_coremath | 6/39 | batch_coremath |
| batch_audio | 37/37 | batch_audio |
| batch2_coremath | 8/36 | batch2_coremath |
| batch_platform | 31/31 | batch_platform |
| batch2_small | 22/22 | batch2_small |
| batchworld | 17/17 | batchworld |

Ditambah satu grup lama yang berubah ukuran: **`gameother` 5/8 → 15/43**
(batch_gameother menambah 10 case/35 klaim). Angka lama di rencana (B5,
`gameother(5/8)`) basi — summary run akan menunjukkan `cases=15`, dan
menurut aturan §5 rencana itu terbaca "tidak tuntas" padahal benar.
Grup ini disisipkan ulang menurut klaim belum-verified-nya (43), bukan
dibiarkan di posisi lama.

Penyisipan mengikuti aturan rencana §1/§6 (urut klaim belum-verified
menurun, 24 grup/batch, urutan relatif grup lama tidak diubah), dihitung
ulang penuh. Hasilnya urutan kecil menjadi **200 grup, 1.383 case**
(semula 188 grup, 1.017 case), dan 8 grup terakhir tumpah ke batch
tambahan **B9b** sebelum B10 medium:

- **B2** (24 grup, 422 case, 1.562 klaim belum-verified):
  `wave24(17/186) renderware(31/114) wave28(12/94) batch2(29/90)
  world_postfx(19/80) batch(23/79) w22pipes(5/75) wave29(11/73)
  w22rq(10/69) batch2_gameplatform(68/68) library1(13/64) wave34(11/53)
  w22pipe(8/53) wave27(12/51) lib2os(6/45) batch_small(44/44)
  w22vis(6/43) gameother(15/43) wave31(9/42) batch2world(40/41)
  wave32(7/40) wave35(9/39) batch_coremath(6/39) w22core(11/37)`
- **B3** (24 grup, 288 case, 497 klaim): `wave23(10/37) batch_audio(37/37)
  batch2_coremath(8/36) wave36(7/32) batch_platform(31/31) libjpegd(5/23)
  batch2_small(22/22) libnv(8/21) worldaudio06(5/21) fclass(10/20)
  wave30(7/19) libsrcbuf(4/19) weapon_ai(3/19) w22texdb(4/18)
  batchworld(17/17) wave33(14/16) hudui(4/16) wave41(15/15) wave51(15/15)
  wave99(8/15) models(19/13) wave44(12/12) wave52(12/12) wave40(11/11)`
- **B4** (24 grup, 176 case): `wave47 pedvehicle06 pedvehicle08 wave38
  wave46 wave53 wave98 pedvehicle07 wave106 wave39 wave43 wave50 wave60
  wave100 wave37 collision_misc pedvehicle wave45 wave48 wave54 wave55
  wave56 wave57 wave58`
- **B5** (24 grup, 192 case): `wave59 wave61–wave76 wave78–wave84`
- **B6** (24 grup, 149 case): `wave85–wave90 wave92 gameanim
  wave102 wave104 wave77 wave93 audio_w08 wave97 coremath_g06
  coremath_g09 pedvehicle10 entity_misc lib2war w22skin wave91 wave94
  wave95 wave96`
- **B7** (24 grup, 64 case): `coremath_g03 wave101 libpngread coremath8
  ai_small wave108 wave139 wave140 coremath_g02 wave111 wave105 wave107
  wave109 wave112 wave137 wave151 wave152 hudui06 platform9 fx10
  skin_hanim wave103 wave114 wave115`
- **B8** (24 grup, 48 case): `wave119 wave122–wave131 wave133 wave134
  wave136 wave138 wave141 wave150 wave153–wave159`
- **B9** (24 grup, 36 case): `wave160–wave171 audiohw hudui05 coremath10
  wave110 wave113 wave116–wave118 wave120 wave121 wave132 wave135`
- **B9b baru** (8 grup, 8 case): `wave142–wave149` (masing-masing 1/1)

Peringatan ukuran (INFERENSI): 9 dari 13 grup batch ber-case >20
(batch2_gameplatform 68, batch_small 44, batch2world 40, batch_audio 37,
renderware/batch_platform 31, batch2 29, batch 23, batch2_small 22),
jadi B2 membengkak 222 → 422 case dan B3 223 → 288 case — jauh di atas
definisi "grup kecil ≤20 case" rencana, walau aturan sisip §1 memang
mengarahkan grup baru ke B2–B9. Bila kalibrasi B1 menunjukkan B2 >±15
menit, pecah B2 di batas grup (rencana §6 mengizinkan): titik pecah
seimbang sesudah 10 grup pertama (`batch2_gameplatform`) = B2a 225
case/928 klaim, B2b 197 case/634 klaim.

Catatan filter: `renderware`, `batch`, dan `batch2` masing-masing
menggabungkan file batch1+batch2 dalam satu grup — filter loader hanya
cocok nama grup/case persis, jadi bagian batch1 dan batch2 grup itu
tidak bisa di-run terpisah kecuali per nama case. Itu tidak merugikan
hasil per case, tapi kegagalan setup khas batch2 di grup yang sama akan
muncul di run yang sama dengan case batch1-nya.

Total pending rencana sesudah penyisipan: 218 + 12 = **230 grup,
10.339 + 366 = 10.705 case** (belum termasuk `wave172(1/1)`, grup baru
non-batch sejak rencana ditulis, yang secara urutan masuk ujung B9b:
231 grup, 10.706 case).

## 7. Sisa belum terklaim 669 per subsystem/byte (TERAMATI + koreksi)

Angka 669 = baris ledger yang nama mangled-nya tidak ada di himpunan
klaim **bare** (17.596 klaim bare unik; 18.265 − 17.596 = 669). Hitungan
itu mengabaikan 36 klaim qualified, padahal 36 baris itu sudah terklaim
(17 batch + 19 wave30). Per baris ledger yang benar: **633 baris,
608.880 byte** belum terklaim dari case mana pun. Tabel dua-duanya:

| Subsystem | 669-method: baris | byte | Benar belum terklaim: baris | byte |
|---|---:|---:|---:|---:|
| Core/Math | 157 | 221.808 | 155 | 221.800 |
| World/Streaming | 129 | 107.188 | 127 | 107.180 |
| Library/CRT | 98 | 118.392 | 92 | 115.928 |
| RenderWare | 92 | 57.776 | 90 | 57.768 |
| Game/Other | 72 | 6.400 | 55 | 3.724 |
| Audio | 40 | 38.664 | 39 | 38.660 |
| Weapons | 24 | 29.232 | 22 | 29.224 |
| Entity/Physics | 16 | 9.352 | 16 | 9.352 |
| Platform/Input | 14 | 18.488 | 12 | 18.480 |
| Vehicle | 11 | 5.208 | 11 | 5.208 |
| Collision | 5 | 1.424 | 5 | 1.424 |
| Tasks | 4 | 16 | 3 | 12 |
| HUD/UI | 3 | 12 | 2 | 8 |
| Ped | 2 | 8 | 2 | 8 |
| FX | 2 | 104 | 2 | 104 |
| **Total** | **669** | **614.072** | **633** | **608.880** |

Semua 633 berstatus `reversed`. Delapan subsystem sudah nol sisa:
SaveLoad, Models, Mobile UI, Scripting, Animation, Events, Camera,
AI/Population. Konsentrasi sisa: Core/Math + World/Streaming +
Library/CRT + RenderWare = 464/633 baris (73%) dan 502.676/608.880 byte
(83%). Per ukuran: ≤16 byte 72 baris, 17–64: 44, 65–256: 119,
257–1.024: 208, 1.025–4.096: 165, >4.096: 25 baris (158.228 byte).
Terbesar: `CCamera::CamControl` 13.048 byte (Core/Math), `NVEventJNIInit`
8.912 (Library/CRT), `CCarCtrl::GenerateOneRandomCar` 7.656
(Platform/Input), `CPlayerInfo::Process` 7.420 (Core/Math). Di dalam 633
ada 15 baris `__cxx_global_array_dtor` bernama duplikat yang hanya bisa
diklaim qualified (pairAt), tidak bisa bare.

## 8. Plafon verified (TERAMATI sebagai aritmetika; lulusnya BELUM TERBUKTI)

- **Batch saja, semua 366 case lulus: 12.636 + 653 = 13.289/18.265
  (72,76%)**, naik 653 baris (642 alamat unik, §3). Tidak ada potongan
  duplikat/qualified: 653-nya semua baris `reversed` yang belum terklaim
  pihak lain, dan jalur qualified terpropagasi (§4).
- Konsentrasi risiko realisasi: 278 case mengklaim 1 simbol, tapi 88 case
  multi-klaim memegang 375/653 klaim; 32 case berklaim ≥5 memegang 208
  klaim (terbesar 11: `batch_coremath_ipl`, `brw2_texdb`). Satu case
  setup-gagal/crash menahan seluruh klaimnya sekaligus.
- Plafon seluruh inventaris saat ini (semua 15.744 case lulus):
  12.636 + 4.996 klaim belum-verified = **17.632/18.265 (96,53%)**;
  sisa 633 baris §7 tidak terjangkau case mana pun.

## 9. Risiko setup-gagal eksplisit paling mungkin (dari header batch)

Semua 16 header menyatakan pola yang sama: setup gagal eksplisit
(check false, bukan crash) bila fn orig bukan base+alamat ledger persis,
slot GOT sink/global hilang atau menunjuk storage selain yang di-seed,
global rev hilang, atau rentang global tumpang-tindih. Urutan
kemungkinan menurut audit (INFERENSI dari pengecualian/asimetri yang
header sendiri akui):

1. **Slot GOT sink sisi rev hilang / slot polos rev menunjuk storage
   orig** — paling mungkin. Badan rev yang ter-inline atau direct-call
   tidak punya slot GOT; header berulang kali membuat pengecualian untuk
   itu (batch_coremath: "slot rev hilang (badan rev inline/direct —
   kecuali pengecualian dinyatakan)"; batch_audio: asimetri slot;
   alias mangling beda panjang). Tabel slotnya besar dan bespoke per
   file (86 sink batch_coremath, 145 sink closure batch2_coremath) dan
   belum pernah jalan di perangkat: satu slot yang meleset menggagalkan
   setup seluruh case-nya, termasuk case multi-klaim §8.
2. **Global rev hilang / storage bersama-vs-terpisah salah asumsi** —
   global static TU (`rev__ZL...`), global anon-namespace yang
   "diasumsikan tunggal hasil globalisasi" (batch2_small), aturan
   globalize count==1 yang gagal untuk nama static ganda (contoh
   eksplisit COLMISSIONMARKER di batch_world), dan CurrRasterTarget rev
   yang punya dua storage vs satu di orig (batch2_renderware). Header
   mengakui beberapa global memang tidak terdefinisi di rev dan
   dinyatakan bersama orig — asumsi per global itu yang diuji setup.
3. **Callee rev hilang (khusus batch2)** — sudut direct-bl jalan-asli
   menambah syarat callee ada di kedua DSO dengan alamat persis dan slot
   GOT callee PLT menunjuk target yang dinyatakan (batch2_renderware,
   batch2_world, batch2_small). Callee rev yang ter-inline/stub/tidak
   ter-ekspor `rev_`-nya menggagalkan setup case pemanggilnya.
4. **Fn orig bukan base+alamat ledger** — kecil kemungkinannya selama
   lib perangkat adalah `ab39a4ce` yang diaudit semua header, tapi
   katastropik dan sistemik bila bukan: semua header menyatakan rincian
   slot/global di DSO terkunci `12527bfd` (docs/TARGET.md) BELUM
   TERBUKTI. Bila lib yang terpasang bukan ab39a4ce, kegagalannya massal
   di semua grup, bukan per case.
5. **Opcode trap D0 bukan `0xD4200020`** (batch_small, 18 case D0
   `brk #1`) — sudah dicek kompilasi NDK android26 -O2 saat file
   ditulis, jadi lebih kecil; tetap setup-gagal eksplisit bila build
   APK memakai flag/kompiler berbeda.

Di luar setup: header batch2_gameplatform mengakui banyak badan CCarCtrl
berstatus INFERENSI (steering gains, PickNextNode*, DealWithBend) —
skrip sensitifnya bisa fail A/B sungguhan; itu temuan perilaku, bukan
setup. Header batch2_library mencatat host test `test_lib_l32_openal`
segfault di HEAD untuk fix alcCaptureCloseDevice (hanya cek kompilasi
objek) — fix itu belum teruji host, apalagi perangkat.

## 10. BELUM TERBUKTI

- Belum ada satu pun dari 366 case batch yang dibangun/dijalankan di
  perangkat (semua header menyatakannya; ADB offline). Pass-rate,
  setup-fail rate §9, dan realisasi plafon 13.289 semuanya belum
  terukur — angka §8 aritmetika klaim, bukan janji kenaikan.
- Kesetaraan rincian slot/global/alamat terhadap target terkunci
  `12527bfd` belum terbukti; audit header berbasis `ab39a4ce`.
- Estimasi durasi B2/B3 hasil penyisipan (422/288 case) belum terukur;
  titik pecah B2a/B2b §6 usulan, menunggu kalibrasi run nyata.
- 4 case tak-terlihat regex §5 belum pernah jalan sebagai case; simbolnya
  terwakili case lain, tapi bukti A/B case itu sendiri tidak ada.
