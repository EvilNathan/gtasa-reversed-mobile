# Batch53 WAVE15 — fail terakhir matfx_42: lane pointer tak-aligned

HEAD `5dafaf5`, verified 15.433/18.265 pada penugasan.
Host saja: tanpa perangkat, tanpa commit/push, tanpa
klaim kenaikan verified. Label: TERAMATI / INFERENSI /
BELUM TERBUKTI.

Input batch52 `wave15` (TERAMATI jsonl): 503 kasus,
502 pass / 1 fail / 0 crash. Sisa satu-satunya:
`rw15_matfx_42`
(`_rpMatFXOpenGLAllInOneRenderCB`, checks=76
failures=2, firstFail `aux (first diff @116: orig=00
rev=20)`). Crash batch51 tertutup oleh fix raster
masked batch52; yang tersisa fail A/B murni, dan
failures=2 = satu check `aux` per iter (2 iter) —
seluruh snapshot lain, log stub, dan probe queue
lulus di kedua iter (TERAMATI dari hitungan checks).

## Akar: indexData/material straddle lane normBytes

View0 fixture entry ini adalah RwResEntry+header
0x34 byte + satu `RxOpenGLMeshInstanceData` 0x58 di
aux+0x34 (seedView batch48, TERAMATI source).
Instance karena itu duduk 4-mod-8, dan dua field
pointer-nya — `indexData` (inst+0x40 = aux+0x74 =
byte 116, persis firstFail) dan `material`
(inst+0x48 = aux+0x7C; layout TERAMATI
RxOpenGLMeshInstanceData.h DWARF) — membelah lane
8-aligned yang dinormalisasi `normBytes`. Lane
0x70/0x78/0x80 masing-masing campuran scalar +
potongan pointer, tidak terklasifikasi
knownTag/ptrLike/heapLike, jadi alamat heap mentah
per sisi (`aux+0x400`, `fx.mat`) dibandingkan apa
adanya: orig low-byte 0x00, rev 0x20 (INFERENSI:
beda alignment alokasi aux antar sisi, pola sama
dengan cluster 4-mod-8 batch44/45/52; nilai persis
alamat tidak ada di jsonl). `matfx_43`
DefaultRender lulus karena instance-nya di aux+0,
kedua lane aligned dan ter-tag knownTag. Fail ini
baru terlihat sekarang karena sebelumnya entry
crash sebelum snapshot dibandingkan — bukan
regresi batch52.

## Fix (khusus entry ini, snapshot saja)

Di capture snapshot `runOne`, hanya untuk
`contains(e.sym, "MatFXOpenGLAllInOneRenderCB")`:
dua field pointer tak-aligned itu (aux+0x74,
aux+0x7C) ditulis ulang di salinan snapshot `aux`
sebagai tag `ptrClass` masing-masing — mekanisme
yang sama dengan normBytes untuk lane aligned.
Identitas fixture+offset tetap eksak (indexData
harus aux+0x400, material harus fx.mat), jadi
indexData/material yang benar-benar berpindah,
atau null-vs-pointer, tetap fail; yang runtuh
hanya alamat mentah per sisi. Field tetangga tidak
tersentuh: `numIndices` aux+0x70, `vertexAlpha`
aux+0x84, dan tiga ref `u_native` tak-aligned
(emuArrayRef/vertexBufferRef/indexBufferRef,
seed 0, lulus apa adanya di batch52) tetap
dibandingkan eksak seperti sebelumnya. Jalur
eksekusi entry dan 502 kasus pass tidak berubah:
kondisi substring hanya cocok entry ini di TU
wave15_rw (TERAMATI grep), dan perubahan hanya di
salinan snapshot sesudah entry jalan (INFERENSI
tanpa regresi dari scoping; bukti = rerun
integrator). Ini bukan mask pad/seed baru — tidak
ada seed, gate, atau normalisasi global yang
diubah, jadi pola regresi batch48/50 tidak
tersentuh.

Batas jujur: bila rev sungguh menulis indexData
bergeser (mis. +0x20) dan orig tidak, tag tetap
beda (aux+0x420 vs aux+0x400) dan fail bertahan
dengan firstFail yang sama — hasil itu akan
membuktikan divergensi body, bukan fixture
(BELUM TERBUKTI sampai rerun). Begitu juga
material di @124 bila ada divergensi kedua di
dalam check aux yang sama; jsonl hanya memberi
first diff.

## File diubah + compile-check

- `device-test/native/tests/test_wave15_rw.cpp`
  (normalisasi ptrClass dua field pointer
  tak-aligned khusus AllInOneRenderCB di capture
  snapshot)
- File ini.
- Source RenderWare tidak diubah: akar di
  normalisasi snapshot fixture, bukan body rev
  (TERAMATI dari layout + firstFail di atas).
  `test_wave15_hud.cpp` dan file bersama/slice
  lain tidak disentuh.

Compile-check TERAMATI bersih: host
`g++ -std=c++17 -fsyntax-only` dan NDK
`aarch64-linux-android26-clang++ -std=c++17 -fPIC
-O2 -fsyntax-only` untuk TU wave15_rw (keduanya
exit 0).

## Rerun yang diminta integrator

Grup `wave15` penuh (503 kasus). Harapan: 503/503
bila akar di atas lengkap; risiko sisa BELUM
TERBUKTI: divergensi indexData/material asli yang
selama ini tertutup alamat mentah (tag eksak akan
menunjukkannya, bukan menyembunyikannya).
Verified hanya naik dari pass A/B perangkat;
tidak ada angka kenaikan diklaim dari host.
