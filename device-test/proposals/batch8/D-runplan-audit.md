# D — Draft pembaruan RUN-PLAN-BATCH + AUDIT-BATCH untuk batch6/batch7

Worker slice D, HEAD `54b569f`, host saja (ADB offline, tidak ada
build/run perangkat; `gen_includes.py` **tidak** dijalankan karena ia
menulis `cases.inc`/`ledger.inc` — parse di bawah mereplikasi regex
persisnya). Isi: angka hasil hitung ulang dari file aktual + draft
teks **bagian yang berubah saja**, siap koordinator tempel ke
`device-test/RUN-PLAN-BATCH.md` dan `device-test/AUDIT-BATCH.md`.
Bagian yang tidak disebut = tidak berubah.

Catatan koreksi kecil atas brief: pembaruan RUN-PLAN/AUDIT terakhir
bukan di `d9fc4e2` melainkan commit dokumen `a888fb8` ("RUN-PLAN/AUDIT
batch5+host-suite: 16.036 case, 18.186 klaim unik, plafon pending
17.962") yang isinya memang berlabel HEAD `d9fc4e2`. Sesudah itu
persis tiga commit: `11f1e1d` (host l32/l47, suite 1313/1313),
`a34a7d9` (batch6), `54b569f` (batch7) — terverifikasi
`git diff d9fc4e2..54b569f`: hanya 2 file test batch baru, 5 file
`source/` (L37/L38 openal, L40 os_android), 3 file host test, dan
2 dokumen itu sendiri. Tidak ada perubahan device-test lain.

## 0. Tabel angka (TERAMATI, hitung ulang HEAD `54b569f`)

Metode: parse regex `DT_TEST` persis `gen_includes.py` atas
`device-test/native/tests/*.cpp`, resolusi tiap klaim ke
`ledger/functions-arm64.csv` (bare = tepat 1 baris bermangled sama;
qualified `mangled@0xADDR` = tepat 1 baris (mangled, alamat)).
Grup lama B1–B20 di RUN-PLAN §6 dicocokkan satu-satu ke inventaris
aktual: **0 mismatch** case/klaim-belum-verified, jadi angka lama
selain sisipan batch6/7 tetap sah.

| Besaran | Lama (`d9fc4e2`/`a888fb8`) | Baru (`54b569f`) | Selisih |
|---|---:|---:|---:|
| File test | 231 | **233** | +2 |
| Grup filter | 290 | **292** | +2 (`batch6`, `batch7`) |
| Case ter-match regex | 16.036 | **16.042** | +6 |
| Token `DT_TEST(` (termasuk tak-terlihat) | 16.040 | **16.046** | +6 (tak-terlihat tetap 4) |
| Klaim unik global | 18.186 | **18.197** | +11 |
| Klaim unik belum verified | 5.550 | **5.561** | +11 |
| Verified | 12.636/18.265 (69,18%) | **12.636/18.265 (69,18%)** | 0 |
| Sisa belum terklaim | 79 baris/21.728 B | **68 baris/1.608 B** | −11/−20.120 B |
| Batch (file/case/klaim/byte) | 35/658/1.207/862.444 | **37/664/1.218/882.564** | +2/+6/+11/+20.120 |
| Pending rencana (grup/case) | 245/10.998 | **247/11.004** | +2/+6 |
| Klaim belum-verified unik di pending | 5.326 | **5.337** | +11 |
| **Plafon pending** | 17.962 (98,34%) | **17.973/18.265 (98,40%)** | +11 |
| Plafon batch saja | 13.843 (75,79%) batch1–5 | **13.854 (75,85%) batch1–7** | +11 |
| Plafon seluruh inventaris | 18.186 (99,57%) | **18.197 (99,63%)** | +11 |
| Kecil B2–B9b (grup/case/klaim per grup) | 215/1.676/3.362 | **217/1.682/3.373** (B2–B9c, §2) | +2/+6/+11 |
| Host suite | 1.311/1.313 | **1.313/1.313** (`11f1e1d`, inferensi) | +2 |
| Klaim qualified batch / global | 29 / 48 | **29 / 48** (batch6/7: 0) | 0 |
| Grup di luar cakupan pending | 45 | **45** (292 − 247) | 0 |

Rekonsiliasi persis di semua jalur: sisa 79 − 5 (batch6) − 6
(batch7) = 68; byte 21.728 − 17.532 − 2.588 = 1.608; klaim unik
18.186 + 11 = 18.197; plafon pending 17.962 + 11 = 17.973 (klaim
batch6/7 0 tumpang tindih string maupun baris ledger dengan seluruh
inventaris lain, semuanya status `reversed`, 0 tak ter-resolve, 0
bare duplikat, nama case 664 unik).

### Batch6 — `test_batch6_mixer.cpp` (`a34a7d9`): grup `batch6`, 1 case, 5 klaim, 17.532 B

| Case | Klaim | Alamat | Byte | Subsystem |
|---|---|---:|---:|---|
| `case_batch6_mixer` | `aluMixData` | 0x2FFE3C | 7.108 | Library/CRT |
| | `CalcSourceParams` | 0x30E584 | 4.864 | Library/CRT |
| | `CalcNonAttnSourceParams` | 0x30F884 | 1.792 | Library/CRT |
| | `MixSource` | 0x3127E0 | 3.580 | Library/CRT |
| | `opensl_callback` | 0x31B35C | 188 | Library/CRT |

Satu case memegang kelima klaim (konsentrasi risiko tertinggi di
batch mana pun: setup-gagal/crash case ini menahan 5 klaim/17.532 B
sekaligus). Plafon batch6 saja: 12.636 + 5 = 12.641 (69,21%).

### Batch7 — `test_batch7_sisa.cpp` (`54b569f`): grup `batch7`, 5 case, 6 klaim, 2.588 B

| Case | Klaim | Alamat | Byte | Subsystem |
|---|---|---:|---:|---|
| `case_batch7_collision` | `_ZL24ClumpCollisionStreamReadP8RwStreamiPvii` | 0x3A3C98 | 272 | Collision |
| | `_ZN14CTempColModels8ShutdownEv` | 0x3A67A4 | 332 | Collision |
| `case_batch7_rx` | `_Z46RxRenderStateVectorGetDefaultRenderStateVectorv` | 0x27C014 | 104 | RenderWare |
| `case_batch7_loadfile` | `_Z9load_filePKc` | 0x3315CC | 320 | Library/CRT |
| `case_batch7_appmain` | `_Z14NVEventAppMainiPPc` | 0x31EF78 | 1.472 | Library/CRT |
| `case_batch7_threadfunc` | `_ZL25NVEventMainLoopThreadFuncPv` | 0x334FEC | 88 | Library/CRT |

Plafon batch7 saja: 12.636 + 6 = 12.642 (69,21%); batch6+7 saja:
12.647 (69,24%). Tiga klaim batch7 (Clump/Shutdown/Rx) diambil dari
kelompok gate/tail/skeleton lama (36 → 33), tiga lainnya
(`load_file`, `NVEventAppMain`, `NVEventMainLoopThreadFunc`) adalah
sisa bernama di AUDIT §7 lama — sesudah batch7 tidak ada lagi sisa
bernama substantif; sisa 68 = 27 fragmen `e843419@` (216 B) + 33
gate/tail/skeleton (1.112 B) + 8 `__cxx_global_array_dtor` duplikat
(280 B).

## 1. Penyisipan ke urutan kecil B2–B9b (keputusan yang perlu koordinator sahkan)

Aturan lama (§1/§6 rencana): urut klaim belum-verified menurun,
24 grup/batch, urutan relatif grup lama tidak diubah, grup baru
sesudah grup lama berklaim sama. Kedua grup baru jatuh di wilayah
B7 lama:

- `batch7(5/6)` sesudah `w22skin(2/6)` (grup 6-klaim terakhir),
  sebelum `wave91(5/5)`.
- `batch6(1/5)` sesudah `ai_small(1/5)` (grup 5-klaim terakhir),
  sebelum `wave108(4/4)`.

Geseran antar-batch mengikuti batas 24: B2–B6 **tidak berubah sama
sekali**; B7/B8/B9/B9b berubah anggota; dan karena total kecil
menjadi 217 grup, potongan 24-per-batch menyisakan **1 grup**
(`wave172(1/1)`) di luar B9b. Draft di bawah memakai **B9c** (1
grup, 1 case) agar batas 24 tetap utuh — konsekuensinya checkpoint
§8 "sesudah B9b" menjadi "sesudah B9c". Alternatif yang sama sahnya:
gabung ke B9b menjadi 25 grup/28 case/30 klaim (melanggar batas 24
tapi menghemat satu overhead run 1-case; B9b toh hanya 28 case).
Koordinator pilih satu; angka total tidak berubah.

Daftar baru siap tempel (B2–B6 tetap seperti sekarang):

> - **B7** (24 grup, 84 case, 125 klaim): `audio_w08(4/7)
>   wave97(6/6) coremath_g06(4/6) coremath_g09(4/6)
>   pedvehicle10(3/6) entity_misc(2/6) lib2war(2/6) w22skin(2/6)
>   batch7(5/6) wave91(5/5) wave94(5/5) wave95(5/5) wave96(5/5)
>   coremath_g03(4/5) wave101(4/5) libpngread(3/5) coremath8(2/5)
>   ai_small(1/5) batch6(1/5) wave108(4/4) wave139(4/4)
>   wave140(4/4) coremath_g02(3/4) wave111(2/4)`
> - **B8** (24 grup, 55 case, 59 klaim): `batch4_small(4/4)
>   wave105(3/3) wave107(3/3) wave109(3/3) wave112(3/3)
>   wave137(3/3) wave151(3/3) wave152(3/3) hudui06(1/3)
>   platform9(1/3) fx10(2/2) skin_hanim(2/2) wave103(2/2)
>   wave114(2/2) wave115(2/2) wave119(2/2) wave122(2/2)
>   wave123(2/2) wave124(2/2) wave125(2/2) wave126(2/2)
>   wave127(2/2) wave128(2/2) wave129(2/2)`
> - **B9** (24 grup, 48 case, 48 klaim): `wave130(2/2) wave131(2/2)
>   wave133(2/2) wave134(2/2) wave136(2/2) wave138(2/2)
>   wave141(2/2) wave150(2/2) wave153(2/2) wave154(2/2)
>   wave155(2/2) wave156(2/2) wave157(2/2) wave158(2/2)
>   wave159(2/2) wave160(2/2) wave161(2/2) wave162(2/2)
>   wave163(2/2) wave164(2/2) wave165(2/2) wave166(2/2)
>   wave167(2/2) wave168(2/2)`
> - **B9b** (24 grup, 27 case, 29 klaim): `wave169(2/2)
>   wave170(2/2) wave171(2/2) audiohw(1/2) hudui05(1/2)
>   coremath10(1/1) wave110(1/1) wave113(1/1) wave116(1/1)
>   wave117(1/1) wave118(1/1) wave120(1/1) wave121(1/1)
>   wave132(1/1) wave135(1/1) wave142(1/1) wave143(1/1)
>   wave144(1/1) wave145(1/1) wave146(1/1) wave147(1/1)
>   wave148(1/1) wave149(1/1) batch3_small(1/1)`
> - **B9c** (1 grup, 1 case, 1 klaim): `wave172(1/1)`

## 2. Draft RUN-PLAN-BATCH.md (bagian berubah saja)

### 2.1 Paragraf pembuka — ganti seluruhnya

> Pengganti `RUN-PLAN.md` (wave32, basi). Ditulis saat HEAD `19e95df`
> (wave171), **diperbarui di HEAD `54b569f`** (batch7 sisa; batch1 347
> \+ batch2 306 + batch3 241 + batch4 227 + batch5 86 + batch6 5 +
> batch7 6 = **1.218 klaim baru** sejak wave172, 664 case), verified
> tetap **12.636/18.265 (69,18%)**, ADB offline sejak wave19 (proxy
> closed saat CONNECT ke cloud phone SM-A5560 `100.103.107.67:5555`,
> tunnel lokal `15022`). Batch5 (small 16 `f763ae6`, world 9
> `ee3b273`, coremath 17 `ecbf800`, renderware 4 `ca98680`, library
> 40 `4d3c4d9`), batch6 mixer (5 `a34a7d9`, 1 case grup `batch6`),
> dan batch7 sisa (6 `54b569f`, 5 case grup `batch7`) sudah
> disisipkan ke B2–B9c (§6). Host suite: **1.313/1.313 target
> hijau** (`11f1e1d` menutup sisa `l32`/`l47`; label inferensi di
> commit-nya) — hijau host **bukan** verified; verified tetap wajib
> bukti A/B perangkat. Rencana ini siap dijalankan **seketika ADB
> pulih**, tanpa riset ulang. Semua angka di bawah hasil inventaris
> `DT_TEST` di `device-test/native/tests/*.cpp` +
> `ledger/functions-arm64.csv` pada HEAD `54b569f` (TERAMATI dari
> grep/parse regex `gen_includes.py`, bukan dari run perangkat).

### 2.2 §1 bullet inventaris — ganti

> - Inventaris total HEAD `54b569f`: **233 file test, 292 grup
>   filter, 16.042 case** (cocok parse ulang regex
>   `gen_includes.py`), **18.197 klaim unik** (semua ter-resolve
>   tepat 1 baris ledger, 0 tak ter-resolve, 0 bare duplikat), 5.561
>   klaim unik belum verified. Sisa benar-benar belum terklaim **68
>   baris/1.608 byte** (= 79 sisa batch5 − 5 klaim batch6 − 6 klaim
>   batch7, persis; AUDIT-BATCH §7). Komposisinya tinggal: 27
>   fragmen `e843419@` (216 byte), 33 gate/tail/skeleton (1.112
>   byte; terbesar `CPlayerSkin::RenderFrontendSkinEdit` 284 byte),
>   dan 8 baris `__cxx_global_array_dtor` duplikat (280 byte; dari
>   46 total, 38 sudah terklaim qualified). Tidak ada lagi sisa
>   bernama substantif — Calc/Mix/aluMix 4 + `opensl_callback`
>   terklaim batch6, `NVEventAppMain` +
>   `NVEventMainLoopThreadFunc` + `load_file` +
>   `ClumpCollisionStreamRead` + `CTempColModels::Shutdown` +
>   `RxRenderStateVectorGetDefaultRenderStateVector` terklaim
>   batch7.

### 2.3 §1 bullet sejak `c9a8b13` — ganti angka (+6 case/+2 grup/+2 file dari dokumen lama)

> - Sejak `c9a8b13` (snapshot `e5fcd87`): 1.791 case baru di 211
>   grup; 154 file test baru; 12 file test lama berubah. Batch5
>   menambah 45 case/5 file test baru/4 grup filter baru di atas
>   snapshot itu, batch6+batch7 menambah 6 case/2 file/2 grup
>   (`batch6`, `batch7`); fix source batch5–7 + host triage
>   sesudahnya belum diinventaris ulang per grup fix-only (catatan
>   pending di bawah).

(Catatan untuk koordinator, bukan untuk ditempel: angka lama "52
file `source/` berubah" tidak saya bawa — `git diff --name-only
c9a8b13..54b569f -- source/` memberi 98 file, jadi definisi hitung
lama tidak cocok diff mentah; putuskan definisinya sebelum menulis
ulang angka itu. Yang terverifikasi: 31 file `source/` berubah
sejak `e5fcd87`.)

### 2.4 §1 bullet pending — ganti

> - **Pending rencana ini: 247 grup, 11.004 case** yang akan jalan
>   (grup lama jalan utuh, case lama ikut lagi — tidak berbahaya,
>   `apply_verified.py` hanya menaikkan yang belum verified). Klaim
>   belum verified unik di cakupan ini **5.337** (= 5.326 rencana
>   batch1–5 + 5 batch6 + 6 batch7) — plafon verified bila semua
>   case pending lulus: **17.973/18.265 (98,40%)** (plafon, bukan
>   janji; yang naik hanya `status=pass`). Plafon batch1–7 saja:
>   12.636 + 1.218 = **13.854 (75,85%)**; batch6+7 saja +11 =
>   12.647 (69,24%); plafon seluruh inventaris: **18.197 (99,63%)**,
>   sisa 68 baris tidak terjangkau case mana pun saat ini. Catatan:
>   fix source batch5–7 + host triage sejak `e5fcd87` (31 file
>   `source/`) belum diinventaris ulang sebagai grup fix-only baru;
>   plafon di atas = plafon rencana lama + batch6/7, dan grup lama
>   yang menyentuh TU ter-fix bisa saja layak run regresi di luar
>   247 grup ini (cek §3.0 sebelum build).

### 2.5 §1 bullet `test_batch*.cpp` — ganti

> - `test_batch*.cpp` batch1–7: **37 file, 664 case, 1.218 klaim**,
>   sudah disisipkan ke B2–B9c (§6, urut klaim belum-verified
>   menurun, 24 grup/batch; rincian AUDIT-BATCH §2/§6). Grup batch
>   baru: `renderware batch batch2 batch2_coremath
>   batch2_gameplatform batch2_small batch2world batch_audio
>   batch_coremath batch_platform batch_small batchworld` (batch1/2)
>   \+ `batch3 batch3_coremath batch3_gameplatform batch3_small
>   batch3world` (batch3) + `batch4 batch4_coremath
>   batch4_gameplatform batch4_small batch4world` (batch4) +
>   `batch5 batch5_coremath batch5_small batch5world` (batch5) +
>   `batch6` (batch6) + `batch7` (batch7) + `wave172(1/1)`;
>   `renderware` membengkak 31/114 → **51/195** (batch3 9 case/53
>   klaim + batch4 7/24 + batch5 4/4 ikut grup yang sama),
>   `gameother` 5/8 → 15/43.

### 2.6 §3 langkah 0 — ganti komentar ls

> ```sh
> ls device-test/native/tests/test_batch*.cpp 2>/dev/null    # batch1-7: 37 file
> ```

### 2.7 §4 — ganti dua penyebutan angka

> - `build_apk.sh` menjalankan `tools/gen_includes.py` (menolak nama
>   case duplikat + klaim bare-name duplikat; klaim duplikat wajib
>   `mangled@0xADDR`), mencetak `libGTASA.so sha256:`, lalu
>   `cases=... symbols=... ledger=18265`. Di HEAD `54b569f` yang
>   diharapkan `cases=16042`. Cocokkan `cases=` dengan inventaris
>   ulang §3.0; beda = ada file test yang tidak ter-parse, berhenti
>   dan periksa.

### 2.8 §6 judul kecil + paragraf sisip — ganti

> ### B2–B9c grup kecil — 217 grup, 1.682 case, 3.373 klaim belum-verified
> Diurut klaim belum-verified menurun (grup batch1–7 + `wave172`
> disisipkan; urutan relatif grup lama dipertahankan, grup baru
> ditaruh sesudah grup lama berklaim sama, `renderware` tetap di
> depan sesudah membengkak jadi 51/195). Posisi sisip batch5:
> `batch5(10/40)` di B3 sesudah `wave32(7/40)`,
> `batch5_coremath(6/17)` di akhir B3 sesudah
> `batch3_gameplatform(17/17)`, `batch5_small(16/16)` di B4 sesudah
> `hudui(4/16)`, `batch5world(9/9)` di B5 sesudah `pedvehicle(2/9)`,
> dan 4 case renderware batch5 ikut `renderware` di B2. Posisi
> sisip batch6/7: `batch7(5/6)` di B7 sesudah `w22skin(2/6)`,
> `batch6(1/5)` di B7 sesudah `ai_small(1/5)`; grup sesudah titik
> sisip bergeser antar-batch mengikuti batas 24 grup, dan sisa 1
> grup (`wave172`) menjadi B9c. B2–B6 tidak berubah dari rencana
> batch5. Banyak grup batch ber-case >20 (`batch2_gameplatform` 68,
> `batch4world` 66, `batch3` 53, `renderware` 51, `batch_small` 44,
> `batch2world` 40, `batch3world` 39, `batch_audio` 37, `batch4`
> 34, `batch_platform` 31, `batch2` 29, `batch` 23, `batch2_small`
> 22) sehingga B2/B3 jauh di atas definisi "kecil ≤20 case" semula —
> aturan sisip §1 memang mengarahkan grup baru ke sini demi klaim
> terbanyak ter-pull paling awal. Bila kalibrasi B1 menunjukkan B2
> >±15 menit, pecah B2 di batas grup: titik seimbang sesudah 12 grup
> pertama (`batch2_gameplatform`) = B2a 306 case/1.157 klaim, B2b
> 231 case/612 klaim.

Daftar B2–B6 tetap; daftar B7–B9b diganti daftar §1 draft ini
(B7 84/125, B8 55/59, B9 48/48, B9b 27/29, + B9c 1/1).

### 2.9 §6 catatan filter + risiko — tambah sesudah paragraf risiko batch5

> Batch6/7 berdiri sendiri sebagai grup `batch6` (1 case/5 klaim)
> dan `batch7` (5 case/6 klaim), tidak gabung grup lama. Risiko
> setup khasnya (rincian AUDIT-BATCH §9): `batch6` satu case
> memegang 5 klaim/17.532 byte sekaligus di atas layout DWARF
> ALsource `0x59e0`/ALCdevice `0x16220` hasil port penuh dan hash
> state float bit-exact — beda ULP antar DSO menggagalkan case itu
> dan menahan kelima klaimnya; `batch7` memuat loop utama
> `NVEventAppMain`/`NVEventMainLoopThreadFunc` (antrean event
> fabrikasi + fake-VM/JNI + global rev ganda L40 vs `_ZL` L28 yang
> di-seed identik) dan oracle SIGSEGV `load_file` jalur handle null
> (`si_addr=0` kedua sisi).

### 2.10 §6 total — ganti

> Total: B0 smoke/oracle + B1–B20 = **247 grup, 11.004 case**
> (+4 run B0), plafon kenaikan 5.337 klaim → 17.973. Risiko run
> penuh tanpa filter (jangan lakukan): satu file hasil untuk 16.042
> case, mati di tengah = semua hasil belum ter-pull hilang/tertimpa,
> tanpa titik simpan per grup — persis kegagalan wave14 (full run
> mati dua kali).

### 2.11 §8 — ganti checkpoint + pesan commit

> Apply bersifat idempoten (baris verified tidak diubah lagi), jadi
> aman diulang; lakukan per tahap agar kenaikan terkunci walau
> tunnel mati lagi: sesudah **B9c** (kecil), sesudah **B14**
> (medium), sesudah **B20** (final). Commit+push di tiap checkpoint
> oleh koordinator tunggal.

> ```sh
> git -c user.name=EvilNathan -c user.email=egaaziaa@gmail.com \
>   commit -m "Verified wave20-172 batch1-7 <tahap>: <N> verified on-device A/B"
> ```

### 2.12 §10 bullet terakhir — ganti

> - BELUM TERBUKTI sampai run benar-benar jalan: estimasi
>   ≤15 menit/batch, laju detik-per-case, pass-rate klaim wave20–172
>   \+ batch1–7 (664 case/1.218 klaim), dan apakah tunnel/pairing
>   pulih tanpa port baru dari Farhan. Host suite 1.313/1.313 hijau
>   (`11f1e1d`) tidak mengubah verified dan tidak membuktikan
>   pass-rate perangkat.

## 3. Draft AUDIT-BATCH.md (bagian berubah saja)

### 3.1 Judul + paragraf pembuka — ganti

> # AUDIT-BATCH — klaim batch1–batch7 (1.218 simbol), HEAD `54b569f`
>
> Audit read-only atas `device-test/native/tests/test_batch*.cpp` (37
> file: batch1 9 + batch2 7 + batch3 7 + batch4 7 + batch5 5 +
> batch6 1 + batch7 1), `ledger/functions-arm64.csv`, regex
> `DT_TEST` persis `tools/gen_includes.py`, dan `RUN-PLAN-BATCH.md`.
> Ditulis di HEAD `33c6557` untuk batch1+2, diperbarui di HEAD
> `e5fcd87` (batch4 library) untuk batch3+4, diperbarui lagi di HEAD
> `d9fc4e2` (host triage cluster 1, commit dokumen `a888fb8`) untuk
> batch5 + host suite, **diperbarui lagi di HEAD `54b569f`** untuk
> batch6 (`a34a7d9`) + batch7 + host suite tuntas (`11f1e1d`).
> Konteks: cases total **16.042**, verified tetap **12.636/18.265
> (69,18%)**, ADB offline — tidak ada build/run perangkat di audit
> ini. Label: TERAMATI = hasil parse/hitung langsung; INFERENSI =
> penilaian; BELUM TERBUKTI di §10.

### 3.2 §1 — ganti seluruh bullet

> - Batch1–batch7: **664 case, 1.218 klaim, 1.218 unik, 882.564
>   byte** baris ledger terklaim. Batch1 187 case/347 klaim; batch2
>   179/306; batch3 126/241 (gameplatform 17, renderware 53, world
>   39, coremath 60, audioweap 48, library 23, small 1); batch4
>   121/227 (gameplatform 8, renderware 24, world 66, coremath 77,
>   audioweap 29, library 19, small 4); batch5 **45 case/86
>   klaim/21.448 byte** (small 16 `f763ae6`, world 9 `ee3b273`,
>   coremath 17 `ecbf800`, renderware 4 `ca98680`, library 40
>   `4d3c4d9`); batch6 **1 case/5 klaim/17.532 byte** (mixer
>   `a34a7d9`: `aluMixData`/`CalcSourceParams`/
>   `CalcNonAttnSourceParams`/`MixSource`/`opensl_callback`, semua
>   Library/CRT, satu case `case_batch6_mixer` grup `batch6`);
>   batch7 **5 case/6 klaim/2.588 byte** (sisa `54b569f`:
>   `ClumpCollisionStreamRead` + `CTempColModels::Shutdown`
>   Collision, `RxRenderStateVectorGetDefaultRenderStateVector`
>   RenderWare, `load_file` + `NVEventAppMain` +
>   `NVEventMainLoopThreadFunc` Library/CRT, grup `batch7`).
> - **Duplikat antar file: 0.** Tidak ada string klaim yang muncul
>   dua kali di dalam batch1–7, dan 0 tumpang tindih dengan klaim
>   non-batch (**18.197 klaim unik global** = 18.186 batch5 + 5
>   batch6 + 6 batch7, persis). Nama case batch 664 unik.
> - Semua 1.218 klaim ter-resolve ke **tepat 1 baris ledger**,
>   semuanya status `reversed` (belum verified), 0 klaim bare
>   bernama duplikat di ledger (yang ditolak `gen_includes.py`), 0
>   klaim tak ter-resolve.
> - **29 klaim qualified** `mangled@0xADDR` di batch1–7 (§4): 25
>   `__cxx_global_array_dtor` + 4 alias C1/C2 batch4 audioweap.
>   Sisanya 1.189 bare. Batch3: 0 qualified; batch4: 12; batch5: 0;
>   batch6: 0; batch7: 0.
> - **Case tak-terlihat regex di batch: 0** (664 token `DT_TEST(` =
>   664 ter-match regex). Global masih ada 4 case nyata tak-terlihat
>   (§5).
> - Plafon verified bila semua 664 case batch lulus: **13.854/18.265
>   (75,85%)** = 12.636 + 1.218 (§8). Plafon seluruh inventaris
>   18.197 (99,63%); plafon run pending RUN-PLAN 17.973 (98,40%).
> - Sisa benar-benar belum terklaim **68 baris/1.608 byte** per
>   hitung ulang di HEAD ini (§7) = 79 sisa batch5 − 5 klaim batch6
>   − 6 klaim batch7, persis. Komposisi: 27 fragmen `e843419@`, 33
>   gate/tail/skeleton, 8 `__cxx_global_array_dtor` duplikat — tidak
>   ada lagi sisa bernama substantif.
> - **Host suite: 1.313/1.313 target hijau** (fakta koordinator;
>   1.224 awal + 89 triase = 32 `4978909` + 12 cluster 4 `d9a51ac` +
>   20 cluster 3 `7249dac` + 12 cluster 2 `62f1b83` + 11 cluster 1
>   `d9fc4e2` + 2 `l32`/`l47` `11f1e1d`, yang terakhir berlabel
>   inferensi di commit-nya). Hijau host tidak menaikkan verified —
>   verified tetap 12.636 dan wajib bukti A/B perangkat.

### 3.3 §2 — tambah 2 baris tabel + ganti paragraf sesudah tabel

> | test_batch6_mixer.cpp | batch6 | 1 | 5 | 17.532 | 0 |
> | test_batch7_sisa.cpp | batch7 | 5 | 6 | 2.588 | 0 |

> Klaim per subsystem batch1–7: Core/Math 229, RenderWare 196,
> Library/CRT 188, World/Streaming 171, Platform/Input 102, Audio
> 98, Game/Other 71, Weapons 34, Entity/Physics 32, Vehicle 23,
> Models 20, Collision 17, Tasks 11, HUD/UI 7, Ped 6, Events 5, FX
> 5, Animation 3. Batch6 per subsystem: Library/CRT 5. Batch7:
> Library/CRT 3, Collision 2, RenderWare 1. Batch5 per subsystem:
> Library/CRT 40, Core/Math 17, Game/Other 11, World/Streaming 8,
> RenderWare 4, Platform/Input 3, Audio 2, FX 1. Batch3 per
> subsystem: Core/Math 60, RenderWare 53, World/Streaming 39,
> Library/CRT 23, Audio 19, Weapons 15, Entity/Physics 11,
> Game/Other 9, Platform/Input 8, Vehicle 3, Collision 1 (281.392
> byte). Batch4: Core/Math 77, World/Streaming 66, RenderWare 24,
> Library/CRT 19, Audio 14, Game/Other 8, Weapons 7, Vehicle 4,
> Entity/Physics 4, Tasks 3, FX 1 (284.312 byte). Tidak ada case
> batch tanpa klaim. Parse global: 233 file, 16.042 case, 292 grup,
> 18.197 klaim unik, 0 klaim tak ter-resolve (audit tidak
> menjalankan `gen_includes.py`; angka cases 16.042 dari parse regex
> yang sama).

### 3.4 §3 — ganti angka

> - String klaim duplikat di dalam batch1–batch7: **0** (1.218
>   kemunculan = 1.218 unik). Antar angkatan (1↔2↔3↔4↔5↔6↔7): 0 —
>   batch3, batch4, batch5, batch6, dan batch7 masing-masing 0
>   tumpang tindih string dengan seluruh sisa inventaris (klaim unik
>   global naik tepat 18.100 → 18.186 → 18.191 → 18.197).
>   Batch↔non-batch: 0, baik per string maupun per baris ledger.
>   Jadi tidak ada klaim batch yang "sudah terwakili" case lama;
>   1.218-nya semua kenaikan potensial baru.

(Bullet pengecualian semantik alias C1/C2 tidak berubah.)

### 3.5 §4 — ganti pembuka + tambah bullet batch6/7

> 29 dari 1.218 klaim batch1–7 qualified `mangled@0xADDR`, semuanya
> status `reversed`:

> - Batch6: **0 qualified** (5 klaim bare nama C polos
>   `aluMixData`/`CalcSourceParams`/`CalcNonAttnSourceParams`/
>   `MixSource`/`opensl_callback`, masing-masing tepat 1 baris
>   ledger).
> - Batch7: **0 qualified** (6 klaim bare mangled, masing-masing
>   tepat 1 baris ledger).

(Sisa §4 tidak berubah: global tetap 48 qualified, 38 dari 46 baris
gdtor terklaim, 8 belum.)

### 3.6 §5 — ganti pembuka

> Di 37 file batch: **0** — semua 664 `DT_TEST` ter-match regex
> `gen_includes.py`. Global (233 file, 16.042 case ter-match, 16.046
> token `DT_TEST(`) masih ada **4 case nyata tak-terlihat**:

(Tabel 4 case + paragraf sesudahnya tidak berubah.)

### 3.7 §6 — tambah baris tabel + ganti paragraf penyisipan

> | batch7 | 5/6 | batch7_sisa |
> | batch6 | 1/5 | batch6_mixer |

> Penyisipan mengikuti aturan rencana §1/§6 (urut klaim
> belum-verified menurun, 24 grup/batch, urutan relatif grup lama
> tidak diubah, grup baru sesudah grup lama berklaim sama) dan sudah
> diterapkan di RUN-PLAN-BATCH §6: `batch5(10/40)` masuk B3 sesudah
> `wave32(7/40)`, `batch5_coremath(6/17)` di akhir B3 sesudah
> `batch3_gameplatform(17/17)`, `batch5_small(16/16)` di B4 sesudah
> `hudui(4/16)`, `batch5world(9/9)` di B5 sesudah `pedvehicle(2/9)`,
> 4 case renderware batch5 ikut `renderware(51/195)` di depan B2;
> `batch7(5/6)` masuk B7 sesudah `w22skin(2/6)` dan `batch6(1/5)`
> masuk B7 sesudah `ai_small(1/5)`; grup sesudah titik sisip
> bergeser antar-batch mengikuti batas 24, sisa 1 grup (`wave172`)
> menjadi B9c. Urutan kecil menjadi **217 grup, 1.682 case, 3.373
> klaim belum-verified** (215 grup/1.676 case/3.362 klaim sesudah
> batch1–5), B2–B6 tidak berubah (B2 537 case/1.769 klaim dengan
> titik pecah B2a 306/1.157 + B2b 231/612 sesudah 12 grup pertama,
> B3 323/681, B4 237/278, B5 178/196, B6 192/187), B7 84/125, B8
> 55/59, B9 48/48, B9b 24 grup/27 case/29 klaim, B9c 1/1/1. Total
> pending rencana: **247 grup, 11.004 case**, plafon kenaikan 5.337
> klaim → 17.973.

(Paragraf catatan filter: tambah kalimat "`batch6`/`batch7` grup
berdiri sendiri, tidak gabung grup lama.")

### 3.8 §7 — ganti seluruhnya

> ## 7. Sisa belum terklaim (TERAMATI, HEAD `54b569f`)
>
> 18.265 baris ledger − 18.197 klaim unik ter-resolve = **68 baris,
> 1.608 byte** benar-benar belum terklaim case mana pun, semuanya
> status `reversed`. Rekonsiliasi dari audit batch5: 79 − 5 (batch6)
> − 6 (batch7) = 68 baris dan 21.728 − 17.532 − 2.588 = 1.608 byte,
> persis. Tidak ada lagi sisa bernama substantif: Calc/Mix/aluMix 4
> \+ `opensl_callback` terklaim batch6; `NVEventAppMain`,
> `NVEventMainLoopThreadFunc`, `load_file`, dan 3 badan yang
> sebelumnya masuk kelompok gate (`ClumpCollisionStreamRead` 272,
> `CTempColModels::Shutdown` 332,
> `RxRenderStateVectorGetDefaultRenderStateVector` 104) terklaim
> batch7.
>
> | Subsystem | Baris | Byte |
> |---|---:|---:|
> | Game/Other | 27 | 216 |
> | World/Streaming | 14 | 704 |
> | RenderWare | 8 | 136 |
> | Vehicle | 4 | 112 |
> | Audio | 4 | 96 |
> | Library/CRT | 2 | 256 |
> | HUD/UI | 2 | 8 |
> | Ped | 2 | 8 |
> | Collision | 2 | 60 |
> | Platform/Input | 1 | 4 |
> | Core/Math | 1 | 4 |
> | Entity/Physics | 1 | 4 |
> | **Total** | **68** | **1.608** |
>
> Komposisi persis (kategori saling lepas, jumlah = 68):
>
> - **27 fragmen `e843419@`** (216 byte, Game/Other, masing-masing
>   8 byte) — bukan badan fungsi utuh yang bisa di-A/B jujur.
> - **33 gate/tail/skeleton** (1.112 byte; World/Streaming 14,
>   RenderWare 8, Audio 4, Vehicle 3, Collision 2, Core/Math 1,
>   Entity/Physics 1) — ditolak berulang di header batch tanpa
>   alasan baru, terakhir dinilai ulang per simbol di header batch7
>   (33 ditolak tetap): forwarding/tail PLT, dispatcher, gate dua
>   flag, `IdleThread` 4 byte `b .` tak pernah kembali, `CObject::
>   CreateRwObject` tail PLT, `CPlayerSkin::RenderFrontendSkinEdit`
>   284 byte yang selalu deref `[0x8]` (terbesar di sisa ini), dst.
> - **8 baris `__cxx_global_array_dtor` duplikat** (280 byte; 2×128
>   Library/CRT + 6×4) yang hanya bisa diklaim qualified — 38 dari
>   46 baris gdtor sudah terklaim (§4).
>
> Per ukuran: 4 byte 14 baris, 5–16: 33, 17–64: 17, 65–256: 3,
> 257–1.024: 1, >1.024: 0. Sisa byte tidak lagi terkonsentrasi di
> Library/CRT (256/1.608 = 16%, hanya 2 gdtor 128 byte); sisa baris
> di fragmen/gate kecil. Sembilan subsystem tetap nol sisa:
> SaveLoad, Models, Mobile UI, Scripting, Animation, Events,
> Camera, AI/Population, Weapons.

### 3.9 §8 — ganti seluruhnya

> - **Batch1–7 saja, semua 664 case lulus: 12.636 + 1.218 =
>   13.854/18.265 (75,85%)**. Batch6 saja: +5 = 12.641 (69,21%);
>   batch7 saja: +6 = 12.642 (69,21%); batch6+7: +11 = 12.647
>   (69,24%). Tidak ada potongan duplikat/qualified: 1.218-nya semua
>   baris `reversed` yang belum terklaim pihak lain, dan jalur
>   qualified terpropagasi (§4).
> - Konsentrasi risiko realisasi batch6/7: `case_batch6_mixer` satu
>   case memegang 5/5 klaim batch6 (17.532 byte) — konsentrasi
>   per-case terbesar di seluruh batch; batch7
>   `case_batch7_collision` memegang 2/6 klaim, 4 case lain 1
>   klaim/case. Pola sama batch1–5 (batch5: 12 case multi-klaim
>   53/86, terbesar 12/case; batch3 23 case multi-klaim 138/241;
>   batch4 19 case 125/227).
> - Plafon run pending RUN-PLAN (247 grup/11.004 case semua lulus):
>   12.636 + 5.337 = **17.973/18.265 (98,40%)**. Catatan: fix
>   source batch5–7 + host triage sejak `e5fcd87` (31 file
>   `source/`) belum diinventaris ulang sebagai grup fix-only baru,
>   jadi plafon ini = plafon rencana batch1–5 (17.962) + 11
>   batch6/7; grup lama di luar pending yang menyentuh TU ter-fix
>   hanya menambah nilai regresi (dan klaim belum-verified-nya, bila
>   ada, belum terhitung).
> - Plafon seluruh inventaris saat ini (semua 16.042 case lulus):
>   12.636 + 5.561 klaim belum-verified = **18.197/18.265
>   (99,63%)**; sisa 68 baris §7 tidak terjangkau case mana pun dan
>   tidak ada lagi kandidat bernama substantif untuk batch
>   berikutnya — kenaikan di atas 18.197 hanya dari 8 gdtor
>   qualified atau penilaian ulang gate/fragmen.

### 3.10 §9 — tambah risiko 11–12 (1–10 tidak berubah)

> 11. **Mixer batch6 satu case (layout DWARF + float bit-exact)** —
>     kelanjutan §9.9: `case_batch6_mixer` berdiri di atas port
>     penuh layout DWARF ALsource `0x59e0`/ALCdevice `0x16220`/
>     ALCcontext `0xb8`/ALlistener `0x84`/ALbuffer `0x50`/ALeffectslot
>     `0x2110` (fix source L37/L38, ABI Calc* `(source,context)`,
>     resampler point/linear/cubic via function pointer), fabrikasi
>     device/context/source/buffer queue/effect slot/Hrtf/bs2b per
>     sisi, GOT memset/math + fegetround/fesetround direkam, dan
>     snapshot hash state ternormalisasi dengan float dibandingkan
>     **bit-exact tanpa toleransi** — header menyatakan beda ULP
>     antar DSO akan gagal, tidak disembunyikan. Risiko khasnya:
>     offset field layout DWARF yang meleset dari perangkat
>     `ab39a4ce`, perilaku libm/rounding Bionic beda dari perekam,
>     atau divergensi float nyata — dan karena satu case memegang
>     5/5 klaim, kegagalan apa pun menahan kelimanya sekaligus.
>     Jalur UNCHECKED dinyatakan header (numAuxSends >4, Resampler
>     di luar 0..2, Step=0, NaN click-removal/cone, Hrtf null saat
>     EnableHrtf, dst.) tidak dibuktikan case ini. Host
>     `test_lib_l37`/`l38` hijau tidak membuktikan A/B perangkat.
> 12. **Loop utama + oracle fault batch7** — `case_batch7_appmain`/
>     `case_batch7_threadfunc` melatih badan penuh
>     `NVEventAppMain`/`NVEventMainLoopThreadFunc`: antrean
>     s_eventQueue fabrikasi (QUIT/RESUME/PAUSE/ACCEL/WINDOW_SIZE/
>     LOMEM; KEY/TOUCH dihindari karena LIB_InputEvent direct di
>     seberang KeyboardEvent tidak difabrikasi), fake-VM/JNI,
>     callee direct-bl terklaim/verified jalan asli, dan **global
>     rev ganda** (extern C L40 vs `_ZL` L28 untuk
>     thiz/makeCurrent/unMakeCurrent/initEGL) yang di-seed identik
>     melawan satu storage orig — asumsi storage itu titik
>     setup-gagal khasnya (§9.2), ditambah fix source L40 (urutan
>     mutex billing→gameService, prev DeltaTime absolut) yang hanya
>     terbukti disasm. `case_batch7_loadfile` bergantung oracle
>     SIGSEGV jalur handle null (`si_addr=0` kedua sisi, pola §9.8)
>     dan fabrikasi penuh state NvFOpen; `case_batch7_collision`
>     (2 klaim) bergantung GOT-recorder semua callee PLT +
>     `gpCollisionModelInfo` fabrikasi. Kegagalan setup satu case
>     batch7 hanya menahan klaim case itu (grup `batch7` hasil per
>     case terpisah), tidak seperti batch6.

(Juga ganti pembuka §9 "Semua 35 header batch1–5" → "Semua 37 header
batch1–7".)

### 3.11 §10 — ganti seluruhnya

> - Belum ada satu pun dari 664 case batch1–7 yang dibangun/
>   dijalankan di perangkat (semua header menyatakannya; ADB
>   offline). Pass-rate, setup-fail rate §9 (termasuk oracle
>   SIGTRAP/SIGSEGV, BackendFuncs, GzStream DWARF batch5, mixer
>   bit-exact batch6, loop utama batch7), dan realisasi plafon
>   13.854 semuanya belum terukur — angka §8 aritmetika klaim, bukan
>   janji kenaikan.
> - Kesetaraan rincian slot/global/alamat terhadap target terkunci
>   `12527bfd` belum terbukti; audit header berbasis `ab39a4ce`.
> - Estimasi durasi B2/B3 hasil penyisipan batch5 (537/323 case)
>   belum terukur; titik pecah B2a/B2b RUN-PLAN §6 usulan, menunggu
>   kalibrasi run nyata. B7 hasil sisipan batch6/7 (84 case) dan B9c
>   1 grup juga belum terukur.
> - 4 case tak-terlihat regex §5 belum pernah jalan sebagai case;
>   simbolnya terwakili case lain, tapi bukti A/B case itu sendiri
>   tidak ada.
> - Host suite 1.313/1.313 hijau adalah fakta koordinator di HEAD
>   ini (audit tidak menjalankan ulang suite-nya; penutup `l32`/`l47`
>   `11f1e1d` berlabel inferensi). Hijau host tidak menaikkan
>   verified (tetap 12.636) dan tidak membuktikan pass-rate
>   perangkat.
> - Sisa 68 baris §7 tidak punya kandidat bernama substantif lagi;
>   batch berikutnya (bila ada) hanya bisa menyerang 8 gdtor
>   qualified atau menilai ulang 33 gate/tail/skeleton + 27 fragmen
>   yang sudah ditolak berulang.
> - Fix source batch5–7 + host triage sejak `e5fcd87` (31 file
>   `source/`) belum diinventaris ulang sebagai grup fix-only di
>   luar 247 grup pending; plafon pending 17.973 karenanya plafon
>   rencana lama + batch6/7, bukan hasil inventaris fix-only baru.

## 4. Yang sengaja tidak diubah / belum terverifikasi

- B1, B10–B20, aturan main, pola run, triase: tidak berubah (grupnya
  cocok inventaris aktual, 0 mismatch).
- Angka "52 file `source/` sejak `c9a8b13`" di RUN-PLAN §1 lama:
  tidak direproduksi diff mentah (98 file) — draft §2.3 membuangnya
  dan menandai untuk koordinator; 31 file sejak `e5fcd87`
  terverifikasi `git diff --name-only`.
- B9c vs B9b=25: keputusan koordinator (§1 draft ini); draft memakai
  B9c agar batas 24 grup/batch utuh.
- Host suite 1313/1313 diambil dari commit `11f1e1d` (berlabel
  inferensi di sana), tidak dijalankan ulang di sini.
- Semua plafon aritmetika klaim; pass-rate perangkat BELUM TERBUKTI.
