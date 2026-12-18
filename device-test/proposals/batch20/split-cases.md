# Batch20 antrean7: split 7 case water/train-door + global-bersama

HEAD `06d105c`, host saja: ADB mati, tidak ada perangkat, tidak
ada commit. Dikerjakan langsung di
`device-test/native/tests/test_wave17.cpp` (satu-satunya file
kode yang diubah slice ini) + dokumen ini. `cases.inc`/
`ledger.inc` hasil `gen_includes.py` (gitignored, tidak
di-commit). Label TERAMATI / INFERENSI / BELUM TERBUKTI.

## Koreksi angka (TERAMATI)

Antrean7 next-queue batch19 / a2 §3 menyebut "35 simbol".
Hitung persis di HEAD: 7 case `pedvehicle_water_train`
mengklaim **39 simbol** (6+7+4+5+5+8+4), cocok header file
("39 klaim baru dalam 7 case"). Split menghasilkan **39 case
per-simbol, masing-masing tepat 1 klaim**, multiset klaim
identik sebelum/sesudah (dicek skrip: missing ∅, extra ∅).
Tidak ada klaim baru, tidak ada klaim hilang, ledger tidak
disentuh, verified tidak berubah.

## Pemetaan 7 → 39

| Case lama (klaim) | Case baru |
|---|---|
| `train_door` (6) | `train_door_is_closed`, `_ret_closed`, `_is_fully_open`, `_ret_open`, `_is_in_use`, `_open` |
| `water_build` (7) | `water_build_add_vertex`, `_add_quad`, `_add_triangle`, `_add_to_list`, `_fill_list`, `_mark`, `_block_hit` |
| `water_waves` (4) | `water_waves_add_float`, `_calc_only`, `_add_int`, `_calc` |
| `water_query` (5) | `water_query_test_quad`, `_test_triangle`, `_no_waves`, `_get_level`, `_test_line` |
| `water_render_buffer` (5) | `water_render_buffer_seabed`, `_detailed_seabed`, `_flat_tri`, `_flat_rect`, `_wake` |
| `water_render_dispatch` (8) | `water_render_dispatch_triangle`, `_rectangle`, `_split_tri_x`, `_split_tri_y`, `_split_rect_x`, `_split_rect_y`, `_flat_tri`, `_flat_rect` |
| `water_render_detail` (4) | `water_render_detail_triangle`, `_rectangle`, `_tri_layer`, `_rect_layer` |

Prinsip mekanis: seed, urutan panggilan, dan orakel per
fungsi sama seperti case gabungan; tiap case hanya memanggil
fungsi yang diklaimnya (panggilan internal fungsi itu —
Quad→AddVertex, BlockHit→Mark, dispatch→high-detail/flat/
split, GetWaterLevel→NoWaves/gelombang — tetap bagian fungsi
yang diuji). Karena tiap case jalan di fork terpisah, satu
crash kini hanya menggagalkan simbolnya sendiri, dan pass
tidak lagi menaikkan simbol yang tidak dipanggil case itu.

Ketergantungan antar-fungsi klaim dihilangkan dengan seed
langsung, bukan lewat fungsi klaim lain:

- `water_build_fill_list`: tabel poli sintetis
  (`seedPolyTables`: quad normal/interior z1000/invisible/
  limited-depth, tri normal/interior/invisible) + entri
  manual hasil `AddToList` urutan lama ditiru langsung
  (`seedFillPreState`: blok (6,6) tag3 list
  `[0x4000,0x8001,0x4002,0]`, elems 4, blok (0,0) `0x8003`),
  jadi cabang append Fill ke tag1/tag3 tetap teruji.
- `water_build_mark` / `_block_hit`: `seedMarkBlocks`
  (tag3 list campuran quad/tri normal+interior, tag1
  invisible, tag2 invisible, tag1 interior) menggantikan
  keadaan hasil Fill; urutan panggilan Mark/BlockHit lama
  dipertahankan, ditambah `M(4,4,true)`, `M(5,5,false)`
  (blok kosong) dan `B(11,11)`.
- Gelombang: sapuan waktu/wavyness dan urutan `frand` sama
  per case (rng per case mulai dari seed yang sama), hanya
  panggilan fungsi yang diklaim yang dijalankan.
- Query: tabel + titik uji lama persis, diekstrak ke
  `seedQueryTables`/`kQueryPts`.

## Global-bersama: pola lama ternyata basi (TERAMATI)

`RenderShared` lama memakai `SharedGlob` orig-saja dengan
pola seed→orig→snapshot→seed ulang→rev, berdasar asumsi
(a2 §2.2.2) rev mengikat salinan original untuk
TempVertexBuffer/gpWaterTex/WaterColor/AlphaMain/
TextureShift*/CameraRange* dsb. Asumsi itu sudah tidak
berlaku: `source/game/Core/WaterLevel.cpp` kini mendefinisikan
storage asm-label untuk semua global itu, dan `nm` atas
`device-test/build/lib/arm64-v8a/libdtrev.so` menunjukkan
salinan rev sendiri untuk semuanya (`rev_TempVertexBuffer`,
`rev_TempBufferVerticesStored`, `rev_TempColourBufferR/G/B`,
`rev_WaterColor`, `rev_AlphaMain`, `rev_TextureShift*`,
`rev_bSplitBigPolys`, `rev_DETAILEDWATERDIST`,
`rev_CameraRangeMinX` dkk, `rev_VecForWaterNormalCalculation`).
Artinya panggilan rev tidak pernah menyentuh buffer
original, dan snapshot orig sesudah rev pada pola lama hanya
mengukur seed — orakel render lama tidak membuktikan apa pun
tentang sisi rev (belum pernah ada pass perangkat untuk
case ini, jadi tidak ada verified yang perlu ditarik).

Perbaikan mekanis: `RenderShared` dikonversi ke `Glob`
dua-salinan seperti global lain — seed kedua salinan
identik (`Glob::seedPat` baru untuk pola buffer), orig
menulis salinan orig, rev menulis salinan rev, bandingkan
kedua salinan langsung (`expectSame`). `SharedGlob` dihapus.
`CurrentTextureShift*` (4 global, init .data 0.5, dulu tidak
di-seed) ditambahkan ke seed+banding agar skenario berurutan
tidak basi. `ms_WaterFog` dispatch/detail kini dibandingkan
dua-salinan langsung, bukan snapshot.

Global yang benar-benar bersama satu salinan (extern tanpa
definisi reversed) dan hanya **dibaca** fungsi yang diuji di
sini — di-seed sekali, dipulihkan sesudahnya:

- `CGame::currArea` (BlockHit), `CWeather::WindClipped`
  (render buffer), `CWorld::Players`/`PlayerInFocus`
  (dispatch, jalur SetUpWaterFog).
- `gpWaterTex`/`gpSeaBedTex`/`gpWaterWakeTex`: hanya disentuh
  jalur flush/Shutdown/RenderWater; input case dijaga kecil
  dan counter jauh di bawah ambang flush (0x7FC/0xFF9), jadi
  tidak terpicu di sini. BELUM TERBUKTI di perangkat bahwa
  tidak ada flush tak terduga; bila run menunjukkan counter
  mendekati ambang, case itu harus dipecah seed-nya lagi.

Sisa BELUM TERBUKTI: `gWaterFogIndex` file-local tiap sisi
tidak bisa di-reset dari adapter; kedua sisi maju seiring
karena urutan panggilan sama per case (kini lebih kuat:
urutan per case hanya satu fungsi). Ejaan TheCamera dua
salinan tetap seperti lama (`resolveCamera` menolak
`po == pr`).

## Verifikasi host (TERAMATI)

- `python3 device-test/tools/gen_includes.py`: baseline HEAD
  `cases=16078 symbols=26453 ledger=18265`; sesudah split
  grup `pedvehicle_water_train` = 39 baris di `cases.inc`,
  masing-masing `nsyms=1`, total `symbols` tetap 26453.
  (Total `cases` saat dokumen ini ditulis 16111 karena slice
  batch20 lain di tree yang sama menambah case; delta slice
  ini tepat +32 = 39−7.)
- Syntax host: `g++ -std=c++17 -Wall -Wextra -fsyntax-only`
  bersih kecuali 1 warning lama di luar wilayah split
  (baris 754, unused typedef `VecFn`).
- Arm64: `aarch64-linux-android26-clang++` (NDK
  26.2.11394342) `-fsyntax-only` dan `-c` ke object sukses;
  6 warning, semuanya lama dan di luar wilayah split
  (754/1596/1638/2298 + linkChain/chainIndex); tidak ada
  warning di wilayah split. `nm` object: 39/39 simbol
  `dtcase_<nama baru>` ada.
- Tidak ada run perangkat (ADB mati): hasil A/B 39 case ini
  BELUM TERBUKTI. Klaim tetap `reversed` sampai run membuktikan;
  split ini hanya membuat hasil run nanti bisa ditafsirkan
  per simbol dan orakel render benar-benar mengukur sisi rev.

## Yang sengaja tidak dilakukan

- Tidak mengubah seed/orakel di luar yang perlu untuk
  isolasi per-simbol; tidak menambah lane input baru.
- Tidak menyentuh file slice batch20 lain yang sedang jalan
  di tree yang sama, tidak commit, tidak rebuild APK
  (rebuild wajib sebelum run karena case berubah nama/jumlah).
