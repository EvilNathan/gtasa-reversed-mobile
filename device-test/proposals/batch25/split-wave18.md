# Batch25 S5: split case massal wave18 rwstuff_vis (40) + rqtexdb (32)

HEAD `828ef6c`, host saja: tidak ada perangkat, tidak ada commit,
ledger/TARGET/samptest tidak disentuh. Satu-satunya file kode
yang diubah slice ini: `device-test/native/tests/test_wave18.cpp`
+ dokumen ini. Label TERAMATI / INFERENSI / BELUM TERBUKTI.

## Koreksi angka rqtexdb (TERAMATI)

Grup `rqtexdb` di wave18 total 6 case / 45 klaim, bukan 32.
Angka 32 di remaining-queue batch24 §S5 / a2 batch21 adalah
subset A2 never-pass: 13 klaim lain sudah `verified` di
status-overrides, tepat dua case utuh `atc_dxt_convert` (6) +
`renderqueue_core` (7). Split slice ini hanya menyentuh 4 case
belum-verified (11+6+8+7 = 32); dua case verified tidak diubah
sama sekali. `rwstuff_vis` wave18 2 case / 40 klaim, semua
`reversed`. Varian duplikat wave19 (`plugin_accessors_w19_a/b/c`
10+14+4 + `alpha_lists_w19` 12, keluarga A1) sengaja tidak
di-split, sesuai rekomendasi a2/remaining-queue.

## Pemetaan 6 → 72

| Case lama (klaim) | Case baru |
|---|---|
| `texture_sizes` (11) | `texture_sizes_get_texture_size`, `_get_mip_offset`, `_get_mip_dimensions`, `_get_mip_size`, `_get_num_components`, `_listing_total_size`, `_listing_mip_count`, `_listing_mip_size`, `_listing_rle_seg_size`, `_listing_rq_format`, `_entry_index_sort` |
| `producer_stream` (6) | `producer_stream_set_wrap`, `_set_mip_mode`, `_set_aniso`, `_upload_mip`, `_select`, `_draw_non_indexed` |
| `texdb_lookup_queue` (8) | `texdb_lookup_queue_get_entry`, `_stream_full_texture`, `_cancel_deletion`, `_mark_unrendered`, `_set_as_rendered`, `_stop_streaming`, `_queue_for_deletion`, `_sort_entries` |
| `shader_source_bindings` (7) | `shader_source_bindings_build_source`, `_strreplace`, `_get_compiled`, `_set_vector`, `_set_matrix`, `_set_color`, `_es2_ctor` |
| `plugin_accessors` (28) | `plugin_accessors_atomic_ctor`, `_atomic_copy_ctor`, `_atomic_dtor`, `_frame_ctor`, `_frame_copy_ctor`, `_frame_dtor`, `_clump_ctor`, `_default_visibility_cb`, `_clump_copy_ctor`, `_clump_dtor`, `_set_model_info_index`, `_get_model_info_index`, `_get_model_info`, `_set_atomic_id`, `_set_atomic_flag`, `_clear_atomic_flag`, `_get_atomic_id`, `_set_user_value`, `_get_user_value`, `_set_frame_hierarchy_id`, `_get_frame_hierarchy_id`, `_get_clump_model_info`, `_get_clump_alpha`, `_set_clump_alpha`, `_set_atomic_render_callback`, `_set_alpha_cb`, `_dot_camera`, `_dist_sq_camera` |
| `alpha_lists` (12) | `alpha_lists_initialise`, `_shutdown`, `_insert_atomic`, `_insert_boat`, `_insert_atomic_draw_last`, `_insert_entity_draw_last`, `_insert_entity_underwater`, `_insert_object`, `_insert_entity`, `_init_alpha_atomic`, `_init_alpha_entity`, `_render_ordered` |

Prinsip pola split water batch20: seed, urutan input, dan
orakel per fungsi sama seperti case gabungan; tiap case hanya
me-resolve dan memanggil fungsi yang diklaimnya. Ketergantungan
antar-fungsi klaim diganti seed langsung keadaan yang sudah
dihasilkan urutan gabungan:

- `texdb_lookup_queue`: case queue-op men-seed antrean +
  status packed persis pre-state urutan gabungan (mis.
  CancelDeletion: priority `[0]`, unrendered `[2,2]`, deletion
  `[0,2]`, status alpha 2/gamma 1), bukan memanggil fungsi
  queue lain sebagai setup. Antrean seed berkapasitas 16 di
  backing adapter agar Add/AddArray tidak realloc/free memori
  adapter; isi sama. SortEntries men-seed kapasitas
  hashOffsets 9 (ukuran persis pasca-sort) dengan alasan sama:
  Preallocate(9)/Shrink case gabungan akan `free()` buffer
  vector adapter (INFERENSI dari badan TDBArray reversed;
  case gabungan belum pernah lulus). Isi/numEntries tidak
  berubah.
- `shader_source_bindings`: case setter men-seed region binding
  langsung ke keadaan ctor (vBindings uniformID −2/isDirty/
  value (1,1,1,1)/numVals 4; mBindings uniformID −2/isDirty/
  identitas/dirty) di atas fill 0xA5 gabungan, bukan memanggil
  ctor klaim. Loop 500 iterasi mempertahankan urutan draw rng
  gabungan (v, id, n, m, mid). `set_color` kini fail-closed
  bila global aBindings hilang (case gabungan melewatkannya
  diam-diam; sesudah split itu akan jadi pass vakum).
- `plugin_accessors`: copy-ctor men-seed slot sumber ke nilai
  ctor (atomic −1/0; clump alpha 0xFF dengan callback adapter
  agar byte slot identik dua sisi); getter men-seed nilai yang
  diamati urutan gabungan; setter dibaca balik dari memori,
  bukan lewat getter klaim. Satu koreksi: loop dot gabungan
  menarik `c.irand` di dalam loop per-sisi sehingga orig dan
  rev menerima urutan flag acak berbeda; split menarik 200
  flag sekali (urutan sisi orig gabungan) dan me-replay
  identik dua sisi.
- `alpha_lists`: case insert/clear memfabrikasi list global
  langsung ke keadaan Initialise + insert gabungan (kapasitas
  20/20/200/100/50, sentinel dist 0/1e8, free link urutan
  store, used link di-sorted-insert urutan gabungan oleh kode
  adapter), bukan memanggil Initialise/insert klaim lain.
  Struct list global disimpan/dipulihkan per sisi. Case clear
  membandingkan free list langsung menggantikan probe reinsert
  gabungan (yang memanggil insert klaim). Initialise/Shutdown
  kini juga memeriksa kelima list + `ms_weaponPedsForPC`
  (kapasitas free 20/20/200/100/50/100, store null sesudah
  shutdown, shutdown kedua no-op) — orakel lebih kuat, seed
  sama (tidak ada).

Catatan rng: case yang dipecah mulai dari seed rng case yang
sama seperti pola water; di dalam case, urutan draw gabungan
dipertahankan (producer setter wx/wy/mm/am, shader di atas),
tetapi posisi absolut urutan rng fungsi yang dulu berjalan
belakangan dalam case gabungan (mis. UploadMip sesudah 200
iterasi setter) tidak dipertahankan — inputnya tetap
deterministik dari seed yang sama.

## Verifikasi host (TERAMATI)

Inventaris parse read-only (regex persis `tools/gen_includes.py`,
tanpa menjalankan generator agar tidak menangkap perubahan
slice batch25 lain di tree yang sama):

- Target slice: sebelum **6 case / 72 klaim**, sesudah
  **72 case / 72 klaim**, masing-masing tepat 1 klaim;
  multiset klaim identik (missing ∅, extra ∅). Delta slice
  tepat **+66 case, 0 klaim**.
- File wave18: 52 → 118 case, klaim tetap 310.
- Grup sesudah: `rwstuff_vis` 44 case / 80 klaim (40 wave18
  per-simbol + 4 wave19 tak disentuh), `rqtexdb` 34 case /
  45 klaim (32 per-simbol + 2 case verified utuh).
- Nama case duplikat global: 0.
- Total tree saat hitung akhir 16.181 case / 26.454 instans
  klaim / 297 grup — angka total ini ikut bergerak oleh slice
  batch25 lain yang jalan bersamaan (baseline slice ini
  16.114/26.454/296); yang milik slice ini hanya delta di atas.
- Syntax host `g++ -std=c++17 -Wall -Wextra -fsyntax-only`
  bersih. Arm64 `aarch64-linux-android26-clang++` (NDK
  26.2.11394342) `-c` sukses; 3 warning, semuanya lama dan di
  luar wilayah split (baris kParentModel/kRemapTxd/gzero).
  `llvm-nm` object: 118 simbol `dtcase_*`, 72 di antaranya
  nama split baru.

Tidak ada run perangkat: hasil A/B 72 case ini BELUM
TERBUKTI. Klaim tetap `reversed`, verified tidak berubah,
plafon inventaris tidak bergerak. Rebuild APK wajib sebelum
run karena nama/jumlah case berubah; grup `rwstuff_vis` dan
`rqtexdb` di RUN-PLAN-BATCH kini berisi case per-simbol
(hitungan case grup di run-plan perlu refresh slice S1,
bukan slice ini).
