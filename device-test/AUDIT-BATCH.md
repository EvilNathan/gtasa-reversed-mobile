# AUDIT-BATCH — klaim batch1–batch4 (1.121 simbol), HEAD `e5fcd87`

Audit read-only atas `device-test/native/tests/test_batch*.cpp` (30 file:
batch1 9 + batch2 7 + batch3 7 + batch4 7), `ledger/functions-arm64.csv`,
regex `DT_TEST` persis `tools/gen_includes.py`, dan `RUN-PLAN-BATCH.md`.
Ditulis di HEAD `33c6557` untuk batch1+2, **diperbarui di HEAD `e5fcd87`**
(batch4 library) untuk batch3+4; batch5 sedang dikerjakan worker paralel
dan belum masuk audit ini. Konteks: cases total **15.991**, verified
**12.636/18.265 (69,18%)**, ADB offline — tidak ada build/run di audit ini.
Label: TERAMATI = hasil parse/hitung langsung; INFERENSI = penilaian;
BELUM TERBUKTI di §10.

## 1. Ringkasan (TERAMATI)

- Batch1–batch4: **613 case, 1.121 klaim, 1.121 unik, 840.996 byte**
  baris ledger terklaim. Batch1 187 case/347 klaim; batch2 179/306;
  batch3 126/241 (gameplatform 17, renderware 53, world 39, coremath
  60, audioweap 48, library 23, small 1); batch4 121/227
  (gameplatform 8, renderware 24, world 66, coremath 77, audioweap
  29, library 19, small 4).
- **Duplikat antar file: 0.** Tidak ada string klaim yang muncul dua
  kali di dalam batch1–4, dan 0 tumpang tindih dengan klaim non-batch
  (18.100 klaim unik global). Nama case batch 613 unik.
- Semua 1.121 klaim ter-resolve ke **tepat 1 baris ledger**, semuanya
  status `reversed` (belum verified), 0 klaim bare bernama duplikat
  di ledger (yang ditolak `gen_includes.py`), 0 klaim tak ter-resolve.
- **29 klaim qualified** `mangled@0xADDR` di batch1–4 (§4): 25
  `__cxx_global_array_dtor` + 4 alias C1/C2 batch4 audioweap.
  Sisanya 1.092 bare. Batch3: 0 qualified; batch4: 12.
- **Case tak-terlihat regex di batch: 0** (613 token `DT_TEST(` = 613
  ter-match regex). Global masih ada 4 case nyata tak-terlihat (§5).
- Plafon verified bila semua 613 case batch lulus: **13.757/18.265
  (75,32%)** = 12.636 + 1.121 (§8). Plafon seluruh inventaris
  18.100 (99,10%); plafon run pending RUN-PLAN 17.876 (97,87%).
- Sisa benar-benar belum terklaim **165 baris/43.176 byte** per
  hitung ulang di HEAD ini (§7) — **tidak cocok** angka koordinator
  204 baris/49.612 byte (selisih 39 baris/6.436 byte); batch5
  dikerjakan atas sisa itu, jadi cakupan batch5 perlu dicek terhadap
  165 ini, bukan 204.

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
| test_batch3_audioweap.cpp | batch3 | 47 | 48 | — | 0 |
| test_batch3_coremath.cpp | batch3_coremath | 7 | 60 | — | 0 |
| test_batch3_gameplatform.cpp | batch3_gameplatform | 17 | 17 | — | 0 |
| test_batch3_library.cpp | batch3 | 6 | 23 | — | 0 |
| test_batch3_renderware.cpp | renderware | 9 | 53 | — | 0 |
| test_batch3_small.cpp | batch3_small | 1 | 1 | — | 0 |
| test_batch3_world.cpp | batch3world | 39 | 39 | — | 0 |
| test_batch4_audioweap.cpp | batch4 | 29 | 29 | — | 4 |
| test_batch4_coremath.cpp | batch4_coremath | 8 | 77 | — | 0 |
| test_batch4_gameplatform.cpp | batch4_gameplatform | 2 | 8 | — | 8 |
| test_batch4_library.cpp | batch4 | 5 | 19 | — | 0 |
| test_batch4_renderware.cpp | renderware | 7 | 24 | — | 0 |
| test_batch4_small.cpp | batch4_small | 4 | 4 | — | 0 |
| test_batch4_world.cpp | batch4world | 66 | 66 | — | 0 |

Klaim per subsystem batch1–4: Core/Math 212, RenderWare 191,
World/Streaming 163, Library/CRT 140, Platform/Input 99, Audio 96,
Game/Other 60, Weapons 34, Entity/Physics 32, Vehicle 23, Models 20,
Collision 15, Tasks 11, HUD/UI 7, Ped 6, Events 5, FX 4, Animation 3.
Batch3 per subsystem: Core/Math 60, RenderWare 53, World/Streaming
39, Library/CRT 23, Audio 19, Weapons 15, Entity/Physics 11,
Game/Other 9, Platform/Input 8, Vehicle 3, Collision 1 (281.392
byte). Batch4: Core/Math 77, World/Streaming 66, RenderWare 24,
Library/CRT 19, Audio 14, Game/Other 8, Weapons 7, Vehicle 4,
Entity/Physics 4, Tasks 3, FX 1 (284.312 byte). Tidak ada case batch
tanpa klaim. Parse global: 226 file, 15.991 case, 286 grup, 18.100
klaim unik, 0 klaim tak ter-resolve (audit tidak menjalankan
`gen_includes.py`).

Catatan kecil: header `test_batch2_audioweap.cpp` menulis "mengklaim 48
simbol (Audio 26, Entity/Physics 11, Vehicle 7, Weapons 5)" — jumlah
rinciannya 49 dan klaim aktualnya 49. Typo header, bukan selisih klaim.

## 3. Duplikat (TERAMATI)

- String klaim duplikat di dalam batch1–batch4: **0** (1.121
  kemunculan = 1.121 unik). Antar angkatan (1↔2↔3↔4): 0 — batch3 dan
  batch4 masing-masing 0 tumpang tindih string dengan seluruh sisa
  inventaris. Batch↔non-batch: 0, baik per string maupun per baris
  ledger. Jadi tidak ada klaim batch yang "sudah terwakili" case
  lama; 1.121-nya semua kenaikan potensial baru.
- Pengecualian semantik, bukan duplikat: **11 pasang alias C1/C2 atau
  D1/D2 sealamat** diklaim dua-duanya (mis. `_ZN7CObjectC1Eib` +
  `_ZN7CObjectC2Eib` di 0x53BC64; EmuShader C1/C2 + D1/D2; OALBuffer
  C1/C2 ×2 + D1/D2; ES2Shader D1/D2; TextureDatabaseRuntime D1/D2;
  CShadowCamera D1/D2; CObject D1/D2). Itu 22 klaim atas 11 badan/alamat
  yang sama — dua baris ledger berbeda, keduanya sah naik bila case-nya
  lulus, tapi bukti A/B-nya satu badan yang sama. (Angka 11 pasang/
  642 alamat untuk 653 baris itu cakupan batch1+2; batch4 audioweap
  menambah 2 pasang C1/C2 sealamat qualified, §4.)

## 4. Klaim qualified (TERAMATI)

29 dari 1.121 klaim batch1–4 qualified `mangled@0xADDR`, semuanya
status `reversed`:

- Batch1 `test_batch_gameother.cpp`: 15 `__cxx_global_array_dtor`
  di 2 case (`bgo_gdtor_a` 8, `bgo_gdtor_b` 7).
- Batch2 `test_batch2_gameplatform.cpp`: 2 gdtor
  (`events_gdtor_friends` `@0x233CD4`, `events_gdtor_group`
  `.2@0x233E94`).
- Batch3: **0 qualified** (241 klaim semuanya bare).
- Batch4 `test_batch4_gameplatform.cpp`: 8 gdtor di 2 case
  (`@0x232E84 @0x2333EC @0x239240 @0x239BCC @0x236ED8 @0x23755C
  @0x237F7C @0x238EB4`), badan rev baru L03/L05.
- Batch4 `test_batch4_audioweap.cpp`: 4 alias C1/C2 sealamat —
  `_ZN7CObjectC1Ev@0x53B828` + `C2Ev@0x53B828`,
  `_ZN11CProjectileC1Ei@0x54093C` + `C2Ei@0x54093C` (nama bare-nya
  duplikat di ledger, jadi wajib qualified).

Global ada 48 klaim qualified unik (29 batch + 19 wave30/jpeg).
Semua pasangan (mangled, alamat) cocok tepat 1 baris ledger, tidak
ada yang diklaim case lain. Jalur apply-nya utuh di kode saat ini:
`gen_includes.py` menerima qualified yang valid dan menolak duplikatnya,
`apply_verified.py` hanya menaikkan/membuat baris override berkunci
`mangled@0xADDR`, dan `tools/generate_ledger.py` sudah mencari kunci
qualified itu sebelum nama bare (baris `qkey`) — jadi kenaikan qualified
terpropagasi ke ledger sesudah regen. (Docstring `apply_verified.py`
yang bilang generator "must learn" sudah basi terhadap kodenya.)
Peringatan lama tetap berlaku: `coverage.py` mengunci nama bare, jadi
klaim qualified tampil unknown di sana — bukan bukti gagal. Dari 46
baris `__cxx_global_array_dtor*` di ledger, 38 sudah terklaim
qualified dan **8 masih belum terklaim** (§7).

## 5. Case tak-terlihat regex tersisa (TERAMATI)

Di 30 file batch: **0** — semua 613 `DT_TEST` ter-match regex
`gen_includes.py`. Global (226 file, 15.991 case ter-match, 15.995
token `DT_TEST(`) masih ada **4 case nyata tak-terlihat**:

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

## 6. Grup filter baru + penyisipan ke B2–B9b RUN-PLAN-BATCH

Grup filter batch1/2 (12 baru + `gameother` membengkak) sudah
disisipkan pada audit sebelumnya; batch3/4 menambah 10 grup baru dan
membengkakkan `renderware`. Format `grup(case/klaim-belum-verified)`;
semua klaim batch belum verified, jadi angka kedua = jumlah klaim:

| Grup | Case/klaim | Sumber |
|---|---:|---|
| renderware | 47/191 | batch 19 + batch2 12 + batch3 9 + batch4 7 |
| batch3 | 53/71 | batch3_audioweap 47 + batch3_library 6 |
| batch4world | 66/66 | batch4_world |
| batch3_coremath | 7/60 | batch3_coremath |
| batch4 | 34/48 | batch4_audioweap 29 + batch4_library 5 |
| batch3world | 39/39 | batch3_world |
| batch3_gameplatform | 17/17 | batch3_gameplatform |
| batch4_coremath | 8/77 | batch4_coremath |
| batch4_gameplatform | 2/8 | batch4_gameplatform |
| batch4_small | 4/4 | batch4_small |
| batch3_small | 1/1 | batch3_small |

(`batch4_coremath` 8/77 dan `batch3` 53/71 diurut menurut klaim,
bukan case, di tabel run.) Penyisipan mengikuti aturan rencana
§1/§6 (urut klaim belum-verified menurun, 24 grup/batch, urutan
relatif grup lama tidak diubah) dan sudah diterapkan di
RUN-PLAN-BATCH §6: urutan kecil menjadi **211 grup, 1.631 case,
3.276 klaim belum-verified** (semula 188 grup/1.017 case sebelum
batch; 200 grup/1.383 case sesudah batch1/2), B2 membengkak jadi
533 case/1.765 klaim dengan titik pecah B2a/B2b sesudah 12 grup
pertama, dan B9b kini 19 grup 1-case (termasuk `batch3_small` +
`wave172`). Total pending rencana: **241 grup, 10.953 case**,
plafon kenaikan 5.240 klaim → 17.876.

Catatan filter: `renderware` menggabungkan batch1+2+3+4 dalam satu
grup; `batch3`/`batch4` menggabungkan audioweap+library
seangkatan. Filter loader hanya cocok nama grup/case persis, jadi
bagian per angkatan/file tidak bisa di-run terpisah kecuali per
nama case. Itu tidak merugikan hasil per case, tapi kegagalan setup
khas satu angkatan (mis. BackendFuncs batch3/4, §9) akan muncul di
run yang sama dengan case angkatan lain grup itu.

## 7. Sisa belum terklaim (TERAMATI, HEAD `e5fcd87`)

18.265 baris ledger − 18.100 klaim unik ter-resolve = **165 baris,
43.176 byte** benar-benar belum terklaim case mana pun, semuanya
status `reversed`. Rekonsiliasi dari audit batch1/2: 633 − 241
(batch3) − 227 (batch4) = 165, persis. **Angka koordinator 204
baris/49.612 byte tidak cocok hitung ulang ini** (selisih 39
baris/6.436 byte); tidak ditemukan metode hitung di repo yang
menghasilkan 204 di HEAD ini, jadi batch5 yang dikerjakan atas
"sisa 204" perlu dicek cakupannya terhadap 165 ini sebelum
dianggap menutup sisa.

| Subsystem | Baris | Byte |
|---|---:|---:|
| Library/CRT | 50 | 37.484 |
| Game/Other | 38 | 288 |
| World/Streaming | 22 | 1.852 |
| Core/Math | 18 | 1.852 |
| RenderWare | 13 | 684 |
| Audio | 6 | 104 |
| Platform/Input | 4 | 16 |
| Vehicle | 4 | 112 |
| Collision | 4 | 664 |
| HUD/UI | 2 | 8 |
| Ped | 2 | 8 |
| Entity/Physics | 1 | 4 |
| FX | 1 | 100 |
| **Total** | **165** | **43.176** |

Komposisi khusus: 27 fragmen `e843419@` (216 byte, Game/Other),
8 baris `__cxx_global_array_dtor` duplikat yang hanya bisa diklaim
qualified (280 byte; 38 dari 46 baris gdtor sudah terklaim), 31
baris 4 byte (gate/trap). Per ukuran: ≤16 byte 66 baris, 17–64: 32,
65–256: 37, 257–1.024: 21, 1.025–4.096: 7, >4.096: 2. Terbesar
semuanya Library/CRT: `aluMixData` 7.108, `CalcSourceParams`
4.864, `MixSource` 3.580, `read_markers` 3.528,
`nvGetSystemCapabilities` 3.100 byte — sisa byte terkonsentrasi di
Library/CRT (37.484/43.176 = 87%), sisa baris di fragmen/gate
kecil. Sembilan subsystem sudah nol sisa: SaveLoad, Models, Mobile
UI, Scripting, Animation, Events, Camera, AI/Population, Weapons.

## 8. Plafon verified (TERAMATI sebagai aritmetika; lulusnya BELUM TERBUKTI)

- **Batch1–4 saja, semua 613 case lulus: 12.636 + 1.121 =
  13.757/18.265 (75,32%)**. Batch3+4 saja: +468 = 13.104 (71,75%).
  Tidak ada potongan duplikat/qualified: 1.121-nya semua baris
  `reversed` yang belum terklaim pihak lain, dan jalur qualified
  terpropagasi (§4).
- Konsentrasi risiko realisasi batch3/4: batch3 23 case multi-klaim
  memegang 138/241 klaim (terbesar 14/case); batch4 19 case
  multi-klaim memegang 125/227 (terbesar 14/case). Satu case
  setup-gagal/crash menahan seluruh klaimnya sekaligus — pola sama
  batch1/2 (88 case multi-klaim, 375/653 klaim).
- Plafon run pending RUN-PLAN (241 grup/10.953 case semua lulus):
  12.636 + 5.240 = **17.876/18.265 (97,87%)**.
- Plafon seluruh inventaris saat ini (semua 15.991 case lulus):
  12.636 + 5.464 klaim belum-verified = **18.100/18.265 (99,10%)**;
  sisa 165 baris §7 tidak terjangkau case mana pun.

## 9. Risiko setup-gagal eksplisit paling mungkin (dari header batch)

Semua 30 header batch1–4 menyatakan pola yang sama: setup gagal eksplisit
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
5. **BackendFuncs reorder batch4 (risiko silang angkatan)** —
   batch4 library membuktikan urutan DWARF BackendFuncs
   (OpenCapture di `Funcs+0x28`, dulu model rev `+0x10`, tanpa
   StopPlayback) dan mengubah badan rev-nya. Seeding capture di
   `test_batch3_library.cpp` sudah dipindah mengikuti: rev
   OpenCapture `0x28`/CloseCapture `0x30` (komentar "batch4 L32
   reorder" di file itu). Seeding batch2 library menanam ganda
   `0x10`+`0x28` (openCap) dan `0x18`+`0x30` (closeCap), jadi aman
   di kedua urutan. Yang masih rawan: case batch2/batch3 yang
   mengasumsikan slot lain BackendFuncs (Start/StopCapture,
   CaptureSamples, AvailableSamples, Lock/Unlock di
   `0x38`–`0x60` batch2) terhadap urutan DWARF baru, dan host test
   `test_lib_l32_openal` yang initializer fakeFuncs urutan lamanya
   tidak compile lagi (dicatat header batch4 library; di luar izin
   file batch4) — kegagalannya akan tampil sebagai fail/setup-gagal
   di grup `batch2`/`batch3`, bukan `batch4`.
6. **Global rev per sisi (batch3/4)** — pola §9.2 berlanjut dan
   membesar: batch3 coremath 267 sink closure, batch4 world
   men-seed nol + fixup global badan+closure kedua sisi dengan
   snapshot hash prefix global besar + prefix `0x1000` tiap
   fabrikasi `0x4000`, batch4 library snapshot global JNI/zlib
   per sisi. Asumsi storage bersama-vs-terpisah dan rentang
   tumpang-tindih per global tetap titik setup-gagal eksplisit
   paling mungkin sesudah slot GOT rev (§9.1), dan case
   multi-klaimnya besar (§8).
7. **D0 trap SIGTRAP batch4 small** — 4 klaim D0
   (`FxPrimBP_c` 0x43EA70, `CTaskSimple` 0x5D74FC,
   `CTaskComplexEnterCar` 0x5FD8E8, `CTaskSimpleGoTo` 0x6316D8)
   badan orig+rev satu instruksi `brk #1`, dipanggil di bawah
   handler SIGTRAP dengan syarat `si_addr` == alamat fn sisi itu,
   opcode kedua sisi `0xD4200020`, fabrikasi utuh sesudah trap,
   bentuk slot0/1 vtable per sisi. Sudah dicek kompilasi NDK
   android26 -O2 saat file ditulis (D0 rev semuanya `brk #1`,
   pure-virtual dedupe header kanonis), jadi lebih kecil; tetap
   setup-gagal eksplisit bila build APK memakai flag/kompiler
   berbeda, dan handler SIGTRAP yang tidak terpasang/tertelan
   runtime akan mengubah trap jadi crash case (fork-per-case
   menahan dampaknya ke case itu saja). Preseden batch_small
   18 case D0 sama.

Di luar setup: header batch2_gameplatform mengakui banyak badan CCarCtrl
berstatus INFERENSI (steering gains, PickNextNode*, DealWithBend) —
skrip sensitifnya bisa fail A/B sungguhan; itu temuan perilaku, bukan
setup. Header batch2_library mencatat host test `test_lib_l32_openal`
segfault di HEAD untuk fix alcCaptureCloseDevice (hanya cek kompilasi
objek) — fix itu belum teruji host, apalagi perangkat. Batch3/4
menambah jalur UNCHECKED yang dinyatakan headernya (mis. batch3
library: config GetConfigValue non-kosong, loop mix
thread_function; batch4 library: send_tree mode compat, guard
prev_length<2) — lulus case tidak membuktikan jalur itu.

## 10. BELUM TERBUKTI

- Belum ada satu pun dari 613 case batch1–4 yang dibangun/dijalankan
  di perangkat (semua header menyatakannya; ADB offline). Pass-rate,
  setup-fail rate §9, dan realisasi plafon 13.757 semuanya belum
  terukur — angka §8 aritmetika klaim, bukan janji kenaikan.
- Kesetaraan rincian slot/global/alamat terhadap target terkunci
  `12527bfd` belum terbukti; audit header berbasis `ab39a4ce`.
- Estimasi durasi B2/B3 hasil penyisipan (533/325 case) belum
  terukur; titik pecah B2a/B2b RUN-PLAN §6 usulan, menunggu
  kalibrasi run nyata.
- 4 case tak-terlihat regex §5 belum pernah jalan sebagai case;
  simbolnya terwakili case lain, tapi bukti A/B case itu sendiri
  tidak ada.
- Selisih sisa belum terklaim 165 (hitung ulang) vs 204
  (koordinator) belum terjelaskan; cakupan batch5 terhadap 165
  baris §7 belum diaudit di sini.
