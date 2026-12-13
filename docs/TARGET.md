# Target terkunci

Semua offset di ledger hanya berlaku untuk build ini persis. Build lain
= offset lain, jangan dicampur.

| | arm64-v8a (fase sekarang) | armeabi-v7a (fase nanti) |
|---|---|---|
| File | `libGTASA.so` | `libGTASA.so` |
| Ukuran | 49.784.160 byte | 62.578.488 byte |
| SHA-256 | `12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11` | `798751ae5cc0f3b7a65f63b70e23879bc1d4c6c28af914f539fcb47ee553adb7` |
| Format | ELF64 AArch64, dynamically linked, **not stripped, with debug_info** | ELF32 ARM EABI5, not stripped, with debug_info |

Catatan kejujuran:

- Di samptest, dump simbol build ini dinamai "2.1" (`DUMP 2.1 (64).txt`
  / `dump 2.1 (32).txt`). Label versi itu **belum** diverifikasi dari
  metadata APK asalnya, jadi repo ini mengunci target lewat hash, bukan
  nomor versi.
- Library ini luar biasa ramah untuk di-reverse dibanding exe PC:
  symtab utuh (37.165 simbol total di arm64), DWARF lengkap — 18.235
  dari 18.265 fungsi di ledger punya file sumber asli dari DWARF
  (`Task/...`, `Core/...`, `FrontEnd/...`, dst), dan layout struct bisa
  dibaca dari DWARF, bukan ditebak.
- `libGTASA.so` **tidak** ikut di-commit ke repo ini (lihat
  `.gitignore`). Generator ledger menerima path-nya sebagai argumen.
- Sebelum hook apa pun dipasang di perangkat, hash library yang
  termuat harus cocok dengan tabel di atas; kalau tidak cocok, berhenti
  — jangan hook build yang salah.
