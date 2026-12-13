# Workflow per fungsi/class

Aturan mainnya sama seperti pemetaan samp.dll: klaim dilabeli bukti,
tidak ada status naik tanpa verifikasi.

## Langkah

1. **Pilih dari ledger.** Prioritas daun dulu (Core/Math → Animation →
   Collision → Models → Entity/Physics → Ped/Vehicle → ...). RenderWare
   GLES dan scripting SCM paling akhir: paling besar dan paling beda
   dari PC. Fungsi `wrapper-known`/`hooked-in-samptest` adalah kandidat
   awal yang bagus karena perilakunya sudah dikenal dari samptest.
2. **Baca aslinya.** Disassembly arm64 dari build terkunci
   (hash di `docs/TARGET.md`), layout struct dari DWARF. gta-reversed PC
   dan plugin-sdk boleh jadi referensi logika/nama, **bukan** sumber
   alamat, offset, atau layout — ketiganya beda di mobile.
3. **Tulis ulang** di `source/game/<Subsystem>/<Class>.cpp`, termasuk
   quirk-nya (contoh: `CVector::Normalise` pada vektor nol hanya
   menyetel `x = 1.0f`, y/z dibiarkan — itu perilaku asli, bukan bug
   yang boleh "diperbaiki" diam-diam). Kunci layout dengan
   `VALIDATE_SIZE`/`VALIDATE_OFFSET`.
4. **Tes host** untuk logika murni (matematika, parsing, state machine)
   di `tests/`. Tes host membuktikan implementasi kita, bukan kesetaraan
   dengan aslinya.
5. **Daftarkan ke HookRegistry** dengan nama mangled + offset persis
   seperti baris ledger-nya.
6. **A/B di perangkat.** Toggle hook menyala/mati di cloud phone,
   perilaku dibandingkan. Baru sesudah itu status boleh naik.
7. **Naikkan status** di `ledger/status-overrides.csv` dengan catatan
   bukti (alamat disassembly yang dibaca, tes yang jalan, hasil A/B),
   lalu regenerasi ledger + `docs/PROGRESS.md`.

## Label bukti

- **TERAMATI** — dibaca langsung dari disassembly/DWARF/log perangkat.
- **INFERENSI** — disimpulkan dari referensi PC/samptest, belum dibaca
  di binary mobile.
- **BELUM TERBUKTI** — dugaan; tidak boleh jadi dasar status `verified`.

## Larangan

- Jangan commit `libGTASA.so`, aset game, atau dump mentah binary.
- Jangan menaikkan status dari kemiripan kode saja.
- Jangan mencampur offset build lain (termasuk x32) ke ledger arm64.
- Jangan "memperbaiki" perilaku asli tanpa mencatatnya sebagai
  penyimpangan yang disengaja di catatan ledger.
