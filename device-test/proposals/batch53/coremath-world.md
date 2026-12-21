# Proposal batch53 — COREMATH/WORLD

- HEAD awal: `5dafaf5`
- Verified awal: **15433/18265**
- Input batch52 (`~/workspace/gtasa-results/2026-12-21-batch52/`):
  - `batch2_coremath`: 5/9 pass, 3 fail, 1 crash
  - `batch3_coremath`: 1/8 pass, 7 fail
  - `batch4_coremath`: 1/9 pass, 8 fail
  - `batch3world`: 29/39 pass, 10 fail
  - `wave23`: 10/10 pass
- Slice ini **tidak mengklaim verified**. Verified hanya naik sesudah
  rerun A/B di perangkat + veto integrator.
- Tidak ada commit/push/perangkat/file bersama/`docs/TARGET.md`.
  File library/wave15/vehicle yang berubah di tree adalah slice
  paralel lain, tidak disentuh slice ini.

## Fix source (TERAMATI disasm/A-B)

### `source/game/Core/Interior.cpp`

1. **`Kitchen_FurnishEdges` cache width/depth.**
   TERAMATI disasm orig `0x532050/0x532054/0x532064`: width/depth
   dimuat sekali dan disimpan di stack sebelum `GetFurniture`
   pertama; semua pemakaian berikutnya dari salinan itu. Rev lama
   re-read `m_box->m_width` di loop spot atas, sehingga mutasi
   box (width 14→20 di `GetFurniture` pertama) memperpanjang loop
   (A/B batch52 mutasi `b3_kitchen_edges` + `b3_furnish_kitchen`:
   orig `PlaceFurniture(x=13,y=3,dir=3)`, rev `x=13,y=11,dir=0`).
   Sekarang `width`/`depth` const lokal dipakai di seluruh fungsi.
2. **`Shop_FurnishEdges` cache width/depth + `width-3`.**
   TERAMATI disasm `0x535E58/0x535E5C`: width/depth dimuat sekali
   ke w24/w25 sebelum rand pertama. Loop tile akhir
   `0x536274..0x5362C4` memakai w20 = `width-3` (sejak
   `0x535FF4`), bukan `width-1` (komentar batch50 salah baca).
   A/B batch52 fabdiff (kata little-endian): orig menandai
   tile x=11 (`width-3`) y=3..8 status 3, rev x=13 (`width-1`).
   Diperbaiki ke `SetTilesStatus(width - 3, y, 1, 1, 3, 0)` +
   cache width/depth di seluruh fungsi.

### `source/game/Renderer/Glass.cpp` (world slice, terkait batch3world glass)

1. **Mask flags `~0x81`, bukan `~0x82`.**
   TERAMATI disasm `0x6D17E8 mov x10,#-0x82` (= `~0x81`) dan
   `0x6D276C` di BreakGlassPhysically; A/B batch52
   `F1+0x28` orig 0 vs rev 1 dari seed `0x81`. Clear bit 0
   (bUsesCollision) + bit 7 (bIsVisible), bukan bit 1. Dua situs
   (`shatterWindow`, jalur colData tak valid
   `WindowRespondsToCollision`) diperbaiki + komentar.
2. **`WindowRespondsToExplosion` hitPos = pos entitas.**
   TERAMATI disasm `0x6D1970..0x6D19E0`: tail-call ke
   `WindowRespondsToCollision`, s4..s6 tetap pos entitas sebagai
   hitPos. A/B batch52 globdiff MoveSpeed pane cocok hitPos=pos
   (orig z=0.0798), bukan explosionPos (rev z=0.0274).
3. **`GeneratePanesForWindow` urutan store MoveSpeed/Spin.**
   TERAMATI disasm `0x6D12E0..0x6D131C`: dua rand dulu, baru
   MoveSpeed ditulis sekaligus; `0x6D1384..0x6D13D4`: tiga rand
   dulu, baru Spin sekaligus. Rev lama menulis MoveSpeed.x di
   antara rand dan Spin per komponen, sehingga hash
   `aGlassPanes` beda di log rand kedua walau state akhir sama
   (A/B batch52 glass collision/bullet/windscreen/break:
   globdiff akhir kosong, hash lane beda di rand pertama yang
   tercatat). Sekarang nilai dihitung ke lokal dulu, lalu
   ditulis sesudah semua rand komponennya.

## Fix oracle/fixture

### `device-test/native/tests/test_batch3_world.cpp`

1. **`PlaceInCornerSink` spec 8/1/4 + handler x7.**
   TERAMATI disasm `FurnishLounge` `0x53292C..0x53296C`: out
   pertama (`&corner`) di x7, empat out berikut di stack. Spec
   lama 7 int/5 stack membuat handler menulis lewat `st[4]`
   sampah — akar crash orig `b3_furnish_lounge` sebelum sink
   pertama (batch51 crash utuh, batch52 orig sig11 log kosong,
   rev jalan). Handler kini menulis `vals[0]` ke `a.x[7]` dan
   `vals[1..4]` ke `st[0..3]`. Log kini memuat `x7=stack`.
2. **`recVirt` slot 5 x1 dimask/diabaikan bila >1.**
   TERAMATI disasm `RemoveModel` `0x39205C`: slot 5 pada
   modelInfo = `GetModelType()` tanpa argumen (x1 sampah,
   tercatat `asing` di `b3_delete_behind_camera` batch52);
   slot 5 entitas = `SetIsStatic(bool)`. Nilai x1 > 1 bukan
   bool → placeholder `-`; bool dimask `&0xFF`.

### `device-test/native/tests/test_batch2_coremath.cpp`

1. **`batch2_coremath_d0` skrip ketiga normalisasi fab7+0x18.**
   Normalisasi batch52 hanya di skrip kedua; skrip ketiga
   (`physical no shadow+placeable no mat`) A/B batch52
   `F7+0x18` orig 0 vs rev `&gDummyMatrix` dan want
   `VIRT@72[sink](F7` hilang di rev. Kini `fab7+0x18=nullptr`
   sesudah D0 `CPlaceable`, sebelum D0 `CEntity` (objek sudah
   bebas; D0 orig tanpa dummy-store, rev dummy-store via D2).
2. **`batch2_coremath_renderer` want callback diperbaiki.**
   Tag recorder adalah `CB:CRenderer::ScanSectorList_ListModels`
   (`kCallbackNames`), want lama `CB:ListModels` mustahil
   terpenuhi (satu-satunya failure batch52, ret kedua sisi sama
   `2,F1+0`). Want kini string tag persis.

### `device-test/native/tests/test_batch3_coremath.cpp` + `test_batch4_coremath.cpp`

- **Virtual slot 10 `GetBoundRect` menulis rect preset ke
  s0..s3.** `virtStub` generik mengembalikan int64 dan tidak
  menulis register float, jadi rect orig/rev adalah sampah
  register caller: A/B batch52 `batch3_coremath_physical`
  orig `RemoveAndAdd` masuk loop sektor (alloc
  `CPtrNodeDoubleLink(24)`), rev loop kosong langsung ke
  `ProcessShiftSectorList`, state sektor/entry beda.
  `virtRectStub` baru mengembalikan `{preset.vec[0..2],
  preset.f}` sebagai struct 4 float (s0..s3) dan dipasang di
  `g_vtbl[10]`; log `VIRT@80[sink](F..,ret=rect)` kedua sisi.
  Default preset allVirt vec/f nol → rect nol, satu sektor
  (60,60) kedua sisi. Diterapkan sama di batch4 (framework
  salinan yang sama).

## BELUM TERBUKTI / sisa per case (tanpa fix tebakan)

- **`batch2_coremath_init`**: crash sig6 utuh tetap di batch52
  walau checkpoint/teardown ter-guard batch52 terpasang; tahap
  abort belum terlokalisasi dari jsonl (detail hanya
  `signal 6`). Akar BELUM TERBUKTI.
- **`batch2_coremath_physical` dettach**: kedua sisi crash
  sig11, orig sesudah `CMatrix::operator=` (mat t=5,5,5), rev
  sesudah `CMatrix::RotateX`; urutan call orig disasm
  `0x4EAD74` (ResetOrientation/RotateZ/RotateX/AllocateMatrix/
  UpdateMatrix/operator=/operator*/operator=/Remove) sama
  dengan rev. Akar crash BELUM TERBUKTI.
- **Glass sisa**: sesudah fix mask/hitPos/store-order, apakah
  hash pane kini sama penuh belum terbukti sampai rerun;
  `b3_glass_break` fabdiff F4+0x28 juga diharapkan tertutup
  mask yang sama, belum terbukti.
- **`batch3_coremath_firerope`**: both crash sesudah
  `FxSystem_c::Play(F14)` + `AddParticle` vec orig nol vs rev
  jitter. Disasm Extinguish `0x4D5028..` memang jitter tiga
  rand seperti rev; kenapa vec orig nol persis BELUM
  TERBUKTI (dugaan urutan konsumsi rand preset/StartFire).
- **`batch3_coremath_world`**: tail ShutDown+ClearExciting
  beda urutan (orig `GetPedsGroup(F15)`, rev
  `CanBeDeleted(F12)`); belum dibuktikan source vs carryover.
  Saran tetap: pisah skrip dengan seed segar.
- **`batch3_coremath_renderer/entity/loaders/playercam`**:
  both crash, want berikutnya hilang; akar belum terbukti
  per case.
- **`batch4_coremath_cam/camdw/camera/worldphys/player/
  loaders`**: both crash, want berikutnya hilang; akar belum
  terbukti per case.
- **`batch4_coremath_firerope`**: log diff orig
  `FindPlayerVehicle(-1,0)` vs rev `FindPlayerPed(-1)`, state
  F22 beda; beda jalur/seed belum dibuktikan.
- **`batch4_coremath_render`**: rev crash sig11 sesudah
  `CFont::SetBackgroundColor`, orig lanjut
  `CFont::SetScale(null,1.12f)`; sink SetScale terdaftar di
  sinkIds render (indeks 371), urutan call DisplayFPS rev
  sama dengan orig. Akar crash rev BELUM TERBUKTI.
- Mega-case batch3/batch4 umumnya: memisah skrip utama per
  klaim adalah opsi triase; belum dikerjakan slice ini.

## Syntax-check host (bukan bukti verified)

NDK `27.3.13750724`, `aarch64-linux-android21-clang++ -O2
-std=c++17 -fPIC -fsyntax-only`:

- `test_batch2_coremath.cpp` (`-Idevice-test/native`): OK
- `test_batch3_coremath.cpp` (`-Idevice-test/native`): OK
- `test_batch4_coremath.cpp` (`-Idevice-test/native`): OK
- `test_batch3_world.cpp` (`-Idevice-test/native`): OK
- `source/game/Core/Interior.cpp` (`-Isource`): OK
  (2 warning lama `VALIDATE_OFFSET` Placeable.h)
- `source/game/Renderer/Glass.cpp` (`-Isource`): OK

## Rerun yang disarankan

`batch2_coremath`, `batch3_coremath`, `batch4_coremath`,
`batch3world`, `wave23` — di perangkat oleh integrator.
Perhatian khusus: mutasi kitchen/furnish_kitchen, tile shop
x=width-3, lounge orig tidak crash lagi, glass hash/mask,
delete_behind tanpa asing, d0/renderer batch2, dan
RemoveAndAdd batch3 sesudah rect preset slot 10.

**Tidak ada klaim verified dari slice ini.**
