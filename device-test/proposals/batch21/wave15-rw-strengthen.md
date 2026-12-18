# Batch21 antrean3 — perkuat entry lemah wave15 RenderWare

HEAD `f917381`, host saja: ADB mati, tidak ada perangkat, tidak ada
commit, **verified tidak diubah** (tetap 12.636/18.265; ledger tidak
disentuh, `git diff -- ledger/` kosong). Basis:
`proposals/hostaudit-renderware.md` (sampel 30 case, wave15 9/16
lemah, ekstrapolasi ±183) dan `proposals/batch19/next-queue.md`
antrean #3. Label TERAMATI / INFERENSI / BELUM TERBUKTI.

Yang dikerjakan slice ini, dua-duanya jalur antrean #3 sekaligus:

1. **Audit penuh 325 entry belum-verified** (bukan sampel) +
   klasifikasi tier bukti per entry sesudah hardening di bawah:
   **L (lemah) 119, S (sedang) 134, S+ (sedang-kuat) 72**.
   Tabel mesin: `proposals/batch21/wave15-tiers.csv`
   (case, mangled, tier, pola) untuk notes `apply_verified.py`.
2. **Hardening orakel/seed pola-jelas** di satu file kode,
   `device-test/native/tests/test_wave15_rw.cpp` (+337/−30 baris):
   menutup blind spot yang membuat sebagian entry lemah, tanpa
   klaim baru — multiset `DT_TEST` (grup, case, simbol) identik
   sebelum/sesudah (dicek skrip), 332 case entry tetap.

## Populasi (TERAMATI, hitung ulang HEAD ini)

- `test_wave15_rw.cpp`: 332 entry, 1 simbol/case, 8 keluarga
  (matfx 46, multitex 42, uvanim 33, skin 40, hanim 49, handy 39,
  txd 43, world 40). 7 PluginAttach sudah `verified`; **325
  `reversed`** adalah populasi audit. Tidak ada simbol wave15 yang
  diklaim case lain, jadi tier case ini menentukan bukti
  kenaikannya sendirian.
- 223/325 entry tanpa argumen `I`/`F`: dua iterasi `runEntry`
  menjalankan input yang persis sama (temuan hostaudit #1 tetap
  berlaku; hardening di bawah tidak menambah variasi iterasi —
  lihat sisa risiko).
- 41 entry dengan ≥2 argumen aux, 27 entry tanpa argumen,
  53 entry return void.

## Hardening yang diterapkan (orakel/seed, bukan klaim)

Semua perubahan fail-closed arahnya: orakel lebih ketat atau input
lebih hidup; tidak ada check lama yang dilonggarkan. Risiko jujur
di §Risiko.

1. **Snapshot buffer skalar fixture.** `mat4/mat4b/vec/vec2/
   sphere/bbox/verts/indices/raster` kini dibandingkan persis.
   Sebelumnya out-param yang ditulis ke buffer itu tidak teramati
   sama sekali (mis. `RpClumpGetBoundingSphere` sphere-out,
   `SkinGetBonePositionsToTable` vec-out). 12 entry berkinds
   `m/v/o/b/x/u/R` langsung terbantu; sisanya ikut terjaga dari
   penulisan liar ke buffer fixture.
2. **Log stub perekam dibandingkan** (id + argumen ternormalisasi
   ptrClass: fixture offset persis, heap/fungsi satu kelas,
   skalar persis). `g_log` sebelumnya dibersihkan lalu dibuang;
   entry render/defined-state (`DefinedState`, `DefinedState2d`,
   `_rpMatFXOpenGLAllInOneRenderCB`, `DefaultRender`,
   `SetupDualRenderState`) dibandingkan hanya dari kelas return.
   Catatan: argumen yang bit-pattern float-nya pointer-like
   terlipat ke kelas heap di kedua sisi — kehilangan beda, bukan
   false-fail.
3. **Lane pointer di aux/kepala objek dinormalisasi ke tag
   ptrClass saat capture** (identitas/offset fixture persis, heap
   satu kelas), menggantikan mask `expectNorm` yang menyamakan
   lane apa pun yang pointer-like di kedua sisi. Setter yang
   menyimpan objek fixture yang salah (atau aux view di tempat
   objek heap) kini gagal, bukan lulus. `ptrLane` out juga naik
   dari cek nullness ke ptrClass persis.
4. **Argumen berulang berbeda objek.** Pemakaian kedua kinds
   `M/T/D/f/m/s/v` mendapat `mat2/tex2/dict2/child/mat4b`
   (non-identitas)/`str2 "other"`/`vec2`, bukan pointer yang sama.
   Menutup pola sampel #1 hostaudit (`SetUVTransformMatrices`
   dua matriks identitas yang sama) dan sekelasnya: `TT`
   (SetupBumpMapTexture, TextureMaskCreate), `MM`
   (ReplaceOldMaterialWithNewMaterial), `DD` (SetTxdParent),
   `ss` (AddTxdSlot, TxdStoreLoadCB), `vv`
   (GenericMatrixBlend). Kepala mat2/tex2/dict2 ikut snapshot.
5. **Aux view 1/2 berbeda payload.** Pola float, nama
   (`test`→`other`), dan payload keyframe animasi (sebelumnya
   nol semua — interpolasi rumus apa pun menghasilkan nol di
   kedua sisi) kini berbeda per view; hitungan/list/layout
   invarian tidak berubah. 41 entry ≥2 aux (copy/blend/add/
   interpolate/AddSubInterpolator dst.) tidak lagi lulus atas
   input identik yang kesalahan rumusnya saling meniadakan
   (pola sampel #5/#9).
6. **List MTEffectDict berisi + model anti-vakum.** View dict
   untuk `ForAllEffects`/`FindNamedEffect`/`DictStreamGetSize`/
   `DictStreamWrite` membawa 2 effect ter-link (pertama bernama
   `test`; layout `effectList` 0x00, `dictLink` 0x28 dari
   `MultiTexEffect.h`), bukan list kosong self-linked (pola
   sampel #3). Check model: `ForAllEffects` wajib cbCount==2 di
   kedua sisi, `FindNamedEffect` wajib hit persis effect pertama
   (aux+0x400), `ForAllDictionaries` wajib cbCount≥1. Jalur
   destroy/add/remove sengaja tetap list kosong: effect hidup di
   dalam blok aux, destroy akan free pointer interior.
7. **Probe getter untuk state heap-extension.** Setter material
   MatFX (14 entry) menulis ke effect data di heap di luar kepala
   material — sebelumnya hanya kelas return yang dibandingkan,
   dan enrich bahkan sudah menyetel nilai yang sama. Kini sesudah
   entry, getter pasangannya dipanggil sebagai setup tak
   terklaim dan hasilnya dibandingkan (kelas pointer/float/mode
   dual persis). Isi dua matriks UVTransform (setter maupun
   getter) disnapshot 0x40×2, bukan hanya non-null. Entry
   material UVAnim (7: SetUVAnim/SetInterpolator/SetCurrentTime/
   Add/SubAnimTime/ApplyUpdate) diprobe kepala interpolatornya
   lewat `RpMaterialUVAnimGetInterpolator`.

Verifikasi host: compile syntax-only bersih host g++ dan arm64
`aarch64-linux-android26-clang++ -Wall -Wextra` (satu warning
`unused parameter n` lama, bukan dari perubahan ini). Tidak ada
build APK, tidak ada run perangkat — perilaku di perangkat
BELUM TERBUKTI, termasuk apakah check baru mengubah pass jadi
fail karena divergensi nyata atau asumsi setup (lihat Risiko).

## Tier bukti 325 entry (sesudah hardening)

Definisi (sengaja tidak ada tier "Kuat": driver generik satu
fixture tidak setara case tulisan tangan wave22/42):

- **S+ sedang-kuat**: A/B persis atas nilai yang pada dasarnya
  seluruh perilaku teramat entry itu (getter offset/nilai persis,
  stream-write byte persis, trivial return-true/8-byte lengkap),
  tetap satu fixture.
- **S sedang**: A/B persis dan sungguhan atas state hidup
  ter-seed (termasuk probe getter dan log stub), cakupan parsial:
  satu fixture, sebagian efek/global tak teramati, branch tak
  disapu.
- **L lemah**: yang dibandingkan pada dasarnya kosong/trivial —
  list/frustum kosong, lookup miss, stream-read chunk-nol,
  return heap/global non-null saja, efek utama di global/file/
  render yang tak teramati. Lulus entry L menaikkan `verified`
  melebihi buktinya; tier-nya wajib tercatat di notes ledger.

| Keluarga | n | L | S | S+ |
|---|---:|---:|---:|---:|
| matfx | 45 | 8 | 23 | 14 |
| multitex | 41 | 15 | 18 | 8 |
| uvanim | 32 | 5 | 24 | 3 |
| skin | 39 | 13 | 13 | 13 |
| hanim | 48 | 17 | 25 | 6 |
| handy | 39 | 8 | 16 | 15 |
| txd | 42 | 24 | 8 | 10 |
| world | 39 | 29 | 7 | 3 |
| **Total** | **325** | **119** | **134** | **72** |

Konsentrasi L bukan acak: world (29/39) dan txd (24/42) —
mesh-heap, stream-read, dan pool/global CTxdStore memang di luar
jangkauan fixture ini; matfx/uvanim/handy kini mayoritas S/S+
sesudah probe dan argumen berbeda.

Entry L per pola (case `rw15_<fam>_<idx>`, daftar penuh + mangled
di CSV):

- **stream-read-nol (19)**: stream baca 512 byte nol, hanya jalur
  chunk-gagal yang terlatih — matfx_39, multitex_33/35,
  uvanim_18/30, skin_31/35, hanim_32/36, txd_28–31,
  world_16/22/23/24/28/29.
- **global/file-tak-teramati (29)**: setter/getter global, pool,
  registry, atau file yang efeknya tak masuk snapshot —
  matfx_17/36, multitex_04/08/19/24, uvanim_13, skin_12/21,
  hanim_16/17/24/35/38, txd_01/09/10/12/13/18–23/35,
  world_01/02/04.
- **create-heap/global (17)**: return non-null saja, isi objek/
  pipeline hasil create tak teramati — matfx_33/37/38,
  multitex_01/02/26/27/28, uvanim_14, skin_23/26/27,
  hanim_25/26/27/29/30.
- **destroy/close-global (14)**: free/global tak teramati —
  matfx_44, multitex_39/41, skin_37/38/39, hanim_46/47/48,
  txd_38/39, world_37/38/39.
- **mesh-heap (11)**: header mesh hasil generate di heap tak
  teramati, input build-mesh satu fixture 2 segitiga —
  world_06–13/27/32/33.
- **getter-heap-nonnull (11)**: return extension/pipeline heap
  hanya kelas non-null — matfx_02, multitex_10, uvanim_02,
  skin_01/03/05, hanim_02/09, handy_01/02/03.
- **render/file (6)**: txd_36/40/42, world_34/35/36.
- **lookup-miss (5)**: multitex_06, handy_15, txd_02/03/07
  (pool/current-dict tak di-seed isi bernama `test`).
- **tail-render (4)**: handy_35–38 (Im2D BUGFIX 4 byte).
- **forall-frustum-kosong (3)**: world_18/19/20 (clump tak masuk
  world; callback praktis tak jalan).

Perbandingan dengan estimasi lama: hostaudit mengekstrapolasi
±183 lemah dari sampel 16 case wave15 (interval lebar, sebelum
hardening apa pun). Audit penuh sesudah hardening menghitung
**119 L dari 325 (37%)**; pola yang ditutup hardening (setter
heap-extension 21, input identik ≥2 aux 41 sebagian, list dict
kosong 4, out-param/log tak teramati) menjelaskan selisihnya
secara arah (INFERENSI — angka pra-hardening per entry tidak
dihitung ulang, jadi jangan kutip selisihnya sebagai pengukuran).
Sisa L terkonsentrasi di pola yang butuh fixture/infra baru,
bukan pengetatan orakel lagi (lihat Usulan lanjutan).

Kasus batas yang disadari (penilaian auditor, bisa digeser
koordinator): `RpUVAnimDestroy`/`RpMTEffectDestroy` S karena
refCount di aux teramati turun, destroy lain L; empat
`CTxdStore::Load/StartLoad/FinishLoadTxd` S+ karena badannya
`return true` utuh (TERAMATI di source rev, 8 byte); getter
heap yang enrich-nya menjamin non-null tetap L meski null-vs-
non-null per iterasi adalah bukti tipis nyata.

## Pemakaian tier saat apply (usulan, belum diterapkan)

`apply_verified.py` (batch20) belum menulis tier. Usulan untuk
integrator, satu slice kecil terpisah agar tidak tabrakan dengan
pemilik file itu: saat case grup `wave15` menaikkan simbol, baca
`wave15-tiers.csv` dan tambahkan `; wave15 tier=L|S|S+ (batch21)`
ke notes baris overrides. Tanpa itu, `verified` dari 119 entry L
akan terbaca setara verified wave22/42 — persis inflasi yang
antrean #3 mau cegah. Alternatif kebijakan yang lebih keras
(keputusan koordinator/Farhan, bukan slice ini): tahan kenaikan
tier L sampai fixture-nya diperkuat, naikkan hanya S/S+.

## Risiko hardening (BELUM TERBUKTI di perangkat)

- **Check model anti-vakum bisa fail karena asumsi setup, bukan
  divergensi**: `ForAllDictionaries` cbCount≥1 mengasumsikan
  DummyDict terdaftar di dictList global sesudah
  `_rpMTEffectOpen` (INFERENSI dari source rev); `FindNamedEffect`
  hit mengasumsikan layout list persis seperti header rev di
  kedua sisi. Kalau run pertama menunjukkan fail di kedua sisi
  sama, itu asumsi penulis yang salah — longgarkan check modelnya,
  jangan baca sebagai bug rev.
- **Log stub**: rev yang memanggil fungsi internal langsung
  (bukan lewat tabel stdFunc engine) akan berbeda log-nya dari
  orig meski perilakunya setara — fail tercatat untuk triase,
  bukan bukti divergensi semantik.
- **Normalisasi lane**: entry yang secara sah mengembalikan
  salinan heap di satu sisi dan pointer fixture di sisi lain kini
  fail. Arahnya fail-closed; triase per case.
- **Objek kedua + probe getter** menambah panggilan setup
  (create mat2/tex2/dict2, getter probe) di jalur yang riwayatnya
  crash setup massal sampai r19. Breadcrumb `seed-second-objects`
  ditambahkan; probe berjalan sesudah `entry-done`. Crash baru di
  titik itu akan terlokalisasi dari crumb terakhir, tapi tetap
  BELUM TERBUKTI sampai run berikutnya.
- Variasi iterasi tidak ditambah: 223 entry tetap satu data
  point efektif. Menambah variasi fixture iter-2 (mis. matriks/
  nama/skalar beda) adalah pekerjaan terpisah yang menyentuh
  asumsi enrich per keluarga; tidak dikerjakan membabi buta di
  slice ini.

## Usulan lanjutan (tidak dikerjakan, urutan nilai/usaha)

1. **Seed chunk stream-read yang valid per keluarga** (19 L):
   header chunk RW yang benar per entry menggerakkan jalur baca
   sungguhan; butuh riset tipe chunk per simbol + risiko crash
   parse. Nilai terbesar, usaha terbesar.
2. **Snapshot isi heap hasil create dengan ukuran diketahui**
   (17 L create + 11 mesh): ukuran dari header rev per tipe
   (RpMTEffectDict 0x20, hierarchy, interpolator, mesh header),
   lane ternormalisasi seperti kepala objek. Risiko field tak
   terinisialisasi berbeda antar sisi — mulai dari tipe yang
   calloc/freelist-nya meng-nol-kan.
3. **Probe pool CTxdStore** (sebagian 24 L txd): sesudah
   AddTxdSlot ter-seed di setup, probe `FindTxdSlot`/
   `GetNumRefs` sesudah entry AddRef/RemoveRef/SetCurrentTxd,
   pola sama dengan probe MatFX. Perlu kepastian nama slot
   terdaftar tidak mengganggu entry AddTxdSlot/RemoveTxdSlot
   itu sendiri (urutan iterasi, pool bersama orig/rev terpisah
   per binary).
4. **Snapshot blok globals engine** (`eng` 0x4000, lane
   ternormalisasi) untuk setter global/pipeline/dict-current
   (sebagian 29+14 L): paling luas jangkauannya, paling tinggi
   risiko false-fail (offset plugin, freelist count, tabel gamma
   harus identik antar sisi) — uji dulu sebagai check diagnostik
   tanpa klaim di diag case sebelum dijadikan orakel entry.
5. Lookup-miss (5 L): seed tekstur bernama di current dict /
   slot bernama; bergantung (3) untuk txd dan globals multitex
   untuk `RpMTEffectFind`.

Tidak ada adapter/klaim baru, tidak ada perubahan source rev,
tidak ada file bersama lain yang diubah slice ini selain
`test_wave15_rw.cpp`, dokumen ini, dan `wave15-tiers.csv`.
