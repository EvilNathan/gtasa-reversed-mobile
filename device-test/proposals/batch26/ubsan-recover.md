# Batch26: inventaris UBSan recover (lanjutan batch25 S3 §5)

HEAD `8ca9e6d`, host saja, source tidak diubah, tidak commit.
Label TERAMATI / INFERENSI / BELUM TERBUKTI. Verified tidak berubah.
Pendamping: `ubsan-recover.tsv` (216 baris: test, kelas+lokasi
error-pertama batch25, jumlah event, situs unik, kelas kasar,
terminal, lokasi terminal).

## Vonis ringkas

TERAMATI: dari 216 test yang error-pertamanya UBSan di batch25,
mode recover membuka **1.404 event UBSan di 922 situs berbeda**
(1.091 pasangan test×situs unik). **193/216 selesai PASS** (hanya
UB formal, tidak ada kegagalan lain sesudahnya); **23 terminal
non-UBSan**: 21 ASan + 2 CHECK. Kelas UBSan yang benar-benar baru
di balik error pertama hanya tiga: `insufficient-space` di 9 test
(8 di antaranya situs yang sama persis dengan index-OOB
error-pertama — pasangan check subscript yang sama, bukan situs
baru; 1 situs baru `GroupEventHandler.cpp:954`), misalignment di
7 test yang error-pertamanya kelas lain, dan 1 signed-overflow
baru (`test_vehicle`, `Vehicle.cpp:535`). **0 bug memori source
terbukti baru**; 21 ASan terminal semuanya keluarga artefak
harness/shadow batch25 §3a atau konsekuensi langsung seed
index-OOB/null yang sudah tercatat, dengan 3 kandidat audit lemah
(§3). Kesimpulan batch25 bertahan: misalignment adalah satu idiom,
bukan ratusan bug — recover membuktikan tidak ada kelas memori
besar yang bersembunyi di baliknya.

## 1. Metode (TERAMATI)

Snapshot `git archive HEAD` ke `~/tmp-big/gtarev-ubsan-b26-src`,
build `~/tmp-big/gtarev-ubsan-b26-build`, log
`~/tmp-big/ubsan-logs-b26/`. Runner adaptasi `run_asan_full.py`
batch25 (compile TU test langsung + link persis `link.txt`,
4 worker, link-run-hapus, timeout 60 dtk, cap output 32 MB/test —
tidak ada yang kena cap/timeout). Konfigurasi sama dengan batch25
kecuali tiga deviasi terverifikasi:

- `-fno-sanitize-recover=all` → `-fsanitize-recover=undefined`
  (inti tugas; ASan tetap abort pada error ASan pertama, jadi
  inventaris ini = semua UBSan sampai ASan/CHECK/SEGV pertama).
- `-g` → `-g1` (lib 175 MB vs 213 MB; lokasi UBSan dari
  descriptor check, lokasi ASan tetap file:line — teramati di log).
- `UBSAN_OPTIONS=halt_on_error=0:print_stacktrace=0` (stacktrace
  per event hanya membengkakkan log; kelas+lokasi utuh).

Cakupan efisien: hanya 216 test error-pertama-UBSan dari
`batch25/asan-triage.tsv` (164 misalignment + 52 UBSan lain).
1.046 PASS batch25 sudah bersih dan 51 test ASan/CHECK/SEGV-pertama
tidak bisa membuka error baru lewat recover UBSan (ASan/CHECK
abort mendahului), jadi tidak diulang. 5 kontrol diulang dan
identik dengan batch25: `test_birds`/`test_init_overlay` PASS
bersih, `test_anim_manager` heap-buffer-overflow di
`AnimBlendHierarchy.cpp:36`, `test_col_store` CHECK
`test_col_store.cpp:287`, `test_entity_seek_pos_calculator_xy_offset`
SEGV. Pada 23 test subset yang gagal, event UBSan pertama cocok
persis lokasi error-pertama batch25 (23/23). Biaya: build lib
±10 menit (termasuk resume sesudah VM restart di 90%), run
216+5 test 5m38s.

## 2. Kelas sesudah error pertama

| Kelas kasar | Test | Situs unik (Σ per test) | Catatan |
|---|---:|---:|---|
| misalignment | 170 | 1.016 | 163 dari 164 error-pertama (`test_script9_free` kini 0 event, lihat di bawah) + 7 terungkap di balik kelas lain; dominan `long unsigned int` reference 126 test / store 108 / load 93 — idiom `Field<uint64>` yang sama |
| invalid-value bool/enum | 18 | 23 | sama persis 18 test batch25, tidak ada test baru |
| null (member/call/reference/arg) | 14 | 21 | 15 error-pertama batch25, `test_lib_l25_mpg123` kini 0 event |
| index-oob | 13 | 15 | 13 test yang sama dengan daftar batch25 §4 |
| insufficient-space | 10 | 10 | 1 error-pertama batch25 + 9 terungkap; 8 situs = situs index-OOB yang sama |
| shift negatif | 3 | 3 | sama |
| signed-overflow | 3 | 3 | 2 lama + `Vehicle.cpp:535` baru |

39 test hanya punya 1 situs unik (error-pertama adalah satu-satunya
UBSan); 172 test punya situs unik di balik situs pertama, hampir
semuanya misalignment tambahan. Event terbanyak `test_opengl_pipe`
59 event. Situs tersering hanya muncul di 3 test
(`RoadBlocks.cpp:155`, `RQVertexState.cpp:51`) — sebaran lebar,
bukan satu situs panas baru. Kelompok situs-per-test besar adalah
member-access struct fabrikasi (`RxOpenGLMeshInstanceData` 67 situs
di 3 test, `RwFreeList` 33, `CRoadsignAttr` 28, `CLightAttr` 27) —
keluarga fake-object yang sama.

Dua test kini bersih total (0 event, PASS): `test_script9_free`
dan `test_lib_l25_mpg123` — persis dua file yang diubah commit
HEAD sesudah snapshot batch25 (`Script9Free.cpp`,
`L25MpgParse.cpp`, kerja S9 batch25); TERAMATI perbaikan itu
menghilangkan UB formalnya, bukan sekadar memindahkannya.

Terminal per asal: misalignment-pertama 164 → 157 PASS, 7 ASan;
UBSan-lain-pertama 52 → 36 PASS, 14 ASan, 2 CHECK. Jadi yang
menyembunyikan kegagalan terminal terutama bukan misalignment,
melainkan seed index-OOB/null/bool.

## 3. 21 ASan + 2 CHECK terminal: triase

Artefak harness/shadow (pola batch25 §3a, TERAMATI dari stack +
region): global-buffer-overflow atas array shadow milik test
6 (custom_car_env_map_pipeline, mobile_menu_impl_free, osw,
pipeline_plugin_free, script4_free `g_objectObjects`,
task_complex_treat_accident `g_boneCalls` — semuanya kelanjutan
index seed yang sama), script6_free (memset test di atas
`ms_modelInfoPtrs`), alloc-dealloc-mismatch 3 (rq_texture,
task_complex_car_slow_be_dragged_out, task_simple_bike_jacked),
new-delete-type-mismatch 2 (hid, touch_interface FakeWidget),
effect_2d_free UAF dibaca test sendiri (`test_effect_2d_free.cpp:493`),
rq_es2_atc_conversion_free allocation-size-too-big dari dimensi
seed, SEGV 4 dari pointer/pool fabrikasi (col_model `GetLinkPtr`
atas CLink seed, task_complex_facial deref di test,
task_simple_finish_brain + task_simple_slide_to_coord
`CTask::operator new` atas CTaskPool null).

CHECK 2 (gang_wars_save_structure, player_info_save_structure):
byte seed `0xA5` dibaca sebagai bool (invalid-value), lalu
tersimpan ternormalisasi sehingga CHECK byte persis gagal —
konsekuensi UB bool itu sendiri, bukan regresi logika
(INFERENSI kuat dari urutan event di log).

Kandidat audit lemah (akses source, ukuran/indeks dari seed test;
BELUM TERBUKTI bug, prioritas di bawah kandidat batch25 §3b,
jangan fix tanpa bukti asli): `test_text_free`
global-buffer-overflow `TextFree.cpp:106` atas `gxtAsciiStr`
milik source; `test_rq_index_buffer` stack-buffer-overflow memcpy
`RQIndexBuffer.cpp:182` SetSafe; `test_task_simple_hold_entity`
unknown-crash memcpy `CEventGroup::Add` atas event fabrikasi.
Tidak ada kandidat sekuat anim_manager/dxt_texture_swizzler
(alokasi+akses murni source) di balik misalignment.

## 4. Batas jujur + rekomendasi

- ASan tetap abort-pertama: test yang terminal ASan bisa
  menyembunyikan UBSan/ASan sesudah titik itu. Inventaris UBSan
  lengkap dalam arti "semua UBSan sebelum kegagalan non-UBSan
  pertama" tercapai untuk 216 test ini; di luar itu BELUM TERBUKTI.
- 193 PASS recover bukan bukti bersih: UB formal tetap ada
  (1.404 event), hanya tidak berlanjut ke kegagalan lain.
- Nilai sanitizer yang tersisa sama dengan kesimpulan batch25:
  audit kandidat §3b batch25 (2 kuat) + 3 lemah di atas bila mau;
  run recover lanjutan tidak perlu diulang kecuali idiom
  misalignment/seed berubah massal. Kelas suppression konfigurasi
  untuk misalignment tetap rekomendasi yang benar.
