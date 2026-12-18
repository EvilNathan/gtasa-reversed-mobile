# hostaudit-inventory — inventaris ulang pending vs RUN-PLAN-BATCH.md §11

Audit host read-only, HEAD `5fa58a9`, 2026-12-19. Metode: parse ulang
independen semua `DT_TEST` di `device-test/native/tests/*.cpp` dengan
regex yang sama persis dengan `device-test/tools/gen_includes.py`
(`DT_TEST\(\s*(\w+)\s*,\s*(\w+)\s*((?:\s*,\s*"[^"]*")*)\s*\)`), resolve
setiap klaim ke `ledger/functions-arm64.csv` (bare = mangled unik;
qualified `mangled@0xADDR` = pasangan mangled+address), status dari
kolom `status` ledger. `gen_includes.py` tidak dijalankan (ia menulis
`cases.inc`/`ledger.inc`); sebagai gantinya `cases.inc` di disk
(gitignored, hasil gen sebelumnya) dibaca: 16.072 entri `kCases`,
cocok parse ulang. Tidak ada file tracked diubah.

## Hasil vs klaim §11 — semua cocok persis, selisih 0

| Angka | §11 | Hitung ulang | Selisih |
|---|---|---|---|
| File test `tests/*.cpp` | 235 | 235 | 0 |
| Grup filter | 294 | 294 | 0 |
| Case (ter-parse gen) | 16.072 | 16.072 | 0 |
| Klaim unik (string) | 18.227 | 18.227 (18.178 bare + 49 qualified) | 0 |
| Klaim unik ter-resolve ke baris ledger unik | (implisit) | 18.227 baris, 0 tak ter-resolve, 0 multi-resolve | — |
| Klaim belum-verified unik | 5.591 | 5.591 | 0 |
| Sisa belum terklaim | 38 baris | 38 baris (740 byte) | 0 |
| Pending grup | 249 | 249 | 0 |
| Pending case | 11.034 | 11.034 | 0 |
| Pending klaim belum-verified unik | 5.367 | 5.367 | 0 |
| Plafon pending | 18.003/18.265 (98,57%) | 12.636 + 5.367 = 18.003 (98,57%) | 0 |
| Plafon inventaris | 18.227 (99,79%) | 18.227 (99,79%) | 0 |
| Verified ledger | 12.636/18.265 (69,18%) | 12.636 verified + 5.629 reversed | 0 |

Angka pendukung: total instans klaim (`symbols=` gen) 26.432;
3.719 string klaim diklaim >1 case (8.205 instans ekstra) — jadi
"klaim unik" memang harus dihitung per string/baris, bukan instans.
Nama case duplikat: 0.

## Cara pending 249/11.034/5.367 terverifikasi

1. Daftar grup §6 (B1–B20) di-parse dari dokumen: tepat **245 grup**,
   jumlah tertulis 10.998 case / 5.326 klaim belum-verified.
   Per grup, case + klaim belum-verified hitung ulang dari file saat
   ini cocok dengan angka tertulis §6 untuk **245/245 grup, 0
   mismatch** — tidak ada grup lama yang membengkak/menyusut.
2. Empat grup batch6–8 di luar §6, hitung ulang: `batch6` 1 case/5
   klaim, `batch7` 5/6, `batch8_gate` 29/29, `batch8` 1/1 — persis
   §11. Total tambahan 4 grup/36 case/41 klaim.
3. 245 + 4 = **249 grup**, 10.998 + 36 = **11.034 case**,
   5.326 + 41 = **5.367 klaim** (klaim belum-verified unik di dalam
   cakupan pending, dihitung sebagai himpunan, bukan jumlah per grup;
   keduanya kebetulan sama karena tidak ada tumpang tindih
   belum-verified antar-grup yang mengubah total).
4. Jembatan git: `d9fc4e2..HEAD` hanya menambah 4 file test
   (`test_batch6_mixer.cpp`, `test_batch7_sisa.cpp`,
   `test_batch8_gate.cpp`, `test_batch8_gdtor.cpp`); ledger tidak
   berubah. Jadi selisih inventaris §1 (231/290/16.036/18.186/5.550)
   → §11 seluruhnya dijelaskan batch6–8.
5. Sisa di luar pending: **45 grup, 5.038 case**, memuat **224 klaim
   belum-verified unik** yang tidak tumpang tindih sama sekali dengan
   pending (5.367 + 224 = 5.591 persis). Ini sebab plafon pending
   (18.003) di bawah plafon inventaris (18.227): 224 klaim itu hanya
   terjangkau bila 45 grup non-pending ikut di-run. Grup non-pending
   terbesar penyumbang belum-verified: `rwstuff_vis` 40,
   `pedvehicle_water_train` 35, `rqtexdb` 32, `collision` 29,
   `entity_break_proc` 24, `ws01` 19, `collision_core` 15,
   `tasks_wave10` 11.
6. Komposisi 38 baris belum terklaim cocok §11: 27 fragmen
   `e843419@…`, 7 `__cxx_global_array_dtor` duplikat, 2 parsial
   (`_rwOpenGLRasterRenderFast`, `CWaterLevel::HandleBeachToysStuff`),
   2 mustahil (`IdleThread`, `CPlayerSkin::RenderFrontendSkinEdit`).
7. `structural` bukan grup `DT_TEST` — case khusus di `loader.cpp`
   (filter `structural`/kosong), jadi benar tidak masuk 294 grup /
   16.072 case / pending; ia run smoke B0 terpisah.

## Temuan sampingan: 4 case DT_TEST tak ter-parse gen (bukan selisih §11)

Di sumber ada **16.076** makro `DT_TEST` di awal baris, tetapi regex
`gen_includes.py` hanya menangkap 16.072. Empat case lolos karena
klaimnya memakai konkatenasi string C++ (`"..." "..."`) atau komentar
di antara klaim, yang tidak cocok regex:

- `lib/jpeg_huffman_dct_helpers` (`test_lib_compress.cpp:647`, konkatenasi)
- `coremath8/wanted_crimes` (`test_wave20.cpp:4587`, komentar antar-klaim)
- `skin_hanim/generic_matrix_blend` (`test_wave20.cpp:25477`, konkatenasi)
- `wave77/w77_nv_texture` (`test_wave77.cpp:1290`, konkatenasi)

Akibatnya keempat fungsi `dtcase_*` ter-compile tetapi tidak masuk
`kCases`, tidak pernah jalan di perangkat, dan klaimnya tidak pernah
dinaikkan lewat case itu. Dampak angka: **nol** untuk klaim — ke-14
simbol klaimnya semua sudah diklaim case lain yang ter-parse
(5 `CWanted` sudah verified via `core15`; simbol skin/nv_texture
diklaim grup pending `wave15`/`batch2`; simbol jpeg diklaim
`libjpegd`), jadi klaim unik/belum-verified/plafon tidak berubah
bila regex diperbaiki. Yang berubah hanya jumlah case: total
16.072 → 16.076 dan pending 11.034 → 11.037 (3 dari 4 grupnya
pending: `coremath8`, `skin_hanim`, `wave77`; `lib` non-pending).
Angka §11 benar menurut definisi gen saat ini; ini utang perbaikan
regex `gen_includes.py` (atau normalisasi 4 case itu), bukan
kesalahan hitung §11. BELUM TERBUKTI apakah keempat case yatim itu
lulus bila dijalankan — belum pernah jalan.

## Kesimpulan

TERAMATI: seluruh angka §11 (235/294/16.072/18.227/5.591, pending
249/11.034/5.367, plafon 18.003, sisa 38) terkonfirmasi persis oleh
hitung ulang independen di HEAD `5fa58a9`, selisih 0 di semua angka.
Satu-satunya catatan adalah 4 case yatim tak ter-parse di atas
(dampak klaim nol, dampak case +4/+3 pending bila diperbaiki) dan
224 klaim belum-verified di 45 grup non-pending yang berada di luar
plafon pending. Verified tetap 12.636 — audit host ini tidak menaikkan
apa pun; semua klaim pending tetap BELUM TERBUKTI sampai run perangkat.
