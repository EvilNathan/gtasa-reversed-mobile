# Batch28: fix artefak ASan test_rp_uv_anim + test_xbox_tex

HEAD `87966e1`, host saja, hanya 2 file test diubah, `source/`
tidak disentuh, tidak commit. Basis: batch27 `asan-rest.md` §1
dan §6 (0 bug reversed; kedua temuan artefak harness).
Verified tidak naik.

## 1. tests/test_rp_uv_anim.cpp — AddRef saat pasang interp manual

TERAMATI: blok ApplyUpdate membuat anim `MakeAnim("apply",…)`
refCount=1 lalu memasang interp manual ke `mat.ext.interp[0]`
tanpa `RpUVAnimAddRef` yang dilakukan jalur asli
`RpMaterialSetUVAnim` (`RpUvAnim.cpp:558`). Destructor material
menurunkan refCount 1→0 dan membebaskan anim; `RpUVAnimDestroy`
test sesudahnya membaca anim yang sudah bebas (UAF batch27 §1).

Perubahan: `RpUVAnimAddRef(anim)` tepat sesudah pemasangan
manual, dengan komentar penjelas. Akuntansi sekarang setia
jalur asli: refCount 1 (pemilik test) + 1 (interp) = 2,
destructor → 1, Destroy test → 0. Semua CHECK dipertahankan,
termasuk `CHECK(RpUVAnimDestroy(anim) == 1)` — cakupan tidak
berkurang (pilihan ini, bukan menghapus Destroy kedua).

Temuan pola sama di file yang sama (TERAMATI dari audit semua
pemasangan interp manual): blok stream-write memasang 2 interp
manual (`interp[1]`, `interp[4]`) atas anim refCount=1, lalu
destructor + Destroy — destructor membebaskan anim pada interp
pertama dan UAF pada interp kedua (ASan batch27 berhenti di
UAF ApplyUpdate yang lebih dulu, jadi titik ini belum terlihat
di log; urutan blok TERAMATI di source test, abort-nya
INFERENSI). Diperbaiki dengan cara yang sama: 2×
`RpUVAnimAddRef(anim)` sesudah pemasangan (refCount 3 →
destructor 1 → Destroy 0). Pemasangan manual lain di file ini
sudah seimbang (animA refCount awal 2 untuk 2 interp + copy
AddRef; jalur SetUVAnim/read-dict AddRef sendiri; dummy read
memindahkan kepemilikan ke destructor) — tidak diubah.

## 2. tests/test_xbox_tex.cpp — buffer pitch diperbesar

TERAMATI: `DecodeDXTColorBlock(solid, wide, pitch=2, false)`
selalu meng-OR blok 4×4 di `pixels[row*pitch+col]`
(`XboxTex.cpp` loop row/col 0..3), jadi indeks maksimum
`3*2+3 = 9`; `uint32 wide[8]` overflow READ/WRITE di `wide[8]`
(batch27 §6).

Perubahan: `wide[8]` → `wide[16]` (rekomendasi batch27) +
komentar rentang indeks. Nilai CHECK tidak berubah:
`wide[0] == 0xF8 && wide[2] == 0xF8 && wide[6] == 0xF8`
(buffer tetap zero-init, warna solid sama di semua tumpang
tindih baris).

## Hasil tes (host, target saja)

- `cmake --build build-host -j4 --target test_rp_uv_anim
  test_xbox_tex` → exit 0 (1 warning lama
  `-Wclass-memaccess` di test_rp_uv_anim.cpp:327, bukan dari
  perubahan ini).
- `./build-host/test_rp_uv_anim` → `all ok`, exit 0.
- `./build-host/test_xbox_tex` → `all checks passed`, exit 0.
- Build penuh/ctest penuh tidak dijalankan (koordinator).
  Run ASan ulang BELUM dilakukan di slice ini; bukti di sini
  akuntansi refcount/rentang indeks TERAMATI + run host hijau.
