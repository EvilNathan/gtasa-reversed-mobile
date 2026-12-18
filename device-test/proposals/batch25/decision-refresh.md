# Batch25 — refresh paket keputusan (ringkasan)

Worker host, HEAD `828ef6c`, ADB mati: tidak ada perangkat, tidak
ada commit, ledger/`docs/TARGET.md` tidak disentuh, **tidak ada
keputusan diambil untuk Farhan**. Hanya dua dokumen: refresh
`proposals/batch22/decision-package.md` + ringkasan ini. Basis:
`batch24/remaining-queue.md` S1 + `batch24/inventory-refresh.md`.
Verified tetap **12.636/18.265 (69,18%)**.

## Yang diperbarui di decision-package

1. **Angka 30 → 29 tak terklaim** (TERAMATI, hitung ulang HEAD
   ini: `gen_includes.py` mencetak `cases=16112 symbols=26454
   ledger=18265`): 16.112 case, 26.454 instans klaim, **18.236
   baris terklaim**, sisa **29 baris / 504 byte** (27 fragmen
   `e843419@` + `IdleThread` + `RenderFrontendSkinEdit`), plafon
   inventaris **18.236/18.265 (99,84%)**. Satu-satunya baris yang
   keluar: `CWaterLevel::HandleBeachToysStuff` 0x6BB94C (72B),
   tertutup batch23, kini terklaim `batch23/beach_toys` — naik
   verified tetap menunggu pass A/B perangkat (BELUM TERBUKTI).
   Baris Beach di tabel komposisi §1 dihapus, diganti catatan
   perubahan; opsi 1A/1B/1C dihitung ulang (1B: denominator
   18.237, plafon 18.236/18.237 = 99,99%, verified terbaca
   69,29%; 1C kini "keluarkan semua 29": denominator 18.236,
   plafon 100,00%, verified 69,29%).
2. **Opsi 1D separuh selesai**: separuh "kejar Beach" sudah
   terjadi di batch23 tanpa keputusan paket; sisa 1D persis
   reklasifikasi 28 seperti 1B, jadi memilih 1D kini setara 1B.
3. **Opsi 3A label tier sudah terimplementasi batch22**
   (`batch22/apply-tier.md`, TERAMATI di `apply_verified.py` HEAD
   ini): notes mendapat `; wave15 tier=L|S|S+ (batch21)` bila
   case+mangled cocok CSV, semua tier termasuk L tetap naik.
   Ditegaskan sebagai implementasi mekanisme, bukan keputusan
   Farhan. **3B (tahan L) masih terbuka** dan masih bisa dipilih
   sebelum run wave15 pertama (belum ada kenaikan wave15 dari
   perangkat); memilihnya butuh 1 slice dukungan apply melewati
   L. 3C kini berarti mematikan label yang sudah jalan.
4. **Veto lintas file (§4) sedang dikerjakan di batch25**
   (`batch24/remaining-queue.md` S2, slice terpisah) — paket
   menyatakan eksplisit **belum selesai, tidak diklaim selesai**;
   batas batch20 (konflik lintas file tidak terdeteksi) masih
   berlaku sampai slice itu terintegrasi+teruji. Keputusan
   4A/4B/4C (veto memblokir default atau tidak) tetap terbuka
   apa pun hasil slice deteksi tersebut.
5. §2 hash target (`12527bfd…` vs `ab39a4ce…`) tidak berubah,
   tetap terbuka. Formulir jawaban §5 diperbarui mengikuti
   1–4; kalimat penutup disesuaikan (dukungan tahan-L hanya
   bila 3B dipilih).

## Yang sengaja tidak dilakukan

- Tidak memilih opsi apa pun (1/2/3/4 tetap milik Farhan),
  tidak mengubah ledger/status/denominator/TARGET, tidak
  menjalankan apply, tidak commit.
- Perubahan `device-test/tools/apply_verified.py` yang tampak
  di working tree saat slice ini jalan adalah pekerjaan worker
  veto lintas file batch25, bukan slice ini — tidak dinilai
  atau diklaim di sini.
