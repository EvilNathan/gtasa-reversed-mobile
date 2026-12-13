# AGENTS.md — gtasa-reversed-mobile

Untuk AI agent yang bekerja di repo ini. Baca `docs/TARGET.md`,
`docs/ARCHITECTURE.md`, dan `docs/WORKFLOW.md` sebelum mengubah apa pun.

## Aturan keras

- Target terkunci: `libGTASA.so` arm64, SHA-256
  `12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11`.
  Offset dari build lain (termasuk x32) tidak boleh masuk ledger arm64.
- Jangan pernah commit `libGTASA.so`, aset game, atau dump binary mentah.
- Status `reversed`/`verified` hanya ditulis tangan di
  `ledger/status-overrides.csv` sesudah kerja + bukti nyata.
  `verified` wajib bukti A/B di perangkat, bukan tes host saja.
- Labeli klaim: TERAMATI / INFERENSI / BELUM TERBUKTI.
- gta-reversed PC + plugin-sdk = referensi logika/nama saja. Alamat,
  offset, dan layout struct harus dibaca dari binary mobile/DWARF.
- Perilaku asli termasuk quirk-nya dipertahankan; penyimpangan yang
  disengaja dicatat di kolom notes ledger.
- Setiap class yang meniru struct asli wajib `VALIDATE_SIZE` dan
  `VALIDATE_OFFSET` untuk member penting.

## Regenerasi ledger

```sh
python3 tools/generate_ledger.py --lib /path/to/libGTASA.so \
    --samptest /path/to/samptest
```

`docs/PROGRESS.md` dan `ledger/functions-arm64.csv` adalah hasil
generator — jangan edit tangan.

## Tes

```sh
cmake -S . -B build-host && cmake --build build-host
./build-host/test_foundation
```

Tes host harus hijau sebelum commit. Kompilasi arm64 dicek dengan
clang NDK (`aarch64-linux-android26-clang++`) untuk file yang diubah.
