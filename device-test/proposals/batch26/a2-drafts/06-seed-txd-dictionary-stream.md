# Draft S7 langkah 3c — seed satu lane TXD: dictionary ber-isi + stream chunk valid

**Status: DRAFT, BELUM DITERAPKAN.** Worker batch26, HEAD `8ca9e6d`.
Tidak ada adapter/source diubah. Sumber: `batch24/remaining-queue.md`
§S7 + `batch21/a2-hud-platform-rw.md` §2.3.5/§4 langkah 3/§5.
Target: CTxdStore 25 + keluarga txd wave15 dan RQTexture/
rqtexdb 32 (wave18) di A2 RW; stream txd/world yang sekarang
membaca nol.

## Pemicu aktivasi

1. Diag s19 + wave15 run selesai (akar setup RW terbuka atau
   terbukti fabrikasi cukup), **dan**
2. entry txd/stream masih fail/crash di chunk-read/dictionary
   kosong, atau lulus hanya jalur gagal deterministik.

Sebelum s19, entry txd belum terbukti mencapai badannya
(§2.3.4 batch21); seed dictionary di atas setup crash tidak
terinterpretasi.

## Keadaan di HEAD ini (TERAMATI, baca kode)

- `test_wave15_rw.cpp`: argumen stream adalah memory stream;
  read stream di atas `readData[512]` nol (`mem.length = 512`)
  sehingga chunk-read gagal deterministik (parsial, §2.3.5).
  Keluarga txd menjalankan `CTxdStore::Initialise` sebagai setup
  tak-terklaim; `SetTxdParent` termasuk entry.
- **Batch25 sudah memasang** probe pool CTxdStore (S4 subset):
  GetNumRefs/GetSpecialTxdSlot 0..3 + FindTxdSlot("*"/"test")
  per entry txd kecuali PluginAttach/Shutdown, snapshot
  dibandingkan. Draft ini **tidak** mengulang probe itu; yang
  ditambah hanya isi dictionary + stream valid.
- `test_wave18.cpp` rqtexdb 32 A2: case massal, tanpa varian
  baru; split-nya adalah S5 (batch25 `split-wave18.md`), bukan
  draft ini. Seed di bawah ditempel sesudah/bersama split,
  per-simbol, bukan ke case massal.
- Format chunk RW (type+size+versi) dikutip dari draft batch21
  §5; nilai type/versi sah per keluarga **tidak** diverifikasi
  worker ini. Jangan tempel angka dari ingatan.

## Draft patch (varian baru; stream nol lama tetap sebagai jalur gagal)

```cpp
// DRAFT TXD/stream (test_wave15_rw.cpp keluarga txd +
// test_wave18.cpp rqtexdb sesudah split S5), varian baru saja:
// 1) Dictionary ber-isi per sisi, dibangun lewat API yang sudah
//    dipakai fixture (objek texture/dictionary fabrikasi per
//    entry yang sudah ada), BUKAN menulis struct mentah:
//      dict = RwTexDictionaryCreate-ish setup fixture;
//      texA = texture fabrikasi bernama "test";
//      texB = texture fabrikasi bernama "test2";
//      add texA, texB ke dict (urutan sama kedua sisi);
//    Raster fabrikasi ukuran kecil tetap (mis. 4x4) agar
//    GetTextureSize/mip lane deterministik; ukuran final dari
//    badan pembaca saat tempel.
//    Snapshot: hasil lookup "test"/"test2"/"tidak-ada"
//    (ptrClass pola batch25, bukan pointer mentah), count
//    dictionary, head texture terpilih (nama+ukuran lane).
// 2) Stream chunk valid menggantikan readData nol HANYA di
//    varian ini:
//      chunk = { type, size, version } + payload minimal sah
//    type/version/payload dibaca dari badan stream-reader
//    keluarga target saat tempel (txd vs world beda type);
//    payload adalah dictionary/texture hasil write-stream
//    sisi yang sama bila writer-nya tersedia di fixture
//    (round-trip write->read lebih jujur daripada byte karangan),
//    atau payload minimal yang diterima reader menurut source.
//    Stream nol tetap varian jalur-gagal terpisah (batch21 §5),
//    bukan satu-satunya dan bukan dihapus.
// 3) CTxdStore: sesudah Initialise setup yang sudah ada, isi
//    satu slot bernama "test" lewat jalur store yang sah
//    (bukan poke pool mentah), lalu probe batch25 yang sudah
//    ada membaca refs/special/find atas slot ber-isi itu.
//    Shutdown/cleanup per entry pola fixture; slot tidak bocor
//    ke entry berikutnya (state urutan = draft 02 pola).
// 4) Satu lane per iterasi: dictionary saja dulu, stream saja
//    berikutnya, store ber-isi terakhir. Fail harus menunjuk
//    lane-nya.
```

Batas jujur: dictionary fabrikasi 2 tekstur membuktikan
lookup/count/stream-parse keluarga itu, bukan TXD game asli,
bukan raster GL, bukan RQ/ES2 device path (§2.3.6 batch21 tetap
gate). Notes ledger wajib: dictionary fabrikasi + stream
round-trip/minimal.

## Yang sengaja tidak di-draft

- Memuat file .txd asli dari cache game (gate file/aset).
- Byte chunk karangan tanpa membaca reader/writer source.
- Mengubah probe batch25 atau stream-nol yang riwayatnya ada.
- Split rqtexdb (itu S5, sudah ada dokumennya batch25).

## Verifikasi wajib sebelum tempel

1. Type/versi chunk + payload minimal dari source reversed
   reader keluarga txd dan world (dua-duanya, jangan samakan).
2. API dictionary/texture yang dipakai fixture benar-benar ada
   di kedua sisi dengan nama mangled terverifikasi `nm`.
3. Cleanup store/dictionary per entry terbukti tidak mengubah
   probe batch25 entry berikutnya (urutan case diacak sekali
   di host bila memungkinkan; di perangkat catat urutannya).
4. Host build + ctest hijau; varian lama tidak berubah.

## Risiko

Payload minimal yang diterima reader tapi tidak realistis bisa
memberi pass lemah (parse header saja). Karena itu snapshot
wajib mencakup isi hasil parse (nama/count/ukuran), bukan hanya
return non-null. INFERENSI: payoff terbesar sesudah s19 adalah
memisahkan entry txd yang memang deviasi dari yang hanya
kelaparan isi.
