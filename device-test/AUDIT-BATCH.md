# AUDIT-BATCH — klaim batch1–batch9 (1.249 simbol) + batch10 host, HEAD `39a0939`

Audit read-only atas `device-test/native/tests/test_batch*.cpp` (35 file:
batch1 9 + batch2 7 + batch3 7 + batch4 7 + batch5 5),
`ledger/functions-arm64.csv`, regex `DT_TEST` persis
`tools/gen_includes.py`, dan `RUN-PLAN-BATCH.md`. Ditulis di HEAD
`33c6557` untuk batch1+2, diperbarui di HEAD `e5fcd87` (batch4
library) untuk batch3+4, **diperbarui lagi di HEAD `d9fc4e2`**
(host triage cluster 1) untuk batch5 + host suite, §11 untuk
batch6–batch8, dan **§12 di HEAD `39a0939`** untuk batch9 +
batch10 host (berdasarkan `proposals/batch10/*.md`). §1–§10 di
bawah adalah keadaan HEAD `d9fc4e2` apa adanya (batch1–5);
angka terkini ada di §11–§12. Konteks terkini: cases total
**16.077**, klaim unik **18.228**, sisa belum terklaim **37
baris**, verified tetap **12.636/18.265 (69,18%)**, ADB offline —
tidak ada run perangkat di audit ini. Label: TERAMATI = hasil
parse/hitung langsung; INFERENSI = penilaian; BELUM TERBUKTI
di §10/§12.

## 1. Ringkasan (TERAMATI)

- Batch1–batch5: **658 case, 1.207 klaim, 1.207 unik, 862.444 byte**
  baris ledger terklaim. Batch1 187 case/347 klaim; batch2 179/306;
  batch3 126/241 (gameplatform 17, renderware 53, world 39, coremath
  60, audioweap 48, library 23, small 1); batch4 121/227
  (gameplatform 8, renderware 24, world 66, coremath 77, audioweap
  29, library 19, small 4); batch5 **45 case/86 klaim/21.448 byte**
  (small 16 `f763ae6`, world 9 `ee3b273`, coremath 17 `ecbf800`,
  renderware 4 `ca98680`, library 40 `4d3c4d9`).
- **Duplikat antar file: 0.** Tidak ada string klaim yang muncul dua
  kali di dalam batch1–5, dan 0 tumpang tindih dengan klaim non-batch
  (**18.186 klaim unik global** = 18.100 batch4 + 86 batch5, persis).
  Nama case batch 658 unik.
- Semua 1.207 klaim ter-resolve ke **tepat 1 baris ledger**, semuanya
  status `reversed` (belum verified), 0 klaim bare bernama duplikat
  di ledger (yang ditolak `gen_includes.py`), 0 klaim tak ter-resolve.
- **29 klaim qualified** `mangled@0xADDR` di batch1–5 (§4): 25
  `__cxx_global_array_dtor` + 4 alias C1/C2 batch4 audioweap.
  Sisanya 1.178 bare. Batch3: 0 qualified; batch4: 12; batch5: 0.
- **Case tak-terlihat regex di batch: 0** (658 token `DT_TEST(` = 658
  ter-match regex). Global masih ada 4 case nyata tak-terlihat (§5).
- Plafon verified bila semua 658 case batch lulus: **13.843/18.265
  (75,79%)** = 12.636 + 1.207 (§8). Plafon seluruh inventaris
  18.186 (99,57%); plafon run pending RUN-PLAN 17.962 (98,34%).
- Sisa benar-benar belum terklaim **79 baris/21.728 byte** per
  hitung ulang di HEAD ini (§7) = 165 sisa batch4 − 86 klaim
  batch5, persis. Komposisi: 27 fragmen `e843419@`, 36
  gate/tail/skeleton, 8 `__cxx_global_array_dtor` duplikat,
  Calc/Mix/aluMix 4 + `opensl_callback` (sedang diport batch6),
  `NVEventAppMain`/`NVEventMainLoopThreadFunc`, `load_file`.
- **Host suite: 1.311/1.313 target hijau** (fakta koordinator;
  1.224 awal + 87 triase = 32 `4978909` + 12 cluster 4 `d9a51ac`
  + 20 cluster 3 `7249dac` + 12 cluster 2 `62f1b83` + 11 cluster 1
  `d9fc4e2`; sisa 2 target `l32`/`l47` sedang ditriase). Hijau
  host tidak menaikkan verified — verified tetap 12.636 dan wajib
  bukti A/B perangkat.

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
| test_batch5_small.cpp | batch5_small | 16 | 16 | 92 | 0 |
| test_batch5_world.cpp | batch5world | 9 | 9 | 1.248 | 0 |
| test_batch5_coremath.cpp | batch5_coremath | 6 | 17 | 1.848 | 0 |
| test_batch5_renderware.cpp | renderware | 4 | 4 | 444 | 0 |
| test_batch5_library.cpp | batch5 | 10 | 40 | 17.816 | 0 |

Klaim per subsystem batch1–5: Core/Math 229, RenderWare 195,
World/Streaming 171, Library/CRT 180, Platform/Input 102, Audio 98,
Game/Other 71, Weapons 34, Entity/Physics 32, Vehicle 23, Models 20,
Collision 15, Tasks 11, HUD/UI 7, Ped 6, Events 5, FX 5, Animation 3.
Batch5 per subsystem: Library/CRT 40, Core/Math 17, Game/Other 11,
World/Streaming 8, RenderWare 4, Platform/Input 3, Audio 2, FX 1.
Batch3 per subsystem: Core/Math 60, RenderWare 53, World/Streaming
39, Library/CRT 23, Audio 19, Weapons 15, Entity/Physics 11,
Game/Other 9, Platform/Input 8, Vehicle 3, Collision 1 (281.392
byte). Batch4: Core/Math 77, World/Streaming 66, RenderWare 24,
Library/CRT 19, Audio 14, Game/Other 8, Weapons 7, Vehicle 4,
Entity/Physics 4, Tasks 3, FX 1 (284.312 byte). Tidak ada case batch
tanpa klaim. Parse global: 231 file, 16.036 case, 290 grup, 18.186
klaim unik, 0 klaim tak ter-resolve (audit tidak menjalankan
`gen_includes.py`; angka cases 16.036 cocok cases ter-gen
koordinator).

Catatan kecil: header `test_batch2_audioweap.cpp` menulis "mengklaim 48
simbol (Audio 26, Entity/Physics 11, Vehicle 7, Weapons 5)" — jumlah
rinciannya 49 dan klaim aktualnya 49. Typo header, bukan selisih klaim.

## 3. Duplikat (TERAMATI)

- String klaim duplikat di dalam batch1–batch5: **0** (1.207
  kemunculan = 1.207 unik). Antar angkatan (1↔2↔3↔4↔5): 0 —
  batch3, batch4, dan batch5 masing-masing 0 tumpang tindih string
  dengan seluruh sisa inventaris (klaim unik global naik tepat
  18.100 → 18.186). Batch↔non-batch: 0, baik per string maupun per
  baris ledger. Jadi tidak ada klaim batch yang "sudah terwakili"
  case lama; 1.207-nya semua kenaikan potensial baru.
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

29 dari 1.207 klaim batch1–5 qualified `mangled@0xADDR`, semuanya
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
- Batch5: **0 qualified** (86 klaim semuanya bare, masing-masing
  tepat 1 baris ledger).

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

Di 35 file batch: **0** — semua 658 `DT_TEST` ter-match regex
`gen_includes.py`. Global (231 file, 16.036 case ter-match, 16.040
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

Grup filter batch1/2 (12 baru + `gameother` membengkak) disisipkan
pada audit sebelumnya; batch3/4 menambah 10 grup baru, batch5
menambah 4 grup baru dan membengkakkan `renderware`. Format
`grup(case/klaim-belum-verified)`; semua klaim batch belum
verified, jadi angka kedua = jumlah klaim:

| Grup | Case/klaim | Sumber |
|---|---:|---|
| renderware | 51/195 | batch 19 + batch2 12 + batch3 9 + batch4 7 + batch5 4 |
| batch3 | 53/71 | batch3_audioweap 47 + batch3_library 6 |
| batch4world | 66/66 | batch4_world |
| batch3_coremath | 7/60 | batch3_coremath |
| batch4 | 34/48 | batch4_audioweap 29 + batch4_library 5 |
| batch5 | 10/40 | batch5_library |
| batch3world | 39/39 | batch3_world |
| batch3_gameplatform | 17/17 | batch3_gameplatform |
| batch5_coremath | 6/17 | batch5_coremath |
| batch5_small | 16/16 | batch5_small |
| batch4_coremath | 8/77 | batch4_coremath |
| batch5world | 9/9 | batch5_world |
| batch4_gameplatform | 2/8 | batch4_gameplatform |
| batch4_small | 4/4 | batch4_small |
| batch3_small | 1/1 | batch3_small |

Penyisipan mengikuti aturan rencana §1/§6 (urut klaim
belum-verified menurun, 24 grup/batch, urutan relatif grup lama
tidak diubah, grup baru sesudah grup lama berklaim sama) dan sudah
diterapkan di RUN-PLAN-BATCH §6: `batch5(10/40)` masuk B3 sesudah
`wave32(7/40)`, `batch5_coremath(6/17)` di akhir B3 sesudah
`batch3_gameplatform(17/17)`, `batch5_small(16/16)` di B4 sesudah
`hudui(4/16)`, `batch5world(9/9)` di B5 sesudah `pedvehicle(2/9)`,
4 case renderware batch5 ikut `renderware(51/195)` di depan B2;
grup sesudah titik sisip bergeser antar-batch mengikuti batas 24.
Urutan kecil menjadi **215 grup, 1.676 case, 3.362 klaim
belum-verified** (211 grup/1.631 case/3.276 klaim sesudah
batch1–4), B2 menjadi 537 case/1.769 klaim dengan titik pecah
B2a 306/1.157 + B2b 231/612 sesudah 12 grup pertama, B3 323/681,
B4 237/278, B5 178/196, dan B9b kini 23 grup/24 case. Total
pending rencana: **245 grup, 10.998 case**, plafon kenaikan
5.326 klaim → 17.962.

Catatan filter: `renderware` menggabungkan batch1+2+3+4+5 dalam
satu grup; `batch3`/`batch4` menggabungkan audioweap+library
seangkatan, sedangkan batch5 library berdiri sendiri sebagai
`batch5`. Filter loader hanya cocok nama grup/case persis, jadi
bagian per angkatan/file tidak bisa di-run terpisah kecuali per
nama case. Itu tidak merugikan hasil per case, tapi kegagalan
setup khas satu angkatan (mis. BackendFuncs batch3/4/5, §9) akan
muncul di run yang sama dengan case angkatan lain grup itu.

## 7. Sisa belum terklaim (TERAMATI, HEAD `d9fc4e2`)

18.265 baris ledger − 18.186 klaim unik ter-resolve = **79 baris,
21.728 byte** benar-benar belum terklaim case mana pun, semuanya
status `reversed`. Rekonsiliasi dari audit batch1–4: 165 − 86
(batch5) = 79, persis (angka koordinator lama 204 baris tidak
pernah cocok hitung ulang; batch5 ternyata dikerjakan atas 165
yang benar, terbukti dari selisihnya yang persis 86).

| Subsystem | Baris | Byte |
|---|---:|---:|
| Library/CRT | 10 | 19.668 |
| Game/Other | 27 | 216 |
| World/Streaming | 14 | 704 |
| RenderWare | 9 | 240 |
| Vehicle | 4 | 112 |
| Collision | 4 | 664 |
| Audio | 4 | 96 |
| HUD/UI | 2 | 8 |
| Ped | 2 | 8 |
| Platform/Input | 1 | 4 |
| Core/Math | 1 | 4 |
| Entity/Physics | 1 | 4 |
| **Total** | **79** | **21.728** |

Komposisi persis (kategori saling lepas, jumlah = 79):

- **27 fragmen `e843419@`** (216 byte, Game/Other, masing-masing
  8 byte) — bukan badan fungsi utuh yang bisa di-A/B jujur.
- **36 gate/tail/skeleton** (1.820 byte; World/Streaming 14,
  RenderWare 9, Collision 4, Audio 4, Vehicle 3, Core/Math 1,
  Entity/Physics 1) — ditolak berulang di header batch tanpa
  alasan baru: forwarding/tail PLT, dispatcher, gate dua flag,
  `IdleThread` 4 byte `b .` tak pernah kembali, `CObject::
  CreateRwObject` tail PLT, `CPlayerSkin::RenderFrontendSkinEdit`
  284 byte yang selalu deref `[0x8]`, dst. Terbesar di kelompok
  ini `CTempColModels::Shutdown` 332 byte.
- **8 baris `__cxx_global_array_dtor` duplikat** (280 byte; 2×128
  Library/CRT + 6×4) yang hanya bisa diklaim qualified — 38 dari
  46 baris gdtor sudah terklaim (§4).
- **Calc/Mix/aluMix 4 + `opensl_callback`** (17.532 byte,
  Library/CRT): `aluMixData` 7.108, `CalcSourceParams` 4.864,
  `MixSource` 3.580, `CalcNonAttnSourceParams` 1.792,
  `opensl_callback` 188 — **sedang diport batch6** (fakta
  koordinator; header batch5 library menolaknya karena badan rev
  L38 model karangan/signature beda, fabrikasi state penuh belum
  ada tanpa port mixer). Ini 81% byte sisa.
- **`NVEventAppMain` 1.472 + `NVEventMainLoopThreadFunc` 88**
  (1.560 byte, Library/CRT) — loop utama, keluar hanya lewat
  antrean QUIT + callee sebagian UNCHECKED (header batch5).
- **`load_file`** 320 byte (Library/CRT) — state global NvFOpen
  fabrikasi penuh belum terbukti, argumen direct-bl tanpa GOT
  tidak teramati sink (header batch5).

Per ukuran: 4 byte 14 baris, 5–16: 33, 17–64: 17, 65–256: 6,
257–1.024: 4, 1.025–4.096: 3, >4.096: 2. Sisa byte terkonsentrasi
di Library/CRT (19.668/21.728 = 91%), sisa baris di fragmen/gate
kecil. Sembilan subsystem tetap nol sisa: SaveLoad, Models,
Mobile UI, Scripting, Animation, Events, Camera, AI/Population,
Weapons.

## 8. Plafon verified (TERAMATI sebagai aritmetika; lulusnya BELUM TERBUKTI)

- **Batch1–5 saja, semua 658 case lulus: 12.636 + 1.207 =
  13.843/18.265 (75,79%)**. Batch5 saja: +86 = 12.722 (69,65%).
  Tidak ada potongan duplikat/qualified: 1.207-nya semua baris
  `reversed` yang belum terklaim pihak lain, dan jalur qualified
  terpropagasi (§4).
- Konsentrasi risiko realisasi batch5: 12 case multi-klaim
  memegang 53/86 klaim (library 8 case/38 klaim, terbesar
  `case_batch5_osnv` 12 klaim; coremath 4 case/15 klaim, terbesar
  5/case); 33 case lain 1 klaim/case. Satu case setup-gagal/crash
  library menahan sampai 12 klaim sekaligus — pola sama batch1–4
  (batch3 23 case multi-klaim 138/241; batch4 19 case 125/227).
- Plafon run pending RUN-PLAN (245 grup/10.998 case semua lulus):
  12.636 + 5.326 = **17.962/18.265 (98,34%)**. Catatan: fix
  source batch5 + host triage sejak `e5fcd87` belum diinventaris
  ulang sebagai grup fix-only baru, jadi plafon ini = plafon
  rencana batch1–4 (17.876) + 86 batch5; grup lama di luar
  pending yang menyentuh TU ter-fix hanya menambah nilai regresi
  (dan klaim belum-verified-nya, bila ada, belum terhitung).
- Plafon seluruh inventaris saat ini (semua 16.036 case lulus):
  12.636 + 5.550 klaim belum-verified = **18.186/18.265
  (99,57%)**; sisa 79 baris §7 tidak terjangkau case mana pun.
  Bila batch6 mengklaim Calc/Mix/aluMix 4 + `opensl_callback`
  tanpa tumpang tindih, plafon inventaris naik ke 18.191 dan sisa
  turun ke 74 baris — belum terjadi di HEAD ini.

## 9. Risiko setup-gagal eksplisit paling mungkin (dari header batch)

Semua 35 header batch1–5 menyatakan pola yang sama: setup gagal eksplisit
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

8. **Oracle trap/fault batch5 (D0/SIGTRAP/SIGSEGV)** — pola §9.7
   membesar dan berubah bentuk: 7 D0 `brk #1` di
   `test_batch5_small.cpp` (CHID/CHIDJoystick/CHIDKeyboard/
   CWidgetList/CAEAudioChannel/CAEStreamingDecoder/
   CBugstarInterface, opcode kedua sisi wajib `0xD4200020`,
   `si_addr` == alamat fn, bentuk vtable slot D2/D0/pure per
   sisi), D0 RQTexture + jalur `brk` sesudah OS_DebugBreak di
   RQ_CheckError + jalur trap rqBuildShader di
   `test_batch5_renderware.cpp`, dan OS_DebugBreak di
   `test_batch5_library.cpp` — semuanya bergantung handler
   SIGTRAP/siglongjmp terpasang dan `si_addr` di dalam badan
   klaim. Ditambah oracle **SIGSEGV** `textureCompare`: badan
   terlipat kedua sisi wajib fault `si_addr=0x8` (a=nullptr → 0,
   a=0x1000 → 0x1000 membedakan urutan baca), hasil fix source
   menghapus deviasi `staticOffsets` yang bisa di-assign.
   Kegagalan khasnya: build APK dengan flag/kompiler berbeda
   membuat D0 rev bukan bare `brk #1` atau badan textureCompare
   tidak terlipat sama (setup-gagal eksplisit/fail), handler
   SIGTRAP/SIGSEGV tertelan runtime mengubah trap/fault jadi
   crash case (fork-per-case menahan ke case itu; klaimnya tidak
   naik), dan kasus unchecked yang dinyatakan header (b invalid
   dengan a valid — urutan baca rev hasil jadwal clang bisa
   memberi alamat fault beda) tidak dibuktikan case ini.
9. **BackendFuncs + model backend batch5 library** — kelanjutan
   §9.5: case alc (`alc_cleanup`/`alc_deinit`/`ReleaseContext`/
   `VerifyContext`) memfabrikasi device/context list layout DWARF
   dengan callback Funcs Lock/Unlock perekam, dan header
   mengakui divergensi model Backend rev pointer `0x20` vs orig
   inline `0x90` (ukuran memset backend dinormalisasi oracle,
   snapshot hanya `0x20` pertama). Fix source batch5 menyentuh
   L32Alc/L37AlBackends; bila urutan/offset Funcs atau layout
   backend di perangkat beda dari model DWARF `ab39a4ce`, case
   alc gagal setup/fail — dan karena `batch5` satu grup, 38/40
   klaim grup itu ikut tertahan di run yang sama (hasil per case
   tetap terpisah). Jalur UNCHECKED terkait: shortcut null-check
   rev nvGetSystemCapabilities (string GL/file skrip non-null
   semua).
10. **GzStream DWARF batch5 library** — case gz
    (`check_header`/`destroy`) berdiri di atas fix source
    L47Zlib: layout GzStream DWARF `0xb8` (dulu model karangan),
    `check_header` port get_byte fread `0x4000`, `destroy` port
    (dulu delegasi gzclose), fabrikasi gz_stream + FILE* palsu,
    GOT fread/ferror/__errno/free/fclose/deflateEnd/inflateEnd
    direkam; host `test_lib_l47_zlib` OK menurut header. Risiko
    perangkatnya: offset field GzStream/FILE yang meleset dari
    DWARF, atau perilaku fread/errno Bionic beda dari perekam,
    menggagalkan setup/fail 2 klaim itu; dan host hijau tidak
    membuktikan A/B perangkat. Serupa: jpeg batch5 membandingkan
    hash byte hasil compress — header menyatakan bila encoder
    float beda ULP antar DSO, hash akan menunjukkan (tidak
    diklaim byte-identik di muka), jadi fail jpeg bisa jadi
    divergensi float nyata, bukan setup.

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

- Belum ada satu pun dari 658 case batch1–5 yang dibangun/
  dijalankan di perangkat (semua header menyatakannya; ADB
  offline). Pass-rate, setup-fail rate §9 (termasuk oracle
  SIGTRAP/SIGSEGV, BackendFuncs, GzStream DWARF batch5), dan
  realisasi plafon 13.843 semuanya belum terukur — angka §8
  aritmetika klaim, bukan janji kenaikan.
- Kesetaraan rincian slot/global/alamat terhadap target terkunci
  `12527bfd` belum terbukti; audit header berbasis `ab39a4ce`.
- Estimasi durasi B2/B3 hasil penyisipan batch5 (537/323 case)
  belum terukur; titik pecah B2a/B2b RUN-PLAN §6 usulan, menunggu
  kalibrasi run nyata.
- 4 case tak-terlihat regex §5 belum pernah jalan sebagai case;
  simbolnya terwakili case lain, tapi bukti A/B case itu sendiri
  tidak ada.
- Host suite 1.311/1.313 hijau adalah fakta koordinator di HEAD
  ini (audit tidak menjalankan ulang suite-nya); sisa 2 target
  `l32`/`l47` sedang ditriase dan hasilnya belum masuk dokumen
  ini. Hijau host tidak menaikkan verified (tetap 12.636) dan
  tidak membuktikan pass-rate perangkat.
- Batch6 (port Calc/Mix/aluMix 4 + `opensl_callback`) belum
  ter-commit di HEAD ini; klaim/grup/case-nya belum diaudit dan
  belum disisipkan ke RUN-PLAN — inventaris ulang wajib sebelum
  build bila sudah masuk. Sisa 79 baris §7 adalah keadaan HEAD
  `d9fc4e2`, bukan sesudah batch6.
- Fix source batch5 + host triage sejak `e5fcd87` (27 file
  `source/`) belum diinventaris ulang sebagai grup fix-only di
  luar 245 grup pending; plafon pending 17.962 karenanya plafon
  rencana lama + batch5, bukan hasil inventaris fix-only baru.

## 11. Pembaruan batch6–batch8 (2026-12-18 23:40 WIB)

Batch6 `a34a7d9` +5 klaim, batch7 `54b569f` +6 klaim, batch8
gelombang ini +30 klaim (29 `batch8_gate` + 1 qualified gdtor
`batch8`), 0 duplikat antar-batch maupun dengan inventaris lama
(parse ulang: klaim unik 18.186 → 18.197 → **18.227**, tiap
klaim tepat 1 baris ledger `reversed`). Batch1–8: **39 file,
694 case, 1.248 klaim**; plafon batch1–8 **13.884 (76,01%)**,
plafon inventaris **18.227/18.265 (99,79%)**, sisa belum
terklaim **38 baris** (27 fragmen `e843419@`, 7 gdtor duplikat,
2 parsial, 2 mustahil — rincian RUN-PLAN-BATCH §11). Host suite
1.313/1.313 (`11f1e1d`); fix source batch8: AND bool
`CAEAudioHardware::PlayTrack` (inline asm, disasm arm64 host
TERAMATI `and w8,w5,#1`/`and w9,w6,#1`, test host
`test_ae_audio_hardware` hijau). Verified tetap **12.636** —
tidak ada run perangkat gelombang ini (ADB proxy closed),
semua klaim batch6–8 BELUM TERBUKTI.

## 12. Pembaruan batch9 + batch10 host (2026-12-19, HEAD `39a0939`)

Berdasarkan `proposals/batch10/*.md` (8 dokumen: `runplan-update`,
`unclaimed37`, `host-suite`, `hostfix-killthreats`, `hostfix-l29`,
`apply-verified-audit`, `proposals-audit`, `unintegrated17`),
semuanya kerja host dengan ADB offline. Verified tetap
**12.636/18.265 (69,18%)** — tidak ada run perangkat, semua klaim
batch9 BELUM TERBUKTI, hijau host bukan verified.

### Batch9 (`a2fd7ef`) + build (`7ede7ab`)

- Batch9: 1 file (`test_batch9_rasterfast.cpp`), grup
  `batch9(1/1)`, case `b9_rasterfast` mengklaim
  `_rwOpenGLRasterRenderFast` @0x2423DC — 1 baris terakhir yang
  masih bisa di-adapter jujur dari sisa 38 sesudah batch8
  (pola fixture sprite batch2, konstanta scaled=0/opaque=1
  dibedakan teramati). Batch1–9 total: **40 file, 695 case,
  1.249 klaim**; plafon batch1–9 **13.885 (76,02%)**, batch6–9
  saja 5 file/37 case/42 klaim → 12.678 (69,41%).
- `tools/gen_includes.py` diperbaiki (separator komentar `//` +
  konkatenasi string): 4 case yatim yang dulu tak ter-parse (§5)
  kini masuk `kCases` — `lib/jpeg_huffman_dct_helpers`,
  `coremath8/wanted_crimes`, `skin_hanim/generic_matrix_blend`,
  `wave77/w77_nv_texture`. Klaimnya semua sudah terklaim case
  lain, jadi klaim unik tak bertambah; yang berubah jumlah case
  grupnya (`coremath8` 3/5, `skin_hanim` 3/3, `wave77` 8/8;
  `lib` di luar pending).
- `library/openal_efx_livecontext` (17 klaim) dibuat fail-closed:
  probe device/context/current gagal di sisi mana pun = case
  fail, bukan pass netral yang menaikkan 17 simbol tak terpanggil.
- Build APK penuh `7ede7ab`: `device-test/build/gtarev-test.apk`
  **60.384.240 byte**, cases 16.077, 0 error link (TERAMATI).

### Inventaris terkini (TERAMATI, parse ulang batch10)

236 file test, 295 grup filter, **16.077 case**, 26.446 instans
klaim, **18.228 klaim unik** (49 qualified; semua ter-resolve
tepat 1 baris ledger, 0 tak ter-resolve, 0 bare duplikat),
5.592 klaim unik belum verified. Plafon inventaris
**18.228/18.265 (99,80%)**. Pending RUN-PLAN-BATCH: **250 grup /
11.038 case / 5.368 klaim** belum-verified unik, plafon pending
**18.004/18.265 (98,57%)**; 224 klaim belum-verified unik hanya
terjangkau grup non-pending. Penempatan batch6–9 di daftar kecil
B2–B9c (220 grup/1.716 case/3.406 klaim per-grup) diterapkan di
RUN-PLAN-BATCH §6: `batch8_gate(29/29)` B3, `batch7(5/6)` +
`batch6(1/5)` B7, `batch8(1/1)` + `batch9(1/1)` B9c (4 grup —
mengoreksi catatan lama "B9c 1 grup"); 15 grup lama bergeser
batch, B0/B1/B2/B10–B20 tak berubah.

### Sisa 37 belum terklaim (`unclaimed37.md`)

**37 baris/728 byte**, semuanya `reversed`: 27 fragmen
`e843419@` (216 byte) + 7 `__cxx_global_array_dtor` duplikat
tanpa badan rev callable (152 byte: 128 + 6×4) + 1 parsial
`HandleBeachToysStuff` (72 byte) + 2 mustahil
(`RenderFrontendSkinEdit` 284 byte, `IdleThread` 4 byte) +
0 bisa diadapter. INFERENSI audit: tidak ada adapter jujur
tersisa dalam keadaan source sekarang; plafon inventaris tetap
18.228 sampai ada perubahan source/kebijakan, bukan pekerjaan
adapter. Keluarga gdtor: 46 baris ledger, 39 terklaim
(termasuk qualified batch8 `__cxx_global_array_dtor.42@0x2324E4`),
7 sisa nama polos yang klaim polosnya ditolak `gen_includes.py`.

### Host suite batch10: 1.309 → 1.313/1.313 terbukti

- Run suite penuh pertama yang tercatat (`host-suite.md`,
  2026-12-19 ±01:14–01:32 WIB di HEAD `7ede7ab`, build
  inkremental + build ulang paksa target fokus): **1.309/1.313**,
  4 merah deterministik — klaim 1.313/1.313 di §11 (`11f1e1d`)
  ternyata inferensi dari fix `l32`/`l47`, bukan run penuh, dan
  tidak ter-reproduksi. `l32`/`l47` sendiri keduanya hijau.
  Empat merah: 3× keluarga `CTaskAllocatorKillThreats*`
  (2 segfault + 1 abort assert) + `test_lib_l29_nv_libs`
  (abort assert `findDataString`). INFERENSI dari diff: keempatnya
  kemungkinan sudah merah sebelum batch6, bukan regresi batch6–9.
- Fix killthreats (`hostfix-killthreats.md`): bug test, bukan bug
  reversed/UB — 7 simbol vtable shell tak ter-stub menarik
  `Task.cpp.o` asli dari `libgtarev.a`, definisi strong asli
  menimpa recording fake weak. Sesudah stub dilengkapi: 3/3 hijau
  berulang (5× serial, ctest 3/3, ASan bersih).
- Fix l29 (`hostfix-l29.md`): test yang salah, source benar —
  assert lama tidak memodelkan quirk batas `length` perilaku asli
  (disasm `_Z14findDataStringPKcS0_i` @0x331cb8 di lib
  `ab39a4ce…`; perilaku di hash terkunci `12527bfd…` BELUM
  TERBUKTI). Test kini mengunci kedua sisi aturan
  (`length=6` → `xneon+1`, `length=9` → `nullptr`); source tak
  disentuh, hijau berulang.
- Sesudah kedua fix (`39a0939`): **host suite 1.313/1.313 terbukti run penuh
  2026-12-19**. Hijau host tidak menaikkan
  verified dan tidak membuktikan pass-rate perangkat.

### Audit apply + proposals (batch10)

- `apply-verified-audit.md`: `apply_verified.py` **SIAP** untuk
  run B0–B20 dengan prosedur RUN-PLAN §8 apa adanya (uji sintetis
  di `/tmp`, ledger repo tak disentuh; propagasi qualified sudah
  jalan di `generate_ledger.py`, docstring apply yang bilang
  sebaliknya sudah basi). Lima risiko yang wajib disadari
  koordinator: (1) klaim parsial ikut naik — apply menaikkan
  seluruh `symbols[]` case pass tanpa melihat `detail`, penjaganya
  hanya kejujuran klaim adapter; (2) tidak ada veto regresi
  pass-lalu-fail; (3) loop §8 melewati file `.partial` — hasil
  parsial sah harus di-apply eksplisit per file; (4) satu baris
  JSON rusak/terpotong membatalkan seluruh file (fail-closed,
  overrides utuh); (5) `verified_total` output apply ≠ angka
  verified ledger — angka resmi dari `docs/PROGRESS.md` sesudah
  regen. Juga: tanggal argumen wajib eksplisit (default
  `2026-12-17` basi), REFUSED tidak mengubah exit code.
- `proposals-audit.md` + `unintegrated17.md`: draft proposal
  679 case/3.449 klaim unik, 3.432 (99,5%) sudah terklaim adapter
  tracked. Sisa 17 klaim draft yang string-nya tak ada di tests
  ternyata **bukan simbol terlewat**: 13 typo panjang prefix
  mangled di klaim+`c.pair()`, 2 typo klaim saja, 1 typo +
  placeholder vakum, 1 nama bare duplikat (`start_input_pass`);
  dengan ejaan benar 17 klaim = 18 baris ledger yang semuanya
  sudah terklaim (10 `verified` + 8 `reversed` menunggu run).
  Integrasi baru: **0**, tolak 17/17 string draft apa adanya.
  Rekomendasi arsip dijalankan di `39a0939`: 124 file `.md`
  proposals ter-commit sebagai dokumentasi keputusan, draft
  `.cpp` slice dihapus (0 tersisa di tree).

### BELUM TERBUKTI (batch9/batch10)

- Pass-rate/setup-fail semua klaim batch6–9 (37 case/42 klaim,
  termasuk `batch6` all-or-nothing 5 klaim/1 case dan oracle
  PlayTrack `batch8_gate`) — ADB offline, belum ada run perangkat.
- Realisasi plafon pending 18.004 dan plafon batch1–9 13.885
  adalah aritmetika klaim, bukan janji.
- Kesetaraan slot/global/alamat terhadap target terkunci
  `12527bfd…` tetap belum terbukti (audit berbasis `ab39a4ce…`),
  termasuk quirk `findDataString` fix l29.
