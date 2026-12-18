# Infra alias TU-static `_ZL` — hasil teliti + implementasi (2026-12-18)

HEAD 81d6fd2, verified 12.636/18.265. Menjawab bucket D audit
(`AUDIT-SISA.md`: 304 `_ZL` "tidak-bisa"). Kesimpulan: **hampir semua
`_ZL` murni sudah bisa A/B langsung by-name; asumsi proposal
"static _ZL tak bisa diklaim" keliru.** Yang benar-benar butuh infra
baru hanya 14 dari 390 sisa `_ZL`. Jalur aman sudah diimplementasikan
di loader/framework/build/gen_includes (belum run perangkat).

## Bukti (TERAMATI, dari file di disk)

Sisi orig (`libGTASA.so` samptest, SHA-256 `ab39a4ce…` — file yang
alamat ledger-nya cocok; target terkunci `12527bfd…` di TARGET.md
belum diputuskan, tidak diubah di sini):

- `.symtab` utuh (tidak stripped), `.dynsym` berisi **0** simbol `_ZL`
  → `dlsym` memang tidak akan menemukan `_ZL`.
- **440/440** baris ledger `_ZL` alamatnya cocok persis dengan nilai
  symtab nama yang sama (seluruh ledger 18.265/18.265 cocok).
- LOAD pertama `vaddr=offset=0` → `dli_fbase + addr_ledger` adalah
  alamat fungsi. Ini jalur fallback `OrigSym` yang sudah ada, dan
  sudah terbukti di perangkat oleh 50 `_ZL` verified + 80 klaim sisa
  terdaftar (167 nama `_ZL` unik diklaim di `native/tests/`).

Sisi rev (`build-android/libgtarev.a`, dihitung dari `llvm-nm`):

- Ledger `_ZL`: 440 baris, 437 nama unik. Duplikat nama hanya
  **3 nama jpeg × 2 baris** (6 baris).
- Sisa belum-verified 390 = **376 murni** (nama unik di ledger +
  tepat 1 definisi rev: 339 local `t` ter-globalize oleh build, 37
  global `T` asm-label) — 75 sudah
  diklaim test, **301 belum diklaim tapi tidak terhalang infra**.
  Per subsistem murni: RenderWare 260, Library/CRT 93, lain 23.
  (Kesulitan fixture per fungsi — GL/state hidup — tetap ada; itu
  bukan blocker resolusi simbol.)
- Non-murni 14 baris:
  - 3 nama dengan definisi rev `T`+`t` (salinan asm-label global +
    salinan static TU asal, badan sama menurut komentar header):
    `BMPImageSetSpan` (MiscFree2/RtBmp), `ClumpAtomicCloneAndAttach`
    (FileLoaderFree/FileLoader), `MoveTexturesCB`
    (FileLoaderOverlay/FileLoader).
  - 5 tanpa definisi `_ZL` (nv libs): badan rev ada sebagai global
    tanpa `L` (`_Z16TexelToColor8888Pv` dst di L29NvFileLog) →
    `gen_aliases.py` membuat trampolin `rev__ZL…` by-demangled;
    kandidatnya unik (TERAMATI). Kelimanya sudah diklaim test.
  - 6 baris jpeg duplikat nama (tabel di bawah).

Bahaya lama (TERAMATI dari kode):

1. `OrigSym` fallback = baris ledger **pertama** yang namanya cocok.
   Untuk `start_input_pass`, baris pertama 0x56BFAC (JDCOEFCT)
   sedangkan `rev__ZL16start_input_pass…` adalah badan JDINPUT
   0x56DC7C → pair by-name akan A/B dua badan berbeda.
2. Globalize lama (`uniq -u` di antara local saja) men-globalize
   salinan `t` walau ada salinan `T` → dua definisi global `rev_…`,
   `--allow-multiple-definition` memilih menurut urutan arsip.
   Menimpa 29 nama (3 `_ZL` di atas + 26 `_GLOBAL__sub_I_…`).
3. `apply_verified.py` berkunci nama: klaim `DT_TEST` atas nama
   duplikat menaikkan **semua** baris override bernama itu
   (jpeg: 2 baris/nama) walau hanya satu badan yang diuji.

## Implementasi (sudah diedit, belum run perangkat)

- `build_apk.sh`: globalize hanya nama dengan **tepat 1 definisi**
  di seluruh arsip (binding apa pun). `rev_<nama>` kini deterministik:
  `_ZL` murni → salinan local-nya; nama `T`+`t` → salinan global
  asm-label; salinan static tetap local untuk panggilan internal TU.
- `native/loader.cpp`: `OrigSym` **fail-closed** (nullptr) untuk nama
  yang memetakan ke >1 alamat ledger — tidak ada klaim test yang
  memakai nama duplikat, jadi tidak ada case lama yang pecah.
  Baru: `OrigSymAt(addr)` (addr wajib alamat baris ledger, bukan
  offset tebakan) dan `RevSymNamed("rev_…")` (wajib prefiks `rev_`).
  Efek samping jujur: structural case kini melaporkan baris duplikat
  (6 jpeg + 41 `__cxx_global_array_dtor*`) sebagai orig-missing.
- `native/framework.h`: `Ctx::pairAt<T>(addr, revName, o, r)` +
  `origAt`/`revNamed`.
- `tools/gen_includes.py`: build **menolak** klaim `DT_TEST` atas
  nama mangled yang duplikat di ledger.

Verifikasi host (bukan perangkat): loader ter-compile NDK clang,
framework syntax-ok, `gen_includes.py` jalan (cases=14238, `.inc`
tak berubah), simulasi objcopy+link subset arsip
(PalQuant/RtBmp/MiscFree2/L09Jpeg/L10Jpeg) membuktikan dynsym:
`rev__ZL10CountLeafs…` tereksport (murni), `rev__ZL15BMPImageSetSpan…`
tunggal dari salinan `T` (tidak masuk daftar globalize), dan keenam
badan jpeg tereksport dengan nama berbeda (tabel bawah).

## Tabel pairAt jpeg (6 baris; alamat dari ledger, nama rev dari nm)

| addr orig | TU orig | revName untuk pairAt |
|---|---|---|
| 0x5631E4 | JCCOEFCT.C | `rev__ZL15start_pass_coefP20jpeg_compress_struct10J_BUF_MODE` |
| 0x5638E0 | JCCOEFCT.C | `rev__ZL15compress_outputP20jpeg_compress_structPPPh` |
| 0x56ADC8 | JCTRANS.C | `rev__ZN12_GLOBAL__N_115start_pass_coefEP20jpeg_compress_struct10J_BUF_MODE` |
| 0x56AE54 | JCTRANS.C | `rev__ZN12_GLOBAL__N_115compress_outputEP20jpeg_compress_structPPPh` |
| 0x56BFAC | JDCOEFCT.C | `rev__ZN12l10_jdcoefctL16start_input_passEP22jpeg_decompress_struct` |
| 0x56DC7C | JDINPUT.C | `rev__ZL16start_input_passP22jpeg_decompress_struct` |

Pemetaan badan rev↔alamat dari komentar alamat di
`source/library/jpeg/L09Jpeg.cpp`/`L10Jpeg.cpp` (TERAMATI).

## Blocker tersisa (presisi, di luar cakupan edit worker ini)

Case `pairAt` jpeg bisa jalan A/B, tapi **tidak boleh mengklaim**
nama duplikat di `DT_TEST` (sekarang ditolak build) karena
`apply_verified.py` + `status-overrides.csv` berkunci nama saja.
Pilihan koordinator: (a) case tanpa klaim, naikkan satu baris
override manual — notes membedakan L09/L10 untuk
coef/compress_output, tapi dua baris `start_input_pass` notes-nya
identik (sama-sama L10) sehingga tidak bisa dibedakan dari file;
(b) ubah kunci override jadi (mangled, address) di
`apply_verified.py`/`generate_ledger.py`. Sampai salah satu dipilih,
6 baris jpeg jangan diklaim.

## Cara pakai gelombang berikutnya

- 301 `_ZL` murni belum diklaim: adapter biasa `c.pair<T>("_ZL…", o, r)`
  + klaim `DT_TEST` seperti 167 yang sudah ada. Tidak perlu infra baru.
- 3 nama `T`+`t` + 5 nv alias: pair by-name biasa, kini deterministik.
- 6 jpeg: `pairAt` tabel di atas, tanpa klaim, tunggu keputusan blocker.

BELUM TERBUKTI: perilaku di perangkat sesudah perubahan globalize/
fail-closed (butuh run ADB: structural + case `_ZL` terdaftar);
apakah salinan `T` dan `t` pada 3 nama `T`+`t` benar-benar identik
perilakunya (klaim header "same body", belum A/B).
