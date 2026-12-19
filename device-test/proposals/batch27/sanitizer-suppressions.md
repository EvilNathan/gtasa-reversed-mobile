# Batch27: konfigurasi suppression sanitizer quirk-asli

HEAD `95948c3`, host saja, source/test tidak diubah, tidak commit,
ledger/TARGET tidak disentuh. Basis: batch22 `asan-ubsan.md` +
`asan-ubsan-suppressions.txt`, batch25 `asan-full.md`/`ub-formal.md`,
batch26 `asan-candidates.md`/`ubsan-recover.md`. Label TERAMATI /
INFERENSI / BELUM TERBUKTI. Verified tidak berubah (host bukan bukti
perangkat).

File config (di `device-test/tools/`, bukan folder proposal, agar
jadi masukan runner bersama dan tidak basi terkubur di proposal
seperti entri batch22 yang sudah kedaluwarsa — §4):

- `device-test/tools/sanitizer-ignorelist.txt` — pola `fun:` clang
  `-fsanitize-ignorelist`, hanya entri quirk-asli terbukti.
- `device-test/tools/sanitizer-known-issues.tsv` — klasifikasi
  machine-readable untuk runner GCC (scope, test/pola, sanitizer,
  kelas, lokasi pertama, vonis, bukti, aksi), termasuk baris
  JANGAN-suppress agar tidak salah klasifikasi.

## Ringkasan vonis

| Tier | Isi | Mekanisme |
|---|---|---|
| 1. Quirk-asli terbukti per situs | `test_anim_manager`, `test_dxt_texture_swizzler`, `test_ik_chain` (+ `test_emu_lighting` laten) | known-issue TSV; clang ignorelist `fun:` |
| 2. Idiom repo level kelas | misalignment 164 test, vptr fake-object, ODR alias, leak global | flag compile + `ASAN_OPTIONS` (profil §2) |
| 3. Belum divonis per situs / bukan quirk | bool/enum, null lain, index-OOB, shift, signed-overflow, artefak harness, weak-stub, kandidat §3b sisa | **tidak disuppress** (§3) |

## 1. Tier 1: entri per situs (TERAMATI)

- **`test_anim_manager`** — ASan heap-buffer-overflow READ 2B
  `AnimBlendHierarchy.cpp:36` (`SeqFlags` ← `RemoveSequences` ←
  `Shutdown`). Disasm asli `Shutdown` 0x462380/dtor 0x462228 hanya
  cek `m_pSequences != nullptr` lalu baca flags seq[0], tanpa cek
  `numSequences`; test memuat animasi 0 sequence (batch26 §1).
  Guard `numSequences` akan menyimpang dari asli — jangan fix
  source. Pola: `fun:*SeqFlags*`, `fun:*RemoveSequences*`
  (anonymous namespace, bisa ter-inline di clang; fallback lebih
  lebar `fun:*CAnimBlendHierarchy*Shutdown*` hanya bila pola sempit
  terbukti tidak membungkam).
- **`test_dxt_texture_swizzler`** — ASan heap-buffer-overflow WRITE
  2B `DXTTextureSwizzler.cpp:591` (`AssignBlockToPixels`). Stride
  temp `CreateUncompressed` asli (0x2440CC/0x2447F4) tidak
  dibulatkan ke kelipatan 4; dimensi >4 bukan kelipatan 4 (test
  6x2) menulis melewati temp (batch26 §2). Membulatkan stride
  mengubah nilai spill yang dikunci CHECK — jangan fix source.
  Pola: `fun:*AssignBlockToPixels*`. `OrBlockToPixels` aritmetika
  sama (INFERENSI overflow sama) tapi BELUM teramati terpicu,
  entri ter-komentar.
- **`test_ik_chain`** — UBSan member call on null `BoneNode_c`,
  `IKChain.cpp:322`. `IKChain_c::ClampLimits` meneruskan
  `FindNode()==nullptr` ke shadow yang tidak men-deref; FindNode
  null perilaku asli terdokumentasi (batch22 §3, batch25
  ub-formal: tidak diubah; recover batch26 tepat 1 situs). Pola:
  `fun:*IKChain_c*ClampLimits*` — berprefix agar tidak ikut
  membungkam `BoneNode_c::ClampLimitsCurrent/Default`.
  `GetLimits`/`SetLimits` pola sama tapi BELUM terpicu, ter-komentar.
- **`test_emu_lighting` (laten)** — OOB-read asli `SetVec4`
  (`EmuLighting.cpp:51`) via `emu_glMaterialf` pname vektor, terbukti
  probe batch22 §4; suite hanya pname skalar, test lulus batch25.
  Entri ignorelist ter-komentar; aktifkan hanya bersama test yang
  menguji jalur vektor, jangan padding `param`.

## 2. Tier 2 + profil run

Misalignment adalah satu idiom repo (`Field<uint64>` offset 4-mod-8
+ fake-object), bukan 164 bug: 164 test error-pertama batch25,
170 test/1.016 situs recover batch26, dan recover membuktikan
tidak ada kelas memori besar bersembunyi di baliknya. Suppression
kelas ini hanya lewat flag, tidak ada pola `fun:`/`src:` yang jujur
untuknya (`src:*` membungkam seluruh source — dilarang).

Profil A — strict (default rekomendasi, konfigurasi batch22 §5
yang dipakai run penuh batch25):

```
-O1 -g -fsanitize=address,undefined -fno-sanitize=vptr \
  -fno-sanitize-recover=all -fno-omit-frame-pointer
ASAN_OPTIONS=detect_leaks=0:detect_odr_violation=0
UBSAN_OPTIONS=print_stacktrace=1
build dir di ~/tmp-big (bukan /tmp 512 MB)
```

`-fno-sanitize=vptr` wajib (idiom fake-object/fake-vtable; tanpa
itu 29/106 subset batch22 gagal link vtable `ConfirmationScreen`).
`detect_odr_violation=0` untuk alias disengaja (`Weapon.cpp:434`,
`HandlingDataMgr.cpp:24`); `detect_leaks=0` karena alokasi
global/setia-asli memang bocor. Di profil ini tier 1 + misalignment
tetap terlihat sebagai kegagalan error-pertama dan diklasifikasi
known-issue lewat TSV (§5), bukan dibungkam.

Profil B — idiom (untuk melihat error di balik misalignment tanpa
mode recover): profil A + `-fno-sanitize=alignment`. Harga jujur:
misalignment sungguhan di situs baru ikut terbungkam, jadi profil B
melengkapi, bukan menggantikan, profil A/recover. Varian inventaris
batch26 tetap berlaku: `-fsanitize-recover=undefined` +
`UBSAN_OPTIONS=halt_on_error=0:print_stacktrace=0` (ASan tetap
abort-pertama).

Profil C — hijau penuh (**tidak direkomendasikan** untuk berburu
bug): profil B + `-fno-sanitize=null,bool,enum,shift,\
signed-integer-overflow,bounds` akan membungkam tier 3 sekaligus.
Dicatat hanya agar tidak ada yang mengklaim suite hijau itu bukti
bersih; kelas tier 3 belum divonis per situs.

Clang (bila suatu saat build host clang dipakai): tambah
`-fsanitize-ignorelist=device-test/tools/sanitizer-ignorelist.txt`
ke profil A/B; tier 1 terbungkam di level instrumentasi fungsi.
Runtime clang repo ini BELUM TERBUKTI (§6).

## 3. Yang sengaja tidak disuppress

- **UB formal tier 3**: invalid bool/enum 18 test, null selain
  IKChain (14 test/21 situs recover), index-OOB 13,
  insufficient-space 10, shift negatif 3, signed-overflow 3.
  Mayoritas idiom seeding/fake-object (batch25 §2, batch26 §2),
  tapi tidak ada bukti asli per situs; suppression kelas akan
  menyembunyikan bug sungguhan sekelas. Jalur benar: inventaris
  recover + audit per situs bila dikejar.
- **Artefak harness/shadow ASan** (mayoritas 39 temuan batch25 §3a,
  21 ASan terminal recover batch26 §3) dan **weak-stub CHECK
  11 + SEGV fake-vtable 1** (batch25 §3c): bukan quirk, bukan bug
  source; memperbaikinya pekerjaan harness. Menandai known-issue
  boleh untuk triase, membungkam instrumentasi tidak.
- **Kandidat audit sisa batch25 §3b** (`test_rp_uv_anim`,
  `test_lib_l35_openal`, `test_lib_l41_os_android`, `test_handy`,
  `test_vehicle_recording`, `test_xbox_tex`, `test_script10_free`)
  + 3 kandidat lemah batch26 §3: BELUM diaudit bukti asli, jadi
  belum layak label quirk-asli. Dua kandidat terkuat sudah divonis
  quirk di batch26 dan masuk tier 1; sisanya jangan disuppress
  sebelum audit yang sama.

## 4. Entri batch22 yang dibuang

`asan-ubsan-suppressions.txt` batch22 memuat
`alignment:*Field*` (Script9Free) dan `null:*mpg123_copy_string*`.
Keduanya diperbaiki batch25 (`ZeroField64` di 3 situs misaligned,
guard `fill != 0` mpg123) dan bersih 0 event di recover batch26
(`test_script9_free`, `test_lib_l25_mpg123` PASS). Entri itu tidak
dibawa ke config batch27; file batch22 dibiarkan sebagai catatan
sejarah, jangan dipakai lagi sebagai config aktif.

## 5. Cara pakai known-issues.tsv (GCC)

GCC 13 tidak membaca ignorelist dan file suppression runtime UBSan
tidak efektif di libubsan-nya (batch22, terkonfirmasi §6), dan ASan
GCC tidak punya suppression per-fungsi runtime. Jadi di GCC
suppression tier 1 adalah **klasifikasi**, bukan pembungkaman:
runner mencocokkan kegagalan terhadap baris TSV pada
(test, sanitizer, kelas error, lokasi pertama). Cocok persis =
known quirk-asli, laporkan terpisah dari kegagalan baru; tidak
cocok = temuan baru. Caveat jujur:

- Lokasi baris bisa bergeser saat source berubah; ketidakcocokan
  lokasi pada test/kelas yang sama harus ditriase manusia, bukan
  otomatis bug baru maupun otomatis known.
- Mode error-pertama (`-fno-sanitize-recover=all`) berarti known
  issue di awal test menutupi error sesudahnya di test yang sama;
  untuk membuka itu pakai recover (UBSan) atau profil B. ASan
  tier 1 (anim/dxt) tetap abort-pertama di semua profil GCC.
- Alternatif per-TU `-fno-sanitize=address` untuk
  `AnimBlendHierarchy.cpp`/`DXTTextureSwizzler.cpp` ada tapi
  membungkam seluruh TU — tidak direkomendasikan; atribut
  `no_sanitize` di source juga ditolak (mengubah source demi
  sanitizer).

## 6. Validasi batch27 (TERAMATI)

Probe kecil di luar repo (`/tmp/supp-probe`, fungsi misalign/null/
heap-overflow bernama) dengan GCC 13.3.0 host:

- Profil A: gagal di misalignment pertama (sesuai harapan).
- `-fno-sanitize=alignment` + `UBSAN_OPTIONS=suppressions=<file
  alignment:/null:>`: misalignment terbungkam flag, lalu tetap
  gagal null — file suppression runtime GCC tidak efektif,
  mengkonfirmasi batch22.
- `-fno-sanitize=alignment,null`: kedua UBSan terbungkam, ASan
  heap-buffer-overflow tetap abort — flag kelas bekerja, ASan
  per-fungsi memang tidak ada di GCC.
- Clang host 23.1.8: `-fsanitize-ignorelist=` diterima compile-only
  (exit 0), tapi link runtime sanitizer gagal (library
  `libclang_rt.asan/ubsan` tidak terpasang di VM) — efektivitas
  pola `fun:` di runtime clang BELUM TERBUKTI, verifikasi pada
  build clang pertama. Nama simbol pola dicek `nm build-host/
  libgtarev.a`: `_Z19AssignBlockToPixels...` dan
  `_ZN9IKChain_c11ClampLimitsEihhhi` ada dan cocok substring pola;
  `SeqFlags`/`RemoveSequences`/`SetVec4` anonymous-namespace tanpa
  simbol eksternal (risiko inline, dicatat di ignorelist).
- TSV ter-parse dan baris tier 1 cocok persis test/kelas/lokasi
  `batch25/asan-triage.tsv`.

## 7. Aturan perawatan

- Entri baru hanya dengan bukti setia-asli (disassembly/DWARF atau
  dokumentasi quirk yang sudah ada), menunjuk dokumen buktinya di
  TSV + komentar ignorelist. Log sanitizer saja tidak cukup —
  pelajaran EmuLighting/anim/dxt: quirk dan bug tampak sama di log.
- Bila input test tier 1 diubah (mis. fixture animasi jadi
  1 sequence, dimensi DXT jadi aman), entri terkait wajib ditinjau:
  suppression tanpa pemicu menyembunyikan regresi berikutnya.
- Setiap run sanitizer penuh berikutnya: cocokkan hasil ke TSV,
  laporkan known vs baru terpisah, dan jangan naikkan verified dari
  hasil host.
