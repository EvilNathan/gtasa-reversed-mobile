# Spot-audit kualitas adapter pending RenderWare — host, read-only (HEAD 5fa58a9)

Audit kejujuran, bukan pencarian kesalahan: menilai apakah A/B case
pending benar-benar membandingkan output original vs reversed dengan
input bervariasi, atau lemah (empty-state saja, hanya non-null, input
tunggal trivial, klaim banyak simbol dari panggilan dangkal).
Tidak ada file tracked diubah, tidak ada build/run/commit, perangkat
tidak disentuh. Satu-satunya file yang ditulis adalah laporan ini.

## Populasi dan metode (TERAMATI, dihitung dari repo)

- Ledger: RenderWare 2.341 baris, 818 verified, **1.523 belum
  verified** (semua `reversed`, mangled unik 1.523).
- Klaim adapter = daftar simbol `DT_TEST(...)` di
  `device-test/native/tests/*.cpp` (regex sama dengan
  `device-test/tools/gen_includes.py`; klaim `mangled@0xADDR`
  dihitung sebagai mangled-nya).
- Populasi audit: **646 case** yang mengklaim ≥1 simbol RenderWare
  belum-verified; **1.588 pasangan case-simbol**; **1.522 dari 1.523**
  simbol sisa sudah diklaim (yang belum: `_rwOpenGLRasterRenderFast`,
  12 byte). Jadi "pending" di sini praktis = seluruh sisa RenderWare:
  kalau semua case lulus, RenderWare naik 818 → 2.340/2.341.
- 42 simbol diklaim >1 case (terbesar `__cxx_global_array_dtor`
  qualified ×25). `apply_verified.py` menaikkan simbol bila **satu
  saja** case pengklaimnya lulus, jadi klaim duplikat tidak saling
  menguatkan secara otomatis — case terlemah yang lulus menentukan.
- Komposisi populasi timpang: `test_wave15_rw.cpp` = 325 case
  (50,3% case) tapi hanya 325 pasangan (20,5%), satu simbol per case,
  driver generik. Sisanya 321 case / 1.263 pasangan, didominasi case
  multi-simbol tulisan tangan (`test_wave22.cpp` 46 case/301
  pasangan, `test_wave19.cpp` 21/212, `test_wave24.cpp` 16/172,
  batch renderware ±195 pasangan, gelombang `script()` satu-simbol).
- Sampel: **30 case acak** dari 646, seed tetap `20261219`
  (`random.sample` Python atas daftar terurut file), dibaca utuh
  termasuk helper/driver yang dipanggilnya. Hasil sampel: 16 case
  wave15 + 14 case lain, mencakup 80 simbol pending. Sampel acak
  per-case memang menghasilkan mayoritas wave15 — itu cerminan
  populasi case, bukan pilihan auditor.

## Kriteria klasifikasi

- **Kuat**: beberapa skenario/branch berbeda, perbandingan persis
  atas return + efek samping (state/log sink/stream byte), dan ada
  penjaga anti-vakum (model substring wajib, atau input hidup yang
  membuat no-op reversed pasti berbeda dari original).
- **Sedang**: A/B persis dan sungguhan, tapi sempit — satu fixture,
  1–2 iterasi, variasi skalar kecil, sebagian efek tak teramati
  (global, isi heap), atau satu simbol dalam case hanya disentuh
  jalur kosongnya. Bukti nyata, cakupan parsial.
- **Lemah**: yang dibandingkan pada dasarnya kosong/trivial —
  list kosong sehingga callback tak pernah jalan, return hanya
  kelas non-null, lookup pada state yang tak di-seed, input
  degenerat yang membuat badan fungsi nyaris no-op di kedua sisi.
  Lulus case seperti ini menaikkan `verified` melebihi buktinya.

## Temuan driver wave15 (16/30 sampel)

Driver generiknya sendiri tidak asal-asalan: fixture objek asli
(material/atomic/geometry/clump/frame/texture/dict/camera/light/
world) di-seed per sisi, snapshot sesudah panggilan lebar
(aux 0x2000 byte + kepala 11 objek + stream byte/posisi + cbCount +
out/fout/str, `test_wave15_rw.cpp:1211` dst), dan return
dinormalisasi per kelas (`ptrClass`, baris 1047). Kelemahannya
struktural, tiga hal:

1. **Variasi input nyaris nol.** `runEntry` menjalankan 2 iterasi
   (baris 1244), tapi fixture di-seed identik tiap iterasi; yang
   berubah hanya argumen `I` (skalar 0,1,2,1 — baris 1108) dan `F`.
   Entry tanpa `I`/`F` — 13 dari 16 sampel wave15 — menjalankan
   input yang persis sama dua kali. Itu satu data point, bukan dua.
2. **Lane pointer dimask.** `expectNorm` (baris 1075) memask lane
   8-byte yang pointer-like di kedua sisi; return heap apa pun
   menjadi satu kelas "non-null" (`0xB003`); `ptrLane` hanya dicek
   null-vs-non-null. Isi objek heap hasil create/convert dan global
   pipeline/store tidak masuk snapshot.
3. **Tanpa model anti-vakum.** Tidak ada ekspektasi nilai; kesamaan
   kedua sisi pada input degenerat (list kosong, dict tak ter-seed,
   matriks identitas yang sama untuk dua argumen) lulus diam-diam.
   Bandingkan `script()` gelombang 42+ (`test_wave42.cpp:619`):
   log kedua sisi harus persis sama **dan** memuat substring model
   wajib, persis untuk mencegah lulus vakum seperti ini.

Di luar wave15, pola sebaliknya: case multi-simbol wave22/24/27
membangun skenario berurutan dengan dump state ternormalisasi
(`cmpOut`), dan case `script()` satu-simbol menyapu nilai
termasuk di luar rentang dengan sink perekam + model wajib.
Tidak ditemukan case sampel yang mengklaim simbol yang tidak
dipanggilnya; alias D1/D2 pada `w22_texdb_dtors` masing-masing
dipanggil terpisah. Klaim-banyak-dari-satu-panggilan-dangkal
tidak teramati di sampel.

## Klasifikasi 30 case sampel

| # | Case (file:baris) | Simbol | Kelas | Alasan ringkas |
|---|---|---:|---|---|
| 1 | wave15/rw15_matfx_28 (wave15:2029) `RpMatFXMaterialSetUVTransformMatrices` | 1 | Lemah | Dua argumen matriks = matriks identitas fixture yang sama (setup enrich bahkan sudah memanggil fungsi ini dengan argumen sama); salinan matriks masuk struct effect di heap yang tak di-snapshot; teramati praktis hanya return = material. Input identik 2 iterasi. |
| 2 | wave15/rw15_matfx_37 (wave15:2056) `_rpMatFXPipelinesCreate` | 1 | Lemah | Tanpa argumen, badan 260 byte; teramati hanya return non-null + snapshot fixture yang tak berubah. Isi pipeline/global tak teramati. |
| 3 | wave15/rw15_multitex_31 (wave15:2176) `RpMTEffectDictForAllEffects` | 1 | Lemah | Aux dict di-seed `effectList` self-linked kosong (`seedView` baris 484), jadi callback tak pernah jalan (cbCount 0=0) dan return = dict. Empty-state murni; loop iterasi tak teruji. |
| 4 | wave15/rw15_uvanim_11 (wave15:2242) `RpUVAnimLinearKeyFrameDataInitFromMatrix` | 1 | Sedang | Output keyframe di aux dibandingkan persis, tapi satu matriks saja (identitas), diulang identik. |
| 5 | wave15/rw15_uvanim_20 (wave15:2269) `RpUVAnimLinearKeyFrameAdd` | 1 | Lemah | Tiga aux view di-seed pola yang sama persis; interpolasi antar nilai yang sama membuat kesalahan rumus tak terlihat. Return void; yang dibandingkan hanya aux hasil interpolasi trivial. |
| 6 | wave15/rw15_skin_07 (wave15:2329) `RpSkinGetVertexBoneIndices` | 1 | Sedang | Getter 8 byte; return dibandingkan sebagai offset persis ke dalam aux, jadi offset field terbukti. Satu input, tapi untuk getter sebesar ini itu nyaris seluruh perilakunya. |
| 7 | wave15/rw15_skin_27 (wave15:2389) `_rpSkinPipelinesCreate` | 1 | Lemah | Argumen bervariasi (0 lalu 1), tapi teramati hanya return non-null; pipeline hasil create di global/heap tak di-snapshot. |
| 8 | wave15/rw15_skin_34 (wave15:2410) `_rpSkinPrepareAtomicMatrixWorldSpace` | 1 | Sedang | Komputasi matriks sungguhan atas atomic/skin/hierarchy ter-seed, hasil di aux + kepala atomic dibandingkan persis. Satu fixture, matriks nyaris identitas. |
| 9 | wave15/rw15_hanim_40 (wave15:2548) `RtAnimInterpolatorAddSubInterpolator` | 1 | Sedang | Mutasi linkage di aux teramati persis, tapi tiga view interpolator di-seed identik dan hanya satu skenario. |
| 10 | wave15/rw15_handy_25 (wave15:2650) `RpAtomicConvertGeometryToTS` | 1 | Sedang | Atomic+geometry asli (4 vert/2 tri), kepala atomic/geometry dibandingkan; geometry TS hasil konversi di heap hanya teramati non-null. Satu fixture. |
| 11 | wave15/rw15_handy_35 (wave15:2680) `RwIm2DRenderIndexedPrimitive_BUGFIX` | 1 | Lemah | Tail-call 4 byte ke render; verts/indices tidak masuk snapshot dan efek render tak teramati. Yang dibandingkan hanya kelas return, meski skalar bervariasi. |
| 12 | wave15/rw15_txd_07 (wave15:2713) `CTxdStore::TxdStoreFindCB` | 1 | Lemah | Satu lookup `"test"` pada database global yang tak di-seed isi teksturnya; jalur yang teramati praktis miss/kosong di kedua sisi (INFERENSI dari seeding: tidak ada tekstur bernama itu yang didaftarkan). |
| 13 | wave15/rw15_txd_25 (wave15:2767) `CheckVideoCardCaps` | 1 | Sedang | Badan 8 byte `return true`; return dibandingkan persis, itu seluruh perilaku teramatnya. Trivial tapi lengkap; risiko inflasi nyaris nol. |
| 14 | wave15/rw15_txd_41 (wave15:2815) `CreateTxdImageForVideoCard` | 1 | Sedang | Return `true` persis; efek sampingnya (alokasi `CDirectory(5000)` yang di-leak) tak teramati, jadi argumen konstruktor tak terbukti. |
| 15 | wave15/rw15_world_11 (wave15:2854) `RpBuildMeshGeneratePreprocessTriStrip` | 1 | Lemah | Wrapper 12 byte ke `TriStripMeshGenerate(mesh,1,1)`; mesh header hasil di heap hanya teramati non-null, isi tri-strip tak dibandingkan. Satu mesh 2 segitiga. |
| 16 | wave15/rw15_world_26 (wave15:2899) `_rpSizeWorldRights` | 1 | Lemah | Aux build-mesh dipakai sebagai `RpWorld*` degenerat; return int (0/8) dibandingkan persis tapi hanya satu keadaan pipeline semu, argumen offset/size memang diabaikan badan fungsi. |
| 17 | w22pipe/w22_pipe_lifecycle (wave22:1818) | 6 | Sedang | 3 set parameter free-list teramati lewat globals, create/destroy pipeline kosong dengan dump, jalur null, `RxRenderStateVectorDestroy` null+alokasi. Kuat untuk lifecycle, tapi `PipelineCalcNumUniqueClusters` hanya pada pipeline kosong (0 cluster) dan trample-check 4 byte — dua simbol itu lemah di dalam case yang sama. |
| 18 | w22pipe/w22_pipe_build (wave22:1892) | 11 | Kuat | Skenario bangun pipeline penuh: lock/unlock + jalur error, AddFragment/AddPath/DeletePath/ReplaceNode/DeleteNode, entry point, FindByName (ketemu/tidak/dari node), FindByIndex 0/1/2/99, unlock gagal (orphan), dump pipeline + urutan log callback tiap tahap. Tiap simbol dipanggil langsung berkali-kali. |
| 19 | w22rq/w22_rq_shader (wave22:3976) | 6 | Kuat | `Apply` disapu numVals 0–5 × uniformID −2..5 × dirty/clean; `Select` atas shader fabrikasi bervariasi + select kedua saat clean; `SetBonesConstant` 0/1/4 bone acak; byte queue dibandingkan. `RQCreateShader`/`RQDrawIndexed` satu skenario masing-masing, tertutup kekuatan sisanya. |
| 20 | w22texdb/w22_texdb_dtors (wave22:4407) | 8 | Sedang | Container owns 0/1, TDBArray kosong/berisi, TextureDatabase fabrikasi penuh (2 kategori, 2 entry, thumbs, toFree) untuk D1/D2 dengan dump field sesudahnya. Titik lemah: D0 hanya dicek tidak crash (`o.ret(1)`), operator-delete tak teramati. |
| 21 | w22vis/w22_vis_render_vehicle (wave22:6841) | 13 | Kuat | Matriks jarak {0,75,500,1500,2500} × id flag 7 nilai untuk CB hi-detail/train/big/alpha, alpha 128, daftar alpha penuh (20 insert), heli/tail 4 jarak. Teramati return, log node, id, alphaModulate, isi dua list. |
| 22 | wave24/w24_hanim (wave24:2104) | 9 | Kuat | Sembilan simbol `_ZL` HAnim: ctor, read hierarchy 3 node dari stream, size, write (byte stream dibandingkan), link frames + single-frame link, copy ke frame baru, read versi buruk, dtor, close; dump hierarchy ternormalisasi tiap tahap. Satu bentuk hierarchy. |
| 23 | wave27/w27_p2define (wave27:2757) | 4 | Kuat | `_NodeClone` ±cluster + free def editable; `_NodeCreate` 2 def + 3 varian error (numOutputs/numClusters/maxNodes) dengan kode error; realloc grow+shrink dengan offset semua pointer; topsort diamond tak berurutan. |
| 24 | wave42/w42_rq_blend_func (wave42:736) | 1 | Kuat | 9 pasangan src/dst termasuk di luar rentang dan quirk separate; argumen GL sink + cursor persis, model substring wajib. |
| 25 | wave42/w42_rq_ib_update (wave42:1189) | 1 | Sedang | Size 0 (tanpa GL, field utuh) dan 8 (byte `glBufferData` + usage + sizefield + cursor persis). Hanya dua ukuran, satu pola data. |
| 26 | wave44/w44_set_use_gpu (wave44:1261) | 1 | Kuat | Setter 16 byte disapu 0,1,2,255,0; global hasil + sharing/cur tak berubah + nol sink. Lengkap untuk ukuran badannya. |
| 27 | wave67/w67_raster_clear (wave67:763) | 1 | Kuat | 3 skenario ukuran/warna/return stub (640×480, 17×9, negatif/nol); argumen rect+colour sink persis + model wajib + larangan substring. |
| 28 | wave68/w68_image_attempt (wave68:958) | 1 | Kuat | Tiga branch: ada+read berhasil, ada+read null, tidak ada (decoy utuh); return ter-tag + field image + larangan panggilan. |
| 29 | wave74/w74_tile_archive (wave74:1331) | 1 | Kuat | 5 skrip: data null, salin BGR bukan terakhir, tile terakhir (tulis stream + memset nol), crop aspek, x di luar + tileH 0; byte dst dan stream persis. |
| 30 | wave81/w81_render_entity (wave81:1822) | 1 | Kuat | Badan 652 byte, 8 skrip branch: rwObject null, non-fade outdoor/indoor, fade atomic, fade clump tipe 5/0, alpha negatif, BIG building pLod ±entity lain; log sink + flags persis. Satu jarak per branch. |

## Hasil sampel

Per case (30): **Kuat 11, Sedang 10, Lemah 9**.
Per simbol pending dalam sampel (80): **Kuat 49 (61%), Sedang 22
(28%), Lemah 9 (11%)** — beda besar karena case kuat cenderung
multi-simbol dan case lemah semuanya satu-simbol wave15.

Pola teramati, bukan kebetulan sampel kecil saja:

- Semua 9 case lemah adalah wave15; wave15 sampel: 0 kuat,
  7 sedang, 9 lemah. Non-wave15 sampel: 11 kuat, 3 sedang, 0 lemah.
- Kelemahan wave15 bukan "tidak membandingkan apa-apa" — snapshot-nya
  lebar — melainkan input degenerat/identik dan efek utama yang
  jatuh di wilayah tak teramati (heap/global/render). Case sedang
  wave15 (getter, init-from-matrix, prepare-matrix) adalah bukti
  A/B nyata satu-fixture.
- Case tulisan tangan sesudah wave15 secara konsisten lebih kuat
  dari yang dibutuhkan label `verified`: sapuan nilai, jalur error,
  sink perekam, model anti-vakum. Inflasi bukan masalah gelombang
  itu, setidaknya di sampel.

## Estimasi risiko inflasi bila semua lulus (INFERENSI)

Ekstrapolasi stratifikasi dua lapis (wave15 vs non-wave15) atas
1.588 pasangan case-simbol, memakai laju sampel per lapis
(wave15 per simbol: 0/7/9 dari 16; non-wave15: 49/15/0 dari 64):

| Kelas | Estimasi pasangan | % |
|---|---:|---:|
| Kuat | ±967 | 61% |
| Sedang | ±438 | 28% |
| Lemah | ±183 | 12% |

Artinya: bila seluruh 646 case lulus di perangkat dan semua
1.522 simbol naik ke `verified`, diperkirakan **±180 simbol
(plausibel 110–300) naik atas bukti lemah** — empty-state,
non-null saja, atau input degenerat — dan ±440 lagi atas bukti
sedang satu-fixture. Itu ±12% dari kenaikan RenderWare, atau
±1% dari total ledger 18.265. Bukan inflasi massal: mayoritas
klaim pending (±61%) ditopang A/B yang sungguhan bervariasi,
dan tidak ditemukan klaim vakum total (simbol diklaim tanpa
dipanggil) di sampel.

Ketidakpastian yang harus menyertai angka itu:

- Sampel 30 case: laju lemah per-case 9/30, interval Wilson 95%
  ±17–48%. Lapis wave15 9/16 lemah (Wilson ±33–77%) → 107–250
  simbol lemah dari wave15 saja. Lapis non-wave15 0/14 case lemah
  bukan bukti nol: batas atas Wilson ±22% per case.
- Keluarga besar yang tak tersampel sama sekali: batch renderware
  (±195 pasangan), wave19 (212), wave18/wave28 multi-simbol.
  Ekstrapolasi mengasumsikan mereka sekelas wave22/24/27 yang
  tersampel; itu asumsi, bukan teramati. Audit lanjutan termurah:
  sampel khusus batch+wave19.
- Sebaliknya wave15 mungkin punya entry lebih kuat dari sampel
  (entry stream write/read membandingkan byte stream); sampel
  16 dari 325 tidak menangkapnya, jadi 0 kuat untuk wave15 adalah
  laju sampel, bukan vonis file.
- "Semua lulus" hipotetis: riwayat wave15 di header filenya
  sendiri mencatat crash setup massal sampai triage r19
  (7 PluginAttach lulus, sisanya crash), jadi sebagian klaim
  lemah mungkin tidak pernah lulus apa adanya. Risiko inflasi
  nyata hanya terwujud untuk case lemah yang benar-benar lulus.
- Klasifikasi sedang/lemah adalah penilaian auditor atas cakupan,
  bukan pengukuran branch coverage; dua auditor bisa menggeser
  beberapa case perbatasan (mis. #14, #17, #20, #25).

## Rekomendasi (untuk integrator, bukan dikerjakan di sini)

1. Jangan turunkan label gelombang kuat; masalahnya terkonsentrasi
   di driver generik wave15 (325 simbol, ±56% lemah menurut sampel).
2. Sebelum run perangkat besar, perkuat entry wave15 yang polanya
   lemah: isi list dict sebelum ForAll, matriks berbeda untuk dua
   argumen setter, seed tekstur untuk lookup TXD, snapshot isi
   heap/global hasil create — atau tambahkan model substring
   anti-vakum ala `script()` ke `runEntry`.
3. Alternatif kebijakan yang lebih murah: biarkan case wave15
   lulus apa adanya, tapi catat tier bukti di notes ledger saat
   `apply_verified.py` menaikkan simbol dari case driver generik,
   supaya `verified` wave15 tidak dibaca setara `verified`
   wave22/42.
4. Audit sampel kedua khusus batch renderware + wave19 sebelum
   mengutip angka inflasi total ke mana pun; dua keluarga itu
   ±407 pasangan yang belum tersentuh sampel ini.
