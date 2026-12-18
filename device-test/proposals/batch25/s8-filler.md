# Batch25 S8 pengisi — nodename attach + jpeg bail

HEAD `828ef6c` (batch24). Basis: `proposals/batch24/remaining-queue.md`
S8, `proposals/batch21/spot-audit-rw.md` §nodename,
`proposals/batch20/inflation-library.md` §jpegd_mem_mgr.
Host saja, tanpa commit, ledger/TARGET tidak disentuh, samptest
tidak disentuh. Item label tier retroaktif 7 PluginAttach
**sengaja tidak dikerjakan** (keputusan koordinator).

## (a) `nodename_pre_attach` 2 simbol lemah — pola attach, klaim dipindah

Pilihan jujur: **openEngine + `NodeNamePluginAttach` per sisi**,
bukan ekspor `_ZL13gPluginOffset` (ekspor offset mengubah build
rev + butuh padanan orig yang tidak ada; pola attach sudah ada
di `wave24/w24_nodename` `setupWorld`).

Perubahan:

- `device-test/native/tests/test_wave19.cpp`: case
  `rwstuff/nodename_pre_attach` **dihapus** (hanya jalur
  pra-attach: Get=null, Set no-op — vonis Lemah spot-audit
  batch21), diganti komentar penunjuk. Alasan hapus, bukan
  tambah case kedua: veto lintas file belum ada (S2
  remaining-queue), jadi pass lemah di file wave19 masih bisa
  menaikkan 2 simbol walau case attach di wave24 gagal.
  Satu case = satu gerbang.
- `device-test/native/tests/test_wave24.cpp`: case baru
  `wave24/w24_nodename_get_set` mengklaim persis 2 simbol yang
  sama (`_Z16GetFrameNodeNameP7RwFrame`,
  `_Z16SetFrameNodeNameP7RwFramePKc`), melatih per sisi:
  1. pra-attach (offset `.bss` 0): Get null, Set no-op atas
     sentinel `0x77` utuh — bukti lama dipertahankan;
  2. `setupWorld(s, "_Z20NodeNamePluginAttachv", nullptr)`
     (attach prasyarat tak diklaim di sini, pola w24_nodename);
  3. pasca-attach: Get non-null, offset relatif ke frame
     dicatat + dibandingkan antar sisi (nilai offset tidak
     diasumsikan; di luar buffer `0x2000` = `check(false)`
     eksplisit, bukan skip diam-diam), identitas pointer
     stabil, `Get(nullptr) == offset`;
  4. Set sapuan: `"wheel_lf"`, `""`, tepat 0x17 char, 0x18
     char (terpotong), nama panjang > slot, `"x"` — tiap kali
     isi slot 0x18 persis (strncpy 0x17 + terminator
     `slot[0x17]`, padding NUL strncpy) + byte tetangga
     sentinel utuh dibandingkan antar sisi;
  5. frame kedua: slot sendiri di offset sama, Set di frame
     kedua tidak mengubah frame pertama.

  Urutan sisi aman: fork per case = offset segar; `run(o)`
  meng-attach orig saja, `run(r)` mulai dari offset rev 0.
  Set dengan nama null pasca-attach sengaja tidak dilatih
  (strncpy dari null crash kedua sisi, bukan orakel A/B).

Hitungan (TERAMATI): case wave19 66→65, wave24 17→18, total
case slice ini net 0; instans klaim 2 simbol tetap tepat 1
masing-masing (parse read-only pola regex `gen_includes.py`:
tidak ada nama case duplikat, `w24_nodename_get_set` terdaftar
dengan 2 klaim, `nodename_pre_attach` hilang). Grup berubah:
`rwstuff` −1 case, `wave24` +1 case — koordinator regenerasi
`cases.inc` (`tools/gen_includes.py`, jalan di build_apk.sh)
dan sesuaikan hitungan grup run-plan bila perlu.

BELUM TERBUKTI: case baru belum jalan di perangkat (ADB mati);
`setupWorld`+attach mengikuti pola w24_nodename yang juga
belum ter-run. Bila attach gagal di perangkat, case ini FAIL
(offset check), bukan pass lemah — perilaku yang diinginkan.

## (b) `jpegd_mem_mgr` return `c.pair` diabaikan — bail pola wave29

`device-test/native/tests/test_wave20.cpp`, blok jmemnobs case
`libjpegd/jpegd_mem_mgr`: 7 `c.pair(...)` (get/free small,
get/free large, mem_available, mem_init, mem_term) return-nya
diabaikan. Pair gagal memang sudah `check(false)` di
framework (fail-closed, klaim tidak naik), tapi panggilan
null sesudahnya crash sekunder menutupi sebabnya
(inflation-library batch20).

Perbaikan pola wave29 (`w29_openal_effects`): semua 7 pair
tetap dievaluasi (simbol hilang tercatat lengkap, bukan
short-circuit), hasil digabung `pairsOk`, lalu
`if (!pairsOk) return;` sebelum panggilan pertama. Klaim
case tidak berubah (16, terverifikasi parse di atas),
orakel tidak berubah pada jalur sukses.

## Verifikasi host (TERAMATI)

- `aarch64-linux-android26-clang++ -std=c++17 -fsyntax-only`
  (NDK 26.2.11394342) atas `test_wave19.cpp`,
  `test_wave20.cpp`, `test_wave24.cpp`: exit 0 ketiganya.
- Parse read-only pola `gen_includes.py` atas semua
  `native/tests/*.cpp`: 16.114 case, 0 nama duplikat
  (angka total termasuk edit worker batch25 lain yang sedang
  jalan di tree yang sama; slice ini net 0 case).
- Tidak ada ctest host: perubahan hanya adapter device-test,
  tidak ada source host yang disentuh. Verified tidak
  bergerak: tetap 12.636/18.265 sampai run perangkat.

## Berkas diubah (slice ini)

- `device-test/native/tests/test_wave19.cpp` — hapus case lemah.
- `device-test/native/tests/test_wave24.cpp` — case attach baru.
- `device-test/native/tests/test_wave20.cpp` — bail jpeg.
- Dokumen ini.

Koordinator: regenerasi `cases.inc` sebelum build APK;
tidak ada perubahan ledger/TARGET; label tier retroaktif
7 PluginAttach tetap menunggu keputusan koordinator.
