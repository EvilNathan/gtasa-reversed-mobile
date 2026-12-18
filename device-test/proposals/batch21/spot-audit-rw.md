# Batch21 antrean5: spot-audit batch+wave19 RW + case massal ≥10

HEAD `f917381`, host saja: ADB mati, tidak ada perangkat, tidak ada
commit, verified tidak diubah (tetap 12.636/18.265). Basis:
`proposals/hostaudit-renderware.md` (sampel wave15+lain, keluarga
batch+wave19 ±407 pasangan belum tersampel),
`proposals/batch19/next-queue.md` antrean #5. Label TERAMATI /
INFERENSI / BELUM TERBUKTI.

Ringkasan: keluarga batch+wave19 **jauh lebih kuat dari wave15** —
sampel 30 case/172 simbol: 26 kuat, 3 sedang, 1 lemah (2 simbol).
Tidak ditemukan klaim vakum (simbol diklaim tanpa dipanggil) dan
tidak ada probe early-return pass. Satu pola vakum kecil ditemukan
dan dikeraskan langsung: `check(true)` untuk 8 fungsi bare-ret 4 B
kini cek opcode `ret` kedua sisi. Case massal ≥10: risiko pending
jauh lebih kecil dari angka mentahnya — dari 254 case hanya 64 yang
masih mengklaim simbol belum-verified (902 klaim), dan orakelnya
per-simbol (loop/driver/snapshot), bukan satu panggilan dangkal.

## Populasi dan metode (TERAMATI, hitung ulang di HEAD ini)

- Klaim = daftar `DT_TEST(...)` di `device-test/native/tests/*.cpp`
  (regex persis `tools/gen_includes.py`); total 16.111 case,
  26.453 instans klaim.
- **Batch RW** (`test_batch{,2,3,4,5}_renderware.cpp`): 51 case,
  **195 pasangan** case-simbol, semuanya RenderWare belum-verified.
- **Wave19 RW**: 21 case mengklaim **212 pasangan** RenderWare
  belum-verified (dari 66 case/424 klaim wave19 total).
- Gabungan persis angka hostaudit lama: **72 case / 407 pasangan**.
- Sampel: **30 case acak** dari 72, seed tetap `20261219`
  (`random.sample` atas daftar terurut file+nama): 21 batch
  (89 simbol) + 9 wave19 (83 simbol) = **172 simbol**. Tiap case
  dibaca utuh termasuk helper/driver/seg yang dipanggilnya.
- Kriteria sama dengan hostaudit-renderware: **Kuat** = beberapa
  skenario/branch, perbandingan persis return+efek (state/log
  sink/stream), penjaga anti-vakum; **Sedang** = A/B persis tapi
  sempit (satu fixture, sebagian efek tak teramati, ret hanya
  non-null); **Lemah** = empty-state/non-null/input degenerat saja.

## Temuan struktural dua keluarga

### Batch RW: pola `script()` seragam dan kuat

Semua 21 case batch sampel memakai driver yang sama: `setup()`
fail-closed (resolusi klaim/global/sink gagal = `check(false)`
tercatat, bukan return diam; alamat orig diverifikasi terhadap
ledger, GOT slot global+sink diverifikasi per sisi), lalu dua
`script()`: skrip dasar + skrip mutasi/reentransi. `script()`
membandingkan log kedua sisi persis **dan** mewajibkan substring
model hadir + substring terlarang (`"asing"`) absen — anti-vakum
yang tidak dimiliki wave15. Sink perekam GOT-patch menangkap
argumen panggilan keluar; `snap()`/`dumpState()` membandingkan
fabrikasi+global ternormalisasi. Cek mekanis: setiap indeks klaim
di-invoke (termasuk loop indeks ctor/dtor alias di `brw_emushader`
dan `brw2_texdb` D1/D2/D0) — tidak ada klaim tak-dipanggil.

Kelemahan sisa batch bersifat lokal, bukan pola: return sebagian
fungsi hanya kelas non-null (`brw2_texdb` CreateRaster/LoadInstance/
GetRWTexture/GetTexture), tertutup sebagian oleh log sink+snapshot
sesudahnya; satu seed per fungsi di case itu. Itu sedang, bukan
lemah.

### Wave19: pola seg-split, kuat, dengan satu catatan ketersediaan

Case wave19 sampel memakai helper seg (`gl2LightingStateSeg`,
`gl2EnvmapCustomSeg`, `pluginAccessorsSeg`, `runAppend`,
`runMatrices`): seg N menjalankan kode seg 0..N lalu berhenti,
klaimnya hanya simbol seg N. Diaudit per seg sampel: semua simbol
terklaim benar-benar dipanggil di seg-nya dengan sapuan nilai
termasuk di luar rentang/NaN/negatif dan snapshot state persis
(`cmpOut` rets+vals+bytes). Jadi seg-split **bukan inflasi** —
malah case seg akhir menjalankan lebih banyak dari klaimnya.
Catatan jujurnya soal ketersediaan, bukan bukti: crash/divergensi
di seg awal menggagalkan juga klaim seg akhir yang sebenarnya
sehat (satu case = satu vonis untuk semua klaimnya, dan
`apply_verified.py` menaikkan semua klaim case yang lulus).
`cmpOut` tidak punya model substring anti-vakum seperti `script()`,
tapi Out selalu terisi dari state hidup ter-seed (lights/material/
matriks/imm-array), jadi kesamaan vakum kosong tidak teramati
sebagai jalur realistis di sampel. INFERENSI untuk seg di luar
sampel.

## Klasifikasi 30 case sampel

| Case | Simbol | Kelas | Alasan ringkas |
|---|---:|---|---|
| batch/brw_p2vector | 2 | Kuat | null/not-started/self/copy + LoadDriverState + reentransi, model sink |
| batch/brw_lights_basic | 4 | Kuat | enable on/off berulang, close null, open sukses+gagal malloc, material 3 varian |
| batch/brw_rq_draw | 3 | Kuat | draw indexed/non-indexed sapuan mode, vertex-desc cursor, reentransi |
| batch/brw_emushader | 6 | Kuat | recompile, C1/C2, D1/D2 loop indeks, shutdown isi+kosong, mutasi |
| batch/brw_im3d | 4 | Kuat | script dasar+mutasi, sink+snapshot |
| batch/brw_baim2d | 3 | Kuat | idem |
| batch/brw_texturedb | 4 | Kuat | idem, skenario unload/delete/load |
| batch/brw_es2texture | 3 | Kuat | idem |
| batch2/brw2_texdb | 11 | Sedang | semua 11 di-invoke (D1/D2/D0 loop), tapi 4 return hanya non-null dan satu seed per fungsi; sink+dump menutup sebagian |
| batch2/brw2_p2 | 2 | Kuat | script dasar+mutasi |
| batch2/brw2_wrapped | 2 | Kuat | 4 format native × RQ/GL + reentransi |
| batch3/brw3_world | 7 | Kuat | sector plane/leaf/empty, node atomic/world, instance, render CB + reentransi |
| batch3/brw3_matfx | 7 | Kuat | script dasar+mutasi |
| batch3/brw3_custom | 10 | Kuat | script dasar+mutasi, 10/10 di-invoke |
| batch3/brw3_texdb | 6 | Kuat | script dasar+mutasi |
| batch4/brw4_chase_heap | 2 | Kuat | chase valid/nochange/invalid/null/stalac-fail; heap grow/nogrow/fail-old/fail-null |
| batch4/brw4_plant | 6 | Kuat | cache add existing/nounused/fail/ok, update 4 jalur, preupdate/update |
| batch4/brw4_emu_rq | 4 | Kuat | script dasar+mutasi |
| batch4/brw4_clump | 1 | Kuat | list/streamgeom/findfail + reentransi untuk 1 klaim |
| batch5/brw5_checkerror | 1 | Kuat | error 0/0x500/null, trap si di badan, mutasi+reentransi debug-break |
| batch5/brw5_texturecompare | 1 | Sedang | orakel fault saja (si=8/0/4096) — tapi terdokumentasi badan terlipat memang fault sebelum return comparator (dead code kedua sisi, header file); b-invalid sengaja tak diklaim. Bukti lengkap atas badan terlipat, bukan atas logika comparator sumber |
| wave19/nodename_pre_attach | 2 | **Lemah** | hanya jalur pre-attach: Get=null, Set no-op atas buffer sentinel. Jalur attach (strncpy 0x17+terminator, Get=frame+offset) tak terlatih; tidak ada case lain mengklaim Get/Set ini (w24_nodename mengklaim plugin ctor/copy/stream, bukan Get/Set) |
| wave19/memory_libc | 15 | Sedang | malloc/calloc/realloc/align sapuan ukuran+alignment+isi persis, Move identity; tapi 5 fungsi kosong hanya `check(true)` (dikeraskan, lihat bawah) dan return alokasi hanya non-null (wajar untuk allocator) |
| wave19/gl2_light_model | 13 | Kuat | lightmodel f/fv/i/iv termasuk pname diabaikan, lightfv semua pname+invalid, material semua face, alpha stack negatif |
| wave19/gl2_render_state | 4 | Kuat | 10 cap enable/disable/isEnabled + getFloatv 4 pname, queue snapshot |
| wave19/gl2_custom_shader | 7 | Kuat | water/second-color/texmatrix, custom set/get/uniform fake shader, encode pointer |
| wave19/gl2_texture_usage | 6 | Kuat | trilinear/detail/4444 sapuan 0/1/2/255, detail-tex null/valid/overflow |
| wave19/matrices | 19 | Kuat | 4 getter offset, mode/push/pop/mult/rotate/scale/translate/frustum/ortho termasuk degenerat Inf/NaN, aliasing, snapshot 4 stack tiap langkah |
| wave19/append_w19_c | 13 | Kuat | append color/texcoord/vertex/normal v-varian, snapshot imm-array persis tiap panggilan |
| wave19/plugin_accessors_w19_c | 4 | Kuat | render-cb null/custom, SetAlphaCB byte+tetangga utuh, dot 12 flagset+200 acak, dist 4 titik |

Hasil: per case **Kuat 26, Sedang 3, Lemah 1**; per simbol
**Kuat 143 (83%), Sedang 27 (16%), Lemah 2 (1%)**.

Ekstrapolasi ke 407 pasangan (INFERENSI, sampel 30/72 case):
lemah ±5 pasangan (plausibel 0–25; laju lemah per-case 1/30,
Wilson 95% ±1–17%), sedang ±64. Bandingkan wave15: ±56% lemah
dari sampelnya. Kesimpulan hostaudit lama bahwa ±183 lemah
terkonsentrasi di wave15 **bertahan**; keluarga batch+wave19 bukan
sumber inflasi berarti. Angka inflasi total RW tetap didominasi
wave15, bukan 407 pasangan ini.

## Case massal ≥10 simbol (antrean5 bagian kedua)

TERAMATI hitung ulang: **254 case** mengklaim ≥10 simbol, 5.785
instans klaim — tapi hanya **64 case / 902 klaim** yang simbolnya
masih belum-verified; 831 simbol belum-verified hanya terklaim
case massal (next-queue menulis 849, selisih dari batch20).
Case terbesar keseluruhan (events 200/104/103, hud3 134, tasks
108) semuanya **sudah verified** (0 klaim pending) — risiko
inflasinya retrospektif, bukan pending; audit ini menilai yang
pending. Terbesar pending: plugin_accessors 28, w22_pipes_ctors
28, w24_worldobj 24, events_compute_simple 23, w28_lights 23,
append_w19_e 20, w24_matfx 20, matrices 19, append_w19_b 19,
w24_pure_misc 19, w30_array_dtor_bare_ret 19.

Cek mekanis 64 case pending: setiap simbol terklaim muncul lagi
di file-nya di luar daftar klaim (dipanggil via string/tabel),
kecuali 2 nama terpotong string-concatenation di brw2_texdb dan
1 nama JNI dipanggil via nama pendek di case_batch5_osnv —
keduanya terverifikasi manual dipanggil. Tidak ada klaim
tak-dipanggil di populasi massal pending.

Sampel baca massal pending (12 case, tumpang tindih sampel RW di
atas untuk matrices/append/memory/texdb/custom): plugin_accessors
(kuat, seg penuh wave18), w22_pipes_ctors (sedang-kuat: ctor/dtor
alias C1/C2/D1/D2 banyak kelas, satu cmpOut gabungan),
w24_worldobj (kuat, dump per tahap), events_compute_simple
(sedang: driver 23 fungsi × taskType 200/aktif/tak dikenal,
fixture identik; 16 dari 23 activeType=-1 alias fungsi mengabaikan
taskType menurut source — jalur responsnya terlatih, variasi
inputnya sempit), w28_lights, append_w19_e, w24_matfx (keluarga
seg/driver yang sama dengan sampel RW, kuat), w30_array_dtor_
bare_ret (kuat untuk badannya: opcode ret + snapshot .rw bersih
per baris qualified, pairAt fail-closed), openal_efx_livecontext
(sudah fail-closed batch20), w34_gs_void_noargs (sedang-kuat:
8 pasang LIB/War forward + exception + service-null, log JNI
dibandingkan), oswrapper_stubs_sync (sedang: semaphore/mutex/
thread sungguhan; 3 stub bare-ret `check(true)` — dikeraskan),
alc1_backend_tables (sudah dikeraskan batch20: identitas slot).

Pola inflasi massal yang nyata bukan orakel dangkal, melainkan
**konsentrasi vonis**: satu pass menaikkan 10–28 simbol sekaligus
dan satu crash menggagalkan semuanya, sehingga hasil run sulit
diatribusikan per simbol (sama seperti split water/train-door
batch20). Itu risiko interpretabilitas + ketersediaan, bukan
bukti lemah per simbol — selama driver benar-benar memanggil tiap
simbol dengan snapshot sesudahnya, yang teramati di sampel.
Rekomendasi split hanya untuk driver gabungan terbesar pending
bila run pertama menunjukkan crash di sana (events_compute_simple,
w22_pipes_ctors, plugin_accessors seg-penuh), bukan split massal
membabi buta.

## Pengerasan yang dikerjakan langsung (host, tanpa klaim baru)

1. **`memory_libc` 5 fungsi kosong** (`CMemoryMgr::Init/Shutdown/
   LockScratchPad/ReleaseScratchPad/PrintFrequencies`, ledger 4 B
   tiap): `check(true, "memory empty fns returned")` diganti cek
   opcode `ret` (`0xD65F03C0`) kedua sisi per fungsi + panggilan,
   pola `w30_array_dtor_bare_ret`. File:
   `device-test/native/tests/test_wave19.cpp`.
2. **`oswrapper_stubs_sync` 3 stub** (`OS_ServiceCancelAd`,
   `OS_ServiceLocalNotificationAskPermission`,
   `WarBillingShutdown`, ledger 4 B): sama, ganti
   `check(true, "stub bare-ret kedua sisi")`. File:
   `device-test/native/tests/test_wave25.cpp`.

Verifikasi host: `g++ -std=c++17 -fsyntax-only -I
device-test/native` bersih untuk kedua file. BELUM TERBUKTI di
perangkat (ADB mati): opcode rev diasumsikan `ret` polos dari
badan kosong source + ukuran ledger orig 4 B; bila compiler rev
mengeluarkan instruksi lain, case akan FAIL jujur di run pertama,
bukan pass vakum — itu perilaku yang diinginkan, baca firstFail
"bare ret opcode" sebagai temuan itu.

## Yang sengaja tidak dikerjakan / rekomendasi integrator

- **`nodename_pre_attach` (2 simbol lemah)** tidak dikeraskan di
  sini: jalur attach butuh `gPluginOffset` terisi, yang static
  lokal tanpa simbol di kedua sisi; jalan sahnya openEngine +
  `NodeNamePluginAttach` per sisi (pola w24_nodename
  `setupWorld`) atau ekspor offset `_ZL13gPluginOffset` di build
  rev + padanan orig — keduanya pekerjaan infra, bukan edit
  lokal aman. Sampai itu ada, dua simbol ini kandidat tier-bukti
  lemah di notes ledger saat apply (antrean3), atau tahan klaimnya
  dari run pertama. Jangan klaim jalur attach dari case ini.
- `brw5_texturecompare` dibiarkan: fault-oracle-nya terdokumentasi
  jujur di header file termasuk unchecked b-invalid; menaikkan
  labelnya bukan wewenang audit ini.
- Tidak ada split case massal, tidak ada klaim baru/hilang,
  ledger tidak disentuh. Multiset klaim sebelum/sesudah pengerasan
  identik (hanya badan case berubah).
