# Audit `device-test/proposals/` — inventaris + rekomendasi commit/hapus/biarkan

Audit host read-only, HEAD `7ede7ab`, 2026-12-19. ADB offline, tidak ada
perangkat/build/commit/push di audit ini; tidak ada file dihapus atau
di-commit oleh audit ini — rekomendasi di §4 untuk keputusan koordinator.
Metode integrasi: parse `DT_TEST(...)` (regex sama dengan
`tools/gen_includes.py`) di semua `proposals/**/*.cpp` vs semua
`device-test/native/tests/*.cpp` (236 file, 18.228 klaim unik, 16.073 nama
case), plus subset file `test_batch*.cpp` batch1–9 (1.249 klaim unik).

## 1. Inventaris (TERAMATI)

- **219 file, 6.206.645 byte (±6,4 MB di disk)**: 116 `.md` (2.779.022 B) +
  103 `.cpp` (3.427.623 B). Seluruhnya untracked (`?? device-test/proposals/`
  satu-satunya entri `git status`); tidak ada `.gitignore` yang menutupinya.
- 12 subdirektori + 7 file akar:

| Subdirektori | File | Byte | mtime | Asal |
|---|---:|---:|---|---|
| coremath/ | 20 (10 md+10 cpp) | 574.407 | 17 Des 21:01–21:07 | slice 10-worker |
| gameanim/ | 20 | 544.921 | 17 Des 21:00–21:04 | slice |
| hudui/ | 20 (10 md+6 cpp) | 392.070 | 17 Des 20:57–21:06 | slice (4 grup tanpa draft cpp) |
| library1/ | 20 | 870.314 | 17 Des 21:00–21:08 | slice |
| pedvehicle/ | 20 | 617.392 | 17 Des 20:59–21:06 | slice |
| platform/ | 20 | 569.907 | 17 Des 20:56–21:13 | slice |
| renderware/ | 20 | 645.963 | 17 Des 21:00–21:11 | slice |
| saveloadetc/ | 20 | 549.275 | 17 Des 20:57–18 Des 02:10 | slice |
| worldaudio/ | 20 | 613.970 | 17 Des 21:01–21:07 | slice |
| library2/ | 20 | 458.269 | 17 Des 20:59–18 Des 02:10 | slice lanjutan |
| fclass/ | 10 (5+5) | 153.923 | 18 Des 02:34–02:35 | sisa class F |
| batch8/ | 6 (4 md+2 cpp) | 135.426 | 18 Des 16:46–16:51 | draft batch8 |
| (akar) AUDIT-SISA.md | 1 | 13.465 | 18 Des 03:30 | audit sisa @2705d6c |
| (akar) GLOBAL-CTOR.md | 1 | 14.080 | 18 Des 03:12 | bukti global-ctor |
| (akar) ZL-ALIAS.md | 1 | 6.591 | 18 Des 02:33 | bukti alias `_ZL` |
| (akar) hostaudit-*.md | 4 | 46.672 | 18 Des 17:06–17:08 | audit host pra-batch9 |

File terbesar: `library1/jpeg-decompress.cpp` 142.795 B,
`library1/openal-alc-backend.cpp` 96.602 B, `library1/png-read.cpp` 92.670 B.

## 2. Status integrasi ke adapter (TERAMATI)

Draft `.cpp` proposal memuat **679 case / 3.579 instans klaim / 3.449 klaim
unik**. Dari 3.449 itu **3.432 (99,5%) sudah terklaim di
`native/tests/*.cpp`** yang tracked; hanya **17 klaim unik belum ada di
tests mana pun**. Nama case yang sama persis dengan tests: 335/679 (49%) —
integrator menulis ulang/mengganti nama separuh case, jadi draft bukan
salinan identik file tracked. Klaim proposal yang masuk lewat file
batch1–9 hanya 138; sisanya sudah terklaim lebih dulu/lewat file wave —
proposal adalah peta klasifikasi atas sisa belum-verified, bukan satu-satunya
sumber batch.

| Subdirektori | Case draft | Klaim unik | Sudah di tests | Di batch1–9 | Belum |
|---|---:|---:|---:|---:|---:|
| batch8 | 29 | 29 | 29 (100%) | 29 | 0 |
| coremath | 70 | 324 | 324 (100%) | 1 | 0 |
| fclass | 10 | 20 | 20 (100%) | 0 | 0 |
| gameanim | 74 | 363 | 358 | 7 | 5 |
| hudui | 26 | 113 | 111 | 0 | 2 |
| library1 | 105 | 697 | 696 | 57 | 1 |
| library2 | 65 | 263 | 262 | 24 | 1 |
| pedvehicle | 61 | 293 | 292 | 0 | 1 |
| platform | 72 | 283 | 278 | 1 | 5 |
| renderware | 40 | 477 | 477 (100%) | 0 | 0 |
| saveloadetc | 69 | 260 | 260 (100%) | 16 | 0 |
| worldaudio | 58 | 342 | 340 | 3 | 2 |

`batch8/` terintegrasi penuh dan persis: 29/29 klaim + 29/29 nama case ada
di `test_batch8_gate.cpp`/`test_batch8_gdtor.cpp` (commit `5fa58a9`).

17 klaim belum terintegrasi, di 14 file draft: `gameanim/01`
(`CAnimManager::RemoveLastAnimFile`), `gameanim/03`
(`RpAnimBlendClumpSetBlendDeltas`, `RpAnimBlendClumpGetFirstAssociation`),
`gameanim/04` (`HeapFreeBlockDesc::FindSmallestFreeBlock`,
`ReplaceHeapFreeBlock`), `hudui/01` (`Menu_PauseGame`), `hudui/03`
(`CMenuSystem::Input`), `library1/jpeg-decompress`
(`_ZL16start_input_pass`), `library2/04` (`_ZL18NVEventPauseEvent`),
`pedvehicle/02` (`CAutomobile::BreakTowLink`), `platform/01`
(`CCarCtrl::GetAIHeliToFlyInDirection`), `platform/03`
(`CCheat::NotWantedCheat`, `CCheat::EndPause`), `platform/06`
(`CVehicleRecording::RemoveRecordingFile`), `platform/08`
(`CPickups::DoMoneyEffects`), `worldaudio/01`
(`RpGeometry2dEffectCopy`), `worldaudio/04`
(`CShadowCamera::GetRwRenderTexture`). Sampel 5 dari 17 tidak muncul di
`hostaudit-unclaimed38.md` — INFERENSI: integrator sengaja melewatkannya
(parsial/gate), bukan terlewat dari daftar 37 belum-terklaim; BELUM
TERBUKTI untuk 12 sisanya tanpa cek per-simbol.

## 3. Nilai dokumentasi vs sampah (INFERENSI dari isi + referensi)

- **Dirujuk file tracked (referensi menggantung bila dihapus):**
  `proposals/ZL-ALIAS.md` ← `native/framework.h:26` +
  `tools/gen_includes.py:41`; `proposals/GLOBAL-CTOR.md` ←
  `gen_includes.py:42`; `proposals/hostaudit-unclaimed38.md` ←
  `native/tests/test_batch9_rasterfast.cpp:5`; `proposals/hostaudit-*.md`
  ← `RUN-PLAN-BATCH.md` §12. `RUN-PLAN-BATCH.md:176` juga mengasumsikan
  tree bersih "kecuali proposals/ untracked".
- **`.md` slice (111 file memuat klasifikasi parsial/tidak-bisa):** tabel
  per-fungsi langsung/parsial/tidak-bisa + resep seeding + jebakan ABI.
  Alasan parsial/tidak-bisa ini tidak ada di tree tracked dan masih relevan
  selama pending 5.367 klaim belum run dan plafon 37 belum-terklaim
  diputuskan — ini dokumentasi keputusan, bukan sampah.
- **Draft `.cpp` slice:** 99,5% klaimnya sudah hidup sebagai adapter tracked
  (versi integrator, separuh case ditulis ulang). Draft tidak ikut build
  (di luar `native/tests/`) dan berbahaya bila suatu saat ter-glob: nama
  case/klaim duplikat. Nilai sisa hanya 14 file berisi 17 klaim §2.
- **`AUDIT-SISA.md`:** angka sudah usang (HEAD 2705d6c, sebelum batch5–9),
  tapi metode bucket A1/A2/B/C-nya adalah provenance klasifikasi slice.

## 4. Rekomendasi per subdirektori (keputusan koordinator; belum dieksekusi)

| Target | Rekomendasi | Alasan |
|---|---|---|
| `ZL-ALIAS.md`, `GLOBAL-CTOR.md` (akar) | **COMMIT** | dirujuk kode tracked; tanpa ini komentar framework/gen_includes menggantung |
| `hostaudit-*.md` 4 file (akar) | **COMMIT** | bukti audit batch9, dirujuk RUN-PLAN §12 + test_batch9 |
| `AUDIT-SISA.md` (akar) | **COMMIT** (tandai superseded) | provenance metode klasifikasi; 13 KB |
| `batch8/*.md` (4) | **COMMIT** | provenance batch8 gate/gdtor |
| `batch8/*.cpp` (2) | **HAPUS** | 29/29 terintegrasi persis di tests tracked |
| 10 slice + `library2/` + `fclass/` — semua `.md` (105 file, ±2,6 MB) | **COMMIT** sebagai dokumentasi | klasifikasi parsial/tidak-bisa + resep seeding tak tergantikan di tree tracked |
| Slice `.cpp` kecuali 14 file §2 (87 file) | **HAPUS** | klaim 100% sudah di adapter tracked; risiko duplikat bila ter-glob |
| 14 draft `.cpp` berisi 17 klaim belum terintegrasi | **BIARKAN** sampai koordinator memutuskan 17 simbol itu (adapter baru vs sengaja dilewati), lalu hapus/commit mengikuti keputusan | satu-satunya isi proposal yang belum punya padanan tracked |

Total bila rekomendasi dijalankan: commit ±116 `.md` (2,78 MB), hapus 89
`.cpp`, biarkan 14 `.cpp` sementara. Alternatif hemat: commit `.md` saja
tanpa mengubah isi — jangan edit angka usang di dalamnya, provenance lebih
penting daripada kerapian. Bila koordinator memilih tidak commit `.md`
slice, minimal 7 file akar + `batch8/*.md` tetap commit karena referensi
tracked, dan tambahkan `device-test/proposals/` ke `.gitignore` agar
`git status` bersih sesuai asumsi RUN-PLAN-BATCH §3.
