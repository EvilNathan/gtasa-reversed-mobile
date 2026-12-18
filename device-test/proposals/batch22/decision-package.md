# Paket keputusan Farhan — batch22 (host, HEAD `0853d64`)

Empat keputusan kebijakan yang tidak bisa diambil worker/koordinator
sendiri. Dokumen ini hanya menyusun opsi + bukti repo; **tidak ada
yang diputuskan, diubah, atau dijalankan di sini** (ADB mati, tidak
ada perangkat/commit; verified tetap **12.636/18.265 = 69,18%**).
Jawab cukup dengan kode opsi di §5, mis. `1B 2A 3B 4A`.

Label: TERAMATI = dihitung/dibaca langsung di HEAD ini;
INFERENSI = penilaian; BELUM TERBUKTI = belum ada bukti perangkat.

## 1. Reklasifikasi 30 baris tak terklaim

TERAMATI (hitung ulang HEAD ini, regex persis `gen_includes.py`):
16.111 case, 26.453 instans klaim, **18.235 baris ledger terklaim**
(0 tak ter-resolve/ambigu), sisa **30 baris / 576 byte**, semuanya
status `reversed`. Plafon inventaris **18.235/18.265 (99,84%)**
walau semua case lulus. Komposisi (rincian:
`proposals/hostaudit-unclaimed38.md`, `batch19/next-queue.md` §37):

| Kelompok | Baris | Kenapa tidak bisa diklaim jujur |
|---|---:|---|
| fragmen `e843419@…` (8B) | 27 | Bukan fungsi: 1 instruksi + `b` ke tengah fungsi induk, register = state hidup, kontrak panggil rev sengaja beda (`+ret`). Diagnostik identitas instruksi tanpa klaim sudah ada (`dropped_w20_e843_insn_identity`). |
| `IdleThread` 0x4D7B84 (4B) | 1 | `b .` tak pernah kembali, tanpa sink/store/return; oracle timeout hanya membuktikan "belum kembali". |
| `CWaterLevel::HandleBeachToysStuff` 0x6BB94C (72B) | 1 | Parsial: yang teramati hanya `FindPlayerPed(-1)`; guard+storage statik tak ter-seed/terbanding dari source sekarang. Jalur mungkin: riset disasm alamat guard/storage asli → storage rev teramati simetris (±1 slice, payoff 1 baris, BELUM TERBUKTI bisa). |
| `CPlayerSkin::RenderFrontendSkinEdit` 0x6D5A64 (284B) | 1 | Selalu deref alamat `0x8` sebelum sink apa pun; badan substantif tak pernah terlatih. Oracle crash hanya membuktikan crash awal. |

Catatan mekanisme TERAMATI: status ledger saat ini hanya
`verified/reversed/hooked-in-samptest/wrapper-known/unmapped`
(`tools/generate_ledger.py`, daftar status di-hardcode di tabel
PROGRESS; overrides didokumentasikan "reversed/verified only").
Reklasifikasi apa pun butuh perubahan generator + definisi
denominator, bukan sekadar edit CSV.

| Opsi | Isi | Akibat angka | Biaya/risiko |
|---|---|---|---|
| **1A. Biarkan** | 30 tetap `reversed` di denominator selamanya. | Plafon 99,84%; verified % apa adanya. | Nol kerja. Angka 100% tidak akan pernah tercapai walau semua yang bisa dibuktikan sudah terbukti. |
| **1B. Keluarkan non-fungsi (28)** | Status baru mis. `non-function` untuk 27 fragmen + `IdleThread`, dikeluarkan dari denominator; Beach + RenderFrontend tetap di dalam. | Denominator 18.237; plafon 18.235/18.237 = 99,99%; verified kini terbaca 69,29%. | 1 slice generator+docs; % historis/README berubah basis (wajib dicatat). Paling sempit: hanya baris yang memang bukan fungsi. |
| **1C. Keluarkan semua 30** | Seperti 1B + Beach (parsial) + RenderFrontend (mustahil) ikut status pengecualian. | Denominator 18.235; plafon 100,00%; verified kini 69,30%. | Sama seperti 1B, tapi menyembunyikan 2 fungsi asli yang belum terbukti — denominator jadi "yang bisa dibuktikan menurut kita", lebih mudah disalahbaca sebagai tuntas. |
| **1D. 1B + kejar Beach** | Reklasifikasi 28, plus 1 slice riset source-observable Beach; RenderFrontend tetap `reversed` tak terklaim. | Bila Beach berhasil+lulus perangkat: plafon 18.236/18.237. | Tambahan 1 slice riset yang mungkin gagal; payoff 1 baris. |

Yang **bukan** opsi jujur: menaikkan 27 fragmen/`IdleThread`/
RenderFrontend ke `verified` dari diagnostik identitas/crash —
itu verified melebihi bukti (kesimpulan hostaudit + next-queue).

## 2. Hash target terkunci: `12527bfd…` vs `ab39a4ce…`

TERAMATI:

- `docs/TARGET.md` + `AGENTS.md` mengunci arm64
  `12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11`,
  49.784.160 byte, dengan aturan "sebelum hook, hash harus cocok;
  kalau tidak, berhenti".
- Yang sebenarnya dikerjakan: ledger memakai `ab39a4ce…` sejak
  Wave AY (`docs/HARNESS.md`), `docs/PROGRESS.md` target
  `ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355`,
  dan file di `device-test/build/lib/arm64-v8a/libGTASA.so`
  terverifikasi ulang sesi ini: sha256 `ab39a4ce…073355`,
  49.783.136 byte (selisih 1.024 byte dari target terkunci).
  Seluruh 12.636 verified diperoleh A/B melawan file `ab39a4ce…`
  ini; RUN-PLAN-BATCH mengharapkan sha itu dan melarang
  memutuskan sendiri di tengah run.
- BELUM TERBUKTI: hubungan kedua build (beda versi? beda
  strip/packing?) — file `12527bfd…` tidak ada di repo, jadi
  tidak bisa di-diff dari sini; apakah offset ledger berlaku di
  file itu tidak diketahui.

| Opsi | Isi | Akibat |
|---|---|---|
| **2A. Kunci ulang ke `ab39a4ce…`** | Perbarui `docs/TARGET.md` + `AGENTS.md` ke hash+ukuran yang benar-benar dipakai ledger/perangkat; catat riwayat selisihnya. | Docs saja, nol perubahan ledger/alamat/klaim; kontradiksi "berhenti bila hash beda" hilang. Mengakui target resmi = file yang selama ini dibuktikan. |
| **2B. Biarkan ganda (status quo)** | TARGET tetap `12527bfd…`, praktik tetap `ab39a4ce…`. | Nol kerja sekarang, tapi aturan tertulis dan praktik terus bertentangan; tiap run/orang baru harus diingatkan pengecualiannya. |
| **2C. Kembali ke `12527bfd…`** | Cari file aslinya, jadikan itu target, turunkan ulang ledger/alamat darinya. | Terbesar: butuh file yang tidak ada di repo; alamat/klaim/12.636 verified berpotensi tidak berlaku dan harus dibuktikan ulang. Hanya masuk akal bila file itu memang build yang Farhan mau jadikan acuan. |

## 3. Tier L wave15: tahan atau label saja

TERAMATI (`batch21/wave15-rw-strengthen.md` + `wave15-tiers.csv`,
audit penuh sesudah hardening): 325 entry wave15 belum-verified =
**L 119, S 134, S+ 72**. Tier L = yang dibandingkan pada dasarnya
kosong/trivial (stream-read chunk-nol 19, global/file tak
teramati 29, create-heap non-null saja 17, destroy/close-global
14, mesh-heap 11, getter-heap-nonnull 11, render/file 6,
lookup-miss 5, tail-render 4, forall-frustum-kosong 3); lulusnya
menaikkan verified melebihi buktinya. `apply_verified.py` saat ini
**belum menulis tier apa pun** ke notes — tanpa keputusan ini,
kenaikan L terbaca setara verified case tulisan tangan.

| Opsi | Isi | Akibat |
|---|---|---|
| **3A. Label saja** | Semua yang lulus naik; apply menambahkan `; wave15 tier=L\|S\|S+ (batch21)` ke notes dari CSV (1 slice kecil). | Verified bisa naik penuh dari wave15; 119 L tetap terhitung, tapi jejak tier-nya permanen dan bisa diaudit/diturunkan belakangan. |
| **3B. Tahan L** | Hanya S/S+ (206) yang boleh naik; 119 L tetap `reversed` sampai fixture-nya diperkuat (usulan penguatan ada di wave15 §Usulan: chunk stream valid, snapshot heap create, probe pool CTxdStore, snapshot globals). | Butuh dukungan apply untuk melewati L (belum ada, 1 slice) + pekerjaan fixture lanjutan; angka verified lebih lambat tapi tiap kenaikan berbukti sedang ke atas. |
| **3C. Status quo tanpa label** | Apply apa adanya. | Nol kerja; inflasi persis yang antrean #3 mau cegah — 119 kenaikan lemah tak bisa dibedakan sesudahnya. |

## 4. Veto pass-vs-fail jadi default?

TERAMATI (`batch20/apply-hardening.md`, kode di HEAD ini):
simbol yang pass di satu case tapi `fail/crash/timeout` di case
lain **dalam file hasil yang sama** dicetak `VETO-CANDIDATE` +
exit 3, tapi **default tetap naik** (laporan saja); flag `--veto`
memblokir kenaikan simbol konflik itu saja. Batas: konflik lintas
file tidak terdeteksi; simbol sudah-verified yang kini fail tidak
pernah diturunkan otomatis, dengan/tanpa `--veto`. Belum pernah
jalan atas hasil perangkat nyata sesudah hardening (ADB mati).

| Opsi | Isi | Akibat |
|---|---|---|
| **4A. Laporan saja (default sekarang)** | Koordinator membaca `VETO-CANDIDATE`/exit 3 dan memutuskan per simbol sebelum checkpoint dianggap selesai. | Tidak ada kenaikan sah yang tertahan fail fixture; bergantung disiplin koordinator — bila laporan terlewat, simbol konflik sudah terlanjur naik. |
| **4B. `--veto` wajib di loop run-plan** | Perintah checkpoint di RUN-PLAN(-BATCH) memakai `--veto`; script tetap opt-in. | Simbol konflik otomatis tertahan sampai triase; fail karena fixture/setup (bukan simbolnya) ikut menahan kenaikan yang mungkin sah — tertunda, bukan hilang. |
| **4C. Veto jadi default script** | Tanpa flag pun memblokir; perlu flag pelepas untuk perilaku lama. | Paling fail-closed, tapi mengubah CLI yang didokumentasikan kompatibel; risiko kejutan di checkpoint pertama. |

## 5. Formulir jawaban

```
1. Reklasifikasi 30 : 1A biarkan / 1B keluarkan 28 non-fungsi /
                      1C keluarkan 30 / 1D 1B + riset Beach
2. Hash target      : 2A kunci ulang ab39a4ce / 2B biarkan ganda /
                      2C kembali 12527bfd
3. Tier L wave15    : 3A label saja / 3B tahan L / 3C tanpa label
4. Veto default     : 4A laporan saja / 4B --veto wajib di run-plan /
                      4C default script
```

Sesudah Farhan memilih, pekerjaan lanjutannya mekanis dan bisa
dijadwalkan sebagai slice terpisah (generator/denominator untuk
§1, docs untuk §2A, apply tier untuk §3, run-plan/script untuk
§4); tidak satu pun mengubah verified tanpa run perangkat.
