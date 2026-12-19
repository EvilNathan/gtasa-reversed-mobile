# Batch30 — inventaris klaim terkini + paket 4 keputusan (host, HEAD `fb6169a`)

Worker host read-only, ADB offline: tidak ada perangkat, tidak ada
commit, file bersama tidak disentuh. Parse `DT_TEST` di
`device-test/native/tests/*.cpp` dengan regex persis
`device-test/tools/gen_includes.py` × `ledger/functions-arm64.csv` +
`ledger/status-overrides.csv`. Label: TERAMATI = dihitung/dibaca
langsung di HEAD ini; INFERENSI = penilaian; BELUM TERBUKTI = belum
ada bukti perangkat. Verified **12.710/18.265 (69,59%)** — B0+B1
parsial sudah jalan 2026-12-19 (`4d66f88`, +74 dari 12.636; ADB mati
lagi sesudah `gl2`, sisa B1 `libalc/library/rwstuff/worldaudio` +
B2–B22 belum jalan).

## 1. Inventaris klaim (TERAMATI)

| Ukuran | Nilai |
|---|---:|
| File test / grup filter | 240 / 298 |
| Case total (`cases=`) | **16.184** |
| Instans klaim (`symbols=`) | **26.454** (bare 26.398 + qualified `mangled@0xADDR` 56) |
| Klaim unik (string) = baris ledger terklaim | **18.236** |
| Klaim tak ter-resolve / bare ambigu / nama case duplikat | 0 / 0 / 0 |
| Case tanpa klaim (diagnostik/probe) | 242 (mis. `batch25` diag 3, `batch26` fakejni 3, `wave15` rw15diag, `rw2` s-stage) |
| Verified | **12.710** — semuanya terklaim, 0 verified tak terklaim |
| **Klaim belum-verified** | **5.526** (game 4.521 + library 1.005) |
| Belum terklaim | **29 baris / 504 byte**, semua `reversed` |
| Plafon inventaris | **18.236/18.265 (99,84%)** |

Rekonsiliasi overrides (TERAMATI): `status-overrides.csv` 18.230
baris = 18.227 kunci unik (= jumlah nama mangled unik di ledger) +
3 kunci jpeg `_ZL…` yang memang dobel (2 baris ledger per nama,
ke-6 barisnya `reversed`). Setiap baris ledger punya override dan
statusnya cocok — 0 mismatch, 0 baris tanpa override. Belum ada
override berkunci qualified: 56 klaim qualified (keluarga
`__cxx_global_array_dtor*` 39 baris bernama duplikat + alias C1/C2
dll) semuanya masih `reversed`, menunggu run grupnya
(`globalctor` 145 klaim belum-verified di B10, `batch8`/`wave30`
di B9c/B3).

Klaim belum-verified per subsystem terbesar: RenderWare 1.455,
Library/CRT 1.005, World/Streaming 489, Core/Math 422, Vehicle 311,
Platform/Input 288, Audio 284, Ped 245, HUD/UI 244, Game/Other 171;
sisanya ≤129. Per grup terbesar: `wave15` 325, `hud_wave15` 214,
`renderware` 195, `vehicle_wave14` 189, `wave24` 188, `globalctor`
145, `ped_wave13` 132. Jumlah per-grup 5.535 vs unik 5.526 —
tumpang-tindih antar-grup hanya 9 klaim.

Drift dari inventaris batch24/25 (`cases=16112 symbols=26454`,
klaim unik 18.236, belum-verified 5.600): +72 case/0 klaim baru
(split wave18 +66, diag batch25 3, fakejni batch26 3 — semua tanpa
klaim baru), verified +74 (B0+B1 parsial) sehingga belum-verified
5.600 → **5.526**. Tak terklaim tetap 29, komposisi sama persis.

## 2. Belum terklaim: 29 baris (TERAMATI, daftar lengkap)

27 fragmen `e843419@…` (8 byte, Game/Other — 1 instruksi + `b` ke
tengah fungsi induk, bukan fungsi; kontrak panggil rev sengaja
beda), di alamat: `0x26A2C4 0x33546C 0x3622E4 0x3E9884 0x3E988C
0x3F7510 0x3F7518 0x403848 0x423750 0x42AB7C 0x431374 0x44F04C
0x468930 0x49C064 0x4C0D1C 0x4CEF10 0x4EC508 0x5297AC 0x5837F0
0x5837F8 0x5C89A0 0x60886C 0x608874 0x689748 0x696D5C 0x6B5F28
0x6CF214` (216 byte), plus:

- `IdleThread(void*)` `_Z10IdleThreadPv` `0x4D7B84`, 4 byte
  (Core/Math) — `b .` tak pernah kembali, tanpa sink; oracle
  timeout hanya membuktikan "belum kembali".
- `CPlayerSkin::RenderFrontendSkinEdit()`
  `_ZN11CPlayerSkin22RenderFrontendSkinEditEv` `0x6D5A64`, 284
  byte (World/Streaming) — selalu deref `0x8` sebelum sink apa pun;
  oracle crash hanya membuktikan crash awal.

Tidak ada adapter rutin jujur tersisa atas 29 ini (kesimpulan
`proposals/hostaudit-unclaimed38.md` + `batch19/next-queue.md`,
masih berlaku di HEAD ini). Menaikkannya ke `verified` dari
diagnostik identitas/crash = verified melebihi bukti, bukan opsi.

## 3. Plafon verified sesudah B0–B22

B0+B1 parsial sudah terambil (+74). Sisa rencana (sisa B1, B2–B9c,
B21, B10–B20; B22 regresi 0 klaim baru) men-cover seluruh 5.526
klaim belum-verified, jadi plafon rencana = plafon inventaris.
Berlapis, dari yang pasti ke yang jujur:

| Lapisan | Angka | Dasar |
|---|---:|---|
| Plafon inventaris/rencana | **18.236 (99,84%)** | Semua 5.526 klaim lulus A/B. Bukan janji. |
| Plafon mekanis realistis | **18.077 (98,97%)** | Kurangi 159 klaim B21 yang source+adapter-nya utuh sejak run terakhir — diekspektasikan deterministik gagal (`RUN-PLAN-BATCH.md` §1/B21); hanya 65 dari 224 klaim B21 punya alasan mekanis berbalik. |
| Bila tier-L ditahan (keputusan 3B) | **17.958 (98,32%)** | Kurangi lagi 119 tier-L wave15 (disjoint dari B21). |
| Ekspektasi satu putaran penuh | jauh di bawah itu, BELUM TERBUKTI | Kalibrasi satu-satunya dari run rencana ini: B1 parsial `emuimm`+`gl2` menaikkan 68 dari 147 klaim belum-verified grupnya (46%; `ai_small` 5/5, `w58_hide_damaged` 1). Itu grup sisa wave19 yang crash-heavy, bukan sampel representatif batch1–9/wave20–172 yang belum pernah run — jangan ekstrapolasi lurus, tapi jangan pula anggap 98,97% akan tercapai dalam satu putaran; sisanya jadi antrean triase adapter/source seperti wave-wave sebelumnya. |

Veto pass-vs-fail (keputusan 4) juga bisa menahan sebagian kenaikan
konflik sampai triase — jumlahnya baru diketahui dari hasil run.

## 4. Empat keputusan untuk Farhan

Sumber: `proposals/batch22/decision-package.md` (refresh batch25),
diperbarui ke keadaan HEAD ini. Tidak ada yang diputuskan di sini.
Jawab cukup kode opsi, mis. `1B 2A 3A 4B`.

### 4.1 Reklasifikasi 29 baris tak terklaim

Komposisi §2 tidak berubah sejak refresh batch25; yang berubah
hanya verified 12.636 → 12.710. Reklasifikasi apa pun butuh
perubahan generator + definisi denominator, bukan edit CSV.

- **1A Biarkan** — 29 tetap `reversed` di denominator; plafon
  99,84% selamanya, 100% tak akan pernah tercapai. Nol kerja.
- **1B Keluarkan 28 non-fungsi** (27 fragmen + `IdleThread`) ke
  status baru mis. `non-function`, di luar denominator;
  `RenderFrontendSkinEdit` tetap di dalam. Denominator 18.237,
  plafon 18.236/18.237 = 99,99%, verified kini terbaca 69,69%.
  Biaya 1 slice generator+docs; basis % historis/README berubah
  (wajib dicatat).
- **1C Keluarkan semua 29** — denominator 18.236, plafon 100,00%,
  verified 69,70%; tapi menyembunyikan 1 fungsi asli yang belum
  terbukti, denominator jadi "yang bisa dibuktikan menurut kita".
- **1D = 1B** (separuh "kejar Beach" sudah selesai batch23,
  `HandleBeachToysStuff` terklaim `batch23/beach_toys`, belum
  verified).

**Rekomendasi: 1B.** Paling sempit dan jujur: hanya baris yang
memang bukan fungsi yang keluar; satu fungsi asli yang mustahil
dibuktikan tetap terlihat sebagai sisa. Tidak mendesak — bisa
kapan pun, tidak menghalangi run B1–B22.

### 4.2 Hash target terkunci `12527bfd…` vs `ab39a4ce…`

TERAMATI di HEAD ini, tidak berubah: `docs/TARGET.md` + `AGENTS.md`
mengunci arm64 `12527bfdb638…af11` (49.784.160 byte, "hash beda =
berhenti"), sedangkan ledger/`docs/PROGRESS.md`/perangkat memakai
`ab39a4ce9f3e…3355` (49.783.136 byte). Seluruh **12.710** verified
diperoleh A/B melawan file `ab39a4ce…`. Hubungan kedua build BELUM
TERBUKTI (file `12527bfd…` tidak ada di repo, tak bisa di-diff).

- **2A Kunci ulang ke `ab39a4ce…`** — perbarui TARGET+AGENTS ke
  hash+ukuran yang benar-benar dipakai, catat riwayat selisihnya.
  Docs saja, nol perubahan ledger/alamat/klaim.
- **2B Biarkan ganda** — nol kerja, aturan tertulis dan praktik
  terus bertentangan.
- **2C Kembali ke `12527bfd…`** — butuh file yang tidak ada di
  repo; alamat/klaim/12.710 verified berpotensi harus dibuktikan
  ulang. Hanya masuk akal bila file itu memang acuan yang Farhan
  mau.

**Rekomendasi: 2A.** Mengakui target resmi = file yang selama ini
dibuktikan; kontradiksi "berhenti bila hash beda" hilang sebelum
run besar berikutnya.

### 4.3 Tier L wave15: tahan atau label saja

TERAMATI: 325 entry wave15 belum-verified = **L 119, S 134, S+ 72**
(`batch21/wave15-tiers.csv`), ke-325-nya masih `reversed` di HEAD
ini — belum ada kenaikan wave15 dari perangkat, jadi keputusan
masih bisa diambil sebelum B10 (`wave15` jalan di B10, sesudah
B9c+B21). Mekanisme label sudah terimplementasi batch22:
`apply_verified.py` menambahkan `; wave15 tier=L|S|S+ (batch21)` ke
notes, semua tier tetap naik. Sejak refresh batch25, fixture
subset tier-L diperkuat batch25 (`batch25/tierl-fixture.md`: probe
pool CTxdStore + snapshot heap calloc/freelist-nol) — sebagian
entry L kini buktinya lebih kuat dari labelnya, tapi CSV tier
sengaja tidak diubah slice itu.

- **3A Label saja (sudah jalan)** — memilihnya = mengesahkan
  perilaku sekarang, nol slice tambahan. 119 L terhitung verified
  bila lulus, jejak tier permanen di notes, bisa diaudit/
  diturunkan belakangan.
- **3B Tahan L** — hanya S/S+ (206) boleh naik; 119 L tetap
  `reversed` sampai fixture diperkuat/direklasifikasi. Butuh 1
  slice dukungan apply melewati L (belum ada) + keputusan
  re-tier untuk subset yang sudah diperkuat batch25. Angka lebih
  lambat, tiap kenaikan berbukti sedang ke atas. Plafon mekanis
  turun ke 17.958 (§3).
- **3C Tanpa label** — mematikan label yang sudah jalan; 119
  kenaikan lemah tak bisa dibedakan sesudahnya.

**Rekomendasi: 3A**, dengan catatan jujur: bukti L memang
kosong/trivial untuk sebagian entry, jadi verified dari L adalah
kenaikan terlemah di seluruh ledger — tapi labelnya permanen dan
bisa diturunkan kapan pun, sedangkan 3B menahan juga subset yang
fixture-nya sudah diperkuat dan menambah slice sebelum B10. Bila
Farhan mau standar ketat "verified = bukti sedang ke atas", pilih
**3B sebelum B10 jalan** — sesudah B10, menahan berarti menurunkan
yang sudah naik.

### 4.4 Veto pass-vs-fail jadi default?

Keadaan sudah maju dari paket batch22/refresh batch25: deteksi
veto **lintas file selesai batch25** (`batch25/veto-cross-file.md`,
`apply_verified.py` mode agregator multi-file, test 16/16) dan
**sudah terpakai nyata** di apply B0+B1 parsial (multi-file,
raised=74, refused=0). Yang masih terbuka murni kebijakan:
default script tetap laporan saja (`VETO-CANDIDATE` + exit 3,
simbol konflik tetap naik; `--veto` memblokir simbol konflik
saja; sudah-verified yang kini fail tidak pernah diturunkan
otomatis). Catatan basi: `RUN-PLAN-BATCH.md` §8 masih menulis loop
apply per-file tanpa `--veto` — belum mencerminkan mode multi-file
yang sudah dipakai.

- **4A Laporan saja (default sekarang)** — koordinator membaca
  `VETO-CANDIDATE`/exit 3 dan memutuskan per simbol. Bergantung
  disiplin; laporan terlewat = simbol konflik terlanjur naik.
- **4B `--veto` wajib di run-plan** — checkpoint §8 diganti satu
  invokasi multi-file dengan `--veto` (+`--dry-run` dulu); script
  tetap opt-in. Simbol konflik otomatis tertahan sampai triase;
  fail fixture ikut menahan kenaikan sah — tertunda, bukan hilang.
- **4C Veto jadi default script** — paling fail-closed, tapi
  mengubah CLI yang didokumentasikan kompatibel.

**Rekomendasi: 4B**, sekalian perbarui §8 run-plan ke invokasi
multi-file (yang memang sudah dipakai di B0+B1). Fail-closed di
jalur run resmi tanpa mengubah perilaku script untuk pemakaian
lain. Keputusan ini sebaiknya diambil sebelum checkpoint apply
berikutnya (sesudah B9c).

## 5. Formulir jawaban

```
1. Reklasifikasi 29 : 1A biarkan / 1B keluarkan 28 non-fungsi (rekomendasi)
                      / 1C keluarkan 29 / 1D = 1B
2. Hash target      : 2A kunci ulang ab39a4ce (rekomendasi) / 2B biarkan
                      ganda / 2C kembali 12527bfd
3. Tier L wave15    : 3A label saja, sudah jalan (rekomendasi) / 3B tahan L
                      (putuskan sebelum B10) / 3C tanpa label
4. Veto default     : 4A laporan saja / 4B --veto wajib di run-plan
                      (rekomendasi) / 4C default script
```

Sesudah Farhan memilih, tindak lanjutnya mekanis per slice
terpisah (generator/denominator §4.1, docs §4.2, dukungan tahan-L
hanya bila 3B, run-plan §4.4); tidak satu pun mengubah verified
tanpa run perangkat. Run sisa B1–B22 sendiri tetap menunggu ADB
pulih (port wireless-debug + pairing baru dari Farhan bila tcpip
5555 mati).
