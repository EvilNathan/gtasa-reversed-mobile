# Arsitektur

## Gambaran

```
┌──────────────────────────── proses game ────────────────────────────┐
│  libGTASA.so (asli, terkunci hash-nya)                              │
│        ▲  fungsi diganti satu-satu lewat hook                       │
│  libgtarev.so (repo ini)                                            │
│    ├─ source/hook/    registry + backend inline-hook               │
│    └─ source/game/    implementasi reversed per class              │
└─────────────────────────────────────────────────────────────────────┘
        dimuat oleh launcher (DjavaLauncher/samptest sebagai host uji)
```

Setara mobile dari pola gta-reversed PC (DLL + ASI loader), dengan dua
beda penting:

1. **Tidak ada ASI loader di Android.** Library pendamping dimuat oleh
   launcher yang sudah ada (samptest/DjavaLauncher memang sudah memuat
   `libGTASA.so` dan memasang hook), jadi fase awal tidak perlu
   infrastruktur loading baru.
2. **Simbol + DWARF utuh.** Fungsi dicari lewat nama mangled/offset
   ledger, layout struct dibaca dari DWARF. Di PC mereka bekerja dari
   exe stripped; di sini jauh lebih ringan.

## Komponen

- `source/core/Types.h` — alias tipe + `VALIDATE_SIZE`/`VALIDATE_OFFSET`.
  Setiap class reversed yang meniru struct asli wajib mengunci ukuran
  dan offset member penting dengan `static_assert`.
- `source/hook/HookRegistry.{h,cpp}` — satu pintu untuk semua
  penggantian fungsi. Setiap entri: nama mangled (kunci ledger),
  offset arm64, pointer pengganti, slot pointer fungsi asli, dan
  toggle enable/disable untuk A/B test di perangkat. Duplikat nama
  atau offset ditolak supaya ledger tidak ambigu.
- `source/hook/Target.h` — identitas build terkunci + resolusi offset
  ke alamat runtime. Implementasi Android (cari base `libGTASA.so`,
  verifikasi hash) masuk fase 1; host stub mengembalikan 0 supaya tes
  host tidak pernah menyentuh proses game.
- `IHookBackend` — backend yang benar-benar menambal kode, dipisah
  dari registry supaya logika registry bisa dites di host dengan fake
  backend. Implementasi fase 1: trampoline arm64 sendiri
  (`InlineHookArm64`, 16 byte absolute jump, menolak kepala fungsi
  PC-relative). ShadowHook (bytedance/android-inline-hook, MIT,
  mendukung arm32/arm64 — terverifikasi via scrapling 2026-12-13)
  adalah jalur upgrade bila penolakan itu mengenai fungsi yang
  dibutuhkan; samptest sudah memakainya.
- `source/game/<Subsystem>/<Class>.{h,cpp}` — implementasi reversed,
  mengikuti pengelompokan direktori sumber asli dari DWARF
  (`Core`, `Animation`, `Collision`, ...).
- `ledger/functions-arm64.csv` — satu baris per fungsi: alamat, ukuran,
  nama mangled/demangled, class, subsistem, scope (game/library),
  status, referensi samptest, file sumber DWARF, catatan.
- `ledger/status-overrides.csv` — satu-satunya tempat status
  `reversed`/`verified` ditulis tangan, sesudah kerja + bukti nyata.
  Generator tidak pernah menaikkan status sendiri.
- `tools/generate_ledger.py` — membangun ledger dari symtab + DWARF
  target dan cross-reference samptest, lalu menulis `docs/PROGRESS.md`.

## Status fungsi

| Status | Arti |
|---|---|
| `unmapped` | baru dikenal dari tabel simbol |
| `wrapper-known` | samptest sudah memanggil aslinya lewat offset yang diketahui |
| `hooked-in-samptest` | samptest sudah memasang inline hook/redirect ke fungsi ini |
| `reversed` | sudah ditulis ulang di repo ini, belum terbukti setara |
| `verified` | ditulis ulang **dan** terbukti setara di perangkat (A/B) |

`wrapper-known` dan `hooked-in-samptest` bukan progres reverse — itu
peta modal awal. Persentase progres hanya menghitung
`reversed + verified` dari scope game.
