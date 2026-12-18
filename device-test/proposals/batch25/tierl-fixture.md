# Batch25 S4 subset — fixture tier-L wave15: probe pool CTxdStore + snapshot heap calloc/freelist-nol

HEAD awal `828ef6c`, host saja: tidak ada perangkat, tidak ada
commit, **klaim tidak berubah, verified tidak naik** (ledger/
TARGET tidak disentuh). Basis: `proposals/batch24/
remaining-queue.md` S4 rekomendasi "(3)+(2-subset calloc)
saja pra-run" dan `proposals/batch21/wave15-rw-strengthen.md`
§Usulan lanjutan (2)/(3). Seed chunk stream-read (1) dan
snapshot globals engine (4) **tidak** dikerjakan, sesuai
tugas. Satu file kode diubah:
`device-test/native/tests/test_wave15_rw.cpp` (+231/−17),
plus dokumen ini. Label TERAMATI / INFERENSI / BELUM
TERBUKTI. Perilaku di perangkat BELUM TERBUKTI (belum run).

## (3) Probe pool CTxdStore

Setup txd (entry dan diag, kini satu helper `setupTxdPool`
agar identik): `Initialise` + `Create(0..2)` seperti
sebelumnya, **ditambah** `AddTxdSlot("test","other",false)`
sebagai setup tak terklaim. Pada pool segar slot bernama itu
indeks 4 (sesudah 4 slot spesial `"*"` dari Initialise,
TERAMATI dari source rev `TxdStore.cpp`). Akibat yang
disengaja:

- `rw15_txd_02 FindTxdSlot("test")` kini **hit** slot
  bernama, bukan lookup-miss (pola L lookup-miss txd_02
  tertutup dari sisi seed; txd_03 hash-key kecil dan txd_07
  TxdStoreFindCB tetap miss tekstur/hash seperti semula).
- Entry `AddTxdSlot` sendiri mengalokasi indeks berikutnya
  (5, lalu 6 di iter-2), tetap teramati persis lewat return
  value; nama ter-seed tidak menghalangi alokasi itu.

Sesudah entry, semua entry keluarga txd **kecuali**
PluginAttach (pool belum dibuat setup) dan Shutdown (pool
sudah di-free entry itu sendiri; probe sesudahnya UAF)
diprobe tak terklaim, pola sama dengan probe MatFX batch21:
`GetNumRefs(0..3)`, `GetSpecialTxdSlot(0..3)`,
`FindTxdSlot("*")`, `FindTxdSlot("test")`, dan refCount
kedua slot hasil find (−999 bila miss). 12 nilai int
dibandingkan persis A/B. `FindTxdSlot` mengubah
`ms_lastSlotFound`; kedua sisi menjalankan urutan probe
yang identik, jadi asal pencarian iter berikutnya sama di
kedua sisi. Breadcrumb `txd-seed-named-slot` /
`probe-txd-pool` untuk lokalisasi crash.

Anti-vakum: slot bernama wajib ketemu (`findTest >= 0`
kedua sisi) untuk semua entry ter-probe kecuali
GameShutdown (membebaskan semua slot ref-0, termasuk slot
bernama, jadi find wajib −1 di sana dan tidak diasertakan)
dan kecuali case Initialise itu sendiri (setup tidak
men-seed; di sana `findStar >= 0` yang diasertakan).

Entry L txd yang kini teramati efek pool-nya: txd_01
Initialise (slot spesial + find `"*"`), txd_02 (hit),
txd_09 AddRef, txd_20/21 RemoveRef/RemoveRefWithoutDelete
(refCount turun teramati), txd_23 RemoveTxdSlot (find
`"*"` berpindah ke slot spesial berikutnya), txd_38
GameShutdown (find jadi miss). Entry txd non-L ikut
menguat (GetNumRefs/GetSpecialTxdSlot/AddTxdSlot/dll.
kini juga dibandingkan keadaan pool sesudahnya).

Yang **tetap lemah** dari (3), dinyatakan apa adanya:
txd_10 SetCurrentTxd, txd_18/19 Push/PopCurrentTxd
(`ms_curDB`/`ms_curName` tak punya getter simbol; probe
hanya membuktikan pool tak berubah), txd_12 SetupTxdParent
(parentId slot spesial −1 = no-op; tak ada API publik
bersimbol untuk men-seed parentId), txd_13 Create dan
txd_22 RemoveTxd (pTxd slot tak punya getter bersimbol),
txd_35/07 (probe pool saja), txd_39 Shutdown (sengaja
tanpa probe). Itu sisa untuk snapshot globals (4) atau
seed parentId, bukan slice ini.

## (2-subset) Snapshot heap hasil create, tipe calloc/freelist-nol

Sepuluh dari 17 entry L create-heap kini men-snapshot isi
objek heap hasil create, bukan hanya kelas return non-null.
Kriteria subset (TERAMATI dari source rev per tipe): hasil
alokasi memset-nol atau setiap field head ditulis body
create, ukuran diketahui dari header rev. Lane pointer
dinormalisasi ret-relatif (self-link/extension trailing
persis), fixture persis (`ptrClass`), heap/fungsi lain satu
kelas. Kata pad/garbage yang diketahui tak ditulis body
di-mask nol di kedua sisi — membandingkan garbage
malloc/freelist antar sisi hanya akan false-fail:

| Entry | Snapshot | Mask garbage |
|---|---|---|
| multitex_26 CreateDummy | effect 0x38 (semua field ditulis) | — |
| multitex_27 DictCreate | dict 0x20 (effectList self-link ret-relatif; dictListLink kelas heap) | — |
| multitex_28 CreateMultiTexture | via getter tak terklaim: struct 0x68 + extension 0x68, memset-nol | — |
| uvanim_14 UVAnimCreate | anim head 0x28 + customData name/map[0..1]/refCount | pad +0x14; sisa map[2..7] freelist garbage dikecualikan |
| skin_26 RpSkinCreate | head 0x68 memset-nol + inv matrices 2×0x40 + indices 4×4 + weights 4×0x10 | usedBoneList di blok unaligned hanya kelas lane (offset alignment bervariasi) |
| hanim_25 HierarchyCreate | head 0x40 + interpolator 0x80 + node-info 2×0x18 | rootParentOffset lane +0x30/+0x34 (tak disentuh body), interp gap +0x0C/+0x2C, node pad +0x0C |
| hanim_26 CreateFromHierarchy | sama | sama |
| hanim_27 CreateSubHierarchy | sama | rootParentOffset **tidak** di-mask (body sub menulisnya) |
| hanim_29 InterpolatorCreate | head 0x80 | gap +0x0C/+0x2C |
| hanim_30 CreateSubInterpolator | head 0x80 (parent lane = aux fixture persis) | gap +0x0C/+0x2C |

Anti-vakum: return heap non-null (atau material untuk
multitex_28) wajib menghasilkan snapshot non-kosong kedua
sisi. UVAnimCreate iter-2 bertipe invalid menurut rotasi
argumen yang sudah ada dan return null di kedua sisi;
snapshot kosong di kedua sisi adalah hasil yang benar di
iter itu, bukan vakum.

Dikecualikan dari subset, dengan alasan: matfx_33/37/38
dan skin_23/27 (pipeline GL/global, ukuran/layout heap tak
pasti, efek utama di global), multitex_01/02
(open/system-init global, return bool). Mesh-heap
world_06–13/27/32/33 (11 L) juga tidak disentuh slice ini:
header mesh hasil generate bukan tipe calloc/freelist-nol
yang terverifikasi ukurannya di sini; itu kandidat (2)
lanjutan sesudah run pertama. Getter-heap-nonnull (11 L)
di luar tugas (2) create.

## Risiko (BELUM TERBUKTI di perangkat)

- Mask garbage diturunkan dari source **rev**. Bila orig
  membiarkan field lain tak terinisialisasi yang rev tulis
  (atau sebaliknya), snapshot akan fail — itu deteksi
  divergensi yang dimaksud, tapi triase run pertama harus
  membedakan "field garbage di satu sisi" dari bug rev
  sungguhan sebelum menyimpulkan. Field yang sudah
  diketahui garbage di rev sudah di-mask di atas.
- Slot bernama ter-seed mengubah keadaan awal semua entry
  txd (indeks AddTxdSlot, isi pool saat GameShutdown,
  asal `ms_lastSlotFound` sesudah probe). Kedua sisi
  identik, tapi ini fixture di atas fixture yang belum run
  (peringatan remaining-queue S4): fail txd di run pertama
  bisa berasal dari seed/probe ini, bukan entry-nya;
  breadcrumb `txd-seed-named-slot`/`probe-txd-pool`
  membedakan titik crash-nya.
- Probe sesudah entry destruktif txd (RemoveTxdSlot,
  GameShutdown) membaca pool yang masih hidup (array objek
  tak di-free; hanya slot ditandai bebas) — aman menurut
  source rev; Shutdown dikecualikan karena mem-free pool.
- Snapshot skin membaca inv matrices 2×0x40 yang sumbernya
  `fx.mat4` (0x40) + memori sesudahnya — perilaku baca
  yang sudah ada di entry itu sendiri, tidak ditambah
  slice ini; snapshot hanya membandingkan hasilnya.
- Tier di `wave15-tiers.csv` **tidak** diubah slice ini.
  Entry di atas yang lulus run nanti buktinya lebih kuat
  dari label L-nya; reklasifikasi tier adalah keputusan
  koordinator saat apply, bukan klaim dokumen ini.

## Verifikasi host

- Multiset `DT_TEST` (grup, case, simbol) identik sebelum/
  sesudah: 332 = 332, tidak ada klaim baru/berubah (skrip
  regex, TERAMATI).
- Compile syntax-only bersih: host g++ dan arm64
  `aarch64-linux-android26-clang++` (NDK 26.2.11394342),
  `-Wall -Wextra`, satu warning lama `unused parameter n`
  di runEntryCase (sudah ada sebelum slice ini, dicatat
  batch21).
- Tidak ada build APK / run perangkat / run host suite:
  file ini adapter perangkat, subset host yang feasible
  adalah compile di atas. Ledger, TARGET, samptest, dan
  file bersama lain tidak disentuh slice ini (diff worker
  lain yang sedang jalan di tree yang sama bukan bagian
  slice ini).
